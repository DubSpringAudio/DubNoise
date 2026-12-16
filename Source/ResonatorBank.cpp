#include "ResonatorBank.h"

namespace
{
    // log(cosh(x)) in double: float loses the small values here and that
    // showed up as a -65 dB noise floor in the tail.
    double logCosh(double x)
    {
        const double a = std::abs(x);
        return a + std::log1p(std::exp(-2.0 * a)) - 0.69314718055994531;
    }
}

ResonatorBank::ResonatorBank()
{
    // Ableton "Berlin" preset (Deep voicing):
    // I = Note itself, II +7, III +7, IV +3, V +3 semitones
    const std::array<float, numResonators> defaultPitches
    {
        0.0f, 7.0f, 7.0f, 3.0f, 3.0f
    };

    // Fine tune boxes under the pitch knobs (cents)
    const std::array<float, numResonators> defaultCents
    {
        0.0f, -3.0f, 7.0f, -8.0f, 12.0f
    };

    // All five Gains are 0.00 dB in Berlin
    for (size_t i = 0; i < static_cast<size_t>(numResonators); ++i)
    {
        pitchOffsets[i] = defaultPitches[i];
        fineCents[i] = defaultCents[i];
        levels[i] = 1.0f;
        levelsCur[i] = 1.0f;
    }
}

void ResonatorBank::prepare(double sampleRate)
{
    currentSampleRate = sampleRate;

    // Longest delay = 20 Hz, plus headroom for wow / flutter.
    const int bufferSize =
        static_cast<int>(std::ceil(sampleRate / 20.0 * 1.05)) + 8;

    for (auto& channel : delays)
    {
        for (auto& d : channel)
        {
            d.buffer.assign(static_cast<size_t>(bufferSize), 0.0f);
            d.writePos = 0;
            d.lpState = 0.0f;
        }
    }

    // Right channel noise is the left noise delayed by about 17 ms.
    const int noiseSize = juce::jmax(
        16, static_cast<int>(std::round(0.0173 * sampleRate)));

    noiseBuffer.assign(static_cast<size_t>(noiseSize), 0.0f);
    noisePos = 0;

    // About 3 ms smoothing on the LFO (de-clicks square / random)
    lfoSlew = 1.0f - std::exp(
        -1.0f / (0.003f * static_cast<float>(sampleRate)));

    lfoSmoothed = 0.0f;

    for (size_t c = 0; c < 2; ++c)
    {
        svfIc1[c] = 0.0f;
        svfIc2[c] = 0.0f;
        dcX[c] = 0.0f;
        dcY[c] = 0.0f;
        adaaX[c] = 0.0f;
        adaaF[c] = 0.0f;
    }

    // 10 Hz DC blocker
    dcR = 1.0f - juce::MathConstants<float>::twoPi * 10.0f
                     / static_cast<float>(sampleRate);

    // About 20 ms smoothing for decay / color / gain / drive / levels
    paramSmooth = 1.0f - std::exp(
        -1.0f / (0.02f * static_cast<float>(sampleRate)));

    filterEnvelope.setSampleRate(sampleRate);
    filterEnvelope.reset();

    ampEnvelope.setSampleRate(sampleRate);
    ampEnvelope.reset();

    // Click decays with a 6 ms time constant.
    clickCoef = std::exp(
        -1.0f / (0.006f * static_cast<float>(sampleRate)));

    clickEnv = 0.0f;
    clickLp = 0.0f;

    // Forces setGlide() to recalculate at the new sample rate.
    glideAmount = -1.0f;

    updateResonators();
    updateInputFilter();

    // Start every smoothed value at its target.
    masterGainCur = masterGain;
    driveGainCur = driveGain;
    dampingCur = dampingCoef;
    levelsCur = levels;

    for (auto& channel : delays)
    {
        for (auto& d : channel)
        {
            d.currentDelay = d.targetDelay;
            d.feedbackCur = d.feedback;
            d.inputGainCur = d.inputGain;
        }
    }
}

void ResonatorBank::reset()
{
    for (auto& channel : delays)
    {
        for (auto& d : channel)
        {
            std::fill(d.buffer.begin(), d.buffer.end(), 0.0f);
            d.writePos = 0;
            d.lpState = 0.0f;
        }
    }

    std::fill(noiseBuffer.begin(), noiseBuffer.end(), 0.0f);
    noisePos = 0;

    for (size_t c = 0; c < 2; ++c)
    {
        svfIc1[c] = 0.0f;
        svfIc2[c] = 0.0f;
        dcX[c] = 0.0f;
        dcY[c] = 0.0f;
        adaaX[c] = 0.0f;
        adaaF[c] = 0.0f;
    }

    lfoSmoothed = 0.0f;
    clickEnv = 0.0f;
    clickLp = 0.0f;
    filterEnvelope.reset();
    ampEnvelope.reset();
}

void ResonatorBank::setRootNote(int midiNote)
{
    midiNote = juce::jlimit(0, 127, midiNote);

    if (midiNote == rootNote)
        return;

    rootNote = midiNote;
    updateResonators();
}

void ResonatorBank::setPitchOffset(int index, float semitones)
{
    if (index < 0 || index >= numResonators)
        return;

    pitchOffsets[static_cast<size_t>(index)] =
        juce::jlimit(-48.0f, 48.0f, semitones);

    updateResonators();
}

void ResonatorBank::setResonatorLevel(int index, float newLevel)
{
    if (index < 0 || index >= numResonators)
        return;

    levels[static_cast<size_t>(index)] =
        juce::jlimit(0.0f, 2.0f, newLevel);
}

void ResonatorBank::setDecay(float newDecay)
{
    newDecay = juce::jlimit(0.0f, 1.0f, newDecay);

    if (std::abs(newDecay - decay) < 1.0e-6f)
        return;

    decay = newDecay;
    updateResonators();
}

void ResonatorBank::setColor(float newColor)
{
    newColor = juce::jlimit(0.0f, 1.0f, newColor);

    if (std::abs(newColor - color) < 1.0e-6f)
        return;

    color = newColor;
    updateResonators();
}

void ResonatorBank::setMasterGain(float gainDb)
{
    masterGain = juce::Decibels::decibelsToGain(
        juce::jlimit(-24.0f, 24.0f, gainDb));
}

void ResonatorBank::setWidth(float newWidth)
{
    newWidth = juce::jlimit(0.0f, 1.0f, newWidth);

    if (std::abs(newWidth - width) < 1.0e-6f)
        return;

    width = newWidth;
    updateResonators();
}

void ResonatorBank::setVoicing(int index)
{
    index = juce::jlimit(0, 5, index);

    if (index == voicing)
        return;

    voicing = index;

    // Custom keeps whatever is set now.
    if (index == 5)
        return;

    static const float pitches[5][numResonators] =
    {
        {   0.0f,  7.0f,  7.0f,  3.0f,  3.0f },   // Deep (Berlin)
        {   0.0f,  7.0f, 12.0f, 19.0f, 24.0f },   // Hollow
        {   0.0f,  6.0f, 11.0f, 13.0f, 18.0f },   // Metallic
        { -12.0f,  0.0f,  7.0f, 12.0f, 19.0f },   // Wide
        {   0.0f,  7.0f, 10.0f, 15.0f, 19.0f }    // Dub (m7)
    };

    static const float cents[5][numResonators] =
    {
        {  0.0f, -3.0f,  7.0f, -8.0f,  12.0f },
        {  0.0f, -2.0f,  3.0f, -3.0f,   5.0f },
        {  0.0f,  5.0f, -7.0f,  9.0f, -11.0f },
        { -6.0f,  0.0f,  6.0f, -5.0f,   5.0f },
        {  0.0f, -4.0f,  5.0f, -6.0f,   8.0f }
    };

    static const float levelsDb[5][numResonators] =
    {
        {  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },
        {  0.0f, -2.0f, -3.0f, -5.0f, -8.0f },
        {  0.0f, -1.0f, -2.0f, -3.0f, -4.0f },
        { -2.0f,  0.0f, -1.0f, -3.0f, -5.0f },
        {  0.0f, -1.0f, -3.0f, -4.0f, -6.0f }
    };

    for (int i = 0; i < numResonators; ++i)
    {
        const auto n = static_cast<size_t>(i);

        pitchOffsets[n] = pitches[index][i];
        fineCents[n] = cents[index][i];
        levels[n] = juce::Decibels::decibelsToGain(levelsDb[index][i]);
    }

    updateResonators();
}

void ResonatorBank::setInputFilter(bool on, int type, float frequencyHz)
{
    type = juce::jlimit(0, 2, type);
    frequencyHz = juce::jlimit(20.0f, 20000.0f, frequencyHz);

    filterOn = on;

    if (type == filterType
        && std::abs(frequencyHz - filterFreq) < 1.0e-3f)
        return;

    filterType = type;
    filterFreq = frequencyHz;
    updateInputFilter();
}

void ResonatorBank::setLfo(int shape,
                           bool sync,
                           float rateHz,
                           float cycleBeats,
                           float ampDepth,
                           float filterDepth)
{
    lfoShape = juce::jlimit(0, 4, shape);
    lfoSync = sync;
    lfoRateHz = juce::jmax(0.001f, rateHz);
    lfoCycleBeats = juce::jmax(0.01f, cycleBeats);
    lfoAmpDepth = juce::jlimit(0.0f, 1.0f, ampDepth);
    lfoFilterDepth = juce::jlimit(0.0f, 1.0f, filterDepth);
}

void ResonatorBank::setTape(float wow, float flutter, float drive)
{
    wowDepth = juce::jlimit(0.0f, 1.0f, wow);
    flutterDepth = juce::jlimit(0.0f, 1.0f, flutter);

    // Drive 0 = gain 1 (no change), drive 1 = gain 5
    driveGain = 1.0f + juce::jlimit(0.0f, 1.0f, drive) * 4.0f;
}

void ResonatorBank::setGlide(float amount)
{
    amount = juce::jlimit(0.0f, 1.0f, amount);

    if (std::abs(amount - glideAmount) < 1.0e-6f)
        return;

    glideAmount = amount;

    // Time constant from 10 ms (amount 0) to 2 s (amount 1).
    const float tau = 0.01f * std::pow(200.0f, amount);

    delaySmoothing = 1.0f - std::exp(
        -1.0f / (tau * static_cast<float>(currentSampleRate)));
}

void ResonatorBank::setSub(float level, int octave)
{
    subLevel = juce::jlimit(0.0f, 1.0f, level);
    subOctave = juce::jlimit(0, 2, octave);
}

void ResonatorBank::setClick(float level, float tone)
{
    clickLevel = juce::jlimit(0.0f, 1.0f, level);

    // Tone 0..1 -> 500 Hz .. 8 kHz lowpass on the click noise
    const float fc =
        500.0f * std::pow(16.0f, juce::jlimit(0.0f, 1.0f, tone));

    clickLpCoef = 1.0f - std::exp(
        -juce::MathConstants<float>::twoPi * fc
        / static_cast<float>(currentSampleRate));
}

void ResonatorBank::setAmpEnvelope(float attack,
                                   float decayTime,
                                   float sustain,
                                   float release)
{
    CurvedEnvelope::Parameters p;
    p.attack = attack;
    p.decay = decayTime;
    p.sustain = sustain;
    p.release = release;

    ampEnvelope.setParameters(p);
}

void ResonatorBank::setFilterEnv(float amount,
                                 float attack,
                                 float decayTime,
                                 float sustain,
                                 float release)
{
    filterEnvAmount = juce::jlimit(-1.0f, 1.0f, amount);

    CurvedEnvelope::Parameters p;
    p.attack = attack;
    p.decay = decayTime;
    p.sustain = sustain;
    p.release = release;

    filterEnvelope.setParameters(p);
}

void ResonatorBank::noteOn()
{
    filterEnvelope.noteOn();
    ampEnvelope.noteOn();

    clickEnv = 1.0f;
    clickLp = 0.0f;
}

void ResonatorBank::noteOff()
{
    filterEnvelope.noteOff();
    ampEnvelope.noteOff();
}

void ResonatorBank::setHostInfo(double bpm, double ppq, bool playing)
{
    hostBpm = bpm > 1.0 ? bpm : 120.0;

    // While the host plays, lock the LFO phase to the song position.
    if (lfoSync && playing)
    {
        double p = std::fmod(
            ppq / static_cast<double>(lfoCycleBeats), 1.0);

        if (p < 0.0)
            p += 1.0;

        lfoPhase = p;
    }
}

float ResonatorBank::calculateFrequency(int channel, int index) const
{
    const float detune =
        (channel == 0 ? -1.0f : 1.0f) * width * maxDetuneSemitones;

    const float midiNote =
        static_cast<float>(rootNote)
        + pitchOffsets[static_cast<size_t>(index)]
        + fineCents[static_cast<size_t>(index)] / 100.0f
        + detune;

    return 440.0f * std::pow(
        2.0f,
        (midiNote - 69.0f) / 12.0f);
}

void ResonatorBank::updateSvf(float frequency)
{
    const float sr = static_cast<float>(currentSampleRate);
    const float f = juce::jlimit(20.0f, sr * 0.45f, frequency);

    const float g = std::tan(juce::MathConstants<float>::pi * f / sr);

    svfA1 = 1.0f / (1.0f + g * (g + svfK));
    svfA2 = g * svfA1;
    svfA3 = g * svfA2;
}

void ResonatorBank::updateInputFilter()
{
    // Q = 0.707 for low/high, Q = 1.0 for notch (k = 1 / Q)
    svfK = (filterType == Notch) ? 1.0f : 1.4142f;

    updateSvf(filterFreq);
}

float ResonatorBank::processInputFilter(float x, int channel)
{
    const auto c = static_cast<size_t>(channel);

    const float v3 = x - svfIc2[c];
    const float v1 = svfA1 * svfIc1[c] + svfA2 * v3;
    const float v2 = svfIc2[c] + svfA2 * svfIc1[c] + svfA3 * v3;

    svfIc1[c] = 2.0f * v1 - svfIc1[c];
    svfIc2[c] = 2.0f * v2 - svfIc2[c];

    switch (filterType)
    {
        case HighPass: return x - svfK * v1 - v2;
        case Notch:    return x - svfK * v1;
        case LowPass:
        default:       return v2;
    }
}

float ResonatorBank::nextLfo()
{
    double inc = 0.0;

    if (lfoSync)
        inc = (hostBpm / 60.0)
              / (static_cast<double>(lfoCycleBeats) * currentSampleRate);
    else
        inc = static_cast<double>(lfoRateHz) / currentSampleRate;

    lfoPhase += inc;

    if (lfoPhase >= 1.0)
    {
        lfoPhase -= 1.0;
        randomValue = rng.nextFloat() * 2.0f - 1.0f;
    }

    const float p = static_cast<float>(lfoPhase);
    float v = 0.0f;

    switch (lfoShape)
    {
        case Sine:
            v = std::sin(juce::MathConstants<float>::twoPi * p);
            break;

        case Triangle:
            v = 1.0f - 4.0f * std::abs(p - 0.5f);
            break;

        case Square:
            v = p < 0.5f ? 1.0f : -1.0f;
            break;

        case Saw:
            v = 1.0f - 2.0f * p;
            break;

        case Random:
        default:
            v = randomValue;
            break;
    }

    lfoSmoothed += lfoSlew * (v - lfoSmoothed);

    return lfoSmoothed;
}

float ResonatorBank::blockDc(float x, int channel)
{
    const auto c = static_cast<size_t>(channel);

    const float y = x - dcX[c] + dcR * dcY[c];

    dcX[c] = x;
    dcY[c] = y;

    return y;
}

// First order anti-derivative anti-aliased tanh.
float ResonatorBank::saturate(float xf, int channel)
{
    if (! std::isfinite(xf))
        return 0.0f;

    const auto c = static_cast<size_t>(channel);
    const double x = xf;

    const double f = logCosh(x);
    const double dx = x - adaaX[c];

    double y;

    if (std::abs(dx) < 1.0e-6)
        y = std::tanh(0.5 * (x + adaaX[c]));
    else
        y = (f - adaaF[c]) / dx;

    adaaX[c] = x;
    adaaF[c] = f;

    return static_cast<float>(y);
}

void ResonatorBank::updateResonators()
{
    const float sr = static_cast<float>(currentSampleRate);

    // Decay 0..1 -> RT60 from about 0.15 s to 15 s.
    const float rt60 = 0.15f * std::pow(100.0f, decay);

    // Color 0..1: dark -> bright (less damping in the feedback loop).
    dampingCoef = juce::jmap(color, 0.06f, 1.0f);

    // baseDelay is the true period. Compensation is reapplied from the
    // smoothed damping in processStereo, so Color moves don't pull the pitch.
    const float lowpassDelay = (1.0f - dampingCoef) / juce::jmax(0.05f, dampingCoef);

    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < numResonators; ++i)
        {
            auto& d = delays[static_cast<size_t>(ch)][static_cast<size_t>(i)];

            const float frequency = juce::jlimit(
                20.0f,
                sr * 0.45f,
                calculateFrequency(ch, i));

            const float period = sr / frequency;

            // 4-point Hermite needs 3 samples of history behind the write head.
            d.baseDelay = juce::jmax(3.0f, period);
            d.targetDelay = juce::jmax(3.0f, d.baseDelay - lowpassDelay);

            const float periodSeconds = period / sr;

            const float g = juce::jlimit(
                0.0f,
                0.998f,
                std::pow(10.0f, -3.0f * periodSeconds / rt60));

            d.feedback = g;
            d.inputGain = std::sqrt(1.0f - g * g);
        }
    }
}

float ResonatorBank::processDelay(Delay& d, float input, float delayMult)
{
    const int size = static_cast<int>(d.buffer.size());

    if (size < 8)
        return 0.0f;

    d.currentDelay += (d.targetDelay - d.currentDelay) * delaySmoothing;

    d.feedbackCur += paramSmooth * (d.feedback - d.feedbackCur);
    d.inputGainCur += paramSmooth * (d.inputGain - d.inputGainCur);

    // delayMult carries the tape wow / flutter (about 1.0 +- 1 %).
    // At least 3 samples, so the 4-point Hermite never treats the write
    // slot (one full buffer old) as the next sample.
    const float delaySamples = juce::jmax(3.0f, d.currentDelay * delayMult);

    float readPos = static_cast<float>(d.writePos) - delaySamples;

    while (readPos < 0.0f)
        readPos += static_cast<float>(size);

    int i1 = static_cast<int>(readPos);
    const float t = readPos - static_cast<float>(i1);

    if (i1 >= size)
        i1 -= size;

    const int i0 = (i1 == 0) ? size - 1 : i1 - 1;

    int i2 = i1 + 1;

    if (i2 >= size)
        i2 -= size;

    int i3 = i2 + 1;

    if (i3 >= size)
        i3 -= size;

    const float y0 = d.buffer[static_cast<size_t>(i0)];
    const float y1 = d.buffer[static_cast<size_t>(i1)];
    const float y2 = d.buffer[static_cast<size_t>(i2)];
    const float y3 = d.buffer[static_cast<size_t>(i3)];

    // 4-point, 3rd order Hermite interpolation between y1 and y2
    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    const float delayed = ((c3 * t + c2) * t + c1) * t + c0;

    d.lpState += dampingCur * (delayed - d.lpState);

    if (std::abs(d.lpState) < 1.0e-20f)
        d.lpState = 0.0f;

    d.buffer[static_cast<size_t>(d.writePos)] =
        input * d.inputGainCur + d.feedbackCur * d.lpState;

    if (++d.writePos >= size)
        d.writePos = 0;

    return delayed;
}

void ResonatorBank::processStereo(float dryInput,
                                  float noise,
                                  float noiseGain,
                                  float& outL,
                                  float& outR)
{
    // Smooth the parameters that would otherwise click when moved.
    masterGainCur += paramSmooth * (masterGain - masterGainCur);
    driveGainCur += paramSmooth * (driveGain - driveGainCur);
    dampingCur += paramSmooth * (dampingCoef - dampingCur);

    {
        const float damp = juce::jlimit(0.05f, 1.0f, dampingCur);
        const float lpDelay = (1.0f - damp) / damp;

        for (auto& channel : delays)
            for (auto& d : channel)
                d.targetDelay = juce::jmax(3.0f, d.baseDelay - lpDelay);
    }

    for (size_t i = 0; i < static_cast<size_t>(numResonators); ++i)
        levelsCur[i] += paramSmooth * (levels[i] - levelsCur[i]);

    const float lfo = nextLfo();
    const float filterEnv = filterEnvelope.getNextSample();
    const float ampEnv = ampEnvelope.getNextSample();

    // The right channel gets the noise from about 17 ms ago, which is not
    // correlated with the left one. Width blends between mono and that.
    float noiseDelayed = noise;

    if (! noiseBuffer.empty())
    {
        noiseDelayed = noiseBuffer[static_cast<size_t>(noisePos)];
        noiseBuffer[static_cast<size_t>(noisePos)] = noise;

        if (++noisePos >= static_cast<int>(noiseBuffer.size()))
            noisePos = 0;
    }

    const float noiseR = noise + width * (noiseDelayed - noise);

    const float inputL = dryInput + noise * noiseGain;
    const float inputR = dryInput + noiseR * noiseGain;

    // Filter cutoff follows the LFO (+-4 octaves at full depth) and the
    // filter envelope (+-5 octaves at full amount). Coefficients update
    // every sample so the sweep doesn't stair-step.
    {
        const float octaves = juce::jlimit(
            -8.0f,
            8.0f,
            lfoFilterDepth * 4.0f * lfo
                + filterEnvAmount * 5.0f * filterEnv);

        updateSvf(filterFreq * std::pow(2.0f, octaves));
    }

    const float xL = filterOn ? processInputFilter(inputL, 0) : inputL;
    const float xR = filterOn ? processInputFilter(inputR, 1) : inputR;

    // Tape wow / flutter: a small pitch wobble, different on left and right.
    float multL = 1.0f;
    float multR = 1.0f;

    if (wowDepth > 0.0f || flutterDepth > 0.0f)
    {
        const double sr = currentSampleRate;

        wowPhase += 0.4 / sr;
        flutterPhase1 += 6.5 / sr;
        flutterPhase2 += 15.0 / sr;

        if (wowPhase >= 1.0)       wowPhase -= 1.0;
        if (flutterPhase1 >= 1.0)  flutterPhase1 -= 1.0;
        if (flutterPhase2 >= 1.0)  flutterPhase2 -= 1.0;

        const float twoPi = juce::MathConstants<float>::twoPi;

        const float wowSin = std::sin(twoPi * static_cast<float>(wowPhase));
        const float wowCos = std::cos(twoPi * static_cast<float>(wowPhase));

        const float f1 = static_cast<float>(flutterPhase1);
        const float f2 = static_cast<float>(flutterPhase2);

        const float flutterL =
            std::sin(twoPi * f1) + 0.5f * std::sin(twoPi * f2);

        const float flutterR =
            std::cos(twoPi * f1) + 0.5f * std::cos(twoPi * f2);

        // Pitch deviation in cents: wow up to 12, flutter up to 7.5.
        const float centsL = wowDepth * 12.0f * wowSin
                             + flutterDepth * 5.0f * flutterL;

        const float centsR = wowDepth * 12.0f * wowCos
                             + flutterDepth * 5.0f * flutterR;

        // Higher pitch = shorter delay (1 cent is about 0.0578 %).
        multL = 1.0f - centsL * 0.000578f;
        multR = 1.0f - centsR * 0.000578f;
    }

    float l = 0.0f;
    float r = 0.0f;

    for (int i = 0; i < numResonators; ++i)
    {
        const auto n = static_cast<size_t>(i);
        const float level = levelsCur[n];

        l += processDelay(delays[0][n], xL, multL) * level;
        r += processDelay(delays[1][n], xR, multR) * level;
    }

    // Remove the slow DC drift that the resonators build up from the noise.
    l = blockDc(l, 0);
    r = blockDc(r, 1);

    // LFO to amplitude: 1.0 at the LFO top, (1 - depth) at the bottom
    const float ampGain = 1.0f - lfoAmpDepth * (0.5f - 0.5f * lfo);

    const float scale = masterGainCur * 0.25f * ampGain;

    // Sub sine (follows the root note + glide) and click.
    float extra = 0.0f;

    if (subLevel > 0.0f)
    {
        const float targetFreq =
            440.0f
            * std::pow(2.0f, (static_cast<float>(rootNote) - 69.0f) / 12.0f)
            * static_cast<float>(1 << subOctave);

        subFreq += (targetFreq - subFreq) * delaySmoothing;

        subPhase += static_cast<double>(subFreq) / currentSampleRate;

        if (subPhase >= 1.0)
            subPhase -= 1.0;

        extra += 0.5f * subLevel * ampEnv
                 * std::sin(juce::MathConstants<float>::twoPi
                            * static_cast<float>(subPhase));
    }

    if (clickEnv > 0.0001f)
    {
        if (clickLevel > 0.0f)
        {
            const float n = rng.nextFloat() * 2.0f - 1.0f;

            clickLp += clickLpCoef * (n - clickLp);

            extra += 0.5f * clickLevel * clickEnv * clickLp;
        }

        clickEnv *= clickCoef;
    }

    // Anti-aliased soft saturation; dividing by the drive gain keeps quiet
    // signals at the same level, only the louder parts get squashed.
    outL = saturate((l * scale + extra) * driveGainCur, 0) / driveGainCur;
    outR = saturate((r * scale + extra) * driveGainCur, 1) / driveGainCur;

    if (! std::isfinite(outL)) outL = 0.0f;
    if (! std::isfinite(outR)) outR = 0.0f;
}

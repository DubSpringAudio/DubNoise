#include "ResonatorBank.h"

ResonatorBank::ResonatorBank()
{
    // Ableton "Berlin" preset:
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
    }
}

void ResonatorBank::prepare(double sampleRate)
{
    currentSampleRate = sampleRate;

    const int bufferSize =
        static_cast<int>(std::ceil(sampleRate / 20.0)) + 4;

    for (auto& channel : delays)
    {
        for (auto& d : channel)
        {
            d.buffer.assign(static_cast<size_t>(bufferSize), 0.0f);
            d.writePos = 0;
            d.lpState = 0.0f;
        }
    }

    inputFilter.reset();

    updateResonators();
    updateInputFilter();

    for (auto& channel : delays)
        for (auto& d : channel)
            d.currentDelay = d.targetDelay;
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

    inputFilter.reset();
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
        {  0.0f,  7.0f,  7.0f,  3.0f,  3.0f },   // Deep (Berlin)
        {  0.0f,  7.0f, 12.0f, 19.0f, 24.0f },   // Hollow
        {  0.0f,  6.0f, 11.0f, 13.0f, 18.0f },   // Metallic
        { -12.0f, 0.0f,  7.0f, 12.0f, 19.0f },   // Wide
        {  0.0f,  7.0f, 10.0f, 15.0f, 19.0f }    // Dub (m7)
    };

    static const float cents[5][numResonators] =
    {
        {  0.0f, -3.0f,  7.0f, -8.0f, 12.0f },
        {  0.0f, -2.0f,  3.0f, -3.0f,  5.0f },
        {  0.0f,  5.0f, -7.0f,  9.0f, -11.0f },
        { -6.0f,  0.0f,  6.0f, -5.0f,  5.0f },
        {  0.0f, -4.0f,  5.0f, -6.0f,  8.0f }
    };

    static const float levelsDb[5][numResonators] =
    {
        { 0.0f,  0.0f,  0.0f,  0.0f,  0.0f },
        { 0.0f, -2.0f, -3.0f, -5.0f, -8.0f },
        { 0.0f, -1.0f, -2.0f, -3.0f, -4.0f },
        { -2.0f, 0.0f, -1.0f, -3.0f, -5.0f },
        { 0.0f, -1.0f, -3.0f, -4.0f, -6.0f }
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
}

void ResonatorBank::setInputFilter(bool on, int type, float frequencyHz)
{
    type = juce::jlimit(0, 2, type);
    frequencyHz = juce::jlimit(20.0f, 20000.0f, frequencyHz);

    const bool changed =
        type != filterType
        || std::abs(frequencyHz - filterFreq) > 1.0e-3f;

    filterOn = on;

    if (! changed)
        return;

    filterType = type;
    filterFreq = frequencyHz;
    updateInputFilter();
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

void ResonatorBank::updateInputFilter()
{
    const float sr = static_cast<float>(currentSampleRate);
    const float freq = juce::jlimit(20.0f, sr * 0.45f, filterFreq);

    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    switch (filterType)
    {
        case HighPass:
            inputFilter.coefficients =
                Coeffs::makeHighPass(currentSampleRate, freq, 0.707f);
            break;

        case Notch:
            inputFilter.coefficients =
                Coeffs::makeNotch(currentSampleRate, freq, 1.0f);
            break;

        case LowPass:
        default:
            inputFilter.coefficients =
                Coeffs::makeLowPass(currentSampleRate, freq, 0.707f);
            break;
    }
}

void ResonatorBank::updateResonators()
{
    const float sr = static_cast<float>(currentSampleRate);

    // Decay 0..1 -> RT60 from about 0.15 s to 15 s.
    const float rt60 = 0.15f * std::pow(100.0f, decay);

    // Color 0..1: dark -> bright (less damping in the feedback loop).
    dampingCoef = juce::jmap(color, 0.06f, 1.0f);

    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < numResonators; ++i)
        {
            auto& d = delays[static_cast<size_t>(ch)][static_cast<size_t>(i)];

            const float frequency = juce::jlimit(
                20.0f,
                sr * 0.45f,
                calculateFrequency(ch, i));

            d.targetDelay = sr / frequency;

            const float delaySeconds = d.targetDelay / sr;

            const float g = juce::jlimit(
                0.0f,
                0.998f,
                std::pow(10.0f, -3.0f * delaySeconds / rt60));

            d.feedback = g;
            d.inputGain = std::sqrt(1.0f - g * g);
        }
    }
}

float ResonatorBank::processDelay(Delay& d, float input)
{
    const int size = static_cast<int>(d.buffer.size());

    if (size < 8)
        return 0.0f;

    d.currentDelay += (d.targetDelay - d.currentDelay) * delaySmoothing;

    float readPos = static_cast<float>(d.writePos) - d.currentDelay;

    if (readPos < 0.0f)
        readPos += static_cast<float>(size);

    int i0 = static_cast<int>(readPos);
    const float frac = readPos - static_cast<float>(i0);

    if (i0 >= size)
        i0 -= size;

    int i1 = i0 + 1;

    if (i1 >= size)
        i1 = 0;

    const float delayed =
        d.buffer[static_cast<size_t>(i0)] * (1.0f - frac)
        + d.buffer[static_cast<size_t>(i1)] * frac;

    d.lpState += dampingCoef * (delayed - d.lpState);

    d.buffer[static_cast<size_t>(d.writePos)] =
        input * d.inputGain + d.feedback * d.lpState;

    if (++d.writePos >= size)
        d.writePos = 0;

    return delayed;
}

void ResonatorBank::processStereo(float input, float& outL, float& outR)
{
    const float x = filterOn ? inputFilter.processSample(input) : input;

    float l = 0.0f;
    float r = 0.0f;

    for (int i = 0; i < numResonators; ++i)
    {
        const float level = levels[static_cast<size_t>(i)];

        l += processDelay(delays[0][static_cast<size_t>(i)], x) * level;
        r += processDelay(delays[1][static_cast<size_t>(i)], x) * level;
    }

    const float scale = masterGain * 0.25f;

    outL = std::tanh(l * scale);
    outR = std::tanh(r * scale);
}

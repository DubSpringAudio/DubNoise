#include "ResonatorBank.h"

ResonatorBank::ResonatorBank()
{
    // Initial voicing inspired by the intended Deep sound.
    const std::array<float, numResonators> defaultPitches
    {
        7.0f, 7.0f, 3.0f, 3.0f, 12.0f
    };

    const std::array<float, numResonators> defaultLevelsDb
    {
        0.0f, -3.0f, 7.0f, -8.0f, 12.0f
    };

    for (int i = 0; i < numResonators; ++i)
    {
        resonators[i].pitchOffset = defaultPitches[i];

        resonators[i].level =
            juce::Decibels::decibelsToGain(defaultLevelsDb[i]);
    }
}

void ResonatorBank::prepare(double sampleRate)
{
    currentSampleRate = sampleRate;

    // Longest delay needed = lowest frequency (20 Hz).
    const int bufferSize =
        static_cast<int>(std::ceil(sampleRate / 20.0)) + 4;

    for (auto& r : resonators)
    {
        r.buffer.assign(static_cast<size_t>(bufferSize), 0.0f);
        r.writePos = 0;
        r.lpState = 0.0f;
    }

    updateResonators();

    // Start from the target delay, no glide at load time.
    for (auto& r : resonators)
        r.currentDelay = r.targetDelay;
}

void ResonatorBank::reset()
{
    for (auto& r : resonators)
    {
        std::fill(r.buffer.begin(), r.buffer.end(), 0.0f);
        r.writePos = 0;
        r.lpState = 0.0f;
    }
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

    resonators[index].pitchOffset =
        juce::jlimit(-48.0f, 48.0f, semitones);

    updateResonators();
}

void ResonatorBank::setResonatorLevel(int index, float newLevel)
{
    if (index < 0 || index >= numResonators)
        return;

    resonators[index].level =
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

float ResonatorBank::calculateFrequency(int index) const
{
    const float midiNote =
        static_cast<float>(rootNote) +
        resonators[static_cast<size_t>(index)].pitchOffset;

    return 440.0f * std::pow(
        2.0f,
        (midiNote - 69.0f) / 12.0f);
}

// Only touches plain numbers: no memory allocation, safe on the audio thread.
void ResonatorBank::updateResonators()
{
    const float sr = static_cast<float>(currentSampleRate);

    // Decay 0..1 -> RT60 from about 0.15 s to 15 s.
    const float rt60 = 0.15f * std::pow(100.0f, decay);

    // Color 0..1: dark -> bright (less damping in the feedback loop).
    dampingCoef = juce::jmap(color, 0.06f, 1.0f);

    for (int i = 0; i < numResonators; ++i)
    {
        auto& r = resonators[static_cast<size_t>(i)];

        const float frequency = juce::jlimit(
            20.0f,
            sr * 0.45f,
            calculateFrequency(i));

        r.targetDelay = sr / frequency;

        const float delaySeconds = r.targetDelay / sr;

        // Feedback so that the loop decays 60 dB in rt60 seconds.
        const float g = juce::jlimit(
            0.0f,
            0.998f,
            std::pow(10.0f, -3.0f * delaySeconds / rt60));

        r.feedback = g;
        r.inputGain = std::sqrt(1.0f - g * g);
    }
}

float ResonatorBank::processSample(float input)
{
    float output = 0.0f;

    for (auto& r : resonators)
    {
        const int size = static_cast<int>(r.buffer.size());

        if (size < 8)
            return 0.0f;

        // Glide towards the target delay (also a nice dub-style pitch slide).
        r.currentDelay +=
            (r.targetDelay - r.currentDelay) * delaySmoothing;

        // Fractional read position (linear interpolation).
        float readPos = static_cast<float>(r.writePos) - r.currentDelay;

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
            r.buffer[static_cast<size_t>(i0)] * (1.0f - frac)
            + r.buffer[static_cast<size_t>(i1)] * frac;

        // One-pole lowpass in the feedback path = Color.
        r.lpState += dampingCoef * (delayed - r.lpState);

        r.buffer[static_cast<size_t>(r.writePos)] =
            input * r.inputGain + r.feedback * r.lpState;

        if (++r.writePos >= size)
            r.writePos = 0;

        output += delayed * r.level;
    }

    output *= masterGain * 0.25f;

    // Soft clip so high decay + high levels never blow up.
    return std::tanh(output);
}

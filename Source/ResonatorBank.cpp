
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

    for (auto& resonator : resonators)
        resonator.filter.reset();

    updateResonators();
}

void ResonatorBank::reset()
{
    for (auto& resonator : resonators)
        resonator.filter.reset();
}

void ResonatorBank::setRootNote(int midiNote)
{
    rootNote = juce::jlimit(0, 127, midiNote);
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
    decay = juce::jlimit(0.0f, 1.0f, newDecay);
    updateResonators();
}

void ResonatorBank::setColor(float newColor)
{
    color = juce::jlimit(0.0f, 1.0f, newColor);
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
        resonators[index].pitchOffset;

    return 440.0f * std::pow(
        2.0f,
        (midiNote - 69.0f) / 12.0f);
}

void ResonatorBank::updateResonators()
{
    const float safeSampleRate =
        static_cast<float>(currentSampleRate);

    const float q =
        1.0f + decay * 22.0f + color * 8.0f;

    for (int i = 0; i < numResonators; ++i)
    {
        auto& resonator = resonators[i];

        const float frequency = juce::jlimit(
            20.0f,
            safeSampleRate * 0.45f,
            calculateFrequency(i));

        resonator.frequency = frequency;

        resonator.filter.coefficients =
            juce::dsp::IIR::Coefficients<float>::makeBandPass(
                currentSampleRate,
                frequency,
                q);
    }
}

float ResonatorBank::processSample(float input)
{
    float output = 0.0f;

    for (auto& resonator : resonators)
    {
        const float filtered =
            resonator.filter.processSample(input);

        output += filtered * resonator.level;
    }

    output *= masterGain * 0.2f;

    return output;
}

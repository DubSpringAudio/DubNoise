
#pragma once

#include <JuceHeader.h>
#include <array>

class ResonatorBank
{
public:
    static constexpr int numResonators = 5;

    ResonatorBank();

    void prepare(double sampleRate);
    void reset();

    void setRootNote(int midiNote);

    void setPitchOffset(int index, float semitones);
    void setResonatorLevel(int index, float level);

    void setDecay(float decay);
    void setColor(float color);
    void setMasterGain(float gainDb);

    float processSample(float input);

private:
    struct Resonator
    {
        juce::dsp::IIR::Filter<float> filter;

        float pitchOffset = 0.0f;
        float level = 1.0f;

        float frequency = 55.0f;
    };

    std::array<Resonator, numResonators> resonators;

    double currentSampleRate = 44100.0;

    int rootNote = 31;

    float decay = 0.77f;
    float color = 0.857f;
    float masterGain = 1.0f;

    void updateResonators();
    float calculateFrequency(int index) const;
};

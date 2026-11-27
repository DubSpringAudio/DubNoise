#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>

// Comb-filter resonator bank (Ableton Resonator style):
// delay line + feedback + lowpass damping in the feedback path.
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
        std::vector<float> buffer;
        int writePos = 0;

        float pitchOffset = 0.0f;
        float level = 1.0f;

        float targetDelay = 100.0f;   // in samples
        float currentDelay = 100.0f;  // smoothed, avoids clicks on note change

        float feedback = 0.9f;
        float inputGain = 0.4f;
        float lpState = 0.0f;
    };

    std::array<Resonator, numResonators> resonators;

    double currentSampleRate = 44100.0;

    int rootNote = 31;

    float decay = 0.77f;
    float color = 0.857f;
    float masterGain = 1.0f;

    float dampingCoef = 1.0f;
    float delaySmoothing = 0.002f;

    void updateResonators();
    float calculateFrequency(int index) const;
};

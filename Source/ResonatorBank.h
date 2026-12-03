#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>

// Comb-filter resonator bank (Ableton Resonator style), stereo, with input filter.
class ResonatorBank
{
public:
    static constexpr int numResonators = 5;

    enum FilterType
    {
        LowPass = 0,
        HighPass = 1,
        Notch = 2
    };

    ResonatorBank();

    void prepare(double sampleRate);
    void reset();

    void setRootNote(int midiNote);

    void setPitchOffset(int index, float semitones);
    void setResonatorLevel(int index, float level);

    void setDecay(float decay);
    void setColor(float color);
    void setMasterGain(float gainDb);

    // 0..1: detune between left and right bank = stereo width
    void setWidth(float newWidth);
    // 0 Deep (Berlin), 1 Hollow, 2 Metallic, 3 Wide, 4 Dub, 5 Custom
    void setVoicing(int index);

    // Input filter: on/off, type (0 low, 1 high, 2 notch), frequency in Hz
    void setInputFilter(bool on, int type, float frequencyHz);

    void processStereo(float input, float& outL, float& outR);

private:
    struct Delay
    {
        std::vector<float> buffer;
        int writePos = 0;

        float targetDelay = 100.0f;   // samples
        float currentDelay = 100.0f;  // smoothed

        float feedback = 0.9f;
        float inputGain = 0.4f;
        float lpState = 0.0f;
    };

    std::array<std::array<Delay, numResonators>, 2> delays;

    std::array<float, numResonators> pitchOffsets {};  // semitones
    std::array<float, numResonators> fineCents {};     // fine tune in cents
    std::array<float, numResonators> levels {};

    juce::dsp::IIR::Filter<float> inputFilter;
    bool filterOn = true;
    int filterType = HighPass;
    float filterFreq = 50.0f;

    double currentSampleRate = 44100.0;

    int rootNote = 32;

    float decay = 0.77f;
    float color = 0.857f;
    float masterGain = 1.0f;
    float width = 1.0f;
    int voicing = 0;

    float dampingCoef = 1.0f;
    float delaySmoothing = 0.002f;

    // Detune per side at width = 1 (semitones). 0.06 = 6 cents each way.
    static constexpr float maxDetuneSemitones = 0.06f;

    void updateResonators();
    void updateInputFilter();
    float calculateFrequency(int channel, int index) const;
    float processDelay(Delay& d, float input);
};

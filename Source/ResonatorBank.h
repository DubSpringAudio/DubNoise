#pragma once

#include <JuceHeader.h>
#include "Envelope.h"
#include <array>
#include <vector>

// Comb-filter resonator bank (Ableton Resonator style), stereo,
// with a modulatable input filter (LFO + filter envelope), voicings,
// tempo-synced LFO, tape style wow / flutter / drive, glide,
// and a sub + click layer.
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

    enum LfoShape
    {
        Sine = 0,
        Triangle,
        Square,
        Saw,
        Random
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

    // LFO: shape, tempo sync on/off, free rate (Hz), cycle length in beats
    // (used when sync is on), depth to amplitude (0..1), depth to filter (0..1)
    void setLfo(int shape,
                bool sync,
                float rateHz,
                float cycleBeats,
                float ampDepth,
                float filterDepth);

    // Tape: wow, flutter and drive, all 0..1 (0 = off)
    void setTape(float wow, float flutter, float drive);

    // 0..1: how slowly the resonators glide between notes (0 = fast)
    void setGlide(float amount);

    // Sub sine and click layer (instrument mode): level 0..1, sub octave 0..2
    void setSub(float level, int octave);
    void setClick(float level, float tone);

    // Same ADSR as the amplitude envelope (drives the sub)
    void setAmpEnvelope(float attack,
                        float decay,
                        float sustain,
                        float release);

    // Filter envelope: amount -1..1 (x5 octaves), ADSR times in seconds
    void setFilterEnv(float amount,
                      float attack,
                      float decay,
                      float sustain,
                      float release);

    // Note events trigger the envelopes and the click
    void noteOn();
    void noteOff();

    // Call once per block with the host tempo and position
    void setHostInfo(double bpm, double ppq, bool playing);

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
    std::array<float, numResonators> fineCents {};     // cents
    std::array<float, numResonators> levels {};

    // Input filter (own state variable filter, cheap to modulate)
    bool filterOn = true;
    int filterType = LowPass;
    float filterFreq = 86.647f;

    float svfIc1 = 0.0f;
    float svfIc2 = 0.0f;
    float svfA1 = 0.0f;
    float svfA2 = 0.0f;
    float svfA3 = 0.0f;
    float svfK = 1.4142f;
    int svfCounter = 0;

    // Filter envelope
    CurvedEnvelope filterEnvelope;
    float filterEnvAmount = 0.0f;

    // Amp envelope copy (for the sub), sub oscillator, click
    CurvedEnvelope ampEnvelope;
    float subLevel = 0.0f;
    int subOctave = 0;
    float subFreq = 40.0f;
    double subPhase = 0.0;

    float clickLevel = 0.0f;
    float clickEnv = 0.0f;
    float clickCoef = 0.99f;
    float clickLp = 0.0f;
    float clickLpCoef = 0.5f;

    // LFO
    int lfoShape = Triangle;
    bool lfoSync = true;
    float lfoRateHz = 1.0f;
    float lfoCycleBeats = 0.5f;
    float lfoAmpDepth = 0.0f;
    float lfoFilterDepth = 0.0f;

    double hostBpm = 120.0;
    double lfoPhase = 0.0;
    float lfoSmoothed = 0.0f;
    float lfoSlew = 0.01f;
    float randomValue = 0.0f;
    juce::Random rng;

    // Tape
    float wowDepth = 0.0f;
    float flutterDepth = 0.0f;
    float driveGain = 1.0f;
    double wowPhase = 0.0;
    double flutterPhase1 = 0.0;
    double flutterPhase2 = 0.0;

    double currentSampleRate = 44100.0;

    int rootNote = 30;

    float decay = 0.77f;
    float color = 0.857f;
    float masterGain = 1.0f;
    float width = 1.0f;
    int voicing = 0;

    float dampingCoef = 1.0f;
    float delaySmoothing = 0.002f;
    float glideAmount = -1.0f;

    // Detune per side at width = 1 (semitones). 0.06 = 6 cents each way.
    static constexpr float maxDetuneSemitones = 0.06f;

    void updateResonators();
    void updateInputFilter();
    void updateSvf(float frequency);
    float processInputFilter(float x);
    float nextLfo();
    float calculateFrequency(int channel, int index) const;
    float processDelay(Delay& d, float input, float delayMult);
};

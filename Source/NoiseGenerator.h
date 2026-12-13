
#pragma once

#include <JuceHeader.h>
#include <cstdint>

class NoiseGenerator
{
public:
    enum class NoiseType
    {
        White = 0,
        Pink,
        Brown
    };

    NoiseGenerator();

    void prepare(double sampleRate);
    void reset();

    void setNoiseType(NoiseType newType);
    void setLevel(float newLevel);

    float processSample();

private:
    NoiseType noiseType = NoiseType::White;

    double currentSampleRate = 44100.0;

    float level = 0.5f;
    float levelCur = 0.5f;
    float levelSmooth = 0.01f;

    uint32_t randomState = 0x12345678u;

    float pinkState[7] = {};

    float brownState = 0.0f;

    float generateWhiteNoise();
    float generatePinkNoise();
    float generateBrownNoise();
};

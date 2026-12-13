
#include "NoiseGenerator.h"

NoiseGenerator::NoiseGenerator()
{
    reset();
}

void NoiseGenerator::prepare(double sampleRate)
{
    currentSampleRate = sampleRate;
    // About 8 ms, so the Noise knob and automation don't zipper.
    levelSmooth = 1.0f - std::exp(
        -1.0f / (0.008f * static_cast<float>(sampleRate)));
    reset();
}

void NoiseGenerator::reset()
{
    for (auto& value : pinkState)
        value = 0.0f;

    brownState = 0.0f;

    randomState = 0x12345678u;
    levelCur = level;
}

void NoiseGenerator::setNoiseType(NoiseType newType)
{
    noiseType = newType;
}

void NoiseGenerator::setLevel(float newLevel)
{
    level = juce::jlimit(0.0f, 1.0f, newLevel);
}

float NoiseGenerator::generateWhiteNoise()
{
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;

    // Top 24 bits sit on the float mantissa: uniform, no low-bit junk.
    const float u = static_cast<float>(randomState >> 8) * (1.0f / 16777216.0f);

    return u * 2.0f - 1.0f;
}

float NoiseGenerator::generatePinkNoise()
{
    const float white = generateWhiteNoise();

    pinkState[0] = 0.99886f * pinkState[0] + white * 0.0555179f;
    pinkState[1] = 0.99332f * pinkState[1] + white * 0.0750759f;
    pinkState[2] = 0.96900f * pinkState[2] + white * 0.1538520f;
    pinkState[3] = 0.86650f * pinkState[3] + white * 0.3104856f;
    pinkState[4] = 0.55000f * pinkState[4] + white * 0.5329522f;
    pinkState[5] = -0.7616f * pinkState[5] - white * 0.0168980f;

    const float pink =
        pinkState[0] +
        pinkState[1] +
        pinkState[2] +
        pinkState[3] +
        pinkState[4] +
        pinkState[5] +
        pinkState[6] +
        white * 0.5362f;

    pinkState[6] = white * 0.115926f;

    // 0.102 keeps the previous loudness after Kellet's b6 term is restored.
    return pink * 0.102f;
}

float NoiseGenerator::generateBrownNoise()
{
    const float white = generateWhiteNoise();

    brownState += white * 0.02f;

    brownState *= 0.9995f;

    brownState = juce::jlimit(-1.0f, 1.0f, brownState);

    return brownState;
}

float NoiseGenerator::processSample()
{
    float sample = 0.0f;

    switch (noiseType)
    {
        case NoiseType::White:
            sample = generateWhiteNoise();
            break;

        case NoiseType::Pink:
            sample = generatePinkNoise();
            break;

        case NoiseType::Brown:
            sample = generateBrownNoise();
            break;
    }

    levelCur += levelSmooth * (level - levelCur);

    return sample * levelCur;
}

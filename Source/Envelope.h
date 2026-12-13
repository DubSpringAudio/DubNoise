#pragma once

#include <JuceHeader.h>

// Analog style ADSR: overshooting exponential attack, exponential
// decay and release. Same interface as juce::ADSR.
class CurvedEnvelope
{
public:
    struct Parameters
    {
        float attack = 0.1f;
        float decay = 0.1f;
        float sustain = 1.0f;
        float release = 0.1f;
    };

    void setSampleRate(double newSampleRate)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        recalculate();
    }

    void setParameters(const Parameters& newParameters)
    {
        params = newParameters;
        recalculate();
    }

    void reset()
    {
        state = State::Idle;
        level = 0.0f;
    }

    // Starts from the current level, so retriggering never clicks.
    void noteOn()
    {
        state = State::Attack;
    }

    void noteOff()
    {
        if (state != State::Idle)
            state = State::Release;
    }

    bool isActive() const
    {
        return state != State::Idle;
    }

    float getNextSample()
    {
        switch (state)
        {
            case State::Idle:
                return 0.0f;

            case State::Attack:
                level = attackTarget + (level - attackTarget) * attackCoef;

                if (level >= 1.0f)
                {
                    level = 1.0f;
                    state = State::Decay;
                }
                break;

            case State::Decay:
                level = sustainLevel + (level - sustainLevel) * decayCoef;

                if (std::abs(level - sustainLevel) < 1.0e-4f)
                {
                    level = sustainLevel;
                    state = State::Sustain;
                }
                break;

            case State::Sustain:
                // Glide to a changed sustain value instead of jumping.
                level += (sustainLevel - level) * 0.002f;
                break;

            case State::Release:
                level *= releaseCoef;

                if (level < 1.0e-5f)
                {
                    level = 0.0f;
                    state = State::Idle;
                }
                break;
        }

        return level;
    }

private:
    enum class State
    {
        Idle,
        Attack,
        Decay,
        Sustain,
        Release
    };

    void recalculate()
    {
        const float sr = static_cast<float>(sampleRate);

        const float attackSamples = juce::jmax(1.0f, params.attack * sr);
        const float decaySamples = juce::jmax(1.0f, params.decay * sr);
        const float releaseSamples = juce::jmax(1.0f, params.release * sr);

        // The attack aims above 1.0 and is cut when it reaches 1.0,
        // which gives the typical analog curve.
        attackCoef = std::pow(
            1.0f - 1.0f / attackTarget,
            1.0f / attackSamples);

        // Decay and release fall 60 dB in the set time.
        decayCoef = std::pow(0.001f, 1.0f / decaySamples);
        releaseCoef = std::pow(0.001f, 1.0f / releaseSamples);

        sustainLevel = juce::jlimit(0.0f, 1.0f, params.sustain);
    }

    static constexpr float attackTarget = 1.3f;

    Parameters params;
    State state = State::Idle;

    double sampleRate = 44100.0;

    float level = 0.0f;
    float sustainLevel = 1.0f;
    float attackCoef = 0.99f;
    float decayCoef = 0.999f;
    float releaseCoef = 0.999f;
};

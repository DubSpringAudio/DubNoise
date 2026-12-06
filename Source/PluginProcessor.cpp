#include "PluginProcessor.h"
#include "PluginEditor.h"

#ifndef DUBNOISE_IS_FX
#define DUBNOISE_IS_FX 0
#endif

namespace
{
    juce::AudioProcessorValueTreeState::ParameterLayout
    createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "noiseType", 1 },
            "Noise Type",
            juce::StringArray { "White", "Pink", "Brown" },
            0));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "noiseLevel", 1 },
            "Noise Level",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.5f));

        // Default 32 = G#1 (49 Hz = 31, G#1 = 32 in the usual C4 = 60 naming)
        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { "rootNote", 1 },
            "Root Note",
            24, 84, 32));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "decay", 1 },
            "Resonator Decay",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.77f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "color", 1 },
            "Resonator Color",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.857f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "masterGain", 1 },
            "Master Gain",
            juce::NormalisableRange<float>(-24.0f, 12.0f),
            5.24f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "attack", 1 },
            "Attack",
            juce::NormalisableRange<float>(0.001f, 5.0f, 0.001f, 0.4f),
            0.02f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "envDecay", 1 },
            "Envelope Decay",
            juce::NormalisableRange<float>(0.01f, 5.0f, 0.001f, 0.4f),
            0.8f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "sustain", 1 },
            "Sustain",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.7f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "release", 1 },
            "Release",
            juce::NormalisableRange<float>(0.01f, 10.0f, 0.001f, 0.4f),
            1.5f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "mix", 1 },
            "Mix",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.49f));

        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "voicing", 1 },
            "Voicing",
            juce::StringArray {
                "Deep", "Hollow", "Metallic",
                "Wide", "Dub", "Custom"
            },
            0));

        // --- Stereo width + input filter ---

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "width", 1 },
            "Width",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            1.0f));

        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "filterOn", 1 },
            "Filter On",
            true));

        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "filterType", 1 },
            "Filter Type",
            juce::StringArray { "Low", "High", "Notch" },
            1));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "filterFreq", 1 },
            "Filter Frequency",
            juce::NormalisableRange<float>(20.0f, 5000.0f, 0.0f, 0.4f),
            50.0f));

        // --- Transpose (MIDI notes, instrument mode) ---

        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { "transpose", 1 },
            "Transpose",
            -36, 36, -12));

        // --- LFO ---

        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "lfoShape", 1 },
            "LFO Shape",
            juce::StringArray { "Sine", "Triangle", "Square", "Saw", "Random" },
            0));

        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "lfoSync", 1 },
            "LFO Sync",
            true));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "lfoRate", 1 },
            "LFO Rate",
            juce::NormalisableRange<float>(0.05f, 20.0f, 0.0f, 0.4f),
            1.0f));

        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "lfoDiv", 1 },
            "LFO Division",
            juce::StringArray {
                "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8",
                "1/16", "1/32", "1/4T", "1/8T", "1/16T",
                "1/4.", "1/8.", "1/16."
            },
            5));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "lfoToAmp", 1 },
            "LFO to Amp",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "lfoToFilter", 1 },
            "LFO to Filter",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        // --- Tape ---

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "wow", 1 },
            "Wow",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "flutter", 1 },
            "Flutter",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "drive", 1 },
            "Drive",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        return layout;
    }
}

DubNoiseAudioProcessor::DubNoiseAudioProcessor()
#if DUBNOISE_IS_FX
    : juce::AudioProcessor(
        BusesProperties()
            .withInput("Input", juce::AudioChannelSet::stereo(), true)
            .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
#else
    : juce::AudioProcessor(
        BusesProperties()
            .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
#endif
      parameters(*this, nullptr, "DUBNOISE_PARAMETERS",
                 createParameterLayout())
{
}

void DubNoiseAudioProcessor::prepareToPlay(
    double sampleRate,
    int samplesPerBlock)
{
    ju

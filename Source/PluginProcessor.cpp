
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

        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { "rootNote", 1 },
            "Root Note",
            24, 84, 31));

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
            0.0f));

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
            0.5f));

        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "voicing", 1 },
            "Voicing",
            juce::StringArray {
                "Deep", "Hollow", "Metallic",
                "Wide", "Dub", "Custom"
            },
            0));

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
    juce::ignoreUnused(samplesPerBlock);

    noiseGenerator.prepare(sampleRate);
    resonatorBank.prepare(sampleRate);

    amplitudeEnvelope.setSampleRate(sampleRate);

    updateParameters();

#if DUBNOISE_IS_FX
    amplitudeEnvelope.reset();
    isNoteActive = true;
#else
    amplitudeEnvelope.reset();
    isNoteActive = false;
#endif
}

void DubNoiseAudioProcessor::releaseResources()
{
    amplitudeEnvelope.reset();
    resonatorBank.reset();
    noiseGenerator.reset();
}

bool DubNoiseAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    if (output != juce::AudioChannelSet::mono()
        && output != juce::AudioChannelSet::stereo())
        return false;

#if DUBNOISE_IS_FX
    const auto input = layouts.getMainInputChannelSet();

    return input == output;
#else
    return true;
#endif
}

void DubNoiseAudioProcessor::updateParameters()
{
    const auto getValue = [this](const char* id)
    {
        return parameters.getRawParameterValue(id)->load();
    };

    const int noiseType = static_cast<int>(getValue("noiseType"));

    noiseGenerator.setNoiseType(
        static_cast<NoiseGenerator::NoiseType>(
            juce::jlimit(0, 2, noiseType)));

    noiseLevel = getValue("noiseLevel");
    noiseGenerator.setLevel(noiseLevel);

    resonatorBank.setRootNote(
        static_cast<int>(getValue("rootNote")));

    resonatorBank.setDecay(getValue("decay"));
    resonatorBank.setColor(getValue("color"));
    resonatorBank.setMasterGain(getValue("masterGain"));

    envelopeParameters.attack = getValue("attack");
    envelopeParameters.decay = getValue("envDecay");
    envelopeParameters.sustain = getValue("sustain");
    envelopeParameters.release = getValue("release");

    amplitudeEnvelope.setParameters(envelopeParameters);
}

void DubNoiseAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    updateParameters();

#if !DUBNOISE_IS_FX
    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();

        if (message.isNoteOn())
        {
            currentMidiNote = message.getNoteNumber();
            resonatorBank.setRootNote(currentMidiNote);

            amplitudeEnvelope.noteOn();
            isNoteActive = true;
        }
        else if (message.isNoteOff()
                 && message.getNoteNumber() == currentMidiNote)
        {
            amplitudeEnvelope.noteOff();
            isNoteActive = false;
        }
    }
#endif

    midiMessages.clear();

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    const float mix = parameters.getRawParameterValue("mix")->load();

    juce::AudioBuffer<float> dryBuffer;

#if DUBNOISE_IS_FX
    dryBuffer.makeCopyOf(buffer);
#endif

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float dryInput = 0.0f;

#if DUBNOISE_IS_FX
        for (int channel = 0; channel < numChannels; ++channel)
            dryInput += dryBuffer.getSample(channel, sample);

        dryInput /= static_cast<float>(numChannels);
#endif

        float envelope = 1.0f;

#if !DUBNOISE_IS_FX
        envelope = amplitudeEnvelope.getNextSample();
#endif

        const float noise = noiseGenerator.processSample() * envelope;

        const float resonatorInput = dryInput + noise;

        const float wet = resonatorBank.processSample(resonatorInput);

#if DUBNOISE_IS_FX
        const float output = dryInput * (1.0f - mix) + wet * mix;
#else
        const float output = wet;
#endif

        for (int channel = 0; channel < numChannels; ++channel)
            buffer.setSample(channel, sample, output);
    }
}

juce::AudioProcessorEditor*
DubNoiseAudioProcessor::createEditor()
{
    return new DubNoiseAudioProcessorEditor(*this);
}

bool DubNoiseAudioProcessor::hasEditor() const
{
    return true;
}

const juce::String DubNoiseAudioProcessor::getName() const
{
#if DUBNOISE_IS_FX
    return "DUBNOISE FX";
#else
    return "DUBNOISE";
#endif
}

bool DubNoiseAudioProcessor::acceptsMidi() const
{
#if DUBNOISE_IS_FX
    return false;
#else
    return true;
#endif
}

bool DubNoiseAudioProcessor::producesMidi() const
{
    return false;
}

bool DubNoiseAudioProcessor::isMidiEffect() const
{
    return false;
}

double DubNoiseAudioProcessor::getTailLengthSeconds() const
{
    return 10.0;
}

int DubNoiseAudioProcessor::getNumPrograms()
{
    return 1;
}

int DubNoiseAudioProcessor::getCurrentProgram()
{
    return 0;
}

void DubNoiseAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String DubNoiseAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void DubNoiseAudioProcessor::changeProgramName(
    int index,
    const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void DubNoiseAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();

    std::unique_ptr<juce::XmlElement> xml(
        state.createXml());

    copyXmlToBinary(*xml, destData);
}

void DubNoiseAudioProcessor::setStateInformation(
    const void* data,
    int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(
        getXmlFromBinary(data, sizeInBytes));

    if (xml != nullptr
        && xml->hasTagName(parameters.state.getType()))
    {
        parameters.replaceState(
            juce::ValueTree::fromXml(*xml));

        updateParameters();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DubNoiseAudioProcessor();
}

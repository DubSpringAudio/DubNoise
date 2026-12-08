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

        // FX mode root note (instrument mode follows MIDI + Transpose)
        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { "rootNote", 1 },
            "Root Note",
            24, 84, 30));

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
            3.512f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "attack", 1 },
            "Attack",
            juce::NormalisableRange<float>(0.001f, 5.0f, 0.001f, 0.4f),
            0.02f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "envDecay", 1 },
            "Envelope Decay",
            juce::NormalisableRange<float>(0.01f, 5.0f, 0.001f, 0.4f),
            3.195f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "sustain", 1 },
            "Sustain",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "release", 1 },
            "Release",
            juce::NormalisableRange<float>(0.01f, 10.0f, 0.001f, 0.4f),
            0.063f));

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
            0));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "filterFreq", 1 },
            "Filter Frequency",
            juce::NormalisableRange<float>(20.0f, 5000.0f, 0.0f, 0.4f),
            86.647f));

        // --- Transpose (MIDI notes, instrument mode) ---

        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { "transpose", 1 },
            "Transpose",
            -36, 36, -19));

        // --- LFO ---

        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "lfoShape", 1 },
            "LFO Shape",
            juce::StringArray { "Sine", "Triangle", "Square", "Saw", "Random" },
            1));

        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "lfoSync", 1 },
            "LFO Sync",
            true));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "lfoRate", 1 },
            "LFO Rate",
            juce::NormalisableRange<float>(0.05f, 20.0f, 0.0f, 0.4f),
            7.044f));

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
            0.0274f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "lfoToFilter", 1 },
            "LFO to Filter",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.534f));

        // --- Tape ---

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "wow", 1 },
            "Wow",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.589f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "flutter", 1 },
            "Flutter",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.548f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "drive", 1 },
            "Drive",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.575f));

        // --- Glide ---

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "glide", 1 },
            "Glide",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        // --- Filter envelope ---

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "fenvAmount", 1 },
            "Filter Env Amount",
            juce::NormalisableRange<float>(-1.0f, 1.0f),
            0.0f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "fenvAttack", 1 },
            "Filter Env Attack",
            juce::NormalisableRange<float>(0.001f, 5.0f, 0.001f, 0.4f),
            0.005f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "fenvDecay", 1 },
            "Filter Env Decay",
            juce::NormalisableRange<float>(0.01f, 5.0f, 0.001f, 0.4f),
            0.6f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "fenvSustain", 1 },
            "Filter Env Sustain",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "fenvRelease", 1 },
            "Filter Env Release",
            juce::NormalisableRange<float>(0.01f, 10.0f, 0.001f, 0.4f),
            0.3f));
        // --- Sub + click layer ---

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "subLevel", 1 },
            "Sub Level",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { "subOct", 1 },
            "Sub Octave",
            juce::StringArray { "Root", "+1 Oct", "+2 Oct" },
            0));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "click", 1 },
            "Click",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.0f));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "clickTone", 1 },
            "Click Tone",
            juce::NormalisableRange<float>(0.0f, 1.0f),
            0.5f));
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
}void DubNoiseAudioProcessor::prepareToPlay(
    double sampleRate,
    int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    noiseGenerator.prepare(sampleRate);
    resonatorBank.prepare(sampleRate);

    amplitudeEnvelope.setSampleRate(sampleRate);

    updateParameters();

    // Start from the Root Note parameter in both modes
    // (instrument mode then follows MIDI notes).
    resonatorBank.setRootNote(
        static_cast<int>(parameters.getRawParameterValue("rootNote")->load()));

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

#if DUBNOISE_IS_FX
    // In instrument mode the root note comes from MIDI.
    resonatorBank.setRootNote(
        static_cast<int>(getValue("rootNote")));
#endif

    resonatorBank.setDecay(getValue("decay"));
    resonatorBank.setColor(getValue("color"));
    resonatorBank.setMasterGain(getValue("masterGain"));
    resonatorBank.setWidth(getValue("width"));

    resonatorBank.setVoicing(static_cast<int>(getValue("voicing")));

    resonatorBank.setInputFilter(
        getValue("filterOn") > 0.5f,
        static_cast<int>(getValue("filterType")),
        getValue("filterFreq"));

    static const float cycleBeatsTable[] =
    {
        16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f,
        2.0f / 3.0f, 1.0f / 3.0f, 1.0f / 6.0f,
        1.5f, 0.75f, 0.375f
    };

    const int division = juce::jlimit(
        0, 13, static_cast<int>(getValue("lfoDiv")));

    resonatorBank.setLfo(
        static_cast<int>(getValue("lfoShape")),
        getValue("lfoSync") > 0.5f,
        getValue("lfoRate"),
        cycleBeatsTable[division],
        getValue("lfoToAmp"),
        getValue("lfoToFilter"));

    resonatorBank.setTape(
        getValue("wow"),
        getValue("flutter"),
        getValue("drive"));

    resonatorBank.setGlide(getValue("glide"));

    resonatorBank.setFilterEnv(
        getValue("fenvAmount"),
        getValue("fenvAttack"),
        getValue("fenvDecay"),
        getValue("fenvSustain"),
        getValue("fenvRelease"));
        resonatorBank.setAmpEnvelope(
        getValue("attack"),
        getValue("envDecay"),
        getValue("sustain"),
        getValue("release"));

    resonatorBank.setSub(
        getValue("subLevel"),
        static_cast<int>(getValue("subOct")));

    resonatorBank.setClick(
        getValue("click"),
        getValue("clickTone"));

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

            const int transpose = static_cast<int>(
                parameters.getRawParameterValue("transpose")->load());

            resonatorBank.setRootNote(currentMidiNote + transpose);

            amplitudeEnvelope.noteOn();
            resonatorBank.noteOn();
            isNoteActive = true;
        }
        else if (message.isNoteOff()
                 && message.getNoteNumber() == currentMidiNote)
        {
            amplitudeEnvelope.noteOff();
            resonatorBank.noteOff();
            isNoteActive = false;
        }
    }
#endif

    midiMessages.clear();

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numChannels < 1)
        return;

    float* left = buffer.getWritePointer(0);
    float* right = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;

    const float mix = parameters.getRawParameterValue("mix")->load();
    juce::ignoreUnused(mix);

    double bpm = 120.0;
    double ppq = 0.0;
    bool playing = false;

    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            if (auto hostBpm = position->getBpm())
                bpm = *hostBpm;

            if (auto hostPpq = position->getPpqPosition())
                ppq = *hostPpq;

            playing = position->getIsPlaying();
        }
    }

    resonatorBank.setHostInfo(bpm, ppq, playing);
    float peak = 0.0f;
    for (int sample = 0; sample < numSamples; ++sample)
    {
        float dryL = 0.0f;
        float dryR = 0.0f;
        float dryInput = 0.0f;

#if DUBNOISE_IS_FX
        dryL = left[sample];
        dryR = right != nullptr ? right[sample] : dryL;
        dryInput = right != nullptr ? 0.5f * (dryL + dryR) : dryL;
#endif

        float envelope = 1.0f;

#if !DUBNOISE_IS_FX
        envelope = amplitudeEnvelope.getNextSample();
#endif

                // Raw noise: the bank decorrelates it for the right channel
        // and applies the envelope itself.
        const float rawNoise = noiseGenerator.processSample();

        float wetL = 0.0f;
        float wetR = 0.0f;

        resonatorBank.processStereo(
            dryInput, rawNoise, envelope, wetL, wetR);

#if DUBNOISE_IS_FX
                peak = juce::jmax(peak, std::abs(outL), std::abs(outR));
        const float outL = dryL * (1.0f - mix) + wetL * mix;
        const float outR = dryR * (1.0f - mix) + wetR * mix;
#else
        const float outL = wetL;
        const float outR = wetR;
#endif

        if (right != nullptr)
        {
            left[sample] = outL;
            right[sample] = outR;
        }
        else
        {
            left[sample] = 0.5f * (outL + outR);
        }
    }
}
    outLevel.store(peak);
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

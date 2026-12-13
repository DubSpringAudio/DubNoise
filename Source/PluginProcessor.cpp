#include "PluginProcessor.h"
#include "PluginEditor.h"

#ifndef DUBNOISE_IS_FX
#define DUBNOISE_IS_FX 0
#endif

namespace
{
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

void addF(Layout& l, const char* id, const char* n, float lo, float hi, float def,
          float step = 0.0f, float skew = 1.0f)
{
    l.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { id, 1 }, n,
        juce::NormalisableRange<float>(lo, hi, step, skew), def));
}

void addC(Layout& l, const char* id, const char* n, juce::StringArray c, int def)
{
    l.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { id, 1 }, n, c, def));
}

void addB(Layout& l, const char* id, const char* n, bool def)
{
    l.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { id, 1 }, n, def));
}

void addI(Layout& l, const char* id, const char* n, int lo, int hi, int def)
{
    l.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { id, 1 }, n, lo, hi, def));
}

Layout createParameterLayout()
{
    Layout l;

    addC(l, "noiseType", "Noise Type", { "White", "Pink", "Brown" }, 0);
    addF(l, "noiseLevel", "Noise Level", 0, 1, 0.5f);
    addI(l, "rootNote", "Root Note", 24, 84, 30);
    addF(l, "decay", "Resonator Decay", 0, 1, 0.77f);
    addF(l, "color", "Resonator Color", 0, 1, 0.857f);
    addF(l, "masterGain", "Master Gain", -24, 12, 3.512f);
    addF(l, "attack", "Attack", 0.001f, 5, 0.02f, 0.001f, 0.4f);
    addF(l, "envDecay", "Envelope Decay", 0.01f, 5, 3.195f, 0.001f, 0.4f);
    addF(l, "sustain", "Sustain", 0, 1, 0);
    addF(l, "release", "Release", 0.01f, 10, 0.063f, 0.001f, 0.4f);
    addF(l, "mix", "Mix", 0, 1, 0.49f);
    addC(l, "voicing", "Voicing",
         { "Deep", "Hollow", "Metallic", "Wide", "Dub", "Custom" }, 0);
    addF(l, "width", "Width", 0, 1, 1);
    addB(l, "filterOn", "Filter On", true);
    addC(l, "filterType", "Filter Type", { "Low", "High", "Notch" }, 0);
    addF(l, "filterFreq", "Filter Frequency", 20, 5000, 86.647f, 0, 0.4f);
    addI(l, "transpose", "Transpose", -36, 36, -19);

    addC(l, "lfoShape", "LFO Shape",
         { "Sine", "Triangle", "Square", "Saw", "Random" }, 1);
    addB(l, "lfoSync", "LFO Sync", true);
    addF(l, "lfoRate", "LFO Rate", 0.05f, 20, 7.044f, 0, 0.4f);
    addC(l, "lfoDiv", "LFO Division",
         { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32",
           "1/4T", "1/8T", "1/16T", "1/4.", "1/8.", "1/16." }, 5);
    addF(l, "lfoToAmp", "LFO to Amp", 0, 1, 0.0274f);
    addF(l, "lfoToFilter", "LFO to Filter", 0, 1, 0.534f);

    addF(l, "wow", "Wow", 0, 1, 0.589f);
    addF(l, "flutter", "Flutter", 0, 1, 0.548f);
    addF(l, "drive", "Drive", 0, 1, 0.575f);
    addF(l, "glide", "Glide", 0, 1, 0);

    addF(l, "fenvAmount", "Filter Env Amount", -1, 1, 0);
    addF(l, "fenvAttack", "Filter Env Attack", 0.001f, 5, 0.005f, 0.001f, 0.4f);
    addF(l, "fenvDecay", "Filter Env Decay", 0.01f, 5, 0.6f, 0.001f, 0.4f);
    addF(l, "fenvSustain", "Filter Env Sustain", 0, 1, 0);
    addF(l, "fenvRelease", "Filter Env Release", 0.01f, 10, 0.3f, 0.001f, 0.4f);

    addF(l, "subLevel", "Sub Level", 0, 1, 0);
    addC(l, "subOct", "Sub Octave", { "Root", "+1 Oct", "+2 Oct" }, 0);
    addF(l, "click", "Click", 0, 1, 0);
    addF(l, "clickTone", "Click Tone", 0, 1, 0.5f);

    return l;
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
      parameters(*this, nullptr, "DUBNOISE_PARAMETERS", createParameterLayout())
{
}

void DubNoiseAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    noiseGenerator.prepare(sampleRate);
    resonatorBank.prepare(sampleRate);
    amplitudeEnvelope.setSampleRate(sampleRate);

    updateParameters();

    // Start from the Root Note parameter (instrument mode then follows MIDI).
    resonatorBank.setRootNote(
        static_cast<int>(parameters.getRawParameterValue("rootNote")->load()));

    amplitudeEnvelope.reset();
    isNoteActive = DUBNOISE_IS_FX != 0;
}

void DubNoiseAudioProcessor::releaseResources()
{
    amplitudeEnvelope.reset();
    resonatorBank.reset();
    noiseGenerator.reset();
}

bool DubNoiseAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    if (output != juce::AudioChannelSet::mono()
        && output != juce::AudioChannelSet::stereo())
        return false;

#if DUBNOISE_IS_FX
    return layouts.getMainInputChannelSet() == output;
#else
    return true;
#endif
}

void DubNoiseAudioProcessor::updateParameters()
{
    const auto v = [this](const char* id)
    {
        return parameters.getRawParameterValue(id)->load();
    };

    noiseGenerator.setNoiseType(static_cast<NoiseGenerator::NoiseType>(
        juce::jlimit(0, 2, static_cast<int>(v("noiseType")))));

    noiseLevel = v("noiseLevel");
    noiseGenerator.setLevel(noiseLevel);

#if DUBNOISE_IS_FX
    // In instrument mode the root note comes from MIDI.
    resonatorBank.setRootNote(static_cast<int>(v("rootNote")));
#endif

    resonatorBank.setDecay(v("decay"));
    resonatorBank.setColor(v("color"));
    resonatorBank.setMasterGain(v("masterGain"));
    resonatorBank.setWidth(v("width"));
    resonatorBank.setVoicing(static_cast<int>(v("voicing")));

    resonatorBank.setInputFilter(v("filterOn") > 0.5f,
                                 static_cast<int>(v("filterType")),
                                 v("filterFreq"));

    static const float cycleBeats[] =
    {
        16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f,
        2.0f / 3.0f, 1.0f / 3.0f, 1.0f / 6.0f, 1.5f, 0.75f, 0.375f
    };

    resonatorBank.setLfo(static_cast<int>(v("lfoShape")),
                         v("lfoSync") > 0.5f,
                         v("lfoRate"),
                         cycleBeats[juce::jlimit(0, 13, static_cast<int>(v("lfoDiv")))],
                         v("lfoToAmp"),
                         v("lfoToFilter"));

    resonatorBank.setTape(v("wow"), v("flutter"), v("drive"));
    resonatorBank.setGlide(v("glide"));

    resonatorBank.setFilterEnv(v("fenvAmount"), v("fenvAttack"), v("fenvDecay"),
                               v("fenvSustain"), v("fenvRelease"));

    resonatorBank.setAmpEnvelope(v("attack"), v("envDecay"), v("sustain"), v("release"));
    resonatorBank.setSub(v("subLevel"), static_cast<int>(v("subOct")));
    resonatorBank.setClick(v("click"), v("clickTone"));

    envelopeParameters.attack = v("attack");
    envelopeParameters.decay = v("envDecay");
    envelopeParameters.sustain = v("sustain");
    envelopeParameters.release = v("release");
    amplitudeEnvelope.setParameters(envelopeParameters);
}

void DubNoiseAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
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

            resonatorBank.setRootNote(currentMidiNote + static_cast<int>(
                parameters.getRawParameterValue("transpose")->load()));

            amplitudeEnvelope.noteOn();
            resonatorBank.noteOn();
            isNoteActive = true;
        }
        else if (message.isNoteOff() && message.getNoteNumber() == currentMidiNote)
        {
            amplitudeEnvelope.noteOff();
            resonatorBank.noteOff();
            isNoteActive = false;
        }
    }
#endif

    midiMessages.clear();

    const int numSamples = buffer.getNumSamples();

    if (buffer.getNumChannels() < 1)
        return;

    float* left = buffer.getWritePointer(0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;

    const float mix = parameters.getRawParameterValue("mix")->load();
    juce::ignoreUnused(mix);

    double bpm = 120.0, ppq = 0.0;
    bool playing = false;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())          bpm = *b;
            if (auto p = pos->getPpqPosition())  ppq = *p;
            playing = pos->getIsPlaying();
        }

    resonatorBank.setHostInfo(bpm, ppq, playing);

    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float dryL = 0.0f, dryR = 0.0f, dryInput = 0.0f;

#if DUBNOISE_IS_FX
        dryL = left[i];
        dryR = right != nullptr ? right[i] : dryL;
        dryInput = right != nullptr ? 0.5f * (dryL + dryR) : dryL;
#endif

        float envelope = 1.0f;

#if !DUBNOISE_IS_FX
        envelope = amplitudeEnvelope.getNextSample();
#endif

        // Raw noise: the bank decorrelates it for the right channel
        // and applies the envelope itself.
        const float rawNoise = noiseGenerator.processSample();

        float wetL = 0.0f, wetR = 0.0f;
        resonatorBank.processStereo(dryInput, rawNoise, envelope, wetL, wetR);

#if DUBNOISE_IS_FX
        const float outL = dryL * (1.0f - mix) + wetL * mix;
        const float outR = dryR * (1.0f - mix) + wetR * mix;
#else
        const float outL = wetL;
        const float outR = wetR;
#endif

        peak = juce::jmax(peak, std::abs(outL), std::abs(outR));

        if (right != nullptr)
        {
            left[i] = outL;
            right[i] = outR;
        }
        else
        {
            left[i] = 0.5f * (outL + outR);
        }
    }

    outLevel.store(peak);
}

juce::AudioProcessorEditor* DubNoiseAudioProcessor::createEditor()
{
    return new DubNoiseAudioProcessorEditor(*this);
}

bool DubNoiseAudioProcessor::hasEditor() const { return true; }

const juce::String DubNoiseAudioProcessor::getName() const
{
#if DUBNOISE_IS_FX
    return "DUBNOISE FX";
#else
    return "DUBNOISE";
#endif
}

bool DubNoiseAudioProcessor::acceptsMidi() const { return DUBNOISE_IS_FX == 0; }
bool DubNoiseAudioProcessor::producesMidi() const { return false; }
bool DubNoiseAudioProcessor::isMidiEffect() const { return false; }
double DubNoiseAudioProcessor::getTailLengthSeconds() const { return 10.0; }

int DubNoiseAudioProcessor::getNumPrograms() { return 1; }
int DubNoiseAudioProcessor::getCurrentProgram() { return 0; }
void DubNoiseAudioProcessor::setCurrentProgram(int) {}
const juce::String DubNoiseAudioProcessor::getProgramName(int) { return {}; }
void DubNoiseAudioProcessor::changeProgramName(int, const juce::String&) {}

void DubNoiseAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void DubNoiseAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
    {
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
        updateParameters();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DubNoiseAudioProcessor();
}

#pragma once

#include <JuceHeader.h>
#include "NoiseGenerator.h"
#include "ResonatorBank.h"
#include "Envelope.h"

class DubNoiseAudioProcessor : public juce::AudioProcessor
{
public:
    DubNoiseAudioProcessor();
    ~DubNoiseAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(
        juce::AudioBuffer<float>& buffer,
        juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;

    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> outLevel { 0.0f };
private:
    NoiseGenerator noiseGenerator;
    ResonatorBank resonatorBank;

    juce::SynthesiserVoice* activeVoice = nullptr;

    CurvedEnvelope amplitudeEnvelope;

    CurvedEnvelope::Parameters envelopeParameters;

    int currentMidiNote = -1;

    float noiseLevel = 0.5f;

    bool isNoteActive = false;

    void updateParameters();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DubNoiseAudioProcessor)
};

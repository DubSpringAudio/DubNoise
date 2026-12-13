#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class DubNoiseAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit DubNoiseAudioProcessorEditor(DubNoiseAudioProcessor&);
    ~DubNoiseAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct Impl;

    void timerCallback() override;

    std::unique_ptr<Impl> impl;
    DubNoiseAudioProcessor& proc;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DubNoiseAudioProcessorEditor)
};

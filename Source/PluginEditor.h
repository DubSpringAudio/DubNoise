
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class DubNoiseAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    explicit DubNoiseAudioProcessorEditor(
        DubNoiseAudioProcessor&);

    ~DubNoiseAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    DubNoiseAudioProcessor& audioProcessor;

    juce::Label titleLabel;
    juce::Label subtitleLabel;

    juce::Label noiseLabel;
    juce::Label voicingLabel;

    juce::Slider noiseLevelSlider;
    juce::Slider decaySlider;
    juce::Slider colorSlider;
    juce::Slider gainSlider;
    juce::Slider attackSlider;
    juce::Slider releaseSlider;
    juce::Slider mixSlider;

    juce::ComboBox noiseTypeBox;
    juce::ComboBox voicingBox;

    juce::Label noiseLevelLabel;
    juce::Label decayLabel;
    juce::Label colorLabel;
    juce::Label gainLabel;
    juce::Label attackLabel;
    juce::Label releaseLabel;
    juce::Label mixLabel;

    using SliderAttachment =
        juce::AudioProcessorValueTreeState::SliderAttachment;

    using ComboBoxAttachment =
        juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboBoxAttachment> noiseTypeAttachment;
    std::unique_ptr<ComboBoxAttachment> voicingAttachment;

    std::unique_ptr<SliderAttachment> noiseLevelAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment;
    std::unique_ptr<SliderAttachment> colorAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment;
    std::unique_ptr<SliderAttachment> attackAttachment;
    std::unique_ptr<SliderAttachment> releaseAttachment;
    std::unique_ptr<SliderAttachment> mixAttachment;

    void setupSlider(
        juce::Slider& slider,
        juce::Label& label,
        const juce::String& text);

    void setupLabel(
        juce::Label& label,
        const juce::String& text);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        DubNoiseAudioProcessorEditor)
};

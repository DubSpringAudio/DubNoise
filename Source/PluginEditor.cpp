
#include "PluginEditor.h"

DubNoiseAudioProcessorEditor::DubNoiseAudioProcessorEditor(
    DubNoiseAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(760, 520);

    titleLabel.setText("DUBNOISE", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(32.0f, juce::Font::bold));
    titleLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffe6d5b8));
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText(
        "NOISE  /  RESONATOR  /  DUB",
        juce::dontSendNotification);
    subtitleLabel.setFont(juce::Font(12.0f));
    subtitleLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xff8e9995));
    subtitleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(subtitleLabel);

    setupSlider(noiseLevelSlider, noiseLevelLabel, "NOISE");
    setupSlider(decaySlider, decayLabel, "DECAY");
    setupSlider(colorSlider, colorLabel, "COLOR");
    setupSlider(gainSlider, gainLabel, "GAIN");
    setupSlider(attackSlider, attackLabel, "ATTACK");
    setupSlider(releaseSlider, releaseLabel, "RELEASE");
    setupSlider(mixSlider, mixLabel, "MIX");

    noiseTypeBox.addItem("WHITE", 1);
    noiseTypeBox.addItem("PINK", 2);
    noiseTypeBox.addItem("BROWN", 3);
    addAndMakeVisible(noiseTypeBox);

    voicingBox.addItem("DEEP", 1);
    voicingBox.addItem("HOLLOW", 2);
    voicingBox.addItem("METALLIC", 3);
    voicingBox.addItem("WIDE", 4);
    voicingBox.addItem("DUB", 5);
    voicingBox.addItem("CUSTOM", 6);
    addAndMakeVisible(voicingBox);

    noiseTypeAttachment =
        std::make_unique<ComboBoxAttachment>(
            audioProcessor.parameters,
            "noiseType",
            noiseTypeBox);

    voicingAttachment =
        std::make_unique<ComboBoxAttachment>(
            audioProcessor.parameters,
            "voicing",
            voicingBox);

    noiseLevelAttachment =
        std::make_unique<SliderAttachment>(
            audioProcessor.parameters,
            "noiseLevel",
            noiseLevelSlider);

    decayAttachment =
        std::make_unique<SliderAttachment>(
            audioProcessor.parameters,
            "decay",
            decaySlider);

    colorAttachment =
        std::make_unique<SliderAttachment>(
            audioProcessor.parameters,
            "color",
            colorSlider);

    gainAttachment =
        std::make_unique<SliderAttachment>(
            audioProcessor.parameters,
            "masterGain",
            gainSlider);

    attackAttachment =
        std::make_unique<SliderAttachment>(
            audioProcessor.parameters,
            "attack",
            attackSlider);

    releaseAttachment =
        std::make_unique<SliderAttachment>(
            audioProcessor.parameters,
            "release",
            releaseSlider);

    mixAttachment =
        std::make_unique<SliderAttachment>(
            audioProcessor.parameters,
            "mix",
            mixSlider);
}

void DubNoiseAudioProcessorEditor::setupSlider(
    juce::Slider& slider,
    juce::Label& label,
    const juce::String& text)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        65,
        18);

    slider.setColour(
        juce::Slider::rotarySliderFillColourId,
        juce::Colour(0xffc28b55));

    slider.setColour(
        juce::Slider::rotarySliderOutlineColourId,
        juce::Colour(0xff343b38));

    slider.setColour(
        juce::Slider::thumbColourId,
        juce::Colour(0xffe6d5b8));

    slider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colour(0xffe6d5b8));

    slider.setColour(
        juce::Slider::textBoxOutlineColourId,
        juce::Colours::transparentBlack);

    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::Font(11.0f, juce::Font::bold));
    label.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffaeb9b2));
    label.setJustificationType(juce::Justification::centred);

    addAndMakeVisible(label);
}

void DubNoiseAudioProcessorEditor::setupLabel(
    juce::Label& label,
    const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::Font(11.0f));
    label.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffaeb9b2));
    label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(label);
}

void DubNoiseAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171d1b));

    g.setColour(juce::Colour(0xff29332f));
    g.drawRoundedRectangle(
        getLocalBounds().toFloat().reduced(12.0f),
        12.0f,
        1.0f);

    g.setColour(juce::Colour(0xffc28b55));
    g.fillRect(juce::Rectangle<int>(24, 105, getWidth() - 48, 1));

    g.setColour(juce::Colour(0xff29332f));
    g.fillRoundedRectangle(
        24.0f,
        130.0f,
        static_cast<float>(getWidth() - 48),
        150.0f,
        8.0f);

    g.fillRoundedRectangle(
        24.0f,
        300.0f,
        static_cast<float>(getWidth() - 48),
        190.0f,
        8.0f);

    g.setColour(juce::Colour(0xffc28b55));
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText(
        "RESONATOR ENGINE",
        40,
        140,
        220,
        20,
        juce::Justification::left);

    g.drawText(
        "ENVELOPE & OUTPUT",
        40,
        310,
        220,
        20,
        juce::Justification::left);
}

void DubNoiseAudioProcessorEditor::resized()
{
    const int width = getWidth();

    titleLabel.setBounds(20, 20, width - 40, 42);
    subtitleLabel.setBounds(20, 64, width - 40, 22);

    noiseTypeBox.setBounds(45, 155, 130, 28);
    voicingBox.setBounds(width - 205, 155, 160, 28);

    const int knobWidth = 100;
    const int knobHeight = 110;

    noiseLevelSlider.setBounds(45, 185, knobWidth, knobHeight);
    decaySlider.setBounds(175, 185, knobWidth, knobHeight);
    colorSlider.setBounds(305, 185, knobWidth, knobHeight);
    gainSlider.setBounds(435, 185, knobWidth, knobHeight);

    noiseLevelLabel.setBounds(45, 165, knobWidth, 20);
    decayLabel.setBounds(175, 165, knobWidth, 20);
    colorLabel.setBounds(305, 165, knobWidth, 20);
    gainLabel.setBounds(435, 165, knobWidth, 20);

    attackSlider.setBounds(90, 355, knobWidth, knobHeight);
    releaseSlider.setBounds(260, 355, knobWidth, knobHeight);
    mixSlider.setBounds(430, 355, knobWidth, knobHeight);

    attackLabel.setBounds(90, 335, knobWidth, 20);
    releaseLabel.setBounds(260, 335, knobWidth, 20);
    mixLabel.setBounds(430, 335, knobWidth, 20);
}

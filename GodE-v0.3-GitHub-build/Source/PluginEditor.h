#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class GodEAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit GodEAudioProcessorEditor(GodEAudioProcessor&);
    ~GodEAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    GodEAudioProcessor& processor;
    juce::Label title, subtitle, sourceHeading, engineHeading, footer;
    juce::TextButton generateButton { "GENERATE" }, mutateButton { "MUTATE" }, holdButton { "HOLD EVOLUTION" };
    std::array<juce::Slider, 7> knobs;
    std::array<juce::Label, 7> knobLabels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 7> attachments;
    juce::ComboBox rootChoice, scaleChoice;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rootAttachment, scaleAttachment;
    juce::Label keyLabel, scaleLabel;
    std::array<juce::TextButton, GodEAudioProcessor::sourceCount> sourceButtons;
    std::array<juce::ToggleButton, GodEAudioProcessor::sourceCount> lockButtons;
    juce::FileChooser chooser { "Choose a sound source" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GodEAudioProcessorEditor)
};

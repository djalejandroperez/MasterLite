#pragma once

#include "PluginProcessor.h"
#include <initializer_list>

class MasterLiteAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit MasterLiteAudioProcessorEditor (MasterLiteAudioProcessor&);
    ~MasterLiteAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAttachment> attachment;
    };

    void setupKnob (Knob& knob, const juce::String& paramId, const juce::String& text,
                    const juce::String& suffix, int decimals);
    void layoutRow (juce::Rectangle<int> panel, std::initializer_list<Knob*> knobs);

    MasterLiteAudioProcessor& audioProcessor;

    Knob lowKnob, midKnob, midFreqKnob, highKnob;
    Knob threshKnob, ratioKnob, attackKnob, releaseKnob, makeupKnob;
    Knob widthKnob, driveKnob, ceilingKnob;

    juce::ComboBox presetBox;
    juce::ToggleButton bypassButton { "Original (A/B)" };
    juce::ToggleButton matchButton { "Igualar volumen" };
    std::unique_ptr<ButtonAttachment> bypassAttachment, matchAttachment;

    juce::Label inLabel, outLabel;

    juce::Rectangle<int> panelEq, panelComp, panelOut;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MasterLiteAudioProcessorEditor)
};

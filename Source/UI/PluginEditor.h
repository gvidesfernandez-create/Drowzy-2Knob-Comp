#pragma once
#include "../PluginProcessor.h"
#include "WoodKnob.h"
#include "WoodSwitch.h"

class DrowzyEditor final : public juce::AudioProcessorEditor
{
public:
    explicit DrowzyEditor (DrowzyProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::Image background;
    WoodKnob thresholdKnob, ratioKnob;
    WoodSwitch modeSwitch;

    // Se declaran después de los controles para destruirse antes que ellos
    juce::AudioProcessorValueTreeState::SliderAttachment thresholdAttachment, ratioAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment modeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrowzyEditor)
};

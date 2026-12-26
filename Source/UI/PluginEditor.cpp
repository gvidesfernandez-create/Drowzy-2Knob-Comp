#include "PluginEditor.h"
#include <BinaryData.h>

namespace
{
constexpr int designWidth = 1536, designHeight = 1024;

juce::Image load (const void* data, int size) { return juce::ImageCache::getFromMemory (data, size); }
}

#define IMAGE(name) load (BinaryData::name, BinaryData::name##Size)

DrowzyEditor::DrowzyEditor (DrowzyProcessor& p)
    : juce::AudioProcessorEditor (p),
      background (IMAGE (background_jpg)),
      thresholdKnob (IMAGE (knob_left_cap_png), IMAGE (knob_left_light_png), IMAGE (knob_left_pointer_png), 19.8f),
      ratioKnob (IMAGE (knob_right_cap_png), IMAGE (knob_right_light_png), IMAGE (knob_right_pointer_png), 16.5f),
      modeSwitch (IMAGE (switch_lever_png)),
      thresholdAttachment (p.apvts, drowzy::params::threshold, thresholdKnob),
      ratioAttachment (p.apvts, drowzy::params::ratio, ratioKnob),
      modeAttachment (p.apvts, drowzy::params::mode, modeSwitch)
{
    thresholdKnob.setTitle ("Threshold");
    ratioKnob.setTitle ("Ratio");
    thresholdKnob.setDoubleClickReturnValue (true, -18.0);
    ratioKnob.setDoubleClickReturnValue (true, 4.0);

    addAndMakeVisible (thresholdKnob);
    addAndMakeVisible (ratioKnob);
    addAndMakeVisible (modeSwitch);

    setResizable (true, true);
    setResizeLimits (576, 384, designWidth, designHeight);
    getConstrainer()->setFixedAspectRatio ((double) designWidth / designHeight);
    setSize (designWidth / 2, designHeight / 2);
}

void DrowzyEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (background, getLocalBounds().toFloat());
}

void DrowzyEditor::resized()
{
    const float scale = (float) getWidth() / (float) designWidth;
    const auto place = [scale] (juce::Component& c, juce::Rectangle<int> r)
    {
        c.setBounds ((r.toFloat() * scale).toNearestInt());
    };

    place (thresholdKnob, { 376 - 144, 549 - 144, 288, 288 });
    place (ratioKnob, { 1195 - 144, 550 - 144, 288, 288 });
    place (modeSwitch, WoodSwitch::designBounds());
}

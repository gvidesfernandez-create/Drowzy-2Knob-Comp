#include "PluginProcessor.h"
#include "UI/PluginEditor.h"

DrowzyProcessor::DrowzyProcessor()
    : juce::AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DrowzyState", drowzy::params::createLayout())
{
    thresholdValue = apvts.getRawParameterValue (drowzy::params::threshold);
    ratioValue     = apvts.getRawParameterValue (drowzy::params::ratio);
    modeValue      = apvts.getRawParameterValue (drowzy::params::mode);
}

void DrowzyProcessor::pushParameters() noexcept
{
    engine.setParameters (thresholdValue->load(), ratioValue->load(),
                          modeValue->load() >= 0.5f ? drowzy::Mode::hard : drowzy::Mode::smooth);
}

void DrowzyProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    pushParameters();
    engine.reset();
    setLatencySamples (0);
}

bool DrowzyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    return in == layouts.getMainOutputChannelSet()
        && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void DrowzyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const juce::ScopedNoDenormals noDenormals;

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    pushParameters();
    engine.process (buffer.getArrayOfWritePointers(),
                    juce::jmin (getTotalNumInputChannels(), buffer.getNumChannels()),
                    buffer.getNumSamples());
}

juce::AudioProcessorEditor* DrowzyProcessor::createEditor() { return new DrowzyEditor (*this); }

void DrowzyProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (const auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destination);
}

void DrowzyProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DrowzyProcessor(); }

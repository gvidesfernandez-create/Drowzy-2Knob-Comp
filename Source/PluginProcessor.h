#pragma once
#include "DSP/CompressorEngine.h"
#include "Parameters.h"

class DrowzyProcessor final : public juce::AudioProcessor
{
public:
    DrowzyProcessor();

    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    void pushParameters() noexcept;

    drowzy::CompressorEngine engine;
    std::atomic<float>* thresholdValue;
    std::atomic<float>* ratioValue;
    std::atomic<float>* modeValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrowzyProcessor)
};

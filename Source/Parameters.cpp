#include "Parameters.h"
#include <cmath>

namespace drowzy::params
{
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using Float = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<Float> (
        juce::ParameterID { threshold, 1 }, "Threshold",
        juce::NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -18.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1); })));

    // Recorrido logarítmico: posición p -> ratio = 20^p
    juce::NormalisableRange<float> ratioRange (
        1.0f, 20.0f,
        [] (float lo, float hi, float p) { return lo * std::pow (hi / lo, p); },
        [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); },
        [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, std::round (v * 100.0f) / 100.0f); });

    layout.add (std::make_unique<Float> (
        juce::ParameterID { ratio, 1 }, "Ratio", ratioRange, 4.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + ":1"; })
            .withValueFromStringFunction ([] (const juce::String& s)
                { return s.upToFirstOccurrenceOf (":", false, false).getFloatValue(); })));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { mode, 1 }, "Mode", juce::StringArray { "Smooth", "Hard" }, 0));

    return layout;
}
}

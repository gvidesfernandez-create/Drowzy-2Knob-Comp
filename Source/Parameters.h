// Gestión de parámetros: la única definición de Threshold, Ratio y Mode.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace drowzy::params
{
inline constexpr auto threshold = "threshold";
inline constexpr auto ratio     = "ratio";
inline constexpr auto mode      = "mode";

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
}

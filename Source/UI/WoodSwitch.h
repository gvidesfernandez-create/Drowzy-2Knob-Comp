// Interruptor de dos posiciones: arriba = Smooth (apagado), abajo = Hard (encendido).
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class WoodSwitch final : public juce::Button
{
public:
    // Rectángulo del componente en coordenadas de la referencia (1536x1024)
    static juce::Rectangle<int> designBounds() { return { 772, 525, 92, 187 }; }

    explicit WoodSwitch (juce::Image leverImage) : juce::Button ("Mode"), lever (std::move (leverImage))
    {
        setClickingTogglesState (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paintButton (juce::Graphics& g, bool, bool) override
    {
        const float scale = (float) getWidth() / (float) designBounds().getWidth();
        const float leverTop = 566.0f + (getToggleState() ? 32.0f : -28.0f) - (float) designBounds().getY();

        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageTransformed (lever, juce::AffineTransform::translation (0.0f, leverTop).scaled (scale));
    }

private:
    juce::Image lever;
};

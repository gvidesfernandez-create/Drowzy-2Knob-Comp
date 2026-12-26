// Perilla de madera: el relieve gira, la luz queda fija y el indicador marca el valor exacto.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class WoodKnob final : public juce::Slider
{
public:
    WoodKnob (juce::Image capImage, juce::Image lightImage, juce::Image pointerImage, float capTiltDegrees)
        : cap (std::move (capImage)), light (std::move (lightImage)), pointer (std::move (pointerImage)),
          tilt (juce::degreesToRadians (capTiltDegrees))
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        setMouseDragSensitivity (220);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    // Solo el disco de madera responde al ratón
    bool hitTest (int x, int y) override
    {
        const auto centre = getLocalBounds().toFloat().getCentre();
        return centre.getDistanceFrom ({ (float) x, (float) y }) <= (float) getWidth() * 0.47f;
    }

    void valueChanged() override { repaint(); }

    void paint (juce::Graphics& g) override
    {
        // Mismo arco que las marcas talladas: de -125 a +125 grados
        const auto position = (float) valueToProportionOfLength (getValue());
        const auto angle = juce::degreesToRadians (-125.0f + 250.0f * position);
        const float scale = (float) getWidth() / (float) cap.getWidth();
        const float centre = (float) cap.getWidth() * 0.5f;

        const auto turned = [&] (float a) { return juce::AffineTransform::rotation (a, centre, centre).scaled (scale); };

        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageTransformed (cap, turned (angle - tilt));
        g.drawImageTransformed (light, juce::AffineTransform::scale (scale));
        g.drawImageTransformed (pointer, turned (angle));
    }

private:
    juce::Image cap, light, pointer;
    float tilt;
};

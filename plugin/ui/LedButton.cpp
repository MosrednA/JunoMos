#include "LedButton.h"

#include "Style.h"

namespace panel
{
namespace
{
    constexpr float ledRadius = 3.6f;
    constexpr float ledCentreY = 7.0f;
    constexpr float capTop = 20.0f; // below the light
    constexpr float capInset = 4.0f;
}

LedButton::LedButton (juce::Colour litColour)
    : juce::Button ({}),
      lit (litColour)
{
}

void LedButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto bounds = getLocalBounds().toFloat();
    const juce::Point<float> ledCentre (bounds.getCentreX(), ledCentreY);
    const bool on = getToggleState() || down;

    if (on)
        drawLight (g, ledCentre, ledRadius, colour::ledOn, colour::ledOn);
    else
        drawDarkLight (g, ledCentre, ledRadius, colour::ledOff);

    const float side = juce::jmin (bounds.getWidth() - 2.0f * capInset, bounds.getHeight() - capTop - 2.0f);
    const juce::Rectangle<float> rest (bounds.getCentreX() - side * 0.5f, capTop, side, side);

    if (on)
        drawGlow (g, rest, 4.0f, lit.withMultipliedSaturation (1.7f), capInset, 0.65f);

    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.fillRoundedRectangle (rest, 4.0f);

    const auto face = rest.reduced (1.8f).translated (0.0f, down ? 0.6f : 0.0f);
    drawCap (g, face, on ? lit : colour::key.interpolatedWith (lit, 0.22f).withMultipliedBrightness (0.8f), on, highlighted);
}
}

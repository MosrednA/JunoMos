#include "LedButton.h"

#include "Style.h"

namespace panel
{
namespace
{
    constexpr float ledRadius = 4.0f;
    constexpr float ledCentreY = 7.0f;
    constexpr float capTop = 20.0f; // below the light
    constexpr float capInset = 4.0f;
}

LedButton::LedButton (juce::Colour capColour)
    : juce::Button ({}),
      cap (capColour)
{
}

void LedButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto bounds = getLocalBounds().toFloat();
    const juce::Point<float> ledCentre (bounds.getCentreX(), ledCentreY);
    const auto led = juce::Rectangle<float> (2.0f * ledRadius, 2.0f * ledRadius).withCentre (ledCentre);

    if (getToggleState() || down)
    {
        g.setGradientFill (juce::ColourGradient (colour::ledOn.withAlpha (0.55f), ledCentre.x, ledCentre.y,
                                                 colour::ledOn.withAlpha (0.0f), ledCentre.x + 2.6f * ledRadius, ledCentre.y, true));
        g.fillEllipse (led.expanded (1.6f * ledRadius));
        g.setColour (colour::ledOn);
        g.fillEllipse (led);
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.fillEllipse (led.reduced (2.4f).translated (-0.8f, -0.8f));
    }
    else
    {
        g.setColour (colour::ledOff);
        g.fillEllipse (led);
        g.setColour (colour::slot);
        g.drawEllipse (led, 1.0f);
    }

    const float side = juce::jmin (bounds.getWidth() - 2.0f * capInset, bounds.getHeight() - capTop - 2.0f);
    const juce::Rectangle<float> rest (bounds.getCentreX() - side * 0.5f, capTop, side, side);
    const auto face = down ? rest.translated (0.0f, 1.0f) : rest;
    const auto shade = down ? cap.darker (0.25f) : (highlighted ? cap.brighter (0.12f) : cap);

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (rest.translated (0.0f, 2.0f), 2.5f);
    g.setGradientFill (juce::ColourGradient::vertical (shade.brighter (0.25f), face.getY(), shade.darker (0.25f), face.getBottom()));
    g.fillRoundedRectangle (face, 2.5f);
    g.setColour (colour::slot);
    g.drawRoundedRectangle (face, 2.5f, 1.0f);
}
}

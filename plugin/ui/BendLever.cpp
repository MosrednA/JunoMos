#include "BendLever.h"

#include "Style.h"

namespace panel
{
namespace
{
    constexpr float slotInset = 9.0f;  // from the plate's ends to the slot's
    constexpr float slotHeight = 8.0f;
    constexpr float capWidth = 18.0f;
    constexpr float capInset = 5.0f;   // from the plate's top and bottom to the cap's
}

BendLever::BendLever (std::atomic<float>& bendToWrite, const std::atomic<float>& pitchWheel)
    : target (bendToWrite),
      wheel (pitchWheel)
{
    setTitle ("Bender");
}

BendLever::~BendLever()
{
    target.store (0.0f);
}

float BendLever::halfTravel() const
{
    return (static_cast<float> (getWidth()) - capWidth) * 0.5f - slotInset;
}

void BendLever::bendTo (float amount)
{
    bend = juce::jlimit (-1.0f, 1.0f, amount);
    target.store (bend);
    repaint();
}

void BendLever::follow()
{
    if (const float now = wheel.load(); ! juce::exactlyEqual (now, turned))
    {
        turned = now;
        repaint();
    }
}

void BendLever::mouseDrag (const juce::MouseEvent& event)
{
    bendTo (static_cast<float> (event.getDistanceFromDragStartX()) / halfTravel());
}

void BendLever::mouseUp (const juce::MouseEvent&)
{
    bendTo (0.0f);
}

void BendLever::paint (juce::Graphics& g)
{
    const auto plate = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (colour::slot.withAlpha (0.35f));
    g.fillRoundedRectangle (plate, 3.0f);
    g.setColour (colour::frame);
    g.drawRoundedRectangle (plate, 3.0f, 1.0f);

    const auto slot = plate.withSizeKeepingCentre (plate.getWidth() - 2.0f * slotInset, slotHeight);
    g.setColour (colour::slot);
    g.fillRoundedRectangle (slot, slotHeight * 0.5f);
    g.setColour (colour::frame.withAlpha (0.6f));
    g.drawRoundedRectangle (slot, slotHeight * 0.5f, 0.8f);

    // The scale: the middle, where the spring holds it, and four steps to
    // both ends.
    constexpr int steps = 4;
    g.setColour (colour::letteringSoft);

    for (int step = -steps; step <= steps; ++step)
    {
        const float x = plate.getCentreX() + halfTravel() * static_cast<float> (step) / static_cast<float> (steps);
        const float length = step % steps == 0 ? 7.0f : 4.0f;
        g.fillRect (x - 0.5f, plate.getY() + 11.0f - length, 1.0f, length);
    }

    g.setFont (lettering (12.0f));
    g.drawText ("-", slot.withY (plate.getBottom() - 13.0f).withSize (18.0f, 11.0f), juce::Justification::centred, false);
    g.drawText ("+", slot.withY (plate.getBottom() - 13.0f).withLeft (slot.getRight() - 18.0f).withHeight (11.0f), juce::Justification::centred, false);

    // Hand and wheel add up, as in the engine, which goes no further than
    // the ends of the lever.
    const float position = juce::jlimit (-1.0f, 1.0f, bend + turned);
    const float centre = plate.getCentreX() + position * halfTravel();
    const bool pushed = std::abs (centre - plate.getCentreX()) > 0.5f;

    if (pushed)
    {
        const auto light = juce::Rectangle<float>::leftTopRightBottom (juce::jmin (centre, plate.getCentreX()), slot.getCentreY() - 1.5f,
                                                                       juce::jmax (centre, plate.getCentreX()), slot.getCentreY() + 1.5f);
        drawGlow (g, light, 1.5f, accent::cyan.glow, 4.0f, 0.6f);
        g.setColour (accent::cyan.light);
        g.fillRoundedRectangle (light, 1.5f);
    }

    const juce::Rectangle<float> cap (centre - capWidth * 0.5f, plate.getY() + capInset, capWidth, plate.getHeight() - 2.0f * capInset);
    drawGlow (g, cap.translated (0.0f, 2.0f), 2.5f, juce::Colours::black, 4.0f, 0.7f);
    auto round = juce::ColourGradient::horizontal (colour::capLight, cap.getX(), colour::capDark, cap.getRight());
    round.addColour (0.2, colour::capLight.darker (0.5f));
    round.addColour (0.42, colour::capDark);
    round.addColour (0.6, colour::capLight.darker (0.3f));
    g.setGradientFill (round);
    g.fillRoundedRectangle (cap, 2.5f);
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawRoundedRectangle (cap, 2.5f, 1.0f);
    g.setColour (pushed ? accent::cyan.light : colour::lettering);
    g.fillRect (centre - 0.8f, cap.getY() + 1.5f, 1.6f, cap.getHeight() - 3.0f);
}
}

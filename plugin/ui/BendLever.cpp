#include "BendLever.h"

#include "Style.h"

namespace panel
{
namespace
{
    constexpr float slotInset = 10.0f; // from the plate's ends to the slot's
    constexpr float slotHeight = 8.0f;
    constexpr float capWidth = 18.0f;
    constexpr float capInset = 5.0f;   // from the plate's top and bottom to the cap's
}

BendLever::BendLever (std::atomic<float>& bendToWrite)
    : target (bendToWrite)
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
    g.setColour (colour::body);
    g.fillRoundedRectangle (plate, 3.0f);
    g.setColour (colour::frame);
    g.drawRoundedRectangle (plate, 3.0f, 1.0f);

    const auto slot = plate.reduced (slotInset, 0.0f).withSizeKeepingCentre (plate.getWidth() - 2.0f * slotInset, slotHeight);
    g.setColour (colour::slot);
    g.fillRoundedRectangle (slot, slotHeight * 0.5f);

    // The middle, where the spring holds it.
    g.setColour (colour::letteringSoft);
    g.fillRect (plate.getCentreX() - 0.5f, plate.getY() + 2.0f, 1.0f, 4.0f);
    g.fillRect (plate.getCentreX() - 0.5f, plate.getBottom() - 6.0f, 1.0f, 4.0f);

    const float centre = plate.getCentreX() + bend * halfTravel();
    const juce::Rectangle<float> cap (centre - capWidth * 0.5f, plate.getY() + capInset, capWidth, plate.getHeight() - 2.0f * capInset);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (cap.translated (0.0f, 2.5f), 3.0f);
    auto round = juce::ColourGradient::horizontal (colour::capDark, cap.getX(), colour::capDark, cap.getRight());
    round.addColour (0.5, colour::capLight);
    g.setGradientFill (round);
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (colour::slot);
    g.drawRoundedRectangle (cap, 3.0f, 1.0f);
    g.fillRect (centre - 0.75f, cap.getY() + 3.0f, 1.5f, cap.getHeight() - 6.0f);
}
}

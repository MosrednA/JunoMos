#include "SlideSwitch.h"

#include "Style.h"

namespace panel
{
namespace
{
    constexpr float spacing = 22.0f;     // between two positions
    constexpr float slotLeft = 4.0f;
    constexpr float slotWidth = 16.0f;
    constexpr float slotOverhang = 9.0f; // the slot beyond its first and last position
    constexpr float knobRadius = 6.0f;
    constexpr float printLeft = slotLeft + slotWidth + 5.0f;
    constexpr float glyphWidth = 18.0f;
    constexpr float glyphHeight = 10.0f;
}

SlideSwitch::SlideSwitch (juce::RangedAudioParameter& parameter, std::vector<Position> positionsToPrint)
    : positions (std::move (positionsToPrint)),
      attachment (parameter, [this] (float value) { show (juce::roundToInt (value)); })
{
    jassert (! positions.empty());
    setTitle (parameter.getName (64));
    attachment.sendInitialUpdate();
}

float SlideSwitch::positionY (int index) const
{
    const float middle = static_cast<float> (positions.size() - 1) * 0.5f;
    return static_cast<float> (getHeight()) * 0.5f + (static_cast<float> (index) - middle) * spacing;
}

juce::Point<int> SlideSwitch::slotTop() const
{
    return getPosition() + juce::Point<int> (juce::roundToInt (slotLeft + slotWidth * 0.5f),
                                             juce::roundToInt (positionY (0) - slotOverhang));
}

void SlideSwitch::show (int index)
{
    selected = juce::jlimit (0, static_cast<int> (positions.size()) - 1, index);
    repaint();
}

void SlideSwitch::moveTo (float y)
{
    const int index = juce::jlimit (0, static_cast<int> (positions.size()) - 1,
                                    juce::roundToInt ((y - positionY (0)) / spacing));

    if (index != selected)
        attachment.setValueAsCompleteGesture (static_cast<float> (index));
}

void SlideSwitch::mouseDown (const juce::MouseEvent& event)
{
    moveTo (event.position.y);
}

void SlideSwitch::mouseDrag (const juce::MouseEvent& event)
{
    moveTo (event.position.y);
}

void SlideSwitch::paint (juce::Graphics& g)
{
    const int last = static_cast<int> (positions.size()) - 1;
    const juce::Rectangle<float> slot (slotLeft, positionY (0) - slotOverhang,
                                       slotWidth, positionY (last) - positionY (0) + 2.0f * slotOverhang);

    g.setColour (colour::slot);
    g.fillRoundedRectangle (slot, slotWidth * 0.5f);
    g.setColour (colour::frame);
    g.drawRoundedRectangle (slot, slotWidth * 0.5f, 1.0f);

    const juce::Point<float> knobCentre (slot.getCentreX(), positionY (selected));
    const auto knob = juce::Rectangle<float> (2.0f * knobRadius, 2.0f * knobRadius).withCentre (knobCentre);
    g.setGradientFill (juce::ColourGradient::vertical (colour::capLight, knob.getY(), colour::capDark, knob.getBottom()));
    g.fillEllipse (knob);

    g.setColour (colour::lettering);
    g.setFont (lettering (9.5f));

    for (int index = 0; index <= last; ++index)
    {
        const auto& position = positions[static_cast<std::size_t> (index)];
        const float y = positionY (index);

        drawGlyph (g, position.glyph, { printLeft, y - glyphHeight * 0.5f, glyphWidth, glyphHeight });
        g.drawText (position.text, juce::Rectangle<float> (printLeft, y - 6.0f, static_cast<float> (getWidth()) - printLeft, 12.0f),
                    juce::Justification::centredLeft, false);
    }
}
}

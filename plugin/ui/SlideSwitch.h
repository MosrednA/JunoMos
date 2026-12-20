#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Glyphs.h"

namespace panel
{
/** A small slide switch for a choice parameter. It stands upright with the
    first choice at the top, and each position has a word or a symbol printed
    to its right. Click a position or drag the knob. */
class SlideSwitch : public juce::Component
{
public:
    /** What is printed beside one position. */
    struct Position
    {
        juce::String text;
        Glyph glyph = Glyph::none;
    };

    SlideSwitch (juce::RangedAudioParameter&, std::vector<Position>);

    /** The middle of the top of the slot, in the parent's coordinates: where
        a line printed on the panel can meet the switch. */
    juce::Point<int> slotTop() const;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    float positionY (int index) const;
    void show (int index);
    void moveTo (float y);

    std::vector<Position> positions;
    int selected = 0;
    juce::ParameterAttachment attachment;
};
}

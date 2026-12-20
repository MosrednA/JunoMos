#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace panel
{
/** The small symbols printed on the panel where a word would say less. */
enum class Glyph
{
    none,
    pulse,
    sawtooth,
    envelopeNormal,
    envelopeInverted
};

/** Draws a symbol into the area as a thin line in the current colour. */
void drawGlyph (juce::Graphics&, Glyph, juce::Rectangle<float> area);
}

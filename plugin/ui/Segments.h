#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace panel
{
/** The lettering of the displays: characters of fourteen segments, drawn as
    lines, with the segments that are off showing faintly through the glass.
    Capitals, digits and common signs; anything else is printed in the
    panel's own face. */

/** How wide a text of characters this tall is. */
float segmentsWidth (const juce::String& text, float height);

/** Draws one line, in capitals, centred in height and from the left or in
    the middle of the area. A text too long for it is squeezed. */
void drawSegments (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area, float height,
                   juce::Colour, bool centred);
}

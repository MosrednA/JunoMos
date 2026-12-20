#include "Glyphs.h"

#include <span>

namespace panel
{
namespace
{
    /** A corner of a symbol in a unit square, y downwards. */
    struct Corner
    {
        float x;
        float y;
    };

    constexpr Corner pulse[] { { 0.0f, 1.0f }, { 0.2f, 1.0f }, { 0.2f, 0.0f }, { 0.7f, 0.0f }, { 0.7f, 1.0f }, { 1.0f, 1.0f } };
    constexpr Corner sawtooth[] { { 0.0f, 1.0f }, { 0.8f, 0.0f }, { 0.8f, 1.0f }, { 1.0f, 1.0f } };
    constexpr Corner envelopeNormal[] { { 0.0f, 1.0f }, { 0.25f, 0.0f }, { 0.45f, 0.45f }, { 0.75f, 0.45f }, { 1.0f, 1.0f } };
    constexpr Corner envelopeInverted[] { { 0.0f, 0.0f }, { 0.25f, 1.0f }, { 0.45f, 0.55f }, { 0.75f, 0.55f }, { 1.0f, 0.0f } };

    std::span<const Corner> cornersOf (Glyph glyph)
    {
        switch (glyph)
        {
            case Glyph::pulse:            return pulse;
            case Glyph::sawtooth:         return sawtooth;
            case Glyph::envelopeNormal:   return envelopeNormal;
            case Glyph::envelopeInverted: return envelopeInverted;
            case Glyph::none:             break;
        }

        return {};
    }
}

void drawGlyph (juce::Graphics& g, Glyph glyph, juce::Rectangle<float> area)
{
    const auto corners = cornersOf (glyph);

    if (corners.empty())
        return;

    juce::Path line;

    const auto place = [area] (Corner corner)
    {
        return juce::Point<float> (area.getX() + corner.x * area.getWidth(), area.getY() + corner.y * area.getHeight());
    };

    line.startNewSubPath (place (corners.front()));

    for (const auto& corner : corners.subspan (1))
        line.lineTo (place (corner));

    g.strokePath (line, juce::PathStrokeType (1.4f, juce::PathStrokeType::mitered));
}
}

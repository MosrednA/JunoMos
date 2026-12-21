#include "Segments.h"

#include "Style.h"

#include <optional>
#include <string_view>

namespace panel
{
namespace
{
    // Shares of a character's height.
    constexpr float cellWidth = 0.46f;
    constexpr float cellPitch = 0.68f;
    constexpr float strokeWidth = 0.115f;

    struct Segment
    {
        char name;
        float x0, y0, x1, y1; // in the cell, y downwards
    };

    // a-f around the outside from the top, clockwise; g and G the middle; h i j
    // from the top to the centre, k l m from the bottom; p the point. The rest
    // is not on a real display: rounded sides, so that B and D are not 8 and O.
    constexpr Segment segments[] {
        { 'a', 0.0f, 0.0f, 1.0f, 0.0f }, { 'b', 1.0f, 0.0f, 1.0f, 0.5f }, { 'c', 1.0f, 0.5f, 1.0f, 1.0f },
        { 'd', 0.0f, 1.0f, 1.0f, 1.0f }, { 'e', 0.0f, 0.5f, 0.0f, 1.0f }, { 'f', 0.0f, 0.0f, 0.0f, 0.5f },
        { 'g', 0.0f, 0.5f, 0.5f, 0.5f }, { 'G', 0.5f, 0.5f, 1.0f, 0.5f }, { 'h', 0.0f, 0.0f, 0.5f, 0.5f },
        { 'i', 0.5f, 0.0f, 0.5f, 0.5f }, { 'j', 1.0f, 0.0f, 0.5f, 0.5f }, { 'k', 0.0f, 1.0f, 0.5f, 0.5f },
        { 'l', 0.5f, 0.5f, 0.5f, 1.0f }, { 'm', 0.5f, 0.5f, 1.0f, 1.0f }, { 'p', 0.5f, 1.0f, 0.51f, 1.0f },
        { 'q', 0.0f, 0.0f, 0.6f, 0.0f }, { 'r', 0.6f, 0.0f, 1.0f, 0.22f }, { 's', 1.0f, 0.22f, 1.0f, 0.78f },
        { 't', 1.0f, 0.78f, 0.6f, 1.0f }, { 'u', 0.6f, 1.0f, 0.0f, 1.0f }, { 'v', 1.0f, 0.22f, 0.65f, 0.5f },
        { 'w', 0.65f, 0.5f, 1.0f, 0.78f }, { 'x', 0.0f, 0.5f, 0.65f, 0.5f }
    };

    struct Character
    {
        char character;
        std::string_view lit;
    };

    constexpr Character characters[] {
        { ' ', "" },        { 'A', "abcefgG" }, { 'B', "efqrvxwtu" }, { 'C', "adef" },    { 'D', "efqrstu" },  { 'E', "adefgG" },
        { 'F', "aefgG" },   { 'G', "acdefG" },  { 'H', "bcefgG" },  { 'I', "adil" },    { 'J', "bcde" },    { 'K', "efgjm" },
        { 'L', "def" },     { 'M', "bcefhj" },  { 'N', "bcefhm" },  { 'O', "abcdef" },  { 'P', "abefgG" },  { 'Q', "abcdefm" },
        { 'R', "abefgGm" }, { 'S', "acdfgG" },  { 'T', "ail" },     { 'U', "bcdef" },   { 'V', "efkj" },    { 'W', "bcefkm" },
        { 'X', "hjkm" },    { 'Y', "hjl" },     { 'Z', "adjk" },    { '0', "abcdef" },  { '1', "bcj" },     { '2', "abdegG" },
        { '3', "abcdG" },   { '4', "bcfgG" },   { '5', "acdfgG" },  { '6', "acdefgG" }, { '7', "abc" },     { '8', "abcdefgG" },
        { '9', "abcdfgG" }, { '-', "gG" },      { '+', "gGil" },    { '/', "jk" },      { '\'', "i" },      { '(', "jm" },
        { ')', "hk" },      { '&', "aijgdem" }, { '.', "p" },       { '!', "ip" },      { '_', "d" },       { '=', "gGd" },
        { '*', "gGhijklm" }
    };

    std::optional<std::string_view> litFor (juce::juce_wchar wanted)
    {
        for (const auto& known : characters)
            if (static_cast<juce::juce_wchar> (known.character) == wanted)
                return known.lit;

        return std::nullopt;
    }
}

float segmentsWidth (const juce::String& text, float height)
{
    return text.isEmpty() ? 0.0f : height * (cellPitch * static_cast<float> (text.length() - 1) + cellWidth + strokeWidth);
}

void drawSegments (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float height, juce::Colour colour, bool centred)
{
    const auto capitals = text.toUpperCase();
    const float natural = segmentsWidth (capitals, height);
    const float squeeze = natural > area.getWidth() ? area.getWidth() / natural : 1.0f;
    const float margin = 0.5f * height * strokeWidth;
    const float top = area.getCentreY() - 0.5f * height + margin;
    const float tall = height - 2.0f * margin;
    float x = area.getX() + margin + (centred ? 0.5f * (area.getWidth() - natural * squeeze) : 0.0f);

    juce::Path on, off;

    for (int i = 0; i < capitals.length(); ++i, x += height * cellPitch * squeeze)
    {
        const float wide = height * cellWidth * squeeze;
        const auto lit = litFor (capitals[i]);

        if (! lit.has_value())
        {
            g.setColour (colour);
            g.setFont (lettering (height * 1.1f));
            g.drawText (juce::String::charToString (capitals[i]), juce::Rectangle<float> (x - 2.0f, top, wide + 4.0f, tall), juce::Justification::centred, false);
            continue;
        }

        for (const auto& segment : segments)
        {
            const bool isLit = lit->find (segment.name) != std::string_view::npos;

            if (! isLit && segment.name >= 'p')
                continue;

            auto& path = isLit ? on : off;
            path.startNewSubPath (x + segment.x0 * wide, top + segment.y0 * tall);
            path.lineTo (x + segment.x1 * wide, top + segment.y1 * tall);
        }
    }

    const juce::PathStrokeType line (height * strokeWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (colour.withAlpha (0.035f));
    g.strokePath (off, line);
    g.setColour (colour.withAlpha (0.06f));

    for (const float glow : { 4.0f, 3.0f, 2.0f })
        g.strokePath (on, juce::PathStrokeType (height * strokeWidth * glow, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (colour);
    g.strokePath (on, line);
}
}

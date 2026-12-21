#include "Logo.h"

#include <initializer_list>

namespace panel
{
namespace
{
    constexpr float letterWidth = 18.5f;
    constexpr float letterHeight = 20.0f;
    constexpr float letterPitch = 25.5f;
    constexpr float round = 3.6f; // the corners of J, U, O and S
    constexpr float sharp = 0.8f; // those of N and M
    constexpr float stroke = 5.0f;

    juce::Path letter (std::initializer_list<juce::Point<float>> corners, float corner, bool closed)
    {
        juce::Path path;

        path.startNewSubPath (corners.begin()->x * letterWidth, corners.begin()->y * letterHeight);

        for (const auto* point = corners.begin() + 1; point != corners.end(); ++point)
            path.lineTo (point->x * letterWidth, point->y * letterHeight);

        if (closed)
            path.closeSubPath();

        return path.createPathWithRoundedCorners (corner);
    }

    /** JUNOMOS as the middle lines of its strokes, from 0, 0. */
    juce::Path name()
    {
        const auto o = letter ({ { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } }, round, true);
        const juce::Path letters[] {
            letter ({ { 0.0f, 0.78f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f } }, round, false),
            letter ({ { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f } }, round, false),
            letter ({ { 0.0f, 1.0f }, { 0.0f, 0.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f } }, sharp, false),
            o,
            letter ({ { 0.0f, 1.0f }, { 0.0f, 0.0f }, { 0.5f, 0.6f }, { 1.0f, 0.0f }, { 1.0f, 1.0f } }, sharp, false),
            o,
            letter ({ { 1.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.5f }, { 1.0f, 0.5f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } }, round, false)
        };

        juce::Path path;
        float x = 0.0f;

        for (const auto& next : letters)
        {
            path.addPath (next, juce::AffineTransform::translation (x, 0.0f));
            x += letterPitch;
        }

        return path;
    }
}

void drawLogo (juce::Graphics& g, juce::Rectangle<float> area)
{
    const float top = area.getCentreY() - 0.5f * letterHeight;
    const auto path = [&]
    {
        auto placed = name();
        placed.applyTransform (juce::AffineTransform::translation (area.getX() + 0.5f * stroke, top));
        return placed;
    }();

    // Square ends, so that a stroke ends level with the outside of the ones
    // across it.
    const auto draw = [&] (float width) { g.strokePath (path, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::square)); };
    const auto shine = [&] (float width) { g.strokePath (path, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    const float over = top - 0.5f * stroke, under = top + letterHeight + 0.5f * stroke;

    g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0x1a38b6ff), over, juce::Colour (0x1ac04cff), under));

    for (const float width : { 16.0f, 14.0f, 12.0f, 10.0f, 8.0f })
        shine (width);

    // The edge: bright metal above, violet below.
    g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff9fe6fb), over, juce::Colour (0xffe3a4f2), under));
    draw (stroke);

    // Inside it chrome: sky, a dark horizon, light from below.
    auto chrome = juce::ColourGradient::vertical (juce::Colour (0xff4fb4e4), over, juce::Colour (0xffd9a6f3), under);
    chrome.addColour (0.34, juce::Colour (0xff8fd8f4));
    chrome.addColour (0.5, juce::Colour (0xff2f5f9e));
    chrome.addColour (0.56, juce::Colour (0xff4b3a86));
    chrome.addColour (0.8, juce::Colour (0xffa873dd));
    g.setGradientFill (chrome);
    draw (stroke - 2.0f);
    g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white.withAlpha (0.8f), over, juce::Colours::white.withAlpha (0.4f), under));
    draw (0.6f);
}
}

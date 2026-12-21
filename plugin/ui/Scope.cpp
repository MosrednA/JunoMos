#include "Scope.h"

#include "Style.h"

namespace panel
{
namespace
{
    // A window of 12 ms holds one and a half waves of C3. All of these are
    // our own choices for a picture an inch wide.
    constexpr double windowSeconds = 0.012;
    constexpr double searchSeconds = 0.035; // one wave of the lowest C on a five-octave keyboard, and a bit
    constexpr float quietest = 0.03f;       // from here up a wave fills the display; under it, it sinks into the line
    constexpr float silence = 0.0005f;

    struct Step
    {
        float decibels;
        juce::Colour colour;
    };

    // From the bottom up. The last lights at full scale, where the output clips.
    const Step steps[] { { -48.0f, juce::Colour (0xff5fdcee) }, { -40.0f, juce::Colour (0xff5fdcee) }, { -32.0f, juce::Colour (0xff72dfc0) },
                         { -26.0f, juce::Colour (0xffb9d96a) }, { -20.0f, juce::Colour (0xffffd84e) }, { -14.0f, juce::Colour (0xffffb53f) },
                         { -7.0f, juce::Colour (0xffff8433) },  { 0.0f, juce::Colour (0xffff4530) } };

    constexpr float fallPerLook = 0.87f; // about 36 dB a second at 30 looks
}

Scope::Scope()
{
    setInterceptsMouseClicks (false, false);
}

void Scope::follow (const OutputView& output, double sampleRate)
{
    const auto window = static_cast<std::uint32_t> (windowSeconds * sampleRate);
    const auto search = static_cast<std::uint32_t> (searchSeconds * sampleRate);

    // Before the host has said at what rate it plays there is nothing to see.
    if (window < points)
        return;

    const std::uint32_t oldest = output.count() - window - search;
    std::uint32_t start = oldest;

    // The place where it rises through zero the steepest, so that the wave
    // stands still.
    float steepest = 0.0f;
    const std::uint32_t apart = window / points;

    for (std::uint32_t i = 0; i + apart < search; ++i)
    {
        const std::uint32_t at = oldest + i;
        const float before = output.sample (at), after = output.sample (at + apart);

        if (before < 0.0f && after >= 0.0f && after - before > steepest * 1.05f)
        {
            steepest = after - before;
            start = at;
        }
    }

    float highest = quietest;

    for (std::uint32_t i = 0; i < window; ++i)
        highest = juce::jmax (highest, std::abs (output.sample (start + i)));

    std::array<float, points> next;
    bool changed = false;

    for (int i = 0; i < points; ++i)
    {
        const float value = output.sample (start + static_cast<std::uint32_t> (i) * window / points);
        next[static_cast<size_t> (i)] = std::abs (value) < silence ? 0.0f : juce::jlimit (-1.0f, 1.0f, value / highest);
        changed = changed || ! juce::exactlyEqual (next[static_cast<size_t> (i)], wave[static_cast<size_t> (i)]);
    }

    if (changed)
    {
        wave = next;
        repaint();
    }
}

void Scope::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat().reduced (2.0f, 3.0f);

    g.setColour (colour::glassText.withAlpha (0.25f));
    g.fillRect (area.getX(), area.getCentreY() - 0.5f, area.getWidth(), 1.0f);

    juce::Path line;

    for (int i = 0; i < points; ++i)
    {
        const juce::Point<float> point (area.getX() + area.getWidth() * static_cast<float> (i) / static_cast<float> (points - 1),
                                        area.getCentreY() - 0.5f * area.getHeight() * wave[static_cast<size_t> (i)]);

        if (i == 0)
            line.startNewSubPath (point);
        else
            line.lineTo (point);
    }

    g.setColour (colour::glassText.withAlpha (0.16f));
    g.strokePath (line, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved));
    g.setColour (colour::glassText);
    g.strokePath (line, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved));
}

LevelMeter::LevelMeter()
{
    setInterceptsMouseClicks (false, false);
    setSize (width, height);
}

void LevelMeter::follow (float peak)
{
    level = juce::jmax (peak, level * fallPerLook);
    int now = 0;

    for (const auto& step : steps)
        now += level >= std::pow (10.0f, step.decibels / 20.0f) ? 1 : 0;

    if (now != lit)
    {
        lit = now;
        repaint();
    }
}

void LevelMeter::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour (colour::slot);
    g.fillRoundedRectangle (area, 2.0f);

    const float pitch = (area.getHeight() - 2.0f) / static_cast<float> (std::size (steps));

    for (int i = 0; i < static_cast<int> (std::size (steps)); ++i)
    {
        const auto bar = juce::Rectangle<float> (area.getX() + 2.5f, area.getBottom() - 1.0f - pitch * static_cast<float> (i + 1), area.getWidth() - 5.0f, pitch)
                             .reduced (0.0f, 1.3f);
        const auto colour = steps[i].colour;

        if (i < lit)
            drawGlow (g, bar, 1.0f, colour, 2.0f, 0.35f);

        g.setColour (i < lit ? colour : colour.withMultipliedBrightness (0.24f));
        g.fillRoundedRectangle (bar, 1.0f);
    }
}
}

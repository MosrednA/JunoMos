#include "ModWheel.h"

#include "Style.h"

namespace panel
{
namespace
{
    constexpr float wheelWidth = 20.0f;
    constexpr float wheelHeight = 112.0f;
    constexpr float quarterTurn = juce::MathConstants<float>::halfPi;
    constexpr float reach = 0.92f;       // how far the mark turns to both sides of the middle, in radians
    constexpr float ridgeAngle = 0.155f; // from one ridge to the next
    constexpr float lightWidth = 3.0f;
    constexpr float lightGap = 6.0f;     // from the wheel to the light beside it
}

ModWheel::ModWheel (std::atomic<float>& position)
    : wheel (position),
      shown (position.load())
{
    setTitle ("Modulation wheel");
}

void ModWheel::follow()
{
    if (const float now = wheel.load(); ! juce::exactlyEqual (now, shown))
    {
        shown = now;
        repaint();
    }
}

void ModWheel::mouseDown (const juce::MouseEvent&)
{
    atMouseDown = wheel.load();
}

void ModWheel::mouseDrag (const juce::MouseEvent& event)
{
    const float travel = wheelHeight * std::sin (reach);
    wheel.store (juce::jlimit (0.0f, 1.0f, atMouseDown - static_cast<float> (event.getDistanceFromDragStartY()) / travel));
    follow();
}

void ModWheel::paint (juce::Graphics& g)
{
    const auto& accent = accent::cyan;
    const auto face = getLocalBounds().toFloat().withSizeKeepingCentre (wheelWidth, wheelHeight);
    const float radius = 0.5f * wheelHeight;
    const float turned = (2.0f * shown - 1.0f) * reach;

    // Where the front of the wheel shows what is at this angle from its middle.
    const auto heightOf = [&] (float angle) { return face.getCentreY() - radius * std::sin (angle); };

    g.setColour (colour::slot);
    g.fillRoundedRectangle (face.expanded (2.5f), 4.0f);
    g.setColour (colour::frame);
    g.drawRoundedRectangle (face.expanded (3.0f), 4.5f, 1.0f);

    auto round = juce::ColourGradient::vertical (juce::Colours::black, face.getY(), juce::Colours::black, face.getBottom());
    round.addColour (0.2, colour::capDark);
    round.addColour (0.45, colour::capLight.darker (0.35f));
    round.addColour (0.8, colour::capDark);
    g.setGradientFill (round);
    g.fillRoundedRectangle (face, 3.0f);

    // The ridges turn with it, and lie closer together where it curves away.
    for (float angle = turned - 12.0f * ridgeAngle; angle < quarterTurn; angle += ridgeAngle)
    {
        if (angle < -quarterTurn)
            continue;

        const float y = heightOf (angle);
        const float facing = std::cos (angle);
        g.setColour (juce::Colours::black.withAlpha (0.55f * facing));
        g.fillRect (face.getX() + 1.0f, y, wheelWidth - 2.0f, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.16f * facing));
        g.fillRect (face.getX() + 1.0f, y + 1.2f, wheelWidth - 2.0f, 0.7f);
    }

    // The mark on the wheel, and beside it light from rest up to the mark.
    const float mark = heightOf (turned);
    const juce::Rectangle<float> line (face.getX() + 1.0f, mark - 0.9f, wheelWidth - 2.0f, 1.8f);
    const bool raised = shown > 0.0f;

    if (raised)
        drawGlow (g, line, 0.5f, accent.glow, 3.0f, 0.6f);

    g.setColour (raised ? accent.light : accent.scale);
    g.fillRect (line);

    const float top = heightOf (reach), bottom = heightOf (-reach);
    const juce::Rectangle<float> track (face.getRight() + lightGap, top, lightWidth, bottom - top);
    g.setColour (colour::slot);
    g.fillRoundedRectangle (track.expanded (0.8f), 0.5f * lightWidth + 0.8f);

    if (raised)
    {
        drawGlow (g, track.withTop (mark), 0.5f * lightWidth, accent.glow, 4.0f, 0.6f);
        g.setColour (accent.light);
        g.fillRoundedRectangle (track.withTop (mark), 0.5f * lightWidth);
    }
}
}

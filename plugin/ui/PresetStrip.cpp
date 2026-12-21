#include "PresetStrip.h"

#include "Segments.h"
#include "Style.h"

namespace panel
{
namespace
{
    constexpr int displayPadding = 11;
    constexpr float arrowWidth = 7.0f;
    constexpr float arrowHeight = 4.5f;
    constexpr int markGap = 9;
    constexpr int markWidth = 66; // the longest word and its light
    constexpr float markRadius = 3.0f;
    constexpr int scopeWidth = 66;
    constexpr float nameSize = 13.0f;
}

PresetStrip::Display::Display()
    : juce::Button ("Presets")
{
    setTitle ("Presets");
    leaveKeyboardFocusAlone (*this);
    addAndMakeVisible (scope);
}

void PresetStrip::Display::show (const State& newState)
{
    if (newState == state)
        return;

    state = newState;
    resized();
    repaint();
}

juce::Rectangle<int> PresetStrip::Display::nameArea() const
{
    const int right = displayPadding + static_cast<int> (arrowWidth) + markGap + (state.mark == Mark::none ? 0 : markWidth + markGap);
    return getLocalBounds().withTrimmedLeft (displayPadding).withTrimmedRight (right);
}

void PresetStrip::Display::resized()
{
    auto line = nameArea();
    const auto place = line.removeFromRight (scopeWidth);
    scope.setBounds (place);
    scope.setVisible (segmentsWidth (state.name, nameSize) <= static_cast<float> (line.getWidth() - markGap));
}

void PresetStrip::Display::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    drawGlass (g, getLocalBounds().toFloat(), highlighted || state.browserOpen);

    auto line = getLocalBounds().reduced (displayPadding, 0);

    // An arrow at the right: down when clicking opens the browser, up when it closes it.
    const auto box = juce::Rectangle<float> (arrowWidth, arrowHeight).withCentre (line.removeFromRight (static_cast<int> (arrowWidth)).toFloat().getCentre());
    const float tip = state.browserOpen ? box.getY() : box.getBottom();
    const float base = state.browserOpen ? box.getBottom() : box.getY();

    juce::Path arrow;
    arrow.addTriangle (box.getX(), base, box.getRight(), base, box.getCentreX(), tip);
    g.setColour (colour::glassText.withAlpha (highlighted ? 1.0f : 0.7f));
    g.fillPath (arrow);
    line.removeFromRight (markGap);

    if (state.mark != Mark::none)
    {
        auto mark = line.removeFromRight (markWidth);
        drawLight (g, mark.removeFromRight (static_cast<int> (2.0f * markRadius)).toFloat().getCentre(), markRadius, colour::ledOn, colour::ledOn);
        mark.removeFromRight (6);

        g.setFont (lettering (10.0f).withExtraKerningFactor (0.06f));
        g.setColour (colour::glassMark);
        g.drawText (state.mark == Mark::edited ? "EDITED" : "UNSAVED", mark, juce::Justification::centredRight, false);
    }

    drawSegments (g, state.name, nameArea().toFloat(), nameSize, colour::glassText, false);
}

PresetStrip::PresetStrip()
    : previous (CapButton::Symbol::previous, "Previous preset", colour::key),
      next (CapButton::Symbol::next, "Next preset", colour::key),
      save ("SAVE", colour::key)
{
    previous.setComponentID ("presetPrevious");
    display.setComponentID ("presetDisplay");
    next.setComponentID ("presetNext");
    save.setComponentID ("presetSave");
    save.setTitle ("Save preset");

    for (auto* child : std::initializer_list<juce::Component*> { &previous, &display, &next, &save })
        addAndMakeVisible (*child);
}

void PresetStrip::show (const State& state)
{
    display.show (state);

    // SAVE is lit while there is something to save.
    if (const bool now = state.mark != Mark::none; now != toSave)
    {
        toSave = now;
        save.setLit (toSave ? colour::litCyan : colour::key, toSave);
        repaint();
    }
}

void PresetStrip::paint (juce::Graphics& g)
{
    if (toSave)
        drawGlow (g, save.getBounds().toFloat().reduced (1.0f), 4.0f, accent::cyan.glow, static_cast<float> (glow), 0.55f);
}

void PresetStrip::resized()
{
    auto area = getLocalBounds().reduced (glow);
    previous.setBounds (area.removeFromLeft (keyWidth));
    area.removeFromLeft (gap);
    display.setBounds (area.removeFromLeft (displayWidth));
    area.removeFromLeft (gap);
    next.setBounds (area.removeFromLeft (keyWidth));
    area.removeFromLeft (saveGap);
    save.setBounds (area.removeFromLeft (saveWidth));
}
}

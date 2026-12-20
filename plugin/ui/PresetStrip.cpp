#include "PresetStrip.h"

#include "Style.h"

namespace panel
{
namespace
{
    constexpr float corner = 3.0f;
    constexpr int displayPadding = 10;
    constexpr float arrowWidth = 8.0f;
    constexpr float arrowHeight = 5.0f;
    constexpr int markGap = 10;
}

PresetStrip::Display::Display()
    : juce::Button ("Presets")
{
    setTitle ("Presets");
    leaveKeyboardFocusAlone (*this);
}

void PresetStrip::Display::show (const State& newState)
{
    if (newState == state)
        return;

    state = newState;
    repaint();
}

void PresetStrip::Display::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const auto slot = getLocalBounds().toFloat().reduced (0.5f);

    g.setColour (colour::slot);
    g.fillRoundedRectangle (slot, corner);
    g.setColour (highlighted || state.browserOpen ? colour::letteringSoft : colour::frame);
    g.drawRoundedRectangle (slot, corner, 1.0f);

    auto line = getLocalBounds().reduced (displayPadding, 0);

    // An arrow at the right: down when clicking opens the browser, up when it closes it.
    const auto box = juce::Rectangle<float> (arrowWidth, arrowHeight).withCentre (line.removeFromRight (static_cast<int> (arrowWidth)).toFloat().getCentre());
    const float tip = state.browserOpen ? box.getY() : box.getBottom();
    const float base = state.browserOpen ? box.getBottom() : box.getY();

    juce::Path arrow;
    arrow.addTriangle (box.getX(), base, box.getRight(), base, box.getCentreX(), tip);
    g.setColour (colour::ledOn.withAlpha (highlighted ? 1.0f : 0.7f));
    g.fillPath (arrow);
    line.removeFromRight (markGap);

    if (state.mark != Mark::none)
    {
        const juce::String word (state.mark == Mark::edited ? "EDITED" : "UNSAVED");
        const auto font = lettering (9.5f).withExtraKerningFactor (0.12f);

        g.setFont (font);
        g.setColour (colour::ledOn.withAlpha (0.75f));
        g.drawText (word, line.removeFromRight (juce::GlyphArrangement::getStringWidthInt (font, word) + 2),
                    juce::Justification::centredRight, false);
        line.removeFromRight (markGap);
    }

    g.setColour (colour::ledOn);
    g.setFont (lettering (14.0f).withExtraKerningFactor (0.06f));
    g.drawText (state.name, line, juce::Justification::centredLeft, true);
}

PresetStrip::PresetStrip()
    : previous (CapButton::Symbol::previous, "Previous preset", colour::buttonIvory),
      next (CapButton::Symbol::next, "Next preset", colour::buttonIvory),
      save ("SAVE", colour::buttonIvory)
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
}

void PresetStrip::resized()
{
    auto area = getLocalBounds();
    previous.setBounds (area.removeFromLeft (keyWidth));
    area.removeFromLeft (gap);
    display.setBounds (area.removeFromLeft (displayWidth));
    area.removeFromLeft (gap);
    next.setBounds (area.removeFromLeft (keyWidth));
    area.removeFromLeft (saveGap);
    save.setBounds (area.removeFromLeft (saveWidth));
}
}

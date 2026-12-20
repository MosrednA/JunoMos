#include "PresetWidgets.h"

#include "Style.h"

namespace panel
{
namespace
{
    constexpr float corner = 2.5f;
    constexpr float symbolWidth = 7.0f;
    constexpr float symbolHeight = 10.0f;
}

void leaveKeyboardFocusAlone (juce::Button& button)
{
    button.setWantsKeyboardFocus (false);
    button.setMouseClickGrabsKeyboardFocus (false);
}

CapButton::CapButton (const juce::String& wordToShow, juce::Colour capColour)
    : juce::Button (wordToShow),
      word (wordToShow),
      cap (capColour)
{
    leaveKeyboardFocusAlone (*this);
}

CapButton::CapButton (Symbol symbolToShow, const juce::String& title, juce::Colour capColour)
    : juce::Button (title),
      symbol (symbolToShow),
      cap (capColour)
{
    setTitle (title);
    leaveKeyboardFocusAlone (*this);
}

void CapButton::setWord (const juce::String& newWord)
{
    word = newWord;
    setTitle (newWord);
    repaint();
}

void CapButton::setCap (juce::Colour newCap)
{
    cap = newCap;
    repaint();
}

void CapButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    // The same cap as an LedButton's, with room below for its shadow.
    const auto rest = getLocalBounds().toFloat().reduced (1.0f, 0.5f).withTrimmedBottom (2.0f);
    const bool pressed = down && isEnabled();
    const auto face = pressed ? rest.translated (0.0f, 1.0f) : rest;
    const auto tone = ! isEnabled() ? colour::capDisabled
                    : pressed       ? cap.darker (0.25f)
                    : highlighted   ? cap.brighter (0.12f)
                                    : cap;

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (rest.translated (0.0f, 2.0f), corner);
    g.setGradientFill (juce::ColourGradient::vertical (tone.brighter (0.25f), face.getY(), tone.darker (0.25f), face.getBottom()));
    g.fillRoundedRectangle (face, corner);
    g.setColour (colour::slot);
    g.drawRoundedRectangle (face, corner, 1.0f);

    g.setColour (! isEnabled()                        ? colour::letteringSoft.withAlpha (0.55f)
                 : cap.getPerceivedBrightness() > 0.5f ? colour::body
                                                       : colour::lettering);

    if (! symbol.has_value())
    {
        g.setFont (lettering (11.0f).withExtraKerningFactor (0.06f));
        g.drawText (word, face, juce::Justification::centred, false);
        return;
    }

    const auto box = juce::Rectangle<float> (symbolWidth, symbolHeight).withCentre (face.getCentre());
    const float tip = *symbol == Symbol::previous ? box.getX() : box.getRight();
    const float base = *symbol == Symbol::previous ? box.getRight() : box.getX();

    juce::Path arrow;
    arrow.addTriangle (base, box.getY(), base, box.getBottom(), tip, box.getCentreY());
    g.fillPath (arrow);
}

Chip::Chip (const juce::String& text)
    : juce::Button (text)
{
    setButtonText (text);
    leaveKeyboardFocusAlone (*this);
}

void Chip::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto area = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    const auto fill = on ? colour::bandSound : colour::body;

    g.setColour (down ? fill.darker (0.2f) : fill);
    g.fillRoundedRectangle (area, corner);
    g.setColour (on            ? colour::bandSound.brighter (0.35f)
                 : highlighted ? colour::letteringSoft
                               : colour::frame);
    g.drawRoundedRectangle (area, corner, 1.0f);

    g.setColour (on || highlighted ? colour::lettering : colour::lettering.withAlpha (0.8f));
    g.setFont (lettering (10.0f).withExtraKerningFactor (0.08f));
    g.drawText (getButtonText(), getLocalBounds(), juce::Justification::centred, false);
}

TagChips::TagChips (const juce::String& idPrefix)
{
    for (int i = 0; i < junomos::tagCount; ++i)
    {
        const juce::String name (junomos::tagName (static_cast<junomos::Tag> (i)));
        auto chip = std::make_unique<Chip> (name.toUpperCase());
        chip->setComponentID (idPrefix + ":" + name);
        chip->setTitle (name);
        chip->setClickingTogglesState (true);
        chip->onClick = [this] { if (onChange != nullptr) onChange(); };
        addAndMakeVisible (*chip);
        chips.push_back (std::move (chip));
    }
}

junomos::TagSet TagChips::tags() const
{
    junomos::TagSet set;

    for (int i = 0; i < junomos::tagCount; ++i)
        set.set (static_cast<junomos::Tag> (i), chips[static_cast<size_t> (i)]->getToggleState());

    return set;
}

void TagChips::setTags (junomos::TagSet set)
{
    for (int i = 0; i < junomos::tagCount; ++i)
        chips[static_cast<size_t> (i)]->setToggleState (set.has (static_cast<junomos::Tag> (i)), juce::dontSendNotification);
}

void TagChips::resized()
{
    const int chipWidth = (getWidth() - (columns - 1) * gap) / columns;

    for (int i = 0; i < junomos::tagCount; ++i)
        chips[static_cast<size_t> (i)]->setBounds ((i % columns) * (chipWidth + gap), (i / columns) * (chipHeight + gap),
                                                   chipWidth, chipHeight);
}

juce::String tagWords (junomos::TagSet set)
{
    juce::StringArray words;

    for (int i = 0; i < junomos::tagCount; ++i)
        if (const auto tag = static_cast<junomos::Tag> (i); set.has (tag))
            words.add (juce::String (junomos::tagName (tag)).toUpperCase());

    return words.joinIntoString (juce::String::fromUTF8 ("  \xc2\xb7  "));
}
}

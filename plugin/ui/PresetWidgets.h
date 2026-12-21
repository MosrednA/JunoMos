#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "junomos/presets.h"

namespace panel
{
/** Keeps a button from taking the keyboard when it is clicked: the name
    being typed, or the host, keeps it. */
void leaveKeyboardFocusAlone (juce::Button&);

/** A key cap with a word or a symbol on it. */
class CapButton : public juce::Button
{
public:
    enum class Symbol
    {
        previous,
        next
    };

    CapButton (const juce::String& word, juce::Colour capColour);
    CapButton (Symbol, const juce::String& title, juce::Colour capColour);

    void setWord (const juce::String&);
    void setCap (juce::Colour);

    /** Another cap, with light in it or not. */
    void setLit (juce::Colour, bool lit);

    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    juce::String word;
    std::optional<Symbol> symbol;
    juce::Colour cap;
    bool lit = false;
};

/** A small flat label to click: lit while it is switched on. */
class Chip : public juce::Button
{
public:
    explicit Chip (const juce::String& text);

    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

/** The tags as chips that switch on and off, four to a row, in the order of
    junomos::Tag. */
class TagChips : public juce::Component
{
public:
    /** A chip's component id is the prefix, a colon and the tag's name. */
    explicit TagChips (const juce::String& idPrefix);

    junomos::TagSet tags() const;
    void setTags (junomos::TagSet);

    /** Called after a click on a chip. */
    std::function<void()> onChange;

    void resized() override;

    static constexpr int columns = 4;
    static constexpr int rows = (junomos::tagCount + columns - 1) / columns;
    // Four full rows of chips (16 tags): 20
    // and 3 leave the form room for two lines of what went wrong.
    static constexpr int chipHeight = 20;
    static constexpr int gap = 3;
    static constexpr int height = rows * chipHeight + (rows - 1) * gap;

private:
    std::vector<std::unique_ptr<Chip>> chips; // one for each tag
};

/** The tags of a set in capitals with a dot between them, as they are printed
    next to a preset. */
juce::String tagWords (junomos::TagSet);
}

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <span>
#include <vector>

#include "Style.h"

namespace panel
{
/** What one control of a section does, in a sentence or two. */
struct HelpLine
{
    const char* control; // as it is printed on the panel
    const char* text;
};

/** The explanation of one section of the panel, shown while the mouse is over
    the "?" in its band. */
struct Help
{
    const char* id;    // names the "?" for the snapshot tool: help:<id>
    const char* title; // the section's name, as printed in its band
    const char* about; // what the section is for
    std::span<const HelpLine> lines;
};

/** The sections, in the order of the panel. The texts are in Help.cpp. */
namespace help
{
    extern const Help dco, hpf, vcf, vca, env, chorus;
    extern const Help hold, arpeggio, lfo, bender;
    extern const Help voice, touch, lfo2, filterExtras, chorusExtras;
}

/** The "?" at the end of a section's band. */
class HelpMark : public juce::Component
{
public:
    static constexpr int size = 14;

    HelpMark (const Help&, const Accent&);

    /** Called with true when the mouse comes over the mark, with false when
        it leaves. */
    std::function<void (bool)> onHover;

    /** What the mouse does by coming over the mark and leaving it. */
    void hover (bool isOver);

    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    const Accent& accent;
    bool over = false;
};

/** The card with a section's explanation. It is only looked at: the mouse
    goes through it. */
class HelpCard : public juce::Component
{
public:
    static constexpr int width = 392;

    HelpCard();

    /** Sets what the card says, and the colours of the section. */
    void setHelp (const Help&, const Accent&);

    /** How high the card has to be for what it says. */
    int neededHeight() const { return height; }

    void paint (juce::Graphics&) override;

private:
    struct Row
    {
        juce::String control;
        juce::TextLayout text;
        int top;
    };

    juce::String title;
    const Accent* accent = &accent::orange;
    juce::TextLayout about;
    int aboutTop = 0;
    int ruleY = 0;
    std::vector<Row> rows;
    int height = 0;
};
}

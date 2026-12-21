#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "PresetWidgets.h"
#include "Scope.h"

namespace panel
{
/** What sits in the title bar: the name of the preset in use in a small
    display, a key to either side to step to the one before and after, and a
    key to save. Clicking the display opens and closes the browser. The
    editor gives the keys their work. */
class PresetStrip : public juce::Component
{
public:
    /** How the panel stands to the preset whose name is shown. */
    enum class Mark
    {
        none,    // the panel is that preset
        edited,  // a control has been moved since
        unsaved  // no preset has that name: it was deleted, or never was on this computer
    };

    struct State
    {
        juce::String name;
        Mark mark = Mark::none;
        bool browserOpen = false;

        bool operator== (const State&) const = default;
    };

    /** The glass with the name in it, the wave that sounds now, and a mark
        when the panel is not the preset. The wave makes room for a name that
        needs it. */
    class Display : public juce::Button
    {
    public:
        Display();

        void show (const State&);
        void paintButton (juce::Graphics&, bool highlighted, bool down) override;
        void resized() override;

        Scope scope;

    private:
        /** Where the name may stand while the wave is away. */
        juce::Rectangle<int> nameArea() const;

        State state;
    };

    PresetStrip();

    void show (const State&);

    void paint (juce::Graphics&) override;
    void resized() override;

    CapButton previous;
    Display display;
    CapButton next;
    CapButton save;

    static constexpr int keyWidth = 28;
    static constexpr int displayWidth = 330;
    static constexpr int saveWidth = 56;
    static constexpr int gap = 4;
    static constexpr int saveGap = 12;
    static constexpr int glow = 7; // around everything, for the light of SAVE
    static constexpr int width = 2 * (keyWidth + gap) + displayWidth + saveGap + saveWidth + 2 * glow;
    static constexpr int height = 27 + 2 * glow;

    /** From the strip's left side to the middle of the display. */
    static constexpr int displayCentre = glow + keyWidth + gap + displayWidth / 2;

private:
    bool toSave = false; // SAVE is lit: the panel is not kept as it is
};
}

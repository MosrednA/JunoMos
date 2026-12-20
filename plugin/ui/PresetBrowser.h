#pragma once

#include <functional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "PresetWidgets.h"

class JunoMosProcessor;

namespace panel
{
/** The presets, laid over the top row of the panel: on the left what to
    show (all, factory or the user's own, and tags that narrow it down), in
    the middle the list, where a click loads a preset, on the right the
    preset in use with what can be done to it: save, save as, edit its name
    and tags, delete.

    It also does the stepping and saving for the keys in the title bar, so
    that they act on the same list. Everything here is for the message
    thread. */
class PresetBrowser : public juce::Component,
                      private juce::ListBoxModel
{
public:
    explicit PresetBrowser (JunoMosProcessor&);
    ~PresetBrowser() override;

    /** Reads the user's folder again and shows the browser. */
    void open();
    void close();

    /** Loads the preset after (1) or before (-1) the one in use: among those
        in the list while the browser is open, among all of them while it is
        closed. It goes round at the ends. */
    void step (int direction);

    /** Saves the panel over the user's preset in use. A factory preset, or a
        panel that is no preset, needs a name first: the browser opens and
        asks for one. */
    void save();

    /** Looks whether the preset in use, or whether the panel still matches
        it, was changed from elsewhere, and shows that. Call it regularly. */
    void follow();

    /** Called after anything here changed the preset in use, the user's
        presets, or whether the browser is open. */
    std::function<void()> onChange;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    enum class Scope
    {
        all,
        factory,
        user
    };

    /** What the right-hand side is busy with. */
    enum class Mode
    {
        browse,
        saveAs,     // asking for a name and tags
        edit,       // changing the name and tags of the user's preset in use
        askReplace, // the name asked for is already one of the user's presets
        askDelete
    };

    enum class Kind
    {
        factory,
        user,
        unsaved // no preset has the name: it was deleted, or never was on this computer
    };

    /** A line of the list: a copy, because the library's own are gone after
        every change. */
    struct Entry
    {
        juce::String name;
        junomos::TagSet tags;
        bool factory = true;
    };

    struct InUse
    {
        juce::String name;
        Kind kind = Kind::unsaved;
        junomos::TagSet tags;
        bool edited = false;

        bool operator== (const InUse&) const = default;
    };

    class Row;
    class CloseButton;

    // juce::ListBoxModel
    int getNumRows() override;
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override {}
    juce::Component* refreshComponentForRow (int row, bool selected, juce::Component* existing) override;

    std::vector<Entry> matching (Scope, junomos::TagSet) const;
    InUse readInUse() const;
    Scope scope() const;
    bool filtering() const;
    int rowInUse() const;
    juce::String freeName (const juce::String& wanted) const;

    void showAll();
    void showInUse();
    void bringInUseIntoView();
    void clearFilter();
    void load (Entry);
    void changed();

    void setMode (Mode);
    void beginSaveAs();
    void beginEdit();
    void confirm();
    void cancel();
    void saveAs();
    void applyEdit();
    void remove();
    void fail (const juce::String& why);

    void paintFilter (juce::Graphics&) const;
    void paintEmptyList (juce::Graphics&) const;
    void paintInUse (juce::Graphics&) const;
    void paintQuestion (juce::Graphics&) const;

    JunoMosProcessor& synth;

    std::vector<Entry> entries; // what the list shows
    int total = 0;              // how many presets there are
    InUse inUse;
    Mode mode = Mode::browse;

    // What Save As asked for, kept while the question about replacing is open.
    juce::String wantedName;
    junomos::TagSet wantedTags;

    // What went wrong last, in the library's own words.
    juce::String error;

    juce::Rectangle<int> filterZone, listZone, actionZone;

    std::unique_ptr<CloseButton> closeButton;

    Chip showAllChip { "ALL" };
    Chip showFactoryChip { "FACTORY" };
    Chip showUserChip { "USER" };
    TagChips filterTags { "filterTag" };
    Chip clearChip { "CLEAR FILTER" };

    juce::ListBox list;

    CapButton saveButton;
    CapButton saveAsButton;
    CapButton editButton;
    CapButton deleteButton;

    juce::TextEditor nameField;
    TagChips formTags { "formTag" };
    CapButton cancelButton;
    CapButton confirmButton;
};
}

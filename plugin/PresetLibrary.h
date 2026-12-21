#pragma once

#include <vector>

#include <juce_core/juce_core.h>

#include "junomos/presets.h"

/** A named setting of the panel: one that comes with the instrument, or one
    of the user's own, which is a file. */
struct Preset
{
    juce::String name;
    junomos::TagSet tags;
    junomos::Patch patch;

    /** Where a user preset is kept; no file for a factory preset. */
    juce::File file;

    bool isFactory() const { return file == juce::File(); }
};

/** The factory presets and the user's own, which are files in one folder.
    Not thread-safe: use it on the message thread.

    Every change reads the folder again, so a `Preset` reference or pointer
    obtained before `refresh`, `save`, `update` or `remove` is no longer
    valid after it. */
class PresetLibrary
{
public:
    /** The folder is only created when the first preset is saved. */
    explicit PresetLibrary (juce::File userFolder);

    /** Documents/JunoMos/Presets. */
    static juce::File defaultFolder();

    static constexpr auto fileExtension = ".junomospreset";

    const juce::File& folder() const { return userFolder; }

    /** Looks in another folder from now on, and reads it. */
    void setFolder (juce::File newFolder);

    /** Reads the folder again: another instance may have saved something. */
    void refresh();

    /** The factory presets in their own order, then the user's by name. */
    const std::vector<Preset>& all() const { return presets; }

    /** A factory preset or a user preset by name (case is ignored), or null. */
    const Preset* find (const juce::String& name, bool factory) const;

    /** Writes a user preset, replacing the user's own one of that name. The
        name of a factory preset is refused. */
    juce::Result save (const juce::String& name, junomos::TagSet tags, const junomos::Patch& patch);

    /** Gives a user preset another name, other tags or both. */
    juce::Result update (const Preset& preset, const juce::String& name, junomos::TagSet tags);

    /** Moves a user preset's file to the recycle bin. */
    juce::Result remove (const Preset& preset);

private:
    /** A file named after the preset that no other preset is kept in. */
    juce::File unusedFileFor (const juce::String& name) const;
    juce::Result write (const juce::File& file, const juce::String& name, junomos::TagSet tags,
                        const junomos::Patch& patch) const;

    juce::File userFolder;
    std::vector<Preset> presets;
};

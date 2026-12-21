#include "PresetLibrary.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "PanelParameters.h"

namespace
{
    // The file: <JunoMosPreset version="2" name="..." tags="Pad,Warm"> with one
    // <Value id="vcfFreq" value="5.5"/> per control of the panel. The version
    // is 2 since the sliders follow the recorded instrument (2026-12-21). A
    // file of version 1 holds the positions of the builds before that; it is
    // read as it stands and sounds different (the user: no conversion while
    // this is a beta).
    constexpr auto rootTag = "JunoMosPreset";
    constexpr auto valueTag = "Value";
    constexpr int formatVersion = 2;

    juce::String tagsToText (junomos::TagSet tags)
    {
        juce::StringArray names;

        for (int i = 0; i < junomos::tagCount; ++i)
            if (const auto tag = static_cast<junomos::Tag> (i); tags.has (tag))
                names.add (junomos::tagName (tag));

        return names.joinIntoString (",");
    }

    /** A tag this build does not know is left out: a later build may have more. */
    junomos::TagSet tagsFromText (const juce::String& text)
    {
        junomos::TagSet tags;
        const auto names = juce::StringArray::fromTokens (text, ",", {});

        for (int i = 0; i < junomos::tagCount; ++i)
            if (const auto tag = static_cast<junomos::Tag> (i); names.contains (junomos::tagName (tag), true))
                tags.set (tag, true);

        return tags;
    }

    /** Reads one file. A control the file does not name keeps the setting of
        a new instance; a control this build does not know is ignored,
        whatever its value, so that a preset from a later build still loads.
        The value of a control this build knows has to be a number, or the
        file is refused, and is held to the control's range. */
    std::optional<Preset> read (const juce::File& file)
    {
        const auto xml = juce::parseXML (file);

        if (xml == nullptr || ! xml->hasTagName (rootTag))
            return std::nullopt;

        const auto name = xml->getStringAttribute ("name").trim();

        if (name.isEmpty())
            return std::nullopt;

        Preset preset { name, tagsFromText (xml->getStringAttribute ("tags")), junomos::factoryPresets().front().patch, file };

        for (const auto* value : xml->getChildWithTagNameIterator (valueTag))
        {
            const auto id = value->getStringAttribute ("id");
            const auto known = panelParameters();
            const auto parameter = std::find_if (known.begin(), known.end(),
                                                 [&id] (const auto& candidate) { return id == candidate.id; });

            if (parameter == known.end())
                continue;

            const auto text = value->getStringAttribute ("value");

            if (! text.containsOnly ("0123456789.-") || text.isEmpty())
                return std::nullopt;

            const float number = text.getFloatValue();

            if (! std::isfinite (number))
                return std::nullopt;

            parameter->set (preset.patch, std::clamp (number, parameter->minimum, parameter->maximum));
        }

        return preset;
    }
}

PresetLibrary::PresetLibrary (juce::File folderToUse)
    : userFolder (std::move (folderToUse))
{
    refresh();
}

juce::File PresetLibrary::defaultFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("JunoMos").getChildFile ("Presets");
}

void PresetLibrary::setFolder (juce::File newFolder)
{
    userFolder = std::move (newFolder);
    refresh();
}

void PresetLibrary::refresh()
{
    presets.clear();

    for (const auto& factory : junomos::factoryPresets())
        presets.push_back ({ factory.name, factory.tags, factory.patch, {} });

    std::vector<Preset> own;

    for (const auto& file : userFolder.findChildFiles (juce::File::findFiles, false, juce::String ("*") + fileExtension))
        if (auto preset = read (file))
            own.push_back (std::move (*preset));

    std::sort (own.begin(), own.end(),
               [] (const Preset& a, const Preset& b) { return a.name.compareNatural (b.name) < 0; });

    for (auto& preset : own)
        presets.push_back (std::move (preset));
}

const Preset* PresetLibrary::find (const juce::String& name, bool factory) const
{
    for (const auto& preset : presets)
        if (preset.isFactory() == factory && preset.name.equalsIgnoreCase (name))
            return &preset;

    return nullptr;
}

juce::File PresetLibrary::unusedFileFor (const juce::String& name) const
{
    return userFolder.getNonexistentChildFile (juce::File::createLegalFileName (name), fileExtension);
}

juce::Result PresetLibrary::write (const juce::File& file, const juce::String& name, junomos::TagSet tags,
                                   const junomos::Patch& patch) const
{
    juce::XmlElement xml (rootTag);
    xml.setAttribute ("version", formatVersion);
    xml.setAttribute ("name", name);
    xml.setAttribute ("tags", tagsToText (tags));

    for (const auto& parameter : panelParameters())
    {
        auto* value = xml.createNewChildElement (valueTag);
        value->setAttribute ("id", parameter.id);
        value->setAttribute ("value", juce::String (parameter.get (patch), 2));
    }

    if (! userFolder.createDirectory() || ! xml.writeTo (file))
        return juce::Result::fail ("Could not write " + file.getFullPathName());

    return juce::Result::ok();
}

juce::Result PresetLibrary::save (const juce::String& name, junomos::TagSet tags, const junomos::Patch& patch)
{
    const auto trimmed = name.trim();

    if (trimmed.isEmpty() || juce::File::createLegalFileName (trimmed).isEmpty())
        return juce::Result::fail ("Give the preset a name.");

    if (find (trimmed, true) != nullptr)
        return juce::Result::fail ("A factory preset is already called that.");

    // Another instance may have saved something under this name.
    refresh();

    // One that differs only in capitals is the same preset and keeps its
    // file. Any other name gets a file of its own: "Bass/1" and "Bass1" are
    // the same as file names.
    const auto* existing = find (trimmed, false);
    const auto file = existing != nullptr ? existing->file : unusedFileFor (trimmed);
    const auto result = write (file, trimmed, tags, patch);
    refresh();
    return result;
}

juce::Result PresetLibrary::update (const Preset& preset, const juce::String& name, junomos::TagSet tags)
{
    if (preset.isFactory())
        return juce::Result::fail ("A factory preset cannot be changed. Save it under another name.");

    // `preset` may be one of ours, and is gone after the folder is read again.
    const auto oldFile = preset.file;
    const auto oldName = preset.name;
    const auto patch = preset.patch;
    const auto trimmed = name.trim();

    if (trimmed.isEmpty() || juce::File::createLegalFileName (trimmed).isEmpty())
        return juce::Result::fail ("Give the preset a name.");

    if (find (trimmed, true) != nullptr)
        return juce::Result::fail ("A factory preset is already called that.");

    refresh();

    if (const auto* other = find (trimmed, false); other != nullptr && other->file != oldFile)
        return juce::Result::fail ("Another preset is already called that.");

    const auto newFile = trimmed.equalsIgnoreCase (oldName) ? oldFile : unusedFileFor (trimmed);
    const auto result = write (newFile, trimmed, tags, patch);

    if (result.wasOk() && newFile != oldFile)
        oldFile.deleteFile();

    refresh();
    return result;
}

juce::Result PresetLibrary::remove (const Preset& preset)
{
    if (preset.isFactory())
        return juce::Result::fail ("A factory preset cannot be deleted.");

    const auto file = preset.file;
    const bool moved = file.moveToTrash();
    refresh();

    return moved ? juce::Result::ok() : juce::Result::fail ("Could not delete " + file.getFullPathName());
}

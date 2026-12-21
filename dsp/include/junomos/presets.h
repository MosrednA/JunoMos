#pragma once

#include "junomos/patch.h"

#include <cstdint>
#include <initializer_list>
#include <span>

namespace junomos
{

/** What a patch can be filed under: the kind of sound first, then how it
    comes across, then what it asks of the hands (one voice, all six on one
    key, or keys that answer to how hard they are struck), and last whether
    it is one of the 56 patches of the instrument's own memory. A new tag
    goes at the end: the order is the order of the chips in the browser. */
enum class Tag
{
    pad,
    strings,
    brass,
    bass,
    lead,
    keys,
    pluck,
    organ,
    effect,
    warm,
    bright,
    moving,
    mono,
    unison,
    velocity,
    original
};

inline constexpr int tagCount = 16;

/** The tag as it is shown and as it is written in a preset file. */
const char* tagName (Tag) noexcept;

/** Some of the tags, or none. */
class TagSet
{
public:
    constexpr TagSet() = default;

    constexpr TagSet (std::initializer_list<Tag> tags) noexcept
    {
        for (const Tag tag : tags)
            bits |= bit (tag);
    }

    constexpr bool has (Tag tag) const noexcept { return (bits & bit (tag)) != 0; }
    constexpr bool hasAll (TagSet other) const noexcept { return (bits & other.bits) == other.bits; }
    constexpr bool empty() const noexcept { return bits == 0; }

    constexpr void set (Tag tag, bool on) noexcept
    {
        bits = on ? (bits | bit (tag)) : (bits & ~bit (tag));
    }

    constexpr bool operator== (const TagSet&) const noexcept = default;

private:
    static constexpr std::uint32_t bit (Tag tag) noexcept { return std::uint32_t { 1 } << static_cast<int> (tag); }

    std::uint32_t bits = 0;
};

/** A patch that comes with the plugin. Most are our own settings of the
    panel for the kinds of sound the instrument is known for; the ones
    tagged Tag::original are the 56 patches of the instrument's memory, as
    its patch chart sets them. */
struct FactoryPreset
{
    const char* name;
    TagSet tags;
    Patch patch;
};

/** The first one is the panel a new instance opens with. */
std::span<const FactoryPreset> factoryPresets() noexcept;

} // namespace junomos

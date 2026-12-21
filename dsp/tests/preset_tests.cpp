#include "junomos/engine.h"
#include "junomos/presets.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace junomos;

TEST_CASE ("factory presets have a name of their own and at least one tag", "[presets]")
{
    const auto presets = factoryPresets();
    REQUIRE (presets.size() >= 10);

    for (size_t i = 0; i < presets.size(); ++i)
    {
        INFO (presets[i].name);
        CHECK (std::strlen (presets[i].name) > 0);
        CHECK (! presets[i].tags.empty());

        for (size_t j = 0; j < i; ++j)
            CHECK (std::strcmp (presets[i].name, presets[j].name) != 0);
    }
}

TEST_CASE ("every tag has a name", "[presets]")
{
    for (int i = 0; i < tagCount; ++i)
        CHECK (std::strlen (tagName (static_cast<Tag> (i))) > 0);

    TagSet tags { Tag::pad, Tag::warm };
    CHECK (tags.has (Tag::pad));
    CHECK (! tags.has (Tag::bass));
    CHECK (tags.hasAll ({ Tag::warm }));
    CHECK (! tags.hasAll ({ Tag::warm, Tag::bass }));

    tags.set (Tag::pad, false);
    CHECK (tags == TagSet { Tag::warm });
}

TEST_CASE ("the tags for the extras say what the patch does", "[presets]")
{
    for (const auto& preset : factoryPresets())
    {
        INFO (preset.name);
        const Patch& patch = preset.patch;

        CHECK (preset.tags.has (Tag::mono) == (patch.assign == VoiceAssign::mono));
        CHECK (preset.tags.has (Tag::unison) == (patch.assign == VoiceAssign::unison));
        CHECK (preset.tags.has (Tag::velocity) == (patch.velocityVca > 0.0 || patch.velocityVcf > 0.0));
    }
}

TEST_CASE ("the patches of the instrument's memory are all there and use nothing it does not have", "[presets]")
{
    const Patch untouched;
    int expected = 11;
    int count = 0;

    for (const auto& preset : factoryPresets())
    {
        if (! preset.tags.has (Tag::original))
            continue;

        INFO (preset.name);
        const Patch& patch = preset.patch;

        // Seven banks of eight, each under its bank and number.
        CHECK (std::atoi (preset.name) == expected);
        expected += expected % 10 == 8 ? 3 : 1;
        ++count;

        CHECK (patch.assign == VoiceAssign::poly);
        CHECK (patch.portamento == 0.0);
        CHECK (patch.velocityVca == 0.0);
        CHECK (patch.velocityVcf == 0.0);
        CHECK (patch.aftertouchVcf == 0.0);
        CHECK (! patch.filterEnvelope);
        CHECK (patch.drive == untouched.drive);
        CHECK (patch.drift == 0.0);
        CHECK (patch.chorusDepth == untouched.chorusDepth);
        CHECK (patch.chorusNoise == 0.0);
        CHECK (patch.lfo2Depth == 0.0);
        CHECK (! (patch.chorusI && patch.chorusII));

        // Not in the instrument's memory.
        CHECK (patch.bendDco == untouched.bendDco);
        CHECK (patch.bendVcf == untouched.bendVcf);
    }

    CHECK (count == 56);
}

TEST_CASE ("every factory preset sounds, and a full chord stays under full scale", "[presets]")
{
    for (const auto& preset : factoryPresets())
    {
        INFO (preset.name);

        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (preset.patch);

        std::vector<float> left (480), right (480);

        // Half a second before the keys, as a player leaves it: a patch that
        // plays the filter alone (72 of the instrument's memory) needs its
        // filters to be ringing already.
        for (int block = 0; block < 50; ++block)
            engine.process (left.data(), right.data(), 480);

        for (int note : { 48, 55, 60, 64, 67, 72 })
            engine.noteOn (note, 1.0);

        float peak = 0.0f;

        // Three seconds: the slowest attack among them takes more than one.
        for (int block = 0; block < 300; ++block)
        {
            engine.process (left.data(), right.data(), 480);

            for (size_t i = 0; i < left.size(); ++i)
                peak = std::max ({ peak, std::abs (left[i]), std::abs (right[i]) });
        }

        // In MONO and UNISON the six keys are one note.
        CHECK (peak < 1.0f);
        CHECK (peak > (preset.patch.assign == VoiceAssign::poly ? 0.05f : 0.02f));
    }
}

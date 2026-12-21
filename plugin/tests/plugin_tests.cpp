// What the plugin's shell does by itself: the user's presets as files, and
// the sliders a host automates.

#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

#include <juce_audio_utils/juce_audio_utils.h>

#include "../PanelParameters.h"
#include "../Processor.h"

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    return Catch::Session().run (argc, argv);
}

namespace
{
    /** A folder for presets that is gone after the test. */
    struct PresetFolder
    {
        PresetFolder()
            : folder (juce::File::createTempFile ("JunoMos_presets"))
        {
        }

        ~PresetFolder() { folder.deleteRecursively(); }

        juce::File folder;
    };

    junomos::Patch patchWithSub (double sub)
    {
        junomos::Patch patch;
        patch.sub = sub;
        return patch;
    }

    double subOf (const PresetLibrary& library, const juce::String& name)
    {
        const auto* preset = library.find (name, false);
        return preset != nullptr ? preset->patch.sub : -1.0;
    }

    void set (JunoMosProcessor& processor, const char* id, float value)
    {
        auto* parameter = processor.state.getParameter (id);
        REQUIRE (parameter != nullptr);
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    }

    constexpr double rate = 48000.0;

    /** Where the automation starts: a whole number of blocks of any size used. */
    constexpr int rampStart = 1024 * 47;

    /** A chord while VCA LEVEL is automated in a straight line, in blocks of
        this size: the value a host leaves is the one at a block's end. */
    std::vector<float> levelRamp (int blockSize)
    {
        constexpr int total = rampStart + 1024 * 24;
        JunoMosProcessor processor;

        // GATE and a filter that stands still, so that only LEVEL moves.
        set (processor, parameterId::vcaMode, 1.0f);
        set (processor, parameterId::vcfEnv, 0.0f);
        set (processor, parameterId::chorusI, 0.0f);
        set (processor, parameterId::vcaLevel, 2.0f);
        processor.setRateAndBufferSizeDetails (rate, blockSize);
        processor.prepareToPlay (rate, blockSize);

        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), 0);

        std::vector<float> made;
        juce::AudioBuffer<float> buffer (2, blockSize);

        for (int done = 0; done < total; done += blockSize)
        {
            const int ramped = std::max (0, done + blockSize - rampStart);
            set (processor, parameterId::vcaLevel, 2.0f + 6.0f * static_cast<float> (ramped) / static_cast<float> (total - rampStart));
            processor.processBlock (buffer, midi);
            midi.clear();
            made.insert (made.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
        }

        return made;
    }
}

TEST_CASE ("names that make the same file name are presets of their own", "[presets]")
{
    const PresetFolder place;
    PresetLibrary library (place.folder);

    REQUIRE (library.save ("Bass/1", {}, patchWithSub (9.0)).wasOk());
    REQUIRE (library.save ("Bass1", {}, patchWithSub (1.0)).wasOk());
    CHECK (subOf (library, "Bass/1") == 9.0);
    CHECK (subOf (library, "Bass1") == 1.0);

    // Another name for a third one, that falls on the same file again.
    REQUIRE (library.save ("Other", {}, patchWithSub (5.0)).wasOk());
    REQUIRE (library.update (*library.find ("Other", false), "Bass:1", {}).wasOk());
    CHECK (subOf (library, "Bass/1") == 9.0);
    CHECK (subOf (library, "Bass1") == 1.0);
    CHECK (subOf (library, "Bass:1") == 5.0);
    CHECK (library.find ("Other", false) == nullptr);
    CHECK (place.folder.getNumberOfChildFiles (juce::File::findFiles) == 3);
}

TEST_CASE ("saving a name again replaces that preset, whatever its capitals", "[presets]")
{
    const PresetFolder place;
    PresetLibrary library (place.folder);
    PresetLibrary otherInstance (place.folder);

    REQUIRE (otherInstance.save ("My Pad", {}, patchWithSub (3.0)).wasOk());
    REQUIRE (library.save ("my pad", {}, patchWithSub (4.0)).wasOk());
    CHECK (subOf (library, "My Pad") == 4.0);
    CHECK (library.find ("My Pad", false)->name == "my pad");
    CHECK (place.folder.getNumberOfChildFiles (juce::File::findFiles) == 1);

    // Tags and capitals change without another file.
    REQUIRE (library.update (*library.find ("my pad", false), "My Pad", { junomos::Tag::pad }).wasOk());
    CHECK (library.find ("My Pad", false)->tags.has (junomos::Tag::pad));
    CHECK (place.folder.getNumberOfChildFiles (juce::File::findFiles) == 1);
}

TEST_CASE ("an automated slider moves as smoothly in large blocks as in small ones", "[automation]")
{
    const auto fine = levelRamp (32);
    const auto coarse = levelRamp (1024);
    REQUIRE (fine.size() == coarse.size());

    double difference = 0.0, whole = 0.0;

    for (size_t i = static_cast<size_t> (rampStart); i < fine.size(); ++i)
    {
        difference += std::pow (static_cast<double> (coarse[i] - fine[i]), 2.0);
        whole += std::pow (static_cast<double> (fine[i]), 2.0);
    }

    const double decibels = 10.0 * std::log10 (difference / whole);
    INFO ("difference " << decibels << " dB");
    CHECK (decibels < -60.0);
}

TEST_CASE ("a step in a slider is there at once, in a block of any size", "[automation]")
{
    JunoMosProcessor processor;
    set (processor, parameterId::vcaMode, 1.0f);
    set (processor, parameterId::vcaLevel, 2.0f);
    processor.setRateAndBufferSizeDetails (rate, 4096);
    processor.prepareToPlay (rate, 4096);

    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer (2, 4096);
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), 0);

    for (int block = 0; block < 12; ++block)
    {
        processor.processBlock (buffer, midi);
        midi.clear();
    }

    set (processor, parameterId::vcaLevel, 8.0f);
    processor.processBlock (buffer, midi);
    const float early = buffer.getRMSLevel (0, 1500, 1200);
    const float late = buffer.getRMSLevel (0, 2800, 1200);
    CHECK (early / late > 0.9f);
}

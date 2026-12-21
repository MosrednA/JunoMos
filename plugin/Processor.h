#pragma once

#include <array>
#include <atomic>
#include <vector>

#include <juce_audio_utils/juce_audio_utils.h>

#include "OutputView.h"
#include "PresetLibrary.h"
#include "WindowScale.h"
#include "junomos/engine.h"

/** The plugin shell around junomos::Engine: parameters, MIDI, state and the
    presets. */
class JunoMosProcessor : public juce::AudioProcessor
{
public:
    JunoMosProcessor();

    juce::AudioProcessorValueTreeState state;

    /** The bender lever in the editor, -1 to 1. It adds to the pitch wheel
        that arrives over MIDI. */
    std::atomic<float> panelBend { 0.0f };

    /** The pitch wheel as it last arrived, -1 to 1. The panel only looks. */
    std::atomic<float> pitchWheel { 0.0f };

    /** The modulation wheel, 0 to 1: MIDI and the panel both turn it, and
        the last one counts. */
    std::atomic<float> modWheel { 0.0f };

    /** The LFO TRIG button in the editor, true while it is held. */
    std::atomic<bool> panelLfoTrigger { false };

    /** What leaves the instrument, for the panel's meter and wave. */
    OutputView outputView;

    /** The factory presets and the user's own. Everything about presets
        below is for the message thread. Change the user's presets through
        this class and not through the library, so that the preset in use
        keeps its name. */
    PresetLibrary presets;

    /** How large the user last made the window. For the message thread. */
    WindowScale windowScale { WindowScale::defaultFile() };

    /** Sets the panel to a preset and remembers it as the one in use. */
    void loadPreset (const Preset&);

    /** Saves the panel as a user preset, replacing the user's own one of that
        name, and makes it the one in use. */
    juce::Result savePreset (const juce::String& name, junomos::TagSet tags);

    /** Gives a user preset another name, other tags or both. */
    juce::Result editPreset (const Preset&, const juce::String& name, junomos::TagSet tags);

    /** Moves a user preset to the recycle bin. */
    juce::Result deletePreset (const Preset&);

    /** The name of the preset in use: the last one loaded or saved. */
    juce::String presetName() const;

    /** The preset in use, or null when it is no longer in the library. Like
        any pointer into the library it is only good until the next change. */
    const Preset* currentPreset() const;

    /** True when the panel no longer is what the preset in use holds. */
    bool presetModified() const;

    /** The panel as it stands. */
    junomos::Patch readPatch() const noexcept;

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    // Presets are the plugin's own; the host sees one program.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void render (juce::AudioBuffer<float>&, int start, int count) noexcept;

    /** Takes the panel for the block that starts, and says whether a slider
        travels during it. */
    bool readTravel() noexcept;

    /** The panel this far into the block, 0 to 1. */
    junomos::Patch travellingPatch (float progress) const noexcept;
    void rememberPreset (const juce::String& name, bool factory);
    junomos::Performance readPerformance() const noexcept;
    junomos::SongClock readSongClock() const;

    junomos::Engine engine;

    /** The parameters' values, in the order of panelParameters(). */
    std::vector<const std::atomic<float>*> panelValues;

    /** A slider's way through the block being rendered. A host's automation
        only leaves its last value of each block, so the values between that
        one and the one before are drawn as a straight line. */
    struct Travel
    {
        float from = 0.0f;
        float to = 0.0f;
    };

    /** In the order of panelParameters(). */
    std::vector<Travel> travels;

    /** HOLD, then the arpeggio's six parameters. */
    std::array<const std::atomic<float>*, 8> playingValues {};
};

#pragma once

#include <array>
#include <atomic>

#include <juce_audio_utils/juce_audio_utils.h>

#include "junomos/engine.h"

/** The plugin shell around junomos::Engine: parameters, MIDI and state. */
class JunoMosProcessor : public juce::AudioProcessor
{
public:
    JunoMosProcessor();

    juce::AudioProcessorValueTreeState state;

    /** Keys clicked in the editor reach the engine through this. */
    juce::MidiKeyboardState keyboard;

    /** The bender lever in the editor, -1 to 1. It adds to the pitch wheel
        that arrives over MIDI. */
    std::atomic<float> panelBend { 0.0f };

    /** The LFO TRIG button in the editor, true while it is held. */
    std::atomic<bool> panelLfoTrigger { false };

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    junomos::Patch readPatch() const noexcept;
    float value (const char* parameterId) const noexcept;
    void render (juce::AudioBuffer<float>&, int start, int count) noexcept;

    junomos::Engine engine;

    /** Pitch wheel (-1 to 1) and modulation wheel as they last arrived. */
    float wheelBend = 0.0f;
    bool wheelLfoTrigger = false;
};

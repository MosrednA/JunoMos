#pragma once

#include "Processor.h"

/** A working editor until the real panel exists: the host-style list of
    parameters, with a keyboard under it to play without a MIDI controller. */
class JunoMosEditor : public juce::AudioProcessorEditor
{
public:
    explicit JunoMosEditor (JunoMosProcessor&);

    void resized() override;

private:
    juce::GenericAudioProcessorEditor parameters;
    juce::MidiKeyboardComponent keys;
};

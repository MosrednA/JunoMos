#include "Editor.h"

namespace
{
    constexpr int keyboardHeight = 80;
}

JunoMosEditor::JunoMosEditor (JunoMosProcessor& processor)
    : juce::AudioProcessorEditor (processor),
      parameters (processor),
      keys (processor.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    keys.setAvailableRange (24, 96);
    keys.setLowestVisibleKey (36);

    addAndMakeVisible (parameters);
    addAndMakeVisible (keys);
    setSize (560, 620 + keyboardHeight);
}

void JunoMosEditor::resized()
{
    auto area = getLocalBounds();
    keys.setBounds (area.removeFromBottom (keyboardHeight));
    parameters.setBounds (area);
}

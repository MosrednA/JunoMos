#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace panel
{
/** Draws a DropDown and the list it opens in the panel's own colours. */
class DropDownLook : public juce::LookAndFeel_V4
{
public:
    DropDownLook();

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
};

/** A choice parameter with too many positions for a switch: a small display
    that shows the choice and opens a list when it is clicked. */
class DropDown : public juce::ComboBox
{
public:
    /** `words` are printed for the parameter's choices, in their order. */
    DropDown (juce::AudioProcessorValueTreeState&, const char* parameterId, const juce::StringArray& words);
    ~DropDown() override;

private:
    DropDownLook look;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};
}

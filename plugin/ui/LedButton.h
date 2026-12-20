#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace panel
{
/** A square button with a light above it. The light is on while the button is
    switched on, and while it is held down. */
class LedButton : public juce::Button
{
public:
    explicit LedButton (juce::Colour capColour);

    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    juce::Colour cap;
};
}

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace panel
{
/** A square button that lights up, with a small light above it. Both are on
    while the button is switched on, and while it is held down. */
class LedButton : public juce::Button
{
public:
    /** `litColour` is the cap's with the light on; off it is grey with a
        shade of it. */
    explicit LedButton (juce::Colour litColour);

    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    juce::Colour lit;
};
}

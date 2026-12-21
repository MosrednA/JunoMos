#pragma once

#include <atomic>

#include <juce_gui_basics/juce_gui_basics.h>

namespace panel
{
/** The modulation wheel. It turns with the one on the keyboard, and it can be
    turned with the mouse; the last hand on it counts, and it stays where it
    is left. */
class ModWheel : public juce::Component
{
public:
    /** `position` is where the wheel stands, 0 to 1. */
    explicit ModWheel (std::atomic<float>& position);

    /** Looks at the position again. For the panel's timer. */
    void follow();

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    std::atomic<float>& wheel;
    float shown = 0.0f;
    float atMouseDown = 0.0f;
};
}

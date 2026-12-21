#pragma once

#include <atomic>

#include <juce_gui_basics/juce_gui_basics.h>

namespace panel
{
/** The bender: a lever that is pushed left or right and springs back to the
    middle when it is let go. It writes -1 to 1 to the value it is given, and
    it moves along with the pitch wheel of the keyboard. */
class BendLever : public juce::Component
{
public:
    BendLever (std::atomic<float>& bendToWrite, const std::atomic<float>& pitchWheel);
    ~BendLever() override;

    /** Looks at the pitch wheel again. For the panel's timer. */
    void follow();

    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    float halfTravel() const;
    void bendTo (float amount);

    std::atomic<float>& target;
    const std::atomic<float>& wheel;
    float bend = 0.0f;   // by the mouse
    float turned = 0.0f; // the pitch wheel as it was last looked at
};
}

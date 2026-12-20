#pragma once

#include <atomic>

#include <juce_gui_basics/juce_gui_basics.h>

namespace panel
{
/** The bender: a lever that is pushed left or right and springs back to the
    middle when it is let go. It writes -1 to 1 to the value it is given. */
class BendLever : public juce::Component
{
public:
    explicit BendLever (std::atomic<float>& bendToWrite);
    ~BendLever() override;

    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    float halfTravel() const;
    void bendTo (float amount);

    std::atomic<float>& target;
    float bend = 0.0f;
};
}

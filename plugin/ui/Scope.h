#pragma once

#include <array>

#include <juce_gui_basics/juce_gui_basics.h>

#include "../OutputView.h"

namespace panel
{
/** The wave in the title bar's display: what the instrument plays now, held
    still where it rises through zero. A flat line in silence. */
class Scope : public juce::Component
{
public:
    Scope();

    /** Looks at the output again. For the panel's timer. */
    void follow (const OutputView&, double sampleRate);

    void paint (juce::Graphics&) override;

private:
    static constexpr int points = 90;
    std::array<float, points> wave {};
};

/** The meter in the VCA section: the highest level of the output, falling
    back slowly. */
class LevelMeter : public juce::Component
{
public:
    LevelMeter();

    /** `peak` is the highest sample since the last call. */
    void follow (float peak);

    void paint (juce::Graphics&) override;

    static constexpr int width = 14;
    static constexpr int height = 48;

private:
    float level = 0.0f;
    int lit = 0;
};
}

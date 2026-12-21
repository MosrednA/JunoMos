#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Style.h"

namespace panel
{
/** A panel slider: it runs up and down a slot with its scale printed on both
    sides, and the slot is lit from the bottom up to the cap. FaderLook draws
    it. */
class Fader : public juce::Slider
{
public:
    /** The printed scale: how many steps it has and which of them carry a number. */
    struct Scale
    {
        int divisions;
        int numberEvery;
    };

    static constexpr Scale zeroToTen { 10, 5 };
    static constexpr Scale zeroToThree { 3, 1 };

    Fader (Scale, const Accent&);

    Scale scale() const noexcept { return printedScale; }
    const Accent& accent() const noexcept { return colours; }

    /** A slider that does nothing for now has no light in it. */
    void setResting (bool);
    bool isResting() const noexcept { return resting; }

    void resized() override;

private:
    Scale printedScale;
    const Accent& colours;
    bool resting = false;
};

/** Draws the faders, and makes the cap follow the mouse along the printed scale. */
class FaderLook : public juce::LookAndFeel_V4
{
public:
    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
};
}

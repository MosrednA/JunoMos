#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace panel
{
/** A panel slider: it runs up and down a slot with its scale printed on both
    sides. FaderLook draws it. */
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

    explicit Fader (Scale);

    Scale scale() const noexcept { return printedScale; }

    void resized() override;

private:
    Scale printedScale;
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

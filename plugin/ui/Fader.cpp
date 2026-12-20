#include "Fader.h"

#include "Style.h"

namespace panel
{
namespace
{
    // The cap travels between these margins: above there is room for the top
    // number of the scale and half the cap, below for half the cap.
    constexpr int travelMarginTop = 17;
    constexpr int travelMarginBottom = 10;

    constexpr float capWidth = 24.0f;
    constexpr float capHeight = 14.0f;
    constexpr float slotWidth = 5.0f;
    constexpr float tickGap = 6.0f;        // from the centre of the slot to where a tick starts
    constexpr float numberedReach = 20.0f; // from the centre to the end of a tick with a number
    constexpr float plainReach = 15.0f;
}

Fader::Fader (Scale scaleToPrint)
    : juce::Slider (juce::Slider::LinearVertical, juce::Slider::NoTextBox),
      printedScale (scaleToPrint)
{
    // The cap is dragged from where it is; a click beside it does not make it jump.
    setSliderSnapsToMousePosition (false);
}

void Fader::resized()
{
    juce::Slider::resized();

    // Dragged this way the slider counts pixels for its whole range; with the
    // length of the travel the cap stays under the mouse.
    setMouseDragSensitivity (juce::jmax (1, getLookAndFeel().getSliderLayout (*this).sliderBounds.getHeight()));
}

juce::Slider::SliderLayout FaderLook::getSliderLayout (juce::Slider& slider)
{
    juce::Slider::SliderLayout layout;
    layout.sliderBounds = slider.getLocalBounds().withTrimmedTop (travelMarginTop).withTrimmedBottom (travelMarginBottom);
    return layout;
}

void FaderLook::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                  float sliderPos, float minSliderPos, float maxSliderPos,
                                  juce::Slider::SliderStyle style, juce::Slider& slider)
{
    const auto* fader = dynamic_cast<const Fader*> (&slider);

    if (fader == nullptr)
    {
        juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }

    const auto travel = juce::Rectangle<int> (x, y, width, height).toFloat();
    const float centre = travel.getCentreX();
    const auto scale = fader->scale();

    g.setFont (lettering (9.0f));

    for (int step = 0; step <= scale.divisions; ++step)
    {
        const float tickY = travel.getBottom() - travel.getHeight() * static_cast<float> (step) / static_cast<float> (scale.divisions);
        const bool numbered = step % scale.numberEvery == 0;
        const float length = (numbered ? numberedReach : plainReach) - tickGap;

        g.setColour (numbered ? colour::letteringSoft : colour::letteringSoft.withAlpha (0.55f));
        g.fillRect (centre - tickGap - length, tickY - 0.5f, length, 1.0f);
        g.fillRect (centre + tickGap, tickY - 0.5f, length, 1.0f);

        if (numbered)
            g.drawText (juce::String (step), juce::Rectangle<float> (centre - numberedReach - 3.0f, tickY - 10.0f, 14.0f, 9.0f),
                        juce::Justification::centredLeft, false);
    }

    const juce::Rectangle<float> slot (centre - slotWidth * 0.5f, travel.getY() - 6.0f, slotWidth, travel.getHeight() + 12.0f);
    g.setColour (colour::slot);
    g.fillRoundedRectangle (slot, 2.0f);
    g.setColour (colour::frame.withAlpha (0.6f));
    g.drawRoundedRectangle (slot.expanded (0.5f), 2.5f, 1.0f);

    const juce::Rectangle<float> cap (centre - capWidth * 0.5f, sliderPos - capHeight * 0.5f, capWidth, capHeight);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (cap.translated (0.0f, 2.5f), 2.0f);
    g.setGradientFill (juce::ColourGradient::vertical (colour::capLight, cap.getY(), colour::capDark, cap.getBottom()));
    g.fillRoundedRectangle (cap, 2.0f);
    g.setColour (colour::slot);
    g.drawRoundedRectangle (cap, 2.0f, 1.0f);
    g.fillRect (cap.getX() + 2.0f, sliderPos - 0.75f, capWidth - 4.0f, 1.5f);
}
}

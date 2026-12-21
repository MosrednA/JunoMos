#include "Fader.h"

namespace panel
{
namespace
{
    // The cap travels between these margins: above there is room for the top
    // number of the scale and half the cap, below for half the cap.
    constexpr int travelMarginTop = 17;
    constexpr int travelMarginBottom = 10;

    constexpr float capWidth = 24.0f;
    constexpr float capHeight = 17.0f;
    constexpr float slotWidth = 5.0f;
    constexpr float tickGap = 6.0f;        // from the centre of the slot to where a tick starts
    constexpr float numberedReach = 20.0f; // from the centre to the end of a tick with a number
    constexpr float plainReach = 15.0f;
}

Fader::Fader (Scale scaleToPrint, const Accent& accentToUse)
    : juce::Slider (juce::Slider::LinearVertical, juce::Slider::NoTextBox),
      printedScale (scaleToPrint),
      colours (accentToUse)
{
    // The cap is dragged from where it is; a click beside it does not make it jump.
    setSliderSnapsToMousePosition (false);
}

void Fader::setResting (bool shouldRest)
{
    resting = shouldRest;
    setAlpha (resting ? restingAlpha : 1.0f);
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
    const auto& accent = fader->accent();

    g.setFont (lettering (9.0f));

    for (int step = 0; step <= scale.divisions; ++step)
    {
        const float tickY = travel.getBottom() - travel.getHeight() * static_cast<float> (step) / static_cast<float> (scale.divisions);
        const bool numbered = step % scale.numberEvery == 0;
        const float length = (numbered ? numberedReach : plainReach) - tickGap;

        g.setColour (numbered ? accent.scale : accent.scale.withAlpha (0.6f));
        g.fillRect (centre - tickGap - length, tickY - 0.5f, length, 1.0f);
        g.fillRect (centre + tickGap, tickY - 0.5f, length, 1.0f);

        if (numbered)
            g.drawText (juce::String (step), juce::Rectangle<float> (centre - numberedReach - 3.0f, tickY - 10.0f, 14.0f, 9.0f),
                        juce::Justification::centredLeft, false);
    }

    const juce::Rectangle<float> slot (centre - slotWidth * 0.5f, travel.getY() - 6.0f, slotWidth, travel.getHeight() + 12.0f);
    g.setColour (colour::slot);
    g.fillRoundedRectangle (slot, slotWidth * 0.5f);
    g.setColour (colour::frame.withAlpha (0.7f));
    g.drawRoundedRectangle (slot.expanded (0.5f), slotWidth * 0.5f + 0.5f, 1.0f);

    // The light, from the foot of the slot to the cap; none at 0.
    if (! fader->isResting() && sliderPos < travel.getBottom() - 0.5f)
    {
        const auto light = slot.withTop (sliderPos).reduced (1.2f, 0.0f).withTrimmedBottom (1.2f);
        drawGlow (g, light, 1.3f, accent.glow, 5.0f, 0.6f);
        g.setColour (accent.light);
        g.fillRoundedRectangle (light, 1.3f);
    }

    // The cap: dark metal with grooves to both sides of a lit line.
    const juce::Rectangle<float> cap (centre - capWidth * 0.5f, sliderPos - capHeight * 0.5f, capWidth, capHeight);
    drawGlow (g, cap.translated (0.0f, 3.0f), 2.0f, juce::Colours::black, 4.0f, 0.7f);

    auto metal = juce::ColourGradient::vertical (colour::capLight, cap.getY(), colour::capDark, cap.getBottom());
    metal.addColour (0.14, colour::capLight.darker (0.45f));
    metal.addColour (0.46, colour::capDark.brighter (0.3f));
    metal.addColour (0.54, colour::capLight.darker (0.25f));
    metal.addColour (0.62, colour::capDark.brighter (0.22f));
    g.setGradientFill (metal);
    g.fillRoundedRectangle (cap, 2.0f);

    for (const float groove : { -5.6f, -3.6f, 3.6f, 5.6f })
    {
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillRect (cap.getX() + 1.0f, sliderPos + groove - 0.4f, capWidth - 2.0f, 0.8f);
        g.setColour (juce::Colours::white.withAlpha (0.1f));
        g.fillRect (cap.getX() + 1.0f, sliderPos + groove + 0.4f, capWidth - 2.0f, 0.6f);
    }

    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawRoundedRectangle (cap, 2.0f, 1.0f);

    const juce::Rectangle<float> line (cap.getX() + 1.0f, sliderPos - 0.8f, capWidth - 2.0f, 1.6f);
    drawGlow (g, line, 0.5f, accent.glow, 2.0f, 0.4f);
    g.setColour (accent.light);
    g.fillRect (line);
}
}

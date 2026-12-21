#include "Editor.h"

#include "ui/Style.h"

namespace
{
    /** How much of the free screen the panel may take when no size has been
        chosen yet. An estimate: REAPER puts about 90 pixels of its own above
        a plugin's window, and a laptop of 1920 x 1080 at 150 % leaves 672
        pixels free in height. */
    constexpr double shareOfScreen = 0.8;

    /** A size this close to the one the window opened at is the same size. */
    constexpr double sameScale = 0.002;
}

JunoMosEditor::JunoMosEditor (JunoMosProcessor& owner)
    : juce::AudioProcessorEditor (owner),
      synth (owner),
      face (owner)
{
    const int width = face.getWidth();
    const int height = face.getHeight();
    addAndMakeVisible (face);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (width) / static_cast<double> (height));
    setResizeLimits (juce::roundToInt (width * WindowScale::smallest), juce::roundToInt (height * WindowScale::smallest),
                     juce::roundToInt (width * WindowScale::largest), juce::roundToInt (height * WindowScale::largest));

    const auto chosen = synth.windowScale.read();
    const auto* screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();

    if (chosen.has_value())
        openedAt = *chosen;
    else if (screen != nullptr)
        openedAt = scaleThatFits (screen->userBounds, width, height);

    setSize (juce::roundToInt (width * openedAt), juce::roundToInt (height * openedAt));
}

JunoMosEditor::~JunoMosEditor()
{
    if (const double now = scale(); std::abs (now - openedAt) > sameScale)
        synth.windowScale.write (now);
}

double JunoMosEditor::scaleThatFits (juce::Rectangle<float> freeOfScreen, int panelWidth, int panelHeight)
{
    const double across = shareOfScreen * freeOfScreen.getWidth() / panelWidth;
    const double down = shareOfScreen * freeOfScreen.getHeight() / panelHeight;
    return juce::jlimit (WindowScale::smallest, 1.0, juce::jmin (across, down));
}

double JunoMosEditor::scale() const
{
    // The proportions are held by the window, to a pixel: the smaller of the
    // two keeps all of the panel in sight.
    return juce::jmin (static_cast<double> (getWidth()) / face.getWidth(),
                       static_cast<double> (getHeight()) / face.getHeight());
}

void JunoMosEditor::paint (juce::Graphics& g)
{
    // What a rounded size leaves beside the panel, a pixel at most.
    g.fillAll (panel::colour::body);
}

void JunoMosEditor::resized()
{
    face.setTransform (juce::AffineTransform::scale (static_cast<float> (scale())));
}

bool JunoMosEditor::keyPressed (const juce::KeyPress& key)
{
    return face.takeKey (key);
}

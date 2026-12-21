#pragma once

#include "Panel.h"
#include "Processor.h"

/** The window: the panel, shown larger or smaller. Dragging the corner
    changes the size and keeps the panel's proportions; the size is
    remembered for every instance on this computer (WindowScale.h). While no
    size has been chosen a window opens at the panel's own size, or smaller
    when the screen is. */
class JunoMosEditor : public juce::AudioProcessorEditor
{
public:
    explicit JunoMosEditor (JunoMosProcessor&);
    ~JunoMosEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    /** The largest size, up to the panel's own, at which a panel of this
        many pixels fits what the screen leaves free with a host's window
        around it; never under WindowScale::smallest. */
    static double scaleThatFits (juce::Rectangle<float> freeOfScreen, int panelWidth, int panelHeight);

private:
    double scale() const;

    JunoMosProcessor& synth;
    JunoMosPanel face;

    /** The size the window opened at. Another size is remembered when the
        window closes, not on every step of a drag. */
    double openedAt = 1.0;
};

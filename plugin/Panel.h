#pragma once

#include "Processor.h"
#include "ui/BendLever.h"
#include "ui/DropDown.h"
#include "ui/Fader.h"
#include "ui/Glyphs.h"
#include "ui/Help.h"
#include "ui/LedButton.h"
#include "ui/Logo.h"
#include "ui/ModWheel.h"
#include "ui/PresetBrowser.h"
#include "ui/PresetStrip.h"
#include "ui/Scope.h"
#include "ui/SlideSwitch.h"

/** The front panel. The top row is the sound, in the order the signal takes:
    DCO, HPF, VCF, VCA, ENV, CHORUS. The second row is HOLD, the arpeggio,
    LFO and the bender. The bottom row holds the extras that the instrument
    does not have: VOICE, TOUCH, LFO 2, VCF and CHORUS. The title bar names the
    preset in use; its browser opens over the top row. It is laid out once,
    at one size in its own pixels; the window around it (Editor.h) shows it
    larger or smaller. docs/panel.md describes the arrangement. */
class JunoMosPanel : public juce::Component,
                     private juce::Timer
{
public:
    explicit JunoMosPanel (JunoMosProcessor&);
    ~JunoMosPanel() override;

    void paint (juce::Graphics&) override;

    /** A key that whatever has the keyboard did not want. True when the
        panel used it. */
    bool takeKey (const juce::KeyPress&);

private:
    /** A group of controls in a coloured frame under a band with its name,
        and what the "?" in that band explains. */
    struct Section
    {
        const panel::Help* help;
        const panel::Accent* accent;
        juce::Rectangle<int> bounds;
    };

    /** Lettering printed on the panel for one control: words (a line break
        starts a second line) or a symbol, at the bottom of the area. */
    struct Caption
    {
        juce::String text;
        panel::Glyph glyph;
        juce::Rectangle<int> area;
    };

    /** A section while its controls are being placed from left to right. */
    struct OpenSection
    {
        const panel::Help* help;
        const panel::Accent* accent;
        int left;
        int top;
        int x; // where the next control goes
    };

    int buildSoundRow (int left, int top);
    void buildPlayRow (int left, int top, int right);
    void buildExtrasRow (int left, int top, int right);

    /** Where a row starts in the lists of what is placed. */
    struct RowStart
    {
        size_t sections, captions, controls;
    };

    RowStart rowStart() const;

    /** Spreads what was placed since `start`, from `left` to `natural`, out
        evenly to `right`: every control keeps its size and moves its centre. */
    void spreadRow (const RowStart& start, int left, int natural, int right);

    OpenSection open (const panel::Help&, const panel::Accent&, int left, int top) const;
    int close (const OpenSection&);
    juce::Rectangle<int> takeColumn (OpenSection&, int width, const juce::String& caption);

    panel::Fader& addFader (OpenSection&, const char* parameterId, const juce::String& caption,
                            panel::Fader::Scale scale = panel::Fader::zeroToTen);
    panel::SlideSwitch& addSwitch (OpenSection&, const char* parameterId, const juce::String& caption,
                                   std::vector<panel::SlideSwitch::Position>);

    /** A choice in one column with others: `row` counts from the top. */
    void addDropDown (juce::Rectangle<int> column, int row, const char* parameterId, const juce::String& caption,
                      const juce::StringArray& words);
    panel::LedButton& addButton (juce::Rectangle<int> zone, const juce::String& caption, panel::Glyph, juce::Colour lit);
    panel::LedButton& addToggle (OpenSection&, const char* parameterId, const juce::String& caption, panel::Glyph, juce::Colour lit);
    void link (const panel::Fader&, const panel::SlideSwitch&, int rowTop);

    /** Puts the "?" in every section's band, once the rows are in place. */
    void addHelpMarks();

    /** Shows the card of a section beside its row, or takes it away. */
    void showHelp (size_t section, bool show);

    /** Shows the preset in use, which the host may have changed, and what
        the instrument plays. */
    void timerCallback() override;
    void showResting();
    void showPreset();

    void paintCaption (juce::Graphics&, const Caption&) const;

    JunoMosProcessor& synth;
    juce::SharedResourcePointer<panel::Faces> faces; // before everything that prints with them
    panel::FaderLook look;

    // What is printed on the panel.
    std::vector<Section> sections;
    std::vector<Caption> captions;
    juce::Path links; // the lines that tie a switch to its slider

    // The controls, then what binds them to the parameters.
    std::vector<std::unique_ptr<juce::Component>> controls;
    panel::LevelMeter meter;
    panel::BendLever* lever = nullptr;
    panel::ModWheel* modWheel = nullptr;
    panel::Fader* arpRate = nullptr;
    panel::LedButton* legato = nullptr;
    panel::Fader* detune = nullptr;
    panel::SlideSwitch* voices = nullptr;
    panel::Fader* lfo2Rate = nullptr;
    std::vector<panel::Fader*> filterEnvelopeFaders;
    std::vector<panel::Fader*> chorusFaders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    // The presets: the strip in the title bar and the browser over the top row.
    panel::PresetStrip strip;
    panel::PresetBrowser browser;

    // The "?" of every section and the one card they share.
    std::vector<std::unique_ptr<panel::HelpMark>> helpMarks;
    panel::HelpCard helpCard;
};

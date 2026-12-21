#include "Panel.h"

#include "ui/Style.h"

namespace
{
    // The panel, in its own pixels. Everything is placed once; the window
    // scales the whole of it.
    constexpr int cheekWidth = 8;    // steel at both ends
    constexpr int sideMargin = 18;   // from the window's side to the sections, cheek included
    constexpr int edge = 12;         // above the title and below the bottom row
    constexpr int titleHeight = 40;
    constexpr int sectionGap = 6;
    constexpr int rowGap = 10;

    // One row of sections, measured from its top.
    using panel::bandHeight;
    constexpr int captionTop = bandHeight + 6;
    constexpr int captionHeight = 28; // two lines of lettering
    constexpr int controlTop = captionTop + captionHeight + 4;
    constexpr int controlHeight = 160;
    constexpr int rowHeight = controlTop + controlHeight + 13;

    constexpr int sectionPadding = 8;
    constexpr int faderWidth = 46;
    constexpr int switchWidth = 54;
    constexpr int buttonWidth = 40;
    constexpr int buttonHeight = 56;
    constexpr int buttonCaptionHeight = 14;
    constexpr int dropDownWidth = 92;
    constexpr int dropDownHeight = 21;
    constexpr int dropDownPitch = 50;  // from one to the next below it
    constexpr int leverWidth = 120;
    constexpr int leverHeight = 46;

    constexpr int captionLine = 12;
    constexpr float captionSize = 11.5f;
    constexpr float glyphWidth = 18.0f;
    constexpr float glyphHeight = 10.0f;

    using panel::restingAlpha;

    constexpr int helpMarkInset = 4; // from the end of a band to its "?"
    constexpr int helpGap = 6;       // between a row and the card that explains one of its sections

    constexpr int looksPerSecond = 30; // at the preset in use and at what sounds
}

JunoMosPanel::JunoMosPanel (JunoMosProcessor& owner)
    : synth (owner),
      browser (owner)
{
    setLookAndFeel (&look);

    const int soundTop = edge + titleHeight;
    const int playTop = soundTop + rowHeight + rowGap;
    const int extrasTop = playTop + rowHeight + rowGap;
    const int right = buildSoundRow (sideMargin, soundTop);
    buildPlayRow (sideMargin, playTop, right);
    buildExtrasRow (sideMargin, extrasTop, right);

    setSize (right + sideMargin, extrasTop + rowHeight + edge);

    // The display in the middle of the title bar, on the line of the name.
    strip.setBounds (getWidth() / 2 - panel::PresetStrip::displayCentre,
                     edge - 4 + (titleHeight + 4 - panel::PresetStrip::height) / 2,
                     panel::PresetStrip::width, panel::PresetStrip::height);
    addAndMakeVisible (strip);

    // The browser lies over the top row and leaves the bottom row free. It
    // is added last, so that it is in front of the controls.
    addHelpMarks();
    browser.setBounds (sideMargin, soundTop, right - sideMargin, rowHeight);
    addChildComponent (browser);
    addChildComponent (helpCard); // in front of everything

    strip.previous.onClick = [this] { browser.step (-1); };
    strip.next.onClick = [this] { browser.step (1); };
    strip.save.onClick = [this] { browser.save(); };
    strip.display.onClick = [this]
    {
        if (browser.isVisible())
            browser.close();
        else
            browser.open();
    };
    browser.onChange = [this] { showPreset(); };

    showPreset();
    showResting();
    startTimerHz (looksPerSecond);
}

JunoMosPanel::~JunoMosPanel()
{
    stopTimer();
    synth.panelLfoTrigger.store (false);
    setLookAndFeel (nullptr);
}

int JunoMosPanel::buildSoundRow (int left, int top)
{
    using panel::Glyph;
    const auto& accent = panel::accent::orange;

    auto dco = open (panel::help::dco, accent, left, top);
    addSwitch (dco, "dcoRange", "RANGE", { { "16'" }, { "8'" }, { "4'" } });
    addFader (dco, "dcoLfo", "LFO");
    const auto& pwm = addFader (dco, "dcoPwm", "PWM");
    link (pwm, addSwitch (dco, "dcoPwmMode", {}, { { "LFO" }, { "MAN" }, { "ENV" } }), top);
    addToggle (dco, "dcoPulse", {}, Glyph::pulse, panel::colour::litIvory);
    addToggle (dco, "dcoSaw", {}, Glyph::sawtooth, panel::colour::litIvory);
    addFader (dco, "dcoSub", "SUB\nOSC");
    addFader (dco, "dcoNoise", "NOISE");

    auto hpf = open (panel::help::hpf, accent, close (dco) + sectionGap, top);
    addFader (hpf, "hpfFreq", "FREQ", panel::Fader::zeroToThree);

    auto vcf = open (panel::help::vcf, accent, close (hpf) + sectionGap, top);
    addFader (vcf, "vcfFreq", "FREQ");
    addFader (vcf, "vcfRes", "RES");
    const auto& polarity = addSwitch (vcf, "vcfPolarity", {}, { { {}, Glyph::envelopeNormal }, { {}, Glyph::envelopeInverted } });
    link (addFader (vcf, "vcfEnv", "ENV"), polarity, top);
    addFader (vcf, "vcfLfo", "LFO");
    addFader (vcf, "vcfKybd", "KYBD");

    auto vca = open (panel::help::vca, accent, close (vcf) + sectionGap, top);
    const auto& vcaMode = addSwitch (vca, "vcaMode", {}, { { "ENV" }, { "GATE" } });

    // The meter under the switch, its foot on the line of the sliders' 0.
    meter.setTopLeftPosition (vcaMode.slotTop().x - panel::LevelMeter::width / 2, vcaMode.getBottom() - 9 - panel::LevelMeter::height);
    addAndMakeVisible (meter);
    addFader (vca, "vcaLevel", "LEVEL");

    auto env = open (panel::help::env, accent, close (vca) + sectionGap, top);
    addFader (env, "envAttack", "A");
    addFader (env, "envDecay", "D");
    addFader (env, "envSustain", "S");
    addFader (env, "envRelease", "R");

    auto chorus = open (panel::help::chorus, accent, close (env) + sectionGap, top);
    addToggle (chorus, "chorusI", "I", Glyph::none, panel::colour::litOrange);
    addToggle (chorus, "chorusII", "II", Glyph::none, panel::colour::litYellow);

    return close (chorus);
}

void JunoMosPanel::buildPlayRow (int left, int top, int right)
{
    const auto start = rowStart();

    // In the order of the instrument's own panel: HOLD, ARPEGGIO, LFO.
    auto hold = open (panel::help::hold, panel::accent::cyan, left, top);
    addToggle (hold, "hold", {}, panel::Glyph::none, panel::colour::litCyan);

    auto arpeggio = open (panel::help::arpeggio, panel::accent::cyan, close (hold) + sectionGap, top);
    addToggle (arpeggio, "arpOn", "ON", panel::Glyph::none, panel::colour::litCyan);
    addSwitch (arpeggio, "arpMode", "MODE", { { "UP" }, { "U&D" }, { "DOWN" }, { "RAND" } });
    addSwitch (arpeggio, "arpRange", "RANGE", { { "1" }, { "2" }, { "3" } });
    arpRate = &addFader (arpeggio, "arpRate", "RATE");
    addFader (arpeggio, "arpGate", "GATE");
    addSwitch (arpeggio, "arpClock", "CLOCK", { { "INT" }, { "1/4" }, { "1/8" }, { "1/8T" }, { "1/16" }, { "1/32" } });

    auto lfo = open (panel::help::lfo, panel::accent::orange, close (arpeggio) + sectionGap, top);
    addFader (lfo, "lfoRate", "RATE");
    addFader (lfo, "lfoDelay", "DELAY\nTIME");
    addSwitch (lfo, "lfoTrigMode", "TRIG\nMODE", { { "AUTO" }, { "MAN" } });

    auto bender = open (panel::help::bender, panel::accent::cyan, close (lfo) + sectionGap, top);
    addFader (bender, "bendDco", "DCO");
    addFader (bender, "bendVcf", "VCF");

    auto wheel = std::make_unique<panel::ModWheel> (synth.modWheel);
    modWheel = wheel.get();
    wheel->setBounds (takeColumn (bender, faderWidth, "MOD"));
    addAndMakeVisible (*wheel);
    controls.push_back (std::move (wheel));

    // The lever at the bottom of its column, the LFO TRIG button above it.
    auto hand = takeColumn (bender, leverWidth, {});
    auto bendLever = std::make_unique<panel::BendLever> (synth.panelBend, synth.pitchWheel);
    lever = bendLever.get();
    bendLever->setBounds (hand.removeFromBottom (leverHeight + 4).withTrimmedBottom (4));
    addAndMakeVisible (*bendLever);
    controls.push_back (std::move (bendLever));

    auto& trigger = addButton (hand, "LFO TRIG", panel::Glyph::none, panel::colour::litIvory);
    trigger.setTitle ("LFO Trig");
    trigger.onStateChange = [this, &trigger] { synth.panelLfoTrigger.store (trigger.isDown()); };

    spreadRow (start, left, close (bender), right);
}

void JunoMosPanel::buildExtrasRow (int left, int top, int right)
{
    // Where the instrument has its keys: what the instrument does not have.
    // With everything here as a new instance has it, it does nothing.
    const auto start = rowStart();
    const auto& accent = panel::accent::cyan;

    auto voice = open (panel::help::voice, accent, left, top);
    addSwitch (voice, "voiceAssign", "ASSIGN", { { "POLY" }, { "MONO" }, { "UNI" } });
    voices = &addSwitch (voice, "voices", "VOICES", { { "6" }, { "8" }, { "10" }, { "12" } });
    legato = &addToggle (voice, "legato", "LEGATO", panel::Glyph::none, panel::colour::litCyan);
    addFader (voice, "portamento", "PORTA");
    detune = &addFader (voice, "unisonDetune", "DETUNE");
    addFader (voice, "drift", "DRIFT");

    auto touch = open (panel::help::touch, accent, close (voice) + sectionGap, top);
    addFader (touch, "velocityVca", "VEL\nVCA");
    addFader (touch, "velocityVcf", "VEL\nENV");
    addFader (touch, "aftertouchVcf", "AFTER\nVCF");

    auto lfo2 = open (panel::help::lfo2, accent, close (touch) + sectionGap, top);
    const auto choices = takeColumn (lfo2, dropDownWidth, {});
    addDropDown (choices, 0, "lfo2Target", "TO", { "CUTOFF", "RESONANCE", "PITCH", "PULSE WIDTH", "VOLUME", "PAN", "LFO RATE" });
    addDropDown (choices, 1, "lfo2Wave", "WAVE", { "SINE", "SAW UP", "SAW DOWN", "SQUARE", "RANDOM" });
    addDropDown (choices, 2, "lfo2Clock", "CLOCK", { "INT", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4 DOTTED", "1/4", "1/4 T",
                                                     "1/8 DOTTED", "1/8", "1/8 T", "1/16", "1/32" });
    lfo2Rate = &addFader (lfo2, "lfo2Rate", "RATE");
    addFader (lfo2, "lfo2Depth", "DEPTH");

    auto vcf = open (panel::help::filterExtras, panel::accent::gold, close (lfo2) + sectionGap, top);
    addFader (vcf, "vcfDrive", "DRIVE");
    addToggle (vcf, "env2On", "ENV 2", panel::Glyph::none, panel::colour::litYellow);
    filterEnvelopeFaders = { &addFader (vcf, "env2Attack", "A"), &addFader (vcf, "env2Decay", "D"),
                             &addFader (vcf, "env2Sustain", "S"), &addFader (vcf, "env2Release", "R") };

    auto chorus = open (panel::help::chorusExtras, panel::accent::violet, close (vcf) + sectionGap, top);
    chorusFaders = { &addFader (chorus, "chorusDepth", "DEPTH"), &addFader (chorus, "chorusNoise", "NOISE") };

    spreadRow (start, left, close (chorus), right);
}

JunoMosPanel::RowStart JunoMosPanel::rowStart() const
{
    return { sections.size(), captions.size(), controls.size() };
}

void JunoMosPanel::spreadRow (const RowStart& start, int left, int natural, int right)
{
    const double factor = static_cast<double> (right - left) / static_cast<double> (natural - left);
    auto moved = [left, factor] (int x) { return left + juce::roundToInt ((x - left) * factor); };

    for (size_t i = start.sections; i < sections.size(); ++i)
    {
        auto& bounds = sections[i].bounds;
        const int from = moved (bounds.getX());
        bounds = bounds.withX (from).withWidth (moved (bounds.getRight()) - from);
    }

    for (size_t i = start.captions; i < captions.size(); ++i)
    {
        auto& area = captions[i].area;
        area = area.withX (moved (area.getCentreX()) - area.getWidth() / 2);
    }

    for (size_t i = start.controls; i < controls.size(); ++i)
    {
        auto& control = *controls[i];
        control.setTopLeftPosition (moved (control.getBounds().getCentreX()) - control.getWidth() / 2, control.getY());
    }
}

JunoMosPanel::OpenSection JunoMosPanel::open (const panel::Help& help, const panel::Accent& accent, int left, int top) const
{
    return { &help, &accent, left, top, left + sectionPadding };
}

int JunoMosPanel::close (const OpenSection& section)
{
    const int right = section.x + sectionPadding;
    sections.push_back ({ section.help, section.accent, { section.left, section.top, right - section.left, rowHeight } });
    return right;
}

juce::Rectangle<int> JunoMosPanel::takeColumn (OpenSection& section, int width, const juce::String& caption)
{
    if (caption.isNotEmpty())
        captions.push_back ({ caption, panel::Glyph::none, { section.x, section.top + captionTop, width, captionHeight } });

    const juce::Rectangle<int> controlZone (section.x, section.top + controlTop, width, controlHeight);
    section.x += width;
    return controlZone;
}

panel::Fader& JunoMosPanel::addFader (OpenSection& section, const char* parameterId, const juce::String& caption,
                                       panel::Fader::Scale scale)
{
    auto fader = std::make_unique<panel::Fader> (scale, *section.accent);
    auto& added = *fader;
    addAndMakeVisible (added); // first, so that it is laid out with the panel's look
    added.setBounds (takeColumn (section, faderWidth, caption));
    added.setPopupDisplayEnabled (true, false, this);
    controls.push_back (std::move (fader));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (synth.state, parameterId, added));
    return added;
}

panel::SlideSwitch& JunoMosPanel::addSwitch (OpenSection& section, const char* parameterId, const juce::String& caption,
                                              std::vector<panel::SlideSwitch::Position> positions)
{
    auto* parameter = synth.state.getParameter (parameterId);
    jassert (parameter != nullptr);

    auto slideSwitch = std::make_unique<panel::SlideSwitch> (*parameter, std::move (positions));
    auto& added = *slideSwitch;
    added.setBounds (takeColumn (section, switchWidth, caption));
    addAndMakeVisible (added);
    controls.push_back (std::move (slideSwitch));
    return added;
}

void JunoMosPanel::addDropDown (juce::Rectangle<int> column, int row, const char* parameterId, const juce::String& caption,
                                const juce::StringArray& words)
{
    // The first caption is on the line of the sliders' captions beside it.
    const auto lettering = column.withY (column.getY() - 4 - captionLine + row * dropDownPitch).withHeight (captionLine);
    captions.push_back ({ caption, panel::Glyph::none, lettering });

    auto box = std::make_unique<panel::DropDown> (synth.state, parameterId, words);
    box->setBounds (lettering.translated (0, captionLine + 4).withHeight (dropDownHeight));
    addAndMakeVisible (*box);
    controls.push_back (std::move (box));
}

panel::LedButton& JunoMosPanel::addButton (juce::Rectangle<int> zone, const juce::String& caption, panel::Glyph glyph, juce::Colour lit)
{
    auto button = std::make_unique<panel::LedButton> (lit);
    auto& added = *button;
    added.setBounds (zone.withSizeKeepingCentre (buttonWidth, buttonHeight));
    addAndMakeVisible (added);
    controls.push_back (std::move (button));

    captions.push_back ({ caption, glyph, added.getBounds().translated (0, -buttonCaptionHeight - 3).withHeight (buttonCaptionHeight) });
    return added;
}

panel::LedButton& JunoMosPanel::addToggle (OpenSection& section, const char* parameterId, const juce::String& caption, panel::Glyph glyph, juce::Colour lit)
{
    auto& button = addButton (takeColumn (section, buttonWidth, {}), caption, glyph, lit);
    button.setClickingTogglesState (true);
    buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (synth.state, parameterId, button));
    button.setTitle (synth.state.getParameter (parameterId)->getName (64));
    return button;
}

void JunoMosPanel::link (const panel::Fader& fader, const panel::SlideSwitch& slideSwitch, int rowTop)
{
    // From just above the slider's caption, along the top of the caption
    // strip, down to the switch.
    const float rail = static_cast<float> (rowTop + captionTop) + 2.5f;
    const float captionTip = static_cast<float> (rowTop + captionTop + captionHeight - captionLine) - 3.0f;
    const float faderX = static_cast<float> (fader.getBounds().getCentreX()) + 0.5f;
    const auto slot = slideSwitch.slotTop().toFloat();

    links.startNewSubPath (faderX, captionTip);
    links.lineTo (faderX, rail);
    links.lineTo (slot.x + 0.5f, rail);
    links.lineTo (slot.x + 0.5f, slot.y - 4.0f);
}

void JunoMosPanel::addHelpMarks()
{
    for (size_t i = 0; i < sections.size(); ++i)
    {
        const auto band = sections[i].bounds.withHeight (bandHeight);
        auto mark = std::make_unique<panel::HelpMark> (*sections[i].help, *sections[i].accent);
        mark->setTopLeftPosition (band.getRight() - helpMarkInset - panel::HelpMark::size,
                                  band.getCentreY() - panel::HelpMark::size / 2);
        mark->onHover = [this, i] (bool over) { showHelp (i, over); };
        addAndMakeVisible (*mark);
        helpMarks.push_back (std::move (mark));
    }
}

void JunoMosPanel::showHelp (size_t index, bool show)
{
    if (! show)
    {
        helpCard.setVisible (false);
        return;
    }

    // Under the row when there is room, else above it: never over the
    // section it explains.
    const auto& section = sections[index];
    helpCard.setHelp (*section.help, *section.accent);

    const int height = helpCard.neededHeight();
    const int below = section.bounds.getBottom() + helpGap;
    const int y = below + height <= getHeight() - edge ? below : section.bounds.getY() - helpGap - height;
    const int x = juce::jlimit (sideMargin, getWidth() - sideMargin - panel::HelpCard::width, section.bounds.getX());

    helpCard.setBounds (x, y, panel::HelpCard::width, height);
    helpCard.setVisible (true);
    helpCard.toFront (false);
}

void JunoMosPanel::timerCallback()
{
    showPreset();
    showResting();
    strip.display.scope.follow (synth.outputView, synth.getSampleRate());
    meter.follow (synth.outputView.takePeak());
    lever->follow();
    modWheel->follow();
}

void JunoMosPanel::showResting()
{
    // RATE does nothing while the steps come from the song, LEGATO only
    // counts with one key at a time, VOICES in POLY, DETUNE in UNISON.
    const bool ownLfo2Rate = synth.state.getRawParameterValue ("lfo2Clock")->load() < 0.5f;
    const bool ownRate = synth.state.getRawParameterValue ("arpClock")->load() < 0.5f;
    const int assign = juce::roundToInt (synth.state.getRawParameterValue ("voiceAssign")->load());
    arpRate->setResting (! ownRate);
    legato->setAlpha (assign != 0 ? 1.0f : restingAlpha);
    lfo2Rate->setResting (! ownLfo2Rate);
    voices->setAlpha (assign == 0 ? 1.0f : restingAlpha);
    detune->setResting (assign != 2);

    // ENV 2's sliders only count with it on, the chorus's with a button in.
    const bool ownEnvelope = synth.state.getRawParameterValue ("env2On")->load() >= 0.5f;
    const bool chorusIn = synth.state.getRawParameterValue ("chorusI")->load() >= 0.5f
                          || synth.state.getRawParameterValue ("chorusII")->load() >= 0.5f;

    for (auto* fader : filterEnvelopeFaders)
        fader->setResting (! ownEnvelope);

    for (auto* fader : chorusFaders)
        fader->setResting (! chorusIn);
}

void JunoMosPanel::showPreset()
{
    using Mark = panel::PresetStrip::Mark;

    browser.follow();

    const auto* preset = synth.currentPreset();

    strip.show ({ preset != nullptr ? preset->name : synth.presetName(),
                  preset == nullptr         ? Mark::unsaved
                  : synth.presetModified() ? Mark::edited
                                           : Mark::none,
                  browser.isVisible() });
}

bool JunoMosPanel::takeKey (const juce::KeyPress& key)
{
    // With the browser open they are its arrows and its Escape.
    return browser.isVisible() && browser.keyPressed (key);
}

void JunoMosPanel::paintCaption (juce::Graphics& g, const Caption& caption) const
{
    const auto area = caption.area.toFloat();
    g.setColour (panel::colour::symbol);
    panel::drawGlyph (g, caption.glyph, { area.getCentreX() - glyphWidth * 0.5f, area.getBottom() - glyphHeight - 1.0f, glyphWidth, glyphHeight });

    const auto lines = juce::StringArray::fromLines (caption.text);
    auto remaining = caption.area;
    g.setColour (panel::colour::lettering);

    for (int line = lines.size() - 1; line >= 0; --line)
        g.drawText (lines[line], remaining.removeFromBottom (captionLine).expanded (4, 0), juce::Justification::centred, false);
}

void JunoMosPanel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();

    const float height = static_cast<float> (bounds.getHeight());

    g.setGradientFill (juce::ColourGradient::vertical (panel::colour::body.brighter (0.09f), 0.0f, panel::colour::body.darker (0.3f), height));
    g.fillRect (bounds);

    // Steel at both ends, darker towards the bottom and at its edges.
    for (const auto cheek : { bounds.withWidth (cheekWidth), bounds.withLeft (bounds.getRight() - cheekWidth) })
    {
        g.setGradientFill (juce::ColourGradient::vertical (panel::colour::steel, 0.0f, panel::colour::steelDark, height));
        g.fillRect (cheek);

        const auto edges = cheek.toFloat();
        auto round = juce::ColourGradient::horizontal (juce::Colours::black.withAlpha (0.45f), edges.getX(), juce::Colours::black.withAlpha (0.6f), edges.getRight());
        round.addColour (0.3, juce::Colours::transparentBlack);
        round.addColour (0.7, juce::Colours::transparentBlack);
        g.setGradientFill (round);
        g.fillRect (cheek);
    }

    const auto title = bounds.withHeight (edge + titleHeight).withTrimmedTop (edge - 4).reduced (sideMargin + 2, 0);

    // The wave and the meter have a small part of this drawn again thirty
    // times a second: leave out what lies elsewhere.
    if (g.clipRegionIntersects (title.withWidth (title.getWidth() / 3)))
        panel::drawLogo (g, title.toFloat());

    g.setColour (panel::colour::letteringSoft);
    g.setFont (panel::lettering (11.5f).withExtraKerningFactor (0.16f));
    g.drawText ("SIX-VOICE POLYPHONIC SYNTHESIZER", title, juce::Justification::centredRight, false);

    for (const auto& section : sections)
        if (g.clipRegionIntersects (section.bounds))
            panel::drawSection (g, section.bounds, *section.accent, section.help->title, helpMarkInset + panel::HelpMark::size);

    panel::drawGrain (g, bounds);

    g.setColour (panel::colour::symbol.withAlpha (0.65f));
    g.strokePath (links, juce::PathStrokeType (1.0f));

    g.setFont (panel::lettering (captionSize));

    for (const auto& caption : captions)
        if (g.clipRegionIntersects (caption.area.expanded (4, 0)))
            paintCaption (g, caption);
}

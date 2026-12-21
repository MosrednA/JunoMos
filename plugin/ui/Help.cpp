#include "Help.h"

#include "Style.h"

namespace panel
{
// What the panel does, said briefly. The numbers are those of the engine
// (docs/against-the-instrument.md, docs/extras.md); keep them true when a
// slider's law changes.
namespace help
{
    namespace
    {
        constexpr HelpLine dcoLines[] {
            { "RANGE", "The octave: 16' is an octave down, 4' an octave up." },
            { "LFO", "Vibrato: how far the LFO moves the pitch. Nothing under 1.2, a fifth of a semitone each way at 2, "
                     "a semitone at 5, a little over two at 10." },
            { "PWM", "The width of the pulse wave: a square at 0, a thin pulse at 10. "
                     "The switch beside it says what moves the width: the LFO, nothing but the slider (MAN), or the envelope." },
            { "PULSE, SAW", "The two waves. Either, both, or neither when only SUB OSC or NOISE should sound." },
            { "SUB OSC", "A square wave one octave below." },
            { "NOISE", "Noise, into the filter with the rest." },
        };

        constexpr HelpLine hpfLines[] {
            { "FREQ", "0 leaves the bass alone. 1, 2 and 3 cut below about 250 Hz, 550 Hz and 1.2 kHz, "
                      "to thin a sound out or make room for a bass." },
        };

        constexpr HelpLine vcfLines[] {
            { "FREQ", "The cutoff: how bright the sound is. Each step is about an octave and a half." },
            { "RES", "Emphasis at the cutoff. From about 9 the filter sings a note of its own." },
            { "ENV", "How far the envelope opens the filter on each note. Nothing under 1.2, as on the instrument. "
                     "The switch beside it turns the envelope upside down." },
            { "LFO", "How far the LFO sweeps the cutoff. Nothing under 1.2, half an octave each way at 2.5, "
                     "over three octaves at 10." },
            { "KYBD", "How much the cutoff follows the pitch: the keys and RANGE. At 10 high notes are as bright as low ones." },
        };

        constexpr HelpLine vcaLines[] {
            { "ENV, GATE", "ENV shapes the level of each note with the envelope. GATE is simply on while the key is down, "
                           "which leaves the envelope to the filter." },
            { "LEVEL", "The volume of the preset, 2 dB a step. Above 7 a big chord can clip." },
            { "Meter", "What leaves the synth. The top light means it is at full scale: turn LEVEL down." },
        };

        constexpr HelpLine envLines[] {
            { "A", "Attack: how long the note takes to rise, from a click to about 3 seconds." },
            { "D", "Decay sets the time to fall towards sustain. At 7.5 it covers 90% in about 2.9 seconds." },
            { "S", "Sustain: the level that is held while the key is down." },
            { "R", "Release sets how long the note rings after key-up. At 7.5 it falls by 90% in about 2.1 seconds." },
        };

        constexpr HelpLine chorusLines[] {
            { "I", "A slow, wide sweep." },
            { "II", "The same, faster." },
            { "I and II", "Both in: a fast, shallow shimmer, nearly mono." },
        };

        constexpr HelpLine holdLines[] {
            { "HOLD", "Keeps notes sounding after the keys are let go, as the sustain pedal does. "
                      "With the arpeggio on it keeps the chord running until you play a new one." },
        };

        constexpr HelpLine arpeggioLines[] {
            { "ON", "Plays the keys you hold one after another." },
            { "MODE", "Upwards, up and down, downwards, or in random order, never the same note twice in a row." },
            { "RANGE", "Over one, two or three octaves." },
            { "RATE", "The speed, with CLOCK at INT." },
            { "GATE", "How long each note lasts: short at 0, up to the next note at 10." },
            { "CLOCK", "INT uses RATE. The other positions follow the tempo of the song, one step for each note of that length." },
        };

        constexpr HelpLine lfoLines[] {
            { "RATE", "The speed, from one wave in half a minute to 22 a second. 5 is about 3.5 a second." },
            { "DELAY TIME", "How long the LFO waits after a key before it fades in, up to 2 seconds. PWM by the LFO does not wait." },
            { "TRIG MODE", "AUTO: the LFO comes in with the keys. MAN: only while LFO TRIG on the bender is held." },
        };

        constexpr HelpLine benderLines[] {
            { "DCO", "How far the lever bends the pitch: a whole tone at 6, a fifth at 10." },
            { "VCF", "How far the lever moves the cutoff." },
            { "MOD", "Vibrato, as deep as the wheel is turned. It moves with the modulation wheel of your keyboard." },
            { "LFO TRIG", "Brings the LFO in while it is held, with TRIG MODE at MAN." },
            { "LEVER", "Springs back to the middle. It moves with the pitch wheel of your keyboard." },
        };

        constexpr HelpLine voiceLines[] {
            { "ASSIGN", "POLY: a voice for each note. MONO: one voice. UNI: six voices on one note." },
            { "VOICES", "In POLY: how many notes sound together. 6 is the instrument. More uses more of the processor, "
                        "and a big chord gets louder. Not saved with a preset." },
            { "LEGATO", "In MONO and UNI: a key played while another is held moves the pitch without starting the envelope again." },
            { "PORTA", "Glide: how long the pitch takes to reach a new key, up to 3 seconds. 0 jumps." },
            { "DETUNE", "In UNI: how far apart the six voices are tuned." },
            { "DRIFT", "How much the voices differ from each other and wander, like an instrument that has aged." },
        };

        constexpr HelpLine touchLines[] {
            { "VEL VCA", "How much harder keys play louder." },
            { "VEL ENV", "How much harder keys open the filter further with the envelope." },
            { "AFTER VCF", "How far pressing a held key down opens the filter (aftertouch), up to three octaves." },
        };

        constexpr HelpLine lfo2Lines[] {
            { "TO", "What it moves. PULSE WIDTH needs the pulse wave, LFO RATE is the speed of the first LFO." },
            { "WAVE", "RANDOM jumps to a new value every cycle." },
            { "CLOCK", "INT uses RATE. The other positions follow the tempo of the song: one cycle in that length." },
            { "RATE", "The speed, with CLOCK at INT: a cycle in 20 seconds at 0, 1 a second at 5, 20 a second at 10." },
            { "DEPTH", "How far it moves. 0 is off. At 10 the cutoff goes four octaves each way, the pitch one." },
        };

        constexpr HelpLine filterExtrasLines[] {
            { "DRIVE", "How hard the oscillators drive the filter. 5 is the instrument; higher is rougher, lower cleaner." },
            { "ENV 2", "Gives the filter, and PWM at ENV, an envelope of its own. ENV in the top row is then for the level alone." },
            { "A D S R", "The times of ENV 2, as those of ENV." },
        };

        constexpr HelpLine chorusExtrasLines[] {
            { "DEPTH", "How far the chorus sweeps. 10 is the instrument, 0 holds it still: a plain doubling." },
            { "NOISE", "The hiss of the chorus. 5 is about the instrument's, 0 none." },
        };
    }

    const Help dco { "dco", "DCO", "The oscillator, one for each voice.", dcoLines };
    const Help hpf { "hpf", "HPF", "A high-pass filter behind the voices, in four steps.", hpfLines };
    const Help vcf { "vcf", "VCF", "The low-pass filter, which does most of the talking.", vcfLines };
    const Help vca { "vca", "VCA", "The level of the sound.", vcaLines };
    const Help env { "env", "ENV", "The envelope: the course of each note, for the level and for the filter.", envLines };
    const Help chorus { "chorus", "CHORUS", "Thickens the sound and spreads it left and right.", chorusLines };

    const Help hold { "hold", "HOLD", "", holdLines };
    const Help arpeggio { "arpeggio", "ARPEGGIO", "Not saved with a preset, like HOLD.", arpeggioLines };
    const Help lfo { "lfo", "LFO", "The slow oscillator behind vibrato, filter sweeps and a moving pulse width.", lfoLines };
    const Help bender { "bender", "BENDER", "", benderLines };

    const Help voice { "voice", "VOICE", "How the keys get their voices. Not on the original instrument.", voiceLines };
    const Help touch { "touch", "TOUCH", "How hard you play. At 0 every key plays the same, as on the original.", touchLines };
    const Help lfo2 { "lfo2", "LFO 2", "A second slow oscillator that you point at one thing. Not on the original instrument.", lfo2Lines };
    const Help filterExtras { "vcfExtras", "VCF", "More for the filter. Not on the original instrument.", filterExtrasLines };
    const Help chorusExtras { "chorusExtras", "CHORUS", "Works while a chorus button is in.", chorusExtrasLines };
}

namespace
{
    constexpr int cardPadding = 12;
    constexpr int controlColumn = 82; // the controls' names, left of what they do
    constexpr int rowGap = 7;
    constexpr float sentenceSize = 13.0f;
    constexpr float controlSize = 10.5f;

    const juce::Colour cardFill { 0xff0f1012 };

    juce::TextLayout wrapped (const juce::String& text, juce::Colour colour, int maxWidth)
    {
        juce::AttributedString string;
        string.setWordWrap (juce::AttributedString::byWord);
        string.setLineSpacing (2.0f);
        string.append (text, sentence (sentenceSize), colour);

        juce::TextLayout layout;
        layout.createLayout (string, static_cast<float> (maxWidth));
        return layout;
    }
}

HelpMark::HelpMark (const Help& help, const Accent& accentToUse)
    : accent (accentToUse)
{
    setComponentID (juce::String ("help:") + help.id);
    setTitle (juce::String ("About ") + help.title);
    setSize (size, size);
}

void HelpMark::paint (juce::Graphics& g)
{
    const auto circle = getLocalBounds().toFloat().reduced (0.75f);

    if (over)
    {
        g.setColour (accent.name);
        g.fillEllipse (circle);
    }
    else
    {
        g.setColour (accent.rule);
        g.drawEllipse (circle, 1.2f);
    }

    g.setColour (over ? colour::body : accent.name);
    g.setFont (lettering (10.5f));
    g.drawText ("?", getLocalBounds(), juce::Justification::centred, false);
}

void HelpMark::hover (bool isOver)
{
    over = isOver;
    repaint();

    if (onHover != nullptr)
        onHover (isOver);
}

void HelpMark::mouseEnter (const juce::MouseEvent&)
{
    hover (true);
}

void HelpMark::mouseExit (const juce::MouseEvent&)
{
    hover (false);
}

HelpCard::HelpCard()
{
    setInterceptsMouseClicks (false, false);
}

void HelpCard::setHelp (const Help& help, const Accent& accentToUse)
{
    title = help.title;
    accent = &accentToUse;

    const int inner = width - 2 * cardPadding;
    int y = bandHeight + cardPadding;

    about = wrapped (help.about, colour::letteringSoft, inner);
    aboutTop = y;

    if (about.getNumLines() > 0)
        y += juce::roundToInt (about.getHeight()) + rowGap + 2;

    ruleY = about.getNumLines() > 0 ? y - 2 : -1;
    y += about.getNumLines() > 0 ? rowGap : 0;

    rows.clear();

    for (const auto& line : help.lines)
    {
        Row row { line.control, wrapped (line.text, colour::lettering, inner - controlColumn), y };
        y += juce::roundToInt (row.text.getHeight()) + rowGap;
        rows.push_back (std::move (row));
    }

    height = y - rowGap + cardPadding;
    repaint();
}

void HelpCard::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();

    const auto card = bounds.toFloat().reduced (0.6f);
    g.setColour (cardFill);
    g.fillRoundedRectangle (card, sectionCorner);

    juce::Path top;
    top.addRoundedRectangle (card.getX(), card.getY(), card.getWidth(), static_cast<float> (bandHeight), sectionCorner, sectionCorner, true, true, false, false);
    g.setColour (accent->band);
    g.fillPath (top);
    g.setColour (accent->frame);
    g.fillRect (card.getX(), static_cast<float> (bandHeight) - 0.4f, card.getWidth(), 1.0f);
    g.drawRoundedRectangle (card, sectionCorner, 1.2f);

    g.setColour (accent->name);
    g.setFont (lettering (13.5f).withExtraKerningFactor (0.07f));
    g.drawText (title, bounds.withHeight (bandHeight).reduced (cardPadding, 0), juce::Justification::centredLeft, false);

    const float left = static_cast<float> (cardPadding);
    const float inner = static_cast<float> (width - 2 * cardPadding);
    about.draw (g, { left, static_cast<float> (aboutTop), inner, about.getHeight() });

    if (ruleY >= 0)
    {
        g.setColour (colour::frame);
        g.fillRect (cardPadding, ruleY, width - 2 * cardPadding, 1);
    }

    for (const auto& row : rows)
    {
        g.setColour (colour::letteringSoft);
        g.setFont (lettering (controlSize));
        g.drawText (row.control, cardPadding, row.top + 1, controlColumn - 8, 14, juce::Justification::topLeft, false);
        row.text.draw (g, { left + controlColumn, static_cast<float> (row.top), inner - controlColumn, row.text.getHeight() });
    }
}
}

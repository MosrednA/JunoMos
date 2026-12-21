#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** The colours, the lettering and the lights of the panel, after the design
    the user brought (2026-12-21, docs/panel.md): dark metal, thin coloured
    frames, and light where something is on. */
namespace panel
{
namespace colour
{
    inline const juce::Colour body { 0xff232526 };          // the panel between the sections
    inline const juce::Colour section { 0xff1d1f21 };       // inside a section
    inline const juce::Colour frame { 0xff45484a };         // thin neutral lines
    inline const juce::Colour lettering { 0xffeceee9 };
    inline const juce::Colour letteringSoft { 0xff979a9b }; // the tagline, second lines
    inline const juce::Colour symbol { 0xfff4cb9b };        // printed symbols and the lines that tie a switch to its slider

    inline const juce::Colour slot { 0xff060708 };          // where a slider, switch or lever runs
    inline const juce::Colour capLight { 0xff77787a };      // the dark metal of slider and lever caps
    inline const juce::Colour capDark { 0xff242526 };
    inline const juce::Colour capDisabled { 0xff3b3c40 };   // a key cap that does nothing now

    inline const juce::Colour ledOn { 0xffff5a3c };         // the small light over a button
    inline const juce::Colour ledOff { 0xff3d1712 };
    inline const juce::Colour choiceOn { 0xffffb25e };      // the light of a switch's position
    inline const juce::Colour choiceGlow { 0xffff6a1e };
    inline const juce::Colour choiceOff { 0xff312f18 };

    inline const juce::Colour key { 0xffbfc1bc };           // a cap without light in it
    inline const juce::Colour keyWarning { 0xffe0603f };    // a key that replaces or deletes
    inline const juce::Colour litIvory { 0xffffdca6 };
    inline const juce::Colour litOrange { 0xffff8a3e };
    inline const juce::Colour litYellow { 0xfffdd53c };
    inline const juce::Colour litCyan { 0xff7feeee };

    inline const juce::Colour glass { 0xff0c1a1d };         // the displays
    inline const juce::Colour glassLit { 0xff14282d };
    inline const juce::Colour glassText { 0xff9debee };
    inline const juce::Colour glassMark { 0xffe07a68 };     // EDITED and what went wrong

    inline const juce::Colour steel { 0xff8f9090 };
    inline const juce::Colour steelDark { 0xff4a4b4b };
}

/** The colour of a section: its frame, its band and the light in its sliders. */
struct Accent
{
    juce::Colour frame; // the outline and the line under the band
    juce::Colour rule;  // the lines beside the name
    juce::Colour band;  // behind the name
    juce::Colour name;
    juce::Colour scale; // the printed scales
    juce::Colour light; // the core of a lit slider
    juce::Colour glow;  // around it
};

namespace accent
{
    /** What makes the sound. */
    inline const Accent orange { juce::Colour (0xffa95c44), juce::Colour (0xffe08a55), juce::Colour (0xff55301f), juce::Colour (0xfff7c49a),
                                 juce::Colour (0xffb39d88), juce::Colour (0xffffc98d), juce::Colour (0xffff6a1e) };
    /** What the hands do. */
    inline const Accent cyan { juce::Colour (0xff4a8b9f), juce::Colour (0xff70b9cd), juce::Colour (0xff1b3f4d), juce::Colour (0xffc9effa),
                               juce::Colour (0xff86a4ab), juce::Colour (0xffa2f1fb), juce::Colour (0xff1fb2d5) };
    /** The filter's extras. */
    inline const Accent gold { juce::Colour (0xffa27537), juce::Colour (0xffd59d50), juce::Colour (0xff4d351a), juce::Colour (0xfff6d197),
                               juce::Colour (0xffb3a283), juce::Colour (0xffffc98d), juce::Colour (0xffff7a1e) };
    /** The chorus's extras. */
    inline const Accent violet { juce::Colour (0xff84498f), juce::Colour (0xffb877be), juce::Colour (0xff412446), juce::Colour (0xfff0caf0),
                                 juce::Colour (0xffa890ab), juce::Colour (0xfffabff6), juce::Colour (0xffc53fce) };
}

/** The panel's own typeface, Lexend (plugin/fonts), loaded once for all open
    panels. The panel holds one of these for as long as it lives. */
class Faces
{
public:
    Faces();

    const juce::Typeface::Ptr bold;
    const juce::Typeface::Ptr regular;
};

/** The heavy face everything on the panel is printed in. */
juce::Font lettering (float height);

/** The regular face, for a sentence. */
juce::Font sentence (float height);

/** Light that spreads from a shape: `reach` is how far, `strength` 0 to 1. */
void drawGlow (juce::Graphics&, juce::Rectangle<float> shape, float corner, juce::Colour, float reach, float strength);

/** A round light that is on. */
void drawLight (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour core, juce::Colour glow);

/** A round light that is off. */
void drawDarkLight (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour);

/** The top of a key: frosted plastic with a bevelled edge, lit from inside or
    not. */
void drawCap (juce::Graphics&, juce::Rectangle<float> face, juce::Colour, bool lit, bool highlighted);

/** The glass of a display. */
void drawGlass (juce::Graphics&, juce::Rectangle<float>, bool highlighted);

/** The grain of the metal, over everything in the area. */
void drawGrain (juce::Graphics&, juce::Rectangle<int>);

inline constexpr float restingAlpha = 0.5f; // a control that does nothing for now

inline constexpr int bandHeight = 20; // the band with a section's name
inline constexpr int sectionFoot = 3;  // what the frame takes at the bottom
inline constexpr float sectionCorner = 4.0f;

/** A group of controls: a thin frame, and the band with its name between two
    lines. `markWidth` is what the end of the band holds besides the name (the
    "?" of a section, 0 for none): the name is centred in the band, or in what
    is left of it when it would come too close to the mark. */
void drawSection (juce::Graphics&, juce::Rectangle<int>, const Accent&, const juce::String& title, int markWidth);
}

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** The colours, the lettering and the frame of a section of the panel. They
    are our own choices for a dark panel; none of them is measured from an
    instrument. */
namespace panel
{
namespace colour
{
    inline const juce::Colour body { 0xff17181a };          // the panel between the sections
    inline const juce::Colour section { 0xff222326 };       // inside a section
    inline const juce::Colour frame { 0xff4a4c51 };         // thin lines around a section
    inline const juce::Colour lettering { 0xffeceae3 };
    inline const juce::Colour letteringSoft { 0xff8b8d92 }; // scales, link lines, the tagline

    inline const juce::Colour bandSound { 0xffb9432a };     // sections that make the sound
    inline const juce::Colour bandPlay { 0xff2c6a99 };      // what the hands do while playing
    inline const juce::Colour bandExtra { 0xff66707a };     // what the instrument does not have

    inline const juce::Colour slot { 0xff050506 };          // where a slider, switch or lever runs
    inline const juce::Colour capLight { 0xffe9e6dd };
    inline const juce::Colour capDark { 0xffa3a199 };
    inline const juce::Colour capDisabled { 0xff3b3c40 };   // a key cap that does nothing now

    inline const juce::Colour ledOn { 0xffff4030 };
    inline const juce::Colour ledOff { 0xff3d1210 };

    inline const juce::Colour buttonIvory { 0xffd9d6cc };
    inline const juce::Colour buttonAmber { 0xffd9a521 };
    inline const juce::Colour buttonOrange { 0xffd9731f };

    inline const juce::Colour wood { 0xff5a3922 };
    inline const juce::Colour woodDark { 0xff2f1c10 };
}

/** The bold face everything on the panel is printed in. */
inline juce::Font lettering (float height)
{
    return juce::Font (juce::FontOptions (height, juce::Font::bold));
}

/** The regular face, for a sentence. */
inline juce::Font sentence (float height)
{
    return juce::Font (juce::FontOptions (height));
}

inline constexpr int bandHeight = 20; // the coloured band with a section's name
inline constexpr int footHeight = 3;  // the line in the same colour that closes it

/** A group of controls: the band with its name, the foot, and thin lines down
    the sides. `markWidth` is what the end of the band holds besides the name
    (the "?" of a section, 0 for none): the name is centred in the band, or in
    what is left of it when it would come too close to the mark. */
inline void drawSection (juce::Graphics& g, juce::Rectangle<int> bounds, juce::Colour bandColour, const juce::String& title, int markWidth)
{
    const auto band = bounds.withHeight (bandHeight);
    const auto foot = bounds.withTop (bounds.getBottom() - footHeight);

    g.setColour (colour::section);
    g.fillRect (bounds);
    g.setColour (bandColour);
    g.fillRect (band);
    g.fillRect (foot);

    g.setColour (colour::frame);
    g.fillRect (bounds.getX(), band.getBottom(), 1, foot.getY() - band.getBottom());
    g.fillRect (bounds.getRight() - 1, band.getBottom(), 1, foot.getY() - band.getBottom());

    const auto face = lettering (13.0f).withExtraKerningFactor (0.08f);
    const int clearOfMark = 6;
    const int nameRight = band.getCentreX() + juce::GlyphArrangement::getStringWidthInt (face, title) / 2;
    const bool tooClose = markWidth > 0 && nameRight > band.getRight() - markWidth - clearOfMark;

    g.setColour (colour::lettering);
    g.setFont (face);
    g.drawText (title, tooClose ? band.withTrimmedRight (markWidth) : band, juce::Justification::centred, false);
}
}

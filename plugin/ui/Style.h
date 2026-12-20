#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** The colours and the lettering of the panel. They are our own choices for a
    dark panel; none of them is measured from an instrument. */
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

    inline const juce::Colour slot { 0xff050506 };          // where a slider, switch or lever runs
    inline const juce::Colour capLight { 0xffe9e6dd };
    inline const juce::Colour capDark { 0xffa3a199 };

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
}

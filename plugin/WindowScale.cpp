#include "WindowScale.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr auto rootTag = "JunoMosWindow";
    constexpr auto scaleAttribute = "scale";
}

WindowScale::WindowScale (juce::File fileToUse)
    : file (std::move (fileToUse))
{
}

juce::File WindowScale::defaultFile()
{
    auto data = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);

   #if JUCE_MAC
    data = data.getChildFile ("Application Support");
   #endif

    return data.getChildFile ("JunoMos").getChildFile ("Window.xml");
}

void WindowScale::setFile (juce::File newFile)
{
    file = std::move (newFile);
}

std::optional<double> WindowScale::read() const
{
    const auto xml = juce::parseXML (file);

    if (xml == nullptr || ! xml->hasTagName (rootTag) || ! xml->hasAttribute (scaleAttribute))
        return std::nullopt;

    const auto text = xml->getStringAttribute (scaleAttribute);

    if (! text.containsOnly ("0123456789.") || text.isEmpty())
        return std::nullopt;

    const double scale = text.getDoubleValue();

    if (! std::isfinite (scale))
        return std::nullopt;

    return std::clamp (scale, smallest, largest);
}

bool WindowScale::write (double scale) const
{
    juce::XmlElement xml (rootTag);
    xml.setAttribute (scaleAttribute, juce::String (std::clamp (scale, smallest, largest), 3));

    return file.getParentDirectory().createDirectory() && xml.writeTo (file);
}

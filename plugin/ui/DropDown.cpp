#include "DropDown.h"

#include "Segments.h"
#include "Style.h"

namespace panel
{
namespace
{
    constexpr float textSize = 9.5f;
    constexpr float textInset = 6.0f;
    constexpr float arrowRoom = 15.0f;
    constexpr float arrowWidth = 7.0f;
    constexpr float arrowHeight = 4.5f;
}

DropDownLook::DropDownLook()
{
    setColour (juce::PopupMenu::backgroundColourId, colour::glass);
    setColour (juce::PopupMenu::textColourId, colour::glassText);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent::cyan.band.brighter (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, colour::lettering);
}

void DropDownLook::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<int> (width, height).toFloat();
    drawGlass (g, bounds, box.isMouseOver (true));
    drawSegments (g, box.getText(), bounds.withTrimmedLeft (textInset).withTrimmedRight (arrowRoom), textSize, colour::glassText, true);

    const float x = bounds.getRight() - arrowRoom * 0.55f;
    const float y = bounds.getCentreY();
    juce::Path arrow;
    arrow.addTriangle (x - arrowWidth * 0.5f, y - arrowHeight * 0.5f, x + arrowWidth * 0.5f, y - arrowHeight * 0.5f, x, y + arrowHeight * 0.5f);
    g.setColour (colour::glassText);
    g.fillPath (arrow);
}

void DropDownLook::positionComboBoxText (juce::ComboBox&, juce::Label& label)
{
    // The display draws the text itself.
    label.setBounds ({});
}

juce::Font DropDownLook::getPopupMenuFont() { return lettering (12.0f); }

DropDown::DropDown (juce::AudioProcessorValueTreeState& state, const char* parameterId, const juce::StringArray& words)
{
    const auto* parameter = state.getParameter (parameterId);
    jassert (parameter != nullptr && parameter->getNumSteps() == words.size());

    setLookAndFeel (&look);
    setTitle (parameter->getName (64));
    setComponentID (parameterId);
    setWantsKeyboardFocus (false); // the host keeps its keys
    setRepaintsOnMouseActivity (true);
    addItemList (words, 1);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, parameterId, *this);
}

DropDown::~DropDown()
{
    setLookAndFeel (nullptr);
}
}

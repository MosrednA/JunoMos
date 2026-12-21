#include "DropDown.h"

#include "Style.h"

namespace panel
{
namespace
{
    constexpr float textSize = 10.5f;
    constexpr float corner = 3.0f;
    constexpr int textLeft = 7;
    constexpr int arrowRoom = 16;
    constexpr float arrowWidth = 7.0f;
    constexpr float arrowHeight = 4.5f;
}

DropDownLook::DropDownLook()
{
    setColour (juce::ComboBox::textColourId, colour::ledOn);
    setColour (juce::PopupMenu::backgroundColourId, colour::slot);
    setColour (juce::PopupMenu::textColourId, colour::lettering);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colour::bandExtra);
    setColour (juce::PopupMenu::highlightedTextColourId, colour::lettering);
}

void DropDownLook::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<int> (width, height).toFloat().reduced (0.5f);
    g.setColour (colour::slot);
    g.fillRoundedRectangle (bounds, corner);
    g.setColour (box.isMouseOver (true) ? colour::letteringSoft : colour::frame);
    g.drawRoundedRectangle (bounds, corner, 1.0f);

    const float x = bounds.getRight() - static_cast<float> (arrowRoom) * 0.5f;
    const float y = bounds.getCentreY();
    juce::Path arrow;
    arrow.addTriangle (x - arrowWidth * 0.5f, y - arrowHeight * 0.5f, x + arrowWidth * 0.5f, y - arrowHeight * 0.5f, x, y + arrowHeight * 0.5f);
    g.setColour (colour::ledOn.darker (0.3f));
    g.fillPath (arrow);
}

void DropDownLook::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (textLeft, 0, box.getWidth() - textLeft - arrowRoom, box.getHeight());
    label.setBorderSize ({});
    label.setFont (getComboBoxFont (box));
}

juce::Font DropDownLook::getComboBoxFont (juce::ComboBox&) { return lettering (textSize); }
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

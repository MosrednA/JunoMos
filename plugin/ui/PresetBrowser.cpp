#include "PresetBrowser.h"

#include "../Processor.h"
#include "Style.h"

namespace panel
{
namespace
{
    // Measured inside the section's band and foot.
    constexpr int padding = 10;       // left and right
    constexpr int contentMargin = 8;  // above and below
    constexpr int filterWidth = 260;  // four chips and their gaps
    constexpr int actionWidth = 280;
    constexpr int gutter = 16;        // between the list and what is beside it, with a line down its middle

    constexpr int captionHeight = 12;
    constexpr int captionGap = 4;
    constexpr int chipHeight = TagChips::chipHeight;
    constexpr int chipGap = TagChips::gap;
    constexpr int groupGap = 12;
    constexpr int clearWidth = 112;

    constexpr int rowHeight = 24;
    constexpr int rowPadding = 10;
    constexpr int rowTagsWidth = 240;
    constexpr int badgeWidth = 34;
    constexpr int badgeHeight = 13;
    constexpr int badgeGap = 8;
    constexpr int scrollBarWidth = 10;

    constexpr int closeWidth = 74;

    // The right-hand side, from its top.
    constexpr int nameTop = captionHeight + captionGap;
    constexpr int nameHeight = 20;
    constexpr int tagLineTop = nameTop + nameHeight + 2;
    constexpr int keyHeight = 26;
    constexpr int keyGap = 6;
    constexpr int keysTop = tagLineTop + captionHeight + 12;
    constexpr int noteTop = keysTop + 2 * keyHeight + keyGap + 10;

    constexpr int fieldTop = captionHeight + captionGap;
    constexpr int fieldHeight = 24;
    constexpr int formTagsTop = fieldTop + fieldHeight + 6;
    constexpr int noteGap = 3; // above and below what went wrong, which may take two lines
    constexpr int formNoteTop = formTagsTop + TagChips::height + noteGap;
    constexpr int questionTop = captionHeight + 10;

    constexpr int maxNameLength = 40;
    constexpr float waitingAlpha = 0.35f; // the list and the filter while a question is open

    juce::Font captionFont()
    {
        return lettering (9.5f).withExtraKerningFactor (0.12f);
    }

    void drawParagraph (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area, juce::Colour colour,
                        juce::AttributedString::WordWrap wrap)
    {
        juce::AttributedString paragraph;
        paragraph.append (text, sentence (12.0f), colour);
        paragraph.setWordWrap (wrap);

        // Lines that do not fit are left out, so that it never runs into what is below.
        juce::TextLayout layout;
        layout.createLayout (paragraph, static_cast<float> (area.getWidth()), static_cast<float> (area.getHeight()));
        layout.draw (g, area.toFloat());
    }
}

/** A line of the list. */
class PresetBrowser::Row : public juce::Button
{
public:
    Row()
        : juce::Button ({})
    {
        leaveKeyboardFocusAlone (*this);
    }

    void show (const Entry& newEntry, bool nowInUse)
    {
        entry = newEntry;
        inUse = nowInUse;
        setComponentID ("preset:" + entry.name);
        setTitle (entry.name);
        repaint();
    }

    const Entry& shown() const { return entry; }

    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto bar = getLocalBounds().reduced (0, 1);

        if (inUse)
        {
            g.setColour (accent::orange.band);
            g.fillRect (bar);
            g.setColour (accent::orange.rule);
            g.fillRect (bar.withWidth (2));
        }
        else if (highlighted || down)
        {
            g.setColour (colour::lettering.withAlpha (down ? 0.12f : 0.07f));
            g.fillRect (bar);
        }

        auto line = bar.reduced (rowPadding, 0);

        g.setFont (captionFont());
        g.setColour (inUse ? colour::lettering.withAlpha (0.85f) : colour::letteringSoft);
        g.drawText (tagWords (entry.tags), line.removeFromRight (rowTagsWidth), juce::Justification::centredRight, true);
        line.removeFromRight (rowPadding);

        const auto nameFont = lettering (12.5f);
        const int badgeSpace = entry.factory ? 0 : badgeGap + badgeWidth;
        const int nameWidth = juce::jmin (juce::GlyphArrangement::getStringWidthInt (nameFont, entry.name) + 2,
                                          line.getWidth() - badgeSpace);

        g.setFont (nameFont);
        g.setColour (colour::lettering);
        g.drawText (entry.name, line.removeFromLeft (nameWidth), juce::Justification::centredLeft, true);

        if (entry.factory)
            return;

        // The user's own carry a small plate.
        line.removeFromLeft (badgeGap);
        const auto badge = line.removeFromLeft (badgeWidth).withSizeKeepingCentre (badgeWidth, badgeHeight).toFloat().reduced (0.5f);

        g.setColour (inUse ? colour::lettering : colour::letteringSoft);
        g.drawRoundedRectangle (badge, 2.0f, 1.0f);
        g.setFont (lettering (8.5f).withExtraKerningFactor (0.1f));
        g.drawText ("USER", badge, juce::Justification::centred, false);
    }

private:
    Entry entry;
    bool inUse = false;
};

/** At the right end of the band. */
class PresetBrowser::CloseButton : public juce::Button
{
public:
    CloseButton()
        : juce::Button ("Close")
    {
        setTitle ("Close presets");
        leaveKeyboardFocusAlone (*this);
    }

    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        if (highlighted || down)
        {
            g.setColour (juce::Colours::black.withAlpha (down ? 0.35f : 0.2f));
            g.fillRect (getLocalBounds().reduced (1));
        }

        auto area = getLocalBounds().reduced (rowPadding, 0);
        const auto cross = area.removeFromRight (8).toFloat().withSizeKeepingCentre (8.0f, 8.0f);

        g.setColour (accent::orange.name);
        g.drawLine ({ cross.getTopLeft(), cross.getBottomRight() }, 1.6f);
        g.drawLine ({ cross.getBottomLeft(), cross.getTopRight() }, 1.6f);
        g.setFont (lettering (10.0f).withExtraKerningFactor (0.1f));
        g.drawText ("CLOSE", area.withTrimmedRight (6), juce::Justification::centredRight, false);
    }
};

PresetBrowser::PresetBrowser (JunoMosProcessor& owner)
    : synth (owner),
      closeButton (std::make_unique<CloseButton>()),
      saveButton ("SAVE", colour::key),
      saveAsButton ("SAVE AS", colour::key),
      editButton ("EDIT", colour::key),
      deleteButton ("DELETE", colour::key),
      cancelButton ("CANCEL", colour::key),
      confirmButton ("SAVE", colour::key)
{
    setComponentID ("presetBrowser");
    setTitle ("Presets");
    setWantsKeyboardFocus (true);

    closeButton->setComponentID ("browserClose");
    closeButton->onClick = [this] { close(); };

    showAllChip.setComponentID ("showAll");
    showFactoryChip.setComponentID ("showFactory");
    showUserChip.setComponentID ("showUser");

    for (auto* chip : { &showAllChip, &showFactoryChip, &showUserChip })
    {
        chip->setClickingTogglesState (true);
        chip->setRadioGroupId (1);
        chip->onClick = [this] { showAll(); };
    }

    showAllChip.setToggleState (true, juce::dontSendNotification);
    filterTags.onChange = [this] { showAll(); };
    clearChip.setComponentID ("filterClear");
    clearChip.onClick = [this] { clearFilter(); };

    list.setComponentID ("presetList");
    list.setTitle ("Presets");
    list.setModel (this);
    list.setRowHeight (rowHeight);
    list.setWantsKeyboardFocus (false); // the arrow keys step and load here; the list's own would only select
    list.setMouseClickGrabsKeyboardFocus (false);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list.getViewport()->setScrollBarThickness (scrollBarWidth);
    list.getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, colour::frame);

    saveButton.setComponentID ("actionSave");
    saveAsButton.setComponentID ("actionSaveAs");
    editButton.setComponentID ("actionEdit");
    deleteButton.setComponentID ("actionDelete");
    cancelButton.setComponentID ("questionCancel");
    confirmButton.setComponentID ("questionConfirm");

    saveButton.onClick = [this] { save(); };
    saveAsButton.onClick = [this] { beginSaveAs(); };
    editButton.onClick = [this] { beginEdit(); };
    deleteButton.onClick = [this] { error.clear(); setMode (Mode::askDelete); };
    cancelButton.onClick = [this] { cancel(); };
    confirmButton.onClick = [this] { confirm(); };

    nameField.setComponentID ("presetName");
    nameField.setTitle ("Preset name");
    nameField.setFont (lettering (13.0f));
    nameField.setJustification (juce::Justification::centredLeft);
    nameField.setIndents (8, 0);
    nameField.setInputRestrictions (maxNameLength);
    nameField.setSelectAllWhenFocused (true);
    nameField.setColour (juce::TextEditor::backgroundColourId, colour::slot);
    nameField.setColour (juce::TextEditor::textColourId, colour::lettering);
    nameField.setColour (juce::TextEditor::outlineColourId, colour::frame);
    nameField.setColour (juce::TextEditor::focusedOutlineColourId, colour::letteringSoft);
    nameField.setColour (juce::TextEditor::highlightColourId, accent::orange.band.brighter (0.3f));
    nameField.setColour (juce::TextEditor::highlightedTextColourId, colour::lettering);
    nameField.setColour (juce::CaretComponent::caretColourId, colour::lettering);
    nameField.onReturnKey = [this] { confirm(); };
    nameField.onEscapeKey = [this] { cancel(); };

    for (auto* child : std::initializer_list<juce::Component*> { closeButton.get(), &showAllChip, &showFactoryChip, &showUserChip,
                                                                 &filterTags, &clearChip, &list, &saveButton, &saveAsButton,
                                                                 &editButton, &deleteButton, &nameField, &formTags,
                                                                 &cancelButton, &confirmButton })
        addChildComponent (*child);

    for (auto* child : std::initializer_list<juce::Component*> { closeButton.get(), &showAllChip, &showFactoryChip, &showUserChip,
                                                                 &filterTags, &list })
        child->setVisible (true);

    setMode (Mode::browse);
    showAll();
}

PresetBrowser::~PresetBrowser()
{
    list.setModel (nullptr);
}

void PresetBrowser::open()
{
    if (isVisible())
        return;

    synth.presets.refresh(); // another instance may have saved or deleted something
    error.clear();
    setVisible (true);
    setMode (Mode::browse);
    showAll();
    bringInUseIntoView();

    if (onChange != nullptr)
        onChange();
}

void PresetBrowser::close()
{
    if (! isVisible())
        return;

    setMode (Mode::browse);
    setVisible (false);

    if (onChange != nullptr)
        onChange();
}

void PresetBrowser::step (int direction)
{
    if (mode != Mode::browse)
        setMode (Mode::browse);

    const auto choice = isVisible() ? entries : matching (Scope::all, {});

    if (choice.empty())
        return;

    const auto now = readInUse();
    const auto found = std::find_if (choice.begin(), choice.end(), [&now] (const Entry& entry)
    {
        return now.kind != Kind::unsaved && entry.factory == (now.kind == Kind::factory) && entry.name == now.name;
    });

    // From a preset that is not among them: to the first, or back to the last.
    const auto count = static_cast<int> (choice.size());
    const int next = found == choice.end() ? (direction > 0 ? 0 : count - 1)
                                           : (static_cast<int> (found - choice.begin()) + direction + count) % count;

    load (choice[static_cast<size_t> (next)]);
}

void PresetBrowser::save()
{
    const auto now = readInUse();

    if (now.kind != Kind::user)
    {
        // It needs a name. With the name already being asked for, this is the answer.
        if (mode == Mode::saveAs)
        {
            confirm();
            return;
        }

        open();
        beginSaveAs();
        return;
    }

    const auto result = synth.savePreset (now.name, now.tags);

    if (mode != Mode::browse)
        setMode (Mode::browse);

    error = result.getErrorMessage();

    if (result.failed())
        open();

    changed();
}

void PresetBrowser::follow()
{
    const auto now = readInUse();

    if (now == inUse)
        return;

    const bool another = now.name != inUse.name || now.kind != inUse.kind;

    // A question about a preset that is no longer the one in use has lost its subject.
    if (another && mode != Mode::browse)
        setMode (Mode::browse);

    showAll();

    if (another)
        bringInUseIntoView();
}

int PresetBrowser::getNumRows()
{
    return static_cast<int> (entries.size());
}

juce::Component* PresetBrowser::refreshComponentForRow (int row, bool, juce::Component* existing)
{
    std::unique_ptr<Row> line (static_cast<Row*> (existing));

    if (! juce::isPositiveAndBelow (row, getNumRows()))
        return nullptr;

    if (line == nullptr)
    {
        line = std::make_unique<Row>();
        line->onClick = [this, clicked = line.get()] { load (clicked->shown()); };
    }

    line->show (entries[static_cast<size_t> (row)], row == rowInUse());
    return line.release();
}

std::vector<PresetBrowser::Entry> PresetBrowser::matching (Scope wanted, junomos::TagSet tags) const
{
    std::vector<Entry> found;

    for (const auto& preset : synth.presets.all())
    {
        const bool inScope = wanted == Scope::all || (wanted == Scope::factory) == preset.isFactory();

        if (inScope && preset.tags.hasAll (tags))
            found.push_back ({ preset.name, preset.tags, preset.isFactory() });
    }

    return found;
}

PresetBrowser::InUse PresetBrowser::readInUse() const
{
    const auto* preset = synth.currentPreset();

    if (preset == nullptr)
        return { synth.presetName(), Kind::unsaved, {}, false };

    return { preset->name, preset->isFactory() ? Kind::factory : Kind::user, preset->tags, synth.presetModified() };
}

PresetBrowser::Scope PresetBrowser::scope() const
{
    return showFactoryChip.getToggleState() ? Scope::factory
         : showUserChip.getToggleState()    ? Scope::user
                                            : Scope::all;
}

bool PresetBrowser::filtering() const
{
    return scope() != Scope::all || ! filterTags.tags().empty();
}

int PresetBrowser::rowInUse() const
{
    if (inUse.kind == Kind::unsaved)
        return -1;

    for (size_t i = 0; i < entries.size(); ++i)
        if (entries[i].factory == (inUse.kind == Kind::factory) && entries[i].name == inUse.name)
            return static_cast<int> (i);

    return -1;
}

juce::String PresetBrowser::freeName (const juce::String& wanted) const
{
    const auto taken = [this] (const juce::String& name)
    {
        return synth.presets.find (name, true) != nullptr || synth.presets.find (name, false) != nullptr;
    };

    auto stem = wanted.trim();

    if (stem.isEmpty() || ! taken (stem))
        return stem;

    // "Warm Pad" gives "Warm Pad 2", and that one "Warm Pad 3".
    if (const auto last = stem.fromLastOccurrenceOf (" ", false, false);
        stem.containsChar (' ') && last.isNotEmpty() && last.containsOnly ("0123456789"))
        stem = stem.upToLastOccurrenceOf (" ", false, false).trimEnd();

    for (int number = 2;; ++number)
        if (const auto name = stem + " " + juce::String (number); ! taken (name))
            return name;
}

void PresetBrowser::showAll()
{
    entries = matching (scope(), filterTags.tags());
    total = static_cast<int> (synth.presets.all().size());
    showInUse();
}

void PresetBrowser::showInUse()
{
    inUse = readInUse();

    const bool own = inUse.kind == Kind::user;
    saveButton.setEnabled (own);
    editButton.setEnabled (own);
    deleteButton.setEnabled (own);
    clearChip.setVisible (filtering());

    list.updateContent(); // the lines, and the mark of the one in use
    repaint();
}

void PresetBrowser::bringInUseIntoView()
{
    if (const int row = rowInUse(); row >= 0)
        list.scrollToEnsureRowIsOnscreen (row);
}

void PresetBrowser::clearFilter()
{
    showAllChip.setToggleState (true, juce::dontSendNotification);
    filterTags.setTags ({});
    showAll();
    bringInUseIntoView();
}

void PresetBrowser::load (Entry entry)
{
    error.clear();

    if (const auto* preset = synth.presets.find (entry.name, entry.factory))
    {
        synth.loadPreset (*preset);
    }
    else
    {
        synth.presets.refresh();
        error = "\"" + entry.name + "\" is no longer in the presets folder.";
    }

    changed();
}

void PresetBrowser::changed()
{
    showAll();

    // What was just saved or renamed has to be seen in the list.
    if (inUse.kind == Kind::user && rowInUse() < 0 && filtering())
        clearFilter();

    bringInUseIntoView();

    if (onChange != nullptr)
        onChange();
}

void PresetBrowser::setMode (Mode newMode)
{
    mode = newMode;

    const bool browsing = mode == Mode::browse;
    const bool naming = mode == Mode::saveAs || mode == Mode::edit;
    const bool replacing = mode == Mode::askReplace || mode == Mode::askDelete;

    for (auto* key : { &saveButton, &saveAsButton, &editButton, &deleteButton })
        key->setVisible (browsing);

    nameField.setVisible (naming);
    formTags.setVisible (naming);
    cancelButton.setVisible (! browsing);
    confirmButton.setVisible (! browsing);

    confirmButton.setWord (mode == Mode::askDelete    ? "DELETE"
                           : mode == Mode::askReplace ? "REPLACE"
                           : mode == Mode::edit       ? "OK"
                                                      : "SAVE");
    confirmButton.setCap (replacing ? colour::keyWarning : colour::key);

    // While a question is open the list and the filter wait: a click there
    // would load another preset over the panel that is being saved.
    for (auto* part : std::initializer_list<juce::Component*> { &list, &filterTags, &showAllChip, &showFactoryChip, &showUserChip, &clearChip })
    {
        part->setEnabled (browsing);
        part->setAlpha (browsing ? 1.0f : waitingAlpha);
    }

    if (naming && nameField.isShowing())
        nameField.grabKeyboardFocus();
    else if (isShowing())
        grabKeyboardFocus();

    repaint();
}

void PresetBrowser::beginSaveAs()
{
    error.clear();
    nameField.setText (freeName (inUse.name), juce::dontSendNotification);
    formTags.setTags (inUse.tags);
    setMode (Mode::saveAs);
    nameField.selectAll();
}

void PresetBrowser::beginEdit()
{
    error.clear();
    nameField.setText (inUse.name, juce::dontSendNotification);
    formTags.setTags (inUse.tags);
    setMode (Mode::edit);
    nameField.selectAll();
}

void PresetBrowser::confirm()
{
    error.clear();

    switch (mode)
    {
        case Mode::browse:
            break;

        case Mode::saveAs:
            wantedName = nameField.getText().trim();
            wantedTags = formTags.tags();

            if (synth.presets.find (wantedName, false) != nullptr)
                setMode (Mode::askReplace);
            else
                saveAs();

            break;

        case Mode::askReplace:
            saveAs();
            break;

        case Mode::edit:
            applyEdit();
            break;

        case Mode::askDelete:
            remove();
            break;
    }
}

void PresetBrowser::cancel()
{
    error.clear();

    // From the question about replacing, back to the name.
    setMode (mode == Mode::askReplace ? Mode::saveAs : Mode::browse);
}

void PresetBrowser::saveAs()
{
    const auto result = synth.savePreset (wantedName, wantedTags);

    if (result.failed())
    {
        setMode (Mode::saveAs);
        fail (result.getErrorMessage());
        return;
    }

    setMode (Mode::browse);
    changed();
}

void PresetBrowser::applyEdit()
{
    const auto* preset = synth.presets.find (inUse.name, false);

    if (preset == nullptr)
    {
        setMode (Mode::browse);
        fail ("\"" + inUse.name + "\" is no longer in the presets folder.");
        changed();
        return;
    }

    const auto result = synth.editPreset (*preset, nameField.getText(), formTags.tags());

    if (result.failed())
    {
        fail (result.getErrorMessage());
        return;
    }

    setMode (Mode::browse);
    changed();
}

void PresetBrowser::remove()
{
    // One that is gone already needs no deleting.
    const auto* preset = synth.presets.find (inUse.name, false);
    const auto result = preset != nullptr ? synth.deletePreset (*preset) : juce::Result::ok();

    setMode (Mode::browse);
    error = result.getErrorMessage();
    changed();
}

void PresetBrowser::fail (const juce::String& why)
{
    error = why;
    repaint();
}

bool PresetBrowser::keyPressed (const juce::KeyPress& key)
{
    if (key.isKeyCode (juce::KeyPress::escapeKey))
    {
        if (mode == Mode::browse)
            close();
        else
            cancel();

        return true;
    }

    if (mode != Mode::browse)
        return false;

    if (key.isKeyCode (juce::KeyPress::upKey) || key.isKeyCode (juce::KeyPress::downKey))
    {
        step (key.isKeyCode (juce::KeyPress::upKey) ? -1 : 1);
        return true;
    }

    return false;
}

void PresetBrowser::resized()
{
    closeButton->setBounds (getLocalBounds().removeFromTop (bandHeight).removeFromRight (closeWidth));

    auto content = getLocalBounds().withTrimmedTop (bandHeight).withTrimmedBottom (sectionFoot).reduced (padding, contentMargin);
    filterZone = content.removeFromLeft (filterWidth);
    actionZone = content.removeFromRight (actionWidth);
    listZone = content.reduced (gutter, 0);

    auto filter = filterZone.withTrimmedTop (captionHeight + captionGap);
    auto show = filter.removeFromTop (chipHeight);
    const int showWidth = (show.getWidth() - 2 * chipGap) / 3;

    showAllChip.setBounds (show.removeFromLeft (showWidth));
    showFactoryChip.setBounds (show.translated (chipGap, 0).removeFromLeft (showWidth));
    showUserChip.setBounds (show.removeFromRight (showWidth));

    filter.removeFromTop (groupGap + captionHeight + captionGap);
    filterTags.setBounds (filter.removeFromTop (TagChips::height));
    clearChip.setBounds (filter.removeFromBottom (chipHeight).removeFromRight (clearWidth));

    list.setBounds (listZone);

    const int keyWidth = (actionZone.getWidth() - keyGap) / 2;
    auto keys = actionZone.withTrimmedTop (keysTop);
    auto upper = keys.removeFromTop (keyHeight);
    auto lower = keys.withTrimmedTop (keyGap).removeFromTop (keyHeight);

    saveButton.setBounds (upper.removeFromLeft (keyWidth));
    saveAsButton.setBounds (upper.removeFromRight (keyWidth));
    editButton.setBounds (lower.removeFromLeft (keyWidth));
    deleteButton.setBounds (lower.removeFromRight (keyWidth));

    nameField.setBounds (actionZone.withTrimmedTop (fieldTop).withHeight (fieldHeight));
    formTags.setBounds (actionZone.withTrimmedTop (formTagsTop).withHeight (TagChips::height));

    auto answers = actionZone.withTop (actionZone.getBottom() - keyHeight);
    cancelButton.setBounds (answers.removeFromLeft (keyWidth));
    confirmButton.setBounds (answers.removeFromRight (keyWidth));
}

void PresetBrowser::paint (juce::Graphics& g)
{
    drawSection (g, getLocalBounds(), accent::orange, "PRESETS", closeWidth);

    g.setColour (colour::frame.withAlpha (0.7f));

    for (const int x : { filterZone.getRight() + gutter / 2, actionZone.getX() - gutter / 2 })
        g.fillRect (x, filterZone.getY(), 1, filterZone.getHeight());

    paintFilter (g);

    if (entries.empty())
        paintEmptyList (g);

    if (mode == Mode::browse)
        paintInUse (g);
    else
        paintQuestion (g);
}

void PresetBrowser::paintFilter (juce::Graphics& g) const
{
    const auto above = [this] (const juce::Component& component)
    {
        return filterZone.withY (component.getY() - captionGap - captionHeight).withHeight (captionHeight);
    };

    g.setFont (captionFont());
    g.setColour (colour::letteringSoft.withAlpha (mode == Mode::browse ? 1.0f : waitingAlpha));
    g.drawText ("SHOW", above (showAllChip), juce::Justification::centredLeft, false);
    g.drawText ("TAGS", above (filterTags), juce::Justification::centredLeft, false);

    const auto shown = juce::String (entries.size());
    const auto count = static_cast<int> (entries.size()) == total ? shown + (total == 1 ? " PRESET" : " PRESETS")
                                                                  : shown + " OF " + juce::String (total);
    g.drawText (count, filterZone.withTop (clearChip.getY()), juce::Justification::centredLeft, false);
}

void PresetBrowser::paintEmptyList (juce::Graphics& g) const
{
    // Nothing of the user's own at all, or a filter that leaves nothing.
    const bool noneYet = scope() == Scope::user && filterTags.tags().empty();
    const auto middle = listZone.withSizeKeepingCentre (listZone.getWidth(), 44);
    const float alpha = mode == Mode::browse ? 1.0f : waitingAlpha;

    g.setColour (colour::lettering.withAlpha (alpha));
    g.setFont (lettering (13.0f));
    g.drawText (noneYet ? "No presets of your own yet" : "No presets match",
                middle.withHeight (22), juce::Justification::centred, false);

    g.setColour (colour::letteringSoft.withAlpha (alpha));
    g.setFont (sentence (12.0f));
    g.drawText (noneYet ? "SAVE AS keeps the panel as one." : "Switch a tag off, or clear the filter.",
                middle.withTrimmedTop (22), juce::Justification::centred, false);
}

void PresetBrowser::paintInUse (juce::Graphics& g) const
{
    const juce::String kind (inUse.kind == Kind::factory ? "FACTORY PRESET"
                             : inUse.kind == Kind::user  ? "USER PRESET"
                                                         : "UNSAVED");
    const auto font = captionFont();
    auto caption = actionZone.withHeight (captionHeight);

    g.setFont (font);
    g.setColour (colour::letteringSoft);
    g.drawText (kind, caption.removeFromLeft (juce::GlyphArrangement::getStringWidthInt (font, kind) + 12),
                juce::Justification::centredLeft, false);

    if (inUse.edited)
    {
        g.setColour (colour::glassMark);
        g.drawText ("EDITED", caption, juce::Justification::centredLeft, false);
    }

    g.setColour (colour::lettering);
    g.setFont (lettering (15.0f));
    g.drawText (inUse.name, actionZone.withTrimmedTop (nameTop).withHeight (nameHeight), juce::Justification::centredLeft, true);

    g.setColour (colour::letteringSoft);
    g.setFont (font);
    g.drawText (inUse.tags.empty() ? juce::String ("NO TAGS") : tagWords (inUse.tags),
                actionZone.withTrimmedTop (tagLineTop).withHeight (captionHeight), juce::Justification::centredLeft, true);

    const auto note = actionZone.withTrimmedTop (noteTop);

    if (error.isNotEmpty())
        drawParagraph (g, error, note, colour::glassMark, juce::AttributedString::byChar);
    else if (inUse.kind == Kind::factory)
        drawParagraph (g, "A factory preset stays as it is. SAVE AS keeps your own version of it.",
                       note, colour::letteringSoft, juce::AttributedString::byWord);
    else if (inUse.kind == Kind::unsaved)
        drawParagraph (g, "The panel is not one of the presets. SAVE AS keeps it.",
                       note, colour::letteringSoft, juce::AttributedString::byWord);
}

void PresetBrowser::paintQuestion (juce::Graphics& g) const
{
    g.setColour (colour::lettering);
    g.setFont (lettering (10.5f).withExtraKerningFactor (0.1f));
    g.drawText (mode == Mode::saveAs       ? "SAVE AS"
                : mode == Mode::edit       ? "EDIT NAME AND TAGS"
                : mode == Mode::askReplace ? "REPLACE PRESET?"
                                           : "DELETE PRESET?",
                actionZone.withHeight (captionHeight), juce::Justification::centredLeft, false);

    const auto above = actionZone.withBottom (cancelButton.getY() - noteGap);

    if (mode == Mode::saveAs || mode == Mode::edit)
    {
        drawParagraph (g, error, above.withTrimmedTop (formNoteTop), colour::glassMark, juce::AttributedString::byChar);
        return;
    }

    // The name as it is written in the library, which may differ in capitals.
    const auto* existing = synth.presets.find (mode == Mode::askReplace ? wantedName : inUse.name, false);
    const auto name = "\"" + (existing != nullptr ? existing->name : inUse.name) + "\"";

    drawParagraph (g, mode == Mode::askReplace ? name + " is already one of your presets. Replace it with the panel as it is now?"
                                               : name + " goes to the recycle bin.",
                   above.withTrimmedTop (questionTop), colour::lettering, juce::AttributedString::byWord);
}
}

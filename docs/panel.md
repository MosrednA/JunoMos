# The panel

The panel (`plugin/Panel.*`, controls in `plugin/ui/`) is laid out once, at 1228 x 777 of its
own pixels, and drawn with vectors only, so it is sharp at every size. Its lettering is Lexend
(`plugin/fonts`, SIL Open Font License), built into the plugin. It shows the parameters that
exist, and the presets. The window around it (`plugin/Editor.*`) shows it larger or smaller.

## The look

The user brought a picture of the panel to build (2026-12-21): dark brushed metal, thin coloured
frames, lit sliders and buttons, blue-green displays. Gemini made image files for it in `design/` (not in git);
the brushed metal and the tinted dark caps come from there, redrawn as vectors, because images made
at twice the size blur in a large window on a dense screen. The picture itself was not consistent
(some lit positions, some steel knobs; sliders lit or not), so these rules are ours:

- **Light means on or at work.** A slider's slot is lit from its foot to the cap; one that does
  nothing for now is dark and faded (`Fader::setResting`). A button's cap lights up with the small
  light above it; off it is grey with a shade of its colour. A switch has a light at each position,
  and the chosen one is on. SAVE is lit while the panel is not kept as a preset.
- **Colours.** Orange is what makes the sound; blue is what the hands do, and VOICE, TOUCH and
  LFO 2; gold and violet are the extras of the filter and the chorus. `ui/Style.h` has them as
  `accent::orange`, `cyan`, `gold` and `violet`; a section passes its own on to its sliders.
- **The wave in the display and the meter by VCA show what the plugin plays.** The audio thread
  writes to `OutputView`, the panel looks thirty times a second (`ui/Scope`). The wave is 12 ms
  of the output, from where it rises through zero the steepest, always drawn to its full
  height; a long preset name takes its place. The meter's top light is full scale.
- **Drawing it** takes 13 ms for the whole panel and about 2 ms for the wave or the meter (measured
  at twice the size on the user's computer). `JunoMosPanel::paint` leaves out what lies outside
  the part that is drawn again; keep that when adding to it.
- `ui/Segments` draws the letters of the displays from fourteen segments, `ui/Logo` the name.

## The window's size

The corner at the bottom right drags the window from 0.7 to 2 times the panel's own size, in
the panel's proportions (the user picked this on 2026-12-21, after a review pointed out that
777 pixels do not fit a laptop of 1920 x 1080 at 150 %, which has 720).

- `JunoMosEditor` holds the panel as a child and gives it a transform; nothing in `Panel.cpp`
  knows about the size, and everything in it, the browser, the help card and the sliders' value
  bubbles included, is placed in the panel's own pixels.
- The size is one number for every instance on the computer, not part of a preset or of the
  host's project: a screen belongs to the computer. `WindowScale` keeps it in
  `JunoMos/Window.xml` in the user's application data (`%APPDATA%` on Windows), written when a
  window closes at another size than it opened at.
- While no size has been chosen a window opens at the panel's own size, or smaller when that
  would take more than 0.8 of what the main screen leaves free
  (`JunoMosEditor::scaleThatFits`; the 0.8 is an estimate of what a host's own window needs).
- The host's own scale for a dense screen is a transform on the editor itself
  (`AudioProcessorEditor::setScaleFactor`), which is why ours is on the child.

## Arrangement

Top row, the sound in signal order (orange):

| Section | Controls (parameter id) |
| --- | --- |
| DCO | RANGE switch 16'/8'/4' (`dcoRange`), LFO (`dcoLfo`), PWM (`dcoPwm`) with its LFO/MAN/ENV switch (`dcoPwmMode`), pulse and sawtooth buttons (`dcoPulse`, `dcoSaw`), SUB OSC (`dcoSub`), NOISE (`dcoNoise`) |
| HPF | FREQ, four steps 0-3 (`hpfFreq`) |
| VCF | FREQ (`vcfFreq`), RES (`vcfRes`), ENV (`vcfEnv`) with its polarity switch (`vcfPolarity`), LFO (`vcfLfo`), KYBD (`vcfKybd`) |
| VCA | ENV/GATE switch (`vcaMode`), LEVEL (`vcaLevel`), and the meter of the output |
| ENV | A, D, S, R (`envAttack`, `envDecay`, `envSustain`, `envRelease`) |
| CHORUS | buttons I and II (`chorusI`, `chorusII`); both lit is the third mode, both dark is off |

Second row, in the order of the instrument's own panel: HOLD (blue: one button, `hold`),
ARPEGGIO (blue: ON `arpOn`, MODE UP / U&D / DOWN / RAND `arpMode`, RANGE 1 / 2 / 3 `arpRange`,
RATE `arpRate`, GATE `arpGate` for the length of each note, CLOCK INT / 1/4 / 1/8 / 1/8T / 1/16 / 1/32 `arpClock`; GATE, CLOCK and RAND are ours and not
the instrument's; RATE is dimmed while the steps come from the song), LFO (RATE `lfoRate`, DELAY TIME `lfoDelay`, TRIG MODE AUTO/MAN `lfoTrigMode`),
then BENDER (blue: sensitivity sliders DCO `bendDco` and VCF `bendVcf`, the MOD wheel,
the LFO TRIG button, the lever). LFO sits in this row because the top row with it would need about 1400
pixels, or columns too narrow for their lettering.

Bottom row, blue, gold and violet: the extras, which the instrument does not have (see
`docs/extras.md`). VOICE (ASSIGN POLY / MONO / UNI `voiceAssign`, VOICES 6 / 8 / 10 / 12 `voices`, LEGATO `legato`, PORTA
`portamento`, DETUNE `unisonDetune`, DRIFT `drift`), TOUCH (VEL VCA `velocityVca`, VEL ENV
`velocityVcf`, AFTER VCF `aftertouchVcf`), LFO 2 (the lists TO `lfo2Target`,
WAVE `lfo2Wave` and CLOCK `lfo2Clock`, RATE `lfo2Rate`, DEPTH `lfo2Depth`), VCF (DRIVE `vcfDrive`, ENV 2 `env2On` and its
A D S R `env2Attack` ... `env2Release`) and CHORUS (DEPTH `chorusDepth`, NOISE
`chorusNoise`). LEGATO is dimmed in POLY, VOICES outside it, DETUNE outside UNI, LFO 2's RATE while CLOCK is
not at INT, ENV 2's sliders while it is off,
DEPTH and NOISE while no chorus button is in. The extras moved here from the second row when
the second set came (2026-12-20); everything that is not the instrument is in this row.

There is no on-screen keyboard: the user had it taken out (2026-12-20) to make room. Play from
a MIDI keyboard or the host.

HOLD and the arpeggio are
parameters, so a host saves and automates them, but a preset does not touch them (see
`docs/arpeggio-and-hold.md`). The extras are part of a patch and of a preset, except VOICES.

The lever and the wheel show where the wheels of the keyboard stand (the user asked to see them,
2026-12-21). The lever stands where the mouse and the pitch wheel (`JunoMosProcessor::pitchWheel`)
together put it. MIDI and the mouse both turn the MOD wheel (`JunoMosProcessor::modWheel`,
`ui/ModWheel`); the last one counts, and it stays where it is left. Nothing of this is saved.

The lever, the wheel and the LFO TRIG button are not parameters. The lever writes -1 to 1 to
`JunoMosProcessor::panelBend` and springs back to 0; the button holds
`JunoMosProcessor::panelLfoTrigger` true while it is down.

## The "?" of a section

Every section has a "?" at the right end of its band (the user asked for it, 2026-12-21). While
the mouse is over it, a card says what the section is for and what each of its controls does,
a line or two each. The card lies under the section's row, or above it for the bottom row, so
it never covers the controls it explains; it takes no clicks and goes when the mouse leaves.

- The texts are in `ui/Help.cpp`, one `Help` per section, in plain English for someone who has
  not read the docs. Their numbers are the engine's (the slider laws, `docs/extras.md`): when a
  law or a range changes, or a control is added, change the line there too.
- `open` takes the section's `Help`, which also gives the band its name, so a section cannot be
  without one. `addHelpMarks` places the marks after the rows have been spread out.
- `ui/Help.h` has `HelpMark` (the "?") and `HelpCard` (the one card they all share, laid out for
  its text each time it is shown). In a narrow section (HPF, CHORUS) the name is centred in what
  the mark leaves of the band (`drawSection`).
- With the browser open the top row's marks are under it and do nothing.

## How it is built

- `Panel.cpp` places every control once, column by column: `open` a section, `addFader`,
  `addSwitch` or `addToggle` for each column, `close` it. The window's width follows from the
  top row. To add a control, add a line in `buildSoundRow`, `buildPlayRow` or
  `buildExtrasRow`. The two lower rows are placed at their natural width and then spread out to
  the top row's (`spreadRow`): every control keeps its size and its centre moves, sections and
  their lettering with it.
- `ui/Fader` is a `juce::Slider` drawn by `FaderLook`; the cap is dragged from where it is and
  follows the mouse one to one. `ui/SlideSwitch` binds a choice parameter, first choice at the
  top. `ui/DropDown` is for a choice with too many positions for a switch: a small display that
  opens a list; `addDropDown` stacks three of them in one column. `ui/LedButton` is a button with a light. `ui/BendLever` is the bender, `ui/ModWheel` the modulation wheel. `ui/Glyphs` are
  the printed symbols, `ui/Style` the colours, the lettering and the lights.
- A fader must be added to the panel before it gets its bounds, otherwise it is laid out with
  the default look and the cap no longer lines up with the printed scale.

## Presets

The title bar holds the preset strip (`ui/PresetStrip`): a display with the name of the preset in
use and the wave that sounds, a key to either side that steps to the one before and after, and
SAVE. The display shows EDITED once a control has moved away from the preset, and UNSAVED when no preset has that name
(it was deleted, or the host restored a project made on another computer). Clicking the display
opens and closes the browser.

The browser (`ui/PresetBrowser`) lies over the top row and leaves the bottom row free, so
HOLD, the arpeggio and the bender stay at hand while trying presets. From left to right:

- **Filter.** ALL, FACTORY or USER, and the sixteen tags as chips (MONO, UNISON and VELOCITY say
  what a preset asks of the hands; JUNO-60, the last, finds the 56 patches of the instrument's
  own memory). Several tags narrow the list to
  the presets that have all of them. CLEAR FILTER appears as soon as anything is set; the count
  below says how many are left.
- **List.** Name, a USER plate on the user's own, the tags. One click loads; the preset in use
  has the orange bar. The up and down arrow keys step through the list.
- **The preset in use**, with SAVE (over the user's preset in use, no question asked), SAVE AS
  (a name, proposed as the next free one, and tags; a name that is already one of the user's
  presets is asked about first), EDIT (name and tags of a user preset; the sound is not touched)
  and DELETE (asked about first; the file goes to the recycle bin). For a factory preset SAVE,
  EDIT and DELETE are switched off and a line says to use SAVE AS. What the library refuses is
  shown in red in its own words.

Each preset is a file named after it, without the characters a file name cannot have. Two names
that come down to the same file name ("Bass/1" and "Bass1") get a file each, the second with a
number; a name that differs only in capitals is the same preset.

Escape, CLOSE in the band and a second click on the display close it; Escape leaves a question
first. While a name or a question is open the list and the filter are dimmed and do nothing: a
click there would load another preset over the panel that is being saved.

Choices that are easy to get wrong when changing this:

- SAVE in the title bar saves over a user preset straight away. On a factory preset, or an
  unsaved panel, it opens the browser at SAVE AS, because a name is needed.
- The keys in the title bar step through the list as filtered while the browser is open, and
  through all presets while it is closed. They go round at the ends.
- After a delete the panel keeps its sound and counts as unsaved; nothing else is loaded.
- After SAVE AS or EDIT the filter is cleared when it would hide the preset just saved.
- The panel asks the processor thirty times a second which preset is in use and whether it
  still matches it (`JunoMosPanel::showPreset`), which is how a change by the host is followed.
- `PresetBrowser` keeps copies of names and tags (`Entry`), never pointers into the library:
  those are gone after every save, edit, delete and refresh. It reads the folder again each time
  it opens.
- The buttons do not take the keyboard focus (`leaveKeyboardFocusAlone`), so the name being
  typed, or the host, keeps it. Keys nobody wanted reach `JunoMosEditor::keyPressed`, which
  hands them to the panel (`JunoMosPanel::takeKey`) and so to the open browser.
- The tags fill four rows of four chips, in the filter and in the SAVE AS form. The form has
  room under them for two lines of what went wrong; a sixteenth tag still fits, a seventeenth
  needs another arrangement.
- `ui/PresetWidgets` has the parts: `CapButton` (a key cap with a word or an arrow), `Chip` and
  `TagChips`. `Style.h` has `drawSection`, which the editor's sections and the browser share.

## Look at it

`JunoMos_snapshot` renders the panel to a PNG without a host, after carrying out the steps it is
given, in order and 150 ms apart:

| Step | What it does |
| --- | --- |
| `id=value` | Sets a parameter, in its own unit: 0 to 10 for a slider, 0 or 1 for a button, the index of the choice for a switch. |
| `--load <name>` | Loads a preset behind the editor's back, as a host restoring its state does. |
| `--click <id>` | Clicks the button with that component id. It fails when the button is not shown or is switched off. |
| `--hover <id>` | Holds the mouse over the "?" of a section, which shows its card. |
| `--play <keys>` | Holds these keys (`48,55,60`) from here on, so that the wave and the meter have something to show. Nothing is heard. |
| `--wheels <pitch>,<mod>` | Turns the pitch wheel (-1 to 1) and the modulation wheel (0 to 1) over MIDI. |
| `--list <id>` | Opens the list of a drop-down (`lfo2Target`, `lfo2Wave`, `lfo2Clock`). The picture is then of the list alone, so make it the last step. |
| `--type <text>` | Writes into the name field of SAVE AS or EDIT. |
| `--key <name>` | Presses `up`, `down`, `return` or `escape`. |
| `--ids` | Prints the preset in use and every id that can be clicked at that moment. |

The optional number after the file is the scale (2 for a closer look). `--presets <folder>`
keeps the user's presets in that folder; without it they are in a temporary folder that is
thrown away afterwards, so the tool never touches Documents\JunoMos\Presets. `--window <size>`
opens the window at that size (0.7 to 2) as if the user had left it there; without it the
window has the panel's own size. The size remembered on the computer is neither read nor
changed.

```powershell
build\plugin\Release\JunoMos_snapshot.exe renders\panel.png
build\plugin\Release\JunoMos_snapshot.exe renders\panel-changed.png 2 dcoPulse=1 chorusII=1 vcfFreq=8.2 vcaMode=1
build\plugin\Release\JunoMos_snapshot.exe renders\help-vcf.png 1 --hover help:vcf
build\plugin\Release\JunoMos_snapshot.exe renders\panel-small.png 1 --window 0.7
build\plugin\Release\JunoMos_snapshot.exe renders\browser.png 2 --click presetDisplay --click filterTag:Pad --click "preset:Warm Pad"
build\plugin\Release\JunoMos_snapshot.exe renders\save-as.png 1 --presets renders\presets --click presetSave --type "My Saw" --click formTag:Lead --key return --ids
```

The ids: `presetPrevious`, `presetDisplay`, `presetNext`, `presetSave` in the title bar;
`browserClose`, `showAll`, `showFactory`, `showUser`, `filterTag:<Tag>`, `filterClear`,
`preset:<name>` for a line of the list that is in view, `actionSave`, `actionSaveAs`,
`actionEdit`, `actionDelete`; and while a name or a question is open `presetName`,
`formTag:<Tag>`, `questionCancel`, `questionConfirm`. A tag is written as the library names it
(`Pad`, `FX`, `Motion`). The "?" marks are `help:dco`, `help:hpf`, `help:vcf`, `help:vca`,
`help:env`, `help:chorus`, `help:hold`, `help:arpeggio`, `help:lfo`, `help:bender`, `help:voice`,
`help:touch`, `help:lfo2`, `help:vcfExtras` and `help:chorusExtras`.

A preset file needs no more than a name to be listed, which makes a folder of test presets
quick to write:

```xml
<JunoMosPreset version="2" name="Tape Bass" tags="Bass,Warm"/>
```

A control or a tag the build does not know is skipped, whatever its value, so a preset of a
later build loads; a known control whose value is not a number makes the file unreadable, and
it is not listed. Two tests hold the reader to that (`plugin/tests/presets`, run by `ctest`
through the snapshot tool).

The version is 2 since the sliders follow the recorded instrument: a file that says 1, or
nothing, holds positions of the builds up to 2026-12-20. It is read as it stands and sounds
different ([against-the-instrument.md](against-the-instrument.md)).

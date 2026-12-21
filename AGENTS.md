# JunoMos

A software synthesiser inspired by the Roland JUNO-60, built from its Service Notes: six voices
(up to twelve as an extra), one DCO with sawtooth, pulse, sub oscillator and noise, a four-pole filter, one envelope. The aim
is to come close in sound and to keep the panel as simple as the original; modern extras come
later and stay off the main panel.

Stack: C++20, JUCE 9.0.6 (pinned by commit and hash, the same pin as `C:\Projects\Mos-vst`),
CMake with the Visual Studio generator, Catch2. Formats: VST3 and Standalone, plus AU on macOS
(the macOS build is untested; a friend builds it). Personal project, for a few friends (the
user's decision, 2026-12-20: "hooguit een paar vrienden, verder geen grote doelen of plannen
ermee"). The source is public at https://github.com/MosrednA/JunoMos under AGPLv3, the JUCE
licence that fits open source; the user chose to keep the name for that (2026-12-20). "Juno" is
Roland's trademark: if it ever goes further than friends it needs another name, which changes
the permanent ids below. `README.md` is the front page for whoever finds the repository.

## What the user asked for

- The filter is the core of the sound. It was designed from the circuit in the Service Notes,
  on its own, and must stay that way: do not port or imitate the filter (or other DSP) of
  Mosynth or any other synth. Build infrastructure and the family look may be borrowed.
- Keep the UI intuitive and simple, like the retro synth. New, modern features come later.

## Layout

| Path | What |
| --- | --- |
| `dsp/include/junomos`, `dsp/src` | The instrument without a plugin host. `vcf.h` filter, `dco.h` oscillator, `voice.*` one channel, `lfo.h` LFO and its delay, `lfo2.h` the second LFO (an extra), `output.h` HPF and level VCA, `chorus.*`, `engine.*` six voices, key assignment, hold and the wiring, `arpeggio.h` the arpeggiator, `decimator.*`, `patch.h` the panel and what the hands set while playing, `panel_laws.h` what the sliders do along their travel where that was measured on an instrument (`SliderLaw` in `math.h` joins the five measured places), `measure.h` scope and counter for tests. |
| `dsp/include/junomos/presets.h`, `dsp/src/presets.cpp` | Eighty of our own settings, the 56 original JUNO-60 patches (81 to 136), then twelve more of our own. New ones go at the end: the benchmark tools count on the numbers. Preserve the transcription. Straight sliders, LFO RATE and RELEASE come from the cassette. ATTACK, DECAY, LFO DELAY and switches follow the chart. |
| `dsp/tests` | Catch2 tests, many of them the service procedure's own checks. |
| `dsp/tools/render.cpp` | Offline render to WAV. `--preset N` starts from a factory preset. |
| `dsp/tools/calibrate.cpp` | Prints what the service procedure would read from the filter. |
| `tools/against_instrument.py` | Measures the model against recordings of a JUNO-60, slider by slider. The `modulation` section checks the attack curve, PWM by ENV and LFO, and filter harmonics. See [measurements and sources](docs/against-the-instrument.md). Needs numpy, scipy and soundfile. |
| `tools/chorus_fit.py` | Reads the chorus (delay over time, the delayed copy's gain per harmonic) out of a recording of one sustained note; how it was used is in `docs/chorus-and-lfo.md`. Needs numpy and scipy. |
| `tools/factory_benchmark.py`, `tools/factory_player.html`, `tools/refine_scores.py` | Local SynthMania A/B benchmark of the 56 originals. Reuse frozen [v3 scores](docs/factory-benchmark.md#frozen-scores-v3) in `renders/video/*.score`. Reselecting them or using `--transcribe` changes the benchmark. Keep media and results local. |
| `tools/cassette_benchmark.py` | [Group 1 cassette and CV experiments](docs/factory-benchmark.md#cassette-and-control-voltages) on the 47 ranked scores, from before the filter was moved (2026-12-21). The current thresholds are hypotheses. |
| `plugin` | Processor (parameters, MIDI, state, presets), the panel (`Panel.*`, laid out once at 1228 x 777) and the window that shows it larger or smaller (`Editor.*`; `WindowScale.*` remembers the size per computer); the panel's controls are in `plugin/ui`. `PanelParameters.*` is the one table that says where each parameter sits in a patch; `PresetLibrary.*` reads and writes the user's presets (`Documents/JunoMos/Presets/*.junomospreset`). |
| `plugin/tests/plugin_tests.cpp` | Catch2 tests of the shell (`junomos_plugin_tests`): preset files and automated sliders. |
| `site` | The download page for friends, https://mosredna.eu/scratch/junomos/ (unlisted, no login): `index.html` (with the tags for link previews), the icon, the brushed metal (`grain.webp`: white noise smoothed along each line; an SVG turbulence filter leaves upright bands), the install note that goes into the zip, and `build.ps1`. It looks like the panel: its colours, frames and logo come from `plugin/ui/Style.h` and `Logo.cpp`. |
| `docs/filter.md` | How the filter was read from the notes, modelled and trimmed, and what is still a guess. |
| `docs/chorus-and-lfo.md` | The same for the HPF, level VCA, chorus, LFO and bender. |
| `docs/against-the-instrument.md` | The model beside recordings of an instrument: what each slider reads on both, what was changed for it (2026-12-21), how earlier patches are moved, and what was measured and left alone. |
| `docs/factory-deepdive.md` | Why some of the 56 original patches differed from the video, and what was built for it (2026-12-21): KYBD follows the sounding pitch with RANGE in it (the notes, p. 14), the whole filter stands half an octave lower as on both filmed JUNO-60s, the filter's sliders have their dead travel, and the 56 patches hold the cassette's bytes. Also what was ruled out, the check of the scores with Blink, the second JUNO-60, the listening pages, and what the distance does not see: the LFO, which was read note by note and built (its depth sliders start at 1.24; the 56 patches take LFO RATE from the cassette), and the first milliseconds of a note (the VCA's control at ENV and at GATE), the organs' click (the filters are served in turns), and how the depth VCA bends the envelope on its way to the filter. |
| `docs/arpeggio-and-hold.md` | What the notes say about the arpeggio and HOLD, what is assumed, how they run. |
| `docs/extras.md` | What the instrument does not have: LFO 2, up to twelve VOICES, MONO, UNISON, LEGATO, PORTAMENTO, velocity and aftertouch, and the numbers chosen for them. |
| `docs/panel.md` | The panel: arrangement, how it is built, how to take a snapshot of it. |
| `docs/ideas.md` | Ideas for a later version (the user's and suggested ones), and what players ask for and complain about online; the research report behind it is in `reports/`. Nothing in it is decided. |
| `Juno-60_service_notes.pdf` | The scan. Not in git. Read it with `pdfcraft-cli render <pdf> --page N --dpi 300 --out x.png`; it has no text layer. PDF page 3 is printed page 9 (CPU board), 5 is the chorus board, 8-9 the circuit descriptions, 16-19 the adjustment procedure, 21 the block diagram, 23 and 25 the panel boards. |

## Build, verify, run

DSP only, seconds:

```powershell
cmake -S . -B build-dsp -A x64 -DJUNOMOS_BUILD_PLUGIN=OFF -DFETCHCONTENT_SOURCE_DIR_CATCH2=C:/Projects/Mos-vst/build/_deps/catch2-src
cmake --build build-dsp --config Release -- -m '-v:m'
build-dsp\dsp\Release\junomos_dsp_tests.exe
```

The tests take a minute; `--shard-count 6 --shard-index 0` to `5`, side by side, about 40 s.

Everything, a few minutes the first time:

```powershell
cmake -S . -B build -A x64 -DPLUGINVAL_EXECUTABLE=C:/Projects/Mos-vst/tools/pluginval/pluginval.exe -DFETCHCONTENT_SOURCE_DIR_JUCE=C:/Projects/Mos-vst/build/_deps/juce-src -DFETCHCONTENT_SOURCE_DIR_CATCH2=C:/Projects/Mos-vst/build/_deps/catch2-src
cmake --build build --config Release -- -m '-v:m'
ctest --test-dir build -C Release --output-on-failure
```

The plugin is in `build\plugin\JunoMos_artefacts\Release\`. Install for the current user (REAPER
scans this folder; close the host first, it locks the file):

```powershell
Copy-Item -Recurse -Force build\plugin\JunoMos_artefacts\Release\VST3\JunoMos.vst3 "$env:LOCALAPPDATA\Programs\Common\VST3\"
```

Listen by measurement: render, then use the MosListen MCP (`spectrogram`, `harmonics`, `compare`).

```powershell
build-dsp\dsp\Release\junomos_render.exe --out renders\sweep.wav --notes 48 --seconds 8 --hold 7.5 --set res=7 --set env=0 --sweep freq:1:9
```

An arpeggio on a song's clock: `--tempo 120 --set arp=1 --set arpclock=4` (the names for
`--set` are listed when one is wrong). `--bend -1` to `1` holds the bender lever.

After a change to a slider's law, a level or the tone, measure against the instrument again
(the recordings are not in git; `docs/against-the-instrument.md` says where they come from)
and keep that page's tables true:

```powershell
python tools/against_instrument.py renders/ref/juno60-recordings
```

The download page is not updated by a build. After a change friends should get, build both
trees, then put the page together (panel snapshot, six demos rendered by the engine, the zip)
and publish it with the `mos-scratch` skill's script:

```powershell
pwsh -NoProfile -File site\build.ps1
node C:/Projects/MosDeploy/scripts/scratch-publish.mjs update junomos C:/Projects/JunoMos/build/site
```

Preview it first with the `download-page` entry of `.claude/launch.json` (port 8765).

After touching the filter or the levels around it, run `junomos_calibrate.exe` and keep the
table in `docs/filter.md` true.

Look at the panel without a host (scale and `id=value` pairs are optional; `--play 48,55,60`
gives the wave and the meter something to show):

```powershell
build\plugin\Release\JunoMos_snapshot.exe renders\panel.png 2 dcoPulse=1 chorusII=1
```

The user asked for a second opinion on the engine now and then: ask Codex for a read-only
review with the `agent-messaging` skill (thread "JunoMos engine review"), say what changed, and
check each finding against the code before acting on it. When reviewers disagree about the
schematic, enlarge the spot from the scan and read it yourself (it happened with the mixer:
Codex was right, Gemini was not).

## Rules

- **The DSP never mentions the plugin framework.** `ctest` fails if its name appears anywhere
  under `dsp/`, comments included.
- **Audio thread:** no allocation, locks, logging or file I/O in `Engine::process`.
- **Parameter ids, plugin code (`Jnmo`) and bundle id are permanent** once a build has been used
  in a DAW project. Add parameters after the existing ones; never rename or reuse an id.
- **Numbers carry their source.** A constant says which page, item or part of the notes it comes
  from, or says that it is an estimate. Algorithms name their paper or book.
- Text in the UI is English.

## Where it stands (2026-12-21)

Done: DSP core with the filter, DCO, envelope, VCA, six voices with cyclic key assignment,
oversampling; HPF, level VCA and chorus; LFO with delay, PWM modes and bender; tests; render and
calibration tools; the plugin with its panel; 148 factory presets with tags (92 of our own and the 56
patches of the instrument's own memory), user presets
and a browser for them; a "?" in every section that explains its controls on rollover; a
panel in the look the user brought as a picture (2026-12-21, `docs/panel.md`); a
window that is dragged by its corner from 0.7 to 2 times the panel's size and remembers it
(2026-12-21; tried in the standalone, not yet in a host by the user); HOLD
and the arpeggio, which can follow the host's tempo; the extras
in the bottom row, where the on-screen keyboard was until the user had it taken out (VOICE:
mono, unison, up to twelve voices, legato, portamento, drift; TOUCH: velocity and aftertouch;
LFO 2 with the song's tempo and one target from a list (2026-12-21); VCF: drive and ENV 2,
an envelope of the filter's own; CHORUS: depth and hiss). The chorus is fitted to recordings
of an instrument (rates, delays per line, level and tone of the delayed copy, hiss) and its
delay lines clip when driven hard. The sliders' courses follow recordings of the same
instrument since 2026-12-21 (envelope times and attack shape, LFO rate and delay, the LFO's depth on pitch and
cutoff, VCA LEVEL, FREQ, RES, PWM, DCO BEND, the HPF's corners, the noise's colour, the top and
the low end); the factory presets
were rewritten for it, and what friends saved before is not converted (see the gotcha below).
The first 64 factory presets were given the extras where they fit and sixteen were added that
are built on them (2026-12-21, `docs/extras.md`); the tags Mono, Unison and Velocity find
them. Later that day our presets were brought to one loudness, twenty more got DRIFT and
twelve were added on LFO 2 and ENV 2 (`docs/extras.md`, "In the factory presets"); the user
has yet to judge the DRIFT by ear in `renders/video/drift/index.html`. The 56 patches of the instrument's memory were added the same day; recordings of them
(synthmania.com) are what the LFO's depth sliders were checked against. The user has
started comparing the originals in the local player. See the [factory sound handover](docs/factory-handover.md)
for the attack correction and the first listening pages. From that comparison the filter was
moved (2026-12-21, `docs/factory-deepdive.md`; the user: "Kern plus bytes"): KYBD follows
RANGE, the panel's FREQ stands 0.55 octave lower, the 56 originals hold
the cassette's bytes for their straight sliders, and our own eighty were moved to sound as
before. The user then heard 74 wobble too much ("Meet en bouw LFO"): the LFO's depth
sliders now start at 1.24 and run straight to the middle, and the 56 originals have LFO RATE
from the cassette's byte (the deep dive's "The LFO: measured further and built"). They
then missed the pluck of Organ 2: the VCA followed the envelope through a capacitor that
the schematic has for GATE only; ENV now reaches the VCA as it is and GATE opens in
0.84 ms (the deep dive's "The first milliseconds"). Then the envelope was bent on
its way to the filter as its depth VCA does it ("Bouw afvlakking"), VCF ENV became one
straight line from 1.24, and our own presets had their ENV moved for it.
The user still misses body on low Organ 2 notes and Space Harp. The
[body study](docs/factory-deepdive.md#body-and-articulation) found missing bass notes
and excess held keys in the benchmark. The [four stages](docs/factory-deepdive.md#four-stages)
froze v3 scores, added switched mixer loading and separate DECAY and RELEASE curves,
and moved RELEASE to estimated cassette times. The filter trims stayed unchanged.
Compare B/C/D on the same performance in `renders/video/evolution/index.html`.
The [free-running DCO](docs/factory-deepdive.md#free-running-dco) now keeps
counting in silence after a channel's first note (variant D).
The [waveform study](docs/factory-deepdive.md#waveform-converter) found a
positive bias in the six PWM trims, which now sit within 0.3 % of a square (the
user picked this trial, C). In `renders/video/waveform/index.html` C plays the
current engine; its timing and saw level trials (D) were not built.
From [what is still missing](docs/factory-deepdive.md#what-is-still-missing) the user picked
two, now built: the chorus lines sample at their own clock (the copy duller as it lags
further) and every channel's filter and VCA have fixed chip offsets of about 2 mV (even
harmonics). Six voices that differ more is a trial only. The attack was
checked and does not lack punch. Notes now end as on the instrument: with the VCA at ENV it is
shut under 0.019 of the envelope (`levels::vcaOpens`), so tails stop instead of fading on.
The haze between the partials
of the video is its audio coding, not the instrument.
The organs' clicks came partly from the processor serving the six filters in turns, so that a
filter stands still and then jumps; that is built (the deep dive's "The filter is served in
turns"). Open from their listening: Organ 3's click is still too bright, Organ 2's brighter held tone, and
whether our panel's RATE law should follow the cassette's line.

The initial setup of the sound is done (the user, 2026-12-21: "ik denk dat ik nu ok ben met de
sound, het is een juno6 inspired synth met eigen karakter"). It may still be tuned ("misschien
gaan we nog wel aan de klanken enzo sleutelen"), by ear and by what the user likes; coming
closer to the recordings is no longer the goal in itself. The open points above, in the deep
dive and at the end of `docs/against-the-instrument.md` are there to pick from.

Next, nothing decided: tuning sounds and presets by ear with the user, or extras from
`docs/ideas.md` once they pick.
No delay or reverb: the user has other plugins for those.

## Gotchas

- Self-oscillation grows out of noise over a few hundred cycles, so at a low cutoff it takes
  seconds. Tests and tools must wait in cycles, not seconds. In the engine the filters keep
  running between notes once resonance is near self-oscillation (`keepFiltersRunning`).
- A4 in the 4' range (880 Hz) falls between two divisors and is 0.4 cents flat. That is the
  divide-down oscillator, not a bug.
- Measure a sine's level by RMS, not by its largest sample: at 18 kHz and 48 kHz the samples
  never land on the peak.
- Files here have LF line endings. A PowerShell `.Replace()` with `` `r`n `` in the pattern
  silently matches nothing; use the Edit tool for multi-line edits.
- The engine renders in pieces of 8 host samples on a fixed grid, whatever the host's block
  size; a key or a parameter change takes effect at the next piece (0.17 ms at 48 kHz). The
  output is bit-identical for every block size, and a test holds it to that.
- A dormant voice skips the waveform and filter work. Once assigned, it advances its
  DCO and SUB with the same pitch steps, glide and drift as an audible voice.
  Stopping the counter made the phase of a later note depend on RELEASE. Keep
  the filter reset and the coupling estimate on waking to avoid a thump.
  Compare `renders/video/dco/step.html#36` and `renders/video/dco/index.html#15`.
- A filter with chip offsets does not rest at zero. Wake a channel with `Vcf::settle`, not
  `reset`, or its first note thumps; woken by RES alone it starts from rest without
  resonance, and that step is what starts the whistle (78 Synthesizer Drum).
- Newton on the filter needs its step control. Compare against `Vcf::solveByBisection` when
  changing the solver; plain Newton lost the note with FREQ and RES both at 10.
- KYBD follows the sounding pitch: with KYBD up, RANGE moves the filter with the oscillator
  (16' an octave lower at 10). That is the notes (p. 14), not a bug. A patch moved to another
  RANGE needs its FREQ moved by KYBD/10 of 1/1.6 unit to keep its brightness.
- The service checks speak of test programs, which are in ROM: program 84's FREQ 3 is
  `vcf_panel::referenceSlider` (3.34) on the panel, and the panel's own 3 is 169 Hz. The
  filter's three sliders do nothing beyond 0.54 and 9.46 (`panel_laws::memory`), and VCF ENV
  does nothing under 1.24 (`panel_laws::depthStart`, the LFO's depths too). The envelope
  itself is bent before the cutoff (`vcf_panel::bentEnvelope`): SUSTAIN 5 holds the filter
  at 0.64 of its opening, not at half. That is the depth VCA, not a bug.
- With the VCA at ENV nothing rounds the envelope off: ATTACK 0 is up in a millisecond
  and clicks on a low note, as on the instrument. Only GATE has the capacitor (0.84 ms to
  open, 2.64 ms to close). The model had it on both until 2026-12-21, which is what made
  the originals less plucky than the recordings; do not put it back to soften a preset.
- The cutoff is a staircase: each channel's filter gets a new value every 1.25 ms, first 0.3 ms
  after a key (`filter_turns` in `voice.h`). That is the processor's multiplexer, not a bug; do
  not smooth it. Anything new that moves the cutoff goes into `Voice::cutoffPlace`.
- An envelope under 0.019 is silence at ENV: a low SUSTAIN holds less than its number says (1
  holds 0.083), and at ATTACK 10 the sound starts 40 ms after the key. Measured on six takes.
- VCA LEVEL never closes (0.18 at 0) and goes 5.9 dB above LEVEL 7 at 10, where a large chord
  is over full scale: that is the instrument as measured, not a bug.
- A slider's position is saved in presets and sessions, so changing a slider's law changes
  every saved sound. Rewrite the factory presets and the defaults in `patch.h` for it and
  render all of them before and after to compare. Friends' saved presets and sessions need
  not be kept the same while this is a beta (the user, 2026-12-21: "Omrekenen hoeft niet, we
  zitten nog diep in de beta"), so do not write a converter for it. There was one for a day
  (`earlier_laws.*`, commit `9a4eafd`); the user had it taken out. Our own presets may change
  with a law as well when that comes out better; never keep them the same by an exception or
  a fallback in the code (the user, 2026-12-21: "ik wil niet dat we uitzonderingen of
  fallbacks ofzo bouwen dat de code complexer maakt"). One law for each slider; presets are
  only numbers.
- The 56 patches tagged JUNO-60 are the instrument's memory: the factory cassette's bytes
  for the straight sliders, LFO RATE where our panel gives the rate the cassette's byte
  gives on the instrument (about a unit above the chart), RELEASE from the cassette's
  estimated time, the patch chart for ATTACK and DECAY,
  the LFO's DELAY and the switches (`docs/against-the-instrument.md` says where from). A value such as 4.84 is a
  byte, not a taste; do not round it. They are quieter than our own presets
  and use no extras; that is the point of them. Some play the filter alone (72, 74, 78): a
  test or render must let the filters ring for half a second before the first key.
- Our presets' VCA LEVEL comes from measured loudness (`docs/extras.md`, "Level"). Most MONO
  and UNISON ones stand at 10: one voice never adds up to a chord. Switched to POLY by a
  player they are hotter than the rest. A preset tagged
  Mono, Unison or Velocity must be that (`preset_tests.cpp`).
- The LFO's depth sliders (DCO and VCF) do nothing under 1.24 and little in their lower
  half, as on the instrument: vibrato sits at 1.5 to 2, and 5 is already a semitone each way.
- LFO RATE at 0 is a cycle in half a minute, as on the instrument. A test or render that wants
  a slow LFO it can see needs about 1.7 (0.3 Hz).
- PWM by the LFO is fed from before the LFO's delay, so it moves during the delay and with
  TRIG MODE at MAN. That is the schematic, not a bug.
- CHORUS with I and II both in is a fast, shallow wobble (9.6 Hz, about 21 cents, nearly
  mono), not the wide slow sweep of I or II. That is the schematic, not a bug; the user heard
  it on Warm Pad, saw the measurement and chose to keep it (2026-12-20).
- JUCE hands over only the last value a host automates in each block, so the processor draws a
  straight line from the value before (`JunoMosProcessor::readTravel`, set again every 32
  samples). A slider that moves more than 1 in one block is taken for a step and jumps.
  The engine itself stays the same for every block size.
- The host sees one program. Presets are the plugin's own, loaded on the message thread; a
  host program change can arrive on the audio thread, which is why they are not programs.
- A new parameter of the sound needs a line in `createLayout` and one in `PanelParameters.cpp`,
  or it is not read, saved in presets or compared. HOLD and the arpeggio are left out of that
  table on purpose: they are for playing, and a preset must not change them
  (`JunoMosProcessor::readPerformance`). VOICES is one of these too.
- `Engine::voiceCount` is the instrument's six, which UNISON plays; `Engine::maxVoices` is
  what POLY can be given. A loop over all channels runs to `maxVoices`.
- LFO 2 has a depth for every target, all but one at 0 (`Engine::lfo2Depth`). A new target needs
  its place at the end of `Lfo2Target`, of the choices in `createLayout` and of the list in
  `Panel.cpp`, and `lfo2TargetCount`. The first four choices of `arpMode` are fixed the same way.
- The engine only knows the song through `Engine::setSongClock`, called before every block with
  the position of the block's first sample. Without that call the arpeggio's CLOCK positions
  run at 120.
- Every extra at rest must leave the output sample for sample as it was (`extras_tests.cpp`):
  the voice stays on the key's own divisor and PORTAMENTO and DETUNE only multiply the pitch
  from there. Keep that when adding the next extra.
- `Engine::noteOn` takes the velocity, 0 to 1. The arpeggio's notes play as hard as the last
  key struck. The modulation wheel is vibrato (`Engine::setModWheel`), no longer LFO TRIG.
- `Engine::process` needs two different buffers; the plugin mixes them for a mono output.
- In the panel, add a fader to the editor before giving it bounds, or its cap drifts off the
  printed scale.
- The window scales the panel with a transform on a child (`JunoMosEditor`, `docs/panel.md`):
  place and draw everything in `Panel.cpp` in the panel's own pixels, and do not set the
  editor's own transform, which is the host's for a dense screen. A tool or test that opens
  the editor must point `JunoMosProcessor::windowScale` at a file of its own first, as the
  snapshot tool does, or it reads and writes the user's size.
- On the panel light means on or at work: a new control that can be idle uses `setResting`, and a
  section's colour is an `Accent` (`plugin/ui/Style.h`), never a colour of its own. A JUCE path is
  `isEmpty()` until it has a line, also after `startNewSubPath`.
- Each section's "?" explains its controls from `plugin/ui/Help.cpp`. A new control, or a
  changed range or law, needs its line there changed too (`docs/panel.md`).

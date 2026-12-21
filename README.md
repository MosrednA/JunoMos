# JunoMos

A polyphonic software synthesiser modelled on the circuits of a 1982 polysynth, the Roland
JUNO-60, as read from its service notes: the divide-down oscillator, the four-pole filter, the
chorus. VST3, AU (macOS) and Standalone.

![The JunoMos panel: sliders for the oscillator, high-pass filter, filter, amplifier, envelope and chorus in the top row; hold, arpeggio, LFO and bender below; the extras in the bottom row.](docs/images/panel.png)

A hobby project, shared with friends, and not finished: levels and presets will still change.
JunoMos is not affiliated with or endorsed by Roland. JUNO-60 is a trademark of Roland
Corporation.

## What is on the panel

The panel stays as simple as the original's. Everything on it works the way the service notes
describe; where the notes are silent, the docs say what was assumed, and the sliders' courses
were measured on recordings of an instrument
([docs/against-the-instrument.md](docs/against-the-instrument.md)).

- **DCO**: one oscillator per voice, with sawtooth, pulse (PWM by LFO, by hand or by the
  envelope), sub oscillator and noise, in three ranges.
- **HPF** in four steps, and the **VCF**: the four-pole filter with resonance up to
  self-oscillation, envelope (either polarity), LFO and keyboard tracking. It was modelled from
  the circuit, not borrowed from another synth ([docs/filter.md](docs/filter.md)).
- **VCA** by envelope or gate, one **ADSR** envelope, and **chorus** I, II and both.
- **LFO** with delay and auto or manual trigger, and a **bender** for pitch and filter.
- **The small faults of the real one**: the six voices differ slightly, each filter and
  amplifier chip is a little off centre, the six filters are updated in turns, so that a filter
  moves in small steps, the chorus's copy gets duller as it lags further, and a note falls
  silent at the end instead of fading on for ever. The last two were measured on recordings of
  an instrument. The filter's steps were found on such recordings, but how long a round takes
  is an estimate, and so, partly, is how far the voices and chips differ
  ([docs/factory-deepdive.md](docs/factory-deepdive.md)).
- **HOLD**, by button or sustain pedal, and an **arpeggio** (up, down, up and down or random, one
  to three octaves) at its own rate or on the song's tempo, with a gate length.
- Extras the original did not have, kept to their own row: **mono, unison** with detune,
  **legato and portamento**, up to **twelve voices**, **velocity and aftertouch**, a **second LFO**
  that follows the song's tempo and moves the cutoff, resonance, pitch, pulse width, volume, pan
  or the first LFO's speed, a second envelope for the filter,
  **drive** into the filter, **drift** between the voices, and the chorus's **depth** and
  **hiss** (all doing nothing until you turn them up), and vibrato on the modulation wheel, which the
  panel shows as it turns
  ([docs/extras.md](docs/extras.md)).
- **Ninety-two factory presets** of our own with tags, and your own presets: save, rename, delete, filter by
  tag. They are stored in `Documents/JunoMos/Presets`. Many use the extras (mono basses and
  leads, keys that answer to velocity, pads and basses that move with the song's tempo); the tags Mono, Unison and Velocity find those.
- **The 56 patches of the JUNO-60's own memory**, set as its factory cassette and its patch
  chart set them, under the tag JUNO-60
  ([where they come from](docs/against-the-instrument.md)).
- A **"?" in every section** of the panel says what each control does when the mouse is over it.
- The window is **resized by its corner**, from 0.7 to 2 times, and remembers the size.

## Build

You need CMake 3.24 or newer and a C++20 compiler. JUCE 9.0.6 and Catch2 are downloaded by
CMake on the first configure, pinned by commit and checksum, so the first build takes a few
minutes.

### macOS

Xcode (or its Command Line Tools) and CMake, for example from Homebrew (`brew install cmake`).

```sh
cmake -S . -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The plugins end up in `build/plugin/JunoMos_artefacts/Release/` (`VST3/JunoMos.vst3`,
`AU/JunoMos.component`, `Standalone/JunoMos.app`). Install them for the current user:

```sh
cp -R build/plugin/JunoMos_artefacts/Release/VST3/JunoMos.vst3 ~/Library/Audio/Plug-Ins/VST3/
cp -R build/plugin/JunoMos_artefacts/Release/AU/JunoMos.component ~/Library/Audio/Plug-Ins/Components/
auval -v aumu Jnmo MsrA
```

`auval` checks the AU the way Logic does; if Logic does not list it, run that and see what it
says. Leave out `CMAKE_OSX_ARCHITECTURES` for a build for your own Mac only; with both
architectures it runs on Apple Silicon and Intel.

The builds are not signed. A build you made yourself loads as it is. To give one to someone
else, sign it ad hoc first, and have them remove the quarantine flag after unzipping:

```sh
codesign --force --deep --sign - JunoMos.vst3 JunoMos.component
xattr -dr com.apple.quarantine JunoMos.vst3 JunoMos.component   # on their Mac
```

The macOS build has not been tried yet. If something fails, an issue or a message with the
error is very welcome.

### Windows

Visual Studio 2022 with the C++ workload, and CMake.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
Copy-Item -Recurse -Force build\plugin\JunoMos_artefacts\Release\VST3\JunoMos.vst3 "$env:LOCALAPPDATA\Programs\Common\VST3\"
```

### The sound engine alone

The engine has no plugin framework in it and builds in seconds, with its tests and two tools:
an offline render to WAV and a print-out of what the service procedure would measure.

```sh
cmake -S . -B build-dsp -DJUNOMOS_BUILD_PLUGIN=OFF
cmake --build build-dsp --config Release
build-dsp/dsp/Release/junomos_render --out sweep.wav --notes 48 --seconds 8 --hold 7.5 --set res=7 --set env=0 --sweep freq:1:9
```

With a single-config generator such as Ninja or Unix Makefiles the tools are in
`build-dsp/dsp/` without `Release/`.

The [factory patch benchmark](docs/factory-benchmark.md) replays estimated keyboard parts
from a filmed JUNO-60 demonstration through all 56 original patches. It builds a local
A/B player with a piano roll, MIDI files and measurements. What it led to, and what was tried
and left out, is in the [study of the original patches](docs/factory-deepdive.md).

## How it is made

| Path | What |
| --- | --- |
| `dsp/` | The instrument without a plugin host: filter, oscillator, voices, envelope, LFO, chorus, arpeggio, presets. Tests in `dsp/tests`, many of them the service procedure's own checks. |
| `plugin/` | The plugin: parameters, MIDI, state, presets, and the panel (`plugin/ui`). |
| `docs/` | How each part was read from the service notes and modelled, and what is still a guess: [filter](docs/filter.md), [chorus and LFO](docs/chorus-and-lfo.md), [measured against an instrument](docs/against-the-instrument.md), [the original patches](docs/factory-deepdive.md), [arpeggio and hold](docs/arpeggio-and-hold.md), [extras](docs/extras.md), [panel](docs/panel.md), [ideas for later](docs/ideas.md). |
| `site/` | The download page for friends. |

Every constant in the engine names the page or part of the service notes it comes from, or the
recording it was measured on, or says that it is an estimate. The scan of the service notes
itself is not in this repository.

[AGENTS.md](AGENTS.md) has the working notes: how to verify a change, the rules the code keeps,
and the gotchas.

## Licence

GNU Affero General Public License v3.0, see [LICENSE](LICENSE). JUCE is used under its AGPLv3
option. The panel's typeface in `plugin/fonts` is Lexend, under the SIL Open Font License.

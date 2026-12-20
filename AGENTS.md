# JunoMos

A software synthesiser inspired by the Roland JUNO-60, built from its Service Notes: six voices,
one DCO with sawtooth, pulse, sub oscillator and noise, a four-pole filter, one envelope. The aim
is to come close in sound and to keep the panel as simple as the original; modern extras come
later and stay off the main panel.

Stack: C++20, JUCE 9.0.6 (pinned by commit and hash, the same pin as `C:\Projects\Mos-vst`),
CMake with the Visual Studio generator, Catch2. Formats: VST3 and Standalone. Personal project;
"Juno" is Roland's trademark, so it needs another name before it is ever shared.

## What the user asked for

- The filter is the core of the sound. It was designed from the circuit in the Service Notes,
  on its own, and must stay that way: do not port or imitate the filter (or other DSP) of
  Mosynth or any other synth. Build infrastructure and the family look may be borrowed.
- Keep the UI intuitive and simple, like the retro synth. New, modern features come later.

## Layout

| Path | What |
| --- | --- |
| `dsp/include/junomos`, `dsp/src` | The instrument without a plugin host. `vcf.h` filter, `dco.h` oscillator, `voice.*` one channel, `engine.*` six voices and key assignment, `decimator.*`, `patch.h` the panel, `measure.h` scope and counter for tests. |
| `dsp/tests` | Catch2 tests, many of them the service procedure's own checks. |
| `dsp/tools/render.cpp` | Offline render to WAV. |
| `dsp/tools/calibrate.cpp` | Prints what the service procedure would read from the filter. |
| `plugin` | Processor and a temporary editor (generic parameter list plus keyboard). |
| `docs/filter.md` | How the filter was read from the notes, modelled and trimmed, and what is still a guess. |
| `Juno-60_service_notes.pdf` | The scan. Not in git. Read it with `pdfcraft-cli render <pdf> --page N --dpi 300 --out x.png`; it has no text layer. PDF page 3 is printed page 9 (CPU board), 5 is the chorus board, 8-9 the circuit descriptions, 16-19 the adjustment procedure, 21 the block diagram, 23 and 25 the panel boards. |

## Build, verify, run

DSP only, seconds:

```powershell
cmake -S . -B build-dsp -A x64 -DJUNOMOS_BUILD_PLUGIN=OFF -DFETCHCONTENT_SOURCE_DIR_CATCH2=C:/Projects/Mos-vst/build/_deps/catch2-src
cmake --build build-dsp --config Release -- -m '-v:m'
build-dsp\dsp\Release\junomos_dsp_tests.exe
```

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

After touching the filter or the levels around it, run `junomos_calibrate.exe` and keep the
table in `docs/filter.md` true.

## Rules

- **The DSP never mentions the plugin framework.** `ctest` fails if its name appears anywhere
  under `dsp/`, comments included.
- **Audio thread:** no allocation, locks, logging or file I/O in `Engine::process`.
- **Parameter ids, plugin code (`Jnmo`) and bundle id are permanent** once a build has been used
  in a DAW project. Add parameters after the existing ones; never rename or reuse an id.
- **Numbers carry their source.** A constant says which page, item or part of the notes it comes
  from, or says that it is an estimate. Algorithms name their paper or book.
- Text in the UI is English.

## Where it stands (2026-12-20)

Done: DSP core with the filter, DCO, envelope, VCA, six voices with cyclic key assignment,
oversampling; tests; render and calibration tools; a playable plugin with a temporary editor.

Next, in order: HPF, the level VCA and the BBD chorus (chorus board, PDF page 5); LFO with delay,
bender and PWM modes (panel boards, PDF pages 23 and 25); the real panel; presets, arpeggiator
and hold; then modern extras.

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
- The engine renders in pieces of at most 8 host samples. Block sizes that are multiples of 8
  give bit-identical output; others differ in the last bits.
- VCA LEVEL uses a placeholder law (7 is unity) until the level VCA on the chorus board is
  modelled.

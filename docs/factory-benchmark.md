# Factory patches by ear and by measurement

[Short handover for Claude](factory-handover.md) · [Listening pages](#listening-and-exports)
· [Cassette results](#controlled-trials)

[The SynthMania demonstration](https://www.youtube.com/watch?v=-hpDNlpjxZ8) plays all 56
JUNO-60 memory patches. They correspond to JunoMos presets 81–136. The first 80 JunoMos
sounds have no counterpart in the film. The description contains just the title. Four
changes missing from the chapter list (15, 16, 17, 43) were identified by their on-screen
labels. The cuts use audio gaps and picture transitions, including lead-in and tails.

## Run locally on Windows

Build the [DSP tools](../AGENTS.md#build-verify-run) in Release. Use Python 3.11 or newer
with numpy, scipy, soundfile and mido. For this checkout mido is in `build/bench`.

```powershell
$env:PYTHONPATH = "build/bench"
$env:OPENBLAS_NUM_THREADS = "1"
python tools/factory_benchmark.py
Start-Process renders/video/index.html
```

For a first run, supply the matching 48 kHz stereo reference and add `--transcribe`
to the Python command. This replaces all local scores. The reference used here was
the Opus stream (251) from the video. With a local copy and FFmpeg, prepare it once:

```powershell
ffmpeg -i renders/video/source.mkv -vn -c:a copy renders/video/source.opus
ffmpeg -xerror -i renders/video/source.opus -c:a pcm_f32le renders/video/clean.wav
```

The measured WAV has 37,768,968 stereo frames. The original MKV, separate Opus,
description and metadata stay under the ignored `renders/video/` along with all outputs.
Do not publish the source media with the plugin.

Keep the same 56 `.score` files when comparing engine builds. The recognition step uses
the model itself, so running it again would change the performance being measured.
Each line is onset in seconds, release in seconds, MIDI key. `junomos_render --score file`
replaces the fixed chord and uses the existing 32-sample render grid. The benchmark
adds 500 ms of pre-roll for resonant filters and trims it before comparison. The raw
`*.render.wav` retains that pre-roll. Archive the CSVs before running again.

The second version of the 56 scores kept the same keys and releases, with a
held note split where the key was struck again (317 strikes in 37 clips, each one heard by
Blink and confirmed by a rise of 6 dB or more in the recording;
[how](factory-deepdive.md#the-scores)). The first version and its results are in
`renders/video/scores-v1/`. Every figure further down this page was measured with the
first version. With the second, the 47 ranked clips have median distance 0.0947 (was
0.0954), median frame cosine 0.912 (was 0.902) and median envelope correlation 0.820
(was 0.810), so compare a trial only against a baseline run on the same scores.

### Frozen scores v3

The active scores are now v3. The second version is archived in `renders/video/scores-v2/`.
To reproduce the selection locally, use the renderer from `6b27454` and the saved v2,
`blink/` (corrected for RANGE) and `reviewed/15.score` inputs. Run
`python -B tools/refine_scores.py` once. It writes the candidates' measurements to
`scores-v3/selection.csv` and the chosen scores to `scores-v3/`. Review those before
copying the 56 score files into `renders/video/`. The usual benchmark command above
uses the active scores without reselecting them. A fresh `--transcribe` alone cannot
reconstruct these local inputs.

For each pitched clip, match keys and onsets within 80 ms one-to-one, allowing a common
octave correction either way. Compare v2, corrected Blink, v2 with timing transferred
only for matching notes, and the reviewed bass part where available. Reject overlapping
copies of a key or more than six keys down. Maximise frame cosine plus envelope
correlation minus spectral distance, allowing a loss of at most 0.005 on either
similarity measure and 0.01 on distance relative to v2. These tolerances are estimates.
The [four stages](factory-deepdive.md#four-stages) separate that selection gain from DSP.

The player and `metrics.csv` also give the RMS error between stereo level traces in
10 ms frames. Each trace is divided by its whole-clip RMS. Attack covers the first
50 ms after any key starts, held covers the remaining time with keys down, and tail
covers the rest after the first onset, including gaps. A missing phase stays blank.
These are ensemble levels, so a held bass can contribute to another note's attack.

## Listening and exports

The players open directly from disk under `renders/video/`, or over the
`listening-pages` entry of `.claude/launch.json` (port 8766), which serves that folder. The pages,
recordings, scores and study helpers are local and excluded from Git.
The letters depend on the page. A plays the recorded instrument except in the
RELEASE step test, where all four tracks are model renders.

| Page | What to compare |
| --- | --- |
| `index.html` | All 56 patches. B plays the latest factory benchmark render. Only the first 47 enter the ranking. |
| `waveform/index.html` | [Waveform converter](factory-deepdive.md#waveform-converter) on all 56. B is the free-running DCO. C, the current engine, centres and tightens the PWM trims. D adds pulse timing and 3% more saw level. Try 33, 47, 53, 15 and 64. `changes.csv` covers the player and `trials.csv` the full experiment. |
| `now/index.html` | The latest step on all 56: the engine before (B) and after (C) [the ends of the notes](factory-deepdive.md#what-is-still-missing). Try 72, 78, 38, 35 and 23. |
| `click/index.html` | All 56: the engine before (B) and since [the filter is served in turns](factory-deepdive.md#the-filter-is-served-in-turns) (C). Try 14, 15, 16, 55 and 72. |
| `analog/index.html` | [What is still missing](factory-deepdive.md#what-is-still-missing) on all 56. B is the engine before, C the current engine with the sampling clock of the chorus lines and chip offsets. D is a trial with channels that differ as well. Try 73, 78, 58, 12 and 64. |
| `dco/index.html` | [Free-running DCO](factory-deepdive.md#free-running-dco) on all 56. B is the mixer and envelope build. C runs from boot and D after each voice's first key. `phase.csv` includes the six additional starts. |
| `dco/step.html` | All 56, model only. A/B change RELEASE by one panel step with the old paused counters, C/D with the adopted free-running counters after first key. Try 36 at 6.38 s. |
| `evolution/index.html` | All 56 patches with the same v3 performance. B is `6b27454`, C adds the switched mixer and D adds the new envelope times. Try 15, 64, 22 and 16. `changes.csv` contains all three sets of readings. |
| `cassette/index.html` | Eight patches. B is the current baseline at render time. C tests shared panel curves. D uses six cassette values. E uses only cassette FREQ. The CSV also includes a PWM-only trial. |
| `engine/index.html` | Thirteen clips. For dry attacks B is the previous engine and C the corrected attack. For filter clips B is the corrected engine and C the rejected global FREQ/PWM change. The page's `index.html` was overwritten by mistake on 2026-12-21; its clips and `results.js` were rebuilt with `compare_engine.py` and that morning's renderer (`engine/README.txt`). |
| `trials/index.html` | Historical four-patch comparison. B predates the attack correction. C uses individual render overrides. |
| `laws/index.html` | All 56 patches. B is the latest benchmark render. C keeps the chart and plays FREQ with the slider's dead travel and VCF ENV with a threshold ([why](factory-deepdive.md#the-listening-page)). Build it with `python renders/video/deepdive2/listen_laws.py` after the benchmark. |
| `core/index.html` | All 56 patches. B is the latest benchmark render. C keeps the engine and plays the filter where both filmed instruments have it: the cassette's bytes for FREQ, KYBD and VCF ENV, KYBD following RANGE, the filter 0.55 octave lower and VCF ENV with its toe ([why](factory-deepdive.md#the-core-where-the-filter-sits)). |
| `built/index.html` | All 56 patches. B is the stored benchmark render from before the filter was moved. C is the engine as built on 2026-12-21, presets included ([what](factory-deepdive.md#what-was-built)). Build it with `python renders/video/deepdive2/listen_engine.py`; where a vibrato could be measured it is written under the numbers. |
| `bend/index.html` | All 56 patches. B is the engine before the envelope was bent on its way to the filter, C the engine with it and with VCF ENV as one straight line ([why](factory-deepdive.md#the-organs-click-and-how-the-envelope-reaches-the-filter)). Built with `python renders/video/deepdive2/listen_env.py`; B is `renders/before-env/junomos_render_before.exe`. |
| `body/index.html` | [Body and articulation](factory-deepdive.md#body-and-articulation). Seven patches. B plays the frozen score, C a different estimate of the performance, D the same notes as C with temporary panel changes. Start with 15 and 64. Local scripts and results in `renders/body/`. |

Start with `cassette/index.html#47` and switch B/D during a held note.
Compare B/E on 51 and 16 to hear the trade-off. Use B/C to judge a shared
change that preserves the chart. The player matches levels for audition.
The measurements use the original render levels.

Open `renders/video/index.html` in a browser. Space plays and pauses. A selects the video
audio and B the model. Click the roll or a chord to seek. Each listening pair has equal
whole-clip stereo RMS and shared peak headroom. The player decodes the selected pair
from a local `*.pair.js` containing the two WAVs. Web Audio starts both buffers on the
same clock. Switching crossfades over 12 ms. Only explicit seeks change position during
playback. Measurements use the unscaled samples.

- `metrics.csv` has the patch mapping, video boundaries and measurements.
- `notes.csv` and `chords.csv` give absolute video onset and local on/off times in seconds.
  MIDI 60 is middle C. The MIDI exports use 1 ms ticks at a fixed 120 BPM to preserve
  time. The tempo and velocity are placeholders.
- `*.A.wav` and `*.B.wav` are the listening files. Use the unscaled reference and render
  for level checks. Video recording gain is unknown.

### Refresh the cassette player in this checkout

Save any results you want to keep first. After rebuilding the DSP renderer,
rerun the [factory benchmark](#run-locally-on-windows) with frozen scores.
Then run the following from the repository root with `renders/video/cassette.wav`
present. The last two commands use local helpers and the earlier trial page.

```powershell
python tools/cassette_benchmark.py
Push-Location renders/video
try {
    python -B -c "import sys, runpy; sys.path.insert(0, '../../tools'); runpy.run_path('listen_cassette.py')"
    node test_cassette.cjs
} finally {
    Pop-Location
}
```

The Python helper packages the A–E WAVs and browser buffers. It checks B
against the main benchmark. Both renders must come from the same build.
The local Edge test uses Playwright from the neighbouring ProceduralMos
checkout. It checks playback, seeking and switching across all eight patches
and checks the narrow layout. It runs muted. The two older study pages
stay frozen.

## What the estimates mean

For 45 patches the script fits a nonnegative mixture of single-key spectra from the
same preset (keys 36–96, shortened release for this step only) to stereo frames every
20 ms. The analysis uses 140 ms windows and a compressed power spectrum below 3.75 kHz.
A register and solo mask, duration limits and a six-key limit reject some spurious
harmonics. The thresholds are estimates for this take. Chorus beating, releases,
repeated notes, octave doubles and sub oscillators can still confuse the fit.

Strings 1 and 3 use manually reviewed voicings. Strings 1 starts with D3, A3, D4 and
F#4, with a low D2 entering later. A plausible reading is D, Em7/D, A/D, D, Dsus4, D.
Chord names use pitch-class matches held for at least 140 ms. Passing tones and
unrecognised combinations can leave gaps. Inversions and enharmonic spelling are
interpretations. The pitches represent keys before RANGE and SUB.

For 68 and 71–78 the script uses approximate gestures based on the picture, transient
times and relative pitch tracks. Absolute keys are especially uncertain. The noise
trigger for Surf has no identifiable chord. The last bank has no chord labels.
These nine comparisons appear separately when sorting by distance.

## Baseline

With DSP revision `e6a7d34` and the score renderer, the median spectral distance over
patches 11–67 was 0.096. Median frame cosine was 0.902 and median envelope correlation
was 0.811. The nine gesture comparisons had median distance 0.194.

| Patch | Spectral distance ↓ | Frame cosine ↑ | Envelope r ↑ | High power A / B |
| --- | ---: | ---: | ---: | ---: |
| 44 Tuba | 0.016 | 0.979 | 0.917 | 0.16% / 0.19% |
| 41 Violin | 0.019 | 0.950 | 0.876 | 18.49% / 18.68% |
| 25 Harpsichord 1 | 0.054 | 0.902 | 0.791 | 7.33% / 5.82% |
| 34 Clavichord 2 | 0.317 | 0.806 | 0.707 | 27.65% / 14.36% |
| 47 Oboe | 0.375 | 0.780 | 0.814 | 20.37% / 41.70% |
| 51 Funny Cat | 0.465 | 0.703 | 0.725 | 1.19% / 38.24% |
| 48 English Horn | 0.666 | 0.526 | 0.721 | 0.08% / 48.84% |

- Distance is the Hellinger distance (0 to 1) between normalized stereo power
  distributions in third-octave bands from about 28 Hz to 14.25 kHz, averaged over
  8192-sample Hann windows with 50% overlap. Zero means identical band shares.
  High power is the share above 1.78 kHz in that range. Side power is the mean
  square of (L − R)/2 relative to mean stereo power.
- Frame cosine compares the compressed spectra on the same timeline, weighted by
  reference energy. Envelope r is Pearson correlation of 20 ms RMS levels.
  These diagnostics also respond to playing errors. None is a percentage of realism.
- At 405.51–405.63 s in English Horn the partials are spaced about 73 Hz in both
  recordings. The strongest component is near 660 Hz in A and 1762 Hz in B.
  This makes 48 a good candidate for a controlled single-key test. The upload
  alone cannot separate instrument settings, calibration, signal chain and model
  differences. Keep the [slider measurements](against-the-instrument.md) separate.

## Four patch trials

The local audition at `renders/video/trials/index.html` compares the reference (A),
factory render (B) and trial (C) at matched RMS. Replay the frozen score with the same
pre-roll and add one `--set name=value` per change below. These are temporary render
overrides. The engine and the chart transcription are unchanged.

| Patch | Render overrides | Video distance B → C | Separate MP3 distance B → C |
| --- | --- | ---: | ---: |
| 48 English Horn | `freq=4.2` `pwm=7.5` | 0.666 → 0.045 | 0.676 → 0.139 |
| 51 Funny Cat | `freq=0.7` | 0.465 → 0.050 | 0.422 → 0.271 |
| 47 Oboe | `freq=3.15` `res=6` `pwm=7.25` | 0.375 → 0.067 | 0.390 → 0.049 |
| 34 Clavichord 2 | `freq=3.95` `pwm=9` | 0.317 → 0.079 | 0.291 → 0.085 |

48 isolates cutoff best because filter ENV is zero. FREQ alone brings the distance
to 0.101. At 1.6 octaves per unit, reducing FREQ by 0.8 divides cutoff by 2.43.
The strongest partial on the first note moves from harmonic 24 to 9, matching A.
Weak harmonics near 5 and 10 on 48 and 47 suggest a narrower pulse. 51 uses saw
alone and reducing ENV also helps, so the two filter contributions remain ambiguous.
34 still misses the dominant harmonic on the first isolated note. Its high power
rises from 14.36% to 26.84% with the trial, near the reference's 27.65%.

The [SynthMania group 1 recordings and tape](https://www.synthmania.com/juno-60.htm)
provide another performance and a check on the chart. The MP3s have separate estimated
scores and were consulted during testing. They are no blind test of another instrument.
Using [Guy Taylor's tape format](https://wolfeffect.wordpress.com/juno-60-tape-format-reverse-engineered/),
all 63 patch data blocks passed sequence, framing and checksum checks. The final
signature block failed the same checksum and was excluded. Switches agreed on these
four patches. A tape byte does not by itself establish the physical slider position.

Across the 47 ranked clips, changing just these four lowers mean distance from 0.133
to 0.099. Lowering FREQ by 0.8 across the bank instead raises median distance from
0.096 to 0.115. Before changing the model, measure dry single notes on one instrument
at fixed keys, first sweeping FREQ with ENV off, then ENV depth at fixed FREQ, and
finally manual PWM with the filter open. Check attack and release against verified
key times separately. Envelope correlations barely changed in these trials.

## Engine study

The [attack correction](against-the-instrument.md#envelope-shape-and-filter-motion)
was checked with frozen scores on all 56 clips and a separate single note and chord
on all 136 presets. Maximum absolute whole-clip level change in the latter was 0.67 dB.
On the 47 ranked clips, mean distance moved from 0.13284 to 0.13286 and median
from 0.09568 to 0.09544. Median envelope correlation moved from 0.81084 to 0.81044.
The measured benefit is in the dry attacks. The four outliers remain.

Eight global trials on the same 47 scores, simulated by remapping slider values in
the renderer before synthesis. No per-preset exceptions. FREQ and PWM were clamped
at the stops. The slope trials pivot at FREQ 3 and adjust ENV 10 to keep the 30 kHz
trim. A shallower slope conflicts with the dry measurement of 1.64 octaves per unit.

| Trial | Mean distance | Median | Mean without 34, 47, 48, 51 |
| --- | ---: | ---: | ---: |
| Current | 0.1329 | 0.0954 | 0.1028 |
| ENV 5 maps to 4.1, linear either side, fixed ends | 0.1293 | 0.1004 | 0.1069 |
| FREQ 1.4 octaves per unit | 0.1290 | 0.0935 | 0.1006 |
| FREQ 1.5 octaves per unit | 0.1305 | 0.0912 | 0.1009 |
| FREQ −0.8 | 0.1347 | 0.1149 | 0.1316 |
| FREQ −0.8 and PWM +0.6 | 0.1307 | 0.1140 | 0.1289 |
| PWM +0.45 | 0.1308 | 0.0930 | 0.1013 |
| FREQ −0.8 and ENV 5 maps to 4.1 | 0.1602 | 0.1467 | 0.1505 |
| FREQ 1.64 octaves per unit, −0.8 slider offset, ENV span 11.84 | 0.1346 | 0.1158 | 0.1293 |

PWM offsets taper linearly to zero below 2.5. The combined FREQ/PWM trial helped
English Horn (0.666 → 0.070) and Funny Cat (0.467 → 0.050) but hurt Organ 3
(0.106 → 0.279) and Wah Brass (0.134 → 0.278). None of these trials is enabled.
All four outliers have chorus off. On dry A2 sawtooth chorus takes, I and II
delay endpoints agreed within 0.03 ms and gain below 1 kHz within 0.12 dB.

The local snapshot `renders/video/engine/index.html` compares the recorded dry
envelopes with the previous and current engines. In its filter section B is the
current engine and C the rejected global FREQ/PWM trial. The earlier four-patch
audition above remains a separate snapshot of the original baseline.

## Cassette and control voltages

When these were made the panel transcription was the input to the synth; since
2026-12-21 the 56 patches hold the cassette's values for their straight sliders
([what was built](factory-deepdive.md#what-was-built)). These are offline
experiments with the current attack and the same frozen performances. There is
no evidence that the unit in the video had exactly the trim or memory contents
of the [SynthMania group 1 transfer](https://www.synthmania.com/juno-60.htm).

### From a byte to a sound

See the [Roland Service Notes](https://notebook.zoeblade.com/Downloads/Documentation/Roland/Juno-60_service_notes.pdf),
printed pp. 5, 7, 9, 16–17 and 24, figures 7–9 and adjustments 8–9.

- CPU B scans the panel by successive approximation. The comparator and the
  latched R-2R DAC share a conversion path. Recall sends the stored 8-bit codes
  through the DAC and multiplexers to individual sample-and-hold circuits.
  Figure 8 illustrates 2.4 V at 128 and 3.6 V at 192, or 18.75 mV per count.
  These numbers illustrate the conversion. The supply and trimmers on the
  recorded unit have not been measured.
- On Panel A, FREQ goes through the TP3 buffer and R20/C11 to R125 at the
  IC20 summing stage. VR5 sets the 248 Hz reference. ENV depth at TP4
  drives TR36 and the IC23 gain cell, trimmed by VR12. Key tracking uses
  IC24. PWM at TP1 drives TR33 and IC19, with the 50% and 95% adjustments
  at VR6 and VR7. The CPU board distributes the mixed filter CV to the voices.
  A voltage step at FREQ and the same step at ENV need different models.
- The unloaded RC products after the buffers are about 15.5 ms for FREQ,
  10 ms for ENV depth and 7 ms for PWM. The score starts 500 ms after recall.
  Differences in settling time alone are unlikely to explain a steady mismatch.
- The tape also reflects the panel wiring. Attack at a printed zero has median
  byte 31. Decay at 5 has median 180. Dividing by 25.5 would put both at
  the wrong point on the measured time curves. Leave the time controls and
  switches alone in the main trials. Switches matter even at full scale.
  On 34 the SUB amount byte is 255 with SUB switched off.

### Controlled trials

With the original mono 22050 Hz group 1 WAV saved locally as
`renders/video/cassette.wav`, run `python tools/cassette_benchmark.py` after
the factory benchmark. The decoder uses this transfer's leader and timing and
checks 63 data blocks. The last signature block is excluded as described above.
It writes `renders/video/cassette/metrics.csv` and unscaled takes for eight
patches with 500 ms pre-roll. The local listening snapshot at
`renders/video/cassette/index.html` has A for the video and B–E as below.
The script regenerates measurements and raw takes only.

| Trial | Mean ↓ | Median ↓ | Mean of other 43 ↓ | Better / worse / tied |
| --- | ---: | ---: | ---: | ---: |
| B Current | 0.1329 | 0.0954 | 0.1028 | — |
| Panel PWM alone | 0.1319 | 0.0954 | 0.1023 | 15 / 11 / 21 |
| C Panel PWM and 1.5 octaves per FREQ unit | 0.1297 | 0.0912 | 0.1004 | 27 / 19 / 1 |
| D Six tape values with estimated currents | 0.1385 | 0.1183 | 0.1219 | 18 / 29 / 0 |
| E Tape FREQ alone | 0.1302 | 0.1004 | 0.1086 | 25 / 18 / 4 |

Ties are within 0.00001 of B. The other 43 exclude the four patches below.
C and the PWM-only trial use the printed positions without patch-specific
corrections. Regressing interior PWM bytes against positions around the
fixed midpoint gives 28.58 counts per unit. The trial uses 29, centred at
127.5 and clipped at the stops. C uses the earlier 1.5 slope trial and its
adjusted ENV span. Most of the mean improvement was already present with
the slope change alone (0.1305). Seven distances improved by over 0.01,
one worsened by over 0.01 (16 Organ 3, 0.106 to 0.135). Median envelope
correlation fell from 0.8104 to 0.8079. The slope also undershoots the dry
1.64 measurement. Keep C experimental.

D and E bypass some chart values for diagnosis. D uses FREQ, RES and
sustain divided by 25.5 and estimates normalised ENV, KYBD and PWM current
as `max(0, (byte - 32) / 223)`. The 32 counts represent a hypothetical
0.6 V threshold. The PWM tests map current to 45% maximum narrowing and
invert the existing measured law once to drive the renderer. A common
threshold is a sensitivity test. Each circuit has its own bias and load.
E changes only FREQ to its linear tape equivalent. The reported distances
are spectral distances, with no conversion to a realism percentage.

| Patch | FREQ / ENV / PWM bytes | B | C | D | E |
| --- | --- | ---: | ---: | ---: | ---: |
| 34 Clavichord 2 | 141 / 35 / 221 | 0.317 | 0.303 | 0.262 | 0.316 |
| 47 Oboe | 113 / 51 / 175 | 0.375 | 0.364 | 0.102 | 0.372 |
| 48 English Horn | 123 / 0 / 176 | 0.666 | 0.641 | 0.621 | 0.627 |
| 51 Funny Cat | 21 / 131 / 0 | 0.467 | 0.468 | 0.282 | 0.134 |

Isolating just the tape ENV current brings 47 to 0.154 and 34 to 0.269.
With all other D inputs fixed, moving the ENV threshold from 24 to 32 to
40 counts gives 0.181 / 0.102 / 0.156 for 47 and 0.166 / 0.282 / 0.429
for 51. The data do not establish one threshold. On 48 the envelope
contribution is zero. Its tape FREQ corresponds to 4.82 against a printed
5, far from the earlier isolated trial at 4.2. The size of one 8-bit step
at 1.6 octaves per unit is about 75 cents. Rounding alone cannot account
for the roughly 1536-cent shift in that trial. (The rest was found later
without a capture: 16' with KYBD near 5 lowers the filter by 0.48 octave,
and the whole filter stands 0.55 octave lower, which puts 48 at 4.20. See
[the core](factory-deepdive.md#the-core-where-the-filter-sits).)

The separate MP3s give 0.390 to 0.128 for 47 with D and 0.491 to 0.313
for 51 with E. For this comparison 51 stops at 20 s because SynthMania
describes moving the filter with the bender. These takes share a source
and the scores are estimates. Before changing the engine, capture the same
unit at fixed C4 with ENV and LFO off, RES at self-oscillation, known FREQ
bytes around 72, 113, 123 and 141, and measure TP3 and the ringing pitch.
Then repeat at fixed FREQ with full sustain and ENV bytes 0, 35, 51 and
131, measuring TP4. This separates offset and slope from envelope gain.

# Against the instrument

Status: current
Last verified: 2026-12-21
Verified against: `tools/against_instrument.py` (its output is the tables below),
`dsp/tests/panel_laws_tests.cpp`, `dsp/tests/output_tests.cpp`

The Service Notes say how the circuit is built and what the adjustment procedure trims. They
say little about what a slider does between its ends. This page compares the model with
recordings of an instrument, slider by slider: what the instrument reads, what the model reads
now, what was changed because of it, and what was left alone.

## The recordings

Andy Harman's dry recordings of one JUNO-60, https://github.com/pendragon-andyh/Juno60 (MIT
licence, about 150 takes, 495 MB). They are not in this repository:

```powershell
git clone --depth 1 https://github.com/pendragon-andyh/Juno60 renders/ref/juno60-recordings
```

Its `TestPlan/Juno60_ToneTestPlan.xlsx` says how each take was set. The plain setting they
start from: pulse on, PWM manual at 0, HPF 0, FREQ 10, RES 0, ENV 0, KYBD 0, VCA on GATE, VCA
LEVEL in the middle (the plan calls the middle 0 and the stops -5 and +5), A, D, S and R at 5,
chorus off, middle A. Each slider then has takes at 0, 2.5, 5, 7.5 and 10.

The chorus was fitted to the same recordings earlier: that is in
[chorus-and-lfo.md](chorus-and-lfo.md).

## Measuring it again

After a change to the DSP, build it and run:

```powershell
python tools/against_instrument.py renders/ref/juno60-recordings
```

It renders the model with the panel of each take and reads take and render the same way.
Section names after the folder run only those (`mix pwm top low hpf level freq res noise
envelope modulation rate delay bend`). Needs numpy, scipy and soundfile. A few minutes.

What to keep in mind when reading it:

- **The sliders were set by hand.** A place is good to a few tenths of a unit, which in the
  steep part of a time or rate slider is some 15 %. The stops, 0 and 10, are exact.
- **The takes in `Filter/VCF` are a 55 Hz sawtooth** (16'), not the 110 Hz of the plan, and
  the KYBD takes were made with FREQ near 5, not 2.5.
- **This instrument's cutoff sits about an octave under the service adjustment** as table 6
  of the notes reads, and differs between its own sessions. The model stands 0.55 octave
  under that adjustment since the filter was moved (below), so it is 0.45 of a unit of FREQ
  above these takes, where it was 0.8. The filter sections therefore move the model's FREQ to
  where the takes are and compare shapes and distances, not places.
- **The `VCA=+5` take is clipped by the recorder** (7.5 % of its samples at full scale). Its
  level is fitted on the samples that are not.
- **One instrument.** Where the notes give a trim (FREQ 3 at 248 Hz, 2 s of LFO delay, 700
  cents of bend) the trim is kept and only the slider's course is taken from the recordings.

## What it reads

Model as of 2026-12-21, after the changes below.

Levels against the pulse on its own at 440 Hz, in dB:

| | Instrument | Model |
| --- | --- | --- |
| Sawtooth | -4.3 | -4.7 |
| SUB 5 / 10 | -7.2 / -0.4 | -6.2 / -0.4 |
| NOISE 5 / 10 | -15.0 / -7.8 | -13.6 / -7.6 |
| Pulse + sawtooth | +3.3 | +3.2 |
| + SUB 10 | +3.8 | +3.8 |
| + SUB 10 + NOISE 10 | +4.0 | +3.9 |

The sliders' courses:

| | 0 | 2.5 | 5 | 7.5 | 10 |
| --- | --- | --- | --- | --- | --- |
| PWM, narrow part of the cycle: instrument | 49.6 % | 45.0 % | 30.7 % | 17.4 % | 5.3 % |
| model | 50.0 % | 45.0 % | 30.7 % | 17.4 % | 5.0 % |
| ATTACK, 10 % to 90 %: instrument | 2 ms | 24 ms | 156 ms | 0.49 s | 2.49 s |
| model | 2 ms | 22 ms | 154 ms | 0.48 s | 2.48 s |
| DECAY to 10 %: instrument | 4 ms | 64 ms | 0.65 s | 2.91 s | 11.4 s |
| model | 3 ms | 65 ms | 0.65 s | 2.91 s | 11.4 s |
| RELEASE to 10 %: instrument (read from inside the fall at 7.5 and 10) | 3 ms | 62 ms | 0.64 s | 2.07 s | 10.7 s |
| model | 3 ms | 61 ms | 0.63 s | 2.04 s | 10.6 s |
| LFO RATE: instrument | about 0.03 Hz | 0.84 Hz | 3.42 Hz | 11.6 Hz | 22.1 Hz |
| model | 0.03 Hz | 0.84 Hz | 3.42 Hz | 11.6 Hz | 22.0 Hz |
| LFO DELAY, vibrato half way in: instrument | | 0.08 s | 0.51 s | 1.31 s | 3.16 s |
| model | | 0.06 s | 0.40 s | 1.03 s | 2.47 s |
| VCA LEVEL against the middle: instrument | -9.2 dB | | 0 | | +10.3 dB |
| model | -9.7 dB | | 0 | | +9.8 dB |

The model's fastest times read 5, 8 and 7 ms here until 2026-12-21: its VCA followed the
envelope through the capacitor that the schematic has for GATE only
([factory-deepdive.md](factory-deepdive.md#the-first-milliseconds-the-vcas-control)). The RATE 0 take is shorter than one cycle of the LFO: its pitch creeps 10 cents in 2 s
towards the top of a cycle. The LFO delay differs by one factor all along: this instrument
starts its vibrato 2.7 s after the key at 10 where item 7-4 of the notes trims 2.0 s, which the
model keeps.

The filter, with the model's FREQ 0.45 lower (see above):

| | Instrument | Model |
| --- | --- | --- |
| Cutoff at FREQ 2.5 / 5 / 7.5 (as four equal poles) | 63 Hz / 1.30 kHz / 18.1 kHz | 63 Hz / 0.99 kHz / 16.9 kHz |
| Octaves a unit | 1.64 | 1.61 |
| RES 2.5: the 55 Hz line against the open sawtooth | -7.5 dB | -7.5 dB |
| RES 5 | +0.1 dB | -0.4 dB |
| RES 7.5 | +6.3 dB | +5.8 dB |
| RES 10 | +8.0 dB | +7.3 dB |
| HPF 1 / 2 / 3, corner | 250 / 554 / 1171 Hz | 250 / 550 / 1176 Hz |

KYBD was read once by hand and matched: it turns around C4, follows the keys one for one at 10
and is straight in between.

The rest:

| | Instrument | Model |
| --- | --- | --- |
| Sawtooth harmonics at 7 / 10.6 / 14.1 / 17.6 kHz, model minus instrument | | -0.1 / 0.0 / +0.2 / +0.4 dB |
| Low end at HPF 0, as one corner (sag of a 55 Hz pulse) | 13.7 Hz | 13.4 Hz |
| Noise, density at 2.8 / 5.7 / 11.3 / 16 kHz against 300-1500 Hz | -1.4 / -4.3 / -9.9 / -13.1 dB | -1.8 / -5.0 / -10.7 / -13.6 dB |
| DCO BEND 5, lever left / right | -124 / +152 cents | -128 / +128 cents |
| DCO BEND 10 | -749 / +758 cents | -700 / +700 cents |
| DCO LFO 5 / 10, peak to peak | 194 / 456 cents | 187 / 454 cents |
| SUSTAIN 5, held level against the peak | 0.44 | 0.49 |

## Envelope shape and filter motion

Run `python tools/against_instrument.py renders/ref/juno60-recordings modulation` to
compare the three long attacks and how the envelope moves the pulse and the filter.
The best fit of a charging capacitor to the rising RMS is
`level = target * (1 - exp(-t / tau))`, with the top normalized to 1. The fit includes
the VCA and estimates onset too. It uses four cycles of the open pulse per window
and stops at 99.7% of the peak. The three attacks give targets of 1.749, 1.762 and
1.757. Eight decay takes and the PWM 0 envelope take give 1.73–1.77 too. The full
attack times inferred from the fit differ from the 10–90% times above, which use
the measured output and a percentile peak including decay.

The engine now charges towards 1.75 instead of 1.25, with a matching time constant
for both envelopes. This changes the attack of existing sessions. No slider values
or preset data changed.

| Open filter | Instrument | Previous | Current |
| --- | ---: | ---: | ---: |
| ATTACK 10, fitted level at 1 s | 40% | 47% | 40% |
| ATTACK 10, fitted time to top | 3.251 s | 3.366 s | 3.247 s |
| PWM by ENV at 10, width at 50 ms | 33.6% | 29.6% | 33.5% |
| Width at 100 ms | 22.1% | 18.3% | 22.4% |
| Width at 150 ms | 12.9% | 10.6% | 13.3% |
| Width at 2 s | 25.3% | 27.5% | 27.5% |
| PWM by LFO at 5, observed range | 31.2–49.7% | 30.9–48.5% | 30.9–48.5% |

For dynamic PWM, estimate duty from the magnitude ratio of the second harmonic
to the fundamental, `abs(cos(pi * duty))`. Use 20 ms windows aligned to the first
2.5% crossing of the fundamental. The LFO range is the 1st to 99th percentile over
0.05–1.95 s, sensitive to phase. Static manual PWM still matches the middle three
measured settings to 0.1 percentage point on channel one.

The [waveform study](factory-deepdive.md#waveform-converter) checks this
against all six channels. Their PWM offsets averaged +1.33 percentage points,
which the first channel alone hides; they are now within 0.3 points of a square
on either side. The pitch changes in that study are offline trials. Repeating this page's measurements after
the free-running DCO change gave the same readings.

For VCF ENV 5 the third harmonic relative to the fundamental at FREQ 2.5 reads
−16.1 dB at the fundamental's peak and −38.6 dB held on the instrument, against
−10.9 and −21.8 dB in the model. At FREQ 5 these read −9.6 and −9.8 dB against
−9.6 and −9.6 dB. Here FREQ is **not** offset. The ratio reduces the influence
of a changing VCA. With the filter open it hardly varies, and a weak third harmonic
is sensitive to noise. These takes cannot uniquely separate filter trim from ENV gain.
See the [bank trials](factory-benchmark.md#engine-study) before changing either.

## What changed (2026-12-21)

Before this comparison most sliders ran straight or evenly exponential between the two ends
the notes give. The laws are now in `dsp/include/junomos/panel_laws.h`, `lfo.h`, `output.h`
and `voice.h`, each with its measurement beside it. Where a law has five places it is joined
by straight lines, or by even factors for times and rates (`SliderLaw` in `math.h`).

| Control | Was | Instrument | Now |
| --- | --- | --- | --- |
| ATTACK at 5, 10 % to 90 % | 26 ms | 156 ms | 156 ms |
| DECAY at 5, to 10 % | 80 ms | 0.65 s | 0.65 s |
| DECAY at 10, to 10 % | 6.0 s | 11.4 s | 11.4 s |
| LFO RATE at 0 / 2.5 / 5 / 7.5 | 0.3 / 5.7 / 11.2 / 16.6 Hz | 0.03 / 0.84 / 3.42 / 11.6 Hz | as the instrument |
| LFO DELAY at 5 / 7.5, half way in | 0.08 / 0.44 s | 0.51 / 1.31 s | 0.40 / 1.03 s |
| VCA LEVEL, stops against the middle | -11.7 / +2.5 dB | -9.2 / +10.3 dB | -9.8 / +9.8 dB |
| FREQ, octaves a unit | 1.4 | 1.64 | 1.6 |
| RES 2.5 / 5, the 55 Hz line | -3.4 / +2.1 dB | -7.5 / +0.1 dB | -7.6 / -0.5 dB |
| PWM 5 / 7.5, narrow part | 27.5 / 16.3 % | 30.7 / 17.4 % | as the instrument |
| SUB 10 against the pulse | -1.5 dB | -0.4 dB | -0.4 dB |
| NOISE 10 against the pulse | -9.8 dB, white | -7.8 dB, falling above 4 kHz | -7.6 dB, a low-pass at 4 kHz |
| Top, sawtooth at 17.6 kHz | 3.2 dB too bright | | a low-pass at 18 kHz, within 0.4 dB |
| Low end at HPF 0 | 3.7 Hz | 13.7 Hz | 13.4 Hz |
| HPF corners | 235 / 517 / 1102 Hz | 250 / 555 / 1173 Hz | 250 / 550 / 1176 Hz |
| DCO BEND 5, lever at full | 350 cents | 124 to 152 cents | 128 cents |
| DCO LFO 1.9 / 5 / 10, each way | 57 / 150 / 300 cents | 18 (the instrument of the factory patches, 39 counts) / 97 / 228 cents | 17 / 93 / 228 cents |
| VCF LFO 2.5 / 5 / 7.5, end to end | 1.7 / 3.3 / 4.9 octaves | 0.7 to 0.9 / 2.6 / 4.5 octaves | 0.9 / 2.7 / 4.9 octaves |

Kept from the notes against what this instrument does: test program 84 at 248 Hz (item 8-2;
where that lies on the panel was moved later, see below), ENV 10
taking FREQ 0 to 30 kHz (item 8-9, so ENV went from 1.112 to 1.172 octaves a unit), LFO RATE 10
at 45 ms (item 7-1), 2 s of LFO delay at 10 (item 7-4), 700 cents of bend at 10 (item 3), a
square at PWM 0 and 95 % at 10 (items 9-1 and 9-2), self-oscillation from RES 9.2, and the
LFO sweeping the cutoff a hundredfold at 10 (item 8-7).

The two LFO sliders, in the DCO and in the VCF section, came later the same day, when the
instrument's own patches were built (below) and their vibrato was four to seven times too
deep. Both were straight; both then got one course (`panel_laws::lfoDepth`): a square up to
the middle, where 0.41 of the full depth is reached, and straight from there. It rests on the
pitch at 5 and 10 (the takes in `LFO/PitchModulation`), the cutoff at 2.5, 5 and 7.5
(`LFO/FilterModulation`, read by hand: those takes also move the pulse width, which is why
they are not in the script; the level of the fundamental read again gave 0.8 to 0.9, 2.8 and
about 7 octaves at 2.5, 5 and 10), and the pitch at 1.5 and 2 on the second instrument. The
full vibrato went from the 300 cents of the notes' circuit description (p. 14) to the 228 the
instrument reads: the adjustment procedure has no trim for it, and the second instrument's
patches fit 228 better than 300.

The lower half was read again later that day, note by note and with the cassette's counts
for the factory patches ([factory-deepdive.md](factory-deepdive.md#the-lfo-measured-further-and-built)):
under 1.5 the square was two to four times too deep. The course is now nothing up to 20
counts of the memory (1.24 on the panel), straight to the 0.41 of the middle, and straight
to the full depth at 9.46, where the memory is full. Our own presets were moved along it to
the depth they had.

VCA LEVEL keeps the gain it had at 7, so that the chorus's lines are driven as before. At 10 it
is now 5.9 dB above 7, where it was 0.8: the loudest chord of the panel goes 5.6 dB over full
scale there, and drives the chorus's lines that much harder. SUB being
louder took `outputScale` from 0.155 to 0.142 (the loudest chord at LEVEL 7 has to stay under
full scale), which makes everything 0.8 dB quieter.

### The filter's place (later the same day)

Listening to the 56 original patches beside recordings of two more instruments
([factory-deepdive.md](factory-deepdive.md)) moved the filter:

- **KYBD follows the sounding pitch**, RANGE included, as the notes' p. 14 has it: at 16' a
  key is an octave lower for the filter, at 4' an octave higher, times KYBD.
- **The panel's FREQ stands 0.55 octave lower.** The 248 Hz of item 8-2 belongs to test
  program 84, which is in ROM; on the panel it lies at 3.34 (`vcf_panel::referenceSlider`).
  The takes of the instrument above are 0.45 of a unit under the model now, not 0.8.
- **The filter's sliders have dead travel**: FREQ, ENV and KYBD do nothing more under 0.54
  and above 9.46, where the instrument's memory is empty and full (`panel_laws::memory`).
- **The envelope is bent on its way to the filter** by the amplifier that sets its depth
  (`vcf_panel::bentEnvelope`), and **VCF ENV starts at 1.24** and is straight from there
  (`panel_laws::filterEnvelope`). Read from the factory patches on two instruments. The ENV 5
  takes above do not settle it: with FREQ 0.9 lower the model has both the peak and the held
  note within 1 dB, with the 0.45 of the other takes the held note is 8 dB too bright
  ([factory-deepdive.md](factory-deepdive.md#the-organs-click-and-how-the-envelope-reaches-the-filter)).

Our own eighty presets and the default panel had FREQ, ENV and KYBD moved so that they sound
as before: rendered before and after, no third-octave band of any of them moves by more than
0.43 dB. When the envelope was bent their ENV was moved again, less exactly: 0.7 dB in the
mean, up to 3 dB for eight slow or resonant sweeps. A patch a friend saved before this plays about a third of a unit of FREQ darker,
and 16' and 4' patches with KYBD up differ by more; nothing converts them.

## Patches from before

A slider position means something else now. The factory presets and the panel a new instance
starts with were rewritten to sound the same; what a friend saved before is not converted.

- **The LFO depths of our own eighty presets** were moved the same way when those two
  sliders changed (0.2 to 0.6 on the pitch became 1.3 to 2.2, which is where the
  instrument's own patches have it; 1.5 to 5 on the cutoff became 3 to 5.8). Rendered before
  and after, every octave band is within 0.3 dB. Siren, with DCO LFO at 10, swings 228 cents
  where it swung 300.
- **The factory presets and the panel a new instance starts with** were moved to where they
  sound the same, to one decimal (FREQ and ENV to two at first). All 64 were rendered before
  and after: level within 0.4 dB of each other once the 0.8 dB of `outputScale` is taken off,
  and each octave band up to 4 kHz within 1 dB, except in Sea Wind and Noise Hit; above that
  only the new top (2 dB at 16 kHz). What differed is what was meant to: noise is duller, and
  LFO rates are a few per cent off through the rounding. Sea Wind and Noise Hit, which are
  noise alone, got a lower VCA LEVEL to stay as loud as they were. Later the same day FREQ and
  ENV were rounded to one decimal too, when the presets were gone through for the extras
  (`docs/extras.md`); from then on they are no longer the old sounds to the decibel.
- **Preset files and sessions from before are not converted.** For a day there was a step
  that moved them (`earlier_laws.*`, preset files of version 1, a `laws` mark in the saved
  state); the user had it taken out the same day: "Omrekenen hoeft niet, we zitten nog diep in
  de beta." A preset file of version 1 and a session from a build before 2026-12-21 load as
  they are and sound different. Preset files are written as `version="2"`. The step is in git
  (commit `9a4eafd`) should it ever be wanted again.
- **Automation a host has drawn** for one of these sliders sounds different too.

### Separate decay and release

The IR3R01 has separate controls through R52 and R53 on printed p. 9. Each time
to 1% in `panel_laws.h` is twice the rounded dry time to 10%. At zero, use the
high-frequency slopes from the [organ study](factory-deepdive.md#the-organs-click-and-how-the-envelope-reaches-the-filter).
The original model fell at 23 dB/ms against about 17 and 14 dB/ms. Scaling its
2 ms time by 1.4 and 1.6 gives estimated 2.8 and 3.2 ms; now 2.7 and 3.0 for the same
slopes, since a note ends sooner ([the ends of the notes](factory-deepdive.md#what-is-still-missing)).
That study also read RELEASE at 7.5 and 10 again from the held level: 2.12 and 11.3 s to 10%,
where this page's table starts inside the fall. The output window above
is too long to resolve these directly. ATTACK is 0.7 ms at zero, read from the
first waves of factory patch 72 ([the filter's turns](factory-deepdive.md#the-filter-is-served-in-turns)).

Both envelopes use the new laws. The defaults and our 80 presets were moved by
inverting the new laws at the old times, limited to the panel range and rounded to
0.01. Previously saved patches and sessions keep their positions and can sound
different. The [four stages](factory-deepdive.md#four-stages) cover the bank checks.

## The instrument's own patches (2026-12-21)

The 56 patches of the JUNO-60's memory are factory presets 81 to 136, under their bank and
number ("11 Strings 1" to "78 Synthesizer Drum") and the tag JUNO-60 (`dsp/src/presets.cpp`).

- **Where the settings come from.** Two sources. The switches, ATTACK, DECAY and the
  LFO's DELAY are from `patches/Juno60.csv` of junox
  (https://github.com/pendragon-andyh/junox, GPL-3.0), by the same Andy Harman as the
  recordings above. It reads like the patch chart of the Owner's Manual: every slider in halves
  of a division. They are positions of sliders, which is what the laws above are for, so they
  go onto the panel as they stand. RELEASE and LFO RATE use the time and rate estimated
  from the cassette bytes. The other sliders (PWM, SUB, NOISE, the VCF's five, VCA
  LEVEL, SUSTAIN and the DCO's LFO) are since later that day what the memory itself holds:
  the factory patches' data cassette (group 1, https://www.synthmania.com/juno-60.htm), each
  byte placed where its slider stood, 5 + (byte - 127.5) / 28.6. The chart rounds those to
  half a division, up to 0.6 octave of FREQ, and two recorded instruments play the cassette
  ([factory-deepdive.md](factory-deepdive.md#what-was-built)). Three things are written differently here: VCA LEVEL runs
  from -5 to +5 on the chart and from 0 to 10 here (the chart's 0 is 5); the chart has a SUB
  switch, here SUB at 0 is off; and the chart's "Violine" (41) and "PMW Chorus" (58) are
  spelled Violin and PWM Chorus.
- **Left alone.** No extras, no level evened out (a test holds them to it), and the bender
  panel, which the instrument does not remember, stays as a new panel has it. A chord on them
  reads -24 to -33 dB RMS where our own presets sit around -20, and none goes over full scale.
- **The patches that play the filter alone** (72, 74 and 78 have no oscillator and no noise;
  71, 73, 75 and 76 only noise) need their filters ringing. In a render or a test that strikes
  a key in the same instant as it sets the patch, the first note of 72 is 17 dB down; half a
  second later the voices ring, played or not.
- **Recordings to compare with.** https://www.synthmania.com/juno-60.htm has a take of every
  one of the 56 (another instrument than the one above; phrases played by hand, MP3). Twelve
  were fetched to `renders/ref/synthmania` (not in git) and read for what a phrase can show:

| Patch | DCO LFO | Instrument, each way | Model, each way |
| --- | --- | --- | --- |
| 41 Violin, notes of 1.2 to 2 s | 2 | 9 to 12 cents, at 6.3 Hz | 42 cents, now 12, at 5.5 Hz |
| 46 Clarinet, notes of 1.6 s | 1.5 | 5 to 6 cents, at 5.2 Hz | 41 cents, now 8, at 3.3 Hz |
| 64 Space Harp, no LFO delay | 2 | 12 cents, at 5.1 Hz | 50 cents, now 12, at 4.4 Hz |

  Read with a pitch tracker over the last 60 % of each long note, the model's render of the
  same patch and note length the same way. The vibrato of these patches was four to seven
  times too deep in the model, which is why the LFO's two depth sliders were given the
  instrument's course (see "What changed"). The LFO of this second instrument also runs
  faster at RATE 5 (5.2 Hz where the first reads 3.4) and about the same at 6; one instrument
  each, and the chart is in halves, so RATE stays where it is.
- The [factory patch benchmark](factory-benchmark.md) compares tone and dynamics against
  SynthMania’s separate video of all 56 patches. Its performances are estimated from that
  upload. The twelve individual MP3s above remain a separate check on modulation.

## Left as it is

Measured and not changed; nothing here is decided.

- **SUB and NOISE between their ends.** At 5 the instrument is 1.0 dB (SUB) and 1.4 dB (NOISE)
  quieter than half way.
- **SUSTAIN** at 5 holds 0.44 of the peak on the fast-decay take and 0.49 in the model.
- **ENV on the cutoff.** Read once by hand, from how far the cutoff moves: ENV 5 about 4.5 to
  5 octaves and ENV 10 12 to 13.6 (model 5.9 and 11.7). It seems to start slowly, as the
  LFO's sliders did. The modulation check above measures harmonics, not an absolute span.
- **LFO RATE on a second instrument.** The takes of the factory patches run at 5.2 Hz with
  RATE at 5 where the first instrument reads 3.4. Their rate is straight in the cassette's
  byte (22 Hz x (byte - 23) / 232), so the 56 patches have RATE where our panel gives that
  rate; the panel's own law still follows the first instrument
  ([factory-deepdive.md](factory-deepdive.md#the-lfo-measured-further-and-built)).
- **VCF on the bender panel.** At 10 the lever left pulls an open filter down to about
  4.5 kHz; the takes do not allow more than that.
- **VCF on the bender panel** is still straight, as the LFO's slider was.
- **Not measured**: key assignment, the unison takes (the
  JUNO-60 has no unison; they are in the set for another reason).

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
envelope rate delay bend`). Needs numpy, scipy and soundfile. A few minutes.

What to keep in mind when reading it:

- **The sliders were set by hand.** A place is good to a few tenths of a unit, which in the
  steep part of a time or rate slider is some 15 %. The stops, 0 and 10, are exact.
- **The takes in `Filter/VCF` are a 55 Hz sawtooth** (16'), not the 110 Hz of the plan, and
  the KYBD takes were made with FREQ near 5, not 2.5.
- **This instrument's cutoff sits about an octave under the service adjustment** (0.8 of a
  unit of FREQ), and differs between its own sessions. The filter sections therefore move the
  model's FREQ to where the takes are and compare shapes and distances, not places.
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
| Pulse + sawtooth | +3.3 | +3.4 |
| + SUB 10 + NOISE 10 | +4.0 | +4.3 |

The sliders' courses:

| | 0 | 2.5 | 5 | 7.5 | 10 |
| --- | --- | --- | --- | --- | --- |
| PWM, narrow part of the cycle: instrument | 49.6 % | 45.0 % | 30.7 % | 17.4 % | 5.3 % |
| model | 50.0 % | 45.0 % | 30.7 % | 17.4 % | 5.0 % |
| ATTACK, 10 % to 90 %: instrument | 2 ms | 24 ms | 156 ms | 0.49 s | 2.49 s |
| model | 5 ms | 22 ms | 143 ms | 0.47 s | 2.46 s |
| DECAY to 10 %: instrument | 4 ms | 64 ms | 0.65 s | 2.91 s | 11.4 s |
| model | 8 ms | 66 ms | 0.64 s | 2.46 s | 11.0 s |
| RELEASE to 10 %: instrument | 3 ms | 62 ms | 0.64 s | 2.07 s | 10.7 s |
| model | 7 ms | 63 ms | 0.63 s | 2.42 s | 10.9 s |
| LFO RATE: instrument | about 0.03 Hz | 0.84 Hz | 3.42 Hz | 11.6 Hz | 22.1 Hz |
| model | 0.03 Hz | 0.84 Hz | 3.42 Hz | 11.6 Hz | 22.0 Hz |
| LFO DELAY, vibrato half way in: instrument | | 0.08 s | 0.51 s | 1.31 s | 3.16 s |
| model | | 0.06 s | 0.40 s | 1.03 s | 2.46 s |
| VCA LEVEL against the middle: instrument | -9.2 dB | | 0 | | +10.3 dB |
| model | -9.8 dB | | 0 | | +9.8 dB |

The model's fastest envelope times read slow because the measuring window is one cycle of the
note. The RATE 0 take is shorter than one cycle of the LFO: its pitch creeps 10 cents in 2 s
towards the top of a cycle. The LFO delay differs by one factor all along: this instrument
starts its vibrato 2.7 s after the key at 10 where item 7-4 of the notes trims 2.0 s, which the
model keeps.

The filter, with the model's FREQ 0.8 lower (see above):

| | Instrument | Model |
| --- | --- | --- |
| Cutoff at FREQ 2.5 / 5 / 7.5 (as four equal poles) | 63 Hz / 1.30 kHz / 18.1 kHz | 63 Hz / 0.98 kHz / 16.8 kHz |
| Octaves a unit | 1.64 | 1.61 |
| RES 2.5: the 55 Hz line against the open sawtooth | -7.5 dB | -7.6 dB |
| RES 5 | +0.1 dB | -0.5 dB |
| RES 7.5 | +6.3 dB | +5.7 dB |
| RES 10 | +8.0 dB | +7.1 dB |
| HPF 1 / 2 / 3, corner | 250 / 554 / 1171 Hz | 250 / 550 / 1176 Hz |

KYBD was read once by hand and matched: it turns around C4, follows the keys one for one at 10
and is straight in between.

The rest:

| | Instrument | Model |
| --- | --- | --- |
| Sawtooth harmonics at 7 / 10.6 / 14.1 / 17.6 kHz, model minus instrument | | -0.1 / 0.0 / +0.2 / +0.4 dB |
| Low end at HPF 0, as one corner (sag of a 55 Hz pulse) | 13.7 Hz | 13.5 Hz |
| Noise, density at 2.8 / 5.7 / 11.3 / 16 kHz against 300-1500 Hz | -1.4 / -4.3 / -9.9 / -13.1 dB | -1.8 / -5.0 / -10.7 / -13.6 dB |
| DCO BEND 5, lever left / right | -124 / +152 cents | -128 / +128 cents |
| DCO BEND 10 | -749 / +758 cents | -700 / +700 cents |
| DCO LFO 5 / 10, peak to peak | 194 / 456 cents | 187 / 454 cents |
| SUSTAIN 5, held level against the peak | 0.44 | 0.50 |

## What changed (2026-12-21)

Before this comparison most sliders ran straight or evenly exponential between the two ends
the notes give. The laws are now in `dsp/include/junomos/panel_laws.h`, `lfo.h`, `output.h`
and `voice.h`, each with its measurement beside it. Where a law has five places it is joined
by straight lines, or by even factors for times and rates (`SliderLaw` in `math.h`).

| Control | Was | Instrument | Now |
| --- | --- | --- | --- |
| ATTACK at 5, 10 % to 90 % | 26 ms | 156 ms | 143 ms |
| DECAY at 5, to 10 % | 80 ms | 0.65 s | 0.64 s |
| DECAY at 10, to 10 % | 6.0 s | 11.4 s | 11.0 s |
| LFO RATE at 0 / 2.5 / 5 / 7.5 | 0.3 / 5.7 / 11.2 / 16.6 Hz | 0.03 / 0.84 / 3.42 / 11.6 Hz | as the instrument |
| LFO DELAY at 5 / 7.5, half way in | 0.08 / 0.44 s | 0.51 / 1.31 s | 0.40 / 1.03 s |
| VCA LEVEL, stops against the middle | -11.7 / +2.5 dB | -9.2 / +10.3 dB | -9.8 / +9.8 dB |
| FREQ, octaves a unit | 1.4 | 1.64 | 1.6 |
| RES 2.5 / 5, the 55 Hz line | -3.4 / +2.1 dB | -7.5 / +0.1 dB | -7.6 / -0.5 dB |
| PWM 5 / 7.5, narrow part | 27.5 / 16.3 % | 30.7 / 17.4 % | as the instrument |
| SUB 10 against the pulse | -1.5 dB | -0.4 dB | -0.4 dB |
| NOISE 10 against the pulse | -9.8 dB, white | -7.8 dB, falling above 4 kHz | -7.6 dB, a low-pass at 4 kHz |
| Top, sawtooth at 17.6 kHz | 3.2 dB too bright | | a low-pass at 18 kHz, within 0.4 dB |
| Low end at HPF 0 | 3.7 Hz | 13.7 Hz | 13.5 Hz |
| HPF corners | 235 / 517 / 1102 Hz | 250 / 555 / 1173 Hz | 250 / 550 / 1176 Hz |
| DCO BEND 5, lever at full | 350 cents | 124 to 152 cents | 128 cents |
| DCO LFO 2 / 5 / 10, each way | 60 / 150 / 300 cents | 12 (a second instrument) / 97 / 228 cents | 15 / 93 / 228 cents |
| VCF LFO 2.5 / 5 / 7.5, end to end | 1.7 / 3.3 / 4.9 octaves | 0.7 / 2.6 / 4.5 octaves | 0.75 / 2.7 / 4.7 octaves |

Kept from the notes against what this instrument does: FREQ 3 at 248 Hz (item 8-4), ENV 10
taking FREQ 0 to 30 kHz (item 8-9, so ENV went from 1.112 to 1.172 octaves a unit), LFO RATE 10
at 45 ms (item 7-1), 2 s of LFO delay at 10 (item 7-4), 700 cents of bend at 10 (item 3), a
square at PWM 0 and 95 % at 10 (items 9-1 and 9-2), self-oscillation from RES 9.2, and the
LFO sweeping the cutoff a hundredfold at 10 (item 8-7).

The two LFO sliders, in the DCO and in the VCF section, came later the same day, when the
instrument's own patches were built (below) and their vibrato was four to seven times too
deep. Both were straight; both now share one course (`panel_laws::lfoDepth`): a square up to
the middle, where 0.41 of the full depth is reached, and straight from there. It rests on the
pitch at 5 and 10 (the takes in `LFO/PitchModulation`), the cutoff at 2.5, 5 and 7.5
(`LFO/FilterModulation`, read by hand: those takes also move the pulse width, which is why
they are not in the script; the level of the fundamental read again gave 0.8 to 0.9, 2.8 and
about 7 octaves at 2.5, 5 and 10), and the pitch at 1.5 and 2 on the second instrument. The
full vibrato went from the 300 cents of the notes' circuit description (p. 14) to the 228 the
instrument reads: the adjustment procedure has no trim for it, and the second instrument's
patches fit 228 better than 300.

VCA LEVEL keeps the gain it had at 7, so that the chorus's lines are driven as before. At 10 it
is now 5.9 dB above 7, where it was 0.8: the loudest chord of the panel goes 5.6 dB over full
scale there, and drives the chorus's lines that much harder. SUB being
louder took `outputScale` from 0.155 to 0.142 (the loudest chord at LEVEL 7 has to stay under
full scale), which makes everything 0.8 dB quieter.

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

## The instrument's own patches (2026-12-21)

The 56 patches of the JUNO-60's memory are factory presets 81 to 136, under their bank and
number ("11 Strings 1" to "78 Synthesizer Drum") and the tag JUNO-60 (`dsp/src/presets.cpp`).

- **Where the settings come from.** `patches/Juno60.csv` of junox
  (https://github.com/pendragon-andyh/junox, GPL-3.0), by the same Andy Harman as the
  recordings above. It reads like the patch chart of the Owner's Manual: every slider in halves
  of a division. They are positions of sliders, which is what the laws above are for, so they
  go onto the panel as they stand. Three things are written differently here: VCA LEVEL runs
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
- **Not compared**: the tone and the envelopes of each patch against its take. The phrases
  are not known note for note; that is for the ear.

## Left as it is

Measured and not changed; nothing here is decided.

- **SUB and NOISE between their ends.** At 5 the instrument is 1.0 dB (SUB) and 1.4 dB (NOISE)
  quieter than half way.
- **SUSTAIN** at 5 holds 0.44 of the peak, not 0.50.
- **ENV on the cutoff.** Read once by hand, from how far the cutoff moves: ENV 5 about 4.5 to
  5 octaves and ENV 10 12 to 13.6 (model 5.9 and 11.7). It seems to start slowly, as the
  LFO's sliders did. Not in the script.
- **LFO RATE on a second instrument.** The takes of the factory patches run at 5.2 Hz with
  RATE at 5 where the first instrument reads 3.4.
- **The attack's shape.** The instrument's long attack is straighter than the model's: at 1 s
  of ATTACK 10 it is at 0.41 of the top, the model at 0.47.
- **VCF on the bender panel.** At 10 the lever left pulls an open filter down to about
  4.5 kHz; the takes do not allow more than that.
- **The fast ends**: ATTACK, DECAY and RELEASE at 0 are the specification's 1 ms and 2 ms; the
  takes only show that they are under a few milliseconds.
- **VCF on the bender panel** is still straight, as the LFO's slider was.
- **Not measured**: PWM by the envelope and by the LFO, key assignment, the unison takes (the
  JUNO-60 has no unison; they are in the set for another reason).

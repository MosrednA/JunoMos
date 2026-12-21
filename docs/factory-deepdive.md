# Why some factory patches differ from the video

Status: built into the engine and the presets
Last verified: 2026-12-21, on top of `e6a7d34` (attack correction included)
Follows: [factory-benchmark.md](factory-benchmark.md) and [factory-handover.md](factory-handover.md)

The question was where the outliers of the benchmark come from: settings, code, engine,
the translation of the chart, the filter or the chorus. Short answer: the filter and the
chorus hold up. What differs is **where the cutoff sits for a given patch**, which is the
path from slider to control voltage. [A second instrument](#a-second-instrument) asks for
the same shift patch by patch, so it is the model and not the recorded unit.

[The core](#the-core-where-the-filter-sits) is four things, each measured on both filmed
instruments: KYBD follows the sounding pitch with RANGE in it (the notes say so and the
model follows the key alone), the whole filter stands half an octave lower than the model
has it, the instrument plays the cassette's bytes where the chart rounds them to half a
unit, and VCF ENV does little at the bottom of its slider. Together they bring English
Horn from 0.666 to 0.093 and the mean distance of the 47 ranked clips from 0.132 to 0.101,
and they do the same on the second instrument. The sections before that one are the road
to it; where they say something that the core corrects, they say so. The core is
[built](#what-was-built). What the user still hears, and the distance does not show, is
under [What the numbers do not see](#what-the-numbers-do-not-see): the LFO was too deep
at the bottom of its sliders and too slow in these patches.
[That is built as well](#the-lfo-measured-further-and-built).

The scripts and tables are local, in `renders/video/deepdive/` and
`renders/video/deepdive2/` (not in git). They reuse `tools/factory_benchmark.py` and its
scores.

## Two measures

- **Hellinger distance** of the benchmark (whole clip, third-octave power shares).
- **Shape error**: third-octave levels in dB, level removed, bands within 45 dB of the
  loudest, in three windows after each key: 0-100 ms, 150-400 ms, 0.5-1.6 s. Its mean
  over the three windows is what is quoted below. It follows the roll-off, where
  Hellinger follows the loudest bands.

Baseline on the 47 ranked clips: Hellinger 0.1329, shape 4.07 dB.

## What was ruled out

- **Reading of the notes.** Table 6 and items 8-2 to 8-9 were read again from the scan:
  patch 84 is FREQ 3, RES 10, KYBD 0 and reads 248 Hz; C4 is unchanged by KYBD; C6 with
  KYBD 10 reads 992 Hz; patch 93 reads about 30 kHz. The model follows them. (What it
  takes for granted is that the 3 of test program 84 is the 3 printed on the panel; see
  [the core](#the-core-where-the-filter-sits).)
- **Transcription of the chart.** The cassette bytes follow the chart for every slider:
  28.6 counts a unit, 5 at byte 127 (FREQ 0, 1, 3, 5, 7, 8 are bytes 0, 8, 72, 128, 177,
  217). None of the outliers has a wrong value. (The chart does round to half a unit,
  which is up to 0.6 octave of FREQ; that is one of the four parts of the core.) The
  switches in the last eight blocks agree with the chart as well, but for PWM's mode on
  53 and 56 (ENV on the cassette, MAN on the chart) and the HPF on 72 and 74 (0 against
  1). For 53 the recording sides with the chart (0.070 against 0.099).
- **Chorus.** All outliers have chorus off; side power of the chorus patches agrees.
- **The filter's shape.** With FREQ alone moved, the outliers fit to 1-3 dB: Clarinet
  4.8 to 0.8 dB at -1.5 units, Oboe 8.5 to 1.4 at -1.3, English Horn 10.0 to 2.1 at -0.8,
  Funny Cat 9.5 to 1.6 at -0.75, Clavichord 2 6.7 to 2.9 at -1.6.
- **Resonance moving the cutoff.** On the dry takes `LPF2.5 Res=10` shows no line away
  from the 55 Hz fundamental: the peak stays where the RES 0 fit puts the poles (63 Hz).
- **KYBD itself.** The dry takes give the model's pivot (C4), gain and straight slider
  ([below](#freq-kybd-and-the-knee-of-env)).
- ~~**KYBD following RANGE**~~ was ruled out here by mistake. Tried on its own it is
  worse (Hellinger 0.1373, shape 4.32; Organ 3 0.106 to 0.266, Flute 0.059 to 0.123),
  because the 4' patches are right by accident: RANGE lifts them by about as much as the
  whole filter stands too high. With both it is the largest single gain
  ([the core](#the-core-where-the-filter-sits)).
- **The MIDI.** See below: better scores do not move the outliers.

## What was found

- **Best FREQ offset per patch has a pattern.** FREQ 0 with ENV 8 to 8.5 (Brass, Trumpet,
  Clavichord 1) wants +1 unit or more; FREQ 4.5 to 5.5 with ENV 0 to 2.5 and RES 3 to 7
  (46, 47, 48, 34) wants -0.8 to -1.6; most others want -0.2 to -0.6.
- **Sliders have dead travel at both ends.** Byte 0 is reached at about 0.55 on the
  printed scale and 255 at about 9.45. A patch with FREQ at 0 is therefore 0.55 unit
  (0.9 octave) higher than a straight line through the middle says.
- **One threshold law fits four sliders that were fitted separately.** Depth =
  `(byte - 32) / 223`, a diode drop of 0.6 V at 18.75 mV a count. PWM narrowing at 2.5, 5,
  7.5, 10: 0.048, 0.193, 0.337, 0.450 against the measured 0.050, 0.193, 0.326, 0.447.
  RES at 2.5, 5, 7.5: 1.08, 4.28, 7.49 against the fitted 0.9, 4.05, 7.5. LFO depth half
  way: 0.428 against 0.41 to 0.43. These laws are already right in the model; the point is
  that VCF ENV is the one depth slider still straight.
- **VCF ENV on the dry takes** (`Envelope/LPF`, a 440 Hz square, cutoff tracked from the
  odd harmonics). FREQ 2.5 with ENV 5: peak 1.69 kHz and held 405 Hz, model 8.7 kHz and
  1.12 kHz. ENV 10 held: 6.2 kHz, model 9.1 kHz. Two readings fit, depending on the
  sustain of that take: ENV 5 is 3.7 to 4.75 octaves and ENV 10 is 11.7 to 12.6 (model
  5.86 and 11.72). Either way ENV at 5 is one to two octaves shallower than the model.
  FREQ 10 with inverted ENV 10 holds 1.1 kHz where the model holds 11 kHz: the top of
  FREQ is about three octaves lower than the straight line.
- **Both instruments sit under the trim of the notes**: the dry one about an octave, the
  video's about 0.4 octave on average.

## Shared laws on the bank

Hellinger mean and shape error on the 47 ranked clips.

| Change | Hellinger | Shape dB | Notes |
| --- | ---: | ---: | --- |
| Current | 0.1329 | 4.07 | |
| ENV threshold 32 counts | 0.1275 | 3.99 | Oboe 0.375 to 0.200, Funny Cat 0.467 to 0.256, Clarinet 0.119 to 0.084, Horn 0.093 to 0.059; Piano 2 0.089 to 0.169, Mellow Piano 0.098 to 0.163 |
| ENV as a power 1.47 | 0.1383 | 4.95 | worse |
| FREQ -0.25 | 0.1313 | 3.80 | |
| FREQ from cassette bytes | 0.1343 | 3.90 | |
| FREQ from cassette bytes, -0.25 | 0.1260 | 3.70 | best of the set |
| the same with ENV threshold | 0.1286 | 4.14 | the two overlap, together too low |
| KYBD follows RANGE | 0.1373 | 4.32 | rejected |

A grid of 45 laws (offset 0, -0.4, -0.8 octave; 1.6, 1.43, 1.26 octaves a unit; five ENV
laws) found nothing better than 0.120 and 3.50 (`renders/video/deepdive/run3.txt`). The
per-patch fits above reach 1 to 3 dB. That looked like something specific to the patch on
that unit; the second instrument below shows it is not the unit.

## A second instrument

A [video by synthlegends](https://www.youtube.com/watch?v=fWwO4c6vKR0) (9:30, recorded
January 2025) plays the 56 patches in turns on a JUNO-60 and on a Behringer clone. Its
audio is local in `renders/video2/` (Opus stream 251, not in git).

- **Which turn is the Roland's.** The two instruments sit at different places in the
  stereo picture: the Roland's turns are 4.0 dB louder on the left, the clone's 0.4 dB
  louder on the right. Where the picture shows a hand on one of them, that is the one.
- **Which patch.** The Roland's two-digit display is in the picture and was read for every
  turn used (`second_bank.py` lists the turns). Turns where both play, or where the
  display is not certain, are left out. That leaves 29 patches, each 1 to 5 seconds.
- **The notes** are found with the benchmark's own templates, the octave of solo patches
  checked against the pitch of the recording. They are short and automatic: a patch counts
  only when the model reaches 3.5 dB or better on both instruments after its best shift
  of FREQ. 13 patches pass.
- **Measure**: third-octave levels in dB over the whole turn, level removed, bands within
  45 dB of the loudest; the model plays the same notes with FREQ moved from -2.5 to +2 in
  steps of 0.25. The same measure was run again on the first instrument's clips.

FREQ shift at which the model fits best, in units of the slider (error at the chart's
setting to error at the best shift, dB):

| Patch | FREQ / RES / ENV | First instrument | Second instrument |
| --- | --- | --- | --- |
| 46 Clarinet | 5 / 3 / 2.5 | -1.50 (6.6 to 0.9) | -1.50 (7.9 to 2.8) |
| 47 Oboe | 4.5 / 5 / 2.5 | -1.25 (10.9 to 1.9) | -1.25 (11.2 to 1.7) |
| 48 English Horn | 5 / 7 / 0 | -0.75 (12.1 to 1.9) | -0.75 (12.3 to 2.0) |
| 51 Funny Cat | 1.5 / 7.5 / 5 | -0.75 (11.7 to 2.5) | -0.75 (12.7 to 5.7) |
| 34 Clavichord 2 | 5.5 / 7 / 2 | -1.50 (7.8 to 2.8) | -2.00 (11.1 to 7.9, notes poor) |
| 43 Horn | 2 / 0 / 5.5 | -0.75 (5.6 to 1.7) | -0.75 (6.3 to 4.3) |
| 31 Bass 1 | 3 / 2 / 3.5 | -0.50 (3.4 to 2.2) | -0.50 (3.1 to 1.9) |
| 17 Brass | 0 / 0 / 8.5 | +1.00 (5.0 to 1.1) | +0.75 (3.5 to 1.2) |
| 44 Tuba | 1.5 / 0 / 6 | 0.00 (0.8) | -0.75 (3.9 to 0.8) |
| 21 Piano 1 | 1 / 0 / 7 | -0.25 (2.8 to 1.9) | -0.75 (4.5 to 2.6) |

Over the 13 patches that pass, the two instruments' shifts correlate at 0.81 and differ
by 0.4 unit on average; the second sits 0.4 unit lower than the first (-0.73 against
-0.33), which is the size of a trim. The five outliers of the benchmark come back on the
second instrument with the same sign and nearly the same size. So they are not the first
unit, its recording or its scores: the model puts the cutoff of these patches elsewhere
than a JUNO-60 does.

The two laws from above, on both instruments (`report_bank.py`). "Bytes" takes FREQ from
the cassette's byte, which is the dead travel; "threshold" is VCF ENV as
`(byte - 32) / 223` of 11.72 octaves.

| | First: error at the chart | shift left | Second: error at the chart | shift left |
| --- | ---: | ---: | ---: | ---: |
| 13 patches, now | 4.13 dB | 0.56 | 5.38 dB | 0.85 |
| ENV threshold | 3.38 | 0.48 | 4.18 | 0.38 |
| FREQ from bytes | 3.63 | 0.52 | 4.99 | 0.71 |
| both | 2.62 | 0.31 | 3.57 | 0.27 |
| all 29 patches, now | 4.25 dB | | 6.52 dB | |
| both | 3.17 | | 5.36 | |

("Shift left" is the mean size of the FREQ shift the model still wants.) With both laws
Clarinet and Oboe go from -1.50 and -1.25 to -0.25 on both instruments, Bass 1 and Reed 1
to 0, Brass from +1.00 and +0.75 to +0.50 and 0. Over all 29 patches 13 get better by
0.5 dB or more and 7 worse on the first instrument, 18 and 3 on the second.

What the laws do not do:

- **English Horn stays at -0.75 and -0.50** (12.1 to 10.5 dB): it has ENV at 0 and FREQ
  in the middle, so neither law touches it. Clavichord 2 keeps -0.50 and -1.00. It is not
  the resonance: Funny Cat (RES 7.5) and Wah Brass (RES 7) come out at 0 with both laws,
  as does Horn. What the patches that still want a lower cutoff share is FREQ between 4.5
  and 6.5 (Clarinet and Oboe -0.25, Effect Sound 2 -0.25 and -0.50, Phase Combination 0
  and -0.50). The dry takes do not explain it (next section), so this is open.
- **The threshold is too hard for some patches with ENV at 2.5 to 3**: Piano 2 (3.0 to
  5.6 dB on the first instrument, though 7.4 to 5.0 on the second), Reed 3 and Popcorn
  get worse on both.

## FREQ, KYBD and the knee of ENV

Measured after the second instrument, to find what is left (`renders/video/deepdive2/`).

**KYBD is right** (`kybd.py`, the dry `KeyT` takes: an 8' sawtooth on A2, A4 and A6, the
cutoff of four equal poles fitted to its harmonics, each fit within 0.6 dB).

| | A2 | A4 | A6 |
| --- | ---: | ---: | ---: |
| KYBD 0 | 1115 Hz | 1096 Hz | 1024 Hz |
| KYBD 10 | 458 Hz | 1802 Hz | 6671 Hz |

At KYBD 0 the cutoff does not follow the key. At 10 it follows it at 0.97 octave an
octave, and the two lines cross 0.74 octave under A4, which is C4: the pivot and the
gain of the model. Along the slider at A4 the cutoff rises 0.20, 0.33, 0.55 and 0.72
octave at 2.5, 5, 7.5 and 10, a straight line (0.185 a step) within what a hand sets.
These takes are all 8', so they could not show that the key voltage has RANGE in it.

**FREQ's course** on the same instrument (`LPF` takes, a 55 Hz sawtooth): 63 Hz at 2.5,
1317 Hz at 5, 16.1 kHz at 7.5. That is 1.75 octaves a unit below 5 and 1.44 above; the
model has 1.6 throughout. The upper point lies near that instrument's own top and the
places were set by hand, so this supports a slightly flatter upper half and no more.
It does not explain English Horn: against its own FREQ 2.5 this instrument is higher at
5 than the model, not lower. As a whole the dry instrument sits an octave under the
model at all three places (63 Hz, 1.3 kHz and 16 kHz against 142 Hz, 2.3 kHz and
36 kHz), where the two filmed instruments ask for 0.3 and 0.7 of a unit: three
instruments out of three are under the trim of the notes as the model reads it. Read
note by note the two filmed ones are both 0.55 octave under it
([the core](#the-core-where-the-filter-sits)).

**The knee of ENV** (`laws.py`: the 29 patches on both instruments at the chart's own
settings, FREQ with the dead travel of the slider, error in dB).

| ENV law | First, 13 / 29 patches | Second, 13 / 29 | Worse by 0.5 dB, first / second |
| --- | ---: | ---: | ---: |
| Now (straight, no dead travel) | 4.13 / 4.25 | 5.38 / 6.52 | |
| Straight | 3.99 / 4.05 | 5.31 / 6.43 | 2 / 4 |
| Threshold 16 counts | 3.58 / 3.71 | 4.85 / 6.20 | 0 / 4 |
| Threshold 24 | 3.36 / 3.64 | 4.48 / 6.02 | 3 / 4 |
| Threshold 32 | 3.21 / 3.64 | 4.09 / 5.85 | 7 / 4 |
| Threshold 40 | 3.18 / 3.74 | 3.74 / 5.76 | 13 / 5 |
| Threshold 32 with a rounded knee (16, 32 counts wide) | 3.25, 3.32 / 3.66, 3.68 | 4.11, 4.12 / 5.85, 5.83 | 8, 10 / 4 |
| Threshold 32, FREQ from the cassette's byte | 2.62 / 3.17 | 3.57 / 5.36 | 7 / 3 |

A rounded knee does nothing a lower threshold does not do. 32 counts is the same
threshold PWM, RES and the LFO depths have, and gains the most on the reeds; 24 gains
less and hurts fewer. The cassette's own byte for FREQ does better than the chart's
value with dead travel, because the chart rounds to half a unit; the presets keep the
chart, so a law in the engine can only have the latter.

This table was made with the filter too high and RANGE left out, and a threshold made up
for part of that. Measured again with those two in place, ENV has a toe and no threshold
of 32 ([the core](#the-core-where-the-filter-sits)).

## The listening page

`renders/video/laws/index.html` (local, 1 GB, built by
`renders/video/deepdive2/listen_laws.py` after a run of the benchmark) plays all 56 clips
three ways: A the recording, B the model as it is, C the model with FREQ's dead travel
and ENV's threshold at 32 counts. Nothing in the engine or the presets changes for it; C
is rendered with other values for `freq` and `env`. On the 47 ranked clips the spectral
distance goes from 0.1322 to 0.1238 (median 0.0947 to 0.0916), 14 better and 9 worse by
0.01.

| Better | Now | With laws | Worse | Now | With laws |
| --- | ---: | ---: | --- | ---: | ---: |
| 51 Funny Cat | 0.467 | 0.256 | 22 Piano 2 | 0.089 | 0.169 |
| 47 Oboe | 0.375 | 0.202 | 24 Mellow Piano | 0.089 | 0.153 |
| 42 Trumpet | 0.102 | 0.042 | 67 Mysterious Invention | 0.244 | 0.285 |
| 17 Brass | 0.117 | 0.078 | 31 Bass 1 | 0.119 | 0.139 |
| 46 Clarinet | 0.119 | 0.084 | | | |
| 43 Horn | 0.093 | 0.059 | | | |

English Horn does not move (0.666) and Clavichord 2 hardly (0.322 to 0.305). The two pianos have ENV at 2.5, where
the threshold leaves 1.08 of it; whether they are closer or further by ear is the user's
to judge.

The user listened and found some sounds still very different, which led to the next
section and a second page, `renders/video/core/index.html`.

## The core: where the filter sits

What is the core of the difference that is left, and how can it be solved? Scripts in
`renders/video/deepdive2/`: `peaks.py`, `transfer.py`, `notefit.py`, `explain.py`,
`core.py`, `envfit.py`, `listen_core.py`. Every trial here was rendered by the engine as
it was, with other values for `freq`, `kybd` and `env`; it was [built](#what-was-built)
afterwards.

**It is one thing, the place of the cutoff.** English Horn has RES at 7 and no ENV, so its
filter stands still and the resonance can be read note by note from the harmonics
(`peaks.py`). At C4 it stands at 917 Hz on the first instrument (7 notes, keys 38 to 62)
and at 944 Hz on the second (3 notes). The model has it at 2.2 kHz, 1.3 octaves higher,
and follows the keys by the same 0.46 octave an octave. Two instruments agree within 3 %
with each other and not with the model. With FREQ alone moved the patch fits to 2.3 and
2.4 dB (`fit.py`); no other control comes near.

That place is off for four reasons, found one by one.

**1. KYBD follows the sounding pitch, RANGE included.** The notes, p. 14 (Sound source,
figures 1 and 2): for each key the CPU gives a divisor for the counters and one control
voltage for the waveform and the VCF. That voltage sets the current that keeps the
sawtooth as tall at every pitch, so it has to move with RANGE, and it is the same voltage
KYBD passes to the filter. The model follows the key alone. With KYBD at 10 a 16' patch
therefore stands an octave lower than modelled and a 4' patch an octave higher. 22 of
the 56 patches are 16' or 4'.

**2. The whole filter stands half an octave lower.** Seven patches whose filter stands
still late in a note, the shift read from the harmonics of every note that can be told
apart (`notefit.py`; English Horn from its peak). Octaves, negative is darker than the
model; first / second instrument.

| Patch | RANGE, KYBD | FREQ byte | Measured | Cassette instead of chart | RANGE | Left |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 16 Organ 3 | 4', 9.5 | 79 | +0.30 | -0.24 | +0.95 | -0.41 |
| 23 Celesta | 8', 9.5 | 91 | -0.49 | +0.27 | 0 | -0.76 |
| 14 Organ 1 | 8', 9.5 | 99 | -0.44 | +0.07 | 0 | -0.52 |
| 45 Flute | 4', 6.1 | 121 | -0.39 / -0.42 | -0.35 | +0.61 | -0.65 / -0.67 |
| 48 English Horn | 16', 4.8 | 123 | -1.31 / -1.24 | -0.25 | -0.48 | -0.58 / -0.51 |
| 11 Strings 1 | 8', 9.5 | 177 | -0.66 | -0.35 | 0 | -0.31 |
| 41 Violin | 8', 9.5 | 177 | -0.06 | +0.31 | 0 | -0.37 |

What is left is the same for 16', 8' and 4' and along FREQ: -0.52 octave on average,
between -0.31 and -0.76. Without the RANGE column the three patches that are not 8' stand at +0.54, -0.05 and
-1.03. This is why English Horn was the worst: all three of its parts point the same way
(-0.25, -0.48, -0.55), while a 4' patch such as the Flute is right by accident.

Why half an octave is a guess. Item 8-2 of the notes trims the filter to 248 Hz with test
program 84, and a test program's settings are in ROM: once one is selected, the panel's
sliders have no relation to the sound (p. 22). The model takes that program's FREQ 3 for
the 3 printed on the panel, byte 70. If the program holds three tenths of full scale,
byte 76 or 77, the panel's 3 lies 0.35 octave under 248 Hz, because the slider has dead
travel at both ends. The dry instrument is an octave under and "differs between its own
sessions" ([against-the-instrument.md](against-the-instrument.md)), so some of it is
the instrument.

**3. The instrument plays the cassette's bytes.** The chart rounds them to half a unit.
FREQ is off by up to 0.36 of a unit (0.6 octave): Glockenspiel 4.5 is 4.14, Clarinet 5 is
4.70, Mellow Piano 3 is 3.30, Strings 1 and 2 at 7 are 6.73. KYBD by up to 0.57
(Bass 2 at 5 is 4.43, Clavichord 2 at 7 is 7.53), ENV by a few tenths. FREQ's dead
travel is part of this:
Brass, Trumpet and Clavichord 1 have byte 0, which is 0.54 on a straight scale. On its
own this does nothing for the bank (0.1326); it matters once the other parts are in.

**4. VCF ENV has a toe.** With the first three in place, the ENV setting of the model
that matches each patch best, on each instrument (`envfit.py`, 39 patches; shown are
those where ENV moves the error by more than 8 dB, without the organs):

| ENV byte | Straight | Plays as, first | Second | Patches |
| ---: | ---: | ---: | ---: | --- |
| 51 to 55 | 2.0 to 2.2 | 1.2 to 1.6 | 1.1 to 1.2 | Clarinet, Oboe, Piano 2 |
| 63 to 71 | 2.5 to 2.8 | 2.0 to 2.2 | 1.6, 3.2 | Mellow Piano, Xylophone, Glockenspiel, Phase Combination, Reed 3 |
| 79 | 3.1 | 3.0 | 2.8 | Bass 1 |
| 109 to 115 | 4.3 to 4.5 | 4.2 to 4.6 | 4.0 to 4.7 | Bass 2, Guitar, Wah Brass |
| 125 to 131 | 4.9 to 5.1 | 4.5 to 5.4 | 4.4 to 4.7 | Synthesizer Harp, Harpsichord 1, Synthesizer Organ, Funny Cat |
| 135 to 159 | 5.3 to 6.2 | 5.1 to 6.8 | 4.9 to 6.0 | Popcorn, Phase Brass, Horn, Reed 2, Tuba |
| 183 to 187 | 7.2 to 7.3 | 7.3 to 7.4 | 6.9 to 7.2 | Piano 1, Reed 1 |
| 217 to 233 | 8.5 to 9.1 | 9.0 to 10 | 8.1 to 9.3 | Clavichord 1, Trumpet, Brass |

From ENV 3 up the model's straight line is right. Under it the slider falls short by
0.5 to 0.8 of a unit. (Two fits on the second instrument are poor and left out of the
ranges: Popcorn and Reed 3, 11 dB and more. The three organs have decay at 0 or 1, so
their ENV is a click; what they ask for is a longer click, not a deeper one.) The trial uses nothing under 24 counts and a straight run from
there that meets the old line at 100 counts (ENV 4). The threshold of 32 with a common
top, tried earlier, took half a unit off the middle of the slider as well; that is what
hurt the pianos and the basses.

**On the bank** (`core.py`; 47 ranked clips on the first instrument, the 29 patches of
the second; shape in dB, the whole clip).

| Law | Hellinger, mean | Median | Shape, first | Shape, second |
| --- | ---: | ---: | ---: | ---: |
| Now | 0.1322 | 0.0947 | 4.00 | 6.52 |
| The first page: dead travel and ENV from 32, from the chart | 0.1238 | 0.0916 | 3.59 | 5.85 |
| Bytes | 0.1326 | 0.0921 | 3.82 | 6.24 |
| Bytes, RANGE | 0.1313 | 0.0947 | 3.92 | 6.15 |
| Bytes, RANGE, 0.40 octave lower | 0.1124 | 0.0897 | 3.17 | 5.37 |
| Bytes, RANGE, 0.55 lower | 0.1064 | 0.0897 | 2.94 | 5.10 |
| Bytes, RANGE, 0.70 lower | 0.1067 | 0.0942 | 2.89 | 4.90 |
| **The core: bytes, RANGE, 0.55 lower, ENV with its toe** | **0.1013** | **0.0919** | **2.62** | **4.72** |
| The core at 0.45 / 0.65 lower | 0.1047 / 0.1010 | 0.0914 / 0.0922 | 2.74 / 2.64 | 4.92 / 4.59 |
| The core without RANGE | 0.1187 | 0.0945 | 3.02 | 5.22 |
| The core without the offset | 0.1264 | 0.0896 | 3.59 | 5.87 |
| The core with ENV from 16 / 24 / 32 to a common top | 0.1003 / 0.1004 / 0.1106 | 0.0930 / 0.0930 / 0.0947 | 2.64 / 2.86 / 3.57 | 4.57 / 4.49 / 4.93 |

Neither RANGE nor the offset does much alone; together they are most of the gain, and
the offset is flat between 0.55 and 0.70. With the core 20 clips are closer by 0.01 and
6 further; by shape 23 are better by half a dB and 5 worse on the first instrument, 20
and 2 on the second.

| Closer | Now | Core | Further | Now | Core |
| --- | ---: | ---: | --- | ---: | ---: |
| 48 English Horn | 0.666 | 0.093 | 31 Bass 1 | 0.119 | 0.137 |
| 47 Oboe | 0.375 | 0.149 | 21 Piano 1 | 0.120 | 0.137 |
| 51 Funny Cat | 0.467 | 0.296 | 44 Tuba | 0.018 | 0.034 |
| 34 Clavichord 2 | 0.322 | 0.158 | 18 Phase Brass | 0.128 | 0.144 |
| 46 Clarinet | 0.119 | 0.057 | 22 Piano 2 | 0.089 | 0.101 |
| 42 Trumpet | 0.102 | 0.054 | 62 Effect Sound 1 | 0.096 | 0.106 |
| 43 Horn | 0.093 | 0.045 | | | |
| 23 Celesta | 0.140 | 0.098 | | | |

Bass 1 and the two pianos are further by Hellinger and better by shape on both
instruments (Bass 1 3.4 to 1.8 dB and 3.1 to 1.4). Tuba and Phase Brass are worse on the
first and better on the second. With the core English Horn's resonance stands 0.15 and
0.13 octave from the recordings, and as tall (15 and 20 dB against 19 and 20).

**The second listening page.** `renders/video/core/index.html` (local, 1 GB, built by
`listen_core.py` with the law's name from `core.py`) plays A the recording, B the model
as it is and C the model with the core. Each patch shows what its FREQ, ENV and KYBD
play as.

**What the core does not reach.**

- 51 Funny Cat (0.296). ENV byte 131 with the envelope fully open: it matches at 4.7
  where the toe gives 5.1, half an octave, and a peak of 13 dB makes that audible.
- 15 Organ 2 (0.283). No single control brings it under 0.27. Its 68 notes are 0.14 s
  long and the frame cosine is 0.75, so the notes are as likely as the sound. Attack 1
  or decay 2 fit its shape better (4.7 to 2.9 and 3.2 dB); the cassette has attack at
  byte 31 where the chart prints 0, as for every patch with attack at 0.
- 67 Mysterious Invention and 66 Space Sound 1 (0.219, 0.187): ENV inverted from a high
  FREQ, long decays. ENV barely moves their error, so neither confirms the law.
- PWM by hand is narrower on both instruments than in the model: English Horn's pulse
  has its gaps at harmonics 5, 10 and 16 (a fifth of the period) where the model has
  them at 4, 8 and 12. Oboe and English Horn fit better with PWM 1 higher on both
  instruments, Clavichord 2 on the first.
- The gesture clips move both ways (71 0.698 to 0.586, 74 0.534 to 0.309, 73 0.474 to
  0.728); their scores do not carry a comparison.

## What was built

The user chose the core and the cassette's values for the 56 (2026-12-21, "Kern plus
bytes"). In the engine:

- **KYBD follows the sounding pitch.** `Voice::render` adds RANGE to the key
  (`voice.cpp`); a test holds 16' and 4' to an octave each way at KYBD 10.
- **The filter's place.** `vcf_panel::referenceSlider` is 3.34: the 248 Hz of test
  program 84 lies there on the panel, and the panel's own 3 is 169 Hz. The service
  checks in `engine_tests.cpp` set the programs' values, not the panel's.
- **The sliders' dead travel** for the filter's three: `panel_laws::memory` (empty at
  0.54, full at 9.46). FREQ does nothing more beyond those, KYBD is straight between
  them, and ENV got a toe on top, nothing under 1.4 on the panel and the straight line
  from 4. The toe is gone again: with the envelope bent on its way to the filter one
  straight line does better
  ([below](#the-organs-click-and-how-the-envelope-reaches-the-filter)).
- **The 56 patches** hold the cassette's value for every slider that is straight in the
  memory: PWM, SUB, NOISE, FREQ, RES, ENV, LFO, KYBD, VCA LEVEL, SUSTAIN and the DCO's
  LFO. A byte stands where its slider stood, 5 + (byte - 127.5) / 28.6, and 0 or 10 at
  the ends. The envelope's times and the LFO's RATE and DELAY have another course along
  their sliders (ATTACK at a printed 0 is byte 31, RATE runs 12 counts a unit from byte
  21), which the cassette alone does not give, so they and the switches stay as charted.
- **Our own eighty presets and the default panel** had FREQ, ENV and KYBD moved so that
  they sound as before. Rendered before and after (a chord over three octaves, 6 s): no
  third-octave band of any of them moves by more than 0.43 dB, no level by more than
  0.09 dB. None came out beyond the ends of the memory.

Which sliders to take from the cassette was scored with the new engine
(`bytes.py`; the 47 ranked clips and the 29 patches of the second instrument):

| The 56 patches | Hellinger, mean | Median | Shape, first | Shape, second |
| --- | ---: | ---: | ---: | ---: |
| Before, engine and chart | 0.1322 | 0.0947 | 4.00 | 6.52 |
| New engine, chart | 0.1150 | 0.0942 | 3.11 | 5.26 |
| FREQ, KYBD and ENV from the cassette | 0.1015 | 0.0919 | 2.64 | 4.72 |
| and RES | 0.1010 | 0.0883 | 2.66 | 4.70 |
| and PWM | 0.1003 | 0.0877 | 2.61 | 4.67 |
| and SUSTAIN, the LFO depths, or NOISE and SUB | 0.1014 to 0.1016 | 0.0919 to 0.0930 | 2.63 to 2.65 | 4.71 to 4.72 |
| **Every straight slider, as built** | **0.0998** | **0.0922** | **2.64** | **4.63** |

None of them makes it worse. VCA LEVEL is where chart and cassette differ most (24
Mellow Piano 7 against 5.4, 46 Clarinet 6 against 7.0, 78 Synthesizer Drum 6 against
8.3). The recording's loudness beside the model's follows the cassette: over the 47
clips the level left over moves 1.04 dB for each dB the cassette differs from the chart
(r 0.27), and both large ones side with the cassette.

With the presets as they are now the 47 ranked clips read 0.1322 to 0.1000 (median
0.0947 to 0.0940), 21 closer and 6 further by 0.01: English Horn 0.666 to 0.080, Oboe
0.375 to 0.137, Clavichord 2 0.322 to 0.135, Funny Cat 0.467 to 0.285, Clarinet 0.119 to
0.055; further are Bass 1 0.119 to 0.140 and Pizzicato Sound 2 0.072 to 0.103.
`renders/video/built/index.html` (`listen_engine.py`) plays A the recording, B the
model before and C the model as built.

Against the dry instrument (`tools/against_instrument.py`) the model now needs its FREQ
0.45 lower to meet the takes, where it needed 0.8.

## What the numbers do not see

The user, listening to the page of the core: 74 still wobbles far more in the model than
on the recording, Organ 2 still differs, "somewhere something is fundamentally different
in our engine", and the numbers do not always cover the difference that is heard. The
distance compares tone colour over a whole clip. It is blind to how the pitch or the
cutoff moves within a note and to the first milliseconds. Two things were measured for it.

**The LFO is too deep at the bottom of its sliders and too slow** (`wobble.py`,
`wobble_bank.py`: the instantaneous pitch of one partial late in a long note, recording
and model with the same score).

74 Effect Sound 3 is the filter alone, singing, with the LFO on it at byte 22 (1.31 on
the panel). On two notes that stand alone the whistle moves 39 and 48 cents from end to
end at 5.3 and 5.9 Hz; the model moves 220 cents at 4.3 Hz. With the model's LFO at 0.63
and RATE at 6 it moves 51 cents at 5.6 Hz. The same on the pitch:

| Patch | DCO LFO, byte (panel) | RATE byte | Recording, each way | Model, each way |
| --- | ---: | ---: | --- | --- |
| 42 Trumpet | 23 (1.35) | 75 | 2.6 cents at 5.3 Hz | 3.7 cents |
| 46 Clarinet | 25 (1.42) | 79 | 4.3 cents at 5.8 Hz | 7.9 cents at 3.4 Hz |
| 41 Violin | 39 (1.91) | 91 | 17.5 cents at 7.1 Hz | 14.1 cents at 5.6 Hz |
| 66 Space Sound 1 | 39 (1.91) | 95 | 14.2 cents at 7.6 Hz | 13.4 cents at 5.6 Hz |

One or two notes each, so these are readings and not a law yet. They agree on two things.
Depth: at 1.9 the square of `panel_laws::lfoDepth` is right, under 1.5 the instrument has
a half to a fifth of it. As parts of the full depth: 0.006 (the cutoff, byte 22), 0.011,
0.019 and 0.06 to 0.08, which a straight line from nothing at 20 counts (1.24 on the
panel) to the 0.41 of the middle passes: 0.008, 0.011, 0.019, 0.073. Rate: the filmed
instrument's LFO runs 1.3 to 1.7 times faster than the model's between RATE 5 and 6. The
model has the rate of the dry instrument (3.4 Hz at 5); the individual MP3s of the same
patches read 5.2 Hz at 5 and 6.3 at 6 before. Whether that is the instrument or the
slider's course is not known: RATE is one of the sliders whose bytes run another course.

**15 Organ 2** (`onset.py`: the levels of four bands around each onset, averaged). Held,
the recording has 8 to 10 dB more between 1.5 and 5 kHz than the model (-26 to -35 dB
under the peak against -36 to -42), and its click was 6 dB stronger there. Most of the
click was the VCA's control
([The first milliseconds](#the-first-milliseconds-the-vcas-control)); the held tone is
open. Candidates for that: the pulse's width under the LFO, the resonance at 5.2, and
the notes themselves (40 onsets found on the recording, 28 in the render of a score
with 68 notes).

## The LFO: measured further and built

The user chose to measure it and build it (2026-12-21: "Meet en bouw LFO"), and said our
own presets may change with a law when that comes out better, as long as the code gets no
exceptions or fallbacks for them.

`lfo_bank.py` reads every long note of a patch that stands alone, on the recording and
on the model with the same score: the pitch of one partial (or the filter's own line
where it sings), its rate late in the note, and how far it swings in six stretches of
time since the key, so that the LFO's delay is not taken for a shallow LFO. A second
reading without a score follows the strongest line of the separate MP3s of single patches
(`renders/ref/synthmania`).

**Rate.** It runs straight in the cassette's byte on all three sources:

| RATE byte (chart) | Video | Separate MP3 | Second JUNO-60 | 22 Hz x (byte - 23) / 232 |
| ---: | ---: | ---: | ---: | ---: |
| 50 (3) | | | 2.7 to 2.8 Hz (PWM) | 2.56 Hz |
| 61 (4) | 3.97 Hz | 3.52 Hz | 3.72 Hz | 3.60 Hz |
| 67 (4.5) | 4.53 Hz | | | 4.17 Hz |
| 75 (2.5, 5, 5.5) | 5.27 to 5.54 Hz | | | 4.93 Hz |
| 79 (5, 5.5) | 5.81 to 5.84 Hz | 5.25 Hz | | 5.31 Hz |
| 85 (5.5) | 6.46 Hz | | | 5.88 Hz |
| 91 (6) | 7.08 Hz | 6.34 Hz | | 6.45 Hz |
| 95 (6) | 7.52 Hz | | | 6.83 Hz |

The video's instrument gives 0.104 Hz a count, the MP3s 0.094; both lines start at 23
counts. The last column takes the 22 Hz that item 7-1 of the notes trims at the top: it
lies within 2 % of the MP3s and the second instrument and 9 % under the video (an LFO's
trim, not a law). The chart is no help here: 75 counts is charted as 2.5, 5 and 5.5.

Our panel's RATE keeps its law, which is another instrument's slider measured at five
places (`lfo.h`): it has 3.4 Hz at 5 where this line has 9.9. The two sliders disagree
about where a rate lies, not about what the LFO does, so each of the 56 patches has RATE
at the place where our panel gives its byte's rate (`rewrite_lfo.py`, a one-off): about a
unit above the chart, Trumpet from 2.5 to 5.75. No code for it, only numbers in
`presets.cpp`.

**Depth.** Late in a note, each way, with the delay over:

| Patch | Slider, counts | Recording | Model before | Model now |
| --- | ---: | ---: | ---: | ---: |
| 42 Trumpet | DCO 23 | 1.8 cents | 3.7 | 2.6 |
| 46 Clarinet | DCO 25 | 4.4 (MP3 4.9) | 8.5 | 4.7 |
| 47 Oboe | DCO 31 | 10 | 9.3 | 9.0 |
| 41 Violin | DCO 39 | 17.7 (MP3 17.5) | 14.3 | 17.4 |
| 64 Space Harp, no delay | DCO 39 | 19 to 20 | 13 to 16 | 15 to 18 |
| 74 Effect Sound 3, the filter's line, end to end | VCF 22 | 39 and 48 | 220 | 60 |

`panel_laws::lfoDepth` is now nothing up to 20 counts of the memory (1.24 on the panel),
a straight line from there to the 0.41 of the middle, and straight to the full depth,
which is reached where the memory is full (9.46). It was a square up to the middle. The
dry instrument's readings at 5 and 10 are untouched (187 against 194 cents and 454 against
456, end to end); at 2.5 the cutoff now sweeps 0.9 octave where that instrument read 0.7
by hand and 0.8 to 0.9 by the fundamental's level, and at 7.5 4.9 where it read 4.5.

Our own eighty were moved along the new line to the depth they had (19 values, such as
Vibrato Lead 2.2 to 1.97 and Bright Strings 1.4 to 1.53): rendered before and after, 62
are the same to the sample and the largest change in any third-octave band is 0.05 dB.
Nothing in the code knows about them.

**What it does to the 47 ranked clips.** Nothing the distance sees, as expected: mean
0.1000 to 0.1003, median 0.0940 to 0.0892, 20 closer and 6 further than before the core.
The listening page (`renders/video/built/index.html`) now writes the LFO's rate and the
vibrato's depth under a patch's numbers where long notes allow a reading, recording
beside model.

**Left.** The video's instrument runs 9 % faster than the model now does (7.1 against
6.5 Hz on Violin). 74 still moves 60 cents where the recording moves 39 to 48, and its
line stands 0.13 to 0.24 octave lower on the recording. Trumpet's 1.8 cents is one note.
Patches with the LFO on the pulse width alone (12, 13, 15, 16, 58) give a rate from the
level but no depth.

## The first milliseconds: the VCA's control

The user, on the listening page: "In Organ 2 het origineel heeft iets pluckys wat onze
mist". The model's VCA followed its control through 12k and 0.22 uF (R45, C9: 2.64 ms) in
both positions of the ENV/GATE switch. The CPU board (PDF p. 3) has that capacitor in the
GATE path only:

- **ENV.** The envelope reaches TR6's emitter through R44 and R43 (27k and 10k). TR6's
  base is at ground, so the emitter is a fixed point and C9, which hangs on it through
  R45, takes no part. Nothing slows the envelope.
- **GATE.** TR8 takes the envelope away and TR7 charges C9 through R47 (5.6k), while C9
  feeds the emitter through R45: it charges with the two side by side, 0.84 ms. With the
  key up it empties through R45 alone, 2.64 ms.

Built that way (`Voice::render`, the figures in `Engine::prepare`; a test holds both
positions to these times). What it does:

| From silence, a tenth to nine tenths of the level above 1 kHz (`rise.py`) | Recording | Before | Now |
| --- | ---: | ---: | ---: |
| 55 Popcorn (ENV), 28 notes | 1.17 ms | 4.17 ms | 0.96 ms |
| 15 Organ 2 (GATE), 25 notes | 2.06 ms | 2.52 ms | 2.26 ms |
| 15 Organ 2, a tenth to half | 0.85 ms | 1.42 ms | 0.77 ms |
| 14 Organ 1 (GATE), a tenth to half, 16 notes | 1.55 ms | 3.71 ms | 0.56 ms |

| Third-octave shape of the first 120 ms after every key, error in dB (`onset_bank.py`) | Before | Now |
| --- | ---: | ---: |
| 14 Organ 1 | 5.57 | 3.34 |
| 15 Organ 2 | 4.94 | 3.20 |
| 16 Organ 3 | 3.47 | 2.31 |
| 23 Celesta | 3.08 | 1.28 |
| 55 Popcorn | 3.24 | 0.79 |
| 62 Effect Sound 1 | 4.52 | 2.19 |
| 26 Harpsichord 2 | 1.66 | 1.26 |
| 11 GATE patches, mean | 2.63 | 2.12 |
| 35 ENV patches, mean | 2.95 | 2.67 |

Further 37 Xylophone (1.54 to 1.91) and 42 Trumpet (4.99 to 5.37); the others move less
than 0.2 dB. The distance of the 47 ranked clips on the listening page goes from a mean of
0.1003 to 0.0994 and a median of 0.0892 to 0.0882 (23 closer and 4 further than the
chart, by more than 0.01): that measure hardly sees the first milliseconds. The dry takes of the other instrument say the same: ATTACK, DECAY and
RELEASE at 0 read 2, 4 and 3 ms there and 5, 8 and 7 ms in the model before; now 2, 3
and 3 ms ([against-the-instrument.md](against-the-instrument.md)).

All 136 presets were rendered before and after (`renders/before-vca`): the level of a
held chord is the same (0.00 dB with GATE, +0.01 dB mean with ENV, largest 0.58), and
none comes over full scale. What changes is the first milliseconds of sounds with
ATTACK near 0: their peaks are higher (38 Glockenspiel +4.2 dB, our Noise Hit +4.0,
Pluck +1.9) and the click of the filter's envelope is no longer rounded off.

**Left.** The organs' clicks still differ from the recording. The next section says
how, what it is not, and what was tried.

## The organs' click, and how the envelope reaches the filter

The user, after the VCA's control was built: "Zoek rest uit". The cause was not found.
What the difference is, was.

**What differs.** The measure used first (the brightest half percent above 4 kHz,
`burst.py`) is led by chords, whose keys the recording staggers by 7 to 20 ms and the
score puts on a 20 ms grid, so it reads the playing as much as the sound. The spectrum
of the first 2.5 ms of three chords of Organ 2, against the level of the held note
(`clickspec.py`, kept with the session's scripts):

| Band (Hz) | 500-1000 | 1000-1500 | 1500-2000 | 2000-3000 | 3000-4000 | 4000-6000 | 6000-9000 | 9000-14000 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Recording (dB) | -11.8 | -18.3 | -20.7 | -16.9 | -17.1 | -24.2 | -37.9 | -44.8 |
| Model (dB) | -10.8 | -20.3 | -23.0 | -29.5 | -29.2 | -31.6 | -33.4 | -35.5 |

The instrument's click is a short tone at 2 to 4 kHz with little above 6 kHz; the
model's is a spike that is flat to 14 kHz, 12 dB weaker at 2 to 4 kHz and 4 to 9 dB
stronger above 6 kHz. On the two notes of Organ 2 that start alone (keys 62 and 66, at
3.30 and 3.63 s of the clip) the recording holds -18 to -25 dB between 1 and 3 kHz for
about 3 ms, and as long again where the chorus's copy arrives, and then falls 10 dB a
millisecond in every band at once; the model stands at -15 dB in every band in its
first millisecond and falls 10 to 15 dB a millisecond from there. In the filter's
terms: on the instrument the cutoff goes to about 4 kHz and stays 2 to 3 ms, in the
model it goes to 8 kHz and more and is back within a millisecond. That is what every
earlier fit was after (ATTACK 1 to 1.5, DECAY 1.5 to 2, or ENV 3 with DECAY 2 in place
of the patch's 0, 1 and 3.9).

**What it is not.**

- A lag between the envelope and the filter. The schematic has no capacitor from the
  envelope's multiplexer (IC32) through the depth VCA (IC23), the mixing amplifier
  (IC20, 33k with 10 pF) and the demultiplexer (IC47) to the IR3109, other than the
  4.7 nF that holds each filter's sample. Item 10 of the notes shows the six
  envelopes on that line (TP7) side by side at 50 us a division, so each filter gets
  a new sample every third of a millisecond or so. On the recording the whistle of 78
  Synthesizer Drum is at its top within half a millisecond of the sound, and that of
  72 (inverted) at its bottom within 2 ms.
- Stairs in the filter's control. The whistles of 72 and 78, which have no chorus, move
  smoothly at a reading every quarter millisecond. The glitches seen earlier in 75 UFO
  are beats between the whistle and the chorus's copy of it.
- The chorus. Left minus right is silent for the first 2 to 3 ms of a note: the click
  is dry, and the copy that follows is as strong as the chorus's fit gives.
- The envelope's fastest times. The dry takes of the other instrument, read every
  quarter millisecond above 2.5 kHz (`dryfast.py`): DECAY 0 falls 17 dB a millisecond
  (model 23), RELEASE 0 14 dB (model 23), ATTACK 0 is up within a millisecond on
  both. The model's two fast ends are 1.4 and 1.6 times too quick, a time constant of
  0.4 ms where the instrument has 0.5 and 0.6. Left alone: it is a fifth of a
  millisecond.
- ATTACK. The cassette has byte 26 to 31 where the chart prints 0, and Popcorn's rise
  on the recording (1.2 ms) says that byte is the model's ATTACK 0.
- The VCA, the place of FREQ, the engine's own control rate and the oscillator's phase
  at a key, as before.

**What came out of it: the depth VCA bends the envelope.** The envelope does not reach
the filter as it is. On the panel board (PDF p. 23) it enters IC23, a BA662, through R140
(75k) over 470 ohm, a division by 160 and nothing to straighten it, so the amplifier's own
curve bends it: tanh(g e) / tanh(g), with g = 1.2 for an envelope of 10 V. The 10 V is an
estimate: the notes print no figure (item 10 has the oscilloscope at 2 V a division). The
top of the envelope is flattened, and half an envelope gives 0.64 of the depth. Tried
first with nothing else changed (`bend_bank.py`, the measure of `onset_bank.py`, 46
patches):

| g | 0 (straight) | 0.8 | 1.2 | 2 | 3 |
| --- | --- | --- | --- | --- | --- |
| First 120 ms (dB) | 2.54 | 2.55 | 2.64 | 2.99 | 3.44 |
| Rest of the notes (dB) | 3.46 | 3.12 | 3.00 | 3.49 | 4.13 |

The gain is in the patches with much ENV and SUSTAIN part way: Brass, Phase Brass, Piano
1, Clavichord 1, Trumpet, Tuba, Wah Brass and Reed 1 go from 9.2 to 5.6 dB (both parts
added), and more ENV instead does not get them under 7.9. The whistle of 78 Synthesizer
Drum, whose pitch is the cutoff and whose level is the envelope, is weak support: five
notes could be read, three gave g 0.9 to 1.4, one 3.1 and one nothing usable
(`transfer.py`).

**VCF ENV without its toe.** The toe (nothing under 24 counts, back on the straight line
at 100) was fitted with a straight envelope. Every patch with ENV up was rendered over a
run of depths on both instruments (`depth_curves.py`, 36 and 25 patches, the organs left
out) and the laws were read off those curves (`depth_laws.py`, `depth_fine.py`):

| | First (dB) | Second (dB) | Hellinger |
| --- | ---: | ---: | ---: |
| Straight envelope, the toe (as it was) | 3.10 | 5.40 | 0.1018 |
| Straight envelope, one line from 20 counts | 3.33 | 5.42 | 0.1011 |
| Bent, the old toe | 2.87 | 5.29 | 0.0982 |
| Bent, the best law with a knee (24, meets at 190) | 2.66 | 4.94 | 0.0915 |
| **Bent, one line from 20 counts (built)** | **2.79** | **4.93** | **0.0926** |
| Bent, one line from 24 counts | 2.85 | 4.87 | 0.0913 |

With the bend in place the knee has nothing left to do: the toe was making up for the
bend. The start is at 19 to 23 counts (10 to 90 % when the patches are drawn again at
random). It is put at 20, where the LFO's depths start, because the two have the same
circuit: the depth is the control current of a BA662 behind a transistor with its base at
ground (TR36 for ENV, TR34 for the LFO), which passes nothing until the slider's voltage
opens it. One constant, `panel_laws::depthStart`, serves both. Among straight lines the
strength of the bend is best at 1.2 on the second instrument (5.42, 5.06, 4.93 and 5.14 dB
at g 0, 0.8, 1.2 and 1.6) and flat from 1.2 to 1.6 on the first (3.33, 2.97, 2.79, 2.82).

**Built** (the user: "Bouw afvlakking"). `vcf_panel::bentEnvelope` in `voice.h`, used where
the envelope enters the cutoff in `Voice::render`, for ENV 2 as well; velocity and the
polarity act on the depth, after the bend. A test holds half an envelope to 0.64 of the
depth either way up.

- The 47 ranked patches go from 0.0994 to 0.0907 on the benchmark's distance (median
  0.0882 to 0.0803). By more than 0.005, 18 are closer and 1 is further; by more than
  0.01, 7 and none: Funny Cat 0.282 to 0.057, Trumpet 0.067 to 0.029, Clavichord 1 0.143
  to 0.119, Brass 0.089 to 0.071, Horn 0.045 to 0.030, Reed 1 0.088 to 0.075, Piano 1
  0.128 to 0.117. Funny Cat's ENV had been the open question of this page.
- Over all patches the first 120 ms read 2.54 to 2.41 dB and the rest 3.46 to 2.87 dB.
  On the second instrument Funny Cat is 4.3 dB closer, Wah Brass 2.9, Trumpet 2.5 and
  Brass 2.1; Reed 3 is 1.4 dB further and Reed 1 1.3. Reed 1 is further on the first one
  too (1.4), and Mysterious Invention (1.5).
- The dry instrument does not settle it. Its ENV 5 at FREQ 2.5 has the third harmonic at
  -17.6 dB at its highest and -39.9 dB held (`dry_env.py`). With FREQ 0.9 lower the model
  now reads -18.6 and -39.1, both ends at one setting, which the straight envelope did at
  none (-15.7 and -43.2 there). But the takes without ENV ask for 0.45 lower, and there it
  reads -13.9 and -32.0, held further off than before (-37.4).
- Our own presets and the default panel had ENV moved to where each comes closest to its
  old sound (`own_env.py`: 1.86 dB off untouched, 0.68 dB moved, mean of the frames'
  third octaves). Eight that ENV alone did not bring back had FREQ and DECAY moved too
  (`own_env2.py`: Slow Sweep, Twilight Swell, Reverse Glow, Squelch Pluck, Laser, Slide
  Bass, Talking Bass, Slow Opener); they stay 1.2 to 3.1 dB off, because a bent envelope
  opens sooner and closes later. The level of a held chord moves by +0.01 dB in the mean
  (largest 0.93); the originals by +0.27 (Clavichord 1 +2.4). No peak passes 0.47.

It does nothing for the organs' click. `renders/video/bend/index.html` has the recording,
the engine before and the engine now (`listen_env.py`).

**Left for the click.** Something keeps the instrument's filter near 4 kHz for 2 to
3 ms on a GATE patch with DECAY at byte 0 to 24 and SUSTAIN at 0, and none of the
recordings shows that corner of the envelope with the VCA at ENV. One dry take of
Organ 2's panel on an instrument, a single low note, would show the cutoff's course
directly.

## The scores

Blink 0.11.16 (Mercurial Tones) was run over `clean.wav` as an independent check. It has
no MIDI output; the notes were read from its saved state through REAPER
(`renders/video/blink/README.md` has the steps).

- 2437 notes against 2217. 1231 the same, 625 an octave apart (Blink follows the sub
  oscillator; every such clip has SUB at 4.5 or more), so the octaves of the scores stand.
- The scores miss repeated strikes: a held note where the key was struck again. Blink
  hears 417 of them in 38 clips.
- Blink is not usable on 66, 68 and 71 to 78 (filter-only, noise, resonant LFO).

The benchmark's scores were replaced on that ground (2026-12-21, the user's choice). The
second version keeps every key and release of the first and splits a held note at a
strike Blink hears, but only where the recording shows it: the energy in that note's
first six harmonics rises 6 dB or more (lowest 10 ms frame in the 120 ms before, highest
in the 100 ms after). 317 of the 417 pass, in 37 clips; 66, 68 and 71 to 78 are
unchanged. `renders/video/deepdive/merge2.py` builds them; the first version and its
results are in `renders/video/scores-v1/`.

| 47 ranked clips | First scores | Second |
| --- | ---: | ---: |
| Spectral distance, mean / median | 0.1329 / 0.0954 | 0.1322 / 0.0947 |
| Frame cosine, median | 0.902 | 0.912 |
| Envelope correlation, median | 0.810 | 0.820 |
| Onset correlation, mean | 0.201 | 0.224 |

Envelope correlation rises by more than 0.01 in 14 clips (most in Harpsichord 2, 0.831 to
0.925, where nearly every note was a repeat) and falls by more than 0.01 in 6 (Strings 1
and 3, Bass 2, Pizzicato 1, Phase Combination, Reed 2; the largest fall is 0.022). The
spectral distance of the outliers does not move (English Horn 0.666, Funny Cat 0.467,
Oboe 0.375, Clavichord 2 0.317 to 0.322): they do not come from the MIDI.

## Open

- The LFO's rate along our own panel: the law is one instrument's slider at five places,
  and the cassette's line (22 Hz x (byte - 23) / 232) says a slider of the factory
  patches reaches a rate about a unit sooner. Which of the two a JUNO-60's panel does is
  not settled; a recording of RATE at known places on a second instrument would.
- The LFO's DELAY from the cassette: its byte runs another course along the slider.
- A measure for the first 50 ms of a note on the listening pages, beside the distance
  and the LFO's reading (`onset_bank.py`, `rise.py` and `burst.py` read it, by hand).
- The organs' clicks: a tone at 2 to 4 kHz of 2 to 3 ms on the recording, a spike under
  a millisecond in the model; cause not found ("The organs' click" above).
- The envelope's voltage, which sets how far the depth VCA bends it: 10 V is assumed.
  A scope on TP6 of any JUNO-60 would tell.
- DECAY and RELEASE at 0 are 1.4 and 1.6 times quicker than on the dry takes.
- 15 Organ 2: why its held tone is brighter on the recording.
- What test program 84 holds for FREQ. A dump of the ROM, or one self-oscillating note
  from a trimmed instrument with FREQ at a known byte, would turn the half octave from a
  measurement into a reading. The whistle of 74 stands 0.13 to 0.24 octave lower still.
- The inverted side of VCF ENV (seven patches): Space Sound 1 comes closer with the bent
  envelope, Mysterious Invention and Effect Sound 2 go further.
- PWM's manual law above 6.
- The envelope's times from the cassette: their bytes run
  another course along the slider (decay reads close to 2 ms times e to the power of
  0.037 a count), so they need a law in the byte before they can leave the chart.
- SUSTAIN, SUB and NOISE are straight along the panel in the model and have no dead
  travel; their values in the 56 patches are places on the panel all the same.
- The second instrument's 29 patches are short turns with automatic notes. They settle
  which way a patch is off, not a law to two decimals.
- The chorus's tone above 1 kHz: chorus-off patches want the filter about 0.3 unit lower
  than chorus-on patches, which may be the delayed copy being too dull. Not measured.

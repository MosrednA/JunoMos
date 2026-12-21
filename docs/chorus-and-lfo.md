# Chorus board, LFO and bender

What was read from the Service Notes for everything after the six voices and for the
modulation, what it became in the model, and what is still a guess. Code: `output.h` (HPF,
level VCA), `chorus.h` and `chorus.cpp`, `lfo.h`, and the wiring in `engine.cpp`. The filter
has its own page, [filter.md](filter.md).

Pages are PDF pages: 5 is the chorus board, 23 and 25 the panel boards, 17-19 the adjustment
procedure (printed 23-25).

## Signal path

```
six voices, summed -> HPF -> level VCA -> +-> left  = direct + delay line 1
                                          +-> right = direct + delay line 2
```

## HPF (p. 5)

The switch puts one of three capacitors in series, in front of 470k to ground and 33k into the
VCA: one capacitor, 6 dB per octave.

| Position | Capacitor | Corner from the parts | In the model |
| --- | --- | --- | --- |
| 0 | none (only the 10 uF coupling) | 0.5 Hz | 10 Hz |
| 1 | 0.022 uF | 235 Hz | 250 Hz |
| 2 | 0.01 uF | 516 Hz | 551 Hz |
| 3 | 0.0047 uF | 1098 Hz | 1172 Hz |

The parts' corners assume the VCA's input is a virtual ground. Recordings of an instrument
([against-the-instrument.md](against-the-instrument.md)) read 250, 555 and 1173 Hz: all three
6.7 % higher, so the model takes the capacitors' ratios at that height. The same recordings
lose their low end sooner than the coupling capacitors of the notes add up to: a 55 Hz pulse
sags as one corner at 13.7 Hz would make it. Which part does that is not known; the model puts
the missing 10 Hz at position 0.

Which position of the switch is the one without a capacitor is taken as 0, the bottom. A
literal reading of the address legend beside IC5 would swap positions 0 and 1, but the CPU sits
between the panel switch and that address, so the legend does not settle it. Position 0 flat
is how the instrument is known to behave.

## Level VCA (p. 5)

VCA LEVEL reaches the uPC1252 as a voltage between +39 mV and -90 mV. Read as a differential
pair that steers the signal current, that gave a gain of 0.97 at 10, 0.73 at 5 and 0.19 at 0:
14 dB, most of it in the lower half. Both that the slider's voltage runs from 0 to 5 V and the
chip's inner circuit were guesses, and recordings of an instrument
([against-the-instrument.md](against-the-instrument.md)) say otherwise: 9.2 dB down at 0 and
10.3 dB up at 10 against the middle, as good as the same number of dB for every unit. The
model follows that since 2026-12-21: 1.95 dB a unit, with the gain at 7 left where it was
(0.88), so 0.18 at 0 and 1.73 at 10. The slider still never closes, as the chorus adjustment
wants when it sends its test signal through with VCA LEVEL at "approx. 0".

## Chorus (p. 5, oscillator on p. 25)

- **Two lines, one oscillator.** Two MN3009 delay lines get the same signal. One triangle
  oscillator sweeps their clocks, the second one upside down, so one delay grows while the
  other shrinks. Each output amplifier mixes the direct signal (47k) with one line (39k).
- **Rates.** Comparator and integrator with a switched divider: the parts give 2.05 s for I,
  1.22 s for II, 0.104 s for both buttons, and the schematic's own legend says 2 s and 1.2 s
  (its third figure is not readable). The model runs at what recordings of an instrument
  measure (below): 0.513, 0.863 and 9.75 Hz, within the capacitors' tolerance of the parts.
- **Both buttons.** A FET then makes the triangle pass 150k into 1 uF, which leaves 1.7 V of
  the 20 V p-p (legend: 1.6 V) and rounds it: a fast, shallow wobble. Both lines then move
  together, not against each other: the recordings show it (below), which is why this mode is
  heard as mono. How the board does that could not be read from the scan.
- **Filters.** Before and after each line the same two emitter-follower stages: 9.7 kHz with a
  Q of 0.55, then 10.4 kHz with a Q of 1.29. The direct signal does not pass them, so the
  delayed copy is duller than the direct sound. Into each line: C6 (0.1 uF) onto R14 (100k) to
  the bias trimmer, a high-pass at 16 Hz, then R15 and C7, a low-pass at 7.2 kHz.
- **Clock.** A line of 256 stages holds 128 samples, so its clock is 128 over the delay: 85 kHz
  at the shortest and 24 to 25 kHz at the longest. The model samples its input at that clock and
  gives each sample out as a step one cycle long, whose mean loses the top as sin(x)/x does: the
  copy grows duller as it lags further. This runs at four times the host's rate (twice from
  88.2 kHz, once from 176.4 kHz) and is brought back by the voices' decimator. The half millisecond
  that takes is won back by letting the line take its input in later (`lead`), not by a faster
  clock, so delay and clock are both right.
- **Clipping.** The adjustment (p. 19, VR1 and VR2) feeds a 6 V p-p sine with VCA LEVEL near 0
  and centres each line's bias until the sine is clipped neither at the top nor at the bottom:
  so a line clips, evenly, when driven hard. The model bends what goes into the line with a
  tanh at an estimated level (`clipLevel`): the loudest chord of the panel (six low notes,
  everything on, open filter; it reaches the chorus with peaks of 0.51 at LEVEL 10) loses
  about 1 dB at its peaks in the delayed copy; ordinary playing stays clean. Where the real
  lines clip is a guess; if the instrument is heard to grit sooner, this is the number. The
  analysis of the recordings below also sees the delayed sawtooth come out rounder.
- **Off** takes the lines out; both outputs are then the direct signal.

Measured on the model before the comparison with the recordings, six-note pad, chorus I
against off: 3.3 LU louder, correlation between left and right 0.48 (off: 1.0).

Against the instrument: an analysis of a recording of a JUNO-60
([pendragon-andyh](https://github.com/pendragon-andyh/Juno60/blob/master/Chorus/README.md),
read 2026-12-20) finds 0.513 Hz for I, 0.863 Hz for II and 9.75 Hz for both, with the delay
between 1.66 and 5.35 ms in I and II (stereo) and between 3.3 and 3.7 ms with both buttons
(mono). The rates from the parts are 0.49, 0.82 and 9.6 Hz: 5% slow in I and II, 1% with
both, within what the capacitors' tolerance allows; since 2026-12-20 the model runs at the
measured rates. Its sweep with both buttons, 1.7/20 of the full one, is 3.34 to 3.66 ms.
Measured on the model before that change, one note of Warm Pad with both buttons: 9.56 Hz,
21 cents of pitch p-p, correlation between left and right 0.90 (I: 0.37). The same analysis
found no compander in the schematic and a rounder delayed sawtooth, which agrees with the
clipping above.

### Compared with recordings of the instrument (2026-12-20)

The same folder holds recordings of a JUNO-60: one A2 (110 Hz) through an open filter, sawtooth
and pulse, chorus off, I, II and I + II, 44.1 kHz. They were downloaded to `renders/juno60`
(not in git: not ours) and the model rendered the same note. `tools/chorus_fit.py` reads the
chorus out of such a take: per harmonic, the direct signal and the delayed copy as two
phasors, the delay per millisecond as the one that lines up the copies of all harmonics, and
the copy's gain per harmonic. It explains the takes to 98-100 % of their variation, the
instrument's as well as the model's. Delays below include the filters around the lines
(about 0.12 ms); model and instrument are read the same way.

| | Instrument | Model before | Model now |
| --- | --- | --- | --- |
| Rate I / II / I+II | 0.518 / 0.861 / 9.73 Hz | 0.514 / 0.860 / 9.73 Hz | same |
| Delay I and II, left | 1.63 to 5.21 ms | 1.77 to 5.40 ms | 1.65 to 5.23 ms |
| Delay I and II, right | 1.63 to 5.45 ms | 1.77 to 5.40 ms | 1.65 to 5.46 ms |
| Delay I+II, left / right | 3.29-3.61 / 3.37-3.69 ms | 3.42-3.75 ms both | 3.27-3.60 / 3.38-3.73 ms |
| Left against right delay, I and II / I+II | -1.0 / +0.999 | -1.0 / -1.0 | -1.0 / +0.999 |
| Delayed copy against direct, below 1 kHz | +2.7 dB | +1.1 dB | +2.6 dB |
| Delayed copy, 5-6 kHz | -2.7 dB | -1.1 dB | -2.6 dB |
| Shape of the sweep, I (RMS / half p-p; triangle 0.58, sine 0.71) | 0.60 | 0.60 | 0.59 |
| Shape, I+II | 0.63-0.66 | 0.68 | 0.65-0.67 |
| Hiss, 2-8 kHz, against the note | -61 dB with a button in, none off | none | -61 dB at NOISE 5 |

What changed, from these numbers: each line has its own delay span (`centreSeconds`,
`depthSeconds`), the delayed copy is 1.6 dB louder (`wetLevel`, the line giving 1.14 rather than
the estimated 0.95), it loses its top as a first-order low-pass at 5.2 kHz would
(`lineCornerHz`, which matched the difference to 0.1 dB at every 500 Hz up to 6 kHz), the lines
move together with both buttons in, and NOISE at 5 is the measured hiss. Loudness-matched, the
model's chorus I and I+II then differ from the instrument's by 0.3 dB or less in every band up
to 6 kHz, and the correlation of left and right is 0.21 against 0.21 (I) and 0.95 against
0.97 (I+II). Above 6 kHz the model is 1.2 dB brighter, rising to 3 dB at 20 kHz; it is
that with the chorus off as well, so it is the direct sound or the recording chain, not the
chorus.

Since 2026-12-21 the lines run on their clock (above), which takes part of that top away, so
`lineCornerHz` went to 5.5 kHz. Read again: delay 1.66 to 5.25 ms left and 1.67 to 5.48 ms right,
I + II 3.29-3.61 and 3.40-3.75 ms, the copy +2.6 dB below 1 kHz and -2.9 dB at 5-6 kHz (the
instrument -2.7 left, -3.0 right). How much duller the longest delay is than the shortest is in
[the deep dive](factory-deepdive.md#what-is-still-missing): 1.5 dB at 9 to 11 kHz, 1.6 on the
instrument.

Since the delayed copy is louder, `outputScale` came down from 0.17 to 0.155 to keep the
loudest chord under full scale (see below).

The extras DEPTH and NOISE (`docs/extras.md`) scale the sweep and set the hiss.

Guesses and gaps:

- **How long the lines delay, how loud and dull the copy is, and the hiss**: fitted to one
  instrument's recordings, above. Another instrument will differ within its parts' tolerance.
- **The hiss's level** assumes the recording was made with VCA LEVEL near 7. The hiss is off
  unless NOISE is turned up, so that the plugin is silent when nothing plays.
- **Where the lines clip** (`clipLevel`): an estimate. The recordings are too quiet to show it.
- **The lines' own loss** (`lineCornerHz`) is a fitted low-pass. In a real line the transfer loss
  also depends on the clock; the recordings do not ask for that.

## Output level

`outputScale` in `engine.cpp` (0.142) is set so that the loudest thing the panel does at LEVEL 7
stays under full scale: six low notes with sawtooth, square and sub oscillator through the open
filter and chorus I peak at 0.97. A review found that chord 3.4 dB over with the earlier 0.26;
it went from 0.17 to 0.155 when the chorus's delayed copy was measured 1.6 dB louder, and to
0.142 when the sub oscillator was measured 1.2 dB louder (2026-12-21). One sawtooth voice peaks
near -28 dBFS, a six-note pad sits around -18 LUFS. If it should be louder and an occasional
overshoot on huge chords is acceptable, this is the one number to change. Above LEVEL 7 such a
chord goes over full scale, by up to 5.6 dB at 10.

## LFO (p. 23, items 7-1 to 7-4)

- **Rate.** 22 Hz at 10 (item 7-1, 45 ms). Lower down the slider follows recordings of an
  instrument ([against-the-instrument.md](against-the-instrument.md)): 0.84 Hz at 2.5, 3.42 Hz
  at 5, 11.6 Hz at 7.5, and at 0 a cycle in about half a minute, far under the 0.3 Hz of the
  specification. Until 2026-12-21 it was straight from 0.3 to 22 Hz, because the rate voltage
  enters through a plain resistor; that put 5.7 Hz at 2.5.
- **Shape.** A 20 V p-p triangle, rounded by the amplifier that applies the delay (99 mV on a
  differential pair). The notes draw it as a sine.
- **Two taps.** The pitch and the cutoff get the rounded wave from behind the delay amplifier
  (TP18). The PWM switch is fed from before it (TP17, through R110): a plain triangle that
  neither waits for the delay nor for LFO TRIG. A patch with PWM by the LFO therefore keeps
  moving while the vibrato is still held back.
- **Delay.** One ramp from -12 V to 7 V; the LFO appears at 1 V and is full at 7 V. With DELAY
  TIME at 10 it appears 2 s after a key (item 7-4) and is full at 2.9 s. The ramp starts again
  only when a key goes down with none held. Lower down the slider follows the same recordings:
  6.2 times shorter at 5 (0.32 s before the vibrato appears), 2.4 times at 7.5, 40 times at
  2.5. At 0 it is a thousand times shorter, which is what the circuit gives (15k over a 560 ohm
  posistor onto a transistor pair) and cannot be heard. The recorded instrument takes 2.7 s at
  10; the 2 s of item 7-4 are kept.
- **TRIG MODE at MAN.** The LFO only sounds while LFO TRIG is held, fading in over at most 3.5 s
  from the moment the button goes down. Keys do nothing to it there; whether a key restarts
  that fade in the instrument cannot be told from the schematic. In the plugin the modulation
  wheel past half way holds the button.
- **Depths.** DCO: 228 cents each way at 10, as a recorded instrument reads; p. 14 gives the
  LFO's range as 300. VCF: 3.3 octaves each way at 10 (item 8-7, 40-50 Hz to 4-5 kHz; the
  model reads 40 Hz to 4.0 kHz). Both sliders start late and slowly: nothing under 1.24,
  a straight line to 0.41 of the full depth at the middle, straight after it to the full
  depth at 9.46
  ([against-the-instrument.md](against-the-instrument.md)). Vibrato sits around 1.5 to 2. PWM: the LFO lifted to one polarity,
  so it sweeps between a square and the width the slider sets.

## MIDI

Besides notes: the pitch wheel is the bender lever, the modulation wheel gives a vibrato from
the LFO (an extra, see `docs/extras.md`; until 2026-12-20 it held LFO TRIG past half way), and
the sustain pedal (controller 64) is the pedal in the HOLD jack. All Sound Off (controller 120) silences everything at once, releasing notes and the
chorus lines included; All Notes Off (123) lets the notes go with their release. Reset All
Controllers (121) puts both wheels and aftertouch back at rest and lets the pedal go. Velocity
and channel aftertouch do nothing until TOUCH is turned up (`docs/extras.md`); the instrument has
neither. The plugin reports a tail that follows RELEASE, about 55.2 s with the slider at 10.

## Bender

Lever at full with DCO at 10: 700 cents each way (item 3; the model reads within 1 cent). Half
way up the slider it is far less than half: recordings of an instrument read 124 to 152 cents
at 5, 0.18 of the full bend, which the model follows with a power of 2.45 (one place measured,
so the shape in between is a guess). A whole tone is at 6. The pitch wheel is the lever. How far it moves the cutoff is not in the notes: taken equal to the
LFO's 3.3 octaves at 10.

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

| Position | Capacitor | Corner |
| --- | --- | --- |
| 0 | none (only the 10 uF coupling) | 0.5 Hz |
| 1 | 0.022 uF | 235 Hz |
| 2 | 0.01 uF | 516 Hz |
| 3 | 0.0047 uF | 1098 Hz |

Assumes the VCA's input is a virtual ground. If it is not, the corners are lower.

## Level VCA (p. 5)

VCA LEVEL reaches the uPC1252 as a voltage between +39 mV and -90 mV. Read as a differential
pair that steers the signal current, that gives a gain of 0.97 at 10, 0.73 at 5 and 0.19 at 0:
the slider trims the level over 14 dB and never closes. The chorus adjustment agrees in that it
sends its test signal through with VCA LEVEL at "approx. 0". Guesses: that the slider's voltage
runs from 0 to 5 V, and the chip's inner circuit.

## Chorus (p. 5, oscillator on p. 25)

- **Two lines, one oscillator.** Two MN3009 delay lines get the same signal. One triangle
  oscillator sweeps their clocks, the second one upside down, so one delay grows while the
  other shrinks. Each output amplifier mixes the direct signal (47k) with one line (39k).
- **Rates from the parts.** Comparator and integrator with a switched divider: 2.05 s for I,
  1.22 s for II, 0.104 s for both buttons. The schematic's own legend says 2 s and 1.2 s; its
  third figure is not readable.
- **Both buttons.** A FET then makes the triangle pass 150k into 1 uF, which leaves 1.7 V of
  the 20 V p-p (legend: 1.6 V) and rounds it: a fast, shallow wobble.
- **Filters.** Before and after each line the same two emitter-follower stages: 9.7 kHz with a
  Q of 0.55, then 10.4 kHz with a Q of 1.29. The direct signal does not pass them, so the
  delayed copy is duller than the direct sound.
- **Off** takes the lines out; both outputs are then the direct signal.

Measured on the model, six-note pad, chorus I against off: 3.3 LU louder, correlation between
left and right 0.48 (off: 1.0).

Guesses and gaps:

- **How long the lines delay.** The clock oscillator could not be worked out from the scan.
  The model uses 1.65 to 5.35 ms, moving in a straight line with the oscillator, in line with
  what is commonly reported for the instrument. First thing to trim against a recording.
- **Level of the delayed copy**: 47k/39k times an estimated 0.95 through the line.
- Not modelled: the lines' own hiss, their clipping (the notes trim the bias for symmetrical
  clipping, so they do clip when driven hard), and the sampling at the clock rate. The delay is
  an interpolated delay line at the host's rate.

## LFO (p. 23, items 7-1 to 7-4)

- **Rate.** 0.3 Hz (specification) to 22 Hz (item 7-1, 45 ms), taken as linear in the slider
  because the rate voltage enters through a plain resistor.
- **Shape.** A 20 V p-p triangle, rounded by the amplifier that applies the delay (99 mV on a
  differential pair). The notes draw it as a sine.
- **Delay.** One ramp from -12 V to 7 V; the LFO appears at 1 V and is full at 7 V. With DELAY
  TIME at 10 it appears 2 s after a key (item 7-4) and is full at 2.9 s. The ramp starts again
  only when a key goes down with none held. The slider is taken to span a thousandfold in time
  (15k over a 560 ohm posistor onto a transistor pair): at 7 the delay is 0.25 s, at 5 it is
  gone.
- **TRIG MODE at MAN.** The LFO only sounds while LFO TRIG is held, fading in over at most 3.5 s.
  In the plugin the modulation wheel past half way holds the button.
- **Depths.** DCO: 300 cents each way at 10 (p. 14). VCF: 3.3 octaves each way at 10 (item 8-7,
  40-50 Hz to 4-5 kHz; the model reads 40 Hz to 4.0 kHz). PWM: the LFO lifted to one polarity,
  so it sweeps between a square and the width the slider sets.

## Bender

Lever at full with DCO at 10: 700 cents each way (item 3; the model reads within 1 cent). The
pitch wheel is the lever. How far it moves the cutoff is not in the notes: taken equal to the
LFO's 3.3 octaves at 10.

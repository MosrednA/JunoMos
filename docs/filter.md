# The filter

Status: current
Last verified: 2026-12-21
Verified against: `dsp/tests/vcf_tests.cpp`, `dsp/tests/engine_tests.cpp`, `dsp/tools/calibrate.cpp`

The filter is the centre of this instrument's sound, so it is built from the circuit in the
JUNO-60 Service Notes (first edition, 10 April 1983) and not from another synth's filter. This
page records what was read from the notes, how it became a model, how the model was trimmed and
what is still a guess. The code is `dsp/include/junomos/vcf.h`; the levels around it are in
`voice.h`.

The scan of the notes is not in the repository (`*.pdf` is ignored). Page numbers below are the
printed ones.

## What the circuit is (p. 9, block "VCF")

- Four transconductance stages in one chip (IR3109), each charging 240 pF.
- Every stage input is a summing node with 560 ohm to ground. It receives the previous stage
  through 68k and the stage's own output through 68k. A stage inverts, so the node carries the
  difference between what goes in and what comes out.
- The mixer reaches the first node through 10k (R14), behind a 10 uF coupling capacitor (C5).
- Resonance is a second transconductance amplifier (BA662). Its inverting input takes the filter
  output through 100k (R3), its other input takes the filter input through 47k (R5); both sit on
  1.5k to ground. Its output current goes into the first summing node.
- The output goes through 1 uF (C8) and 56k + a 20k trimmer into the VCA, another BA662.

## What that does to the sound

1. **The stages bend the difference, not the signal.** A stage's differential pair is a tanh of
   its node voltage, and the node carries input minus output. A signal the filter follows stays
   clean; one that is fast for the cutoff, or large, is rounded. That is why this filter is
   smoother than a transistor ladder, which bends every signal that passes.
2. **Resonance adds input.** Through R5 the resonance amplifier sees the input as well as the
   output, so turning resonance up also feeds more input in. The passband falls 7 dB at
   self-oscillation; a plain four-pole loop loses 14 dB. This is the low end the instrument
   keeps with the resonance up.
3. **Input and resonance share one limiter.** Both pass the same tanh in the resonance amplifier,
   so a loud input pushes the resonance down, and that tanh sets the level of self-oscillation.
4. **The first stage is a little different.** Its node is also loaded by the 10k input resistor,
   so its pole sits 4.5 % below the other three.

## The model

Signals are in units of the differential pair's scale (twice the thermal voltage, about 52 mV)
at a stage input. With `g` the integrator gain and `r` the current gain of the resonance
amplifier into the first node:

```
n1 = x + rho * y1 + r * tanh (gamma * x - beta * y4)
n2 = y1 + y2        n3 = y2 + y3        n4 = y3 + y4
dy_i/dt = -w * tanh (n_i)
```

`rho` 0.955, `beta` 1.824 and `gamma` 0.588 follow from the resistors (computed in
`vcf_circuit`, no hand-typed numbers). The small-signal loop resonates at 0.9886 of the
integrator rate and oscillates from `r` = 2.095 (`analyseVcfLoop`).

The four stages and the resonance amplifier are solved together per sample with the trapezoidal
rule and Newton's method, so there is no delay in the loop. The Jacobian is a bidiagonal chain
plus one feedback term and is solved in closed form. The bilinear warp is taken at the resonant
frequency, so the resonance is in tune at every sample rate.

The equations have exactly one solution per sample: each stage's own equation rises with its
output, and the chain's answer falls as the guess for the last stage rises. Plain Newton does
not always find it. With the cutoff far above hearing and RES at 10 a full step throws a stage
across its curve and back, and the note was lost (found in review, 2026-12-20). A step that
makes the equations fit worse is therefore halved until it helps, and a sample that is still
not solved after 40 evaluations is solved by bisection (`solveByBisection`, also the reference
in the tests). In ordinary playing a sample takes two to three evaluations; with FREQ and RES
both at 10 about six.

The voices run at four times the host rate (twice from 88.2 kHz, once from 176.4 kHz), are
summed, and are brought down once by a 90 dB linear-phase low-pass (`decimator.cpp`).

## Trimming it like the instrument

The adjustment procedure (pp. 23-25) with the test patches of table 6 (p. 22) gives numbers to
aim for. `junomos_calibrate` prints what the scope and counter would read.

| Item | The notes | The model |
| --- | --- | --- |
| 5-1 VCA gain | 50 % pulse, filter open: 4 V p-p | pulse swing 0.628 units, the reference for 8-1 |
| 8-1 Resonance | RESO 10, oscillators off: 4 V p-p | `resonanceAtTen` = 2.278 gives 0.629 units |
| 8-2 Frequency | Test program 84 (FREQ 3): 248 Hz | 247.94 Hz (-0.4 cents), with the panel's FREQ at 3.34 |
| 8-3 Kybd offset | C4 unchanged by KYBD | pivot is MIDI note 60 |
| 8-4 Kybd gain | KYBD 10, C6: 992 Hz | 4.00 times the C4 pitch |
| 8-9 Env gain | Test program 93 (FREQ 0, ENV 10): about 30 kHz | 30.3 kHz from the program's FREQ 0; the panel's slider stops a fifth of a unit higher, at 37 kHz |

Because the cutoff is tuned by counting the oscillation at RESO 10, a set frequency means that
pitch. The stages round the oscillation, which slows it: at RESO 10 it sits at 0.9228 of the
small-signal resonance (`selfOscillationPitch`). With the resonance down the peak is therefore
about 1.4 semitones above the tuned pitch.

Measured on the model: the resonance stays within 0.4 cents from 31 Hz to 4 kHz, +5 cents at
16 kHz and +15 cents at 30 kHz. Self-oscillation starts at RESO 9.2.

The six channels differ by fixed trims in `voice.cpp`, as far as the procedure leaves them
apart: with patch 84 they read 247.4 to 248.6 Hz (4 cents either way) and the same swing within
3 %. The resonance trim is the same for all six, because item 8-1 sets each channel to the same
swing and a different resonance moves the pitch as well.

## Switched mixer

The CPU board on printed p. 9 puts D1 and D2 on the same node before C5.
`Engine::readPatch` computes the added conductance relative to the parallel load
of R23, R21, R37 + R24 and the two audio paths through R14 and R5. The noise source
is assumed stiff. `mixer` in `voice.cpp` uses each negative half-wave to switch in
its load, including the oscillator's smoothed edges. Each isolated level already
contains its own load. The correction removes the extra drop on the other sources.
On waking a voice, C5 starts at the mean over the two sub states and both segments
of the saw. The gradual onset of D1 loading from SUB 0 to 2 is an estimate.

This approximates the audio load with fixed resistors. It omits diode thresholds,
source impedance changes and the frequency dependence of C5 in the load calculation.
The coupling high-pass still follows the mixer. See the [bank and calibration trials](factory-deepdive.md#four-stages).

## Still a guess

- **Oscillator level into the filter** (`levels::sawPeak` 0.30). Worked out from the mixer
  resistors, but the loading of the mixer node could not be read exactly from the scan: about
  20 % uncertain. It sets how hard the stages are driven, so it is the first thing to move if
  the filter sounds too clean or too rough.
- **Where the test programs lie on the panel.** The programs of table 6 are in ROM and the
  panel has no relation to them (p. 22). Recordings of two instruments put program 84's
  248 Hz at 3.34 on the panel, 0.55 octave above the panel's own 3 (2026-12-21,
  [factory-deepdive.md](factory-deepdive.md#the-core-where-the-filter-sits)); a third
  instrument is an octave under. A measurement, not a reading of the notes.
- **The cutoff slider's scale** (1.6 octaves per unit). The notes fix FREQ 3 at 248 Hz and say
  FREQ 3.5 centres a sweep of "40-50 Hz to 4-5 kHz", which allows 1.4 to 2.0. It was 1.4 until
  recordings of an instrument read 1.64 (2026-12-21,
  [against-the-instrument.md](against-the-instrument.md)); that instrument's sliders were set
  by hand, so 0.1 either way. ENV followed, from 1.112 to 1.172 octaves a unit, to keep item
  8-9.
- **Resonance slider law.** The amplifier's current was taken as straight in the slider. The
  same recordings show the slider starting slowly: its 2.5 and 5 are the straight law's 0.9
  and 4.05, and from 7.5 up it is straight (`panel_laws::resonance`). The least certain of the
  measured laws: the peak's height also depends on where the cutoff sat, which had to be found
  from the same takes.
- **The noise at the filter input that starts self-oscillation.** (The level and colour of
  NOISE are measured now: `levels::noiseAtTen`, `noiseLowPassHz`.)
- **Pulse and sub oscillator levels** relative to the sawtooth. Item 5-1 trims the VCA so that
  a pulse reads 4 V p-p; it does not say how hard the pulse drives the filter, so the pulse is
  taken as loud as the sawtooth. The recordings agree to 0.4 dB, and gave SUB at 10 its level
  (0.4 dB under the pulse). The paths are read (CPU board, checked on an enlarged crop on
  2026-12-20 after two reviews disagreed): sawtooth through R37 + R24 (15k + 68k); pulse
  through R28 (39k), a diode (D2) and R25 (56k); sub oscillator from TR4, which chops the SUB
  slider's voltage arriving through R30 (33k), through a diode (D1) and R22 (47k); noise through
  R21 (39k); all into R23 (10k) to ground. The diodes make the pulse and sub levels depend on
  control voltages the scan does not give, so both stay estimates.
- **The top.** The recorded instrument loses 3 dB at 18 kHz against the model's filter wide
  open. That is one low-pass behind the voices now (`output_circuit::topCornerHz`); whether it
  is the chip's own bandwidth or the amplifiers behind it is not known.
- **Offsets.** The two halves of a differential pair are never quite equal. Each channel has a
  fixed offset at its four stages, its resonance amplifier and its VCA, drawn with a standard
  deviation of 2 mV, which gives the second harmonic a recorded instrument's whistles have
  ([the deep dive](factory-deepdive.md#what-is-still-missing)). `junomos_calibrate` measures the
  filter without them.
- Not modelled: temperature drift, and component spread beyond the fixed per-voice trims and
  offsets in `voice.cpp`.

## Cost

Six voices at 48 kHz with the chorus take about 10 % of one core (2.0 s for 20 s, measured with
`junomos_render` on 2026-12-21; 1.7 s before the chorus lines ran on their clock), and about 19 % with FREQ and RES both at 10, where the filter
oscillates above hearing and each sample needs more steps. The filter's solve is most of that.
It stops at a step of 1e-6; near the answer what is left is of the order of that step squared.
It has not been optimised further.

Aliasing, measured on C7 with sawtooth and a narrow pulse through the open filter: nothing
between the harmonics above -95 dBFS.

# The extras

What JunoMos has that the instrument does not, and how it behaves. None of it comes from the
service notes: every number here is our own choice. With every control of the extras row as a
new instance has it, the instrument plays and sounds exactly as without them; tests hold the
output to that, sample for sample (`extras_tests.cpp`, the first case, and ENV 2 set as ENV).
When the second set was added (2026-12-20) eleven renders of factory presets and extras were
compared with the build before it: identical to the last bit.

The controls sit in the bottom row, where the instrument has its keys (the
on-screen keyboard was taken out at the user's request, 2026-12-20, to make room). They are
part of a patch and of a preset, unlike HOLD and the arpeggio; only VOICES is not. Code: `Engine::startVoice` and
the functions after it in `engine.cpp`, the glide, velocity, ENV 2, DRIVE's make-up and DRIFT
in `Voice::render`, DEPTH and NOISE in `chorus.cpp`, LFO 2 in `lfo2.h` and `Engine::renderPiece`.

## VOICE

| Control | Parameter | What it does |
| --- | --- | --- |
| ASSIGN POLY / MONO / UNI | `voiceAssign` | POLY is the instrument: each key its own voice, handed out in turn. MONO plays one voice (channel 0). UNI plays all six on one key. |
| VOICES 6 / 8 / 10 / 12 | `voices` | POLY: how many voices are handed out. 6 is the instrument. Dimmed outside POLY. See below. |
| LEGATO | `legato` | MONO and UNI: a key played while another sounds moves the pitch without starting the envelope again. Off, every key starts it from where it is. Dimmed in POLY. |
| PORTA | `portamento` | How long the pitch takes to glide to a new key: 0 jumps, 0.1 is 3 ms, 10 is 3 s, the same factor for every step of the slider, and counted to 1 % of the way left. Works in all three modes. |
| DETUNE | `unisonDetune` | UNI: the six voices are spread evenly, the outer two 2.5 cents per step either way (25 cents at 10). Dimmed outside UNI. Default 3. |
| DRIFT | `drift` | How far the six voices differ, 0 (as the instrument) to 10. See below. |

- **Which key sounds in MONO and UNI.** The last one played. Letting it go returns to the latest
  key still held (or kept by HOLD), with or without a new envelope by LEGATO.
- **Glide in POLY.** Each channel glides from the last key it played itself, so a chord moves
  voice by voice, as on analogue polysynths with a portamento.
- **The pitch stays on the divider.** A key is still the master clock over a whole number; the
  glide and the detune move the pitch from there, like the LFO and the bender. Without them the
  pitch is exactly what it was.
- **UNI level.** Six voices sound where one would. Spread apart they add up in power, so the
  level VCA takes them down by 1/sqrt(6): one key in UNI is about 3 dB above one voice instead
  of 11 dB. A unison of six low notes with everything on stays under full scale at LEVEL 7.
- **Changing ASSIGN** while keys are down stops what sounds and starts the keys that count again
  in the new way (in MONO and UNI that leaves the highest of them).
- **The arpeggio** plays through MONO and UNI one note at a time. Its notes are not all keys that
  were struck, so they play as hard as the last key was.

## VOICES

Built on 2026-12-21 (the user: "doe 1 en 2 ook maar").

- **Not part of a preset.** It says how someone plays and how much their processor can take, so
  stepping through presets leaves it alone, like HOLD. The host's project keeps it.
- **MONO and UNI do not change with it.** UNI is six voices, which its level and DETUNE are set for.
- **The second six channels** have trims, chip offsets and a DRIFT of their own, within the same
  margins as the first six.
- **Level.** A note is as loud as before; more notes together are louder. Twelve low notes with
  everything on and chorus I at LEVEL 7 peak at 0.40 of full scale.
- **Cost.** It grows with the voices that sound: 20 s of twelve voices takes 3.7 s, of six 2.0 s.
- **Turned down while playing,** the channels that are left out let go and ring out.

## DRIFT

The instrument's channels differ only within their trims (`Voice::prepare`), and its DCO keeps
every channel on the master clock's pitch. Players ask for voices that are less alike, heard
rather than noticed, mostly in the filter, the envelopes and the level. With DRIFT at 10:

- **Fixed per channel:** cutoff up to 0.15 octave apart either way, envelope times up to 12 %,
  level up to 0.7 dB; three different orders over the six channels, so none is the brightest,
  slowest and loudest at once.
- **Wander:** pitch and cutoff move on their own, noise through a low-pass with a time constant
  of 1.5 s, one standard deviation 1.5 cents and 0.04 octave. Small, since the pitch is the
  stable part of a DCO.

Scaled in a straight line below 10. A six-note chord at 10 is within 1 dB of the level at 0.

## LFO 2

Built on 2026-12-21; the user asked for a second LFO "met songtempo en vrij koppelbaar via
dropdown". One for all voices, pointed at one thing.

| Control | Parameter | What it does |
| --- | --- | --- |
| TO | `lfo2Target` | What it moves, see the table below. |
| WAVE | `lfo2Wave` | SINE, SAW UP, SAW DOWN, SQUARE, or RANDOM: a new value every cycle. |
| CLOCK | `lfo2Clock` | INT is its own RATE. The others make a cycle last 4, 2 or 1 bars, 1/2, 1/4 dotted, 1/4, 1/4 triplet, 1/8 dotted, 1/8, 1/8 triplet, 1/16 or 1/32 of the host's song. |
| RATE | `lfo2Rate` | 0.05 Hz at 0, 1 Hz at 5, 20 Hz at 10, the same factor for every step. Dimmed while CLOCK is not at INT. |
| DEPTH | `lfo2Depth` | How far. 0, the default, is nothing. |

| TO | At DEPTH 10 | Scale of DEPTH |
| --- | --- | --- |
| CUTOFF | 4 octaves each way | straight |
| RESONANCE | half of RES each way, inside its range | straight |
| PITCH | an octave each way | squared: 5 is 3 semitones, 1 is 12 cents |
| PULSE WIDTH | from the width the panel gives to a needle, one way | straight |
| VOLUME | from the panel's level to silence, one way, before the chorus | straight |
| PAN | from side to side, behind the chorus, at the same power everywhere | straight |
| LFO RATE | the first LFO's speed, 2 octaves each way | straight |

- **On the song.** The place in the wave follows from the place in the song, so a cycle starts on
  its line, a jump or a loop lands right, and RANDOM draws the same values each time the song
  plays. SINE, SAW DOWN and SQUARE are at their highest on the line, SAW UP at its lowest (on
  VOLUME that is the pumping of a side chain). A bar counts four quarter notes, whatever the
  time signature. With the song stopped it runs on at the song's tempo.
- **It never stops.** No key starts it over, and it has no delay.
- **Jumps are rounded** over 2 ms, so SQUARE on VOLUME or PAN does not click.
- **Choosing another target** fades the old one out and the new one in over a few milliseconds.
- The first LFO, its delay and the modulation wheel are as they were.

## VCF

| Control | Parameter | What it does |
| --- | --- | --- |
| DRIVE | `vcfDrive` | How hard the mixer drives the filter: 5 is the circuit as read (`levels::sawPeak` and the others), 0 a quarter, 10 four times (12 dB either way). |
| ENV 2 | `env2On` | Gives the filter an envelope of its own. On, the filter and PWM in its ENV position follow ENV 2, and the panel's ENV is left to the VCA. Off, the filter follows ENV, as on the instrument. |
| A D S R | `env2Attack`, `env2Decay`, `env2Sustain`, `env2Release` | ENV 2's times and level, on the same scales as ENV's. Dimmed while ENV 2 is off. |

- **DRIVE and the filter.** The stages bend only the difference between what goes in and what
  comes out (`vcf.h`), so an open filter follows a loud signal and hardly bends it. DRIVE is
  heard where the filter has to work: with a low cutoff or resonance a resonant bass at 10 got
  1.5 dB more body and 6.5 dB less on top (loudness-matched), and the resonance gave way, as an
  OTA filter driven hard does.
- **Level.** The filter's output gives back half of DRIVE's change in dB
  (`driveMakeupPower`): DRIVE at 10 is 6 dB louder on an open filter, at 0 6 dB quieter.
  Giving all of it back would keep the level, but a self-oscillating filter, which DRIVE does
  not touch, would then be 12 dB louder at 0; at half it is 5.6 dB. With DRIVE above 5 turn
  LEVEL down for big chords.
- **ENV 2 with the switch's other settings.** The VCF's ENV slider and its polarity switch, VEL
  ENV and the velocity all work on whichever envelope the filter follows. ENV 2 starts and
  releases with every key, also while it is off, so switching it on mid-note picks it up where
  it is.

## CHORUS

| Control | Parameter | What it does |
| --- | --- | --- |
| DEPTH | `chorusDepth` | How far the delay lines are swept, in all three modes: 10 is the circuit, 0 holds each line at its middle delay (a plain doubling). Changes glide over 30 ms, so it does not click. |
| NOISE | `chorusNoise` | The lines' hiss, only while a chorus button is in. 0 none (default), 5 the instrument's as measured on recordings (about -90 dBFS RMS; 61 dB under a sawtooth on A2 at LEVEL 7), 10 four times that. |

Both are dimmed while neither chorus button is in. The rest of the chorus, its rates and the
lines' clipping, is the instrument as read: `docs/chorus-and-lfo.md`.

## TOUCH

| Control | Parameter | What it does |
| --- | --- | --- |
| VEL VCA | `velocityVca` | How much the velocity sets the level: the gain is `1 - amount * (1 - velocity)`, so at 10 a key struck half as hard is 6 dB softer. |
| VEL ENV | `velocityVcf` | The same for the filter envelope's amount (ENV), not for the cutoff: a soft key sweeps less far, but over the same time. |
| AFTER VCF | `aftertouchVcf` | Channel aftertouch opens the cutoff: at 10, pressed all the way, by three octaves. |

## The modulation wheel

BENDER shows where it stands, at MOD, and the mouse can turn it there (2026-12-21).

Vibrato, as deep as the wheel is turned: all the way is 50 cents each way, a quarter tone. It
takes the LFO's wave and RATE, from before the LFO's delay, so it does not wait for DELAY TIME
or LFO TRIG: the hand decides. With the wheel at rest it adds nothing. The user picked this on
2026-12-20 over the earlier meaning, where the wheel past half way held LFO TRIG; LFO TRIG is
now the button beside the bender only.

## The arpeggio's RAND

A fourth position of MODE, also ours: `docs/arpeggio-and-hold.md`.

## In the factory presets

The first 64 presets were written before the extras. On 2026-12-21 the user asked to bring
them up to date; nothing here was tuned by ear yet.

- **Given to presets that were there** (`presets.cpp`): MONO for the leads and most basses
  (Classic Bass, PWM Bass and Saw Lead stay POLY, for chords), with a glide on some (PORTA 3.5
  to 5, 30 to 95 ms) and LEGATO off for the ones that should start every note (Pluck Bass,
  Punch Bass, Wah Lead); velocity for keys, plucks and brass (VEL VCA 2 to 5, VEL ENV 2 to 6;
  not for Harpsichord, the organs and Arp Pluck, whose arpeggio would follow the last key);
  aftertouch on a few brass sounds, leads and Warm Pad; DRIFT 2 to 4 on the warm pads and the
  strings. A key struck as hard as possible plays as it did before the velocity was added.
- **DRIFT on twenty more** (2026-12-21): 5 on the pads and brass that had none, 3 on keys and
  plucked strings. The user heard none, half of this and this, and after first keeping the
  half chose this one ("doe die dubbel drift maar"). 5 moves a channel's cutoff by up to 0.08
  octave either way, more than the 0.05 between channels that the recordings of the
  instrument allow: a choice of taste. `renders/video/drift/index.html` (made by `make.py` beside it) plays nine
  of them without, with half of it, and as built (C).
- **Sixteen built on the extras**, at the end of the list: Unison Lead, Wide Stack, Unison
  Bass and Detuned Brass (UNISON); Glide Lead and Theremin (MONO with a long glide); Slide
  Bass, Talking Bass and Growl Bass (MONO with velocity, ENV 2 or DRIVE at 10); Plucked Pad and
  Slow Opener (ENV 2: the filter plucks under a held level, or opens long after it); Touch
  Piano and Glass Bells (velocity; DRIVE at 2 for a clean ring); Overdrive Organ (DRIVE 9.5);
  Tide (LFO at 1, a wave in 9 s, DRIFT 5) and Worn Strings (DRIFT 8, the chorus's hiss at the
  instrument's level, DEPTH 7). They also use the ends of the sliders that the older ones did
  not: releases of 8 and more, the slow LFO.
- **Twelve on LFO 2 and ENV 2** (2026-12-21), after the instrument's 56 so that no number
  moves. On the song's tempo: Gated Pad, Dotted Pulse, Four Bar Sweep, Panned Keys, Random
  Sixteenths, Triplet Wobble, Pumping Bass, Spinning Organ (LFO RATE, two bars up and down)
  and Resonant Tide. On ENV 2: Late Brass (the filter opens after the note), Struck Strings
  (it closes under a held level) and Cloud Bank (long tails, for 12 VOICES; a preset cannot
  set VOICES itself).
- **Level** (2026-12-21). VCA LEVEL was set from a measurement: a chord of four (one key for
  MONO and UNISON) at velocity 0.79, K-weighted, the loudest 125 ms, which is fairer to
  plucks than the usual 400 ms. The aim is -22 dB; the instrument's own patches have their
  median at -24.5 and were left alone. Init Saw, the default panel, was left alone too.

  | | Before: quietest, median, loudest | After |
  | --- | --- | --- |
  | POLY, our 80 | -36.0, -22.6, -15.9 dB | -30.9, -22.0, -21.8 dB |
  | MONO and UNISON, our 80 | -40.5, -30.0, -22.4 dB | -37.1, -29.0, -21.9 dB |

  Pads went down by up to 6 dB. Plucks and most basses stand at LEVEL 10 and are still
  quieter: one voice through a low filter has no more to give. Rubber Bass, Acid Bass and
  Pluck Bass, the quietest, got DRIVE 7.5 as well, about 2.5 dB. The highest peak of a chord
  of four at full velocity is -9.9 dBFS.
- **Not in the 56 patches of the instrument's memory** (the tag JUNO-60): they use no extra,
  and a test holds them to it.
- **Tags.** Mono, Unison and Velocity say what a preset asks of the hands; a test holds every
  factory preset to them (`preset_tests.cpp`). A preset whose only extra is aftertouch or
  drift has no tag for it.
- **Checked by measurement:** velocity 1.0, 0.5, 0.2 on Touch Piano gives 0, -4.5, -9.3 dB
  and a centre of gravity of 990, 700, 490 Hz; Tide's cutoff goes round in about 9 s; Slow
  Opener's filter is open after 3 s; Worn Strings leaves -94 dB of hiss after the release.

## Where the ideas came from

The ideas research (see `docs/ideas.md`) asked for velocity to level and to the envelope amount,
off by default; aftertouch came along with it. Polyphonic aftertouch is not read.

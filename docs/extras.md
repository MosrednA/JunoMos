# The extras

What JunoMos has that the instrument does not, and how it behaves. None of it comes from the
service notes: every number here is our own choice. With every control in VOICE and TOUCH as a
new instance has it, the instrument plays and sounds exactly as without them; a test holds the
output to that, sample for sample (`extras_tests.cpp`, the first case).

The controls sit in the bottom row, where the instrument has its keys (the on-screen keyboard
was taken out at the user's request, 2026-12-20, to make room). They are part of a patch and of
a preset, unlike HOLD and the arpeggio. Code: `Engine::startVoice` and the functions after it in
`engine.cpp`, the glide and velocity in `Voice::render`.

## VOICE

| Control | Parameter | What it does |
| --- | --- | --- |
| ASSIGN POLY / MONO / UNI | `voiceAssign` | POLY is the instrument: each key its own voice, handed out in turn. MONO plays one voice (channel 0). UNI plays all six on one key. |
| LEGATO | `legato` | MONO and UNI: a key played while another sounds moves the pitch without starting the envelope again. Off, every key starts it from where it is. Dimmed in POLY. |
| PORTA | `portamento` | How long the pitch takes to glide to a new key: 0 jumps, 0.1 is 3 ms, 10 is 3 s, exponential like the envelope's sliders and counted to 1 % of the way left. Works in all three modes. |
| DETUNE | `unisonDetune` | UNI: the six voices are spread evenly, the outer two 2.5 cents per step either way (25 cents at 10). Dimmed outside UNI. Default 3. |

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

## TOUCH

| Control | Parameter | What it does |
| --- | --- | --- |
| VEL VCA | `velocityVca` | How much the velocity sets the level: the gain is `1 - amount * (1 - velocity)`, so at 10 a key struck half as hard is 6 dB softer. |
| VEL ENV | `velocityVcf` | The same for the filter envelope's amount (ENV), not for the cutoff: a soft key sweeps less far, but over the same time. |
| AFTER VCF | `aftertouchVcf` | Channel aftertouch opens the cutoff: at 10, pressed all the way, by three octaves. |

## The modulation wheel

Vibrato, as deep as the wheel is turned: all the way is 50 cents each way, a quarter tone. It
takes the LFO's wave and RATE, from before the LFO's delay, so it does not wait for DELAY TIME
or LFO TRIG: the hand decides. With the wheel at rest it adds nothing. The user picked this on
2026-12-20 over the earlier meaning, where the wheel past half way held LFO TRIG; LFO TRIG is
now the button beside the bender only.

## Where the ideas came from

The ideas research (see `docs/ideas.md`) asked for velocity to level and to the envelope amount,
off by default; aftertouch came along with it. Polyphonic aftertouch is not read.

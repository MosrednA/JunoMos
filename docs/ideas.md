# Ideas for a later version

Proposals, nothing decided unless marked built. What is picked moves to "Next" in `AGENTS.md`.
With every extra at rest the instrument is exactly the one of today, so existing presets keep
their sound.

Built (2026-12-20, the user picked 1 and 3 below): velocity, aftertouch, MONO, UNISON, LEGATO
and PORTAMENTO, described in `docs/extras.md`. The user had the on-screen keyboard taken out
for room, so they sit in the bottom row of the main panel rather than on a second panel.
Built (2026-12-21): a second LFO with the song's tempo and a list of targets, up to twelve
voices, and RAND for the arpeggio.

## From the user

- **A second oscillator per voice.**
- **A modulation matrix**, and perhaps more LFOs or other sources for it. The second LFO is
  built, with one target at a time; the matrix is not.
- **Built.** **Perhaps a few more than six voices** ("dat lijkt me geen grote ingreep"). It is small: the
  engine has one constant, `Engine::voiceCount`, and every loop and the cyclic key assignment
  already use it. What it needs: a largest number (12, say) with the number in use as a
  setting, six as the default so that the stealing of notes stays as on the instrument; a look
  at the level, since twelve voices together can be 6 dB above six in what reaches the level
  VCA, the chorus and the output; and the processor load, which grows with the voices that
  sound. Players ask for the same (see below).
- Perhaps change the fast wobble of CHORUS I + II later (kept as the circuit for now, see the
  gotcha in `AGENTS.md`).

## Suggested (Claude, 2026-12-20)

On the user's two ideas:

- Keep the second oscillator small: interval, fine tune, waveform and level. It gives beating,
  thick sounds without the chorus, and intervals (fifth, octave), but moves away from the
  character of one oscillator with its sub. Sync and cross modulation later, if at all.
- Keep the matrix small: six fixed lines of source, destination and amount. An open matrix
  becomes a second instrument and costs the simple panel.

Further:

1. **Built.** **Velocity and aftertouch** as sources. Velocity does nothing now, as on the instrument;
   velocity to filter and level is the largest gain for playing.
2. **Built.** **A second envelope, for the filter.** Filter and level shared one. Worth more for
   sound design than a second LFO.
3. **Built.** **Mono, legato, portamento and unison.** For basses and leads; the instrument has no
   portamento.
4. **Built.** **Drift per voice**: each voice a fraction off in tuning and cutoff, with one knob for how
   much. The six voices are exactly alike now.
5. **Built.** **Drive as a knob.** How hard the oscillator hits the filter is a fixed estimate
   (`levels::sawPeak`) that was to be set by ear anyway.
6. **Built**, for all three modes, with the hiss beside it. **A depth knob for CHORUS I + II**, if the user wants to change that mode.

Suggested order: 1 and 3 first (small, felt at once; built); then the matrix together with the second
envelope and LFO, because those decide how sources and destinations work; the second oscillator
last, since it adds destinations to a matrix that then exists.

## What players ask for and complain about

From online research on 2026-12-20; the full report with a source per claim is
`reports/Wensen en klachten Juno 60.md` (Dutch). The counts are lower bounds: Reddit could
not be read at all (the user chose to leave it out), Gearspace and ModWiggler could only be
seen as search extracts, and most opinions about emulations come from KVR.

Players complain about what the instrument cannot play or modulate, and defend its sound: the
filter, the fast envelope, the chorus, and a panel with everything under a slider. The three
retrofit kits (Tubbutec Juno-66, MIDIpolis Minerva; Kiwi-106 for the 106) and nearly all
emulations add the same short list and leave the signal path alone.

| Idea | Demand found | Reading |
| --- | --- | --- |
| Mono, legato, portamento, unison with detune | Consistent; nobody argues against it | Build first. Unison with detune is what the kits offer in place of a second oscillator |
| Second envelope for the filter | In all three kits; praised in emulations, missed where absent | Build first. As fast as the first one, and able to drive pulse width too |
| Velocity | Wanted, as long as it can be switched off | Two amounts, to level and to the filter envelope's amount (not to cutoff: that changes the length of the sweep), both zero by default |
| Aftertouch | No request found | Comes along with velocity |
| Drift per voice | Wanted, if subtle; real Junos are stable | Small default. Spread in filter, envelope times and level rather than in pitch, which is the stable part of a DCO. In a service dialog, not on the panel |
| A second LFO, more shapes, sync (built) | A recurring complaint; in all three kits | One more LFO with a few shapes, tempo sync and a few fixed destinations |
| Modulation matrix | One request | Later and small. A fold-out panel hides state: show on the main panel that something in it is active |
| Second oscillator | Named most often (9 of about 26 threads), but split about evenly; no kit and no Juno emulation builds one | Weigh again once unison exists. If built: tune and mix only, off by default |
| Drive knob | Not asked for, not warned against | A matter of taste; the default stays the circuit's value |
| Chorus depth | Nobody asks for depth or rate | What is asked for: a wet level that survives mono, and hiss that can be turned down or off (the model has no hiss yet) |

Asked for and not on the list above: a random mode for the arpeggiator (built); a number of voices
that can be set (6 as the default, up to 12; built); for those who dislike the fast wobble of I + II,
a variant with both choruses side by side. Nobody marks a product down for lacking delay or
reverb.

What emulations are faulted for, in this order: the envelope's shape and the punch of the VCA,
voices that are too alike, details of the chorus, and stepped parameter movement. Not the
filter at ordinary settings. The loudest complaint of all is not about sound: Roland Cloud's
account and online check.

Four checks reviewers use that can be measured here (Sound On Sound, 2016-2022):

1. Does the filter track the keys over five octaves?
2. Do all voices sound alike in an organ patch with the filter self-oscillating?
3. Does the self-oscillating filter lock onto the oscillator's harmonics? (The originals do.)
4. Is the modulation of CHORUS I + II as fast as on the instrument? (See the measurement in
   `docs/chorus-and-lfo.md`: it is.)

One rule from the community for every extra: with all extras at their defaults a patch sounds
and plays exactly as the bare instrument. That can be a test.

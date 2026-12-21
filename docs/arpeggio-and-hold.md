# Arpeggio and hold

What the Service Notes give, what is assumed, and how the two work in the engine
(`dsp/include/junomos/arpeggio.h`, `Engine::followPerformance`).

## From the notes

- **RATE** runs from 1.5 to 50 Hz (p. 1, specifications).
- The clock input on the rear takes **one step for every pulse** (p. 1).
- The CPU reads ARP MODE, ARP RANGE, ARP ON and KEY ASSIGN together with TRANSPOSE, apart from
  the programmable switches (p. 14, table 1). So HOLD and the arpeggio are not part of a patch,
  and here they are not part of a preset: choosing another sound leaves a running arpeggio alone.

The arpeggio itself is a program in the CPU. The notes do not list it, so everything below is
the instrument's known behaviour or an estimate, and is marked as such in the code.

## Assumed

| What | Taken as | Why |
| --- | --- | --- |
| The slider's scale | Even steps in pitch from 1.5 to 50 Hz: 8.7 Hz at 5 | Only the two ends are given |
| Gate length | Set by GATE, a slider of ours: a twentieth of a step at 0, half a step at 5, the whole step at 10 (each note lasts until the next starts) | Not given, and the user asked to set it by ear (2026-12-20). Half, the clock's own high time, was the first estimate and is the default |
| Order | UP: low to high. DOWN: high to low. UP & DOWN: both, the top and bottom note once per turn | The switch names; the ends once is an assumption |
| RAND | A fourth position, ours and not the instrument's: any of the notes, all as likely, never the same one twice in a row. The draw starts the same with every new instance, so a bounce repeats | The user asked for it (2026-12-21); two repeats in a row sound like a missed step |
| RANGE | The held keys, then the same keys one and two octaves up | The switch positions 1, 2, 3 |
| Above the highest note | Notes over 127 fall back an octave | Nothing to play there |
| HOLD with the arpeggio | Keys played after all were let go replace the held chord | Not given; how a held arpeggio is expected to follow the hands |

## How it runs

- The engine keeps two sets of keys: those that are down, and those that count (down, or kept by
  HOLD). Without the arpeggio a key starts and ends its own voice. With it, the keys only feed
  the arpeggiator, which starts and ends one note at a time.
- It advances once per piece of 8 host samples, so a step lands within 0.17 ms and the output
  does not depend on the host's block size (a test holds it to that).
- The first note sounds as soon as a key goes down; later keys join the turn in progress.
- Switching ARPEGGIO on while keys sound ends the chord and starts the turn; switching it off
  lets the keys that count sound together again.
- The sustain pedal (controller 64) is the pedal in the HOLD jack: the same as the button.
- Every step is a new key for the envelope, and for the LFO's delay in AUTO: the delay starts
  again on each step, because no key is down between two notes. Whether the instrument does the
  same could not be read from the notes. With GATE at 10 there is no gap, and the delay runs on.

## Following the song

The instrument took its steps from a pulse on the clock input when one was plugged in. The
CLOCK switch is that idea for an instrument that lives in a host, and it is ours, not the
panel's: INT is the arpeggio's own RATE, the other positions are a note value of the host's
song (1/4, 1/8, 1/8 triplet, 1/16, 1/32). RATE does nothing then and is dimmed.

- The plugin gives the engine the song's position and tempo before every block
  (`Engine::setSongClock`); the engine works out where each piece of 8 samples is from there, so
  a step still lands within 0.17 ms and the block size still does not matter.
- A step starts on its line in the song and lasts as GATE says, as with the own RATE.
- A key that comes down in the first half of a step still gets that step: a note of the usual
  length, cut off at the end of the step. In the second half it waits for the next line. Our
  own rule, so that a chord played or recorded a little late is not a whole step late; the
  clock input simply waited for the next pulse.
- While the song stands still the beat runs on at the song's tempo, so the arpeggio can be
  tried without starting the song. Without a host (the standalone) the tempo is 120.
- When the song jumps or loops, the step it lands on is played.

## Not there

- KEY ASSIGN and KEY TRANSPOSE.
- Swing, and note values other than the five on the switch.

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
| Gate length | Half a step | Not given; the clock's own high time |
| Order | UP: low to high. DOWN: high to low. UP & DOWN: both, the top and bottom note once per turn | The switch names; the ends once is an assumption |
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
  again on each step, because no key is down in the second half of a step. Whether the
  instrument does the same could not be read from the notes.

## Not there

- The arpeggio follows its own RATE, not the host's tempo. The instrument's answer was the clock
  input; a switch that takes the steps from the host would be the same idea.
- KEY ASSIGN and KEY TRANSPOSE.

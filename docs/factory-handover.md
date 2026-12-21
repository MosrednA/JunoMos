# JunoMos factory sound handover for Claude

21 December 2026 · Local work on top of `e6a7d34`. Check `git status` before editing.

**Superseded the same day.** After listening, the user chose to move the filter and to give
the 56 originals the cassette's values ("Kern plus bytes"); see
[what was built](factory-deepdive.md#what-was-built). What follows is the state before that.

**Keep the 56 original panel settings in `dsp/src/presets.cpp` intact.** The user
wants closer sound through shared DSP. The measured [attack correction](against-the-instrument.md#envelope-shape-and-filter-motion)
is in the working tree. All cassette, filter and PWM trials remain offline.

Open `renders/video/cassette/index.html` in this checkout. Press Space, then
switch with A–E. A is the recording, B current JunoMos, C a shared PWM and
filter curve, D six tape values with estimated currents, E tape FREQ alone.
Lower spectral distance is closer.

- **47 Oboe** drops from 0.375 to 0.102 with D. ENV alone reaches 0.154.
  **34 Clavichord 2** also responds to ENV and PWM.
- **51 Funny Cat** drops from 0.467 to 0.134 with E. Try **16 Organ 3** next.
  The same conversion makes it worse, from 0.106 to 0.281.
- **48 English Horn** still misses with ENV at zero. Start here. Check the
  FREQ calibration at fixed C4 before fitting ENV depth on 47. All four
  outliers have chorus off.

Across 47 ranked clips C moves the mean from 0.1329 to 0.1297. D worsens 29
clips. Its assumed 0.6 V threshold needs independent measurement. Keep the
frozen `*.score` files, compare the other 43 clips and recheck dry measurements.

[Listening pages and refresh commands](factory-benchmark.md#listening-and-exports)
· [Circuit evidence and test points](factory-benchmark.md#cassette-and-control-voltages)

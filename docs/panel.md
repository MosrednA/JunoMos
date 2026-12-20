# The panel

The editor (`plugin/Editor.*`, controls in `plugin/ui/`) is a fixed 1228 x 536 window drawn with
vectors only: no images, no extra fonts. It shows the parameters that exist and nothing else.

## Arrangement

Top row, the sound in signal order (brick bands):

| Section | Controls (parameter id) |
| --- | --- |
| DCO | RANGE switch 16'/8'/4' (`dcoRange`), LFO (`dcoLfo`), PWM (`dcoPwm`) with its LFO/MAN/ENV switch (`dcoPwmMode`), pulse and sawtooth buttons (`dcoPulse`, `dcoSaw`), SUB OSC (`dcoSub`), NOISE (`dcoNoise`) |
| HPF | FREQ, four steps 0-3 (`hpfFreq`) |
| VCF | FREQ (`vcfFreq`), RES (`vcfRes`), ENV (`vcfEnv`) with its polarity switch (`vcfPolarity`), LFO (`vcfLfo`), KYBD (`vcfKybd`) |
| VCA | ENV/GATE switch (`vcaMode`), LEVEL (`vcaLevel`) |
| ENV | A, D, S, R (`envAttack`, `envDecay`, `envSustain`, `envRelease`) |
| CHORUS | buttons I and II (`chorusI`, `chorusII`); both lit is the third mode, both dark is off |

Bottom row: LFO (RATE `lfoRate`, DELAY TIME `lfoDelay`, TRIG MODE AUTO/MAN `lfoTrigMode`), then
BENDER (blue band: sensitivity sliders DCO `bendDco` and VCF `bendVcf`, the LFO TRIG button, the
lever), then the keyboard. LFO sits in the bottom row because the top row with it would need
about 1400 pixels, or columns too narrow for their lettering.

The lever and the LFO TRIG button are not parameters. The lever writes -1 to 1 to
`JunoMosProcessor::panelBend` and springs back to 0; the button holds
`JunoMosProcessor::panelLfoTrigger` true while it is down.

## How it is built

- `Editor.cpp` places every control once, column by column: `open` a section, `addFader`,
  `addSwitch` or `addToggle` for each column, `close` it. The window's width follows from the
  top row. To add a control, add a line in `buildSoundRow` or `buildPlayRow`.
- `ui/Fader` is a `juce::Slider` drawn by `FaderLook`; the cap is dragged from where it is and
  follows the mouse one to one. `ui/SlideSwitch` binds a choice parameter, first choice at the
  top. `ui/LedButton` is a button with a light. `ui/BendLever` is the bender. `ui/Glyphs` are
  the printed symbols, `ui/Style.h` the colours and the lettering.
- A fader must be added to the editor before it gets its bounds, otherwise it is laid out with
  the default look and the cap no longer lines up with the printed scale.

## Look at it

`JunoMos_snapshot` renders the panel to a PNG without a host. Values are in the parameter's own
unit: 0 to 10 for a slider, 0 or 1 for a button, the index of the choice for a switch.

```powershell
build\plugin\Release\JunoMos_snapshot.exe renders\panel.png
build\plugin\Release\JunoMos_snapshot.exe renders\panel-changed.png 2 dcoPulse=1 chorusII=1 vcfFreq=8.2 vcaMode=1
```

The optional number is the scale (2 for a closer look).

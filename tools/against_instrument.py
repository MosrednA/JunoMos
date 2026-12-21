"""Measures JunoMos against recordings of a JUNO-60, slider by slider.

The recordings are Andy Harman's (github.com/pendragon-andyh/Juno60, MIT): one
take for each slider at 0, 2.5, 5, 7.5 and 10 with the rest of the panel at a
plain setting (its TestPlan folder says which). Every take is read here the
same way as the model's render of the same panel, so that what is compared is
the instrument and not the measuring.

    git clone --depth 1 https://github.com/pendragon-andyh/Juno60 renders/ref/juno60-recordings
    python tools/against_instrument.py renders/ref/juno60-recordings

Give section names after the folder to run only those: mix pwm top low hpf
level freq res noise envelope modulation rate delay bend. --render says where
junomos_render is (build-dsp/dsp/Release by default), --work where the model's
renders go (renders/against). Needs numpy, scipy and soundfile.

What to keep in mind when reading the numbers (docs/against-the-instrument.md
has the rest):
- The sliders were set by hand: a place is good to a few tenths of a unit.
- The takes in Filter/VCF are a 55 Hz sawtooth (16'), not the 110 Hz of the
  plan, and this instrument's cutoff sits about an octave under the service
  adjustment. The filter sections compare shapes and distances, not places.
- The VCA=+5 take is clipped by the recorder; its level is fitted on the
  samples that are not.
"""
import argparse
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import numpy as np
import soundfile as sf
from scipy import signal
from scipy.optimize import least_squares, minimize

RATE = 44100
LOW_A, MIDDLE_A, HIGH_A = 45, 69, 93
MIDDLE_A_HZ = 439.75  # this instrument's

# The panel of the takes, in the names junomos_render takes. VCA LEVEL "0" on
# the plan's -5 to +5 is the middle of the slider.
BASE = dict(range=8, pulse=1, saw=0, pwm=0, pwmmode=1, sub=0, noise=0, dcolfo=0, hpf=0, freq=10, res=0,
            polarity=0, env=0, vcflfo=0, kybd=0, gate=1, level=5, a=5, d=5, s=5, r=5, lfo=0, delay=0,
            trig=0, chorus=0, benddco=0, bendvcf=0)
SAW = dict(pulse=0, saw=1)

# RATE at 0, 2.5, 5, 7.5 and 10 in the model (lfo.h). Only used to set the
# model's LFO to the rate a take happens to have; the rate it then runs at is
# printed beside the take's.
MODEL_RATE_HZ = (0.03, 0.84, 3.42, 11.6, 22.0)

recordings = ''
work = ''
render_exe = ''


# ---------------------------------------------------------------- reading

def load(path):
    data, rate = sf.read(path, always_2d=True)
    return data.astype(np.float64).mean(axis=1), rate


def db(x):
    return 20 * np.log10(np.maximum(np.asarray(x, dtype=float), 1e-12))


def rms(x):
    return float(np.sqrt(np.mean(x * x)))


def sounding(x, rate, threshold_db=-20.0):
    """First and last sample where the short-time RMS is within the threshold of its largest."""
    n = max(1, int(rate * 0.005))
    level = np.sqrt(np.maximum(signal.convolve(x * x, np.ones(n) / n, mode='same'), 0))
    found = np.nonzero(level > level.max() * 10 ** (threshold_db / 20))[0]
    return (found[0], found[-1]) if len(found) else (0, len(x) - 1)


def steady(path, skip=0.3, length=1.2):
    """A stretch of a held note that has settled."""
    x, rate = load(path)
    first, last = sounding(x, rate)
    start = first + int(skip * rate)
    return x[start:min(last - int(0.1 * rate), start + int(length * rate))], rate


def harmonics(x, rate, hz, count):
    """Size of each harmonic by projection on a Hann window, after trimming the pitch to the take."""
    n = len(x)
    window = np.hanning(n)
    t = np.arange(n) / rate

    def size(f):
        return 2 * np.abs(np.sum(x * window * np.exp(-2j * np.pi * f * t))) / window.sum()

    tries = np.linspace(hz * 0.99, hz * 1.01, 81)
    for _ in range(3):
        strength = [sum(size(f * h) for h in (1, 2, 3, 4) if f * h < rate / 2.2) for f in tries]
        hz = tries[int(np.argmax(strength))]
        span = (tries[1] - tries[0]) * 2
        tries = np.linspace(hz - span, hz + span, 41)
    return hz, np.array([size(hz * h) for h in range(1, count + 1) if hz * h < rate * 0.47])


def take(*parts):
    return os.path.join(recordings, *parts)


class Renders:
    """The model's renders of one section, made together."""

    def __init__(self):
        self.jobs = []

    def add(self, name, notes=MIDDLE_A, seconds=3.0, hold=2.0, bend=0.0, **panel):
        out = os.path.join(work, name + '.wav')
        settings = dict(BASE)
        settings.update(panel)
        command = [render_exe, '--out', out, '--rate', str(RATE), '--notes', str(notes), '--seconds', str(seconds),
                   '--hold', str(hold), '--bend', str(bend)]
        for key, value in settings.items():
            command += ['--set', '%s=%s' % (key, value)]
        self.jobs.append(command)
        return out

    def run(self):
        def one(command):
            done = subprocess.run(command, capture_output=True, text=True)
            if done.returncode != 0:
                sys.exit('junomos_render failed: %s\n%s' % (' '.join(command), done.stderr))

        with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
            list(pool.map(one, self.jobs))
        self.jobs = []


def row(label, *cells):
    print('  %-16s' % label + ''.join('%12s' % c for c in cells))


def head(title, *columns):
    print('\n' + title)
    row('', *columns)


# ---------------------------------------------------------------- sections

def mix():
    """Levels of the sources against the pulse on its own, and the notes' pitch."""
    cases = [
        ('pulse 110 Hz', ('DCO', 'PWM', 'Juno 60 8veMidLoA.wav'), dict(notes=LOW_A)),
        ('pulse 1760 Hz', ('DCO', 'PWM', 'Juno 60 8veMidHiA.wav'), dict(notes=HIGH_A)),
        ('sawtooth', ('DCO', 'Sawtooth', 'Juno 60 Saw8veMidMidA.wav'), SAW),
        ('sub 5', ('DCO', 'Sub', 'Juno 60 Sub=5.wav'), dict(pulse=0, sub=5)),
        ('sub 10', ('DCO', 'Sub', 'Juno 60 Sub=10.wav'), dict(pulse=0, sub=10)),
        ('noise 5', ('DCO', 'Noise', 'Juno 60 Noise=5.wav'), dict(pulse=0, noise=5)),
        ('noise 10', ('DCO', 'Noise', 'Juno 60 Noise=10.wav'), dict(pulse=0, noise=10)),
        ('pulse + saw', ('DCO', 'Mixdown', 'Juno 60 Pse+Saw.wav'), dict(saw=1)),
        ('+ sub 10', ('DCO', 'Mixdown', 'Juno 60 P+S+Sub=10.wav'), dict(saw=1, sub=10)),
        ('+ noise 10', ('DCO', 'Mixdown', 'Juno 60 P+S+Sb+N=10.wav'), dict(saw=1, sub=10, noise=10)),
    ]
    renders = Renders()
    base = renders.add('mix_base')
    made = [renders.add('mix_%d' % i, **panel) for i, (_, _, panel) in enumerate(cases)]
    renders.run()

    def level(path):
        return db(rms(steady(path)[0]))

    of_take, of_model = level(take('DCO', 'PWM', 'Juno 60 8veMidMidA.wav')), level(base)
    head('MIX: level against the pulse on its own at 440 Hz (dB)', 'instrument', 'model', 'model is')
    for (label, parts, _), path in zip(cases, made):
        a, b = level(take(*parts)) - of_take, level(path) - of_model
        row(label, '%+.2f' % a, '%+.2f' % b, '%+.2f' % (b - a))
    print('  the pulse on its own: instrument %.1f dBFS, model %.1f dBFS (the recording\'s gain is its own)' % (of_take, of_model))


def pwm():
    """How wide the pulse is: the part of the time it spends above its middle."""
    renders = Renders()
    made = {s: renders.add('pwm_' + s, pwm=s) for s in ('0', '2.5', '5', '7.5', '10')}
    renders.run()

    def width(path):
        x, rate = steady(path)
        fine = signal.resample_poly(x, 8, 1)
        middle = 0.5 * (np.percentile(fine, 99.5) + np.percentile(fine, 0.5))
        part = np.mean(fine > middle)
        return min(part, 1 - part)

    head('PWM (manual): the narrow part of the cycle (%)', 'instrument', 'model')
    for s, path in made.items():
        row('PWM ' + s, '%.1f' % (100 * width(take('DCO', 'PWM', 'Juno 60 PWMMod%s.wav' % s))), '%.1f' % (100 * width(path)))


def top():
    """The sawtooth's harmonics through the open filter, against the model's."""
    cases = [('440 Hz', 'Juno 60 Saw8veMidMidA.wav', MIDDLE_A, 440.0, (4, 8, 12, 16, 24, 32, 40)),
             ('1760 Hz', 'Juno 60 Saw8veMidHiA.wav', HIGH_A, 1760.0, (1, 2, 4, 6, 8, 10))]
    renders = Renders()
    made = [renders.add('top_%d' % note, notes=note, **SAW) for _, _, note, _, _ in cases]
    renders.run()
    print('\nTOP: harmonics of a sawtooth against its fundamental, model minus instrument (dB)')
    for (label, name, _, hz, which), path in zip(cases, made):
        f, a = harmonics(*steady(take('DCO', 'Sawtooth', name)), hz, 40)
        _, b = harmonics(*steady(path), hz, 40)
        n = min(len(a), len(b))
        difference = db(b[:n] / b[0]) - db(a[:n] / a[0])
        print('  %-8s' % label + '  '.join('%.1f kHz %+.1f' % (h * f / 1000, difference[h - 1]) for h in which if h <= n))


def low():
    """The flat top of a low pulse falls as the coupling lets it: read as one high-pass corner."""
    cases = [('pulse 55 Hz', 'Juno 60 8veDwnLoA.wav', dict(notes=LOW_A, range=16), 55.0),
             ('pulse 110 Hz', 'Juno 60 8veMidLoA.wav', dict(notes=LOW_A), 110.0)]
    renders = Renders()
    made = [renders.add('low_%d' % i, **panel) for i, (_, _, panel, _) in enumerate(cases)]
    renders.run()

    def corner(path, hz, bins=400):
        x, rate = steady(path, 0.3, 1.4)
        f, _ = harmonics(x, rate, hz, 4)
        place = np.minimum(((np.arange(len(x)) * f / rate) % 1.0 * bins).astype(int), bins - 1)
        cycle = np.array([x[place == i].mean() for i in range(bins)])
        edge = int(np.argmax(np.diff(np.concatenate([cycle, cycle[:1]]))))
        cycle = np.roll(cycle, -(edge + 1))
        flat = cycle[int(0.04 * bins):int(0.46 * bins)]
        t = np.arange(len(flat)) / bins / f
        return -np.polyfit(t, np.log(np.maximum(flat - cycle.mean(), 1e-9)), 1)[0] / (2 * np.pi)

    head('LOW END at HPF 0: the corner that explains the pulse\'s sag (Hz)', 'instrument', 'model')
    for (label, name, _, hz), path in zip(cases, made):
        row(label, '%.1f' % corner(take('DCO', 'PWM', name), hz), '%.1f' % corner(path, hz))


def hpf():
    """Corner of each position of the HPF, from a 110 Hz sawtooth against position 0."""
    renders = Renders()
    made = [renders.add('hpf_%d' % p, notes=LOW_A, hpf=p, **SAW) for p in range(4)]
    renders.run()

    def spectrum(path):
        return harmonics(*steady(path, 0.3, 1.4), 110.0, 60)

    def corner(path, reference):
        f, h = spectrum(path)
        n = min(len(h), len(reference))
        hz, ratio = f * np.arange(1, n + 1), db(h[:n] / reference[:n])

        def miss(p):
            return np.sum((p[1] + 10 * np.log10((hz / np.exp(p[0])) ** 2 / (1 + (hz / np.exp(p[0])) ** 2)) - ratio) ** 2)

        return np.exp(min((minimize(miss, [np.log(s), 0.0], method='Nelder-Mead') for s in (100, 300, 1000)), key=lambda r: r.fun).x[0])

    open_take, open_model = spectrum(take('Filter', 'HPF', 'Juno 60 HPF=0 LowA.wav'))[1], spectrum(made[0])[1]
    head('HPF: corner of each position (Hz)', 'instrument', 'model')
    for p in (1, 2, 3):
        row('HPF %d' % p, '%.0f' % corner(take('Filter', 'HPF', 'Juno 60 HPF=%d LowA.wav' % p), open_take), '%.0f' % corner(made[p], open_model))


def level():
    """VCA LEVEL at its stops against its middle."""
    panel = dict(saw=1, noise=5)
    renders = Renders()
    made = {s: renders.add('level_%d' % s, level=s, **panel) for s in (0, 5, 10)}
    renders.run()

    def cycle(path, bins=200):
        x, rate = steady(path, 0.3, 1.4)
        f, _ = harmonics(x, rate, 440.0, 4)
        place = np.minimum(((np.arange(len(x)) * f / rate) % 1.0 * bins).astype(int), bins - 1)
        return np.array([x[place == i].mean() for i in range(bins)])

    def against(reference, x, limit):
        best = (1e9, 0.0)
        for shift in range(len(reference)):
            r = np.roll(reference, shift)
            ok = np.abs(x) < limit
            gain = np.sum(r[ok] * x[ok]) / np.sum(r[ok] ** 2)
            miss = np.sum((x[ok] - gain * r[ok]) ** 2)
            if miss < best[0]:
                best = (miss, gain)
        return db(abs(best[1]))

    names = {0: 'Juno 60 VCA=-5.wav', 5: 'Juno 60 VCA=0.wav', 10: 'Juno 60 VCA=+5.wav'}
    middle_take, middle_model = cycle(take('DCO', 'Mixdown', names[5])), cycle(made[5])
    head('VCA LEVEL against its middle (dB)', 'instrument', 'model')
    for s in (0, 10):
        # 0.8 of full scale keeps the fit off the recorder's clipping in the take at 10.
        row('LEVEL %d' % s, '%+.1f' % against(middle_take, cycle(take('DCO', 'Mixdown', names[s])), 0.8),
            '%+.1f' % against(middle_model, cycle(made[s]), 1e9))


def four_pole_cutoff(path, reference, hz=55.0):
    """The cutoff of four equal poles that fits a sawtooth's harmonics against the open filter's."""
    f, h = harmonics(*steady(path, 0.3, 1.5), hz, 200)
    n = min(len(h), len(reference))
    at, ratio = f * np.arange(1, n + 1), db(h[:n] / reference[:n])
    heard = (db(h[:n]) > db(reference[0]) - 62).astype(float)

    def miss(p):
        return np.sum(((p[1] - 20 * np.log10((1 + (at / np.exp(p[0])) ** 2) ** 2) - ratio) * heard) ** 2)

    return np.exp(min((minimize(miss, [np.log(s), 0.0], method='Nelder-Mead') for s in (50, 150, 500, 2000, 8000, 30000)),
                      key=lambda r: r.fun).x[0])


LOW_SAW = dict(notes=LOW_A, range=16, seconds=4, hold=3.5, **SAW)
RES_TAKES = {'0': 'Juno 60 LPF=2.5.wav', '2.5': 'Juno 60 LPF2.5 Res=2.5.wav', '5': 'Juno 60 LPF2.5 Res=5.wav',
             '7.5': 'Juno 60 LPF2.5 Res=7.5.wav', '10': 'Juno 60 LPF2.5 Res=10.wav'}


def first_lines(path):
    """The first four harmonics of the 55 Hz sawtooth, and the level."""
    x, rate = steady(path, 0.3, 1.5)
    return harmonics(x, rate, 55.0, 4)[1], db(rms(x))


def model_place_of_the_takes():
    """Where the model's FREQ has to stand to have the cutoff of the takes "at 2.5": found on the take without resonance."""
    wanted = db(first_lines(take('Filter', 'VCF', RES_TAKES['0']))[0] / first_lines(take('Filter', 'VCF', 'Juno 60 LPF=10.wav'))[0])
    renders = Renders()
    opened = renders.add('place_open', freq=10, **LOW_SAW)
    places = ['%.2f' % f for f in np.arange(1.0, 2.6, 0.05)]
    tries = [renders.add('place_' + f, freq=f, **LOW_SAW) for f in places]
    renders.run()
    open_model = first_lines(opened)[0]
    return float(places[int(np.argmin([np.sum((db(first_lines(path)[0] / open_model) - wanted) ** 2) for path in tries]))])


def freq():
    """How far apart the places of FREQ are, with the model moved to where this instrument's cutoff sits."""
    lower = 2.5 - model_place_of_the_takes()
    places = ('2.5', '5', '7.5')
    renders = Renders()
    opened = renders.add('freq_open', freq=10, **LOW_SAW)
    made = {s: renders.add('freq_' + s, freq='%.2f' % (float(s) - lower), **LOW_SAW) for s in places}
    renders.run()
    open_take = harmonics(*steady(take('Filter', 'VCF', 'Juno 60 LPF=10.wav'), 0.3, 1.5), 55.0, 200)[1]
    open_model = harmonics(*steady(opened, 0.3, 1.5), 55.0, 200)[1]
    of_take = [four_pole_cutoff(take('Filter', 'VCF', 'Juno 60 LPF=%s.wav' % s), open_take) for s in places]
    of_model = [four_pole_cutoff(made[s], open_model) for s in places]
    head('FREQ: cutoff as four equal poles (Hz), RES 0; model with FREQ %.2f lower' % lower, 'instrument', 'model')
    for s, a, b in zip(places, of_take, of_model):
        row('FREQ ' + s, '%.0f' % a, '%.0f' % b)
    for label, i in (('octaves a unit', (0, 2)), ('  2.5 to 5', (0, 1)), ('  5 to 7.5', (1, 2))):
        row(label, *['%.2f' % (np.log2(v[i[1]] / v[i[0]]) / (2.5 * (i[1] - i[0]))) for v in (of_take, of_model)])
    print('  (this instrument\'s cutoff as a whole is its own trim, hence the model\'s FREQ moved; the distances are what counts)')


def res():
    """RES with the cutoff under a 55 Hz sawtooth: the first four harmonics against the open filter."""
    open_take, open_take_level = first_lines(take('Filter', 'VCF', 'Juno 60 LPF=10.wav'))
    place = '%.2f' % model_place_of_the_takes()
    renders = Renders()
    opened = renders.add('res_open', freq=10, **LOW_SAW)
    made = {s: renders.add('res_' + s, freq=place, res=s, **LOW_SAW) for s in RES_TAKES}
    renders.run()
    open_model, open_model_level = first_lines(opened)
    print('\nRES: lines at 55, 110, 165 and 220 Hz against the open sawtooth (dB), and the level; model at FREQ %s' % place)
    for s, name in RES_TAKES.items():
        a, b = first_lines(take('Filter', 'VCF', name)), first_lines(made[s])
        print('  RES %-4s instrument %s  level %+5.1f   model %s  level %+5.1f' % (
            s, ' '.join('%6.1f' % v for v in db(a[0] / open_take)), a[1] - open_take_level,
            ' '.join('%6.1f' % v for v in db(b[0] / open_model)), b[1] - open_model_level))


def noise():
    """The noise's colour: how dense it is in each octave against the octaves around 700 Hz."""
    renders = Renders()
    made = renders.add('noise_10', seconds=12, hold=11.5, pulse=0, noise=10)
    renders.run()
    centres = [44, 88, 177, 354, 707, 1414, 2828, 5657, 11314, 16000]

    def density(paths):
        total = 0
        for path in paths:
            x, rate = load(path)
            first, last = sounding(x, rate)
            f, power = signal.welch(x[first + int(0.3 * rate):last - int(0.15 * rate)], rate, nperseg=16384, noverlap=8192)
            total = total + power / power[(f > 300) & (f < 1500)].mean()
        return [10 * np.log10(total[(f > c / 2 ** 0.5) & (f < min(c * 2 ** 0.5, 20000))].mean() / len(paths)) for c in centres]

    takes = [take('DCO', 'Noise', 'Juno 60 Noise=%s.wav' % s) for s in ('5', '10')]
    print('\nNOISE: density in each octave against 300-1500 Hz (dB; white noise is level here)')
    print('  %-12s' % 'Hz' + ''.join('%7d' % c for c in centres))
    print('  %-12s' % 'instrument' + ''.join('%7.1f' % v for v in density(takes)))
    print('  %-12s' % 'model' + ''.join('%7.1f' % v for v in density([made])))
    print('  (the two takes are 1.6 s each: under 100 Hz they are good to a decibel or so)')


def envelope_of(path, lead=0.0):
    """RMS over one cycle of the 440 Hz note. The model's note starts with the file, so it gets silence in front."""
    x, rate = load(path)
    if lead:
        x = np.concatenate([np.zeros(int(lead * rate)), x])
    n = int(round(rate / 440.0))
    return np.sqrt(np.maximum(signal.convolve(x * x, np.ones(n) / n, mode='same'), 0)), rate


def envelope():
    """Attack from 10 % to 90 %; decay and release down to 10 %."""
    places = ('0', '2.5', '5', '7.5', '10')
    releases = {'0': 'Juno 60 Sus10DRel=0.wav', '2.5': 'Juno 60 Sus10DRel=2.5.wav', '5': 'Juno 60 Sus10Rel=5.wav',
                '7.5': 'Juno 60 Sus10Rel=7.5.wav', '10': 'Juno 60 Sus10Rel=10.wav'}
    renders = Renders()
    attacks = {s: renders.add('env_a' + s, seconds=8, hold=6, gate=0, a=s) for s in places}
    decays = {s: renders.add('env_d' + s, seconds=26, hold=25, gate=0, d=s, s=0) for s in places}
    released = {s: renders.add('env_r' + s, seconds=30, hold=3, gate=0, r=s, s=10) for s in places}
    held = renders.add('env_s5', seconds=5, hold=4, gate=0, d=0, s=5)
    renders.run()

    def crossing(level, rate, wanted, start, rising):
        found = np.nonzero(level[start:] >= wanted)[0] if rising else np.nonzero(level[start:] <= wanted)[0]
        return (start + found[0]) / rate if len(found) else float('nan')

    def rise(path, lead):
        level, rate = envelope_of(path, lead)
        peak, floor = np.percentile(level, 99.5), np.median(level[:int(0.05 * rate)])
        start = max(np.nonzero(level > floor + 0.02 * peak)[0][0] - 200, 0)
        return crossing(level, rate, floor + 0.9 * (peak - floor), start, True) - crossing(level, rate, floor + 0.1 * (peak - floor), start, True)

    def fall(path, lead, after_key):
        level, rate = envelope_of(path, lead)
        start, reference = int(np.argmax(level)), level.max()
        if after_key:
            end = np.nonzero(level > 0.5 * np.percentile(level, 99.5))[0][-1]
            reference = np.median(level[max(end - int(0.6 * rate), 0):end - int(0.1 * rate)])
            start = np.nonzero(level[:end + 1] >= 0.97 * reference)[0][-1]
        return crossing(level, rate, 0.1 * reference, start, False) - start / rate

    def plateau(path, lead):
        level, rate = envelope_of(path, lead)
        peak = int(np.argmax(level))
        return np.median(level[peak + rate:peak + 2 * rate]) / level[peak]

    head('ENVELOPE (seconds)', 'A 10-90 %', 'model', 'D to 10 %', 'model', 'R to 10 %', 'model')
    for s in places:
        row(s, '%.3f' % rise(take('Envelope', 'Attack', 'Juno 60 Attk=%s.wav' % s), 0), '%.3f' % rise(attacks[s], 0.5),
            '%.3f' % fall(take('Envelope', 'Decay', 'Juno 60 Sus0Dcy=%s.wav' % s), 0, False), '%.3f' % fall(decays[s], 0.5, False),
            '%.3f' % fall(take('Envelope', 'Release', releases[s]), 0, True), '%.3f' % fall(released[s], 0.5, True))
    print('  SUSTAIN 5 holds %.3f of the peak on the instrument, %.3f in the model' % (
        plateau(take('Envelope', 'Decay', 'Juno 60 Sus5Dcy=0.wav'), 0), plateau(held, 0.5)))


def attack_fit(path):
    """Fit A (1 - exp(-t/tau)) to the rising RMS, allowing for the onset time."""
    x, rate = load(path)
    window = np.hanning(4 * round(rate / 440))
    stride = rate // 500
    power = signal.fftconvolve(x * x, window / window.sum(), mode='same')[::stride]
    level = np.sqrt(np.maximum(power, 0) / power.max())
    first, last = (np.flatnonzero(level > threshold)[0] for threshold in (0.02, 0.997))
    t = np.arange(last - first) * stride / rate

    def residual(p):
        target, tau, lead = p
        return target * (1 - np.exp(-(t + lead) / tau)) - level[first:last]

    target, tau, _ = least_squares(residual, [1.5, t[-1], 0.005], bounds=([1.001, 0, -0.05], [8, 20, 0.4])).x
    return target, tau * np.log(target / (target - 1))


def modulation():
    """Compare envelope curvature, PWM travel and filter motion on a 440 Hz pulse."""
    renders = Renders()
    attacks = {s: renders.add('shape_' + s, seconds=6, hold=5, gate=0, a=s) for s in ('5', '7.5', '10')}
    pwm_env = renders.add('pwm_env', seconds=4, hold=3.5, gate=0, pwmmode=2, pwm=10)
    pwm_lfo = renders.add('pwm_lfo', seconds=4, hold=3.5, pwmmode=0, pwm=5, lfo=2.1)
    filters = {s: renders.add('vcf_env_' + s, seconds=4, hold=3.5, gate=0, freq=s, env=5) for s in ('2.5', '5')}
    renders.run()
    head('Attack fit, target relative to peak and time to peak (s)', 'target', 'model', 'time', 'model')
    for s, path in attacks.items():
        target, seconds = attack_fit(take('Envelope', 'Attack', 'Juno 60 Attk=%s.wav' % s))
        mt, ms = attack_fit(path)
        row('ATTACK ' + s, '%.3f' % target, '%.3f' % mt, '%.3f' % seconds, '%.3f' % ms)

    def partials(path):
        # 20 ms frames, every 5 ms. Align to the fundamental's first 2.5 % crossing.
        x, rate = load(path)
        n, hop = rate // 50, rate // 200
        frames = np.lib.stride_tricks.sliding_window_view(x, n)[::hop]
        basis = np.exp(-2j * np.pi * np.outer(np.arange(n) / rate, [440, 880, 1320]))
        h = np.abs(frames @ (basis * np.hanning(n)[:, None]))
        onset = np.flatnonzero(h[:, 0] > 0.025 * h[:, 0].max())[0]
        return (np.arange(len(h)) - onset) * hop / rate, h

    def width(path, times):
        # For a pulse, |H2/H1| = |cos(pi * duty)|. Approximate with the filter open.
        t, h = partials(path)
        duty = 100 * np.arccos(np.clip(h[:, 1] / np.maximum(h[:, 0], 1e-12), 0, 1)) / np.pi
        if times:
            return np.interp(times, t, duty)
        return np.percentile(duty[(t > 0.05) & (t < 1.95)], [1, 99])

    head('Narrow part of the pulse (%)', 'instrument', 'model')
    times = (0.05, 0.10, 0.15, 2.0)
    instrument = width(take('Envelope', 'PWM', 'Juno 60 PWM=10.wav'), times)
    for t, a, b in zip(times, instrument, width(pwm_env, times)):
        row('ENV 10 %.2f s' % t, '%.1f' % a, '%.1f' % b)
    lfo = take('LFO', 'PulseWidthModulation', 'Juno 60LFO rate=2.1 PWM 5 LFO Mod 0.wav')
    row('LFO 5 range', '%.1f-%.1f' % tuple(width(lfo, ())), '%.1f-%.1f' % tuple(width(pwm_lfo, ())))

    def third(path):
        t, h = partials(path)
        peak = h[h[:, 0].argmax()]
        held = np.median(h[(t > 2) & (t < 3)], axis=0)
        return [db(part[2] / part[0]) for part in (peak, held)]

    head('VCF ENV 5, third harmonic relative to fundamental (dB)', 'peak', 'model', 'held', 'model')
    for s, path in filters.items():
        a, b = third(take('Envelope', 'LPF', 'Juno 60 LPF%sEnv=5.wav' % s))
        c, d = third(path)
        row('FREQ ' + s, '%.1f' % a, '%.1f' % c, '%.1f' % b, '%.1f' % d)


def pitch_track(path, lead=0.0):
    """Cents from 440 Hz over the note, from the phase of the band around the fundamental."""
    x, rate = load(path)
    if lead:
        x = np.concatenate([np.zeros(int(lead * rate)), x])
    first, last = sounding(x, rate)
    band = signal.sosfiltfilt(signal.butter(4, [200.0, 900.0], btype='band', fs=rate, output='sos'), x)
    hz = np.gradient(np.unwrap(np.angle(signal.hilbert(band)))) * rate / (2 * np.pi)
    n = int(rate * 0.004)
    hz = signal.convolve(hz, np.ones(n) / n, mode='same')
    return 1200 * np.log2(np.maximum(hz[first + int(0.03 * rate):last - int(0.03 * rate)], 1.0) / 440.0), rate


def wobble(cents, rate):
    """Rate of the best sine with its third harmonic, and the swing from peak to peak."""
    thin = cents[::20]
    t = np.arange(len(thin)) * 20 / rate
    best = (1e18, 0.0)
    for f in np.concatenate([np.arange(0.05, 2, 0.005), np.arange(2, 40, 0.02)]):
        basis = np.column_stack([np.ones_like(t), np.sin(2 * np.pi * f * t), np.cos(2 * np.pi * f * t),
                                 np.sin(6 * np.pi * f * t), np.cos(6 * np.pi * f * t)])
        fit = np.linalg.lstsq(basis, thin, rcond=None)[0]
        miss = np.sum((basis @ fit - thin) ** 2)
        if miss < best[0]:
            best = (miss, f)
    return best[1], np.percentile(cents, 99) - np.percentile(cents, 1)


def rate():
    """LFO RATE, from the vibrato of a held note, and how deep DCO LFO goes."""
    places = ('2.5', '5', '7.5', '10')
    renders = Renders()
    made = {s: renders.add('rate_' + s, seconds=8, hold=7.5, lfo=s, dcolfo=5) for s in places}
    depths = {s: renders.add('depth_' + s, seconds=6, hold=5.5, lfo=2.8, dcolfo=s) for s in ('5', '10')}
    renders.run()
    head('LFO RATE (Hz)', 'instrument', 'model')
    for s in places:
        row('RATE ' + s, '%.2f' % wobble(*pitch_track(take('LFO', 'Rate', 'Juno 60 LFO mod Rate %s.wav' % s)))[0],
            '%.2f' % wobble(*pitch_track(made[s], 0.5))[0])
    cents, at = pitch_track(take('LFO', 'Rate', 'Juno 60 LFO mod Rate 0.wav'))
    print('  RATE 0: the take is shorter than one cycle; its pitch moves %.1f cents in %.1f s' % (cents[-1] - cents[0], len(cents) / at))
    head('DCO LFO: swing of the pitch, peak to peak (cents)', 'instrument', 'model')
    for s in ('5', '10'):
        row('LFO ' + s, '%.0f' % wobble(*pitch_track(take('LFO', 'PitchModulation', 'Juno 60 LFO 2.1 DCOmod %s.wav' % s)))[1],
            '%.0f' % wobble(*pitch_track(depths[s], 0.5))[1])


def delay():
    """LFO DELAY: when the vibrato is 10 %, 50 % and 90 % in, counted from the key."""
    places = ('2.5', '5', '7.5', '10')

    def onset(cents, rate):
        f, _ = wobble(cents[-int(1.5 * rate):], rate)
        band = signal.butter(2, [max(f * 0.5, 0.2), f * 2.0], btype='band', fs=rate, output='sos')
        size = np.abs(signal.hilbert(signal.sosfiltfilt(band, cents - np.median(cents[-rate:]))))
        full = np.median(size[-rate:-int(0.2 * rate)])
        return [np.nonzero(size >= part * full)[0][0] / rate + 0.03 for part in (0.1, 0.5, 0.9)], f

    def model_rate_slider(hz):
        for i in range(4):
            if hz <= MODEL_RATE_HZ[i + 1] or i == 3:
                return 2.5 * (i + np.log(hz / MODEL_RATE_HZ[i]) / np.log(MODEL_RATE_HZ[i + 1] / MODEL_RATE_HZ[i]))

    of_take = {s: onset(*pitch_track(take('LFO', 'Delay', 'Juno 60 LFO Delay %s.wav' % s))) for s in places}
    renders = Renders()
    made = {s: renders.add('delay_' + s, seconds=7, hold=6.5, lfo='%.2f' % model_rate_slider(of_take[s][1]), dcolfo=10, delay=s) for s in places}
    renders.run()
    head('LFO DELAY: vibrato 10, 50, 90 % in (s)', 'instrument', '', '', 'model', '', '', 'LFO Hz')
    for s in places:
        a, b = of_take[s], onset(*pitch_track(made[s], 0.5))
        row('DELAY ' + s, *['%.2f' % v for v in a[0]], *['%.2f' % v for v in b[0]], '%.1f / %.1f' % (a[1], b[1]))
    print('  (item 7-4 of the notes trims 2.0 s before the vibrato starts at 10, which the model keeps; this instrument takes longer)')


def bend():
    """DCO on the bender panel: how far the lever at full moves the pitch."""
    renders = Renders()
    made = {(s, side): renders.add('bend_%s_%d' % (s, side), bend=side, benddco=s) for s in ('5', '10') for side in (-1, 1)}
    renders.run()

    def cents(path, tuned_to):
        x, rate = steady(path, 0.5, 0.8)
        # The fundamental is the strongest line of a pulse; where it is says how far the lever went.
        spectrum = np.abs(np.fft.rfft(x * np.hanning(len(x)), 8 * len(x)))
        guess = np.fft.rfftfreq(8 * len(x), 1 / rate)[int(np.argmax(spectrum))]
        return 1200 * np.log2(harmonics(x, rate, guess, 2)[0] / tuned_to)

    head('BEND (DCO): lever at full, cents from the note', 'inst left', 'model', 'inst right', 'model')
    for s in ('5', '10'):
        row('DCO ' + s, '%+.0f' % cents(take('Controllers', 'PitchBend', 'Juno 60 DCO Bend %s Left.wav' % s), MIDDLE_A_HZ),
            '%+.0f' % cents(made[(s, -1)], 440.0),
            '%+.0f' % cents(take('Controllers', 'PitchBend', 'Juno 60 DCO Bend %s Right.wav' % s), MIDDLE_A_HZ),
            '%+.0f' % cents(made[(s, 1)], 440.0))


SECTIONS = dict(mix=mix, pwm=pwm, top=top, low=low, hpf=hpf, level=level, freq=freq, res=res, noise=noise,
                envelope=envelope, modulation=modulation, rate=rate, delay=delay, bend=bend)


def main():
    global recordings, work, render_exe
    parser = argparse.ArgumentParser(description='Measures JunoMos against recordings of a JUNO-60.')
    parser.add_argument('recordings', help='the folder of github.com/pendragon-andyh/Juno60')
    parser.add_argument('sections', nargs='*', help='which of: %s; all when none is given' % ' '.join(SECTIONS))
    parser.add_argument('--render', default='build-dsp/dsp/Release/junomos_render.exe')
    parser.add_argument('--work', default='renders/against')
    arguments = parser.parse_args()
    recordings, work, render_exe = arguments.recordings, arguments.work, os.path.abspath(arguments.render)
    unknown = [name for name in arguments.sections if name not in SECTIONS]
    if unknown:
        sys.exit('no section called %s; there are: %s' % (', '.join(unknown), ' '.join(SECTIONS)))
    if not os.path.isdir(os.path.join(recordings, 'DCO')):
        sys.exit('%s does not look like the recordings: no DCO folder' % recordings)
    if not os.path.isfile(render_exe):
        sys.exit('%s is not there: build the DSP first, or say where it is with --render' % render_exe)
    os.makedirs(work, exist_ok=True)
    for name in arguments.sections or SECTIONS:
        SECTIONS[name]()


if __name__ == '__main__':
    main()

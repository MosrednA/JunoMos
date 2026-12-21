"""Local JunoMos comparison with SynthMania -hpDNlpjxZ8. See docs/factory-benchmark.md."""

import argparse
import base64
import csv
import itertools
import json
import re
import shutil
import subprocess
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy import ndimage, signal

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "renders/video"
RENDER = ROOT / "build-dsp/dsp/Release/junomos_render.exe"
RATE = 48000
# Seconds, hand checked against title transitions and quiet gaps in this upload.
# fmt: off
CUTS = [
    10.6, 23.8, 36, 53.2, 64.5, 74.2, 84.2, 93.8,
    104, 118.4, 133, 147, 162.7, 177, 189.6, 203.8,
    217, 228.3, 240, 252, 263, 275, 285.5, 295,
    308, 325, 335, 345.5, 359, 372.5, 387, 403.5,
    418.5, 439, 453, 465, 479, 490, 504, 516,
    536, 549, 563, 573, 591.4, 605, 625, 652,
    673, 682.5, 690, 702.5, 717.8, 729.5, 748.5, 771.2,
    781.5,
]
# fmt: on
KEYS = np.arange(36, 97)
HOP = 0.02


@dataclass(frozen=True)
class Patch:
    number: int
    code: int
    name: str
    start: float
    end: float

    def path(self, extension):
        return OUT / f"{self.code}.{extension}"


def patches():
    text = (ROOT / "dsp/src/presets.cpp").read_text(encoding="utf8")
    names = re.findall(r'\{ "(\d\d) ([^"]+)", \{ [^}]*original', text)
    if [int(n) for n, _ in names] != [11 + 10 * (i // 8) + i % 8 for i in range(56)]:
        raise ValueError("Check the factory bank order")
    return [Patch(81 + i, int(n), name, CUTS[i], CUTS[i + 1]) for i, (n, name) in enumerate(names)]


def render(p, path, seconds, *args):
    subprocess.run(
        [RENDER, "--preset", str(p.number), "--out", path, "--seconds", str(seconds), *args],
        check=True,
        stdout=subprocess.DEVNULL,
    )


def templates(p):
    # Isolate single keys with a shortened release for pitch recognition only.
    path = p.path("keys.wav")
    render(
        p,
        path,
        0.5 * len(KEYS),
        "--notes",
        ",".join(map(str, KEYS)),
        "--hold",
        "0.42",
        "--stagger",
        "0.5",
        "--set",
        "r=0",
    )
    print(p.code, flush=True)


def reference(p):
    data, rate = sf.read(
        OUT / "clean.wav", start=round(p.start * RATE), stop=round(p.end * RATE), dtype="float32"
    )
    if rate != RATE or data.shape != (round((p.end - p.start) * RATE), 2):
        raise ValueError("Expected the complete stereo 48 kHz reference")
    return data


def spectra(x):
    # 140 ms windows at 12 kHz. Sum power across ears to keep stereo chorus.
    y = signal.resample_poly(x, 1, 4, axis=0)
    frames = np.lib.stride_tricks.sliding_window_view(np.pad(y, ((840, 840), (0, 0))), 1680, axis=0)[::240]
    from scipy.fft import rfft

    power = np.sum(abs(rfft(frames * np.hanning(1680).astype("f"), 2048)) ** 2, axis=1)
    return ndimage.gaussian_filter1d(power[:, :640] ** 0.36, 0.65, axis=1)


def activation(p):
    bank = spectra(sf.read(p.path("keys.wav"), dtype="float32")[0])[:-1]
    bank = bank.reshape(len(KEYS), 25, -1)[:, 2:19].mean(1)
    bank /= np.maximum(np.linalg.norm(bank, axis=1, keepdims=True), 1e-8)
    target = spectra(reference(p))
    # Nonnegative sparse fit by multiplicative updates (Lee & Seung, 2000).
    cross = target @ bank.T
    gram = bank @ bank.T
    strength = cross.copy()
    for _ in range(24):
        strength *= cross / (strength @ gram + 0.10 * cross.max(1, keepdims=True) + 1e-6)
    return ndimage.gaussian_filter1d(strength, 1, axis=0)


def runs(mask):
    return np.flatnonzero(np.diff(np.r_[False, mask, False])).reshape(-1, 2)


# Strings checked against sustained partials, where octave overlaps and
# beating split held notes. Voicings remain estimates.
STRINGS = {
    11: [
        (0.56, 3.10, [50, 57, 62, 66]),
        (1.82, 5.51, [38]),
        (3.12, 5.51, [59, 64, 67]),
        (5.55, 7.58, [50, 61, 64, 69]),
        (6.91, 7.88, [38]),
        (7.86, 10.28, [50, 69, 74]),
        (7.89, 8.52, [78]),
        (8.53, 9.12, [79]),
        (9.56, 9.85, [81]),
        (9.89, 10.25, [78]),
        (10.3, 12.12, [38, 50, 57, 62, 66]),
    ],
    13: [
        (0.69, 2.88, [48, 60, 63, 67, 72]),
        (2.92, 4.12, [50, 62, 67, 69, 74]),
        (4.16, 5.32, [42, 54, 62, 66, 69, 74]),
        (5.36, 7.67, [43, 67, 70, 74, 79]),
        (7.69, 8.8, [52, 71, 74, 79]),
        (8.82, 9.94, [49, 64, 73, 76, 81]),
        (9.97, 11.06, [50]),
        (9.97, 12.22, [62, 74, 77, 81]),
        (11.09, 12.22, [48]),
        (12.27, 15.2, [43, 67, 74, 76, 79]),
    ],
}

# Approximate hand readings for the slow sweep and resonant/noise patches.
# Onsets in seconds from CUTS, pitches inferred from relative peaks and hand
# positions. Absolute key for these patches is particularly uncertain.
GESTURES = {
    68: [
        (0.1, 3.2, [36, 48, 55, 60, 67, 72]),
        (3.2, 5.7, [43, 58, 62, 65, 67]),
        (5.7, 8.6, [41, 57, 60, 62, 65]),
        (8.6, 10.1, [36, 55, 59, 62, 65]),
        (10.1, 12.5, [36, 55, 59, 62, 64]),
    ],
    74: [
        (1.26, 3.4, [46, 69]),
        (1.55, 2.1, [65]),
        (1.8, 3.5, [62]),
        (2.1, 2.55, [64]),
        (2.65, 3.45, [65]),
        (3.2, 5.5, [67]),
        (3.45, 5.5, [48]),
        (4, 4.55, [65]),
        (4.6, 4.9, [64]),
        (4.96, 5.8, [65]),
        (5.58, 7.3, [45]),
        (5.9, 6.6, [72]),
        (6.2, 6.8, [76]),
        (6.5, 7.2, [79]),
        (7, 8.4, [81]),
        (7.5, 8.3, [50]),
        (8, 8.5, [78]),
        (8.6, 9.5, [74]),
        (9, 10, [57, 69]),
        (10.6, 11.1, [88]),
        (11.3, 11.6, [81]),
    ],
    75: [(0.32, 0.5, [60]), (3.03, 3.27, [84]), (3.5, 3.8, [72]), (5.43, 5.7, [72]), (6.17, 6.4, [48])],
    76: [
        (0.56, 1.1, [60, 67, 72]),
        (2, 2.4, [65, 69]),
        (3.2, 3.7, [67, 74]),
        (4.3, 4.65, [72, 76]),
        (5.18, 5.7, [48]),
    ],
    77: [(0.2, 19.8, [48, 60])],  # noise trigger only
}
# fmt: off
HITS = {
    71: (
        [0.84, 1, 1.15, 1.33, 1.49, 1.63, 1.8, 1.94, 2.26, 2.42, 2.6, 2.77, 3.09, 3.25, 3.44, 3.76,
         3.92, 4.1, 4.28, 4.44, 4.62, 4.94, 5.11, 5.27, 5.45, 5.6, 5.78, 5.93, 6.11, 6.27, 6.43, 6.59,
         6.76, 6.9, 7.05, 7.22, 7.55, 7.89, 8.05],
        [72] * 7 + [79, 79, 72, 72, 79, 79, 72, 84, 84, 72, 88, 88, 72, 91, 91, 88, 88, 86, 86, 84, 84,
         79, 79, 76, 76, 74, 74, 76, 72, 60, 60, 60],
    ),
    72: (
        [1.26, 1.65, 2.01, 2.58, 2.75, 2.91, 3.05, 3.24, 3.46, 4.01, 4.2, 4.36, 4.54, 4.71, 4.88, 5.05,
         5.2, 5.38, 5.56, 5.73, 5.91, 6.24],
        [72, 74, 74, 72, 74, 76, 78, 76, 55, 72, 74, 76, 74, 72, 76, 74, 72, 78, 76, 74, 72, 55],
    ),
    73: (
        [1.17, 1.3, 1.4, 1.65, 1.9, 2.14, 2.4, 3.17, 3.29, 3.4, 3.64, 3.87, 4.11, 4.36, 5.06, 5.21,
         5.33, 5.51, 5.75, 5.97, 6.22, 6.45, 6.67, 6.89, 7.14, 7.36, 7.6, 7.84, 8.08, 9.71, 10.32],
        [56, 58, 56, 54, 53, 54, 56, 68, 70, 68, 66, 65, 66, 68, 56, 58, 56, 54, 53, 51, 68, 66, 65, 63,
         56, 54, 53, 51, 61, 65, 68],
    ),
    78: (
        [0.37, 0.53, 0.71, 0.88, 1.21, 1.62, 1.85, 2.2, 2.51, 2.7, 3.03, 3.42, 3.57, 3.73, 3.91, 4.26,
         4.6, 4.79, 5.27, 5.62, 6.12, 6.34, 6.53, 6.76, 7.02, 7.19, 7.34, 7.55, 7.73],
        [73] * 4 + [68, 66, 65] + [61] * 4 + [54] * 4 + [49] * 3 + [44, 44, 37, 37, 37, 37, 49, 49, 37,
         49, 49],
    ),
}
# fmt: on


def transcribe(p):
    for chart in (STRINGS, GESTURES):
        if p.code in chart:
            return [(on, off, k) for on, off, keys in chart[p.code] for k in keys]
    if p.code in HITS:
        onsets, keys = HITS[p.code]
        limits = onsets[1:] + [onsets[-1] + 0.8]
        return [
            (on, min(end - 0.01, on + (0.14 if p.code != 73 else 1.4 if on == 8.08 else 0.52)), k)
            for on, end, k in zip(onsets, limits, keys, strict=True)
        ]
    a = activation(p)
    a /= np.percentile(a.max(1), 98)
    return events(p, a)


def events(p, a):
    found = []
    # Registers and polyphony from the hands in this take.
    solo = p.code in (31, 32, 41, 42, 43, 44, 45, 46, 47, 48, 51, 55, 57)
    low, high = {
        31: (38, 64),
        32: (36, 65),
        47: (48, 75),
        48: (38, 72),
        51: (43, 78),
        33: (40, 84),
        34: (40, 78),
        65: (36, 82),
        66: (36, 84),
    }.get(p.code, (36, 96))
    a[:, KEYS < low] = 0
    a[:, KEYS > high] = 0
    if solo:
        a = ndimage.gaussian_filter1d(a, 0.8, axis=0)
        a[a < a.max(1, keepdims=True)] = 0
    top = a.max(1)
    for key, curve in zip(KEYS, a.T):
        active = (curve > 0.15) & (curve > 0.37 * top)
        for i, j in runs(active if solo else ndimage.binary_closing(active, iterations=2)):
            peak = curve[i:j].max()
            if j - i < (3 if solo else 4) or peak < (0.26 if solo else 0.36):
                continue
            if not solo and key >= 48 and peak < 0.56 and a[i:j, key - 48].mean() > peak:
                continue
            on = i * HOP
            off = j * HOP
            if p.code in (12, 41, 58):
                on -= 0.04
                off -= min(0.14, (off - on) * 0.3)
            if p.code in (23, 24, 26, 27, 28, 35, 36, 37, 38, 64, 67):
                off -= min(0.22, (off - on) * 0.4)
            found.append((round(max(0, on), 3), round(off, 3), int(key)))
    # Keep at most six simultaneous keys. Discard the weakest candidate
    # when blurred attacks overlap with the preceding chord.
    accepted = []
    for note in sorted(found):
        accepted.append(note)
        active = [n for n in accepted if n[1] > note[0]]
        if len(active) > 6:

            def strength(n):
                start, end, k = n
                return a[round(start / HOP) : round(end / HOP) + 1, k - 36].sum()

            accepted.remove(min(active, key=strength))
    return accepted


NAMES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
CHORDS = {
    (0, 4, 7): "",
    (0, 3, 7): "m",
    (0, 3, 6): "dim",
    (0, 4, 8): "aug",
    (0, 5, 7): "sus4",
    (0, 2, 7): "sus2",
    (0, 4, 7, 10): "7",
    (0, 4, 7, 11): "maj7",
    (0, 3, 7, 10): "m7",
    (0, 3, 6, 10): "m7b5",
    (0, 3, 6, 9): "dim7",
    (0, 4, 7, 9): "6",
    (0, 3, 7, 9): "m6",
    (0, 2, 4, 7): "add9",
    (0, 2, 3, 7): "m(add9)",
    (0, 2, 4, 7, 10): "9",
    (0, 2, 4, 7, 11): "maj9",
    (0, 2, 3, 7, 10): "m9",
    (0, 5, 7, 10): "7sus4",
}


def pitch(k):
    return NAMES[k % 12] + str(k // 12 - 1)


def chord_name(keys):
    for k in keys:
        intervals = tuple(sorted({(n - k) % 12 for n in keys}))
        if intervals in CHORDS:
            name = NAMES[k % 12] + CHORDS[intervals]
            if (keys[0] - k) % 12:
                name += "/" + NAMES[keys[0] % 12]
            return name
    # A triad over a separate bass, e.g. A over D in Strings 1.
    for k in keys[1:]:
        triad = tuple(sorted({(n - k) % 12 for n in keys[1:]}))
        if triad in ((0, 4, 7), (0, 3, 7)):
            return NAMES[k % 12] + CHORDS[triad] + "/" + NAMES[keys[0] % 12]
    return None


def harmony(notes):
    times = sorted({t for on, off, _ in notes for t in (on, off)})
    spans = []
    for t, end in itertools.pairwise(times):
        keys = sorted(k for on, off, k in notes if on <= t < off)
        name = chord_name(keys)
        if not name:
            continue
        if spans and spans[-1][2] == name and spans[-1][1] == t:
            spans[-1][1] = end
        else:
            spans.append([t, end, name])
    return [s for s in spans if round(1000 * (s[1] - s[0])) >= 140]


def save_midi(p, notes):
    import mido

    midi = mido.MidiFile(type=0, ticks_per_beat=500)
    track = midi.add_track(p.name)
    track.append(mido.MetaMessage("set_tempo", tempo=500000))
    last = 0
    for t, down, key in sorted(
        (round(t * 1000), down, k) for on, off, k in notes for t, down in [(on, True), (off, False)]
    ):
        track.append(mido.Message("note_on" if down else "note_off", note=key, velocity=100, time=t - last))
        last = t
    midi.save(p.path("mid"))


def analyse(x):
    # Welch-style averaged stereo power. Third-octave bands from 28 Hz to 14 kHz.
    from scipy.fft import rfft

    frames = np.lib.stride_tricks.sliding_window_view(x, 8192, axis=0)[::4096]
    power = (abs(rfft(frames * np.hanning(8192).astype("f"))) ** 2).mean((0, 1))
    freq = np.fft.rfftfreq(8192, 1 / RATE)
    edges = 1000 * 2 ** ((np.arange(-15, 13) - 0.5) / 3)
    bands = np.histogram(freq, bins=edges, weights=power.astype(float))[0]
    bands /= bands.sum()
    env = np.sqrt((x.reshape(-1, 960, 2) ** 2).mean(1).mean(1))
    width = np.mean(((x[:, 0] - x[:, 1]) / 2) ** 2) / np.mean(x**2)
    return bands, env, width


def package_pair(p):
    # A file:// page cannot fetch neighbouring WAV files for decodeAudioData.
    # Load only the selected pair as a local classic script.
    pair = [base64.b64encode(p.path(f"{side}.wav").read_bytes()).decode("ascii") for side in "AB"]
    p.path("pair.js").write_text("document.currentScript.pair=" + json.dumps(pair), encoding="ascii")


def metrics(a, b):
    power = np.sqrt(np.mean(a * a)), np.sqrt(np.mean(b * b))
    if min(power) <= 0 or not np.isfinite(power).all():
        raise ValueError("Invalid benchmark audio")
    ba, ea, wa = analyse(a)
    bb, eb, wb = analyse(b)
    sa, sb = spectra(a), spectra(b)
    # Cosine in each frame, weighted by energy in the reference. Silence in
    # the model counts against the performance fit.
    norm = np.linalg.norm(sa, axis=1) * np.linalg.norm(sb, axis=1)
    fit = np.average((sa * sb).sum(1) / np.maximum(norm, 1e-8), weights=np.r_[ea, 0] ** 2)
    return {
        "distance": float(np.linalg.norm(np.sqrt(ba) - np.sqrt(bb)) / np.sqrt(2)),
        "frame_cos": float(fit),
        "env_r": float(np.corrcoef(ea, eb)[0, 1]),
        "side_A": float(100 * wa),
        "side_B": float(100 * wb),
        "high_A": float(100 * ba[18:].sum()),
        "high_B": float(100 * bb[18:].sum()),
        "high_db": float(10 * np.log10(max(bb[18:].sum(), 1e-12) / max(ba[18:].sum(), 1e-12))),
        "rms_A": float(20 * np.log10(power[0])),
        "rms_B": float(20 * np.log10(power[1])),
    }


def phase_errors(a, b, notes):
    """Relative RMS error per phase of the performance, in 10 ms frames.

    An attack includes the first 50 ms of any key. A tail starts once all
    keys are up. Concurrent notes contribute to the same stereo frame.
    """
    def levels(x):
        y = np.sqrt((x.reshape(-1, RATE // 100, 2) ** 2).mean((1, 2)))
        return y / np.sqrt(np.mean(y ** 2))

    x, y = levels(a), levels(b)
    t = (np.arange(len(x)) + 0.5) / 100
    attack = np.zeros(len(x), bool)
    down = np.zeros(len(x), bool)
    for on, off, _ in notes:
        attack |= (t >= on) & (t < on + 0.05)
        down |= (t >= on) & (t < off)

    def error(mask):
        if not mask.any():
            return None
        return float(np.sqrt(np.mean((x[mask] - y[mask]) ** 2)))

    tail = ~attack & ~down & (t >= min(on for on, _, _ in notes))
    return dict(attack_error=error(attack), held_error=error(down & ~attack), tail_error=error(tail))


def compare(p, a, b):
    result = metrics(a, b)
    # One common headroom adjustment after matching whole-clip RMS.
    pair = [x / np.sqrt(np.mean(x * x)) for x in (a, b)]
    gain = min(0.12, 0.95 / max(abs(x).max() for x in pair))
    for label, x in zip(("A", "B"), pair):
        sf.write(p.path(label + ".wav"), x * gain, RATE, subtype="PCM_16")
    package_pair(p)
    return result


def estimate(p):
    if p.code < 68 and p.code not in STRINGS:
        templates(p)
    notes = sorted(transcribe(p))
    p.path("score").write_text(
        "".join(f"{on:.3f} {off:.3f} {k}\n" for on, off, k in notes), encoding="ascii"
    )


def benchmark(p):
    notes = []
    for row in p.path("score").read_text(encoding="ascii").splitlines():
        on, off, key = row.split()
        notes.append((float(on), float(off), int(key)))
    save_midi(p, notes)
    raw = p.path("render.wav")
    # Run every filter for half a second before the score begins.
    warm = p.path("warm")
    warm.write_text(
        "".join(f"{on + 0.5:.3f} {off + 0.5:.3f} {k}\n" for on, off, k in notes), encoding="ascii"
    )
    # The renderer truncates to whole samples. Leave a sample of padding.
    render(p, raw, p.end - p.start + 0.5 + 1 / RATE, "--score", warm)
    a = reference(p)
    b = sf.read(raw, start=RATE // 2, frames=len(a), dtype="float32")[0]
    result = compare(p, a, b)
    result.update(phase_errors(a, b, notes))
    chords = harmony(notes) if p.code < 71 else []
    method = "reviewed" if p.code in STRINGS else "template" if p.code < 68 else "gesture"
    refined = OUT / "scores-v3" / p.path("score").name
    if p.code < 68 and refined.exists() and refined.read_bytes() == p.path("score").read_bytes():
        method = "v3"
    return dict(
        code=p.code,
        preset=p.number,
        name=p.name,
        start=p.start,
        end=p.end,
        method=method,
        **result,
        notes=notes,
        chords=chords,
    )


def report(rows):
    with (OUT / "metrics.csv").open("w", newline="", encoding="utf8") as file:
        writer = csv.DictWriter(
            file, [k for k in rows[0] if k not in ("notes", "chords")], extrasaction="ignore"
        )
        writer.writeheader()
        writer.writerows(rows)
    for field in ("notes", "chords"):
        with (OUT / (field + ".csv")).open("w", newline="", encoding="utf8") as file:
            writer = csv.writer(file)
            writer.writerow(
                ["patch", "video_s", "on_s", "off_s"]
                + (["key", "pitch"] if field == "notes" else ["chord"])
            )
            for r in rows:
                for on, off, k in r[field]:
                    writer.writerow(
                        [r["code"], round(r["start"] + on, 3), on, off, k]
                        + ([pitch(k)] if field == "notes" else [])
                    )
    (OUT / "results.js").write_text("const rows = " + json.dumps(rows, allow_nan=False), encoding="utf8")
    shutil.copyfile(ROOT / "tools/factory_player.html", OUT / "index.html")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--transcribe", action="store_true", help="Replace all local .score files")
    args = parser.parse_args()
    if not (OUT / "clean.wav").exists():
        parser.error("Provide renders/video/clean.wav as described in docs/factory-benchmark.md")
    if not args.transcribe and not all(p.path("score").exists() for p in patches()):
        parser.error("Restore the frozen scores or use --transcribe for the first run")
    with ThreadPoolExecutor(4) as pool:
        if args.transcribe:
            list(pool.map(estimate, patches()))
        report(list(pool.map(benchmark, patches())))

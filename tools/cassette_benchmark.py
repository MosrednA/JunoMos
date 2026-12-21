"""Bench tests for the SynthMania group 1 cassette. See docs/factory-benchmark.md."""

import csv
import itertools
import re
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
import soundfile as sf
from scipy import signal

from factory_benchmark import OUT, RATE, ROOT, Patch, analyse, patches, reference, render

STUDY = OUT / "cassette"
AUDITION = (47, 51, 48, 34, 16, 33, 43, 67)


def decode(path: Path) -> list[bytes]:
    # The leader boundaries and thresholds are specific to this 22.05 kHz transfer.
    audio, rate = sf.read(path)
    if rate != 22050 or audio.ndim != 1:
        raise ValueError("Expected the original mono 22050 Hz group 1 transfer")
    filtered = signal.sosfiltfilt(signal.butter(4, [500, 3200], "bandpass", fs=rate, output="sos"), audio)
    edges = np.flatnonzero(np.diff((filtered > 0).astype(int)) == -1)
    periods = np.diff(edges[(edges > 2.8 * rate) & (edges < 43 * rate)])
    first = np.flatnonzero(periods >= 15)
    if not first.size:
        raise ValueError("No start bit")
    # Four slow cycles per zero, seven fast ones per one. Taylor's framing
    # has eleven mark bits, then 18 words with an LSB-first payload.
    bits = "".join(
        ("0" if slow else "1") * round(len(list(group)) / (4 if slow else 7))
        for slow, group in itertools.groupby(periods[first[0]:] > 13)
    )
    blocks = []
    for i in range(63):  # 56 continuous and 7 switch blocks. Exclude the signature.
        block = bits[9 + 209 * i:9 + 209 * (i + 1)]
        starts = range(11, 209, 11)
        if len(block) != 209 or not block.startswith("1" * 11) or any(block[k:k+3] != "110" for k in starts):
            raise ValueError(f"Bad framing in block {i}")
        data = bytes(int(block[k+3:k+11][::-1], 2) for k in starts)
        if data[0] != i or sum(data) % 256:
            raise ValueError(f"Bad sequence or checksum in block {i}")
        blocks.append(data[1:-1])
    return blocks


@dataclass(frozen=True)
class Panel:
    freq: float
    env: float
    pwm: float


def panel(p: Patch, source: str) -> Panel:
    patch = source.split(f'"{p.code} {p.name}"', 1)[1].split("} }", 1)[0]

    def read(field: str) -> float:
        match = re.search(r"\." + field + r" = ([\d.]+),", patch)
        if not match:
            raise ValueError(f"Check {field} in patch {p.code}")
        return float(match[1])

    return Panel(read("vcfFreq"), read("vcfEnv"), read("pwm"))


def current(code: float) -> float:
    # Hypothesis only. Approximate a 0.6 V junction at 18.75 mV per step.
    return max(0.0, (code - 32) / (255 - 32))


def pwm(code: float) -> float:
    # Drive the existing renderer at the equivalent narrowing (panel_laws.h).
    return float(np.interp(0.45 * current(code), [0, .05, .193, .326, .45], [0, 2.5, 5, 7.5, 10]))


def trials(chart: Panel, tape: bytes) -> dict[str, dict[str, float]]:
    # Fig. 7 and Taylor. Only the six named continuous paths vary in the tape trial.
    env, _, kybd, _, _, _, _, sustain, freq, _, _, res, width, _, _, _ = tape
    # Estimate the PWM code from the printed position alone. Keep 248 Hz
    # at FREQ 3 and the 30 kHz ENV trim for the shallower slope trial.
    width_code = max(0., min(255., 127.5 + 29 * (chart.pwm - 5)))
    return {
        "current": {},
        "pwm": {"pwm": pwm(width_code)},
        "panel": {"pwm": pwm(width_code), "freq": 3 + (chart.freq - 3) * 1.5 / 1.6,
                  "env": chart.env * 11.42 / 11.72},
        "tape": {"freq": freq / 25.5, "env": 10 * current(env), "kybd": 10 * current(kybd),
                 "pwm": pwm(width), "s": sustain / 25.5, "res": res / 25.5},
        "freq": {"freq": freq / 25.5},
    }


def measure(p: Patch, chart: Panel, tape: bytes) -> list[tuple[int, str, float, float]]:
    x = reference(p)
    power, envelope, _ = analyse(x)
    rows = []
    with TemporaryDirectory(dir=STUDY) as folder:
        score = Path(folder) / "warm.score"
        notes = (line.split() for line in p.path("score").read_text(encoding="ascii").splitlines())
        score.write_text("".join(f"{float(a)+.5:.3f} {float(b)+.5:.3f} {k}\n" for a,b,k in notes), encoding="ascii")
        for name, changes in trials(chart, tape).items():
            dest = Path(folder) / "render.wav"
            if p.code in AUDITION and name != "pwm":
                dest = STUDY / f"{p.code}.{name}.raw.wav"
            args = [v for k, value in changes.items() for v in ("--set", f"{k}={value:.9f}")]
            render(p, dest, len(x) / RATE + .5 + 1 / RATE, "--score", score, *args)
            y, rate = sf.read(dest, start=RATE // 2, frames=len(x), dtype="float32")
            if rate != RATE or y.shape != x.shape:
                raise ValueError(f"Invalid render for {p.code} {name}")
            bands, rms, _ = analyse(y)
            distance = np.linalg.norm(np.sqrt(power) - np.sqrt(bands)) / np.sqrt(2)
            rows.append((p.code, name, float(distance), float(np.corrcoef(envelope, rms)[0, 1])))
    return rows


if __name__ == "__main__":
    bank = decode(OUT / "cassette.wav")
    source = (ROOT / "dsp/src/presets.cpp").read_text(encoding="utf8")
    ranked = [p for p in patches() if p.code < 68]
    STUDY.mkdir(exist_ok=True)
    with ThreadPoolExecutor(6) as pool, (STUDY / "metrics.csv").open("w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["code", "model", "distance", "env_r"])
        results = pool.map(measure, ranked, [panel(p, source) for p in ranked], bank)
        for i, rows in enumerate(results, 1):
            writer.writerows(rows)
            if i % 8 == 0 or i == len(ranked):
                print(f"{i}/{len(ranked)} patches", flush=True)

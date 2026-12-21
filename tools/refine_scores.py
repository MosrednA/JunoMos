"""Compare performances once with a fixed renderer, then freeze the winning scores locally."""

import csv
import math
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from tempfile import TemporaryDirectory

import soundfile as sf

import factory_benchmark as fb

Note = tuple[float, float, int]
DEST = fb.OUT / "scores-v3"


def read(path: Path) -> list[Note]:
    notes = []
    for line in path.read_text(encoding="ascii").splitlines():
        on, off, k = line.split()
        notes.append((float(on), float(off), int(k)))
    if not notes or any(not (0 <= a < b and math.isfinite(b) and 0 <= k <= 127) for a, b, k in notes):
        raise ValueError(f"Bad notes in {path}")
    return notes


def write(path: Path, notes: list[Note], offset: float) -> None:
    path.write_text("".join(f"{a+offset:.3f} {b+offset:.3f} {k}\n" for a, b, k in notes), encoding="ascii")


def playable(notes: list[Note]) -> bool:
    if any(not (0 <= k <= 127 and round(a, 3) < round(b, 3)) for a, b, k in notes):
        return False
    for t, _, _ in notes:
        down = [k for a, b, k in notes if a <= t < b]
        if len(down) > 6 or len(set(down)) != len(down):
            return False
    return True


def align(old: list[Note], blink: list[Note]) -> tuple[list[Note], list[Note]]:
    # Blink has already been corrected for RANGE. The sub can make it
    # report one octave low. Vote by onset matches before transferring timing.
    def matches(shift):
        pairs = sorted((abs(t - a), i, j) for i, (t, _, k) in enumerate(old)
                       for j, (a, _, key) in enumerate(blink) if key + shift == k and abs(t - a) <= .08)
        found, used = {}, set()
        for _, i, j in pairs:
            if i not in found and j not in used:
                found[i] = j
                used.add(j)
        return found

    shift, pairs = max(((s, matches(s)) for s in (0, 12, -12)), key=lambda p: len(p[1]))
    corrected = [(a, b, k + shift) for a, b, k in blink]
    timed = [corrected[pairs[i]] if i in pairs else note for i, note in enumerate(old)]
    return corrected, sorted(timed)


def candidates(p: fb.Patch, old: list[Note]):
    yield "v2", old
    if p.code >= 68:
        return
    filename = f"{p.code}.score"
    reviewed = fb.OUT / "reviewed" / filename
    if reviewed.exists():
        yield "reviewed", read(reviewed)
    corrected, timed = align(old, read(fb.OUT / "blink" / filename))
    yield "octave", corrected
    if timed != corrected:
        yield "timing", timed


def choose(p: fb.Patch):
    old = read(fb.OUT / "scores-v2" / f"{p.code}.score")
    ref = fb.reference(p)
    trials = []
    with TemporaryDirectory() as tmp:
        warm, wav = Path(tmp) / "take.score", Path(tmp) / "take.wav"
        for label, notes in candidates(p, old):
            if not playable(notes):
                if label == "v2":
                    raise ValueError(f"Check polyphony on {p.code}")
                continue
            write(warm, notes, .5)
            fb.render(p, wav, len(ref) / fb.RATE + .5001, "--score", warm)
            x = sf.read(wav, start=fb.RATE // 2, frames=len(ref), dtype="float32")[0]
            m = fb.metrics(ref, x)
            trials.append((notes, dict(code=p.code, source=label, count=len(notes),
                                       distance=m["distance"], cosine=m["frame_cos"], envelope=m["env_r"])))
    # These are performance estimates. Require consistent time and pitch
    # evidence and veto substantial spectral regressions against the old score.
    base = trials[0][1]
    viable = [(notes, m) for notes, m in trials if m["cosine"] >= base["cosine"] - .005
              and m["envelope"] >= base["envelope"] - .005 and m["distance"] <= base["distance"] + .01]
    notes, best = max(viable, key=lambda pair: pair[1]["cosine"] + pair[1]["envelope"] - pair[1]["distance"])
    write(DEST / f"{p.code}.score", notes, 0)
    return [dict(**m, selected=int(m is best)) for _, m in trials]


if __name__ == "__main__":
    DEST.mkdir(exist_ok=True)
    with ThreadPoolExecutor(8) as pool:
        results = list(pool.map(choose, fb.patches()))
    with (DEST / "selection.csv").open("w", newline="", encoding="utf8") as file:
        writer = csv.DictWriter(file, results[0][0].keys())
        writer.writeheader()
        for group in results:
            writer.writerows(group)
    print("Selected", len(results), "scores in", DEST)

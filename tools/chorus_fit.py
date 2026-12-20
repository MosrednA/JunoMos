"""Reads the chorus from a recording of one sustained note: for each channel the
delay of the wet copy over time, D(t), and the wet copy's gain per harmonic.

Model per harmonic k at frequency f_k, after demodulation:
    Z_k(t) = c_k + a_k * exp(-j 2 pi f_k D(t))
c_k is the dry phasor, a_k the wet one. D(t) is found per frame as the delay
that makes the wet parts of all harmonics most coherent; then c_k, a_k by
least squares; repeated a few times.

The pitch is taken from the take without chorus, which must lie beside each
file under the same name with "Chorus0" (for example SawChorus1.wav and
SawChorus0.wav), so the takes must be named that way. Prints JSON; also
writes each channel's delay curve next to the file as .npy.

usage: python tools/chorus_fit.py <wav> [more wavs]
"""
import sys
import json
import re
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfiltfilt


def load(path):
    rate, data = wavfile.read(path)
    if data.dtype == np.int32:
        data = data / 2147483648.0
    elif data.dtype == np.int16:
        data = data / 32768.0
    data = np.asarray(data, dtype=np.float64)
    if data.ndim == 1:
        data = data[:, None]
    return rate, data


def segment(x, rate):
    mono = np.abs(x).mean(axis=1)
    win = int(0.02 * rate)
    env = np.convolve(mono, np.ones(win) / win, mode="same")
    on = np.where(env > 0.3 * env.max())[0]
    start, end = on[0] + int(0.35 * rate), on[-1] - int(0.15 * rate)
    return start, end


def fundamental(x, rate):
    n = len(x)
    spec = np.abs(np.fft.rfft(x * np.hanning(n), 16 * n))
    freqs = np.fft.rfftfreq(16 * n, 1.0 / rate)
    band = (freqs > 60) & (freqs < 400)
    return freqs[band][np.argmax(spec[band])]


def demodulate(x, rate, f, sos, step):
    t = np.arange(len(x)) / rate
    z = sosfiltfilt(sos, x * np.exp(-2j * np.pi * f * t))
    return 2.0 * z[::step]


def analyse_channel(x, rate, f0, kmax_hz=6000.0):
    step = int(rate / 1000)  # frames at 1 kHz
    sos = butter(4, 45.0, fs=rate, output="sos")
    ks = np.arange(1, int(kmax_hz / f0) + 1)
    Z = np.array([demodulate(x, rate, k * f0, sos, step) for k in ks])  # K x T
    trim = 60  # frames lost to the filter's edges
    Z = Z[:, trim:-trim]
    fk = ks * f0
    T = Z.shape[1]

    grid = np.arange(0.2e-3, 8.5e-3, 0.005e-3)
    use = fk < 3500.0
    steer = np.exp(2j * np.pi * np.outer(grid, fk[use]))  # G x K'

    c = Z.mean(axis=1)
    a = np.zeros_like(c)
    D = np.zeros(T)
    for _ in range(4):
        W = (Z - c[:, None]) / np.where(np.abs(c) > 0, c, 1)[:, None]
        W = W[use] / (np.abs(W[use]).mean(axis=1, keepdims=True) + 1e-12)
        score = np.abs(steer @ W)  # G x T
        D = grid[np.argmax(score, axis=0)]
        E = np.exp(-2j * np.pi * np.outer(fk, D))  # K x T
        for i in range(len(ks)):
            A = np.stack([np.ones(T), E[i]], axis=1)
            sol, *_ = np.linalg.lstsq(A, Z[i], rcond=None)
            c[i], a[i] = sol
    gain_db = 20 * np.log10(np.abs(a) / np.abs(c))
    residual = Z - c[:, None] - a[:, None] * E
    fit = 1 - (np.abs(residual) ** 2).sum() / (np.abs(Z - Z.mean(axis=1, keepdims=True)) ** 2).sum()
    return {"f0": f0, "fk": fk, "D": D, "gain_db": gain_db, "phase": np.angle(a / c), "fit": fit}


def rate_of(D):
    d = D - D.mean()
    n = len(d)
    spec = np.abs(np.fft.rfft(d * np.hanning(n), 64 * n))
    freqs = np.fft.rfftfreq(64 * n, 1.0 / 1000.0)
    band = (freqs > 0.2) & (freqs < 20)
    return freqs[band][np.argmax(spec[band])]


def shape_of(D):
    """RMS over half the peak-to-peak: 0.577 for a triangle, 0.707 for a sine."""
    d = D - 0.5 * (np.percentile(D, 99) + np.percentile(D, 1))
    half = 0.5 * (np.percentile(D, 99) - np.percentile(D, 1))
    return float(np.sqrt((d ** 2).mean()) / half) if half > 0 else float("nan")


def precise_f0(path):
    """From the take without chorus: the phase slope of harmonic 10."""
    rate, data = load(path)
    start, end = segment(data, rate)
    x = data[start:end, 0]
    f0 = fundamental(x, rate)
    step = int(rate / 1000)
    sos = butter(4, 45.0, fs=rate, output="sos")
    for k in (1, 4, 10):
        z = demodulate(x, rate, k * f0, sos, step)[60:-60]
        f0 += np.polyfit(np.arange(len(z)) / 1000.0, np.unwrap(np.angle(z)), 1)[0] / (2 * np.pi) / k
    return f0


def main():
    out = {}
    f0s = {}
    for path in sys.argv[1:]:
        rate, data = load(path)
        start, end = segment(data, rate)
        dry = re.sub(r"Chorus[0-9p]+\.wav$", "Chorus0.wav", path)
        if dry not in f0s:
            f0s[dry] = precise_f0(dry)
        f0 = f0s[dry]
        result = {"duration": (end - start) / rate}
        chans = []
        for ch in range(data.shape[1]):
            r = analyse_channel(data[start:end, ch], rate, f0)
            D = r["D"] * 1e3
            bands = {}
            for lo, hi in [(100, 300), (300, 1000), (1000, 2000), (2000, 3500), (3500, 5000), (5000, 6000)]:
                m = (r["fk"] >= lo) & (r["fk"] < hi)
                if m.any():
                    bands[f"{lo}-{hi}"] = round(float(np.median(r["gain_db"][m])), 2)
            chans.append({
                "f0": round(float(r["f0"]), 3),
                "fit": round(float(r["fit"]), 3),
                "delay_ms_p1_p99": [round(float(np.percentile(D, 1)), 3), round(float(np.percentile(D, 99)), 3)],
                "delay_mean_ms": round(float(D.mean()), 3),
                "rate_hz": round(float(rate_of(D)), 3),
                "shape": round(shape_of(D), 3),
                "wet_gain_db_by_band": bands,
                "D": D,
            })
        if len(chans) == 2:
            dl, dr = chans[0]["D"], chans[1]["D"]
            result["lr_delay_correlation"] = round(float(np.corrcoef(dl, dr)[0, 1]), 3)
        for c in chans:
            np.save(path + f".D{chans.index(c)}.npy", c["D"])
            del c["D"]
        result["channels"] = chans
        out[path.replace("\\", "/").split("/")[-2] + "/" + path.replace("\\", "/").split("/")[-1]] = result
    print(json.dumps(out, indent=1))


if __name__ == "__main__":
    main()

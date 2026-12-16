#!/usr/bin/env python3
"""Cuts recorded CC0 sounds into the files the game plays.

prepare_sounds.py RECORDINGS OUTPUT
  RECORDINGS  folder with <freesound id>.mp3 (pages and hashes: SourceAssets/LICENSES.csv)
  OUTPUT      SourceAssets/Sounds

Every step is a different event of a recording, never a shifted copy. 48 kHz mono PCM16.
Needs ffmpeg, numpy and scipy.
"""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import scipy.io.wavfile as wavfile
import scipy.signal as sg

RATE = 48000

# bank: recording, starts of the events in seconds, longest length, high pass, low pass, loudness of a walk in LUFS
STEPS = {
    "foot_concrete": ("770084", [1.43, 2.14, 3.49, 5.42, 6.74, 9.44, 10.82, 14.12], .46, 55, 11000, -25.0),
    "foot_tile": ("170506", [2.31, 3.61, 4.92, 7.50, 8.76, 10.04, 13.94, 15.28], .42, 130, 14000, -25.5),
    "foot_metal": ("834029", [.57, 1.08, 1.58, 2.17, 2.67, 3.24, 3.73, 4.38], .46, 90, 15000, -24.5),
    "foot_wet": ("338106", [1.62, 2.54, 4.37, 5.55, 8.14, 9.08, 16.55, 17.14], .44, 60, 15000, -25.5),
    "foot_rubber": ("546826", [.66, 1.40, 2.22, 3.00, 3.85, 4.59, 5.44, 6.25], .40, 60, 5200, -27.5),
    "foot_soil": ("854495", [.22, .77, 1.98, 2.69, 3.36, 9.15, 10.37, 11.21], .42, 90, 9000, -26.0),
}
LANDINGS = ("732580", [.47, 2.21, 6.38, 9.92], .75, 70, 9000, -21.0)
DRIPS = ("530730", [4.05, 11.92, 19.09, 26.50], .75, 300, 15000, -11.0)

# loop: list of (recording, start, gain dB), length, high pass, low pass, loudness
LOOPS = {
    "vent_loop": ([("848969", 20.0, 0.0)], 42.0, 45, 3600, -31.0),
    "pool_roomtone": ([("451616", 1.0, 0.0), ("159732", 1.0, -9.0)], 25.0, 45, 2600, -30.0),
    "water_low": ([("577323", 2.0, 0.0)], 41.0, 240, 7000, -31.0),
    "forest_wind": ([("858679", 244.0, 0.0), ("848978", 99.5, 5.0)], 37.0, 70, 13000, -26.0),
    "traffic": ([("208502", 1.0, 0.0)], 58.0, 45, 1800, -27.0),
}
CROSS = 2.0

# the gate: a slab that starts to move, grinds and comes to rest: (start, length) of the grinding, start of the rest
GATES = [((5.05, 1.75), 1.28), ((7.35, 1.60), 4.76), ((10.15, 1.95), 1.28)]


def load(folder, name):
    with tempfile.NamedTemporaryFile(suffix=".wav") as t:
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(folder / (name + ".mp3")), "-ar", str(RATE), "-ac", "1", "-c:a", "pcm_f32le", t.name], check=True)
        return wavfile.read(t.name)[1].astype(np.float64)


def band(a, low, high):
    a = sg.sosfiltfilt(sg.butter(2, low, "highpass", fs=RATE, output="sos"), a)
    return sg.sosfiltfilt(sg.butter(2, high, "lowpass", fs=RATE, output="sos"), a)


def loudness(a):
    with tempfile.NamedTemporaryFile(suffix=".wav") as t:
        wavfile.write(t.name, RATE, a.astype(np.float32))
        log = subprocess.run(["ffmpeg", "-hide_banner", "-i", t.name, "-af", "ebur128=peak=true", "-f", "null", "-"], capture_output=True, text=True).stderr
    return float(re.findall(r"I:\s+(-?[\d.]+) LUFS", log)[-1])


def fades(a, head, tail):
    a = a.copy()
    h, t = int(head * RATE), int(tail * RATE)
    a[:h] *= .5 - .5 * np.cos(np.linspace(0, np.pi, h))
    a[-t:] *= .5 + .5 * np.cos(np.linspace(0, np.pi, t))
    a[0] = a[-1] = 0
    return a


def event(a, at, length):
    """One event: starts 8 ms before its attack, ends before the next one or when the tail has faded."""
    i = int(at * RATE)
    window = a[max(0, i - int(.06 * RATE)):i + int(.06 * RATE)]
    env = np.sqrt(np.convolve(window ** 2, np.ones(96) / 96, "same"))
    top = env.max()
    first = int(np.argmax(env > top * .12))
    start = max(0, max(0, i - int(.06 * RATE)) + first - int(.008 * RATE))
    piece = a[start:start + int(length * RATE)]
    env = np.sqrt(np.convolve(piece ** 2, np.ones(960) / 960, "same"))
    # cut before something new begins
    late = int(.24 * RATE)
    floor = np.minimum.accumulate(env[late:]) if len(env) > late else env[-1:]
    rise = np.nonzero(env[late:] > floor * 2.6 + top * .004)[0]
    end = late + int(rise[0]) - int(.015 * RATE) if len(rise) else len(piece)
    return fades(piece[:max(end, int(.16 * RATE))], .004, .09 if end > int(.25 * RATE) else .05)


def store(folder, name, a):
    peak = np.abs(a).max()
    assert peak < .97, (name, peak)
    rng = np.random.default_rng(1)
    q = a * 32767 + (rng.random(len(a)) - rng.random(len(a))) * .5
    q[0] = q[-1] = 0
    wavfile.write(folder / (name + ".wav"), RATE, np.clip(np.round(q), -32768, 32767).astype(np.int16))
    return 20 * np.log10(peak + 1e-9)


def walk(pieces, gap=.35):
    """A walk made of all events, as it is heard in the game."""
    n = int((len(pieces) * 3 * gap + 1) * RATE)
    out = np.zeros(n)
    for k in range(len(pieces) * 3):
        p = pieces[(k * 5) % len(pieces)]
        s = int(k * gap * RATE)
        out[s:s + len(p)] += p[:n - s]
    return out


def even(pieces, keep=.35):
    """Brings the events to a common level and keeps a part of their natural differences."""
    level = np.array([20 * np.log10(np.sqrt(np.mean(p[:int(.2 * RATE)] ** 2)) + 1e-9) for p in pieces])
    middle = np.median(level)
    return [p * 10 ** ((middle - l) * (1 - keep) / 20) for p, l in zip(pieces, level)]


def soft(a, ceiling=.60):
    """Only the rare highest peaks are rounded."""
    over = np.abs(a) > ceiling
    a = a.copy()
    a[over] = np.sign(a[over]) * (ceiling + (1 - ceiling) * np.tanh((np.abs(a[over]) - ceiling) / (1 - ceiling)) * .75)
    return a


def main():
    src, out = Path(sys.argv[1]), Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    for bank, (name, starts, length, low, high, target) in STEPS.items():
        a = band(load(src, name), low, high)
        pieces = even([event(a, s, length) for s in starts])
        gain = 10 ** ((target - loudness(walk(pieces))) / 20)
        peaks = [store(out, "%s_%02d" % (bank, i + 1), soft(p * gain)) for i, p in enumerate(pieces)]
        print("%-14s %s  lengths %s  peaks %s" % (bank, name, " ".join("%.2f" % (len(p) / RATE) for p in pieces), " ".join("%.0f" % p for p in peaks)))
    name, starts, length, low, high, target = LANDINGS
    a = band(load(src, name), low, high)
    pieces = even([event(a, s, length) for s in starts])
    gain = 10 ** ((target - loudness(walk(pieces, .8))) / 20)
    print("landing", name, [round(store(out, "landing_%02d" % (i + 1), soft(p * gain)), 1) for i, p in enumerate(pieces)])
    name, starts, length, low, high, target = DRIPS
    a = band(load(src, name), low, high)
    for i, s in enumerate(starts):
        p = event(a, s, length)
        # the echo of the recording is kept, the next drop is not
        p = p / np.abs(p).max() * 10 ** (target / 20)
        print("drip", i + 1, "%.2f s" % (len(p) / RATE), round(store(out, "drip_%02d" % (i + 1), p), 1))
    grind, rest = band(load(src, "844329"), 45, 4200), band(load(src, "876483"), 40, 2200)
    for i, ((start, length), end) in enumerate(GATES):
        body = fades(grind[int(start * RATE):int((start + length) * RATE)], .12, .55)
        body *= .11 / np.sqrt(np.mean(body ** 2))
        stop = fades(rest[int(end * RATE):int((end + .9) * RATE)], .004, .5)
        stop *= .62 / np.abs(stop).max()
        at = int((length - .42) * RATE)
        mix = np.zeros(at + len(stop))
        mix[:len(body)] += body[:len(mix)]
        mix[at:] += stop
        mix *= 10 ** ((-24.0 - loudness(np.concatenate([mix, np.zeros(RATE // 2)]))) / 20)
        print("gate", i + 1, "%.2f s" % (len(mix) / RATE), round(store(out, "gate_mechanical_%02d" % (i + 1), soft(mix)), 1))
    for loop, (parts, length, low, high, target) in LOOPS.items():
        n, c = int(length * RATE), int(CROSS * RATE)
        total = np.zeros(n + c)
        for name, start, db in parts:
            a = load(src, name)
            s = int(start * RATE)
            piece = a[s:s + n + c]
            assert len(piece) == n + c, (loop, name, len(a) / RATE)
            total += piece / np.sqrt(np.mean(piece ** 2)) * 10 ** (db / 20)
        total = band(total, low, high)
        # the tail fades into the head with equal power
        t = np.linspace(0, np.pi / 2, c)
        body = total[:n].copy()
        body[:c] = total[:c] * np.sin(t) + total[n:n + c] * np.cos(t)
        body *= 10 ** ((target - loudness(body)) / 20)
        peak = np.abs(body).max()
        body = soft(body)
        q = np.clip(np.round(body * 32767), -32768, 32767).astype(np.int16)
        wavfile.write(out / (loop + ".wav"), RATE, q)
        seam = abs(float(q[0]) - float(q[-1])) / 32768
        print("%-14s %.0f s  peak %.1f dB  seam %.5f" % (loop, length, 20 * np.log10(peak), seam))


if __name__ == "__main__":
    main()

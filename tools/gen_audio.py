#!/usr/bin/env python3
"""Fireline audio generator: synthesizes all SFX and music loops (22050 Hz, mono, 16-bit WAV).
Run from project root:  python3 tools/gen_audio.py  ->  assets/sfx/*.wav, assets/music/*.wav
"""
import math, os, wave
import numpy as np
try:
    from scipy.signal import lfilter
except Exception:  # pragma: no cover
    lfilter = None

SR = 22050
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SFX = os.path.join(ROOT, "assets", "sfx")
MUS = os.path.join(ROOT, "assets", "music")
os.makedirs(SFX, exist_ok=True)
os.makedirs(MUS, exist_ok=True)
RNG = np.random.default_rng(7)


def mtof(m):
    return 440.0 * 2 ** ((m - 69) / 12)


def lp(x, fc):
    a = 1 - math.exp(-2 * math.pi * fc / SR)
    if lfilter is not None:
        return lfilter([a], [1, -(1 - a)], x)
    y = np.empty_like(x)
    s = 0.0
    for i, v in enumerate(x):
        s += a * (v - s)
        y[i] = s
    return y


def hp(x, fc):
    return x - lp(x, fc)


def osc(kind, f, n):
    if np.isscalar(f):
        ph = 2 * np.pi * f * np.arange(n) / SR
    else:
        ph = 2 * np.pi * np.cumsum(f) / SR
    cyc = (ph / (2 * np.pi)) % 1
    if kind == "sine":
        return np.sin(ph)
    if kind == "square":
        return np.where(cyc < 0.5, 1.0, -1.0)
    if kind == "saw":
        return 2 * cyc - 1
    return 4 * np.abs(cyc - 0.5) - 1  # tri


def env(n, a=0.005, d=0.05, s=0.6, r=0.05):
    e = np.ones(n)
    na, nd, nr = int(a * SR), int(d * SR), int(r * SR)
    na = min(na, n)
    e[:na] = np.linspace(0, 1, max(na, 1))
    nd = min(nd, n - na)
    if nd > 0:
        e[na:na + nd] = np.linspace(1, s, nd)
    e[na + nd:] = s
    nr = min(nr, n)
    if nr > 0:
        e[n - nr:] *= np.linspace(1, 0, nr)
    return e


def tone(f, dur, kind="sine", vol=0.5, a=0.005, d=0.05, s=0.6, r=0.05):
    n = int(dur * SR)
    return osc(kind, f, n) * env(n, a, d, s, r) * vol


def noise(dur, vol=0.5, decay=8.0):
    n = int(dur * SR)
    t = np.arange(n) / SR
    return RNG.uniform(-1, 1, n) * np.exp(-decay * t) * vol


def sweep(f0, f1, dur, kind="square", vol=0.5, decay=6.0):
    n = int(dur * SR)
    t = np.arange(n) / SR
    f = f0 * (f1 / f0) ** (t / dur)
    return osc(kind, f, n) * np.exp(-decay * t) * vol


def save(path, x, peak=0.85):
    m = np.max(np.abs(x)) or 1.0
    x = np.clip(x / m * peak, -1, 1)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes((x * 32767).astype(np.int16).tobytes())


def cat(*parts, gap=0.0):
    out = []
    for p in parts:
        out.append(p)
        if gap:
            out.append(np.zeros(int(gap * SR)))
    return np.concatenate(out)


def mix(*parts):
    n = max(len(p) for p in parts)
    out = np.zeros(n)
    for p in parts:
        out[:len(p)] += p
    return out


# ----------------------------------------------------------------- SFX
def make_sfx():
    save(f"{SFX}/shoot.wav", mix(sweep(1100, 260, 0.14, "square", 0.45, 14), sweep(550, 130, 0.14, "saw", 0.2, 14)))
    save(f"{SFX}/hit.wav", mix(noise(0.09, 0.8, 40), sweep(220, 90, 0.09, "sine", 0.7, 30)))
    save(f"{SFX}/die.wav", mix(sweep(420, 70, 0.28, "saw", 0.5, 9), lp(noise(0.28, 0.9, 12), 2200)))
    save(f"{SFX}/hurt.wav", mix(sweep(160, 50, 0.3, "sine", 0.9, 8), lp(noise(0.3, 0.8, 9), 900)))
    save(f"{SFX}/pickup.wav", cat(tone(mtof(84), 0.07, "square", .35, d=.02, s=.5, r=.02), tone(mtof(88), 0.07, "square", .35, d=.02, s=.5, r=.02),
                                 tone(mtof(91), 0.12, "square", .35, d=.04, s=.4, r=.06)))
    save(f"{SFX}/click.wav", tone(880, 0.05, "tri", 0.6, a=.002, d=.02, s=.3, r=.02))
    save(f"{SFX}/blip.wav", tone(620, 0.022, "square", 0.3, a=.001, d=.01, s=.5, r=.008))
    n = noise(0.3, 1.0, 0)
    t = np.arange(len(n)) / SR
    save(f"{SFX}/skip.wav", hp(n, 2500) * np.sin(np.pi * t / 0.3) ** 1.5 * 0.6)
    n = noise(0.2, 1.0, 0)
    t = np.arange(len(n)) / SR
    save(f"{SFX}/dash.wav", lp(hp(n, 800), 5000) * np.sin(np.pi * t / 0.2) * 0.7)
    save(f"{SFX}/levelup.wav", cat(*[tone(mtof(m), 0.11, "square", .35, d=.03, s=.6, r=.03) for m in (72, 76, 79)],
                                  mix(tone(mtof(84), 0.4, "square", .35, d=.1, s=.5, r=.2), tone(mtof(88), 0.4, "tri", .3, d=.1, s=.5, r=.2))))
    notes = (76, 79, 83, 79, 83, 88)
    save(f"{SFX}/secret.wav", cat(*[tone(mtof(m), 0.09, "tri", .55, d=.03, s=.5, r=.03) for m in notes[:-1]],
                                 mix(tone(mtof(88), 0.5, "tri", .5, d=.1, s=.5, r=.3), tone(mtof(95), 0.5, "sine", .3, d=.1, s=.5, r=.3))))
    fan = [(60, .16), (64, .16), (67, .16), (72, .32), (67, .16), (72, .6)]
    save(f"{SFX}/clear.wav", cat(*[mix(tone(mtof(m), d, "square", .3, d=.05, s=.6, r=.05), tone(mtof(m - 12), d, "saw", .15, d=.05, s=.6, r=.05)) for m, d in fan]))
    save(f"{SFX}/gameover.wav", cat(*[tone(mtof(m), 0.22, "saw", .35, d=.06, s=.5, r=.08) for m in (62, 58, 55, 50)]))


# ----------------------------------------------------------------- music
class Buf:
    def __init__(s, sec):
        s.n = int(sec * SR)
        s.x = np.zeros(s.n)

    def add(s, t, w):
        i = int(t * SR)
        idx = (np.arange(len(w)) + i) % s.n
        np.add.at(s.x, idx, w)


def kick():
    return sweep(150, 42, 0.22, "sine", 1.0, 14)


def snare():
    return mix(noise(0.16, 0.7, 22), sweep(260, 150, 0.12, "tri", 0.5, 25))


def hat(v=1.0):
    return hp(noise(0.05, 0.35 * v, 60), 6000)


PROG = [(50, (0, 3, 7)), (46, (0, 4, 7)), (53, (0, 4, 7)), (48, (0, 4, 7))]  # Dm Bb F C


def music_battle():
    bpm, bars = 132, 16
    beat = 60 / bpm
    b = Buf(bars * 4 * beat)
    motif = {0: [(0, 24, .5), (.5, 22, .5), (1, 19, 1), (2.5, 22, .5), (3, 24, 1)],
             1: [(0, 22, .5), (.5, 19, .5), (1, 17, 1), (2.5, 19, .5), (3, 22, 1)],
             2: [(0, 24, .5), (.5, 21, .5), (1, 17, 1), (2.5, 21, .5), (3, 24, 1)],
             3: [(0, 24, .5), (.5, 19, .5), (1, 24, 1), (2.5, 26, .5), (3, 24, 1)]}
    for bar in range(bars):
        root, ch = PROG[bar % 4]
        t0 = bar * 4 * beat
        for bt in range(4):
            t = t0 + bt * beat
            b.add(t, kick() * 0.8)
            if bt in (1, 3):
                b.add(t, snare() * 0.6)
            b.add(t, hat())
            b.add(t + beat / 2, hat(0.6))
        for k, off in enumerate((0, 0, 12, 0, 0, 0, 12, 7)):
            b.add(t0 + k * beat / 2, lp(tone(mtof(root - 12 + off), beat / 2, "saw", .45, a=.004, d=.05, s=.7, r=.04), 1100))
        for k in range(16):
            n = root + 12 + ch[(k * 3) % 3] + (12 if k % 8 >= 4 else 0)
            b.add(t0 + k * beat / 4, tone(mtof(n), beat / 4, "square", .11, a=.002, d=.03, s=.5, r=.02))
        if bar >= 4 and bar % 8 >= 4 or bar >= 8:
            for off, m, dur in motif[bar % 4]:
                b.add(t0 + off * beat, lp(tone(mtof(root + m), dur * beat, "saw", .22, a=.01, d=.08, s=.6, r=.08), 3500))
    return b.x


def music_menu():
    bpm, bars = 84, 8
    beat = 60 / bpm
    b = Buf(bars * 4 * beat)
    for bar in range(bars):
        root, ch = PROG[(bar // 2) % 4]
        t0 = bar * 4 * beat
        if bar % 2 == 0:
            for off in ch:
                for det in (0, 0.4):
                    b.add(t0, lp(tone(mtof(root + off + 12) + det, 8 * beat, "saw", .13, a=1.0, d=1.0, s=.8, r=1.2), 1400))
            b.add(t0, tone(mtof(root - 12), 8 * beat, "sine", .5, a=.3, d=.5, s=.8, r=.6))
        for k in range(8):
            n = root + 24 + ch[(k * 2) % 3] + (12 if k == 7 else 0)
            b.add(t0 + k * beat / 2, tone(mtof(n), 1.2, "sine", .22, a=.003, d=.9, s=0, r=.2))
    return b.x


def music_story():
    bpm, bars = 66, 8
    beat = 60 / bpm
    b = Buf(bars * 4 * beat)
    mel = [0, 3, 7, 10, 7, 3, 5, 3]
    for bar in range(bars):
        root, ch = PROG[(bar // 2) % 4]
        t0 = bar * 4 * beat
        if bar % 2 == 0:
            for off in ch:
                b.add(t0, lp(tone(mtof(root + off), 8 * beat, "tri", .25, a=1.6, d=1.0, s=.8, r=1.5), 1000))
        for k in range(4):
            b.add(t0 + k * beat, tone(mtof(root + 24 + mel[(bar * 4 + k) % 8]), 2.0, "sine", .3, a=.004, d=1.6, s=0, r=.3))
    return b.x


def main():
    make_sfx()
    save(f"{MUS}/battle.wav", lp(music_battle(), 9000), 0.8)
    save(f"{MUS}/menu.wav", music_menu(), 0.75)
    save(f"{MUS}/story.wav", music_story(), 0.75)
    for d in (SFX, MUS):
        for f in sorted(os.listdir(d)):
            with wave.open(os.path.join(d, f)) as w:
                print(f"{f:14s} {w.getnframes() / SR:6.2f}s")


if __name__ == "__main__":
    main()

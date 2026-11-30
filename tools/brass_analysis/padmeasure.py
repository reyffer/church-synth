#!/usr/bin/env python3
"""Held, soft brass chords (brass_pad.mid): onset, level and brightness over time, vibrato /
wobble, spectrum, chord change. Usage: padmeasure.py pad.mid a.wav [b.wav ...] -> JSON"""
import sys, os, json, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *
from scipy.signal import stft
def hz(k): return 440.0 * 2 ** ((k - 69) / 12)
def measure(path, notes):
    x = load(path); m = x.mean(1); s = (x[:, 0] - x[:, 1]) / 2
    e, te = rms_env(m, 0.01, 0.002)
    R = {}
    starts = sorted(set(round(n[0], 3) for n in notes))
    t0 = starts[0]
    seg = e[(te >= t0) & (te < 5.3)]; ts = te[(te >= t0) & (te < 5.3)] - t0
    pk = seg.max()
    for g in (20, 10, 6, 3):
        R[f'chord 1: to -{g} dB of its max (ms)'] = ts[np.argmax(seg >= pk * 10 ** (-g / 20))] * 1000
    R['chord 1: time of max (s)'] = ts[np.argmax(seg)]
    for a, b in ((0.3, 0.6), (1, 1.5), (2, 2.5), (3, 3.5), (4.5, 5.2)):
        R[f'chord 1 level {a}-{b} s (dB vs max)'] = db(seg[(ts >= a) & (ts < b)].mean() / pk)
    f, t, Z = stft(m, SR, nperseg=4096, noverlap=4096 - 480)
    P = np.abs(Z) ** 2
    def cen(p, lo=80, hi=12000):
        b = (f >= lo) & (f < hi); return (f[b] * p[b]).sum() / p[b].sum()
    for a, b in ((0.02, 0.1), (0.1, 0.25), (0.25, 0.5), (0.5, 1.0), (1, 2), (2, 3.5), (3.5, 5.2)):
        sel = (t >= t0 + a) & (t < t0 + b)
        R[f'chord 1 centroid {a}-{b} s (Hz)'] = cen(P[:, sel].mean(1))
    steady = P[:, (t >= 1.0) & (t < 5.2)].mean(1)
    ref = steady[(f >= 250) & (f < 500)].mean()
    for b in (130, 250, 500, 1000, 2000, 3000, 4000, 6000, 8000):
        sel = (f >= b / 2 ** (1 / 6)) & (f < b * 2 ** (1 / 6))
        R[f'chord 1 band {b} Hz (dB vs 250-500)'] = 10 * np.log10(steady[sel].mean() / ref)
    # harmonics of the top note G4 (392 Hz, 67): level of h1..h8 vs h1 (C3 C4 E4 also have partials near some)
    fs, ts2, Zs = stft(s, SR, nperseg=4096, noverlap=4096 - 480)
    Ps = np.abs(Zs) ** 2; ss = Ps[:, (ts2 >= 1.0) & (ts2 < 5.2)].mean(1)
    for lo, hi in ((100, 400), (400, 2500), (2500, 10000)):
        b = (f >= lo) & (f < hi)
        R[f'side/mid {lo}-{hi} Hz (dB)'] = 10 * np.log10(ss[b].sum() / steady[b].sum())
    # level wobble and its rate (vibrato / beating), 1-5 s
    sel = (te >= 1.0) & (te < 5.2); lv = db(e[sel]); lv = lv - np.convolve(lv, np.ones(250) / 250, 'same')
    lv = lv[150:-150]
    R['held level wobble (dB sd)'] = np.std(lv)
    F = np.abs(np.fft.rfft(lv * np.hanning(len(lv)))); ff = np.fft.rfftfreq(len(lv), 0.002)
    b = (ff > 2) & (ff < 9); R['wobble peak rate (Hz)'] = ff[b][np.argmax(F[b])]
    # pitch of the top note G4: vibrato depth (cents sd) and rate, 1-5 s; drift at the start
    from scipy.signal import butter, sosfiltfilt
    bp = butter(4, [370, 415], 'bandpass', fs=SR, output='sos')
    y = sosfiltfilt(bp, m[: int(5.3 * SR)]); nwin = int(0.06 * SR); out = []
    for j in range(0, len(y) - nwin, int(0.005 * SR)):
        w = y[j:j + nwin] * np.hanning(nwin); Fq = np.abs(np.fft.rfft(w, 1 << 16)); fq = np.fft.rfftfreq(1 << 16, 1 / SR)
        bb = (fq > 375) & (fq < 410); k = np.argmax(Fq * bb); a_, b_, c_ = np.log(Fq[k - 1:k + 2] + 1e-20)
        out.append(((j + nwin / 2) / SR, (k + 0.5 * (a_ - c_) / (a_ - 2 * b_ + c_)) * fq[1]))
    pt = np.array(out); c = 1200 * np.log2(pt[:, 1] / hz(67))
    held = (pt[:, 0] > 1.0) & (pt[:, 0] < 5.2)
    R['G4 held pitch (cents vs ET)'] = np.median(c[held])
    cc = c[held] - np.convolve(c[held], np.ones(100) / 100, 'same'); cc = cc[60:-60]
    R['G4 pitch wobble (cents sd)'] = np.std(cc)
    Fp = np.abs(np.fft.rfft(cc * np.hanning(len(cc)))); fp = np.fft.rfftfreq(len(cc), 0.005); b = (fp > 2) & (fp < 9)
    R['G4 pitch wobble rate (Hz)'] = fp[b][np.argmax(Fp[b])]
    R['G4 pitch 0.05-0.15 s (cents vs held)'] = np.median(c[(pt[:, 0] > 0.08) & (pt[:, 0] < 0.18)]) - R['G4 held pitch (cents vs ET)']
    R['G4 pitch 0.15-0.4 s (cents vs held)'] = np.median(c[(pt[:, 0] > 0.18) & (pt[:, 0] < 0.43)]) - R['G4 held pitch (cents vs ET)']
    # chord change at 5.333: level dip and how long the old notes take to go
    a = (te > 5.333 - 0.3) & (te < 5.333 + 0.6); lv = e[a]; tl = te[a] - 5.333
    before = lv[(tl > -0.25) & (tl < -0.05)].mean()
    R['change at 5.33 s: min level (dB vs before)'] = db(lv[(tl > -0.02) & (tl < 0.3)].min() / before)
    R['change: new chord to -3 dB of before (ms)'] = tl[(tl > 0)][np.argmax(lv[tl > 0] >= before * 0.708)] * 1000
    return R
if __name__ == '__main__':
    notes, _ = read_midi(sys.argv[1])
    print(json.dumps({os.path.splitext(os.path.basename(p))[0]: measure(p, notes) for p in sys.argv[2:]}, default=float, indent=0))

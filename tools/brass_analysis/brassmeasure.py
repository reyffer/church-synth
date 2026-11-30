#!/usr/bin/env python3
"""Measures chord-stab brass renders against the MIDI they were played from.
Usage: brassmeasure.py file.mid a.wav [b.wav ...]  -> one block of numbers per file."""
import sys, os, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *
from scipy.signal import stft, butter, sosfiltfilt

def hz(k): return 440.0 * 2 ** ((k - 69) / 12)

def chords(notes):
    by = {}
    for t0, t1, k, v in notes:
        by.setdefault(round(t0, 3), []).append((t1, k, v))
    out = []
    for t0 in sorted(by):
        ks = sorted(set(k for _, k, _ in by[t0]))
        upper = [t1 for t1, k, _ in by[t0] if k >= 69]
        out.append((t0, min(upper) if upper else max(t1 for t1, _, _ in by[t0]), ks))
    return out

def measure(path, notes):
    x = load(path); m = x.mean(1); s = (x[:, 0] - x[:, 1]) / 2
    e, te = rms_env(m, 0.004, 0.0005)
    ch = chords(notes)
    R = {}
    # --- envelope per chord: rise, peak, hold, release
    rise10, rise90, tpk, hold, rel, ovs, r6, r3 = [], [], [], [], [], [], [], []
    for i, (t0, t1, ks) in enumerate(ch):
        nxt = ch[i + 1][0] if i + 1 < len(ch) else t0 + 0.6
        a = (te >= t0) & (te < t1 + 0.002)
        if a.sum() < 10: continue
        seg = e[a]; ts = te[a] - t0
        pk = seg.max(); ip = np.argmax(seg)
        # previous chord's tail: measure rise above the floor at onset
        floor = seg[0]
        def first_above(fr):
            lvl = floor + fr * (pk - floor); j = np.argmax(seg >= lvl); return ts[j]
        rise10.append(first_above(0.1)); rise90.append(first_above(0.9)); tpk.append(ts[ip])
        r6.append(ts[np.argmax(seg >= pk * 0.5)]); r3.append(ts[np.argmax(seg >= pk * 0.708)])
        end = seg[ts >= (t1 - t0) - 0.012].mean() if (ts >= (t1 - t0) - 0.012).any() else seg[-1]
        hold.append(db(end / pk))
        # overshoot: peak vs level 60..100 ms (only for long notes)
        if t1 - t0 > 0.3:
            mid = seg[(ts > 0.15) & (ts < (t1 - t0) - 0.02)].mean(); ovs.append(db(pk / mid))
        # release: level 30/60/120 ms after note-off vs at note-off (before the next onset)
        b = (te >= t1) & (te < nxt - 0.002)
        if b.sum() > 20:
            r = e[b]; tr = te[b] - t1; r0 = e[(te >= t1 - 0.006) & (te < t1)].mean()
            rel.append([db(r[np.argmin(abs(tr - d))] / r0) if tr[-1] >= d else np.nan for d in (0.03, 0.06, 0.12, 0.25)]
                       + [tr[np.argmax(r < r0 * 10 ** (-g / 20))] * 1000 if (r < r0 * 10 ** (-g / 20)).any() else np.nan for g in (20, 40)])
    R['rise 10% (ms)'] = np.median(rise10) * 1000
    R['rise 90% (ms)'] = np.median(rise90) * 1000
    R['to -6 dB of peak (ms)'] = np.median(r6) * 1000
    R['to -3 dB of peak (ms)'] = np.median(r3) * 1000
    R['time to peak (ms)'] = np.median(tpk) * 1000
    R['stab end vs peak (dB)'] = np.median(hold)
    R['long: peak over sustain (dB)'] = np.median(ovs) if ovs else np.nan
    rel = np.array(rel)
    for j, d in enumerate((30, 60, 120, 250)):
        R[f'release -{d} ms (dB)'] = np.nanmedian(rel[:, j])
    R['release: ms to -20 dB'] = np.nanmedian(rel[:, 4])
    R['release: ms to -40 dB'] = np.nanmedian(rel[:, 5])
    # --- spectra: STFT
    f, t, Z = stft(m, SR, nperseg=2048, noverlap=2048 - 96)
    P = np.abs(Z) ** 2
    fS, tS, ZS = stft(s, SR, nperseg=2048, noverlap=2048 - 96)
    PS = np.abs(ZS) ** 2
    def avg(P_, w0, w1, long_only=True):
        acc = 0; n = 0
        for t0, t1, ks in ch:
            if long_only and t1 - t0 < 0.3: continue
            sel = (t >= t0 + w0) & (t < t0 + w1)
            acc = acc + P_[:, sel].sum(1); n += sel.sum()
        return acc / max(n, 1)
    def centroid(p, lo=100, hi=12000):
        b = (f >= lo) & (f < hi); return (f[b] * p[b]).sum() / p[b].sum()
    for w0, w1 in ((0.0, 0.03), (0.03, 0.06), (0.06, 0.12), (0.12, 0.25), (0.25, 0.45)):
        R[f'centroid {int(w0*1000)}-{int(w1*1000)} ms (Hz)'] = centroid(avg(P, w0, w1))
    steady = avg(P, 0.15, 0.45)
    # 1/3-octave bands relative to the 500 Hz-1 kHz average
    bands = [125, 250, 500, 1000, 2000, 3000, 4000, 6000, 8000, 12000]
    ref = steady[(f >= 500) & (f < 1000)].mean()
    for b in bands:
        sel = (f >= b / 2 ** (1 / 6)) & (f < b * 2 ** (1 / 6))
        R[f'band {b} Hz (dB)'] = 10 * np.log10(steady[sel].mean() / ref)
    # stabs (short notes) spectrum, whole stab
    stab = avg(P, 0.0, 0.16, long_only=False)
    R['centroid stabs 0-160 ms (Hz)'] = centroid(stab)
    # --- inharmonic (noise) share: energy away from the chord's partials, 200 Hz-6 kHz
    def noise_share(w0, w1):
        acc_n = acc_t = 0
        for t0, t1, ks in ch:
            sel = (t >= t0 + w0) & (t < t0 + w1)
            if not sel.any(): continue
            p = P[:, sel].sum(1)
            mask = np.zeros_like(f, bool)
            for k in ks:
                f0 = hz(k)
                for h in range(1, int(6000 / f0) + 1):
                    mask |= np.abs(f - h * f0) < max(h * f0 * 0.03, 25)
            band = (f >= 200) & (f < 6000)
            acc_n += p[band & ~mask].sum(); acc_t += p[band].sum()
        return 10 * np.log10(acc_n / acc_t)
    R['noise share 0-40 ms (dB)'] = noise_share(0.0, 0.04)
    R['noise share 40-120 ms (dB)'] = noise_share(0.04, 0.12)
    R['noise share 150-450 ms (dB)'] = noise_share(0.15, 0.45)
    # --- stereo: side/mid by band, steady parts of long notes
    steadyS = avg(PS, 0.15, 0.45)
    for lo, hi in ((100, 400), (400, 2500), (2500, 10000)):
        b = (f >= lo) & (f < hi)
        R[f'side/mid {lo}-{hi} Hz (dB)'] = 10 * np.log10(steadyS[b].sum() / steady[b].sum())
    # --- pitch of E5 (659 Hz, alone in C-major chords): cents vs settled, by time window
    hop = 0.002; nwin = int(0.03 * SR)
    def pitch_track(t0):
        bp = butter(4, [600, 720], 'bandpass', fs=SR, output='sos')
        seg = m[int(t0 * SR): int((t0 + 0.47) * SR)]
        y = sosfiltfilt(bp, seg); out = []
        for j in range(0, len(y) - nwin, int(hop * SR)):
            w = y[j:j + nwin] * np.hanning(nwin); F = np.abs(np.fft.rfft(w, 1 << 16))
            ff = np.fft.rfftfreq(1 << 16, 1 / SR); b = (ff > 620) & (ff < 700); k = np.argmax(F * b)
            a_, b_, c_ = np.log(F[k - 1:k + 2] + 1e-20); d = 0.5 * (a_ - c_) / (a_ - 2 * b_ + c_)
            out.append(((j + nwin / 2) / SR, (k + d) * ff[1]))
        return np.array(out)
    devs = {w: [] for w in ((0, 0.03), (0.03, 0.06), (0.06, 0.12))}
    for t0, t1, ks in ch:
        if t1 - t0 < 0.3 or 76 not in ks or not any(k < 69 for k in ks) or 57 in ks: continue
        pt = pitch_track(t0)
        settled = np.median(pt[(pt[:, 0] > 0.2) & (pt[:, 0] < 0.42), 1])
        for w in devs:
            sel = (pt[:, 0] >= w[0] + 0.015) & (pt[:, 0] < w[1] + 0.015)
            if sel.any(): devs[w].append(1200 * np.log2(np.median(pt[sel, 1]) / settled))
        R.setdefault('E5 settled vs 659.3 Hz (cents)', 1200 * np.log2(settled / hz(76)))
    for w, v in devs.items():
        R[f'E5 pitch {int(w[0]*1000)}-{int(w[1]*1000)} ms (cents)'] = np.median(v) if v else np.nan
    # --- amplitude wobble in the sustain (ensemble beating / vibrato): std of level 0.15-0.45 s, long notes
    wob = []
    for t0, t1, ks in ch:
        if t1 - t0 < 0.3: continue
        a = (te > t0 + 0.15) & (te < t1 - 0.02)
        wob.append(np.std(db(e[a])))
    R['sustain level wobble (dB sd)'] = np.median(wob)
    return R

if __name__ == '__main__':
    notes, _ = read_midi(sys.argv[1])
    res = {os.path.splitext(os.path.basename(p))[0]: measure(p, notes) for p in sys.argv[2:]}
    names = list(res)
    keys = list(res[names[0]])
    import json
    print(json.dumps(res, indent=0, default=float))

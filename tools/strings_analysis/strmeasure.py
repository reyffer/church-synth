#!/usr/bin/env python3
"""Strings renders of Reyffer's played part (strings-reference.mid): groups the notes into
chords, then measures long chords (onset, level over time, brightness, bow noise, vibrato,
spectrum, width), short notes (shape, length, velocity response), the pp chord and releases.
Usage: strmeasure.py file.mid a.wav [b.wav ...] -> JSON"""
import sys, os, json, numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'brass_analysis'))
from common import *
from scipy.signal import stft, butter, sosfiltfilt

def hz(k): return 440.0 * 2 ** ((k - 69) / 12)

def chords(notes):
    ons = sorted(notes); groups = []
    for n in ons:
        if groups and n[0] - groups[-1][0][0] < 0.05: groups[-1].append(n)
        else: groups.append([n])
    out = []
    for g in groups:
        t0 = min(n[0] for n in g); t1 = max(n[1] for n in g)
        out.append(dict(t0=t0, t1=t1, keys=[n[2] for n in g], vel=float(np.mean([n[3] for n in g])), dur=t1 - t0))
    return out

def measure(path, notes):
    x = load(path); m = x.mean(1); s = (x[:, 0] - x[:, 1]) / 2
    e, te = rms_env(m, 0.01, 0.002); full = e.max()
    ch = chords(notes); R = {}
    f, t, Z = stft(m, SR, nperseg=4096, noverlap=4096 - 240); P = np.abs(Z) ** 2
    _, _, ZS = stft(s, SR, nperseg=4096, noverlap=4096 - 240); PS = np.abs(ZS) ** 2
    def sounding(ta, tb):
        return [n for n in notes if n[0] < tb and n[1] > ta]
    def cen(p, lo=80, hi=12000):
        b = (f >= lo) & (f < hi); return float((f[b] * p[b]).sum() / p[b].sum())
    def lvl(ta, tb):
        a = (te >= ta) & (te < tb); return float(np.sqrt(np.mean(e[a] ** 2))) if a.any() else np.nan
    def noise_share(ta, tb):
        sel = (t >= ta) & (t < tb)
        p = P[:, sel].sum(1); mask = np.zeros_like(f, bool)
        for n in sounding(ta, tb):
            f0 = hz(n[2])
            for h in range(1, int(8000 / f0) + 1):
                mask |= np.abs(f - h * f0) < max(h * f0 * 0.025, 20)
        band = (f >= 150) & (f < 8000)
        return float(10 * np.log10(p[band & ~mask].sum() / p[band].sum()))
    # ---- attacks from silence: the mf chord (C2 C4 E4 at 25.8 s, held 2 s) and the pp chord (31.0 s)
    longs = [c for c in ch if c['dur'] >= 2.0 and c['vel'] >= 30]
    def attack(c, held_from, held_to, tag):
        a = (te >= c['t0'] - 0.01) & (te < c['t0'] + held_to); seg = e[a]; ts = te[a] - c['t0']
        held = np.median(seg[(ts > held_from) & (ts < held_to)])
        for g in (20, 10, 6, 3):
            R[f'{tag}: onset to -{g} dB of held (ms)'] = float(ts[np.argmax(seg >= held * 10 ** (-g / 20))] * 1000)
        R[f'{tag}: level 0.1 / 0.2 / 0.4 / 0.7 s vs held (dB)'] = ' / '.join(f'{db(seg[np.argmin(abs(ts - d))] / held):.1f}' for d in (0.1, 0.2, 0.4, 0.7))
        sel = lambda a_, b_: P[:, (t >= c['t0'] + a_) & (t < c['t0'] + b_)].mean(1)
        R[f'{tag}: brightness first 150 ms vs held (%)'] = float(100 * (cen(sel(0.02, 0.15)) / cen(sel(held_from, held_to)) - 1))
        R[f'{tag}: held brightness (Hz)'] = cen(sel(held_from, held_to))
        R[f'{tag}: bow noise first 120 ms / held (dB)'] = f'{noise_share(c["t0"], c["t0"] + 0.12):.1f} / {noise_share(c["t0"] + held_from, c["t0"] + held_to):.1f}'
        return held
    mf = [c for c in ch if abs(c['t0'] - 25.8) < 0.1][0]
    pp = [c for c in ch if c['vel'] < 25][0]
    heldMf = attack(mf, 1.0, 1.8, 'mf chord')
    heldPp = attack(pp, 1.5, 3.0, 'pp chord')
    R['pp vs mf chord level (dB)'] = float(db(heldPp / heldMf))
    # spectrum + width over all long chords' held parts
    hp = np.zeros_like(f); hs = np.zeros_like(f); cnt = 0
    for c in longs:
        sel = (t >= c['t0'] + 0.5) & (t < c['t1'] - 0.1); hp += P[:, sel].sum(1); hs += PS[:, sel].sum(1); cnt += sel.sum()
    ref = hp[(f >= 250) & (f < 500)].mean()
    for b in (125, 250, 500, 1000, 2000, 3000, 4000, 6000, 8000):
        sb = (f >= b / 2 ** (1 / 6)) & (f < b * 2 ** (1 / 6)); R[f'band {b} Hz (dB vs 250-500)'] = float(10 * np.log10(hp[sb].mean() / ref))
    for lo, hi in ((100, 400), (400, 2500), (2500, 10000)):
        b = (f >= lo) & (f < hi); R[f'side/mid {lo}-{hi} Hz (dB)'] = float(10 * np.log10(hs[b].sum() / hp[b].sum()))
    # ---- vibrato: top notes F#5 (1.05-3.7 s) and E5 (4.24-9.08 s)
    vib = []
    for k, a_, b_ in ((78, 1.05, 3.7), (76, 4.24, 9.08)):
        f0 = hz(k); bp = butter(4, [f0 * 2 ** (-1.5 / 12), f0 * 2 ** (1.5 / 12)], 'bandpass', fs=SR, output='sos')
        y = sosfiltfilt(bp, m[int(a_ * SR): int(b_ * SR)]); nwin = int(0.06 * SR); out = []
        for j in range(0, len(y) - nwin, int(0.005 * SR)):
            w = y[j:j + nwin] * np.hanning(nwin); F = np.abs(np.fft.rfft(w, 1 << 16)); ff = np.fft.rfftfreq(1 << 16, 1 / SR)
            bb = (ff > f0 * 2 ** (-1 / 12)) & (ff < f0 * 2 ** (1 / 12)); kk = np.argmax(F * bb)
            A, B, C = np.log(F[kk - 1:kk + 2] + 1e-20); out.append(((j + nwin / 2) / SR, (kk + 0.5 * (A - C) / (A - 2 * B + C)) * ff[1]))
        pt = np.array(out); cents = 1200 * np.log2(pt[:, 1] / f0)
        def wob(t_a, t_b):
            sel = (pt[:, 0] >= t_a) & (pt[:, 0] < t_b); c = cents[sel]
            if len(c) < 70: return np.nan, np.nan
            c = c - np.convolve(c, np.ones(60) / 60, 'same'); c = c[30:-30]
            F = np.abs(np.fft.rfft(c * np.hanning(len(c)), 4096)); ff = np.fft.rfftfreq(4096, 0.005); bb = (ff > 3) & (ff < 9)
            return float(np.std(c)), float(ff[bb][np.argmax(F[bb])])
        vib.append((wob(0.1, 0.5), wob(1.0, b_ - a_ - 0.2), float(np.median(cents[(pt[:, 0] > 0.5)]))))
    R['vibrato first 0.1-0.5 s (cents sd)'] = float(np.nanmean([v[0][0] for v in vib]))
    R['vibrato held (cents sd)'] = float(np.nanmean([v[1][0] for v in vib]))
    R['vibrato held rate (Hz)'] = float(np.nanmean([v[1][1] for v in vib]))
    R['top note tuning (cents)'] = float(np.mean([v[2] for v in vib]))
    # ---- short notes (< 0.35 s): shape and velocity response
    shorts = [c for c in ch if c['dur'] < 0.35 and 17.0 < c['t0'] < 25.6]
    pk, vel, rise, len20, tail100, cen_s = [], [], [], [], [], []
    for i, c in enumerate(shorts):
        nxt = min([d['t0'] for d in ch if d['t0'] > c['t0'] + 0.02] + [c['t0'] + 0.5])
        a = (te >= c['t0']) & (te < nxt); seg = e[a]; ts = te[a] - c['t0']
        if len(seg) < 20: continue
        p = seg.max(); ip = np.argmax(seg); pk.append(db(p / full)); vel.append(c['vel'])
        rise.append(ts[np.argmax(seg >= p * 0.708)] * 1000)
        after = seg[ip:]; tl = ts[ip:]
        len20.append((tl[np.argmax(after < p * 0.1)] if (after < p * 0.1).any() else tl[-1]) * 1000)
        cen_s.append(cen(P[:, (t >= c['t0']) & (t < c['t0'] + 0.12)].mean(1)))
    vel = np.array(vel); pk = np.array(pk); cen_s = np.array(cen_s)
    loud = vel >= 85; soft = vel <= 45
    R['short: notes measured (loud / ghost)'] = f'{loud.sum()} / {soft.sum()}'
    R['short: onset to -3 dB of peak (ms)'] = float(np.median(np.array(rise)[loud]))
    R['short: time to -20 dB from peak (ms)'] = float(np.median(np.array(len20)[loud]))
    R['short: ghost (vel <= 45) vs accent (vel >= 85) level (dB)'] = float(np.median(pk[soft]) - np.median(pk[loud]))
    R['short: ghost vs accent brightness (%)'] = float(100 * (np.median(cen_s[soft]) / np.median(cen_s[loud]) - 1))
    sl = np.polyfit(vel, pk, 1)[0]; R['short: level per 10 velocity (dB)'] = float(10 * sl)
    # ---- releases: chords followed by a gap of > 0.6 s
    rel20, rel40, rel_at = [], [], []
    for i, c in enumerate(ch):
        nxt = ch[i + 1]['t0'] if i + 1 < len(ch) else 36.0
        if nxt - c['t1'] < 0.6 or c['dur'] < 0.3: continue
        r0 = lvl(c['t1'] - 0.06, c['t1']); a = (te >= c['t1']) & (te < nxt - 0.01); r = e[a]; tr = te[a] - c['t1']
        rel20.append(tr[np.argmax(r < r0 * 0.1)] * 1000 if (r < r0 * 0.1).any() else np.nan)
        rel40.append(tr[np.argmax(r < r0 * 0.01)] * 1000 if (r < r0 * 0.01).any() else np.nan)
        rel_at.append([db(r[np.argmin(abs(tr - d))] / r0) for d in (0.1, 0.25, 0.5)])
    R['release: ms to -20 dB'] = float(np.nanmedian(rel20)); R['release: ms to -40 dB'] = float(np.nanmedian(rel40))
    R['release: level at 100 / 250 / 500 ms (dB)'] = ' / '.join(f'{v:.1f}' for v in np.nanmedian(np.array(rel_at), 0))
    return R

if __name__ == '__main__':
    notes, _ = read_midi(sys.argv[1])
    print(json.dumps({os.path.splitext(os.path.basename(p))[0]: measure(p, notes) for p in sys.argv[2:]}, indent=0, default=float))

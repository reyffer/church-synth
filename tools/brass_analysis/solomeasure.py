#!/usr/bin/env python3
"""Mono brass lines (brass_solo.mid): per note, whether it joined the previous one (legato) or
re-started, how the pitch moved, the level dip, the onset pitch, vibrato on long notes.
Usage: solomeasure.py solo.mid a.wav [b.wav ...] -> summary per file (+ per-note with -v)."""
import sys, os, json, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *
import librosa
def analyse(path, notes, verbose=False):
    x = load(path); m = x.mean(1)
    hop = 120
    f0, vflag, vprob = librosa.pyin(m, fmin=55, fmax=1100, sr=SR, frame_length=2048, hop_length=hop)
    t = librosa.times_like(f0, sr=SR, hop_length=hop) 
    e, te = rms_env(m, 0.006, 0.0025); lv = db(np.interp(t, te, e) / e.max())
    pitch = 69 + 12 * np.log2(f0 / 440)
    ons = sorted(notes)
    rows = []
    for i, (t0, t1, k, v) in enumerate(ons):
        nxt = ons[i + 1][0] if i + 1 < len(ons) else t0 + 0.6
        end = min(t1, nxt)
        if end - t0 < 0.12: continue
        win = (t > t0 + 0.06) & (t < end)
        if not np.any(np.isfinite(pitch[win])): continue
        played = np.nanmedian(pitch[win])
        # octave-insensitive check the library played this key
        if abs(played - k) > 0.6 and abs(played - k - 12) > 0.6 and abs(played - k + 12) > 0.6: continue
        tgt = played
        pre = (t > t0 - 0.03) & (t < t0 - 0.005)
        prev_lvl = np.nanmax(lv[pre]) if pre.any() else -99
        prev_p = np.nanmedian(pitch[pre]) if np.any(np.isfinite(pitch[pre])) else np.nan
        sustain_lvl = np.median(lv[(t > t0 + 0.12) & (t < end)]) if end - t0 > 0.2 else np.median(lv[win])
        legato = prev_lvl > sustain_lvl - 18 and np.isfinite(prev_p) and abs(prev_p - tgt) > 0.5
        a = (t >= t0) & (t < t0 + 0.4)
        ta = t[a] - t0; pa = pitch[a]; la = lv[a]
        ok = np.isfinite(pa) & (abs(pa - tgt) < 0.3)
        # transition: first time after which the pitch stays within 30 cents for 30 ms
        arr = np.nan
        for j in range(len(ta)):
            if ok[j:j + 12].all() and len(ok[j:j + 12]) == 12: arr = ta[j]; break
        dip = la[(ta < 0.12)].min() - sustain_lvl
        rise3 = ta[np.argmax(la >= sustain_lvl - 3)] if (la >= sustain_lvl - 3).any() else np.nan
        voiced = np.isfinite(pa)
        first_voiced = ta[np.argmax(voiced)] if voiced.any() else np.nan
        onset_dev = np.nanmedian(pa[(ta > first_voiced) & (ta < first_voiced + 0.03)]) - tgt if not legato else np.nan
        vib_sd = vib_rate = np.nan
        if end - t0 > 0.8:
            w = (t > t0 + 0.3) & (t < end - 0.05) & np.isfinite(pitch)
            c = (pitch[w] - tgt) * 100; c = c - np.convolve(c, np.ones(41) / 41, 'same'); c = c[20:-20]
            if len(c) > 100:
                vib_sd = np.std(c); F = np.abs(np.fft.rfft(c * np.hanning(len(c)))); ff = np.fft.rfftfreq(len(c), hop / SR)
                b = (ff > 3) & (ff < 9); vib_rate = ff[b][np.argmax(F[b])]
        rows.append(dict(t=t0, key=k, vel=v, legato=bool(legato), interval=(tgt - prev_p) if legato else np.nan,
                         arrive_ms=arr * 1000, dip_db=dip, rise3_ms=rise3 * 1000, onset_cents=onset_dev * 100,
                         vib_cents=vib_sd, vib_hz=vib_rate, dur=end - t0))
    if verbose:
        for r in rows: print({k: (round(v, 2) if isinstance(v, float) else v) for k, v in r.items()})
    L = [r for r in rows if r['legato']]; D = [r for r in rows if not r['legato']]
    med = lambda rs, k: float(np.nanmedian([r[k] for r in rs])) if rs else np.nan
    S = {'notes measured': len(rows), 'legato joins': len(L), 'restarts': len(D),
         'legato: pitch arrives (ms)': med(L, 'arrive_ms'), 'legato: level dip (dB)': med(L, 'dip_db'),
         'restart: to -3 dB (ms)': med(D, 'rise3_ms'), 'restart: onset pitch (cents)': med(D, 'onset_cents'),
         'vibrato depth on long notes (cents sd)': med(rows, 'vib_cents'), 'vibrato rate (Hz)': med(rows, 'vib_hz')}
    # long-note level shape: notes > 1 s, level at 0.1-0.3, 0.4-0.7, 0.8-1.1 s vs max
    shapes = []
    for r in rows:
        if r['dur'] > 1.1:
            w = (t >= r['t']) & (t < r['t'] + r['dur']); tt = t[w] - r['t']; ll = lv[w]; mx = ll.max()
            shapes.append([np.mean(ll[(tt > a) & (tt < b)]) - mx for a, b in ((0.05, 0.2), (0.3, 0.6), (0.8, 1.1))])
    if shapes:
        s = np.median(np.array(shapes), 0)
        S['long notes level 0.05-0.2 / 0.3-0.6 / 0.8-1.1 s (dB vs max)'] = ' / '.join(f'{v:.1f}' for v in s)
    return S
if __name__ == '__main__':
    v = '-v' in sys.argv; args = [a for a in sys.argv[1:] if a != '-v']
    notes, _ = read_midi(args[0])
    out = {}
    for p in args[1:]:
        if v: print('==', p)
        out[os.path.splitext(os.path.basename(p))[0]] = analyse(p, notes, v)
    print(json.dumps(out, indent=1, default=float))

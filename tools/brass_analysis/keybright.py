import sys, os, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *
from scipy.signal import stft
notes, _ = read_midi(sys.argv[1])
for p in sys.argv[2:]:
    x = load(p); m = x.mean(1)
    f, t, Z = stft(m, SR, nperseg=2048, noverlap=2048 - 120); P = np.abs(Z) ** 2
    ons = sorted(notes); by = {}
    for i, (t0, t1, k, v) in enumerate(ons):
        nxt = ons[i + 1][0] if i + 1 < len(ons) else t0 + 0.5
        if min(t1, nxt) - t0 < 0.25: continue
        sel = (t > t0 + 0.08) & (t < min(t1, nxt) - 0.02); pp = P[:, sel].mean(1)
        b = (f > 60) & (f < 12000); by.setdefault(k, []).append((f[b] * pp[b]).sum() / pp[b].sum())
    ks = sorted(by); c = {k: np.mean(by[k]) for k in ks}
    lo = [c[k] for k in ks if k <= 57]; hi = [c[k] for k in ks if k >= 62]
    slope = np.polyfit(ks, np.log2([c[k] for k in ks]), 1)[0] * 12
    print(f"{os.path.basename(p):24s} centroid low notes (<=A3) {np.mean(lo):6.0f} Hz  high (>=D4) {np.mean(hi):6.0f} Hz   octaves of brightness per octave of pitch {slope:4.2f}")

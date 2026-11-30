import sys, os, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *
from scipy.signal import stft
def hz(k): return 440.0 * 2 ** ((k - 69) / 12)
notes, _ = read_midi(sys.argv[1])
for p in sys.argv[2:]:
    x = load(p); m = x.mean(1)
    f, t, Z = stft(m, SR, nperseg=2048, noverlap=2048 - 120); P = np.abs(Z) ** 2
    ons = sorted(notes); pts = []
    for i, (t0, t1, k, v) in enumerate(ons):
        nxt = ons[i + 1][0] if i + 1 < len(ons) else t0 + 0.5
        if min(t1, nxt) - t0 < 0.25 or k < 52: continue
        sel = (t > t0 + 0.08) & (t < min(t1, nxt) - 0.02)
        pp = P[:, sel].mean(1); f0 = hz(k)
        # harmonic levels h1..h12 (max within +-3 %)
        H = [pp[(f > h * f0 - max(h * f0 * 0.03, 30)) & (f < h * f0 + max(h * f0 * 0.03, 30))].max() for h in range(1, 13)]
        H = 10 * np.log10(np.array(H) / H[0])
        hi = 10 * np.log10(np.mean(10 ** (H[5:12] / 10)))  # h6..h12 vs h1
        cen = (f * pp)[(f > 60) & (f < 12000)].sum() / pp[(f > 60) & (f < 12000)].sum() / f0
        pts.append((v, cen, hi, H[1], H[3]))
    a = np.array(pts)
    lo = a[a[:, 0] < 65]; hi_ = a[a[:, 0] >= 85]
    slope = np.polyfit(a[:, 0], a[:, 2], 1)[0] * 60
    print(f"{os.path.basename(p):28s} n={len(a):2d}  centroid/f0 soft(<65) {lo[:,1].mean():4.1f}  loud(>=85) {hi_[:,1].mean():4.1f}   "
          f"h6-12 vs h1: soft {lo[:,2].mean():6.1f} dB  loud {hi_[:,2].mean():6.1f} dB   change per 60 vel {slope:5.1f} dB")

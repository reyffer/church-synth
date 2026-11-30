"""Chart: attack, velocity response, width. Usage: plot_strings.py <ref dir/> <our dry wav dir/> <our wet m.json> <ref.json> <our dry m.json> [out.png]"""
import sys, os, json, numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'brass_analysis'))
from common import *
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
plt.rcParams['font.family'] = 'Inter'
R = sys.argv[1]; O = sys.argv[2]; OW = sys.argv[3]  # references dir/, our dry renders dir/, our wet measurements json
notes, _ = read_midi(R + 'strings-reference.mid')
REF = ['Strings_Full_Strings', 'Strings_Violins1', 'Strings_Cellos', 'StudioStrings_AbbeyWood', 'StudioStrings_EdenPark', 'StudioStrings_Violins']
REFN = ['Logic ensemble', 'Logic Violins 1', 'Logic Cellos', 'Studio Str. Abbey Wood', 'Studio Str. Eden Park', 'Studio Str. Violins']
OURS = ['Section Strings Init', 'Violins Ensemble II', 'Cellos Section II']
REFC = ['#1f6feb', '#8250df', '#0a7d5a', '#5a8fd6', '#9b6dd6', '#3aa17e']; OURC = ['#d4762c', '#c93c37', '#8a6d1e']
fig, axs = plt.subplots(1, 3, figsize=(15.5, 5.0), dpi=130)
# 1: mf chord from silence (25.8 s), level vs held
ax = axs[0]
def env(p, t0=25.796):
    x = load(p); e, t = rms_env(x.mean(1), 0.02, 0.002); a = (t >= t0 - 0.05) & (t < t0 + 1.8)
    held = np.median(e[(t > t0 + 1.0) & (t < t0 + 1.8)]); return (t[a] - t0) * 1000, db(e[a] / held)
for f, n, c in zip(REF, REFN, REFC):
    t, y = env(R + f + '.wav'); ax.plot(t, y, color=c, lw=1.8, label=n)
for f, c in zip(OURS, OURC):
    t, y = env(O + f + '.wav'); ax.plot(t, y, color=c, lw=2, ls='--', label='Ours: ' + f)
ax.set_xlim(-30, 1500); ax.set_ylim(-36, 4); ax.set_title('A held chord (mf) starting from silence', loc='left', fontsize=12)
ax.set_xlabel('ms after the chord starts'); ax.set_ylabel('level (dB, held level = 0)')
# 2: short notes, level vs velocity
ax = axs[1]
def shorts(p):
    x = load(p); e, t = rms_env(x.mean(1), 0.01, 0.002); full = None
    on = {}
    for n in notes:
        if 17.0 < n[0] < 25.6: on.setdefault(round(n[0], 2), []).append(n)
    groups = sorted(on.items()); pts = []
    keys = sorted(on)
    merged = []
    for k in keys:
        if merged and k - merged[-1][0] < 0.05: merged[-1][1].extend(on[k])
        else: merged.append([k, list(on[k])])
    for i, (t0, g) in enumerate(merged):
        nxt = merged[i + 1][0] if i + 1 < len(merged) else t0 + 0.3
        a = (t >= t0) & (t < nxt); pts.append((np.mean([n[3] for n in g]), e[a].max()))
    pts = np.array(pts); pts[:, 1] = db(pts[:, 1] / pts[:, 1].max()); return pts
for f, n, c in zip(REF, REFN, REFC):
    p = shorts(R + f + '.wav'); k = np.polyfit(p[:, 0], p[:, 1], 1); xs = np.array([25, 105])
    ax.scatter(p[:, 0], p[:, 1], s=10, color=c, alpha=0.5); ax.plot(xs, np.polyval(k, xs), color=c, lw=1.8)
for f, c in zip(OURS, OURC):
    p = shorts(O + f + '.wav'); k = np.polyfit(p[:, 0], p[:, 1], 1); xs = np.array([25, 105])
    ax.scatter(p[:, 0], p[:, 1], s=12, color=c, marker='x'); ax.plot(xs, np.polyval(k, xs), color=c, lw=2, ls='--')
ax.set_title('Short notes: loudness vs velocity', loc='left', fontsize=12); ax.set_xlabel('velocity'); ax.set_ylabel('peak level (dB, loudest = 0)'); ax.set_ylim(-36, 3)
# 3: width
ax = axs[2]
ref = json.load(open(sys.argv[4])); our = json.load(open(sys.argv[5])); ourw = json.load(open(OW))
k = 'side/mid 400-2500 Hz (dB)'
labels = REFN + ['Ours, dry: ' + o.replace(' II', '') for o in OURS] + ['Ours + reverb: ' + o.replace(' II', '') for o in OURS]
vals = [ref[f][k] for f in REF] + [our[o][k] for o in OURS] + [ourw[o][k] for o in OURS]
cols = REFC + OURC + [c for c in OURC]
y = np.arange(len(vals))[::-1]
ax.barh(y, vals, color=cols, alpha=0.9)
for i, (yy, v) in enumerate(zip(y, vals)):
    if i >= len(REF) + len(OURS): ax.barh(yy, v, color='none', edgecolor=cols[i], hatch='///')
ax.set_yticks(y); ax.set_yticklabels(labels, fontsize=8); ax.set_xlim(-14, 0)
ax.set_title('Stereo width (400 Hz–2.5 kHz)', loc='left', fontsize=12); ax.set_xlabel('dB (0 = fully wide, lower = narrower)')
for a in axs:
    a.grid(alpha=0.25)
    for s in ('top', 'right'): a.spines[s].set_visible(False)
h, l = axs[0].get_legend_handles_labels(); fig.legend(h, l, fontsize=8.5, frameon=False, loc='lower center', ncol=5)
fig.suptitle('Strings: sampled libraries (solid) vs Church Synth v0.7 (dashed), your MIDI', fontsize=12, x=0.01, ha='left')
fig.tight_layout(rect=(0, 0.1, 1, 1)); fig.savefig(sys.argv[6] if len(sys.argv) > 6 else 'strings-analysis.png')

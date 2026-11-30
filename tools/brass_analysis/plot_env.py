import sys, os, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
from matplotlib import font_manager as fm
plt.rcParams['font.family'] = 'Inter'
"""Average note envelopes: references vs Church Synth renders of the same MIDI.
Usage: plot_env.py <reference dir> <our renders dir> [out.png]"""
R = sys.argv[1] if len(sys.argv) > 1 else 'brass reference/'; O = sys.argv[2] if len(sys.argv) > 2 else 'ours/'
notes, _ = read_midi(R + 'brass_dev1.mid')
on = {}
for t0, t1, k, v in notes:
    if k >= 69: on.setdefault(round(t0, 3), t1)
longs = [t for t, t1 in on.items() if t1 - t > 0.3]
shorts = [t for t, t1 in on.items() if t1 - t < 0.3]
def avg_env(path, starts, dur):
    x = load(path); m = x.mean(1); e, te = rms_env(m, 0.004, 0.001)
    segs = []
    for t0 in starts:
        a = (te >= t0 - 0.02) & (te < t0 + dur)
        segs.append(e[a][: int((dur + 0.02) * 1000) - 1])
    n = min(len(s) for s in segs); s = np.mean([q[:n] for q in segs], 0)
    return np.arange(n) / 1000 - 0.02, db(s / s.max())
groups = [
    ('Studio Horns (4 sounds)', [R + f for f in ('pophorns_studiohorns.wav', 'studiohorns_littlebrazil.wav', 'studiohorns_missisipe_joint.wav', 'studiohorns_sugarhill.wav')], '#1f6feb', '-'),
    ('Orchestral brass (2 sounds)', [R + f for f in ('orchestral_brassenssemble.wav', 'orchestral_fullbrass.wav')], '#8250df', '-'),
    ('Ours: Section Brass Init', [O + 'Section Brass Init.wav'], '#d4762c', '--'),
    ('Ours: RnB Brass Stab II', [O + 'RnB Brass Stab II.wav'], '#c93c37', '--'),
    ('Ours: Funk Brass Hits II', [O + 'Funk Brass Hits II.wav'], '#8a6d1e', ':'),
]
fig, axs = plt.subplots(1, 2, figsize=(12, 5.0), dpi=130)
for ax, starts, dur, off, title in ((axs[0], shorts, 0.45, 0.1667, 'Short stabs (key held 167 ms)'), (axs[1], longs, 0.62, 0.486, 'Longer notes (key held 486 ms)')):
    for name, files, c, ls in groups:
        cur = [avg_env(f, starts, dur) for f in files]
        n = min(len(t) for t, _ in cur); t = cur[0][0][:n]; y = np.mean([q[:n] for _, q in cur], 0)
        ax.plot(t * 1000, y, color=c, ls=ls, lw=2, label=name)
    ax.axvline(off * 1000, color='#888', lw=1); ax.text(off * 1000 + 4, -44, 'key up', color='#666', fontsize=9)
    ax.set_ylim(-48, 2); ax.set_xlim(-20, dur * 1000); ax.set_title(title, fontsize=12, loc='left')
    ax.set_xlabel('ms after the note starts'); ax.grid(alpha=0.25)
    for s in ('top', 'right'): ax.spines[s].set_visible(False)
axs[0].set_ylabel('level (dB, peak = 0)')
h, l = axs[0].get_legend_handles_labels(); fig.legend(h, l, fontsize=9.5, frameon=False, loc='lower center', ncol=5)
fig.suptitle('Brass note shape: reference libraries vs Church Synth (same MIDI, averaged over the chords)', fontsize=12, x=0.01, ha='left')
fig.tight_layout(rect=(0, 0.07, 1, 1)); fig.savefig(sys.argv[3] if len(sys.argv) > 3 else 'brass-note-shape.png')

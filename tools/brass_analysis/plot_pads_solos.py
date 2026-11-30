"""Charts for pads and solos. Usage: plot_pads_solos.py <ref dir/> <our pad renders/> <our solo renders/> <pads.json> <ours_pad.json> [out.png]
(the JSON files come from padmeasure.py on the references and on our renders)"""
import sys, os, json, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *
from scipy.signal import stft
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
plt.rcParams['font.family'] = 'Inter'
R = sys.argv[1]; OP = sys.argv[2]; OS = sys.argv[3]  # reference dir, our pad renders, our solo renders
fig, axs = plt.subplots(1, 3, figsize=(15, 4.8), dpi=130)
REFC = ['#1f6feb', '#8250df', '#0a7d5a', '#5a8fd6', '#9b6dd6', '#3aa17e']; OURC = ['#d4762c', '#c93c37', '#8a6d1e']
# 1. soft pad attack (first chord)
ax = axs[0]
def env(p):
    x = load(p); e, t = rms_env(x.mean(1), 0.03, 0.002); a = t < 1.5; return t[a], db(e[a] / e[t < 5.3].max())
for (n, f), c in zip((('Orchestral Full Brass', 'orchestral_fullbrass_pad.wav'), ('Orchestral Trumpets', 'orchestral_trumpets_pad.wav'), ('Orchestral Trombones', 'orchestral_trombones_pad.wav'), ('Orchestral French Horns', 'orchestral_frenchhorns_pad.wav')), REFC):
    t, y = env(R + f); ax.plot(t * 1000, y, color=c, lw=2, label=n)
for (n, f), c in zip((('Ours: Section Brass Init', 'Section Brass Init.wav'), ('Ours: Trumpet Section II', 'Trumpet Section II.wav'), ('Ours: Trombone Section II', 'Trombone Section II.wav')), OURC):
    t, y = env(OP + f); ax.plot(t * 1000, y, color=c, lw=2, ls='--', label=n)
ax.set_xlim(0, 1500); ax.set_ylim(-36, 2); ax.set_title('Soft held chord: how it starts', loc='left', fontsize=12)
ax.set_xlabel('ms after the chord starts'); ax.set_ylabel('level (dB, chord max = 0)'); ax.legend(fontsize=8, frameon=False, loc='lower right')
# 2. soft pad spectrum bands
ax = axs[1]
pads = json.load(open(sys.argv[4])); ours = json.load(open(sys.argv[5]))
bands = [250, 500, 1000, 2000, 3000, 4000, 6000, 8000]
for (n, k), c in zip((('Orchestral Full Brass', 'orchestral_fullbrass_pad'), ('Orchestral Trumpets', 'orchestral_trumpets_pad'), ('Orchestral Trombones', 'orchestral_trombones_pad'), ('Orchestral French Horns', 'orchestral_frenchhorns_pad')), REFC):
    ax.plot(bands, [pads[k][f'chord 1 band {b} Hz (dB vs 250-500)'] for b in bands], color=c, lw=2, marker='o', ms=3, label=n)
for (n, k), c in zip((('Ours: Section Brass Init', 'Section Brass Init'), ('Ours: Trumpet Section II', 'Trumpet Section II'), ('Ours: Trombone Section II', 'Trombone Section II')), OURC):
    ax.plot(bands, [ours[k][f'chord 1 band {b} Hz (dB vs 250-500)'] for b in bands], color=c, lw=2, ls='--', marker='o', ms=3, label=n)
ax.set_xscale('log'); ax.set_xticks(bands); ax.set_xticklabels(['250', '500', '1k', '2k', '3k', '4k', '6k', '8k']); ax.xaxis.set_minor_formatter(matplotlib.ticker.NullFormatter())
ax.set_title('Soft held chord: tone (spectrum)', loc='left', fontsize=12); ax.set_xlabel('Hz'); ax.set_ylabel('dB vs 250–500 Hz'); ax.set_ylim(-80, 8)
# 3. brightness vs pitch, solos
ax = axs[2]
notes, _ = read_midi(R + 'brass_solo.mid')
def kb(p):
    x = load(p); m = x.mean(1); f, t, Z = stft(m, SR, nperseg=2048, noverlap=2048 - 120); P = np.abs(Z) ** 2
    ons = sorted(notes); by = {}
    for i, (t0, t1, k, v) in enumerate(ons):
        nxt = ons[i + 1][0] if i + 1 < len(ons) else t0 + 0.5
        if min(t1, nxt) - t0 < 0.25: continue
        sel = (t > t0 + 0.08) & (t < min(t1, nxt) - 0.02); pp = P[:, sel].mean(1); b = (f > 60) & (f < 12000)
        by.setdefault(k, []).append((f[b] * pp[b]).sum() / pp[b].sum())
    ks = sorted(by); return ks, [np.mean(by[k]) for k in ks]
names = ['C2', 'C#2', 'D2', 'D#2', 'E2', 'F2', 'F#2', 'G2', 'G#2', 'A2', 'A#2', 'B2']
for (n, f), c in zip((('Trumpet solo (library 1)', R + 'trumpet_solo.wav'), ('Trumpet solo (library 2)', R + 'trumpet2_solo.wav'), ('Trombone solo', R + 'trombone_solo.wav')), REFC):
    ks, cs = kb(f); ax.plot(ks, cs, color=c, lw=2, marker='o', ms=4, label=n)
for (n, f), c in zip((('Ours: Solo Trumpet II', OS + 'Solo Trumpet II.wav'), ('Ours: Flugelhorn II', OS + 'Flugelhorn II.wav')), OURC):
    ks, cs = kb(f); ax.plot(ks, cs, color=c, lw=2, ls='--', marker='o', ms=4, label=n)
ax.set_yscale('log'); ax.set_ylim(150, 9000); ax.set_yticks([250, 500, 1000, 2000]); ax.set_yticklabels(['250', '500', '1k', '2k']); ax.yaxis.set_minor_formatter(matplotlib.ticker.NullFormatter())
ax.set_xticks([45, 48, 53, 57, 60, 64]); ax.set_xticklabels(['A2', 'C3', 'F3', 'A3', 'C4', 'E4'])
ax.set_title('Solo line: brightness vs the note played', loc='left', fontsize=12); ax.set_xlabel('note'); ax.set_ylabel('brightness (spectral centroid, Hz)')
ax.legend(fontsize=8, frameon=False, loc='upper left', ncol=2)
for a in axs:
    a.grid(alpha=0.25)
    for s in ('top', 'right'): a.spines[s].set_visible(False)
fig.suptitle('Soft brass and solo brass: libraries (solid) vs Church Synth v0.6.3 (dashed), same MIDI', fontsize=12, x=0.01, ha='left')
fig.tight_layout(); fig.savefig(sys.argv[6] if len(sys.argv) > 6 else 'brass-pads-solos.png')

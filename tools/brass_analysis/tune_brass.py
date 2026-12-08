#!/usr/bin/env python3
"""Tune one Section-engine brass preset against one or more reference renders.

Like tools/strings_analysis/tune.py: edits the preset file (no rebuild), renders the
reference MIDI parts through it (`cs_state_test --render-midi`, effects on), measures
with brassmeasure.py (stabs) / padmeasure.py (pads) / solomeasure.py (solos) and moves
the controls by coordinate descent, then matches the tone with the preset's Param EQ.

Usage: tune_brass.py <state_test> <preset.csp> --ref KIND:MIDI:REFJSON:NAME[:WEIGHT] ...
                     [--fixed name=value ...] [--vars a,b,c] [--evals N] [--out result.json]
KIND = stab | pad | solo
"""
import sys, os, json, math, subprocess, tempfile, shutil, argparse, copy
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'strings_analysis'))
import tune as T  # Preset, num

VARS = {
    'dyn': (0.1, 1.0, 0.12), 'vel': (0.0, 1.0, 0.2), 'ampVelo': (0.0, 1.0, 0.2),
    'bright': (0.0, 1.0, 0.12), 'noise': (0.0, 0.8, 0.08), 'vibDepth': (0.0, 1.0, 0.12),
    'vibRate': (0.0, 1.0, 0.2), 'vibDelay': (0.0, 1.5, 0.2), 'attack': (0.0, 1.0, 0.12),
    'blat': (0.0, 1.0, 0.15), 'scoop': (0.0, 1.0, 0.12), 'bloom': (-1.0, 1.0, 0.25),
    'into': (0.0, 1.0, 0.15), 'loose': (0.0, 1.0, 0.15), 'bodyMix': (0.0, 1.0, 0.15),
    'width': (0.0, 1.0, 0.15), 'release': (0.02, 0.6, 0.04), 'send': (0.0, 0.7, 0.08),
    'stac': (0.05, 0.5, 0.04), 'room': (0.0, 0.6, 0.08), 'glide': (0.0, 0.15, 0.02),
}
SEC = {'bright': 'bright', 'noise': 'noise', 'vibDepth': 'vib_depth', 'vibRate': 'vib_rate', 'vibDelay': 'vib_delay',
       'attack': 'attack', 'blat': 'bite', 'scoop': 'scoop', 'bloom': 'bloom', 'into': 'into', 'loose': 'loose',
       'bodyMix': 'body_mix', 'width': 'width'}


class Brass(T.Preset):
    def stac_on(self):
        return self.route('Env 2', 'e1_sec_dyn') is not None and self.get('env2_acurve') > 5

    def values(self, e=1):
        p = f'e{e}_sec_'
        r = self.route('Velocity', p + 'dyn')
        vel = float(r.get('amt')) if r is not None else 0.0
        v = {k: self.get(p + s) for k, s in SEC.items()}
        v.update(dyn=self.get(p + 'dyn') + 0.5 * vel, vel=vel, ampVelo=self.get('amp_velo'),
                 release=self.get('env1_r'), send=self.get('fx_aux_send'), stac=self.get('env2_a'),
                 glide=self.get('glide') if 'glide' in self.params else 0.0,
                 room=self.get('fx_a2_p8') if self.get('fx_a2_type') == 4.0 else 0.0)
        for k, pid in T.EQ.items():
            v[k] = (self.get(pid) - 0.5) * 30.0
        return v

    def apply(self, v, e=1):
        p = f'e{e}_sec_'
        for k, s in SEC.items():
            self.set(p + s, v[k])
        self.set(p + 'dyn', max(0.0, v['dyn'] - 0.5 * v['vel']))
        self.set_route('Velocity', p + 'dyn', v['vel'])
        self.set('amp_velo', v['ampVelo']); self.set('env1_r', v['release']); self.set('fx_aux_send', v['send'])
        if self.stac_on():
            self.set('env2_a', v['stac']); self.set('env1_d', v['stac'] * 2.5)
        if 'glide' in self.params:
            self.set('glide', v['glide'])
        if self.get('fx_a2_type') == 4.0:
            self.set('fx_a2_p8', v['room'])
        for k, pid in T.EQ.items():
            self.set(pid, min(1.0, max(0.0, 0.5 + v[k] / 30.0)))


def spectrum_bands(wav):
    """Long-term spectrum of a whole render: octave bands vs 250-500 Hz and the centroid."""
    import soundfile as sf
    x, sr = sf.read(wav)
    m = x.mean(1) if x.ndim > 1 else x
    from scipy.signal import welch
    f, p = welch(m, sr, nperseg=8192)
    ref = p[(f >= 250) & (f < 500)].mean()
    R = {}
    for b in (125, 1000, 2000, 3000, 4000, 6000, 8000):
        s = (f >= b / 1.41) & (f < b * 1.41); R[f'solo band {b} Hz'] = float(10 * np.log10(p[s].mean() / ref))
    s = (f >= 80) & (f < 12000); R['solo centroid (Hz)'] = float((f[s] * p[s]).sum() / p[s].sum())
    return R


SCRIPT = {'stab': 'brassmeasure.py', 'pad': 'padmeasure.py', 'solo': 'solomeasure.py'}


def loss_one(kind, o, r):
    L = []
    def add(w, d): L.append(w * d * d)
    def t(k, w=1.0, tol=0.5, floor=3.0):
        a, b = T.num(o.get(k)), T.num(r.get(k))
        if a is None or b is None or math.isnan(a) or math.isnan(b): return
        add(w, math.log2(max(a, floor) / max(b, floor)) / tol)
    def d(k, w=1.0, tol=3.0):
        a, b = T.num(o.get(k)), T.num(r.get(k))
        if a is None or b is None or math.isnan(a) or math.isnan(b): return
        add(w, (a - b) / tol)
    if kind == 'stab':
        t('to -6 dB of peak (ms)', 1.0); t('to -3 dB of peak (ms)', 1.5)
        d('stab end vs peak (dB)', 0.6, 2.0); d('long: peak over sustain (dB)', 0.8, 2.0)
        t('release: ms to -20 dB', 1.0, 0.4)
        for c in ('0-30', '30-60', '60-120', '120-250', '250-450'):
            t(f'centroid {c} ms (Hz)', 0.6, 0.15, 50)
        for b in (1000, 2000, 3000, 4000, 6000, 8000):
            d(f'band {b} Hz (dB)', 0.25, 2.5)
        d('noise share 0-40 ms (dB)', 0.4); d('noise share 150-450 ms (dB)', 0.4)
        for s in ('100-400', '400-2500', '2500-10000'):
            d(f'side/mid {s} Hz (dB)', 0.6, 1.5)
        d('E5 pitch 0-30 ms (cents)', 0.5, 10.0); d('E5 pitch 30-60 ms (cents)', 0.3, 10.0)
    elif kind == 'pad':
        t('chord 1: to -10 dB of its max (ms)', 1.0); t('chord 1: to -3 dB of its max (ms)', 1.5)
        for a in ('0.3-0.6', '1-1.5', '4.5-5.2'):
            d(f'chord 1 level {a} s (dB vs max)', 0.5, 2.0)
        for c in ('0.1-0.25', '0.5-1.0', '1-2'):
            t(f'chord 1 centroid {c} s (Hz)', 0.6, 0.15, 50)
        for b in (1000, 2000, 3000, 4000, 6000, 8000):
            d(f'chord 1 band {b} Hz (dB vs 250-500)', 0.25, 2.5)
        for s in ('100-400', '400-2500', '2500-10000'):
            d(f'side/mid {s} Hz (dB)', 0.6, 1.5)
        t('G4 pitch wobble (cents sd)', 0.5, 0.5, 0.5)
        d('change at 5.33 s: min level (dB vs before)', 0.5, 2.0)
    else:
        t('legato: pitch arrives (ms)', 0.6); d('legato: level dip (dB)', 1.0, 3.0)
        t('restart: to -3 dB (ms)', 1.0)
        t('vibrato depth on long notes (cents sd)', 0.5, 0.5, 0.5); d('vibrato rate (Hz)', 0.3, 1.0)
        t('solo centroid (Hz)', 1.0, 0.15, 50)
        for b in (125, 1000, 2000, 3000, 4000, 6000, 8000):
            d(f'solo band {b} Hz', 0.4, 2.5)
    return sum(L)


BANDKEYS = {'stab': 'band {} Hz (dB)', 'pad': 'chord 1 band {} Hz (dB vs 250-500)', 'solo': 'solo band {} Hz'}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('st'); ap.add_argument('csp')
    ap.add_argument('--ref', action='append', required=True)
    ap.add_argument('--fixed', nargs='*', default=[]); ap.add_argument('--vars')
    ap.add_argument('--evals', type=int, default=80); ap.add_argument('--out')
    a = ap.parse_args()
    refs = []
    for s in a.ref:
        parts = s.split(':')
        kind, mid, rj, name = parts[:4]; w = float(parts[4]) if len(parts) > 4 else 1.0
        refs.append(dict(kind=kind, mid=os.path.abspath(mid), ref=json.load(open(rj))[name], w=w, name=name))
    st = os.path.abspath(a.st)
    work = tempfile.mkdtemp(prefix='tuneb_')
    P = Brass(a.csp)
    v = P.values()
    fixed = {}
    for f in a.fixed:
        k, x = f.split('='); fixed[k] = float(x); v[k] = float(x)
    names = a.vars.split(',') if a.vars else [k for k in VARS if k not in fixed]
    names = [k for k in names if k not in fixed]
    if not P.stac_on(): names = [k for k in names if k != 'stac']
    if P.get('fx_a2_type') != 4.0: names = [k for k in names if k != 'room']
    if 'glide' not in P.params or not any(r['kind'] == 'solo' for r in refs): names = [k for k in names if k != 'glide']
    step = {k: VARS[k][2] for k in names}
    n = [0]

    def evaluate(vals):
        Q = copy.deepcopy(P); Q.apply(vals)
        n[0] += 1
        d = os.path.join(work, f'r{n[0]}'); os.makedirs(d)
        csp = os.path.join(d, 'cand.csp'); Q.write(csp)
        total, ms = 0.0, []
        env = dict(os.environ); env.pop('CS_RENDER_DRY', None)
        for i, r in enumerate(refs):
            wd = os.path.join(d, f'w{i}')
            subprocess.run(['xvfb-run', '-a', st, '--render-midi', r['mid'], wd, '11', csp],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env, check=True)
            wav = os.path.join(wd, 'cand.wav')
            out = subprocess.run([sys.executable, os.path.join(HERE, SCRIPT[r['kind']]), r['mid'], wav],
                                 capture_output=True, text=True, check=True).stdout
            m = json.loads(out)['cand']
            if r['kind'] == 'solo':
                m.update(spectrum_bands(wav))
                if 'solo centroid (Hz)' not in r['ref']:
                    pass
            total += r['w'] * loss_one(r['kind'], m, r['ref']); ms.append(m)
        shutil.rmtree(d, ignore_errors=True)
        return total, ms

    # solo references need their own long-term spectrum
    for r in refs:
        if r['kind'] == 'solo' and 'solo centroid (Hz)' not in r['ref']:
            r['ref'].update(spectrum_bands(r['wav'] if 'wav' in r else os.path.join(os.path.dirname(r['mid']), r['name'] + '.wav')))

    best, bm = evaluate(v)
    print(f'start loss {best:.2f}', file=sys.stderr)

    def eq_passes(k):
        nonlocal best, bm, v
        for it in range(k):
            diffs = {f: [] for f in (125, 1000, 2000, 3000, 4000, 6000, 8000)}
            for r, m in zip(refs, bm):
                key = BANDKEYS[r['kind']]
                for f in diffs:
                    kk = key.format(130 if (f == 125 and r['kind'] == 'pad') else f)
                    a_, b_ = T.num(m.get(kk)), T.num(r['ref'].get(kk))
                    if a_ is not None and b_ is not None and not math.isnan(a_) and not math.isnan(b_):
                        diffs[f].append(a_ - b_)
            dd = {f: (sum(x) / len(x) if x else 0.0) for f, x in diffs.items()}
            cand = dict(v)
            cand['eqLow'] = max(-12, min(12, v['eqLow'] - 0.8 * dd[125]))
            cand['eqP2'] = max(-12, min(12, v['eqP2'] - 0.8 * (dd[1000] + dd[2000]) / 2))
            cand['eqP3'] = max(-12, min(12, v['eqP3'] - 0.8 * (dd[3000] + dd[4000]) / 2))
            cand['eqHigh'] = max(-12, min(12, v['eqHigh'] - 0.8 * (dd[6000] + dd[8000]) / 2))
            l, m = evaluate(cand)
            print(f'  eq pass {it}: loss {l:.2f} (was {best:.2f})', file=sys.stderr)
            if l >= best: break
            best, bm, v = l, m, cand

    eq_passes(2)
    while n[0] < a.evals and max(step.values()) > 0.015:
        improved = False
        for k in names:
            if n[0] >= a.evals: break
            lo, hi, _ = VARS[k]
            for sgn in (1, -1):
                cand = dict(v); cand[k] = min(hi, max(lo, v[k] + sgn * step[k]))
                if cand[k] == v[k]: continue
                l, m = evaluate(cand)
                if l < best - 1e-3:
                    best, bm, v = l, m, cand; improved = True
                    print(f'  {n[0]:3d} {k}={cand[k]:.3f} loss {best:.2f}', file=sys.stderr)
                    break
        if not improved:
            for k in step: step[k] *= 0.5
    eq_passes(3)
    res = {'loss': best, 'values': v, 'evals': n[0],
           'compare': [{k: [m.get(k), r['ref'].get(k)] for k in r['ref']} for r, m in zip(refs, bm)]}
    shutil.rmtree(work, ignore_errors=True)
    txt = json.dumps(res, indent=1, default=float)
    if a.out: open(a.out, 'w').write(txt)
    print(txt)


if __name__ == '__main__':
    main()

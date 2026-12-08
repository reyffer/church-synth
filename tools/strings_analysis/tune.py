#!/usr/bin/env python3
"""Tune one Section-engine strings preset against a reference render.

Edits the preset file's values (no rebuild), renders the reference MIDI part through it
with `cs_state_test --render-midi`, measures both with strmeasure.py and moves the
controls by coordinate descent until the measures match. Then matches the tone with the
preset's Param EQ (slot A1). Prints the tuned values as JSON.

Usage: tune.py <state_test> <preset.csp> <reference.mid> <ref_measures.json> <ref name>
              [--short] [--fixed name=value ...] [--evals N] [--out result.json]
"""
import sys, os, json, math, subprocess, tempfile, shutil, argparse, copy
import xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.abspath(__file__))

VARS = {  # name: (lo, hi, first step)
    'dyn': (0.2, 0.95, 0.12), 'vel': (0.0, 1.0, 0.2), 'ampVelo': (0.0, 1.0, 0.2),
    'bright': (0.0, 1.0, 0.12), 'noise': (0.02, 0.4, 0.06), 'vibDepth': (0.0, 1.0, 0.15),
    'vibRate': (0.0, 1.0, 0.2), 'vibDelay': (0.0, 1.5, 0.2), 'attack': (0.0, 1.0, 0.15),
    'bite': (0.0, 1.0, 0.15), 'into': (0.0, 1.0, 0.15), 'loose': (0.0, 1.0, 0.15),
    'bodyMix': (0.0, 1.0, 0.15), 'width': (0.0, 1.0, 0.15), 'release': (0.05, 1.0, 0.08),
    'send': (0.0, 0.7, 0.08), 'decay': (0.05, 2.0, 0.15), 'sustain': (0.0, 1.0, 0.15),
}
SEC = {'bright': 'bright', 'noise': 'noise', 'vibDepth': 'vib_depth', 'vibRate': 'vib_rate', 'vibDelay': 'vib_delay',
       'attack': 'attack', 'bite': 'bite', 'into': 'into', 'loose': 'loose', 'bodyMix': 'body_mix', 'width': 'width'}
EQ = {'eqLow': 'fx_a1_p2', 'eqP1': 'fx_a1_p4', 'eqP2': 'fx_a1_p6', 'eqP3': 'fx_a1_p8', 'eqHigh': 'fx_a1_p10'}


class Preset:
    def __init__(self, path):
        self.tree = ET.parse(path)
        self.root = self.tree.getroot()
        self.state = self.root.find('ChurchSynth')
        self.params = {p.get('id'): p for p in self.state.iter('PARAM')}
        self.routes = self.state.find('ROUTES')

    def get(self, pid): return float(self.params[pid].get('value'))
    def set(self, pid, v): self.params[pid].set('value', repr(float(v)))

    def route(self, src, dest):
        for r in self.routes.iter('ROUTE'):
            if r.get('src') == src and r.get('dest') == dest:
                return r
        return None

    def set_route(self, src, dest, amt):
        r = self.route(src, dest)
        if r is None:
            r = ET.SubElement(self.routes, 'ROUTE', {'src': src, 'dest': dest, 'amt': '0', 'sc': '', 'sca': '1.0'})
        r.set('amt', repr(float(amt)))

    def values(self, e=1):
        p = f'e{e}_sec_'
        r = self.route('Velocity', p + 'dyn')
        vel = float(r.get('amt')) if r is not None else 0.0
        v = {k: self.get(p + s) for k, s in SEC.items()}
        v.update(dyn=self.get(p + 'dyn') + 0.5 * vel, vel=vel, ampVelo=self.get('amp_velo'),
                 release=self.get('env1_r'), decay=self.get('env1_d'), sustain=self.get('env1_s'),
                 send=self.get('fx_aux_send'))
        for k, pid in EQ.items():
            v[k] = (self.get(pid) - 0.5) * 30.0
        return v

    def apply(self, v, e=1):
        p = f'e{e}_sec_'
        for k, s in SEC.items():
            self.set(p + s, v[k])
        self.set(p + 'dyn', max(0.0, v['dyn'] - 0.5 * v['vel']))
        self.set_route('Velocity', p + 'dyn', v['vel'])
        self.set('amp_velo', v['ampVelo']); self.set('env1_r', v['release'])
        self.set('env1_d', v['decay']); self.set('env1_s', v['sustain']); self.set('fx_aux_send', v['send'])
        for k, pid in EQ.items():
            self.set(pid, min(1.0, max(0.0, 0.5 + v[k] / 30.0)))

    def write(self, path): self.tree.write(path, encoding='UTF-8', xml_declaration=True)


def num(x):
    try:
        return float(x)
    except (TypeError, ValueError):
        return None


def pair(s):
    try:
        a, b = s.split('/')
        return float(a), float(b)
    except Exception:
        return None, None


def loss(o, r, short):
    L = []
    def add(w, d): L.append(w * d * d)
    def t(key, w=1.0, tol=0.5, floor=5.0):
        a, b = num(o.get(key)), num(r.get(key))
        if a is None or b is None or math.isnan(a) or math.isnan(b): return
        add(w, math.log2(max(a, floor) / max(b, floor)) / tol)
    def d(key, w=1.0, tol=3.0):
        a, b = num(o.get(key)), num(r.get(key))
        if a is None or b is None or math.isnan(a) or math.isnan(b): return
        add(w, (a - b) / tol)
    if not short:
        t('mf chord: onset to -10 dB of held (ms)', 1.0)
        t('mf chord: onset to -3 dB of held (ms)', 1.5)
        t('pp chord: onset to -10 dB of held (ms)', 0.7)
        t('pp chord: onset to -3 dB of held (ms)', 1.0)
        a, b = o.get('mf chord: level 0.1 / 0.2 / 0.4 / 0.7 s vs held (dB)'), r.get('mf chord: level 0.1 / 0.2 / 0.4 / 0.7 s vs held (dB)')
        try:
            for x, y in zip(a.split('/'), b.split('/')): add(0.4, (float(x) - float(y)) / 3.0)
        except Exception: pass
        d('pp vs mf chord level (dB)', 1.0, 3.0)
        t('vibrato held (cents sd)', 1.0, 0.35, 1.0)
        d('vibrato held rate (Hz)', 0.6, 0.6)
        t('vibrato first 0.1-0.5 s (cents sd)', 0.4, 0.5, 1.0)
    t('short: onset to -3 dB of peak (ms)', 1.0 if short else 0.5)
    t('short: time to -20 dB from peak (ms)', 1.0 if short else 0.4, 0.4)
    d('short: ghost (vel <= 45) vs accent (vel >= 85) level (dB)', 0.8, 3.0)
    t('release: ms to -20 dB', 1.0, 0.4)
    t('mf chord: held brightness (Hz)', 1.0, 0.15, 50.0)
    for bnd in (125, 1000, 2000, 3000, 4000, 6000, 8000):
        d(f'band {bnd} Hz (dB vs 250-500)', 0.25, 2.5)
    for s in ('100-400', '400-2500', '2500-10000'):
        d(f'side/mid {s} Hz (dB)', 0.7, 1.5)
    oa, ob = pair(o.get('mf chord: bow noise first 120 ms / held (dB)', ''))
    ra, rb = pair(r.get('mf chord: bow noise first 120 ms / held (dB)', ''))
    if oa is not None and ra is not None:
        add(0.4, (oa - ra) / 3.0)
        add(0.6, max(0.0, ob - (rb - 1.0)) / 3.0)  # held noise: at or below the reference (owner: less noise)
    return sum(L)


class Runner:
    def __init__(self, st, mid, refm, refname, short, workdir):
        self.st, self.mid, self.short, self.work = st, mid, short, workdir
        self.ref = refm[refname]
        self.n = 0

    def measure(self, preset):
        self.n += 1
        d = os.path.join(self.work, f'r{self.n}')
        os.makedirs(d, exist_ok=True)
        csp = os.path.join(d, 'cand.csp'); preset.write(csp)
        env = dict(os.environ); env.pop('CS_RENDER_DRY', None)
        subprocess.run(['xvfb-run', '-a', self.st, '--render-midi', self.mid, os.path.join(d, 'wav'), '36', csp],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env, check=True)
        out = subprocess.run([sys.executable, os.path.join(HERE, 'strmeasure.py'), self.mid, os.path.join(d, 'wav', 'cand.wav')],
                             capture_output=True, text=True, check=True).stdout
        shutil.rmtree(d, ignore_errors=True)
        return json.loads(out)['cand']


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('st'); ap.add_argument('csp'); ap.add_argument('mid'); ap.add_argument('refjson'); ap.add_argument('ref')
    ap.add_argument('--short', action='store_true'); ap.add_argument('--fixed', nargs='*', default=[])
    ap.add_argument('--evals', type=int, default=70); ap.add_argument('--out')
    a = ap.parse_args()
    refm = json.load(open(a.refjson))
    work = tempfile.mkdtemp(prefix='tune_')
    R = Runner(os.path.abspath(a.st), os.path.abspath(a.mid), refm, a.ref, a.short, work)
    P = Preset(a.csp)
    v = P.values()
    fixed = {}
    for f in a.fixed:
        k, x = f.split('='); fixed[k] = float(x); v[k] = float(x)
    names = [k for k in VARS if k not in fixed and (a.short or k not in ('decay', 'sustain'))]
    if a.short: names = [k for k in names if k not in ('vibDelay', 'vibRate')]
    step = {k: VARS[k][2] for k in names}

    def evaluate(vals):
        Q = copy.deepcopy(P); Q.apply(vals); m = R.measure(Q); return loss(m, R.ref, a.short), m

    bands = lambda m, f: num(m.get(f'band {f} Hz (dB vs 250-500)'))

    def eq_passes(n):
        nonlocal best, bm, v
        for it in range(n):
            diff = {f: (bands(bm, f) or 0) - (bands(R.ref, f) or 0) for f in (125, 1000, 2000, 3000, 4000, 6000, 8000)}
            cand = dict(v)
            cand['eqLow'] = max(-12, min(12, v['eqLow'] - 0.8 * diff[125]))
            cand['eqP2'] = max(-12, min(12, v['eqP2'] - 0.8 * (diff[1000] + diff[2000]) / 2))
            cand['eqP3'] = max(-12, min(12, v['eqP3'] - 0.8 * (diff[3000] + diff[4000]) / 2))
            cand['eqHigh'] = max(-12, min(12, v['eqHigh'] - 0.8 * (diff[6000] + diff[8000]) / 2))
            l, m = evaluate(cand)
            print(f'  eq pass {it}: loss {l:.2f} (was {best:.2f})', file=sys.stderr)
            if l >= best: break
            best, bm, v = l, m, cand

    best, bm = evaluate(v)
    print(f'start loss {best:.2f}', file=sys.stderr)
    eq_passes(2)
    while R.n < a.evals and max(step.values()) > 0.015:
        improved = False
        for k in names:
            if R.n >= a.evals: break
            lo, hi, _ = VARS[k]
            for sgn in (1, -1):
                cand = dict(v); cand[k] = min(hi, max(lo, v[k] + sgn * step[k]))
                if cand[k] == v[k]: continue
                l, m = evaluate(cand)
                if l < best - 1e-3:
                    best, bm, v = l, m, cand; improved = True
                    print(f'  {R.n:3d} {k}={cand[k]:.3f} loss {best:.2f}', file=sys.stderr)
                    break
        if not improved:
            for k in step: step[k] *= 0.5
    eq_passes(3)
    res = {'ref': a.ref, 'loss': best, 'compare': {k: [bm.get(k), R.ref.get(k)] for k in R.ref}, 'values': v, 'measures': bm, 'evals': R.n}
    shutil.rmtree(work, ignore_errors=True)
    txt = json.dumps(res, indent=1)
    if a.out: open(a.out, 'w').write(txt)
    print(txt)


if __name__ == '__main__':
    main()

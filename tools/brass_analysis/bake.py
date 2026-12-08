#!/usr/bin/env python3
"""Write tuned values (tune.py / tune_brass.py results) back into a pack's C++ table.

Usage: bake.py <pack.cpp> <strings|brass> <ConstName>=<result.json> ...
Each ConstName is a `const Str kX { ... };` / `const Brs kX { ... };` line in the pack;
fields the tuner produced are replaced, the others (body, players, pos, coarse, wheel)
are kept. Values are rounded to what a person would type.
"""
import sys, re, json

FIELDS = {
    'strings': ['body', 'players', 'pos', 'width', 'coarse', 'dyn', 'vel', 'wheel', 'ampVelo', 'bright', 'noise',
                'vibDepth', 'vibRate', 'vibDelay', 'attack', 'bite', 'into', 'loose', 'bodyMix', 'decay', 'sustain',
                'release', 'send', 'eqLow', 'eqP1', 'eqP2', 'eqP3', 'eqHigh'],
    'brass': ['body', 'players', 'pos', 'width', 'coarse', 'dyn', 'vel', 'wheel', 'ampVelo', 'bright', 'noise',
              'vibDepth', 'vibRate', 'vibDelay', 'attack', 'blat', 'scoop', 'bloom', 'into', 'loose', 'bodyMix',
              'release', 'send', 'room', 'stac', 'eqLow', 'eqP1', 'eqP2', 'eqP3', 'eqHigh'],
}
CAPS = {'noise': 0.15}  # strings: the owner asked for less bow noise than v0.8 had


def fmt(k, v):
    if k.startswith('eq'):
        return f'{round(v * 2) / 2:.1f}f'
    x = f'{round(v, 3):g}'
    return (x if '.' in x else x + '.0') + 'f'


def main():
    path, family = sys.argv[1], sys.argv[2]
    src = open(path).read()
    names = FIELDS[family]
    for spec in sys.argv[3:]:
        const, js = spec.split('=', 1)
        vals = json.load(open(js))['values']
        m = re.search(r'(const (?:Str|Brs) ' + re.escape(const) + r'\s*\{)([^}]*)(\};)', src)
        assert m, const
        parts = [p.strip() for p in m.group(2).split(',')]
        assert len(parts) == len(names), (const, len(parts), len(names))
        for i, k in enumerate(names):
            if k in vals:
                v = vals[k]
                if family == 'strings' and k in CAPS:
                    v = min(v, CAPS[k])
                if family == 'brass' and k == 'stac' and float(parts[i].rstrip('f')) == 0.0:
                    continue  # not a staccato preset
                parts[i] = fmt(k, v)
        line = m.group(1) + ' ' + ', '.join(parts) + ' ' + m.group(3)
        src = src[:m.start()] + line + src[m.end():]
    open(path, 'w').write(src)


if __name__ == '__main__':
    main()

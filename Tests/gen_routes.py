"""Маршруты, трубы, тросы и мягкие места из meta.json простым текстом для проверки ядра."""
import json, sys
m = json.load(open(sys.argv[1])); f = lambda *a: print(*[x for q in a for x in (q if isinstance(q, (list, tuple)) else [q])])
for c in m['climbs']: f('pipe', c['a'], c['b'], [c['n'][0], c['n'][1]], c['edge'], int(c['k'] != 'pipe'))
for l in m['lines']: f('line', l['a'], l['b'])
for s in m['softLandings']: f('soft', s['min'], s['max'])
for r in m['routes']:
    f('route', r['name'], len(r['points']))
    for i, p in enumerate(r['points']): f(p, r['moves'][i - 1] if i and 'moves' in r else '-', int('moves' in r))

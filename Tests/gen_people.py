"""people.json и точки города в простой текст для проверок без Unreal."""
import json, sys
p = json.load(open(sys.argv[1])); m = json.load(open(sys.argv[2])); o = []
o.append(' '.join(map(str, [p['fps'], len(p['people'])] + p['parents'])))
for who, d in p['people'].items():
    o.append(f"{who} {len(d['clips'])}")
    for q, r in zip(d['rest_q'], d['rest_p']): o.append(' '.join(map(str, q + r)))
    for n, c in d['clips'].items(): o.append(f"{n} {c['at']} {c['frames']} {c['len']} {int(c['loop'])}")
s = m['spawn']; o.append(' '.join(map(str, s['position'] + [s['yaw']] + m['marks']['safe'])))
hs = m['marks'].get('homes', []); o.append(str(len(hs))); o += [' '.join(map(str, h['lo'] + h['hi'] + h['out'] + h['bed'] + h['man'])) for h in hs]; print('\n'.join(o))

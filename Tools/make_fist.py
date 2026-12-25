"""player_fist.glb: тот же герой, но кисти сжаты в кулак вокруг трубы (костей пальцев в модели нет)."""
import json, struct, sys, os
import numpy as np
D = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); f = D + '/SourceAssets/player.glb'; b = bytearray(open(f, 'rb').read()); n = struct.unpack('<I', b[12:16])[0]; g = json.loads(b[20:20 + n]); base = 28 + n
P = json.load(open(D + '/Content/Data/people.json')); who = P['people']['player']; B = P['bones']
def M(q): x, y, z, w = q; return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
R, O = [], []
for i, p in enumerate(P['parents']): r, o = M(who['rest_q'][i]), np.array(who['rest_p'][i]); R.append(r if p < 0 else R[p] @ r); O.append(o if p < 0 else O[p] + R[p] @ o)
def view(k):
    a = g['accessors'][k]; v = g['bufferViews'][a['bufferView']]; assert a['componentType'] == 5126 and 'byteStride' not in v
    return np.frombuffer(b, '<f4', a['count'] * 3, base + v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, 3)
def turn(an, v): c, s = np.cos(an), np.sin(an); return np.stack([v[:, 0] * c - v[:, 1] * s, v[:, 0] * s + v[:, 1] * c, v[:, 2]], 1)
def thumb(p, q, hand):
    """Палец сгибается поперёк трубы: ось пальца идёт по дуге вокруг неё, сечение поворачивается вместе с осью."""
    z0, cx, cy, r1 = .03, -.031, .086, .030; th = hand & (p[:, 2] > z0) & ((p[:, 2] > .045) | (p[:, 0] < -.004) & (p[:, 1] < .078)) & (p[:, 1] < .1); s = np.clip(p[:, 2] - z0, 0, None)
    zs = np.linspace(0, .062, 32); mid = np.array([[-.030 - .5 * z, .040 + .72 * z] for z in zs]) # ось пальца в покое, по замерам сечений
    mx, my = np.interp(s, zs, mid[:, 0]), np.interp(s, zs, mid[:, 1]); a0 = np.arctan2(mid[0, 1] - cy, mid[0, 0] - cx); r0 = np.hypot(mid[0, 0] - cx, mid[0, 1] - cy)
    ph = 1.45 * np.clip(zs / .026, 0, 1) ** 1.2; ds = np.gradient(zs); rad = r0 + (r1 - r0) * np.clip(zs / .03, 0, 1); z = z0 + np.cumsum(np.cos(ph) * ds) - ds[0]; a = a0 - np.cumsum(np.sin(ph) * ds / rad)
    P, A, RR, Z = (np.interp(s, zs, k) for k in (ph, a, rad, z)); e0 = np.array([np.cos(a0), np.sin(a0)]); t0 = np.array([np.sin(a0), -np.cos(a0)]); er = np.stack([np.cos(A), np.sin(A)], 1); et = np.stack([np.sin(A), -np.cos(A)], 1)
    def bend(x, y, w): o, k = x * e0[0] + y * e0[1], x * t0[0] + y * t0[1]; g = k * np.cos(P) + w * np.sin(P); return np.stack([er[:, 0] * o + et[:, 0] * g, er[:, 1] * o + et[:, 1] * g, w * np.cos(P) - k * np.sin(P)], 1)
    c = np.stack([cx + er[:, 0] * RR, cy + er[:, 1] * RR, Z], 1); return c + bend(p[:, 0] - mx, p[:, 1] - my, 0 * s), bend(q[:, 0], q[:, 1], q[:, 2]), th
tot = 0
for m in g['meshes']:
    if m['name'] != 'Body': continue
    for pr in m['primitives']:
      for side in (1, -1): # правая и зеркальная левая
        i = B.index('hand.R' if side > 0 else 'hand.L'); r, o = R[i] * [side, 1, 1], O[i]
        v, nm = view(pr['attributes']['POSITION']), view(pr['attributes']['NORMAL']); V, Nn = v.astype(float).copy(), nm.astype(float).copy(); p = (V - o) @ r; q = Nn @ r; L = np.linalg.norm(p, axis=1); hand = (V[:, 0] * side <= -.4) & (L < .25)
        t, tn, th = thumb(p, q, hand)
        fi = hand & ~th & (p[:, 1] >= .086); mid = -np.maximum(0, p[:, 1] - .1) * .85; c0 = .031 if side > 0 else .021; rr = c0 + np.clip(p[:, 0] - mid, -.012, .012); a = (p[:, 1] - .086) / (c0 - .0025); a = np.minimum(a, 4.6); u = np.stack([-c0 + rr * np.cos(a), .086 + rr * np.sin(a), p[:, 2] * .92], 1); un = turn(a - np.arctan2(np.maximum(0, p[:, 1] - .1), .06), q)
        for k, pp, nn in ((th, t, tn), (fi, u, un)): V[k] = pp[k] @ r.T + o; Nn[k] = nn[k] @ r.T
        for key, arr in (('POSITION', V), ('NORMAL', Nn)): a0 = g['accessors'][pr['attributes'][key]]; vw = g['bufferViews'][a0['bufferView']]; s = base + vw.get('byteOffset', 0) + a0.get('byteOffset', 0); d = arr.astype('<f4').tobytes(); b[s:s + len(d)] = d
        tot += int(th.sum() + fi.sum())
open(D + '/SourceAssets/player_fist.glb', 'wb').write(b); print('вершин кисти', tot)

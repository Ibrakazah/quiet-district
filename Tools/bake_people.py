"""Скелеты и движения людей в простой двоичный файл для ядра на C++ (метры, Y вверх, как в Godot).
people.json: порядок костей, родители, покой каждого скелета, список движений; people.bin: float32, на кадр 21*4 поворота и 3 числа места таза."""
import json, struct, sys, os, shutil
import numpy as np
G, OUT = sys.argv[1], sys.argv[2]; FPS = 30
PEOPLE = ['player', 'civ_male_a', 'civ_male_b', 'civ_female_a', 'civ_female_b', 'police']
SKIP = {'phone', 'drive', 'enter_car', 'exit_car', 'dragged_out', 'drag_out', 'aim', 'aim_pistol', 'aim_rifle', 'reload', 'hands_up', 'flee', 'turn_left', 'turn_right', 'dive', 'throw'}
LOOP = {'idle', 'idle_var', 'walk', 'run', 'sprint', 'jump_air', 'fall', 'cower', 'talk', 'sit', 'crouch_idle', 'crouch_walk', 'strafe_left', 'strafe_right', 'shamble', 'wallclimb', 'burn', 'walk_back', 'fight_idle'}
BONES = ['hips', 'spine', 'chest', 'neck', 'head', 'shoulder.L', 'upper_arm.L', 'forearm.L', 'hand.L', 'shoulder.R', 'upper_arm.R', 'forearm.R', 'hand.R', 'thigh.L', 'shin.L', 'foot.L', 'toe.L', 'thigh.R', 'shin.R', 'foot.R', 'toe.R']
def qm(a, b):
    ax, ay, az, aw = np.moveaxis(np.asarray(a, float), -1, 0); bx, by, bz, bw = np.moveaxis(np.asarray(b, float), -1, 0)
    return np.stack([aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx, aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz], -1)
inv = lambda q: np.asarray(q) * [-1, -1, -1, 1]; norm = lambda q: q / np.linalg.norm(q, axis=-1, keepdims=True)
rot = lambda q, v: qm(qm(q, np.append(v, 0.0)), inv(q))[:3]
class Glb:
    def __init__(s, f):
        b = open(f, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; s.g = json.loads(b[20:20 + n]); s.b = b[28 + n:]; s.id = {x.get('name'): i for i, x in enumerate(s.g['nodes'])}
        s.par = {c: i for i, x in enumerate(s.g['nodes']) for c in x.get('children', [])}
        s.q = {k: np.array(s.g['nodes'][s.id[k]].get('rotation', [0, 0, 0, 1]), float) for k in BONES}; s.p = {k: np.array(s.g['nodes'][s.id[k]].get('translation', [0, 0, 0]), float) for k in BONES}
        nm = lambda i: s.g['nodes'][i].get('name'); s.pa = {k: nm(s.par[s.id[k]]) if s.id[k] in s.par and nm(s.par[s.id[k]]) in BONES else None for k in BONES}
        root = s.par.get(s.id['hips']); r = s.g['nodes'][root] if root is not None else {}; assert not any(k in r for k in ('rotation', 'translation', 'scale', 'matrix')), 'корень с поворотом'
        s.gq, s.gp = {}, {}
        for k in BONES: a = s.pa[k]; s.gq[k] = norm(qm(s.gq[a], s.q[k])) if a else s.q[k]; s.gp[k] = s.gp[a] + rot(s.gq[a], s.p[k]) if a else s.p[k]
    def acc(s, i):
        a = s.g['accessors'][i]; v = s.g['bufferViews'][a['bufferView']]; n = {'SCALAR': 1, 'VEC3': 3, 'VEC4': 4}[a['type']]; t = {5126: '<f4', 5122: '<i2', 5120: 'i1'}[a['componentType']]
        d = np.frombuffer(s.b, t, a['count'] * n, v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, n).astype(float); return d / {5126: 1, 5122: 32767, 5120: 127}[a['componentType']]
    def clip(s, name):
        a = next(x for x in s.g['animations'] if x['name'] == name); rs, ps, end = {}, None, 0.0; nm = {i: k for k, i in s.id.items()}
        for c in a['channels']:
            k, m = nm[c['target']['node']], c['target']['path']; sm = a['samplers'][c['sampler']]; t = s.acc(sm['input'])[:, 0]; v = s.acc(sm['output']); end = max(end, t[-1])
            if k not in BONES: continue
            assert sm.get('interpolation', 'LINEAR') != 'CUBICSPLINE'
            if m == 'rotation': rs[k] = (t, v)
            elif m == 'translation' and k == 'hips': ps = (t, v)
        return rs, ps, end
def sample(t, v, at, quat):
    j = np.clip(np.searchsorted(t, at, 'right') - 1, 0, max(0, len(t) - 2)); n = np.minimum(j + 1, len(t) - 1); w = np.clip((at - t[j]) / np.maximum(t[n] - t[j], 1e-9), 0, 1)[:, None]; a, b = v[j], v[n]
    if not quat: return a + (b - a) * w
    d = (a * b).sum(-1, keepdims=True); b = np.where(d < 0, -b, b); d = np.clip(abs(d), 0, 1); th = np.arccos(d); sn = np.sin(th); near = sn < 1e-4; sn = np.where(near, 1, sn)
    return norm(np.where(near, a + (b - a) * w, a * np.sin((1 - w) * th) / sn + b * np.sin(w * th) / sn))
src = Glb(G + '/assets/anims/humanoid_anims.glb'); own = [a['name'] for a in src.g['animations'] if a['name'] not in SKIP]; info = dict(fps=FPS, bones=BONES, parents=[BONES.index(src.pa[k]) if src.pa[k] else -1 for k in BONES], people={}); out = []; at = 0
for who in PEOPLE:
    d = Glb(f'{G}/assets/characters/{who}.glb'); k = max(.05, d.gp['hips'][1]) / max(.05, src.gp['hips'][1]); clips = {}
    assert all(d.pa[b] == src.pa[b] for b in BONES); I = np.array([0, 0, 0, 1.0])
    for n in own:
        rs, ps, end = src.clip(n); fr = max(1, int(round(end * FPS))) + 1; ts = np.linspace(0, end, fr); f = np.zeros((fr, 87))
        for i, b in enumerate(BONES):
            if b not in rs: f[:, i * 4:i * 4 + 4] = d.q[b]; continue
            a = d.pa[b]; A = qm(inv(d.gq[a] if a else I), src.gq[a] if a else I); B = qm(inv(src.gq[b]), d.gq[b]); f[:, i * 4:i * 4 + 4] = norm(qm(qm(A, sample(*rs[b], ts, True)), B))
        f[:, 84:] = d.p['hips'] + ((sample(*ps, ts, False) - src.p['hips']) * k if ps else 0)
        clips[n] = dict(at=at, frames=fr, len=end, loop=n in LOOP); out.append(f.astype('<f4').tobytes()); at += fr * 87
    info['people'][who] = dict(rest_q=[[round(float(x), 7) for x in d.q[b]] for b in BONES], rest_p=[[round(float(x), 7) for x in d.p[b]] for b in BONES], clips=clips)
open(OUT + '/people.bin', 'wb').write(b''.join(out)); json.dump(info, open(OUT + '/people.json', 'w'), separators=(',', ':')); shutil.copy(G + '/map/meta.json', OUT + '/meta.json')
print('людей', len(PEOPLE), 'движений', len(own), 'байт', at * 4, 'родители', info['parents'])

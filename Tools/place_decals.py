"""Ищет ровные куски стен и расклеивает плакаты, надписи, подтёки и кровь: Blender -b --factory-startup --python place_decals.py → SourceAssets/decals.json"""
import json, struct, random, math, os
import numpy as np
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
D = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/SourceAssets/'; b = open(D + 'city.glb', 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + n]); B = b[28 + n:]
def rd(i):
    a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; dt = np.dtype({5126: '<f4', 5123: '<u2', 5125: '<u4'}[a['componentType']]); k = {'SCALAR': 1, 'VEC3': 3}[a['type']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); s = dt.itemsize * k; st = v.get('byteStride', s)
    return np.frombuffer(B, 'u1', st * (a['count'] - 1) + s, o)[np.arange(a['count'])[:, None] * st + np.arange(s)].copy().view(dt).reshape(-1, k)
vs, fs, ms, at = [], [], [], 0
for nd in j['nodes']:
    if 'mesh' not in nd or not nd['name'].startswith('city_'): continue
    assert not any(k in nd for k in ('matrix', 'translation', 'rotation', 'scale')), nd
    for p in j['meshes'][nd['mesh']]['primitives']:
        m = j['materials'][p['material']]['name']
        if m == 'water': continue
        v = rd(p['attributes']['POSITION']).astype(float); f = rd(p['indices']).reshape(-1, 3).astype(int) + at; vs.append(v); fs.append(f); ms += [m] * len(f); at += len(v)
T = BVHTree.FromPolygons(np.concatenate(vs).tolist(), np.concatenate(fs).tolist(), epsilon=0); print('треугольников', len(ms))
R = random.Random(25); WALL = ('plaster', 'brick', 'concrete', 'panel'); KIND = dict(graffiti=(9, 2.7, 1.95, (1.55, 1.8), 26, WALL), notice=(34, .46, .753, (1.45, 1.7), 9, WALL + ('corrugated', 'wood')), posters=(34, 1.25, 1.056, (1.4, 1.7), 9, WALL), blood=(26, .95, 1.036, (.9, 1.5), 10, WALL + ('corrugated',)), leak=(90, 1.5, .743, (2.6, 9), 4, WALL)); out = []
def flat(c, nn, w, h, mat):
    s = V((nn.z, 0, -nn.x))
    for a in (-.5, -.25, 0, .25, .5):
        for e in (-.5, -.25, 0, .25, .5):
            q, _, i, d = T.ray_cast(c + nn * .45 + s * a * w * 1.08 + V((0, e * h * 1.08, 0)), -nn, .6)
            if q is None or abs(d - .45) > .012 or ms[i] != mat: return False
    return True
for k, (cnt, w, asp, (y0, y1), gap, mats) in KIND.items():
    got = 0
    for _ in range(60000):
        if got >= cnt: break
        o = V((R.uniform(-62, 62), 1.5, R.uniform(-78, 78))); q, _, i, d = T.ray_cast(o, V((0, -1, 0)), 2.6)
        if q is None or d < 1.1: continue
        y = q.y + R.uniform(y0, y1); a = R.randrange(4) * math.pi / 2; dr = V((round(math.sin(a)), 0, round(math.cos(a)))); q, nn, i, d = T.ray_cast(V((o.x, y, o.z)), dr, 9)
        if q is None or d < 1.0 or ms[i] not in mats or abs(nn.y) > .02: continue
        if nn.dot(dr) > 0: nn = -nn
        z = w * R.uniform(.8, 1.2); h = z / asp
        if any((V(x['p']) - q).length < (gap if x['k'] == k else 1.1 + (z + x['w']) / 2) for x in out) or not flat(q, nn, z, h, ms[i]): continue
        out.append(dict(k=k, p=[round(x, 3) for x in q], n=[round(x, 4) for x in nn], w=round(z, 3), h=round(h, 3), a=round(R.uniform(-.06, .06) if k in ('notice', 'posters', 'graffiti') else R.uniform(-.5, .5) if k == 'blood' else 0, 3), m=ms[i])); got += 1
    print(k, got, 'из', cnt)
json.dump(out, open(D + 'decals.json', 'w'), ensure_ascii=False, indent=0); print('наклеек', len(out))

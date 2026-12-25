"""Эталон для check_level.py: высота верхней поверхности в 400 точках, прямо из collision.glb."""
import json, struct, random, os, numpy as np
SRC = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/SourceAssets'
b = open(SRC + '/collision.glb', 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + n]); bn = b[28 + n:]; tris = []
def rd(i, dt, k): a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; return np.frombuffer(bn, dt, a['count'] * k, v['byteOffset']).reshape(-1, k)
for m in j['meshes']:
    if not m['name'].startswith('COL_'): continue
    p = m['primitives'][0]; tris.append(rd(p['attributes']['POSITION'], '<f4', 3)[rd(p['indices'], '<u4', 1).ravel()].reshape(-1, 3, 3))
t = np.concatenate(tris).astype('f8'); A, B, C = t[:, 0], t[:, 1], t[:, 2]; e1, e2 = B - A, C - A; nrm = np.cross(e1, e2)
def top(x, z): # высший треугольник, смотрящий вверх
    d = e1[:, 0] * e2[:, 2] - e1[:, 2] * e2[:, 0]; ok = nrm[:, 1] > 1e-6; d = np.where(ok, d, 1); px, pz = x - A[:, 0], z - A[:, 2]; u = (px * e2[:, 2] - pz * e2[:, 0]) / d; v = (e1[:, 0] * pz - e1[:, 2] * px) / d; h = ok & (u >= 0) & (v >= 0) & (u + v <= 1); return (A[h, 1] + u[h] * e1[h, 1] + v[h] * e2[h, 1]).max() if h.any() else None
r = random.Random(4); out = []
for _ in range(400): x, z = r.uniform(-75, 75), r.uniform(-75, 75); out.append((x, z, top(x, z)))
json.dump(out, open(SRC + '/heights.json', 'w')); print('точек', len(out), 'пустых', sum(o[2] is None for o in out))

"""Столкновения города одним файлом для ядра: на треугольник 9 float32 и uint32 вида поверхности (метры, Y вверх)."""
import json, struct, os, numpy as np
D = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); KIND = ['concrete', 'brick', 'cloth', 'dirt', 'foliage', 'metal', 'wood']
b = open(D + '/SourceAssets/collision.glb', 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + n]); bn = b[28 + n:]; out = []; tot = 0
def rd(i, dt, k): a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; return np.frombuffer(bn, dt, a['count'] * k, v['byteOffset']).reshape(-1, k)
for m in j['meshes']:
    if not m['name'].startswith('COL_'): continue
    p = m['primitives'][0]; t = rd(p['attributes']['POSITION'], '<f4', 3)[rd(p['indices'], '<u4', 1).ravel()].reshape(-1, 9); r = np.zeros(len(t), [('v', '<f4', 9), ('s', '<u4')]); r['v'] = t; r['s'] = KIND.index(m['name'][4:]); out.append(r.tobytes()); tot += len(t)
open(D + '/Content/Data/collision.bin', 'wb').write(b''.join(out)); print('треугольников', tot)

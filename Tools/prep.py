"""Готовит файлы города для Unreal: python3 prep.py <папка godot> <папка SourceAssets>"""
import json, struct, sys, os, numpy as np
G, O = sys.argv[1], sys.argv[2]; os.makedirs(O, exist_ok=True)
def load(p):
    b = open(p, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; return json.loads(b[20:20 + n]), b[28 + n:]
def save(p, j, bn):
    t = json.dumps(j, separators=(',', ':')).encode(); t += b' ' * (-len(t) % 4); bn += b'\0' * (-len(bn) % 4)
    open(p, 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(t) + len(bn)) + struct.pack('<II', len(t), 0x4E4F534A) + t + struct.pack('<II', len(bn), 0x004E4942) + bn)
CT = {5120: 'i1', 5121: 'u1', 5122: '<i2', 5123: '<u2', 5125: '<u4', 5126: '<f4'}; NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}
def acc(j, bn, i):
    a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; n = NC[a['type']]; dt = np.dtype(CT[a['componentType']]); o = v.get('byteOffset', 0) + a.get('byteOffset', 0); st = v.get('byteStride', 0) or n * dt.itemsize
    r = np.ndarray((a['count'], n), dt, bn, o, (st, dt.itemsize)); return np.array(r)
# город: экземпляры отдельно, прототипы одним узлом каждый
j, bn = load(G + '/map/city.glb'); keep = []; loose = []
for n in j['nodes']:
    if n['name'].startswith('inst_') or 'mesh' not in n: continue
    m = j['meshes'][n['mesh']]['name']
    if n['name'].startswith('chunk_152'): loose.append({'mesh': m, 't': n['translation'], 'r': n['rotation'], 's': n.get('scale', [1, 1, 1])}); continue
    if not n['name'].startswith('city_'): print('пропущен узел', n['name']); continue
    n.pop('children', None); keep.append(n)
names = {m['name']: i for i, m in enumerate(j['meshes'])}
for k in ('chunk', 'grass', 'ivy', 'leaves'): keep.append({'name': 'proto_' + k, 'mesh': names[k]}); j['meshes'][names[k]]['name'] = 'proto_' + k
j['nodes'] = keep; j['scenes'] = [{'nodes': list(range(len(keep)))}]; j['scene'] = 0; j.pop('animations', None); j.pop('skins', None)
j['extensionsUsed'] = [e for e in j.get('extensionsUsed', []) if 'instanc' not in e]; j['extensionsRequired'] = [e for e in j.get('extensionsRequired', []) if 'instanc' not in e]
if not j['extensionsRequired']: j.pop('extensionsRequired')
save(O + '/city.glb', j, bn); json.dump(loose, open(O + '/loose.json', 'w')); print('город: узлов', len(keep), 'отдельных', len(loose))
# столкновения: по одной сетке на вид поверхности и клетку 40 м
j, bn = load(G + '/map/collision.glb'); g = {}
for n in j['nodes']:
    if 'mesh' not in n: continue
    s = n['name'].split('_')[1]
    for p in j['meshes'][n['mesh']]['primitives']:
        v = acc(j, bn, p['attributes']['POSITION']); i = acc(j, bn, p['indices']).ravel().astype('u4'); g.setdefault(s, []).append((v, acc(j, bn, p['attributes']['NORMAL']), i))
bufs = []; views = []; accs = []; meshes = []; nodes = []; off = 0
def push(a, tgt, ct, ty, mm=False):
    global off
    b = a.tobytes(); b += b'\0' * (-len(b) % 4); views.append({'buffer': 0, 'byteOffset': off, 'byteLength': len(b), 'target': tgt}); bufs.append(b); off += len(b); d = {'bufferView': len(views) - 1, 'componentType': ct, 'count': len(a), 'type': ty}
    if mm: d['min'] = a.min(0).tolist(); d['max'] = a.max(0).tolist()
    accs.append(d); return len(accs) - 1
def mesh(name, v, n, i, uv=None):
    at = {'POSITION': push(v.astype('<f4'), 34962, 5126, 'VEC3', True), 'NORMAL': push(n.astype('<f4'), 34962, 5126, 'VEC3')}
    if uv is not None: at['TEXCOORD_0'] = push(uv.astype('<f4'), 34962, 5126, 'VEC2')
    meshes.append({'name': name, 'primitives': [{'attributes': at, 'indices': push(i.astype('<u4'), 34963, 5125, 'SCALAR'), 'material': 0}]}); nodes.append({'name': name, 'mesh': len(meshes) - 1})
def flush(p): save(p, {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': list(range(len(nodes)))}], 'nodes': nodes, 'meshes': meshes, 'materials': [{'name': 'm'}], 'accessors': accs, 'bufferViews': views, 'buffers': [{'byteLength': off}]}, b''.join(bufs))
tot = 0
for s, ps in sorted(g.items()):
    o = 0; vs, ns, ix = [], [], []
    for v, n, i in ps: vs.append(v); ns.append(n); ix.append(i + o); o += len(v)
    mesh('COL_' + s, np.concatenate(vs), np.concatenate(ns), np.concatenate(ix)); tot += len(np.concatenate(ix)) // 3
v = np.array([[-.75, -.65, 0], [.75, -.65, 0], [.75, .65, 0], [-.75, .65, 0]]); mesh('proto_lit', v, np.tile([0, 0, 1.0], (4, 1)), np.array([0, 1, 2, 0, 2, 3]), np.array([[0, 1], [1, 1], [1, 0], [0, 0]]))
flush(O + '/collision.glb'); print('столкновения:', {k: len(v) for k, v in g.items()}, 'треугольников', tot)

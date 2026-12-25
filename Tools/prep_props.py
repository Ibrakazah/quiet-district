"""Машины и деревья: каждая модель одной сеткой, по части на материал. python3 prep_props.py <godot> <SourceAssets>"""
import json, struct, sys, os, shutil, numpy as np
G, O = sys.argv[1], sys.argv[2]; A = G + '/assets/props/'; os.makedirs(O + '/props', exist_ok=True); info = {}
CT = {5120: 'i1', 5121: 'u1', 5122: '<i2', 5123: '<u2', 5125: '<u4', 5126: '<f4'}; NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}
def acc(j, bn, i):
    a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; n = NC[a['type']]; dt = np.dtype(CT[a['componentType']]); o = v.get('byteOffset', 0) + a.get('byteOffset', 0); st = v.get('byteStride', 0) or n * dt.itemsize
    r = np.array(np.ndarray((a['count'], n), dt, bn, o, (st, dt.itemsize))); return r.astype('<f4') / np.iinfo(dt).max if a.get('normalized') else r
for f in ['sedan', 'hatchback-sports', 'sedan-sports', 'tree_elm_a', 'tree_elm_b', 'tree_birch_a', 'shrub_a', 'shrub_b']:
    b = open(A + f + '.glb', 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + n]); bn = b[28 + n:]; by = {}
    for nd in j['nodes']:
        if 'mesh' not in nd or nd['name'].startswith('caliper'): continue
        assert 'rotation' not in nd and 'scale' not in nd, nd
        for p in j['meshes'][nd['mesh']]['primitives']:
            at = p['attributes']; v = acc(j, bn, at['POSITION']) + np.array(nd.get('translation', [0, 0, 0]), 'f4'); c = acc(j, bn, at['COLOR_0'])[:, :4] if 'COLOR_0' in at else np.ones((len(v), 4), 'f4')
            if c.shape[1] == 3: c = np.concatenate([c, np.ones((len(c), 1), 'f4')], 1)
            by.setdefault(p['material'], []).append((v, acc(j, bn, at['NORMAL']), acc(j, bn, at['TEXCOORD_0']), c, acc(j, bn, p['indices']).ravel()))
    views, bufs, accs, prims, slots, off = [], [], [], [], [], 0
    def push(a, tgt, ct, ty, mm=False):
        global off
        t = a.tobytes(); t += b'\0' * (-len(t) % 4); views.append({'buffer': 0, 'byteOffset': off, 'byteLength': len(t), 'target': tgt}); bufs.append(t); off += len(t); d = {'bufferView': len(views) - 1, 'componentType': ct, 'count': len(a), 'type': ty}
        if mm: d['min'] = a.min(0).tolist(); d['max'] = a.max(0).tolist()
        accs.append(d); return len(accs) - 1
    tris = 0
    def img(t): return None if t is None else f + '_' + j['images'][j['textures'][t['index']]['source']]['name'] + '.png'
    for k, (mi, ps) in enumerate(sorted(by.items())):
        o = 0; ix = []
        for p in ps: ix.append(p[4].astype('<u4') + o); o += len(p[0])
        cat = [np.concatenate([p[i] for p in ps]).astype('<f4') for i in range(4)]; ix = np.concatenate(ix); tris += len(ix) // 3
        prims.append({'attributes': {'POSITION': push(cat[0], 34962, 5126, 'VEC3', True), 'NORMAL': push(cat[1], 34962, 5126, 'VEC3'), 'TEXCOORD_0': push(cat[2], 34962, 5126, 'VEC2'), 'COLOR_0': push(cat[3], 34962, 5126, 'VEC4')}, 'indices': push(ix, 34963, 5125, 'SCALAR'), 'material': k})
        m = j['materials'][mi]; pb = m.get('pbrMetallicRoughness', {}); s = {'name': m['name'], 'color': pb.get('baseColorFactor', [1, 1, 1, 1])[:3], 'metal': pb.get('metallicFactor', 1.0), 'rough': pb.get('roughnessFactor', 1.0), 'base': img(pb.get('baseColorTexture')), 'normal': img(m.get('normalTexture'))}
        for t in ('base', 'normal'):
            if s[t]: assert os.path.exists(A + s[t]), s[t]; shutil.copy(A + s[t], O + '/props/')
        slots.append(s)
    name = 'prop_' + f.replace('-', '_'); J = json.dumps({'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'name': name, 'mesh': 0}], 'meshes': [{'name': name, 'primitives': prims}], 'materials': [{'name': s['name']} for s in slots], 'accessors': accs, 'bufferViews': views, 'buffers': [{'byteLength': off}]}).encode(); J += b' ' * (-len(J) % 4); B = b''.join(bufs)
    open(f'{O}/props/{name}.glb', 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(J) + len(B)) + struct.pack('<II', len(J), 0x4E4F534A) + J + struct.pack('<II', len(B), 0x004E4942) + B); info[name] = slots; print(name, 'частей', len(prims), 'треугольников', tris)
json.dump(info, open(O + '/props.json', 'w'), ensure_ascii=False, indent=1)
# данные карты и картинки рядом, чтобы проект не зависел от Godot
os.makedirs(O + '/tex', exist_ok=True)
for d in ('assets/tex', 'assets/height', 'map'):
    for x in os.listdir(G + '/' + d):
        if x.endswith(('.jpg', '.png')): shutil.copy(f'{G}/{d}/{x}', O + '/tex/' + ('h_' if 'height' in d else '') + x)
for x in ('instances.json', 'instances.bin', 'meta.json'): shutil.copy(G + '/map/' + x, O)

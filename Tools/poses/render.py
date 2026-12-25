"""Рисует съёмку из film.cpp: Blender -b --factory-startup --python render.py -- кадры.bin лист.jpg вид(eye|side|front|foe) столбцов"""
import bpy, sys, os, json, struct, math
import numpy as np
from mathutils import Matrix, Quaternion, Vector
A = sys.argv[sys.argv.index('--') + 1:]; src, out, view = A[0], os.path.abspath(A[1]), A[2] if len(A) > 2 else 'eye'; cols = int(A[3]) if len(A) > 3 else 4
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); SA = R + '/SourceAssets/'; N = 21
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene
T = lambda v: np.stack([v[..., 0], -v[..., 2], v[..., 1]], -1)
class Glb:
    def __init__(s, f):
        b = open(f, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; s.g = json.loads(b[20:20 + n]); s.b = b[28 + n:]
    def acc(s, i):
        a = s.g['accessors'][i]; v = s.g['bufferViews'][a['bufferView']]; n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]; t = np.dtype({5126: '<f4', 5123: '<u2', 5125: '<u4', 5121: 'u1', 5122: '<i2', 5120: 'i1'}[a['componentType']]); st = v.get('byteStride') or t.itemsize * n; o = v.get('byteOffset', 0) + a.get('byteOffset', 0)
        raw = np.frombuffer(s.b, 'u1', st * (a['count'] - 1) + t.itemsize * n, o); ix = np.arange(a['count'])[:, None] * st + np.arange(t.itemsize * n); d = raw[ix].copy().view(t).reshape(-1, n)
        return d / {5121: 255, 5123: 65535}[a['componentType']] if a.get('normalized') else d
BONES = json.load(open(R + '/Content/Data/people.json'))['bones']
def load(name):
    g = Glb(SA + name + '.glb'); nd = g.g['nodes']; vs, js, ws, fs, ms = [], [], [], [], []; at = 0
    for x in nd:
        if 'mesh' not in x or 'skin' not in x: continue
        jm = np.array([BONES.index(nd[j].get('name')) if nd[j].get('name') in BONES else 0 for j in g.g['skins'][x['skin']]['joints']])
        for p in g.g['meshes'][x['mesh']]['primitives']:
            a = p['attributes']; v = g.acc(a['POSITION']); vs.append(v); js.append(jm[g.acc(a['JOINTS_0']).astype(int)]); ws.append(g.acc(a['WEIGHTS_0']).astype(float)); f = g.acc(p['indices']).reshape(-1, 3).astype(int); fs.append(f + at); at += len(v)
            m = g.g['materials'][p['material']] if 'material' in p else {}; ms += [m.get('name', '?')] * len(f)
    return dict(v=np.concatenate(vs).astype(float), j=np.concatenate(js), w=np.concatenate(ws), f=np.concatenate(fs), m=ms)
PAL = dict(skin=(.72, .5, .4), body=(.72, .5, .4), head=(.72, .5, .4), hair=(.12, .08, .06), glove=(.5, .3, .15), shoe=(.12, .1, .1), boot=(.12, .1, .1), pants=(.2, .25, .4), jean=(.2, .25, .4), shirt=(.35, .45, .35), jacket=(.35, .35, .4))
def mat(c):
    m = bpy.data.materials.get(str(c))
    if not m: m = bpy.data.materials.new(str(c)); m.diffuse_color = (*c, 1)
    return m
def color(n):
    n = n.lower()
    for k, c in PAL.items():
        if k in n: return c
    h = sum(map(ord, n)); return (.3 + h % 7 * .06, .3 + h % 5 * .07, .3 + h % 11 * .03)
class Man:
    def __init__(s, name, own=False):
        s.d = d = load(name)
        if own: keep = [i for i, x in enumerate(d['m']) if x not in ('Eye', 'Hair', 'Face')]; d['f'] = d['f'][keep]; d['m'] = [d['m'][i] for i in keep] # как в игре: своей головы не видно
        me = bpy.data.meshes.new(name); me.from_pydata(T(d['v']).tolist(), [], d['f'].tolist()); u = sorted(set(d['m'])); [me.materials.append(mat(color(x))) for x in u]
        me.polygons.foreach_set('material_index', [u.index(x) for x in d['m']]); me.polygons.foreach_set('use_smooth', [True] * len(me.polygons)); s.o = bpy.data.objects.new(name, me); S.collection.objects.link(s.o)
    def put(s, model, bones, sc=(1, 1, 1)):
        d = s.d; h = np.concatenate([d['v'], np.ones((len(d['v']), 1))], 1); o = np.zeros((len(h), 3))
        for k in range(d['j'].shape[1]): o += (bones[d['j'][:, k]][:, :3, :] @ h[:, :, None])[:, :, 0] * d['w'][:, k:k + 1]
        o = (o * np.array(sc)) @ model[:3, :3].T + model[:3, 3]; s.o.data.vertices.foreach_set('co', T(o).ravel()); s.o.data.update()
def M(x):
    m = np.eye(4); m[:3, :3] = np.array(Quaternion((x[3], x[0], x[1], x[2])).to_matrix()); m[:3, 3] = x[4:7]; return m
bpy.ops.import_scene.gltf(filepath=SA + 'collision.glb')
for o in list(S.objects):
    if o.type == 'MESH': o.data.materials.clear(); o.data.materials.append(mat((.62, .6, .56)))
D = np.fromfile(src, '<f4').astype(float); names = open(src + '.txt').read().split(); at = 0; frames = []
def take(n):
    global at
    r = D[at:at + n]; at += n; return r
while at < len(D):
    nf, pipe, fov = take(3); cam, pp, pos = take(7), take(7), take(3); model = M(take(7)); bones = np.array([M(take(7)) for _ in range(N)]); foes = []
    for _ in range(int(nf)): h = take(4); mm = M(take(7)); foes.append((names[int(h[0])], h[1:], mm, np.array([M(take(7)) for _ in range(N)])))
    frames.append((pipe, fov, cam, pp, pos, model, bones, foes))
openM, fist = Man('player', view == 'eye'), Man('player_fist', view == 'eye'); pool = {}; rods = []
for r, h, y, side in [(.016, .74, .25, 0), (.0195, .24, 0, 0), (.026, .055, .6, 0), (.026, .09, .64, 1)]:
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=h, vertices=14); o = bpy.context.object; o.data.materials.append(mat((.75, .75, .78) if r != .0195 else (.6, .35, .15))); rods.append((o, y, side))
S.render.engine = 'BLENDER_WORKBENCH'; sh = S.display.shading; sh.light = 'STUDIO'; sh.color_type = 'MATERIAL'; sh.show_cavity = True; sh.cavity_type = 'BOTH'; sh.show_shadows = True; sh.shadow_intensity = .4; S.view_settings.view_transform = 'Standard'
S.world = bpy.data.worlds.new('w'); S.world.color = (.45, .55, .65); sh.background_type = 'WORLD'; W, H = 480, 270; S.render.resolution_x, S.render.resolution_y = W, H
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); S.collection.objects.link(cam); S.camera = cam; cam.data.clip_start = .03; cam.data.clip_end = 300; cam.rotation_mode = 'QUATERNION'
C = Matrix(((1, 0, 0), (0, 0, -1), (0, 1, 0))); rows = math.ceil(len(frames) / cols); sheet = np.zeros((rows * H, cols * W, 4), np.float32); sheet[..., 3] = 1; tmp = out + '.кадр.png'
for i, (pipe, fov, c, pp, pos, model, bones, foes) in enumerate(frames):
    a, b = (fist, openM) if pipe else (openM, fist); a.put(model, bones); a.o.hide_render = False; b.o.hide_render = True; mb = C.to_4x4() @ Matrix(M(pp).tolist())
    for o, y, side in rods: o.hide_render = not pipe; o.matrix_world = mb @ Matrix.Translation((0, y, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'Y' if side else 'X')
    for v in pool.values():
        for z in v: z.o.hide_render = True
    used = {}
    for who, sc, mm, bb in foes:
        l = pool.setdefault(who, []); u = used.get(who, 0); used[who] = u + 1
        if u >= len(l): l.append(Man(who))
        l[u].o.hide_render = False; l[u].put(mm, bb, sc)
    if view == 'eye': cam.rotation_quaternion = (C @ Quaternion((c[3], c[0], c[1], c[2])).to_matrix()).to_quaternion(); cam.location = C @ Vector(c[4:7]); cam.data.angle = 2 * math.atan(math.tan(math.radians(fov) / 2) * W / H)
    else:
        foc = Vector(foes[0][2][:3, 3] if foes and view == 'foe' else pos) + Vector((0, 1, 0)); f = Vector(model[:3, 2]); f.y = 0; f.normalize(); r = f.cross(Vector((0, 1, 0)))
        p = C @ (foc + {'side': r * 3.4 + f * .4, 'front': f * 3 + r * .9, 'foe': r * 2.6 - f * 1.8}[view] + Vector((0, .4, 0))); cam.location = p; cam.rotation_quaternion = ((C @ foc) - p).to_track_quat('-Z', 'Y'); cam.data.angle = math.radians(50)
    S.render.filepath = tmp; bpy.ops.render.render(write_still=True); im = bpy.data.images.load(tmp); px = np.array(im.pixels[:], np.float32).reshape(H, W, 4); bpy.data.images.remove(im); rr = rows - 1 - i // cols; sheet[rr * H:rr * H + H - 3, (i % cols) * W:(i % cols) * W + W - 3] = px[:H - 3, :W - 3]
im = bpy.data.images.new('s', cols * W, rows * H); im.pixels = sheet.ravel(); im.filepath_raw = out; im.file_format = 'JPEG'; im.save(); print('ЛИСТ', out, len(frames))

"""Ящики, шкафы, сумки и мелкие предметы. Blender -b --factory-startup --python Tools/make_loot.py. Координаты Godot: Y вверх, лицом к +Z."""
import bpy, bmesh, math, os, random, mathutils
D = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); rng = random.Random(4); V = mathutils.Vector; TILE = dict(wood=2, rust=2.5, cloth=2, soft=1, metal=1)
bpy.ops.wm.read_factory_settings(use_empty=True); MAT = {k: bpy.data.materials.new(k) for k in TILE}
class M:
    def __init__(s, name): s.name, s.parts = name, []
    def _add(s, bm, mat, col, rot=None, at=(0, 0, 0)):
        if rot: bmesh.ops.rotate(bm, verts=bm.verts, matrix=mathutils.Euler(rot).to_matrix())
        bmesh.ops.translate(bm, verts=bm.verts, vec=V(at)); s.parts.append((bm, mat, col))
    def box(s, mat, c, size, col=(1, 1, 1), bev=.006, rot=None, seg=2):
        bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bmesh.ops.scale(bm, verts=bm.verts, vec=V(size))
        if bev: bmesh.ops.bevel(bm, geom=list(bm.edges), offset=min(bev, min(size) * .45), segments=seg, profile=.6, affect='EDGES')
        s._add(bm, mat, col, rot, c)
    def lathe(s, mat, prof, col=(1, 1, 1), at=(0, 0, 0), rot=None, n=20): # профиль: (радиус, высота)
        bm = bmesh.new(); R = [[bm.verts.new((r * math.cos(2 * math.pi * k / n), y, -r * math.sin(2 * math.pi * k / n))) for k in range(n)] for r, y in prof]
        for a, b in zip(R, R[1:]):
            for k in range(n): bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
        bm.faces.new(R[0][::-1]); bm.faces.new(R[-1]); s._add(bm, mat, col, rot, at)
    def rod(s, mat, a, b, r, col=(1, 1, 1), n=10):
        a, b = V(a), V(b); d = b - a; q = V((0, 1, 0)).rotation_difference(d); bm = bmesh.new(); R = [[bm.verts.new((r * math.cos(2 * math.pi * k / n), y, -r * math.sin(2 * math.pi * k / n))) for k in range(n)] for y in (0, d.length)]
        for k in range(n): bm.faces.new((R[0][k], R[0][(k + 1) % n], R[1][(k + 1) % n], R[1][k]))
        bm.faces.new(R[0][::-1]); bm.faces.new(R[1]); bmesh.ops.rotate(bm, verts=bm.verts, matrix=q.to_matrix()); s._add(bm, mat, col, None, a)
    def soft(s, mat, c, size, col, sag=.0, sq=2.6, amp=.012, seed=0): # набитая ткань: скруглённая коробка со складками
        bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=4, radius=1); r = random.Random(seed); ph = [r.uniform(0, 6) for _ in range(6)]
        for v in bm.verts:
            p = v.co; k = (abs(p.x) ** sq + abs(p.y) ** sq + abs(p.z) ** sq) ** (-1 / sq); q = V((p.x * k * size[0] / 2, p.y * k * size[1] / 2, p.z * k * size[2] / 2)); f = 1 + sag * (-p.y) * .5
            w = amp * (math.sin(q.y * 38 + ph[0] + 3 * math.sin(q.x * 9 + ph[1])) + .6 * math.sin(q.x * 31 + ph[2] + q.y * 17)); n = p.normalized(); v.co = V((q.x * f, q.y, q.z * f)) + n * w
        s._add(bm, mat, col, None, c)
    def out(s):
        me = bpy.data.meshes.new(s.name); full = bmesh.new(); uvl = full.loops.layers.uv.new('UVMap'); cl = full.loops.layers.float_color.new('Color'); used = []
        for bm, mat, col in s.parts:
            if mat not in used: used.append(mat)
            bm.normal_update(); vs = {v: full.verts.new((v.co.x, -v.co.z, v.co.y)) for v in bm.verts}
            for f in bm.faces:
                g = full.faces.new([vs[v] for v in f.verts]); g.material_index = used.index(mat); g.smooth = True; n = f.normal; a = max(range(3), key=lambda i: abs(n[i])); t = TILE[mat]; low = min(1, max(.72, .86 + .14 * n.y))
                for l, o in zip(g.loops, f.loops): p = o.vert.co; l[uvl].uv = ((p.z if a == 0 else p.x) / t, (p.z if a == 1 else p.y) / t); l[cl] = (*[c * low for c in col], 1)
            bm.free()
        full.normal_update(); full.to_mesh(me); me.color_attributes.active_color = me.color_attributes['Color']
        for m in used: me.materials.append(MAT[m])
        me.set_sharp_from_angle(angle=math.radians(38)); o = bpy.data.objects.new(s.name, me); bpy.context.scene.collection.objects.link(o)
PINE, DARK, IRON = (1.0, .84, .6), (.5, .38, .26), (.42, .4, .37)
# сундук: доски, уголки, крышка на петлях сзади
W, H, Z = .92, .46, .56; b = M('chest_body')
for k in range(4): h = H / 4; [b.box('wood', (0, h * (k + .5), z), (W - .02, h - .006, .024), [c * rng.uniform(.82, 1.05) for c in PINE]) for z in (-Z / 2 + .014, Z / 2 - .014)]; [b.box('wood', (x, h * (k + .5), 0), (.024, h - .006, Z - .05), [c * rng.uniform(.82, 1.05) for c in PINE]) for x in (-W / 2 + .014, W / 2 - .014)]
b.box('wood', (0, .02, 0), (W - .05, .03, Z - .05), DARK)
for x in (-1, 1):
    for z in (-1, 1): b.box('metal', (x * (W / 2 - .012), H / 2, z * (Z / 2 - .012)), (.045, H, .045), IRON, .004)
    b.box('metal', (x * (W / 2 + .008), H * .62, 0), (.014, .03, .16), IRON, .005); b.box('wood', (x * .25, .04, 0), (.07, .08, Z - .01), DARK)
for k in range(4): b.box('cloth', (-.24 + rng.uniform(-.012, .012), .07 + k * .058, .0), (.32, .052, .36), [(.16, .2, .13), (.3, .1, .07), (.1, .13, .19), (.3, .25, .17)][k], .02, (0, rng.uniform(-.08, .08), 0), 3)
b.box('soft', (.12, .13, -.09), (.26, .2, .2), (.24, .17, .09), .006, (0, .12, 0)); b.box('soft', (.12, .232, -.09), (.05, .003, .2), (.4, .34, .22), 0, (0, .12, 0)); b.lathe('metal', [(.05, 0), (.053, .004), (.053, .13), (.05, .134)], (.22, .2, .16), (.32, .05, .02)); b.lathe('soft', [(.034, 0), (.038, .005), (.038, .15), (.013, .18), (.013, .205)], (.05, .11, .07), (.31, .05, .16)); b.box('soft', (.1, .06, .14), (.24, .05, .16), (.3, .27, .2), .008, (0, -.2, 0))
b.box('metal', (0, H - .06, Z / 2 + .008), (.1, .09, .012), (.55, .5, .4), .004); b.out()
l = M('chest_lid')     # начало координат на петле
for k in range(4): z = Z / 4; l.box('wood', (0, .035 + .02 * math.sin(math.pi * (k + .5) / 4), z * (k + .5)), (W + .01, .03, z - .005), [c * rng.uniform(.85, 1.08) for c in PINE], rot=((1.5 - k) * -.09, 0, 0))
for x in (-.32, .32): l.box('wood', (x, .012, Z / 2), (.06, .03, Z - .06), DARK); l.box('metal', (x, .064, Z / 2), (.035, .006, Z + .012), IRON, .002)
l.box('metal', (0, .005, Z + .012), (.06, .1, .012), (.55, .5, .4), .004); l.out()
# шкаф раздевалки
W, H, Z = .62, 1.74, .44; b = M('locker_body'); C = (.42, .55, .5)
for x in (-1, 1): b.box('rust', (x * (W / 2 - .008), H / 2, 0), (.016, H, Z), C, .004)
b.box('rust', (0, H / 2, -Z / 2 + .008), (W, H, .016), C, .004)
for y in (.05, H - .01): b.box('rust', (0, y, 0), (W, .02, Z), C, .004)
b.box('rust', (0, .025, Z / 2 - .03), (W - .02, .05, .02), (.3, .33, .3), .003)
for y in (.72, 1.36): b.box('rust', (0, y, -.01), (W - .03, .014, Z - .06), (.5, .55, .52), .002)
b.soft('soft', (-.1, .85, -.04), (.3, .24, .26), (.5, .42, .3), .1, 2.5, .01, 5); b.lathe('metal', [(.055, 0), (.055, .16), (.045, .18), (.03, .2)], (.6, .35, .22), (.17, .73, 0)); b.box('soft', (.0, 1.45, -.04), (.34, .16, .24), (.72, .58, .4), .008); b.box('soft', (.05, .2, -.05), (.4, .26, .28), (.66, .54, .38), .008); b.out()
l = M('locker_door'); l.box('rust', (W / 2, H / 2 + .02, .009), (W - .012, H - .08, .018), C, .005)     # петля слева
for k in range(5): l.box('metal', (W / 2, H - .3 + k * .035, .02), (.3, .01, .008), (.15, .16, .15), .002, (.5, 0, 0)); l.box('metal', (W / 2, .24 + k * .035, .02), (.3, .01, .008), (.15, .16, .15), .002, (.5, 0, 0))
l.box('metal', (W - .07, .95, .034), (.022, .14, .02), (.6, .58, .52), .006); l.box('soft', (W / 2, 1.28, .0195), (.11, .06, .003), (.9, .86, .7), 0); l.out()
# рюкзак
b = M('bag_body'); G = (.36, .4, .27); b.soft('cloth', (0, .23, 0), (.42, .46, .26), G, .16, 3.0, .006, 1); b.soft('cloth', (0, .15, .135), (.27, .2, .1), [c * 1.12 for c in G], .1, 3, .004, 2)
for x in (-1, 1): b.soft('cloth', (x * .2, .14, .02), (.09, .2, .16), [c * .92 for c in G], .1, 3, .004, 3); b.box('soft', (x * .1, .2, .185), (.03, .16, .008), (.2, .17, .12), .002)
b.lathe('soft', [(.03, 0), (.055, .008), (.055, .34), (.03, .348)], (.5, .3, .22), (-.17, .02, -.02 + .2), (0, 0, -math.pi / 2)) if 0 else None; b.out()
l = M('bag_flap'); l.soft('cloth', (0, .0, .13), (.4, .07, .3), [c * .9 for c in G], 0, 2.8, .004, 4); l.box('soft', (0, .012, .285), (.12, .03, .014), (.2, .17, .12), .003); l.rod('soft', (-.05, .035, .06), (.05, .035, .06), .011, (.2, .17, .12)); l.out()
# ящик с инструментом
W, H, Z = .5, .2, .24; b = M('tools_body'); R = (.72, .16, .1)
for z in (-1, 1): b.box('metal', (0, H / 2, z * (Z / 2 - .006)), (W, H, .012), R, .004)
for x in (-1, 1): b.box('metal', (x * (W / 2 - .006), H / 2, 0), (.012, H, Z), R, .004); b.box('metal', (x * .14, H - .03, Z / 2 + .008), (.04, .06, .014), (.7, .68, .62), .004)
b.box('metal', (0, .01, 0), (W, .02, Z), [c * .7 for c in R], .004)
for k, (x, z, a, c) in enumerate(((-.1, .03, .2, (.62, .6, .56)), (.08, -.03, -.3, (.5, .5, .48)), (.0, .06, .05, (.55, .4, .2)))): b.box('metal', (x, .15 + k * .012, z), (.3, .018, .026), c, .005, (0, a, 0))
b.lathe('soft', [(.03, 0), (.03, .03)], (.1, .1, .1), (.16, .15, .03)); b.out()
l = M('tools_lid'); l.box('metal', (0, .012, Z / 2), (W + .012, .024, Z + .01), R, .006); l.rod('soft', (-.09, .06, Z / 2), (.09, .06, Z / 2), .013, (.12, .12, .12))
for x in (-.09, .09): l.rod('metal', (x, .02, Z / 2), (x, .062, Z / 2), .007, (.6, .6, .56))
l.out()
# мелочь: ткань, железо, спирт, батарейка, порох, аптечка
m = M('item_0')
for k in range(3): m.soft('cloth', (rng.uniform(-.01, .01), .022 + k * .036, 0), (.22 - k * .008, .042, .15), [(.72, .3, .24), (.75, .7, .58), (.34, .44, .58)][k], 0, 3.4, .002, k)
m.out(); m = M('item_1'); m.box('rust', (0, .008, 0), (.24, .012, .05), (.75, .7, .62), .003, (0, .5, 0)); m.box('rust', (.02, .02, .02), (.2, .014, .035), (.65, .5, .4), .003, (0, -.4, .02)); m.rod('metal', (-.1, .02, -.05), (.1, .024, -.02), .011, (.62, .6, .56))
for x, z in ((-.05, .06), (.0, .075), (.07, .06)): m.lathe('metal', [(.014, 0), (.014, .01), (.007, .01), (.007, .035)], (.6, .56, .48), (x, .0, z), n=6)
m.out(); m = M('item_2'); m.lathe('soft', [(.036, 0), (.04, .006), (.04, .13), (.034, .15), (.014, .172), (.014, .19)], (.24, .42, .34), n=24); m.lathe('soft', [(.0405, .035), (.0412, .036), (.0412, .11), (.0405, .111)], (.9, .86, .74), n=24); m.box('soft', (0, .073, .0405), (.03, .035, .003), (.75, .12, .1), 0); m.lathe('metal', [(.017, .186), (.017, .206), (.012, .21)], (.7, .68, .6)); m.out()
m = M('item_3')
for x in (-.021, .021): m.lathe('soft', [(.0195, 0), (.02, .003), (.02, .052)], (.1, .1, .11), (x, 0, 0)); m.lathe('metal', [(.02, .052), (.02, .078), (.017, .081), (.007, .081), (.007, .087)], (.85, .56, .2), (x, 0, 0))
m.box('soft', (0, .04, 0), (.086, .012, .044), (.2, .35, .6), .003); m.out()
m = M('item_4'); m.lathe('metal', [(.05, 0), (.053, .004), (.053, .012), (.05, .016), (.05, .1), (.053, .104), (.053, .112), (.05, .116)], (.6, .5, .22), n=26); m.lathe('metal', [(.045, .114), (.047, .118), (.047, .13), (.043, .134)], (.45, .42, .36), n=26); m.box('soft', (0, .058, .051), (.05, .045, .004), (.88, .82, .66), .001); m.box('soft', (0, .058, .0535), (.026, .006, .003), (.75, .1, .06), 0, (0, 0, .8)); m.box('soft', (0, .058, .0535), (.026, .006, .003), (.75, .1, .06), 0, (0, 0, -.8)); m.out()
m = M('item_5'); m.box('soft', (0, .045, 0), (.2, .09, .14), (.92, .9, .84), .014, None, 3); m.box('soft', (0, .0915, 0), (.07, .003, .022), (.78, .08, .06), 0); m.box('soft', (0, .0917, 0), (.022, .003, .07), (.78, .08, .06), 0); m.box('soft', (0, .06, 0), (.203, .004, .143), (.6, .58, .52), .001); m.box('metal', (0, .06, .073), (.04, .02, .006), (.6, .58, .52), .002); m.rod('soft', (-.03, .105, -.055), (.03, .105, -.055), .006, (.75, .72, .66)); m.out()
m = M('item_6'); m.lathe('soft', [(.012, -.03), (.03, -.03), (.032, -.027), (.032, .027), (.03, .03), (.012, .03)], (.78, .74, .64), n=22); m.box('soft', (.03, 0, .035), (.004, .055, .07), (.74, .7, .6), .001); m.out()     # бинт
bpy.ops.export_scene.gltf(filepath=D + '/SourceAssets/loot.glb', export_format='GLB', export_yup=True, export_animations=False, export_vertex_color='ACTIVE', export_materials='EXPORT', export_normals=True)
import json, struct # Blender кладёт в COLOR_0 белую заглушку, а краску в COLOR_1
p = D + '/SourceAssets/loot.glb'; b = open(p, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + n])
for q in (q for m in j['meshes'] for q in m['primitives']):
    if 'COLOR_1' in q['attributes']: q['attributes']['COLOR_0'] = q['attributes'].pop('COLOR_1')
t = json.dumps(j).encode(); t += b' ' * (-len(t) % 4); r = b[20 + n:]; open(p, 'wb').write(struct.pack('<4sII', b'glTF', 2, 20 + len(t) + len(r)) + struct.pack('<I4s', len(t), b'JSON') + t + r)
print('LOOT', [(o.name, len(o.data.polygons)) for o in bpy.data.objects])

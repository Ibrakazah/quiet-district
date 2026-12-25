import sys, os, json, time, math, array, random; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal; from qd import *; from worldtime import look
t0 = time.time(); reg.scan_paths_synchronous(['/Game'], True); HOUR, STORM = 15.5, 0.0; MAP = '/Game/Maps/City'
def P(v): return unreal.Vector(v[0] * 100, v[2] * 100, v[1] * 100)
def XF(p, q, s):
    l = math.sqrt(sum(x * x for x in q)); q = [x / l for x in q]; t = unreal.Transform(); t.translation = P(p); t.rotation = unreal.Quat(-q[0], -q[2], -q[1], q[3]); t.scale3d = unreal.Vector(s[0], s[2], s[1]); return t
def qm(a, b): ax, ay, az, aw = a; bx, by, bz, bw = b; return [aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx, aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz]
def ax(i, t): q = [0, 0, 0, math.cos(t / 2)]; q[i] = math.sin(t / 2); return q
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem); lib = unreal.SubobjectDataBlueprintFunctionLibrary
assert not eal.does_asset_exist(MAP), 'сначала убрать старый Content/Maps/City.umap'
assert les.new_level(MAP); NOC = unreal.CollisionEnabled.NO_COLLISION
def put(obj, label, folder, t=None):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0)); a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE); a.static_mesh_component.set_static_mesh(obj); a.set_actor_label(label); a.set_folder_path(folder)
    if t: a.set_actor_transform(t, False, True)
    return a
def cls(c, label, loc=(0, 0, 0), rot=(0, 0, 0)): a = eas.spawn_actor_from_class(c, unreal.Vector(*loc), unreal.Rotator(roll=rot[2], pitch=rot[0], yaw=rot[1])); a.set_actor_label(label); a.set_folder_path('Свет' if c != unreal.PlayerStart else 'Игра'); return a
def tune(c, far=0, shadow=True, gi=True):
    c.set_editor_property('use_default_collision', False) if isinstance(c, unreal.StaticMeshComponent) else None; c.set_collision_profile_name('NoCollision'); c.set_collision_enabled(NOC); c.set_editor_property('cast_shadow', shadow); c.set_editor_property('can_ever_affect_navigation', False)
    if far: c.set_editor_property('ld_max_draw_distance', far)
    if not gi: c.set_editor_property('affect_distance_field_lighting', False); c.set_editor_property('affect_dynamic_indirect_lighting', False)
n = 0
for a in eal.list_assets('/Game/City/Mesh', True):
    nm = a.split('.')[-1]
    if not nm.startswith('city_'): continue
    k, cell = nm.split('_')[1], int(nm.split('_')[2]); x = put(eal.load_asset(a), nm, 'Город'); x.static_mesh_component.set_mobility(unreal.ComponentMobility.STATIC)
    tune(x.static_mesh_component, 4800 if cell >= 10000 else 6200 if cell >= 5000 else 0, cell < 5000 and k not in ('foliage', 'water', 'asphalt', 'paving', 'windows'), cell < 5000); n += 1
log('кусков города', n)
# столкновения: невидимые сетки, вид поверхности в метке
for a in eal.list_assets('/Game/City/Col', True):
    nm = a.split('.')[-1]
    if not nm.startswith('COL_'): continue
    sm = eal.load_asset(a); bs = sm.get_editor_property('body_setup'); bs.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); eal.save_loaded_asset(sm)
    x = put(sm, nm, 'Столкновения'); x.tags = ['surf_' + nm[4:]]; c = x.static_mesh_component; c.set_mobility(unreal.ComponentMobility.STATIC); c.set_editor_property('use_default_collision', False); c.set_collision_profile_name('BlockAll'); c.set_editor_property('cast_shadow', False); x.set_actor_hidden_in_game(True); c.set_visibility(False)
    c.set_editor_property('affect_distance_field_lighting', False); c.set_editor_property('affect_dynamic_indirect_lighting', False)
# россыпи: трава, плющ, листья, обломки
info = json.load(open(SRC + '/instances.json')); raw = array.array('f'); raw.frombytes(open(SRC + '/instances.bin', 'rb').read()); cells = {}
for g in info:
    k = g['node'].split('_')[1]
    for i in range(int(g['count'])): o = int(g['offset']) + i * 10; r = raw[o:o + 10]; cells.setdefault((k, math.floor(r[0] / 28), math.floor(r[2] / 28)), []).append(r)
for l in json.load(open(SRC + '/loose.json')): cells.setdefault((l['mesh'].replace('proto_', ''), 99, 99), []).append(list(l['t']) + list(l['r']) + list(l['s']))
RULE = dict(grass=(6300, 7500, False), ivy=(12000, 13000, False), chunk=(4500, 5500, False), leaves=(0, 0, True)); tot = 0
def scatter(name, mesh, mats, xs, near, far, shadow, folder, hier=True):
    c = [sum(getattr(t.translation, q) for t in xs) / len(xs) for q in 'xyz']; a = eas.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0)); a.set_actor_label(name); a.set_folder_path(folder)
    h = sds.k2_gather_subobject_data_for_instance(a); pr = unreal.AddNewSubobjectParams(); pr.set_editor_property('parent_handle', h[0]); pr.set_editor_property('new_class', unreal.HierarchicalInstancedStaticMeshComponent if hier else unreal.InstancedStaticMeshComponent)
    nh, why = sds.add_new_subobject(pr); cm = lib.get_object(lib.get_data(nh)); cm.set_static_mesh(mesh); cm.set_mobility(unreal.ComponentMobility.STATIC)
    for i, m in enumerate(mats): cm.set_material(i, m)
    cm.add_instances(xs, False, True, False); tune(cm, 0, shadow, False)
    if far: cm.set_cull_distances(near, far)
    return cm.get_instance_count()
for (k, cx, cz), rs in sorted(cells.items()):
    near, far, sh = RULE[k]; tot += scatter(f'{k}_{cx}_{cz}', eal.load_asset('/Game/City/Mesh/proto_' + k), [eal.load_asset('/Game/Mat/MI_' + ('concrete' if k == 'chunk' else k))], [XF(r[:3], r[3:7], r[7:10]) for r in rs], near, far, sh, 'Россыпи', k != 'chunk')
log('россыпей', len(cells), 'штук', tot, 'из', sum(int(g['count']) for g in info) + 1)
meta = json.load(open(SRC + '/meta.json')); rng = random.Random(11); ci = 0; veg = {}
for q in meta['props']:
    p = q['p']
    if q['k'] == 'car':
        f = ['sedan', 'hatchback_sports', 'sedan_sports'][ci % 3]; rot = qm(qm(ax(1, q['yaw'] + math.pi / 2), ax(0, rng.uniform(-.012, .012))), ax(2, rng.uniform(-.03, .03)))
        sm = eal.load_asset('/Game/Props/prop_' + f); x = put(sm, f'машина_{ci}', 'Машины', XF([p[0], p[1] - .05, p[2]], rot, (.88, .98, .89))); c = x.static_mesh_component; tune(c, 15000)
        for i, s in enumerate(sm.static_materials):
            if str(s.get_editor_property('material_slot_name')) == 'paint': c.set_material(i, eal.load_asset(f'/Game/Mat/MI_car_{ci}'))
        ci += 1; continue
    h = q['h']
    if q['k'] == 'tree': i = rng.randrange(5); f = ['tree_elm_a', 'tree_elm_b', 'tree_elm_a', 'tree_birch_a', 'tree_elm_b'][i]; s = h / [10.3, 9., 10.3, 11.5, 9.][i]
    else: f = rng.choice(['shrub_a', 'shrub_b']); s = h * .78
    veg.setdefault(f, []).append(XF(p, ax(1, rng.random() * math.tau), (s, s * rng.uniform(.9, 1.1), s)))
for f, xs in veg.items(): log(f, scatter(f, eal.load_asset('/Game/Props/prop_' + f), [], xs, 0 if 'tree' in f else 8000, 40000 if 'tree' in f else 9000, True, 'Деревья'))
log('машин', ci)
# наклейки на стенах: места нашёл place_decals.py, ось X смотрит в стену, Y вниз, Z вправо
D3 = lambda v: unreal.Vector(v[0], v[2], v[1])
for i, q in enumerate(json.load(open(SRC + '/decals.json'))):
    d = D3([-x for x in q['n']]); r = unreal.MathLibrary.make_rot_from_xy(d, unreal.Vector(0, 0, -1)); a = eas.spawn_actor_from_class(unreal.DecalActor, P(q['p']), r); a.set_actor_label(f"наклейка_{q['k']}_{i}"); a.set_folder_path('Наклейки')
    a.add_actor_local_rotation(unreal.Rotator(roll=math.degrees(q['a'])), False, True); c = a.decal; c.set_editor_property('decal_size', unreal.Vector(10, q['h'] * 50, q['w'] * 50)); c.set_decal_material(eal.load_asset('/Game/Mat/MI_decal_' + q['k'])); c.set_editor_property('fade_screen_size', .012); c.set_editor_property('sort_order', dict(leak=0, posters=1, notice=2, graffiti=3, blood=4)[q['k']])
log('наклеек', i + 1)
# свет и небо
L = look(HOUR, STORM); MV = unreal.ComponentMobility.MOVABLE
def light(name, d, yaw, pitch, idx, shadow=True):
    a = cls(unreal.DirectionalLight, name, (0, 0, 5000), (pitch, yaw, 0)); c = a.light_component; c.set_mobility(MV); c.set_intensity(d['lux']); c.set_light_color(unreal.LinearColor(*d['color']), True); c.set_editor_property('light_source_angle', .6); c.set_editor_property('cast_shadows', shadow)
    c.set_editor_property('atmosphere_sun_light', False); c.set_editor_property('volumetric_scattering_intensity', .75); c.set_editor_property('forward_shading_priority', idx); return a
light('Солнце', L['sun'], L['sun']['yaw'], L['sun']['pitch'], 1).tags = ['sun']; light('Луна', L['moon'], 50, -48, 0).tags = ['moon']
s = cls(unreal.SkyLight, 'Свет неба'); c = s.light_component; c.set_mobility(MV); c.set_editor_property('real_time_capture', True); c.set_editor_property('lower_hemisphere_is_black', False); c.set_intensity(1.45); s.tags = ['skylight']
d = put(eal.load_asset('/Engine/BasicShapes/Sphere'), 'Небо', 'Свет'); d.set_actor_scale3d(unreal.Vector(800, 800, 800)); c = d.static_mesh_component; c.set_mobility(MV); c.set_material(0, eal.load_asset('/Game/Mat/M_Sky')); tune(c, 0, False, False); d.tags = ['sky']
f = cls(unreal.ExponentialHeightFog, 'Туман'); c = f.component; c.set_editor_property('fog_density', 14.4 * L['fog']['density']); c.set_editor_property('fog_height_falloff', .001); c.set_editor_property('fog_inscattering_luminance', unreal.LinearColor(*L['fog']['color'])); c.set_editor_property('enable_volumetric_fog', True); c.set_editor_property('volumetric_fog_distance', 9000.); f.tags = ['fog']
v = cls(unreal.PostProcessVolume, 'Картинка'); v.set_editor_property('unbound', True); st = v.get_editor_property('settings')
def post(**kv):
    for k, x in kv.items(): st.set_editor_property('override_' + k, True); st.set_editor_property(k, x)
post(auto_exposure_method=unreal.AutoExposureMethod.AEM_MANUAL, auto_exposure_apply_physical_camera_exposure=False, auto_exposure_bias=math.log2(L['exposure']), bloom_intensity=.35, bloom_threshold=1.1, color_contrast=unreal.Vector4(1.08, 1.08, 1.08, 1), color_saturation=unreal.Vector4(1.08, 1.08, 1.08, 1), motion_blur_amount=.15, vignette_intensity=.25, ambient_occlusion_intensity=.6)
v.set_editor_property('settings', st); v.tags = ['post']
sp = meta['spawn']; cls(unreal.PlayerStart, 'Старт', (sp['position'][0] * 100, sp['position'][2] * 100, sp['position'][1] * 100 + 100), (0, -90 - math.degrees(sp['yaw']), 0))
assert les.save_current_level(); eal.save_directory('/Game', only_if_is_dirty=True, recursive=True); log('уровень', len(eas.get_all_level_actors()), 'предметов за', round(time.time() - t0, 1))

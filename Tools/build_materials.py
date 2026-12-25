import sys, os, json, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal; from qd import *; from matdefs import *; from worldtime import look
P = unreal.MaterialProperty; O = unreal.CustomMaterialOutputType; FL = {1: O.CMOT_FLOAT1, 2: O.CMOT_FLOAT2, 3: O.CMOT_FLOAT3}; t0 = time.time(); errs = 0
def fresh(name, cls, fac, d='/Game/Mat'):
    p = d + '/' + name
    if eal.does_asset_exist(p): return eal.load_asset(p), False
    return at.create_asset(name, d, cls, fac), True
def recompile(m):
    try: return mel.recompile_material(m)
    except RuntimeError as e: return '(без компиляции: нет видеокарты)' if 'no renderer' in str(e) else str(e)[:300]
def T_(n): return eal.load_asset('/Game/Tex/' + n)
mpc, _ = fresh('MPC_World', unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew()); vals = look(15.5, 0.0); have = {str(p.get_editor_property('parameter_name')): p for p in mpc.get_editor_property('vector_parameters')}; arr = []
for k, v in vals['mpc'].items(): p = have.get(k) or unreal.CollectionVectorParameter(); p.set_editor_property('parameter_name', k); p.set_editor_property('default_value', unreal.LinearColor(*v)); arr.append(p)
mpc.set_editor_property('vector_parameters', arr); eal.save_loaded_asset(mpc)
white = T_('Props/white')
def build(name, d):
    global errs
    m, new = fresh(name, unreal.Material, unreal.MaterialFactoryNew())
    if not new: mel.delete_all_material_expressions(m)
    m.set_editor_property('tangent_space_normal', False); y = [0]
    def E(cls, x=-900): y[0] += 90; return mel.create_material_expression(m, cls, x, y[0])
    cache = {}
    def src(n, k):
        if n in cache: return cache[n]
        if k == T: e = E(unreal.MaterialExpressionTextureObjectParameter); e.set_editor_property('parameter_name', n); t = T_(DEF_TEX.get(n, 'noise')); e.set_editor_property('texture', t); e.set_editor_property('sampler_type', SAMP[n]); r = (e, '')
        elif k == 'texsample': e = E(unreal.MaterialExpressionTextureSampleParameter2D); e.set_editor_property('parameter_name', n); e.set_editor_property('texture', white); r = (e, 'RGB')
        elif k == S: e = E(unreal.MaterialExpressionScalarParameter); e.set_editor_property('parameter_name', n); r = (e, '')
        elif k == V: e = E(unreal.MaterialExpressionVectorParameter); e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', unreal.LinearColor(1, 1, 1, 1)); r = (e, '')
        elif k == 'mpc': e = E(unreal.MaterialExpressionCollectionParameter); e.set_editor_property('collection', mpc); e.set_editor_property('parameter_name', n); r = (e, '')
        elif k == 'time': r = (E(unreal.MaterialExpressionTime), '')
        elif k == 'uv': r = (E(unreal.MaterialExpressionTextureCoordinate), '')
        elif k == 'vcol': r = (E(unreal.MaterialExpressionVertexColor), '')
        elif k == 'skinpos': # точка тела до скелета есть только у вершин, до пикселей её доносит интерполятор
            p = E(unreal.MaterialExpressionPreSkinnedPosition, -1200); e = E(unreal.MaterialExpressionVertexInterpolator); mel.connect_material_expressions(p, '', e, ''); r = (e, '')
        elif k == 'origin':
            c = E(unreal.MaterialExpressionConstant3Vector, -1200); e = E(unreal.MaterialExpressionTransformPosition); e.set_editor_property('transform_source_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE); e.set_editor_property('transform_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD); mel.connect_material_expressions(c, '', e, ''); r = (e, '')
        cache[n] = r; return r
    def custom(code, ins, outs, pre):
        global errs
        c = E(unreal.MaterialExpressionCustom, -300); a = []
        for n, k in ins: i = unreal.CustomInput(); i.set_editor_property('input_name', n); a.append(i)
        c.set_editor_property('inputs', a); c.set_editor_property('preamble', pre); c.set_editor_property('code', code); c.set_editor_property('output_type', O.CMOT_FLOAT3); ex = []
        for n, k in outs: o = unreal.CustomOutput(); o.set_editor_property('output_name', n); o.set_editor_property('output_type', FL[k]); ex.append(o)
        c.set_editor_property('additional_outputs', ex)
        for n, k in ins:
            e, o = src(n, k)
            if not mel.connect_material_expressions(e, o, c, n): errs += 1; log(name, 'не соединился вход', n)
        return c
    c = custom(body(name), d['ins'], d['outs'], read('pre')); outs = dict(d['outs'])
    def out(node, o, prop):
        global errs
        if not mel.connect_material_property(node, o, prop): errs += 1; log(name, 'не соединился выход', o, prop)
    def const(v, prop): e = E(unreal.MaterialExpressionConstant, -300); e.set_editor_property('r', v); out(e, '', prop)
    if d.get('sky'):
        m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True); m.set_editor_property('is_sky', True); out(c, '', P.MP_EMISSIVE_COLOR)
    else:
        if d.get('foliage'): m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('two_sided', True); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE); m.set_editor_property('opacity_mask_clip_value', 0.45)
        if d.get('water'): m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        out(c, 'return', P.MP_BASE_COLOR)
        for n, pr in dict(Rough=P.MP_ROUGHNESS, Metal=P.MP_METALLIC, Normal=P.MP_NORMAL, AO=P.MP_AMBIENT_OCCLUSION, Emit=P.MP_EMISSIVE_COLOR, Spec=P.MP_SPECULAR, Mask=P.MP_OPACITY_MASK, Sub=P.MP_SUBSURFACE_COLOR, Alpha=P.MP_OPACITY).items():
            if n in outs: out(c, n, pr)
        if 'spec' in d: const(d['spec'], P.MP_SPECULAR)
        if 'rough' in d: const(d['rough'], P.MP_ROUGHNESS)
        if 'wpo' in d: out(custom(read('sway'), d['wpo'], [], ''), '', P.MP_WORLD_POSITION_OFFSET)
    for u in [unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH if d.get('skinned') else unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES] + ([unreal.MaterialUsage.MATUSAGE_NANITE] if d.get('nanite') else []): mel.set_base_material_usage(m, u)
    mel.layout_material_expressions(m); r = recompile(m); eal.save_loaded_asset(m); log(name, 'узлов', mel.get_num_material_expressions(m), r if r else ''); return m
X = unreal.MaterialSamplerType; SAMP = dict(albedo_tex=X.SAMPLERTYPE_COLOR, normal_tex=X.SAMPLERTYPE_NORMAL, rough_tex=X.SAMPLERTYPE_MASKS, gen_height=X.SAMPLERTYPE_LINEAR_GRAYSCALE, det_albedo=X.SAMPLERTYPE_COLOR, det_normal=X.SAMPLERTYPE_NORMAL, det_arm=X.SAMPLERTYPE_MASKS, det_height=X.SAMPLERTYPE_LINEAR_GRAYSCALE, noise_tex=X.SAMPLERTYPE_LINEAR_GRAYSCALE, coat_tex=X.SAMPLERTYPE_COLOR, steel_tex=X.SAMPLERTYPE_COLOR, cloth_tex=X.SAMPLERTYPE_COLOR, hide_tex=X.SAMPLERTYPE_COLOR)
DEF_TEX = dict(albedo_tex='city_concrete_base', normal_tex='city_concrete_nrm', rough_tex='city_concrete_orm', gen_height='h_gen_concrete', det_albedo='red_brick_diff_2k', det_normal='red_brick_nor_gl_2k', det_arm='red_brick_arm_2k', det_height='h_red_brick', coat_tex='hf_carpaint_diff_2k', steel_tex='hf_pipe_diff_2k', cloth_tex='hf_fabric_diff_2k', hide_tex='hf_leather_diff_2k')
ONLY = os.environ.get('QD_ONLY', ''); M = {n: build(n, d) if not ONLY or n in ONLY.split(',') else eal.load_asset('/Game/Mat/' + n) for n, d in MATS.items()}
def inst(name, parent, sc={}, vec={}, tex={}):
    global errs
    mi, _ = fresh(name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); mel.set_material_instance_parent(mi, M[parent])
    for k, v in sc.items(): mel.set_material_instance_scalar_parameter_value(mi, k, float(v))
    for k, v in vec.items(): mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*(list(v) + [1, 1])[:4]))
    for k, v in tex.items():
        t = T_(v)
        if t is None: errs += 1; log(name, 'нет картинки', v)
        mel.set_material_instance_texture_parameter_value(mi, k, t)
    mel.update_material_instance(mi); eal.save_loaded_asset(mi); return mi
def pt(x): return 'Props/' + os.path.splitext(x)[0].replace('-', '_')
def lin(c): return c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4
def people():
    """Герой и люди: живые MI_<человек>_<слот>, заражённые MI_z_<вид>_<человек>_<слот>."""
    KIND = dict(walker=((.72, .66, .58), .3), runner=((1.05, .2, .14), 1), brute=((.75, .62, .38), .3), screamer=((1.5, 1.48, 1.4), .3), hunter=((.32, .31, .3), 1), spitter=((.62, .7, .34), .45)); EYES = dict(spitter=((.5, 1, .1), 2.5), hunter=((1, .45, .08), 5), runner=((.9, .2, .08), 2)); n = 0
    WEAR = {'Pants': (.95, .88, .76), 'Shoes': (.42, .33, .25), 'Jacket': (.2, .185, .12)}; sq = lambda c: [lin(min(x, 1)) * max(x, 1) for x in c]
    for who in ['player', 'civ_male_a', 'civ_male_b', 'civ_female_a', 'civ_female_b', 'police']:
        mesh = eal.load_asset(f'/Game/People/{who}/{who}'); slots = [str(m.get_editor_property('material_slot_name')) for m in mesh.materials]; ms = list(mesh.materials)
        for i, s in enumerate(slots):
            eye = s.startswith('Eye'); tx = {'base': f'People/{who}_{s}_albedo', 'normal_tex': f'People/{who}_{s}_normal'} if not eye else {'base': next('People/' + a.split('.')[-1] for a in eal.list_assets('/Game/Tex/People') if a.split('/')[-1].startswith(who + '_eye_')), 'normal_tex': 'Props/flat'}
            k = 3 if eye else 2 if s == 'Face' else 1 if s == 'Skin' else 0; seed = (sum(map(ord, who + s)) * 37 % 97) / 97
            ms[i].set_editor_property('material_interface', inst(f'MI_{who}_{s}', 'M_Person', dict(kind=k, dead=0, seed=seed, glove=who == 'player' and s == 'Skin'), {'paint': sq(WEAR.get(s, (1, 1, 1))) if who == 'player' else (1, 1, 1), 'glow': (0, 0, 0)}, tx)); n += 1
            if who == 'player': continue
            for z, (tint, rage) in KIND.items(): g = EYES.get(z, ((.7, .72, .6), .12)); inst(f'MI_z_{z}_{who}_{s}', 'M_Person', dict(kind=k, dead=1, seed=seed, gore=.15, rage=rage, power=g[1], acid=z == 'spitter'), {'paint': (1, 1, 1) if k else sq(tint), 'glow': sq(g[0])}, tx); n += 1
        mesh.set_editor_property('materials', ms); eal.save_loaded_asset(mesh)
    inst('MI_loot_soft', 'M_Plain', dict(metal=0, rough=.72, vcol=1, grime=1)); inst('MI_loot_metal', 'M_Plain', dict(metal=.75, rough=.42, vcol=1, grime=1)); log('материалов для людей', n)
cnt = 0
def city():
    global errs, cnt
    for n, d in DETAIL.items():
        b = 'concrete' if n in ('plaster', 'tile', 'tilez') else n; sc = dict(zip(DKEYS, d[1:10])); sc.update(thin=.42 if n == 'cloth' else 0, peel=n == 'plaster', salt=n == 'brick', stain=.45 if n == 'cloth' else 1)
        inst('MI_' + n, 'M_Weathered', sc, {'tile': d[10]}, dict(albedo_tex=f'city_{b}_base', normal_tex=f'city_{b}_nrm', rough_tex=f'city_{b}_orm', gen_height='h_gen_' + b, det_albedo=d[0] + '_diff_2k', det_normal=d[0] + '_nor_gl_2k', det_arm=d[0] + '_arm_2k', det_height='h_' + d[0]))
    inst('MI_windows', 'M_Window', tex=dict(albedo_tex='city_windows_base', normal_tex='city_windows_nrm', rough_tex='city_windows_orm')); inst('MI_water', 'M_Water')
    for n, sw, gr in [('foliage', .05, 0), ('grass', .09, 1), ('ivy', .02, 0), ('leaves', .07, 0)]: inst('MI_' + n, 'M_Foliage', dict(sway=sw, ground=gr), tex=dict(albedo_tex='city_foliage_base'))
    info = json.load(open(SRC + '/props.json')); meta = json.load(open(SRC + '/meta.json'))
    for n, sl in info.items():
        mesh = eal.load_asset('/Game/Props/' + n); car = 'tree' not in n and 'shrub' not in n
        for i, s in enumerate(sl):
            k = s['name']; nm = f'MI_{n[5:]}_{k}'; tx = {'base': pt(s['base'])} if s['base'] else {'base': 'Props/white'}
            if k.startswith('leaves'): mi = inst(nm, 'M_Foliage', dict(sway=.045 if 'tree' in n else .02, ground=0), tex=dict(albedo_tex=pt(s['base'])))
            elif not car or k.startswith('glass') or k == 'frit':
                if s['normal']: tx['normal_tex'] = pt(s['normal'])
                else: tx['normal_tex'] = 'Props/flat'
                g = car; mi = inst(nm, 'M_Plain', dict(metal=0, rough=.14 if g else s['rough'], vcol=0 if g else 1, grime=.4 if g else 0), {'paint': (.018, .022, .022) if g else s['color']}, tx)
            else: mi = inst(nm, 'M_Wreck', dict(rust=1 if k == 'paint' else 0 if k in ('rubber', 'interior', 'interior_hard', 'trim', 'well') else .8, metal=.25 if k == 'paint' else s['metal'], rough=.5 if k == 'paint' else max(.45, s['rough'])), {'paint': s['color']}, tx)
            mesh.set_material(i, mi)
        eal.save_loaded_asset(mesh)
    cars = [p for p in meta['props'] if p['k'] == 'car']
    for i, p in enumerate(cars): f = ['sedan', 'hatchback_sports', 'sedan_sports'][i % 3]; c = [lin(x) * .85 + g * .15 for x, g in zip(p['color'], (.5, .5, .48))]; inst(f'MI_car_{i}', 'M_Wreck', dict(rust=1, metal=.25, rough=.5), {'paint': c}, {'base': pt([s for s in info['prop_' + f] if s['name'] == 'paint'][0]['base'])})
    # город: материал по имени сетки
    cnt = 0
    for a in eal.list_assets('/Game/City/Mesh', True):
        n = a.split('.')[-1]; k = n.split('_')[1]; k = 'concrete' if k == 'chunk' else k; mi = eal.load_asset('/Game/Mat/MI_' + k); mesh = eal.load_asset(a)
        if mi is None: errs += 1; log('нет материала для', n); continue
        mesh.set_material(0, mi); ns = mesh.get_editor_property('nanite_settings'); ns.set_editor_property('enabled', k not in ('water', 'foliage', 'grass', 'ivy', 'leaves')); mesh.set_editor_property('nanite_settings', ns); eal.save_loaded_asset(mesh); cnt += 1
    for n in info:
        if 'tree' in n or 'shrub' in n: continue
        mesh = eal.load_asset('/Game/Props/' + n); ns = mesh.get_editor_property('nanite_settings'); ns.set_editor_property('enabled', True); mesh.set_editor_property('nanite_settings', ns); eal.save_loaded_asset(mesh)
people()
if not ONLY: city()
log('сеток с материалом', cnt, 'ошибок', errs, 'за', round(time.time() - t0, 1)); assert errs == 0

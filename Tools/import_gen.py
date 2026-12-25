"""Картинки от make_gen.py: поверхности hf_* в /Game/Tex, наклейки в /Game/Tex/Decal, материал наклеек M_Decal и по одному варианту на картинку."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal; from qd import *
s = open(os.path.dirname(os.path.abspath(__file__)) + '/import_textures.py').read(); exec(s[:s.index('go(SRC')])
def back(n): # исходник картинки из готового ассета
    t = unreal.AssetExportTask(); t.object = eal.load_asset('/Game/Tex/' + n); t.filename = f'{SRC}/tex/{n}.png'; t.exporter = unreal.TextureExporterPNG(); t.automated = True; t.prompt = False; t.replace_identical = True; log('вернул исходник', n, unreal.Exporter.run_asset_export_task(t))
if os.environ.get('QD_BACK'): back(os.environ['QD_BACK'])
go(SRC + '/tex', '/Game/Tex'); go(SRC + '/decals', '/Game/Tex/Decal')
P = unreal.MaterialProperty; p = '/Game/Mat/M_Decal'; m = eal.load_asset(p) if eal.does_asset_exist(p) else at.create_asset('M_Decal', '/Game/Mat', unreal.Material, unreal.MaterialFactoryNew()); mel.delete_all_material_expressions(m)
m.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
def E(c, y): return mel.create_material_expression(m, c, -500, y)
t = E(unreal.MaterialExpressionTextureSampleParameter2D, 0); t.set_editor_property('parameter_name', 'pic'); t.set_editor_property('texture', eal.load_asset('/Game/Tex/Decal/notice')); r = E(unreal.MaterialExpressionScalarParameter, 300); r.set_editor_property('parameter_name', 'rough'); r.set_editor_property('default_value', .92); k = E(unreal.MaterialExpressionScalarParameter, 420); k.set_editor_property('parameter_name', 'fade'); k.set_editor_property('default_value', .95)
x = E(unreal.MaterialExpressionMultiply, 520); ok = [mel.connect_material_expressions(t, 'A', x, 'A'), mel.connect_material_expressions(k, '', x, 'B'), mel.connect_material_property(t, 'RGB', P.MP_BASE_COLOR), mel.connect_material_property(x, '', P.MP_OPACITY), mel.connect_material_property(r, '', P.MP_ROUGHNESS)]; assert all(ok), ok
try: mel.recompile_material(m)
except RuntimeError as e: log(str(e)[:80])
eal.save_loaded_asset(m)
for n, rough, fade in (('notice', .9, .96), ('graffiti', .8, .86), ('posters', .92, .95), ('leak', .95, .85), ('blood', .55, .92)):
    q = '/Game/Mat/MI_decal_' + n; mi = eal.load_asset(q) if eal.does_asset_exist(q) else at.create_asset('MI_decal_' + n, '/Game/Mat', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); mel.set_material_instance_parent(mi, m); mel.set_material_instance_texture_parameter_value(mi, 'pic', eal.load_asset('/Game/Tex/Decal/' + n)); mel.set_material_instance_scalar_parameter_value(mi, 'rough', rough); mel.set_material_instance_scalar_parameter_value(mi, 'fade', fade); mel.update_material_instance(mi); eal.save_loaded_asset(mi)
eal.save_directory('/Game', only_if_is_dirty=True, recursive=True); log('наклейки готовы')

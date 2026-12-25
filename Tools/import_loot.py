"""Ящики и мелочь: сетки из SourceAssets/loot.glb, материалы по имени слота."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal; from qd import *
reg.scan_paths_synchronous(['/Game'], True); pipe = pipeline('P_Loot'); imp(SRC + '/loot.glb', '/Game/Loot', pipe); n = bad = 0
def plain(name, metal, rough):
    p = '/Game/Mat/' + name; mi = eal.load_asset(p) if eal.does_asset_exist(p) else at.create_asset(name, '/Game/Mat', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); mel.set_material_instance_parent(mi, eal.load_asset('/Game/Mat/M_Plain'))
    for k, v in dict(metal=metal, rough=rough, vcol=1, grime=1).items(): mel.set_material_instance_scalar_parameter_value(mi, k, v)
    mel.set_material_instance_vector_parameter_value(mi, 'paint', unreal.LinearColor(1, 1, 1, 1))
    for k, v in dict(base='white', normal_tex='flat').items(): mel.set_material_instance_texture_parameter_value(mi, k, eal.load_asset('/Game/Tex/Props/' + v))
    mel.update_material_instance(mi); eal.save_loaded_asset(mi); return mi
MI = dict(soft=plain('MI_loot_soft', 0, .72), metal=plain('MI_loot_metal', .75, .42)); MI.update({k: eal.load_asset('/Game/Mat/MI_' + k) for k in ('wood', 'rust', 'cloth')})
for k in ('wood', 'rust'): # у крышек и дверец грязь не считается от земли, иначе она едет по ним при открывании
    p = '/Game/Mat/MI_loot_' + k; mi = eal.load_asset(p) if eal.does_asset_exist(p) else at.create_asset('MI_loot_' + k, '/Game/Mat', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, MI[k]); mel.set_material_instance_scalar_parameter_value(mi, 'stain', .992); mel.update_material_instance(mi); eal.save_loaded_asset(mi); MI[k] = mi
for a in eal.list_assets('/Game/Loot', True):
    m = eal.load_asset(a)
    if not isinstance(m, unreal.StaticMesh): continue
    n += 1; b = m.get_bounding_box(); log(m.get_name(), [round(x) for x in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)])
    for i, s in enumerate(m.static_materials):
        mi = MI.get(str(s.get_editor_property('material_slot_name')).split('_')[0]); bad += mi is None
        if mi: m.set_material(i, mi)
    eal.save_loaded_asset(m)
eal.save_directory('/Game/Loot'); log('предметов', n, 'без материала', bad)

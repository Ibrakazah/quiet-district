import sys, os, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal; from qd import *
t = time.time(); names = ['player', 'player_fist', 'civ_male_a', 'civ_male_b', 'civ_female_a', 'civ_female_b', 'police']
pipe = pipeline('P_People', mp=dict(import_static_meshes=False, import_skeletal_meshes=True, combine_skeletal_meshes=(False), create_physics_asset=False), an=dict(import_animations=False), mat=dict(import_materials=False))
for n in names:
    d = f'/Game/People/{n}'
    if eal.does_directory_exist(d): eal.delete_directory(d)
    log(n, imp(f'{SRC}/{n}.glb', d, pipe), round(time.time() - t, 1))
    for a in eal.list_assets(d, True):
        o = eal.load_asset(a); s = type(o).__name__
        if s == 'SkeletalMesh': b = o.get_bounds(); log('  ', o.get_name(), 'материалы', [str(m.get_editor_property('material_slot_name')) for m in o.materials], 'центр', b.origin, 'размер', b.box_extent)
        else: log('  ', o.get_name(), s)
eal.save_directory('/Game/People', only_if_is_dirty=True, recursive=True); log('готово', round(time.time() - t, 1))

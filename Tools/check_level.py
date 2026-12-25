"""Открывает сохранённый уровень заново и сверяет: предметы, россыпи, материалы, высоты столкновений против исходной карты."""
import sys, os, json, struct, random; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal
from qd import *
# сборка сеток идёт в фоне и без окна сама не завершается: сначала дождаться её, потом открывать уровень
ready = [eal.load_asset(a) for a in eal.list_assets('/Game/City/Col', True)]; [m.get_num_triangles(0) for m in ready]
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); assert les.load_level('/Game/Maps/City'); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); acts = eas.get_all_level_actors(); inst = 0; bare = []; slots = 0
for a in acts:
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        if isinstance(c, unreal.InstancedStaticMeshComponent): inst += c.get_instance_count()
        if a.get_actor_label().startswith('COL_'): continue
        for m in c.get_materials():
            slots += 1
            if m is None or 'WorldGrid' in m.get_name() or 'Default' in m.get_name(): bare.append(a.get_actor_label())
log('предметов', len(acts), 'экземпляров', inst, 'материалов', slots, 'пустых', len(bare), bare[:5])
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(); good = miss = off = 0; ex = []
for x, z, want in json.load(open(SRC + '/heights.json')):
    hit = unreal.SystemLibrary.line_trace_single(w, unreal.Vector(x * 100, z * 100, 9000), unreal.Vector(x * 100, z * 100, -3000), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    got = hit.to_tuple()[4].z / 100 if hit else None
    if want is None and got is None: good += 1
    elif want is None or got is None: miss += 1; ex.append((round(x, 1), round(z, 1), want, got))
    elif abs(want - got) < .02: good += 1
    else: off += 1; tu = hit.to_tuple(); ex.append((round(x, 1), round(z, 1), round(want, 2), round(got, 2), tu[9].get_actor_label() if tu[9] else None, tuple(round(q, 2) for q in (tu[7].x, tu[7].y, tu[7].z)), tu[1]))
log('лучи вниз: совпало', good, 'нет попадания', miss, 'другая высота', off)
for e in ex[:12]: log('  ', e)
assert not bare and miss == 0 and off == 0

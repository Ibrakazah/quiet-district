import sys, os, json, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal; from qd import *
C = unreal.TextureCompressionSettings; t0 = time.time()
def go(folder, dst):
    fs = sorted(x for x in os.listdir(folder) if x.endswith(('.jpg', '.png'))); ts = []
    for f in fs:
        if eal.does_asset_exist(dst + '/' + os.path.splitext(f)[0].replace('-', '_')) and not os.environ.get('QD_AGAIN'): continue
        t = unreal.AssetImportTask(); t.filename = folder + '/' + f; t.destination_path = dst; t.destination_name = os.path.splitext(f)[0].replace('-', '_'); t.automated = True; t.save = False; t.replace_existing = True; ts.append(t)
    at.import_asset_tasks(ts); bad = 0
    for f in fs:
        n = os.path.splitext(f)[0].replace('-', '_'); x = eal.load_asset(dst + '/' + n)
        if not isinstance(x, unreal.Texture2D): bad += 1; log('нет картинки', n, x); continue
        l = n.lower(); nrm = '_nor' in l or '_nrm' in l or l == 'flat' or l.endswith(('_normal', 'tyre_n')); gray = l.startswith('h_') or l == 'noise'; mask = '_arm' in l or '_orm' in l
        x.set_editor_property('compression_settings', C.TC_NORMALMAP if nrm else C.TC_GRAYSCALE if gray else C.TC_MASKS if mask else C.TC_DEFAULT); x.set_editor_property('srgb', not (nrm or gray or mask))
        x.set_editor_property('flip_green_channel', False); x.set_editor_property('virtual_texture_streaming', False)
        if 'foliage' in l or 'leaves' in l: x.set_editor_property('do_scale_mips_for_alpha_coverage', True); x.set_editor_property('alpha_coverage_thresholds', unreal.Vector4(0, 0, 0, 0.45))
        eal.save_loaded_asset(x)
    log(dst, 'картинок', len(fs), 'не вышло', bad, round(time.time() - t0, 1))
go(SRC + '/people', '/Game/Tex/People'); go(SRC + '/tex', '/Game/Tex'); go(SRC + '/props', '/Game/Tex/Props'); 
os.makedirs(SRC + '/one', exist_ok=True)
import shutil; shutil.copy(SRC + '/noise.png', SRC + '/one/noise.png'); go(SRC + '/one', '/Game/Tex')
pipe = pipeline('P_Prop'); info = json.load(open(SRC + '/props.json'))
for n in info:
    imp(f'{SRC}/props/{n}.glb', '/Game/Props', pipe); m = eal.load_asset('/Game/Props/' + n); s = [str(x.get_editor_property('material_slot_name')) for x in m.static_materials]; log(n, len(s), 'слотов, порядок', 'верный' if s == [x['name'] for x in info[n]] else s)
eal.save_directory('/Game', only_if_is_dirty=True, recursive=True); log('готово', round(time.time() - t0, 1))

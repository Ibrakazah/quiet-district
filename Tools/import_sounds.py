"""Звуки из SourceAssets/sfx в /Game/Sfx. Фоновые дорожки зациклены."""
import sys, os, glob; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal; from qd import *
LOOP = {'wind', 'birds', 'crickets', 'rain', 'rain_in', 'bunker', 'fallwind', 'static', 'siren', 'heli', 'chase', 'night_pad', 'music_calm', 'music_dark', 'music_end', 'hum', 'sob'}; ts = []
for f in sorted(glob.glob(SRC + '/sfx/*.wav')):
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = '/Game/Sfx'; t.automated = True; t.replace_existing = True; t.save = False; t.factory = unreal.SoundFactory(); ts.append(t)
at.import_asset_tasks(ts); n = 0
for a in eal.list_assets('/Game/Sfx', True):
    s = eal.load_asset(a); k = s.get_name()
    if isinstance(s, unreal.SoundWave): s.set_editor_property('looping', k in LOOP); n += 1
eal.save_directory('/Game/Sfx', only_if_is_dirty=False, recursive=True); log('звуков', n, 'из', len(ts))

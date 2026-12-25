import sys, os, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal; from qd import *
t = time.time(); pipe = pipeline('P_City'); log('настройки', pipe)
log('столкновения', imp(SRC + '/collision.glb', '/Game/City/Col', pipe), round(time.time() - t, 1)); log(eal.list_assets('/Game/City/Col', True))
log('город', imp(SRC + '/city.glb', '/Game/City/Mesh', pipe), round(time.time() - t, 1)); a = eal.list_assets('/Game/City/Mesh', True); log('сеток', len(a), a[:4])
m = eal.load_asset([x for x in a if 'city_asphalt_147' in x][0]); b = m.get_bounding_box(); log('проверка осей', b.min, b.max)
eal.save_directory('/Game', only_if_is_dirty=True, recursive=True); log('готово', round(time.time() - t, 1))

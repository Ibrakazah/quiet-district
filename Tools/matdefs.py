"""Описание материалов: какие входы у каждого шейдера. Общее для сборщика в Unreal и для проверки кода."""
import os
D = os.path.dirname(os.path.abspath(__file__)) + '/shaders/'
def read(n): return open(D + n + '.hlsl').read()
S, V, T = 'scalar', 'vector', 'tex'
WEATHER = ['det_scale', 'det_amount', 'det_mean', 'moss', 'puddles', 'metal', 'photo', 'gen_depth', 'det_depth', 'thin', 'stain', 'peel', 'salt']
GLOBALS = [('world0', 'mpc'), ('world1', 'mpc')]
UVC = [('UV', 'uv'), ('COL', 'vcol')]
# имя: код, входы, выходы (первый = цвет), настройки
MATS = {
 'M_Weathered': dict(code='weathered', ins=[(t, T) for t in ['albedo_tex', 'normal_tex', 'rough_tex', 'gen_height', 'det_albedo', 'det_normal', 'det_arm', 'det_height', 'noise_tex']] + [(s, S) for s in WEATHER] + [('tile', V)] + GLOBALS + UVC,
   outs=[('Rough', 1), ('Metal', 1), ('Normal', 3), ('AO', 1), ('Emit', 3)], spec=0.4, nanite=True),
 'M_Window': dict(code='window', ins=[(t, T) for t in ['albedo_tex', 'normal_tex', 'rough_tex', 'noise_tex']] + GLOBALS + UVC, outs=[('Rough', 1), ('Spec', 1), ('Normal', 3), ('Emit', 3)], nanite=True),
 'M_Foliage': dict(code='foliage', ins=[('albedo_tex', T), ('noise_tex', T), ('ground', S)] + GLOBALS + UVC, outs=[('Mask', 1), ('Sub', 3), ('Normal', 3), ('Emit', 3)], spec=0.2, rough=0.85, foliage=True,
   wpo=[('noise_tex', T), ('ground', S), ('sway', S), ('player', 'mpc'), ('origin', 'origin'), ('tm', 'time')]),
 'M_Water': dict(code='water', ins=[('noise_tex', T)] + GLOBALS + UVC, outs=[('Rough', 1), ('Alpha', 1), ('Normal', 3)], spec=0.6, water=True),
 'M_Wreck': dict(code='wreck', ins=[('base', 'texsample'), ('noise_tex', T), ('coat_tex', T), ('paint', V), ('rust', S), ('metal', S), ('rough', S)] + GLOBALS + UVC, outs=[('Rough', 1), ('Metal', 1)], spec=0.5, nanite=True),
 'M_Plain': dict(code='plain', ins=[('base', 'texsample'), ('normal_tex', T), ('noise_tex', T), ('paint', V), ('metal', S), ('rough', S), ('vcol', S), ('grime', S)] + GLOBALS + UVC, outs=[('Rough', 1), ('Metal', 1), ('Normal', 3)], spec=0.5, nanite=True),
 'M_Held': dict(code='held', ins=[('noise_tex', T), ('steel_tex', T), ('size', V)] + [(k, S) for k in ['wrap', 'rust', 'blood', 'seed']] + [('SKINPOS', 'skinpos')] + GLOBALS, outs=[('Rough', 1), ('Metal', 1), ('Normal', 3)], spec=0.5),
 'M_Person': dict(code='person', ins=[('base', 'texsample'), ('normal_tex', T), ('noise_tex', T), ('cloth_tex', T), ('hide_tex', T), ('paint', V), ('glow', V)] + [(k, S) for k in ['kind', 'dead', 'seed', 'gore', 'shock', 'rage', 'power', 'glove', 'acid']] + [('SKINPOS', 'skinpos')] + GLOBALS + UVC, outs=[('Rough', 1), ('Normal', 3), ('Emit', 3)], spec=0.35, skinned=True),
 'M_Sky': dict(code='sky', ins=[('noise_tex', T)] + [(n, 'mpc') for n in ['top', 'horizon', 'glow', 'sunc', 'cloud_lit', 'cloud_dark']] + GLOBALS, outs=[], sky=True),
}
def body(name): return (read('geo') if name != 'M_Sky' else '') + read(MATS[name]['code'])

# настройки каждой поверхности города: скан, масштаб, сила, средняя яркость, мох, лужи, металл, доля скана, глубина рисунка, глубина скана, метров в плитке
DETAIL = {'asphalt': ['asphalt_02', .4, .8, .2, .28, 1, 0, .6, .035, .012, (9, 9)], 'brick': ['red_brick', .55, .9, .22, .2, 0, 0, 1, 0, .028, (3.6, 3.6)], 'cloth': ['hf_fabric', 1.5, .45, .074, 0, 0, 0, 0, 0, 0, (2, 2)],
 'concrete': ['hf_concrete', .5, .85, .277, .35, .35, 0, .35, .02, .004, (4, 4)], 'corrugated': ['hf_drum', .45, .6, .133, .12, 0, .5, 0, .045, 0, (4.8, 4.8)], 'dirt': ['brown_mud_dry', .35, .8, .2, .55, .5, 0, .7, .04, .035, (7, 7)],
 'panel': ['painted_plaster_wall', .4, .75, .5, .12, 0, 0, 0, .035, .007, (6, 5.6)], 'paving': ['concrete_pavement', .42, .7, .3, .4, .5, 0, 1, 0, .04, (3.2, 3.2)], 'roofing': ['tarred_gravel', .5, .85, .2, .35, .9, 0, .65, .03, .02, (6, 6)],
 'rust': ['hf_drum', .9, .8, .115, 0, 0, .55, 0, .006, 0, (2.5, 2.5)], 'plaster': ['painted_plaster_wall', .45, 1, .5, .16, 0, 0, 1, 0, .012, (4, 4)], 'tile': ['roof_tiles', .36, 1, .3, .3, 0, 0, 1, 0, .05, (4, 4)],
 'tilez': ['roof_tiles_z', .36, 1, .3, .3, 0, 0, 1, 0, .05, (4, 4)], 'wood': ['wood_planks', .6, .7, .2, .15, 0, 0, 1, 0, .022, (2, 2)]}
DKEYS = ['det_scale', 'det_amount', 'det_mean', 'moss', 'puddles', 'metal', 'photo', 'gen_depth', 'det_depth']

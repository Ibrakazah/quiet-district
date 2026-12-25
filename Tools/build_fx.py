"""Простые материалы для крови, искр и ламп: цвет из параметра."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal; from qd import *
P = unreal.MaterialProperty
def make(name, glow, rough=.3, inst=True):
    p = '/Game/Mat/' + name
    if eal.does_asset_exist(p): eal.delete_asset(p)
    m = at.create_asset(name, '/Game/Mat', unreal.Material, unreal.MaterialFactoryNew()); c = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -400, 0); c.set_editor_property('parameter_name', 'Color'); c.set_editor_property('default_value', unreal.LinearColor(.2, .01, .008, 1))
    if glow: m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); mel.connect_material_property(c, '', P.MP_EMISSIVE_COLOR)
    else:
        mel.connect_material_property(c, '', P.MP_BASE_COLOR); r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 200); r.set_editor_property('r', rough); mel.connect_material_property(r, '', P.MP_ROUGHNESS)
    m.set_editor_property('used_with_instanced_static_meshes', inst); eal.save_asset(p); log('материал', name)
make('M_Drop', False); make('M_Glow', True)

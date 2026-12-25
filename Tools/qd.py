import unreal, os
eal = unreal.EditorAssetLibrary; at = unreal.AssetToolsHelpers.get_asset_tools(); mel = unreal.MaterialEditingLibrary
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); SRC = ROOT + '/SourceAssets'
G = [l for l in [os.environ.get('QD_GODOT', '')] if l] or [None]; G = G[0]
def log(*a): unreal.log('QD ' + ' '.join(str(x) for x in a))
reg = unreal.AssetRegistryHelpers.get_asset_registry()
def pipeline(name, **over):
    """Настройки импорта: сетки как есть, без материалов и картинок."""
    path = '/Game/Import/' + name; reg.scan_paths_synchronous(['/Interchange', '/Game'], True)
    if eal.does_asset_exist(path): eal.delete_asset(path)
    pl = eal.duplicate_asset('/Interchange/Pipelines/DefaultAssetsPipeline', path)
    def put(o, **kv):
        for k, v in kv.items():
            try: o.set_editor_property(k, v)
            except Exception as e: log('нет свойства', k, str(e)[:120])
    cm = pl.get_editor_property('common_meshes_properties'); mp = pl.get_editor_property('mesh_pipeline'); mat = pl.get_editor_property('material_pipeline')
    put(cm, recompute_normals=False, recompute_tangents=True, use_mikk_t_space=True, remove_degenerates=False, use_full_precision_u_vs=True, bake_meshes=True, import_lods=False, vertex_color_import_option=unreal.InterchangeVertexColorImportOption.IVCIO_REPLACE)
    put(mp, import_static_meshes=True, import_skeletal_meshes=False, build_nanite=False, collision=False, generate_lightmap_u_vs=False)
    try: put(mp, combine_static_meshes_behavior=[x for x in unreal.InterchangeCombineMeshesBehavior if 'NONE' in x.name or 'DO_NOT' in x.name][0])
    except Exception as e: put(mp, combine_static_meshes=False); log('combine', e)
    put(mat, import_materials=False); put(mat.get_editor_property('texture_pipeline'), import_textures=False)
    for k, v in over.items():
        o = {'cm': cm, 'mp': mp, 'mat': mat, 'pl': pl, 'an': pl.get_editor_property('animation_pipeline')}[k]; put(o, **v)
    eal.save_asset(path); return path + '.' + name
def imp(file, dst, pipe):
    im = unreal.InterchangeManager.get_interchange_manager_scripted(); src = unreal.InterchangeManager.create_source_data(file)
    p = unreal.ImportAssetParameters(); p.is_automated = True; p.replace_existing = True; p.override_pipelines = [unreal.SoftObjectPath(pipe)]
    r = im.import_asset(dst, src, p); reg.scan_paths_synchronous([dst], True); return r

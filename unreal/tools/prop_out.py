# models of bought or free packs out of Unreal, with their materials turned into pictures, for tools/prop_bake.py:
#   UnrealEditor-Cmd .. -EnablePlugins=GLTFExporter -run=pythonscript -script="prop_out.py <list.json>"      list: [["name", "/Game/..", "/Game/.. (more parts at the same origin)"], ..] -> Export/furnish/raw/<name>.glb (parts: name__1.glb)
import unreal, json, sys, os
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; D = R + 'Export/furnish/raw/'; os.makedirs(D, exist_ok=True)
O = unreal.GLTFExportOptions(); O.reset_to_default(); B = unreal.GLTFMaterialBakeMode
for k, v in dict(export_uniform_scale=.01, bake_material_inputs=B.SIMPLE, texture_image_format=unreal.GLTFTextureImageFormat.JPEG, export_vertex_colors=False, export_preview_mesh=True, export_unlit_materials=True, default_level_of_detail=0, adjust_normalmaps=True, export_source_model=True).items():
    try: O.set_editor_property(k, v)
    except Exception as e: unreal.log_warning(f'EMBER out {k}: {str(e)[:80]}')
try: z = O.get_editor_property('default_material_bake_size'); z.set_editor_property('x', 2048); z.set_editor_property('y', 2048); O.set_editor_property('default_material_bake_size', z)
except Exception as e: unreal.log_warning(f'EMBER out size {e}')
for n, *P in json.load(open(sys.argv[1], encoding='utf8')):
    for i, p in enumerate(P):
        f = D + n + (f'__{i}' if i else '') + '.glb'; m = unreal.load_asset(p)
        if not m: unreal.log_warning(f'EMBER out missing {p}'); continue
        r = unreal.GLTFExporter.export_to_gltf(m, f, O, set()); unreal.log(f'EMBER out {n} {m.get_num_triangles(0)} {os.path.getsize(f) >> 10 if os.path.exists(f) else None}KB')

# Export/cores/*.glb -> /Game/Emberfall/Cores (after cores.py; needs M_core: materials.py scan)
import unreal, os
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/Export/cores/'; EL = unreal.EditorAssetLibrary; D = '/Game/Emberfall/Cores'
for f in sorted(os.listdir(R)):
    if not f.endswith('.glb'): continue
    t = unreal.AssetImportTask(); t.filename = R + f; t.destination_path = f'{D}/{f[:-4]}'; t.automated = True; t.replace_existing = True; t.save = False; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    for p in EL.list_assets(t.destination_path):
        m = EL.load_asset(p.split('.')[0])
        if isinstance(m, unreal.StaticMesh): s = m.get_editor_property('nanite_settings'); s.enabled = True; m.set_editor_property('nanite_settings', s); b = m.get_bounding_box(); unreal.log(f'EM {p} {[round(v) for v in b.min.to_tuple()]} {[round(v) for v in b.max.to_tuple()]}')
EL.save_directory(D)

# writes the five "Nordic Coastal Cliff" scans (Quixel Megascans, free on Fab) out as plain shapes for tools/cliffs.py -> Export/cliffkit/<name>.glb + info.json:  ue.sh unreal/tools/cliffkit.py
import unreal, os, json
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/Export/cliffkit/'; os.makedirs(R, exist_ok=True); EL = unreal.EditorAssetLibrary; D = '/Game/Fab/Megascans/3D/'; I = {}
for k in ('veqnci0db', 'vfmjadufa', 've3hahfcb', 'vefkehbva', 'ullqbb1ga'):
    A = [p.split('.')[0] for p in EL.list_assets(D) if k in p]
    for p in A:
        o = EL.load_asset(p)
        if isinstance(o, unreal.Texture2D): unreal.log(f'EMBER {k} {o.get_name()} {o.blueprint_get_size_x()}x{o.blueprint_get_size_y()}'); continue
        if not isinstance(o, unreal.StaticMesh): unreal.log(f'EMBER {k} {type(o).__name__} {p}'); continue
        b = o.get_bounding_box(); t = o.get_num_triangles(0); n = o.get_editor_property('nanite_settings').enabled; unreal.log(f'EMBER {k} mesh {p} {[round(v) for v in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)]} tri {t} nanite {n} mats {[m.material_interface.get_path_name() for m in o.static_materials]}')
        I[k] = {'path': p, 'min': [b.min.x, b.min.y, b.min.z], 'max': [b.max.x, b.max.y, b.max.z]}
        e = unreal.AssetExportTask(); e.object = o; e.filename = R + k + '.fbx'; e.automated = True; e.prompt = False; e.replace_identical = True; e.exporter = unreal.StaticMeshExporterFBX(); s = unreal.FbxExportOption(); s.level_of_detail = False; s.collision = False; e.options = s; unreal.log(f'EMBER {k} out {unreal.Exporter.run_asset_export_task(e)}')
json.dump(I, open(R + 'info.json', 'w'))

# Export/chars_ue/*.glb -> /Game/Emberfall/Chars/<name>: one skeletal mesh, one skeleton, clips A_<clip>
import unreal, sys, os
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); D = R + '/Export/chars_ue/'
AT = unreal.AssetToolsHelpers.get_asset_tools(); EL = unreal.EditorAssetLibrary
for n in sys.argv[1:] or sorted(f[:-4] for f in os.listdir(D)):
    dst = f'/Game/Emberfall/Chars/{n}'
    if EL.does_directory_exist(dst): EL.delete_directory(dst)
    t = unreal.AssetImportTask(); t.filename = D + n + '.glb'; t.destination_path = dst; t.automated = True; t.replace_existing = True; t.save = True; AT.import_asset_tasks([t])
    c = {}
    for p in EL.list_assets(dst): a = EL.load_asset(p); c.setdefault(a.get_class().get_name(), []).append(a)
    for m in c.get('SkeletalMesh', []): b = m.get_bounds(); unreal.log(f'EMBER {n} mesh {m.get_name()} size {b.box_extent.x*2:.0f} {b.box_extent.y*2:.0f} {b.box_extent.z*2:.0f} centre {b.origin.x:.0f} {b.origin.y:.0f} {b.origin.z:.0f} mats {len(m.materials)}')
    a = c.get('AnimSequence', []); unreal.log(f'EMBER {n} ' + str({k: len(v) for k, v in c.items()}) + ' ' + ', '.join(f'{x.get_name()} {x.get_play_length():.2f}' for x in a[:4]))

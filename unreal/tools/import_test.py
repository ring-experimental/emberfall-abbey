# Imports a few exported models into /Game/_ImportTest and prints what Unreal made of them.
#   UnrealEditor-Cmd Emberfall.uproject -run=pythonscript -script="<this file>"
import unreal, time
SRC = 'D:/fable-effect/maximum-quality/unreal/Export/'
T = unreal.AssetToolsHelpers.get_asset_tools()
E = unreal.EditorAssetLibrary
for f in ['weapons/rustsword', 'props/chest', 'chars/player', 'chars/troll']:
    t0 = time.time(); n = f.split('/')[1]; dst = '/Game/_ImportTest/' + n
    t = unreal.AssetImportTask()
    for k, v in dict(filename=SRC + f + '.glb', destination_path=dst, automated=True, replace_existing=True, save=True).items(): t.set_editor_property(k, v)
    try: T.import_asset_tasks([t])
    except Exception as e: unreal.log_error('EMBER %s failed %s' % (n, e)); continue
    kinds = {}
    for p in E.list_assets(dst, recursive=True):
        a = E.load_asset(p); k = a.get_class().get_name(); kinds.setdefault(k, []).append(a)
    unreal.log('EMBER %s %.1fs %s' % (n, time.time() - t0, {k: len(v) for k, v in kinds.items()}))
    for a in kinds.get('StaticMesh', [])[:6]:
        b = a.get_bounding_box(); unreal.log('EMBER   mesh %s size %s' % (a.get_name(), [round(v, 1) for v in (b.max - b.min).to_tuple()]))
    for a in kinds.get('SkeletalMesh', []):
        b = a.get_bounds(); unreal.log('EMBER   skel %s size %s' % (a.get_name(), [round(v * 2, 1) for v in b.box_extent.to_tuple()]))
    for a in kinds.get('AnimSequence', [])[:4]: unreal.log('EMBER   clip %s %.3fs' % (a.get_name(), a.get_play_length()))
unreal.log('EMBER done')

# the Fab dragon (Quadruped Fantasy Creatures, PROTOFACTOR) out of the project for Blender:  sh unreal/tools/ue.sh unreal/tools/wyrm_out.py     -> Export/wyrm/*.fbx, *.png
import unreal, os
O = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/') + '/Export/wyrm/'; B = '/Game/QuadrapedCreatures/MountainDragon/'; EL = unreal.EditorAssetLibrary
def out(p, f, ex):
    t = unreal.AssetExportTask(); t.object = EL.load_asset(p); t.filename = O + f; t.automated = True; t.prompt = False; t.replace_identical = True; t.exporter = ex()
    if f.endswith('fbx'): o = unreal.FbxExportOption(); o.ascii = False; o.level_of_detail = False; o.collision = False; o.export_preview_mesh = False; t.options = o
    unreal.log(f'EM out {f} {unreal.Exporter.run_asset_export_task(t)}')
sk = EL.load_asset(B + 'Meshes/SK_MOUNTAIN_DRAGON'); b = sk.get_bounds(); unreal.log(f'EM size {b.origin} {b.box_extent} mats {[m.material_slot_name for m in sk.materials]}')
out(B + 'Meshes/SK_MOUNTAIN_DRAGON', 'mesh.fbx', unreal.SkeletalMeshExporterFBX)
for p in EL.list_assets(B + 'Animations'):
    a = EL.load_asset(p.split('.')[0]); n = a.get_name().replace('ANIM_MOUNTAIN_DRAGON_', ''); unreal.log(f'EM clip {n} {a.get_play_length():.3f}'); out(p.split('.')[0], n + '.fbx', unreal.AnimSequenceExporterFBX)
for p in EL.list_assets(B + 'Textures'): out(p.split('.')[0], p.split('.')[-1] + '.png', unreal.TextureExporterPNG)

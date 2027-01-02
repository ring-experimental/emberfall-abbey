# the Fab dragon made into the game's own:  UE needs -EnablePlugins=GeometryScripting   (sh unreal/tools/wyrm.sh)
#   mesh: every triangle of the seller's mesh becomes 16 on a curved surface and the relief of wyrm_bake.py is pressed into it, drawn with Nanite; the phone gets the first mesh
import unreal, os, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/') + '/Export/wyrm/'; EL = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); B = '/Game/QuadrapedCreatures/MountainDragon/'; D = '/Game/Emberfall/Chars/wyrm/wyrm/SkeletalMeshes/'; X = '/Game/Emberfall/Chars/wyrm/wyrm/Textures/'; Y = '/Game/Emberfall/Work/';   # Work is never cooked
what = sys.argv[1:] or ['tex', 'mesh', 'clips']
log = lambda *a: unreal.log('EM ' + ' '.join(str(q) for q in a))
def dup(a, b):
    if EL.does_asset_exist(b): EL.delete_asset(b)
    return EL.duplicate_asset(a, b)
if 'tex' in what:
    for f, n in (('mask.png', 'T_wyrm_mask'), ('fire.png', 'T_wyrm_fire'), ('height.png', 'T_wyrm_height')):
        t = unreal.AssetImportTask(); t.filename = R + f; t.destination_path = Y if 'height' in n else X; t.destination_name = n; t.automated = True; t.replace_existing = True; t.save = False; AT.import_asset_tasks([t]); a = EL.load_asset(t.destination_path + '/' + n if not t.destination_path.endswith('/') else t.destination_path + n); a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7 if 'mask' in f else unreal.TextureCompressionSettings.TC_GRAYSCALE); EL.save_loaded_asset(a); log('tex', n, a.blueprint_get_size_x())
if 'mesh' in what:
    if EL.does_asset_exist(X + 'T_wyrm_height'): EL.delete_asset(X + 'T_wyrm_height')
    sk = dup(B + 'Meshes/SK_MOUNTAIN_DRAGON', D + 'wyrm'); S = unreal.GeometryScript_MeshSubdivide if hasattr(unreal, 'GeometryScript_MeshSubdivide') else None; GA = unreal.GeometryScript_AssetUtils; GD = unreal.GeometryScript_MeshDeformers; Q = unreal.GeometryScript_MeshQueries
    m = unreal.DynamicMesh(); r = GA.copy_mesh_from_skeletal_mesh(sk, m, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD()); log('read', r, Q.get_num_triangle_i_ds(m) if hasattr(Q, 'get_num_triangle_i_ds') else m.get_triangle_count())
    low = unreal.DynamicMesh(); GA.copy_mesh_from_skeletal_mesh(sk, low, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    o = unreal.GeometryScriptPNTessellateOptions(); o.set_editor_property('recompute_normals', False); S.apply_pn_tessellation(m, o, 3); log('cut', m.get_triangle_count())
    d = unreal.GeometryScriptDisplaceFromTextureOptions(); d.set_editor_property('magnitude', 12.0); d.set_editor_property('center', .5); log([p for p in dir(d) if not p.startswith('_')]); GD.apply_displace_from_texture_map(m, EL.load_asset(Y + 'T_wyrm_height'), unreal.GeometryScriptMeshSelection(), d, unreal.GeometryScriptAdaptiveTessellationOptions(), 0)
    mi = EL.load_asset('/Game/Emberfall/Mat/MC_wyrm'); w = unreal.GeometryScriptCopyMeshToAssetOptions(); w.set_editor_property('enable_recompute_tangents', True); log('write', GA.copy_mesh_to_skeletal_mesh(m, sk, w, unreal.GeometryScriptMeshWriteLOD()))
    unreal.EditorSkeletalMeshLibrary.regenerate_lod(sk, 2, False, False); lv = unreal.GeometryScriptMeshWriteLOD(); lv.set_editor_property('lod_index', 1); log('the phone gets', GA.copy_mesh_to_skeletal_mesh(low, sk, w, lv), low.get_triangle_count())   # the seller's own mesh: Nanite does not exist there
    L = list(sk.materials); L[0].material_interface = mi; sk.set_editor_property('materials', L); n = sk.get_editor_property('nanite_settings'); n.set_editor_property('enabled', True); sk.set_editor_property('nanite_settings', n); EL.save_loaded_asset(sk); b = sk.get_bounds(); log('mesh', b.box_extent, unreal.EditorSkeletalMeshLibrary.get_num_verts(sk, 0), unreal.EditorSkeletalMeshLibrary.get_num_verts(sk, 1))
if 'clips' in what:
    for p in EL.list_assets(B + 'Animations'):
        n = p.split('.')[-1].replace('ANIM_MOUNTAIN_DRAGON_', '')
        if n.endswith('_RM') or n in ('glide', 'glidePosToLanding', 'takeOffToGlide', 'flyNormalGetHit', 'flyNormalToFall', 'falling'): continue
        a = dup(p.split('.')[0], D + 'wyrm' + n); a.set_editor_property('enable_root_motion', False); EL.save_loaded_asset(a); log('clip', n)

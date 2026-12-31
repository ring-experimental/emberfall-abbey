# what the pilgrim's sword and shield do to his own body, step 1: his meshes and the pose of every bone in every clip -> Export/clip  (sh unreal/tools/ue.sh unreal/tools/clip_export.py)
#   with the word now: only the poses as they are in the game at present -> poses_now.json, for clip_body.py now. poses.json must stay what retarget.py made: clip_fix.py starts from it
import unreal, json, os, sys
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; O = R + 'Export/clip/'; os.makedirs(O, exist_ok=True); EL = unreal.EditorAssetLibrary; P = '/Game/Polyphoria/Polyphoria/Paladin/Meshes/UE5/'; D = '/Game/Emberfall/Chars/pilgrim'
E = unreal.AnimPoseExtensions; TM = unreal.load_asset(P + 'Male/SK_ma_pala_combine_a'); o = unreal.AnimPoseEvaluationOptions(); o.set_editor_property('optional_skeletal_mesh', TM)
NOW = 'now' in ' '.join(sys.argv).split()
if not NOW:
    op = unreal.GLTFExportOptions(); L = {'body': P + 'Male/SK_ma_pala_combine_a', 'helm': P + 'Male/Hats/SK_ma_tal_nrw_heavy_helm_paladin_a_V2', 'palashield': P + 'Weapons/SM_wp_shield_tri_01_b'}
    G = json.load(open(R + 'Emberfall/Content/Emberfall/Data/game.json', encoding='utf8'))
    for w in {v['model'] for v in G['WEAPONS'].values()}: L[w] = f'/Game/Emberfall/Weapons/{w}/{w}/StaticMeshes/{w}'
    for n, p in L.items(): a = unreal.load_asset(p); unreal.log(f'EMBER {n} {a and unreal.GLTFExporter.export_to_gltf(a, O + n + ".glb", op, set())}')
J = {}
for p in EL.list_assets(D):
    a = unreal.load_asset(p.split('.')[0]); n = a.get_name()
    if not isinstance(a, unreal.AnimSequence): continue
    F = round(a.get_play_length() * 30); fr = []; bn = None
    for f in range(F + 1):
        q = E.get_anim_pose_at_time(a, min(f / 30, a.get_play_length()), o); bn = bn or [str(b) for b in E.get_bone_names(q)]
        fr.append([[round(v, 5) for v in (t.translation.x, t.translation.y, t.translation.z, t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w)] for t in (E.get_bone_pose(q, b, unreal.AnimPoseSpaces.LOCAL) for b in bn)])
    J[n[2:]] = fr
json.dump({'bones': bn, 'clips': J}, open(O + ('poses_now.json' if NOW else 'poses.json'), 'w')); unreal.log(f'EMBER poses of {len(J)} clips, {len(bn)} bones')

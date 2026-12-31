# the pilgrim's clips on the Polyphoria paladin (UE5 skeleton) -> /Game/Emberfall/Chars/pilgrim/A_<clip>, and how weapons sit in his hands -> Data/grip.json (deletes the folder: afterwards run clip_export.py and clip_fix.py again, or his weapons go through his body)
import unreal, json, os
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); EL = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); D = '/Game/Emberfall/Chars/pilgrim'; ST = unreal.RetargetSourceOrTarget
SM = unreal.load_asset('/Game/Emberfall/Chars/player/player/SkeletalMeshes/player'); TM = unreal.load_asset('/Game/Polyphoria/Polyphoria/Paladin/Meshes/UE5/Male/SK_ma_pala_combine_a')
if EL.does_directory_exist(D): EL.delete_directory(D)
def rig(name, mesh, chains=None, root=None):
    a = AT.create_asset(name, D, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory()); c = unreal.IKRigController.get_controller(a); c.set_skeletal_mesh(mesh)
    if chains is None: c.apply_auto_generated_retarget_definition()
    else:
        c.set_retarget_root(root)
        for n, (s, e) in chains.items(): c.add_retarget_chain(n, s, e, '')
    return a
ch = {'Spine': ('spine', 'chest'), 'Neck': ('neck', 'neck'), 'Head': ('head', 'head')}
for s, S in (('L', 'Left'), ('R', 'Right')):
    ch[S + 'Clavicle'] = (s + '_shoulder',) * 2; ch[S + 'Arm'] = (s + '_arm', s + '_wrist'); ch[S + 'Leg'] = (s + '_leg', s + '_anke'); ch[S + 'Foot'] = (s + '_foot',) * 2
    for f, F in (('thumb', 'Thumb'), ('point', 'Index'), ('middle', 'Middle'), ('ring', 'Ring'), ('pink', 'Pinky')): ch[S + F] = (f'{s}_{f}1', f'{s}_{f}3')
A = rig('IK_player', SM, ch, 'hips'); B = rig('IK_pilgrim', TM)
rt = AT.create_asset('RTG_pilgrim', D, unreal.IKRetargeter, unreal.IKRetargetFactory()); c = unreal.IKRetargeterController.get_controller(rt)
c.set_ik_rig(ST.SOURCE, A); c.set_ik_rig(ST.TARGET, B); c.set_preview_mesh(ST.SOURCE, SM); c.set_preview_mesh(ST.TARGET, TM); c.add_default_ops(); c.assign_ik_rig_to_all_ops(ST.SOURCE, A); c.assign_ik_rig_to_all_ops(ST.TARGET, B); c.auto_map_chains(unreal.AutoMapChainType.EXACT, True); c.auto_align_all_bones(ST.TARGET)
src = [EL.find_asset_data(p.split('.')[0]) for p in EL.list_assets('/Game/Emberfall/Chars/player')]; src = [a for a in src if str(a.asset_class_path.asset_name) == 'AnimSequence']
out = unreal.IKRetargetBatchOperation.duplicate_and_retarget(src, SM, TM, rt, 'player', 'A_', '', '', D, False, False, True); unreal.log(f'EM retargeted {len(out)} of {len(src)}')
E = unreal.AnimPoseExtensions; W = unreal.AnimPoseSpaces.WORLD
def pose(a, m, t): o = unreal.AnimPoseEvaluationOptions(); o.set_editor_property('optional_skeletal_mesh', m); return E.get_anim_pose_at_time(a, t, o)
G = {}
dt = lambda a, b: a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w
for side, hand, wr, sk in (('R', 'hand_r', 'R_wrist', 'sock_R'), ('L', 'hand_l', 'L_wrist', 'sock_L')):
    q0 = None; Q = []; P = []
    for clip in ('idle', 'l1', 'guard', 'jog', 'l3', 'walk'):
        s = unreal.load_asset(f'/Game/Emberfall/Chars/player/player/SkeletalMeshes/player{clip}'); t = unreal.load_asset(f'{D}/A_{clip}')
        for k in range(5):
            u = s.get_play_length() * (k + .5) / 5; a = pose(s, SM, u); b = pose(t, TM, u); S = E.get_bone_pose(a, sk, W); H = E.get_bone_pose(a, wr, W); T = E.get_bone_pose(b, hand, W); iq = T.rotation.inversed(); q = iq * S.rotation; v = iq.rotate_vector(S.translation - H.translation)
            if q0 is None: q0 = q
            if dt(q, q0) < 0: q = unreal.Quat(-q.x, -q.y, -q.z, -q.w)
            Q.append(q); P.append(v)
    n = len(Q); m = unreal.Quat(sum(q.x for q in Q) / n, sum(q.y for q in Q) / n, sum(q.z for q in Q) / n, sum(q.w for q in Q) / n).normalized(); p = unreal.Vector(sum(v.x for v in P) / n, sum(v.y for v in P) / n, sum(v.z for v in P) / n)
    import math; dev = [2 * math.degrees(math.acos(min(1, abs(dt(q, m))))) for q in Q]; unreal.log(f'EM grip {side} pos {p.to_tuple()} rot {m.to_tuple()} spread mean {sum(dev)/n:.1f} max {max(dev):.1f} deg'); G[side] = {'p': p.to_tuple(), 'q': [m.x, m.y, m.z, m.w]}
json.dump(G, open(R + '/Emberfall/Content/Emberfall/Data/grip.json', 'w')); EL.save_directory(D, only_if_is_dirty=False)
for clip in ('idle', 'sprint', 'roll'):
    a = pose(unreal.load_asset(f'/Game/Emberfall/Chars/player/player/SkeletalMeshes/player{clip}'), SM, .4); b = pose(unreal.load_asset(f'{D}/A_{clip}'), TM, .4)
    for x, y in (('hips', 'pelvis'), ('head', 'head'), ('L_wrist', 'hand_l'), ('R_wrist', 'hand_r'), ('L_anke', 'foot_l'), ('R_anke', 'foot_r')): unreal.log(f'EM {clip} {x} {[round(v) for v in E.get_bone_pose(a, x, W).translation.to_tuple()]} {[round(v) for v in E.get_bone_pose(b, y, W).translation.to_tuple()]}')

# the places below and beyond the abbey: sh unreal/tools/ue.sh unreal/tools/stage.py kit | belfry [mesh] [map] | ...
import unreal, json, os, sys, struct
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; G = '/Game/Emberfall/'; EL = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); V = unreal.Vector; RO = unreal.Rotator; load = unreal.load_asset; mat = lambda n: load(G + 'Mat/M_' + n)
what = sys.argv[1:]; ALL = ('mesh', 'map'); do = lambda q: q in what or not any(w in ALL for w in what)
def task(f, dst): t = unreal.AssetImportTask(); t.filename = f; t.destination_path = dst; t.automated = True; t.replace_existing = True; t.save = False; return t
meshes = lambda d: sorted((load(p.split('.')[0]) for p in EL.list_assets(d) if '/StaticMeshes/' in p), key=lambda m: m.get_name())
def nanite(m, on=True): s = m.get_editor_property('nanite_settings'); s.enabled = on; m.set_editor_property('nanite_settings', s)
STUFF = {'stone': 'belfry_loose', 'bronze': 'bronze', 'iron': 'iron', 'wood': 'beam', 'plaster': 'plaster', 'water': 'blackwater', **{k: k for k in ('crust', 'cradle_loose', 'pit', 'lava', 'lavafall', 'bone', 'egg', 'hotiron', 'black', 'cruise_loose', 'panel', 'shutter', 'bulb', 'puddle', 'nightsea')}}
if 'kit' in what:
    only = [w for w in what if w != 'kit']
    for f in sorted(os.listdir(R + 'Export/kit')):
        n = f[:-4]
        if only and not any(n.startswith(o) for o in only): continue
        AT.import_asset_tasks([task(R + 'Export/kit/' + f, G + 'Kit/' + n)])
        for m in meshes(G + 'Kit/' + n):
            for i, s in enumerate(m.static_materials): m.set_material(i, mat(STUFF.get(str(s.material_slot_name).split('.')[0], str(s.material_slot_name))))
            if n != 'water' and not n.startswith(('c_lava', 'c_pools', 'c_tide', 'c_fall_', 's_sea', 's_pool')): nanite(m)
            b = m.get_bounding_box(); unreal.log(f'EMBER kit {n} {m.get_name()} {[str(s.material_slot_name) for s in m.static_materials]} {[round(v) for v in b.min.to_tuple()]} {[round(v) for v in b.max.to_tuple()]}')
        EL.save_directory(G + 'Kit/' + n, only_if_is_dirty=False)
BAKED = True # Interchange writes the place of each node into its mesh
STAGES = {'belfry': 600, 'cradle': 1200, 'cruise': 2400}
for n in STAGES:
    if n not in what: continue
    S = f'{G}Stages/{n}'; C = S + '_col'; OX = STAGES[n] * 100
    if do('mesh'):
        AT.import_asset_tasks([task(f'{R}Export/stages/flat/{n}.glb', S)] + ([] if 'look' in what else [task(f'{R}Export/stages/{n}_col.glb', C)])) # look: only what is seen
        for m in meshes(S): nanite(m); [m.set_material(i, mat(n)) for i in range(len(m.static_materials))]
        for m in meshes(C): m.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); m.set_editor_property('allow_cpu_access', True)
        EL.save_directory(S, only_if_is_dirty=False); EL.save_directory(C, only_if_is_dirty=False); unreal.log(f'EMBER {n}: {len(meshes(S))} meshes, {len(meshes(C))} for the feet')
    if do('map'):
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); EV = unreal.EmberLevelTools
        b = open(f'{R}Export/stages/{n}.glb', 'rb').read(); j = json.loads(b[20:20 + struct.unpack('<I', b[12:16])[0]]); T = {q['name']: q.get('translation', [0, 0, 0]) for q in j['nodes']}; lo = [1e9] * 3; hi = [-1e9] * 3
        for m in meshes(S):
            t = T[m.get_name()]; p = V(OX, 0, 0) if BAKED else V(t[0] * 100 + OX, t[2] * 100, t[1] * 100); a = AS.spawn_actor_from_class(unreal.StaticMeshActor, p, RO(0, 0, 0)); c = a.static_mesh_component; c.set_static_mesh(m); c.set_editor_property('use_default_collision', False); c.set_collision_profile_name('NoCollision'); c.set_editor_property('can_ever_affect_navigation', False); a.set_actor_label(m.get_name()); q = m.get_bounding_box()
            for k in range(3): lo[k] = min(lo[k], p.to_tuple()[k] + q.min.to_tuple()[k]); hi[k] = max(hi[k], p.to_tuple()[k] + q.max.to_tuple()[k])
        for m in meshes(C):
            a = AS.spawn_actor_from_class(unreal.StaticMeshActor, V(0, 0, 0), RO(0, 0, 0)); c = a.static_mesh_component; c.set_static_mesh(m); a.set_actor_hidden_in_game(True); c.set_collision_profile_name('BlockAll'); c.set_visibility(False); c.set_editor_property('cast_shadow', False)
            for p in ('visible_in_ray_tracing', 'affect_distance_field_lighting', 'affect_dynamic_indirect_lighting'): c.set_editor_property(p, False)
            a.set_actor_label('solid_' + m.get_name())
        EV.make_volume(unreal.NavMeshBoundsVolume, V(*[(a + b) / 2 for a, b in zip(lo, hi)]), V(*[(b - a) / 2 + 50 for a, b in zip(lo, hi)])); W = unreal.EditorLevelLibrary.get_editor_world(); M = f'{G}Maps/{n.capitalize()}'
        if EL.does_asset_exist(M): EL.delete_asset(M)
        unreal.EditorLoadingAndSavingUtils.save_map(W, M); unreal.log(f'EMBER map {M}: {[round(v) for v in lo]} to {[round(v) for v in hi]}')

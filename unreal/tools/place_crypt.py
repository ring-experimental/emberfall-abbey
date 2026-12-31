# puts the buildings of tools/crypt.py into the abbey and takes the old ones out:  ue.sh unreal/tools/place_crypt.py [col] [map=RcLook]      ("col": the collision without the old buildings too, needs crypt.py col)
import unreal, sys, os, json
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/Export/'; G = '/Game/Emberfall/'; RC = '/Game/RuinedCrypt/Environment/'; EL = unreal.EditorAssetLibrary; V = unreal.Vector; EV = unreal.EmberLevelTools
LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LS.load_level(G + 'Maps/Abbey'); J = json.load(open(R + 'crypt.json'))
OLD = [f'/World/{n}/' for n in ('riev', 'clois', 'alphage', 'olav', 'bally', 'shell', 'roof', 'mend', 'bay')]; n = 0
for a in AS.get_all_level_actors():
    l = a.get_actor_label(); c = a.get_component_by_class(unreal.StaticMeshComponent); p = c.static_mesh.get_path_name() if c and c.static_mesh else ''
    if l.startswith('crypt_') or l in ('solid_bay_col', 'pier_core') or any(o in p for o in OLD): AS.destroy_actor(a); n += 1
unreal.log(f'EMBER old things taken out {n}')
if 'col' in sys.argv:
    t = unreal.AssetImportTask(); t.filename = R + 'col.glb'; t.destination_path = G + 'Col'; t.automated = True; t.replace_existing = True; t.save = False; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    for p in EL.list_assets(G + 'Col/col'):
        m = EL.load_asset(p.split('.')[0])
        if isinstance(m, unreal.StaticMesh): m.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); m.set_editor_property('allow_cpu_access', True)
    EL.save_directory(G + 'Col', only_if_is_dirty=True)
K = {}
for b, m, l, r, s in J['pieces']: K.setdefault((b, m), []).append(unreal.Transform(V(*l), unreal.Rotator(roll=r[2], pitch=r[0], yaw=r[1]), V(*s)))
for (b, m), T in K.items():
    q = EL.load_asset(RC + m); a = EV.make_instances(q, T, [], True, 0, f'crypt_{b}_{m.split("_", 1)[1]}'); c = a.get_component_by_class(unreal.InstancedStaticMeshComponent)
    c.set_collision_profile_name('NoCollision' if b == 'door' else 'BlockAll'); c.set_editor_property('can_ever_affect_navigation', b != 'door'); c.set_editor_property('affect_dynamic_indirect_lighting', True)
cube = EL.load_asset('/Engine/BasicShapes/Cube')
for i, (b, k, o, s, y) in enumerate(J['boxes']):
    a = AS.spawn_actor_from_class(unreal.StaticMeshActor, V(o[0] * 100, o[2] * 100, o[1] * 100), unreal.Rotator(0, 0, y)); a.set_actor_label(f'crypt_{b}_{k}_{i}'); c = a.static_mesh_component; c.set_static_mesh(cube); a.set_actor_scale3d(V(s[0], s[2], s[1]))
    if k == 'slab': c.set_material(0, EL.load_asset(G + 'Mat/M_mendrock')); c.set_collision_profile_name('BlockAll')
    else: a.set_actor_hidden_in_game(True); c.set_visibility(False); c.set_collision_profile_name('BlockAllDynamic'); [c.set_editor_property(q, False) for q in ('cast_shadow', 'visible_in_ray_tracing', 'affect_distance_field_lighting', 'affect_dynamic_indirect_lighting')] # dynamic: stops bodies, not the camera
[AS.destroy_actor(x) for x in AS.get_all_level_actors() if isinstance(x, unreal.RecastNavMesh)]; unreal.log(f'EMBER crypt pieces {len(J["pieces"])} in {len(K)} heaps, boxes {len(J["boxes"])}'); LS.save_current_level()

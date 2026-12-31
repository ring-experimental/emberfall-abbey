# puts the new bay of the cloister into the abbey:  ue.sh unreal/tools/place_bay.py tex | put      (order: bay.py, seams.py, qstone.py, import_assets.py meshes bay clois, place_bay.py tex, materials.py bay, place_bay.py put)
import unreal, sys, os
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/Export/'; G = '/Game/Emberfall/'; EL = unreal.EditorAssetLibrary; C = unreal.TextureCompressionSettings
if 'tex' in sys.argv:
    L = []
    for q in ('diff', 'arm', 'nor'): t = unreal.AssetImportTask(); t.filename = f'{R}tex/T_qstone_{q}.png'; t.destination_path = G + 'Tex'; t.destination_name = 'T_qstone_' + q; t.automated = True; t.replace_existing = True; t.save = False; L.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(L)
    for q in ('diff', 'arm', 'nor'):
        t = EL.load_asset(G + 'Tex/T_qstone_' + q)
        if q != 'diff': t.set_editor_property('compression_settings', C.TC_MASKS if q == 'arm' else C.TC_NORMALMAP); t.set_editor_property('srgb', False)
        if q == 'nor': t.set_editor_property('flip_green_channel', True)
        t.set_editor_property('never_stream', True); EL.save_loaded_asset(t); unreal.log(f'EMBER tex {q} {t.blueprint_get_size_x()}')
if 'put' in sys.argv:
    LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LS.load_level(G + 'Maps/Abbey')
    for a in AS.get_all_level_actors():
        if a.get_actor_label().split('_')[0] == 'bay': AS.destroy_actor(a)
    if EL.does_asset_exist(G + 'World/bay/bay/StaticMeshes/bay'): EL.delete_asset(G + 'World/bay/bay/StaticMeshes/bay') # the single bay of the trial
    ms = [m for m in (EL.load_asset(p.split('.')[0]) for p in EL.list_assets(G + 'World/bay') if '/StaticMeshes/' in p) if isinstance(m, unreal.StaticMesh)]; old = [a for a in AS.get_all_level_actors() if a.get_actor_label() == 'clois_2'][0]
    for m in ms:
        a = AS.spawn_actor_from_class(unreal.StaticMeshActor, old.get_actor_location(), old.get_actor_rotation()); a.set_actor_label(m.get_name()); c = a.static_mesh_component; c.set_static_mesh(m); a.set_folder_path(old.get_folder_path()); c.set_mobility(old.static_mesh_component.get_editor_property('mobility'))
        c.set_material(0, EL.load_asset(G + 'Mat/M_bay')); c.set_editor_property('use_default_collision', False); c.set_collision_profile_name('NoCollision'); c.set_editor_property('can_ever_affect_navigation', False)
    t = unreal.AssetImportTask(); t.filename = R + 'bay_col.glb'; t.destination_path = G + 'Col'; t.automated = True; t.replace_existing = True; t.save = False; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]) # beside the other solids, so that build_level.py lays it too
    k = [m for m in (EL.load_asset(p.split('.')[0]) for p in EL.list_assets(G + 'Col') if 'bay_col' in p) if isinstance(m, unreal.StaticMesh)][0]; k.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); k.set_editor_property('allow_cpu_access', True); EL.save_directory(G + 'Col', only_if_is_dirty=True)
    for a in AS.get_all_level_actors():
        if a.get_actor_label() == 'solid_bay_col': AS.destroy_actor(a)
    a = AS.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0)); a.set_actor_label('solid_bay_col'); a.set_actor_hidden_in_game(True); c = a.static_mesh_component; c.set_static_mesh(k); c.set_collision_profile_name('BlockAll'); c.set_visibility(False); [c.set_editor_property(q, False) for q in ('cast_shadow', 'visible_in_ray_tracing', 'affect_distance_field_lighting', 'affect_dynamic_indirect_lighting')]; unreal.log(f'EMBER solid {k.get_name()} {a.get_actor_bounds(False)}')
    unreal.log(f'EMBER bays placed {len(ms)}: {sorted(m.get_name() for m in ms)}'); [AS.destroy_actor(x) for x in AS.get_all_level_actors() if isinstance(x, unreal.RecastNavMesh)]; LS.save_current_level() # an empty mesh of ways saved with the map would keep the game from laying its own

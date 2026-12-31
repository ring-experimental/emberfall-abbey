# takes the browser game's cliffs out of the abbey and lays the scans of tools/cliffs.json:  ue.sh unreal/tools/place_cliffs.py [col]      (after build_level.py; "col": the collision without the old rock too, needs crypt.py col)
import unreal, os, json, sys
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; G = '/Game/Emberfall/'; EL = unreal.EditorAssetLibrary; V = unreal.Vector; EV = unreal.EmberLevelTools; n = 0
AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); LS.load_level(G + 'Maps/Abbey'); OLD = [f'/{a}/{k}/' for a, l in (('Props', ('cliff1', 'cliff2', 'crag', 'crag3')), ('Cores', ('cliff2_core', 'crag_core', 'crag3_core', 'backfill')), ('World', ('mendrock',))) for k in l]
for a in AS.get_all_level_actors():
    c = a.get_component_by_class(unreal.StaticMeshComponent); p = c.static_mesh.get_path_name() if c and c.static_mesh else ''
    if a.get_actor_label().startswith('cliff_') or any(o in p for o in OLD): AS.destroy_actor(a); n += 1
unreal.log(f'EMBER old rock taken out {n}')
if 'col' in sys.argv:
    t = unreal.AssetImportTask(); t.filename = R + 'Export/col.glb'; t.destination_path = G + 'Col'; t.automated = True; t.replace_existing = True; t.save = False; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    for p in EL.list_assets(G + 'Col/col'):
        m = EL.load_asset(p.split('.')[0])
        if isinstance(m, unreal.StaticMesh): m.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); m.set_editor_property('allow_cpu_access', True)
    EL.save_directory(G + 'Col', only_if_is_dirty=True)
I = json.load(open(R + 'Export/cliffkit/info.json')); K = {}
for p in json.load(open(R + 'tools/cliffs.json')): K.setdefault(p['kind'], []).append(unreal.Transform(V(*p['loc']), unreal.Quat(*p['rot']).rotator(), V(p['scale'], p['scale'], p['scale'])))
for k, T in K.items():
    m = EL.load_asset(I[k]['path']); m.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); m.set_editor_property('allow_cpu_access', True); EL.save_loaded_asset(m, False)
    b = m.static_materials[0].material_interface.get_base_material()
    if not b.get_editor_property('used_with_instanced_static_meshes') or not b.get_editor_property('used_with_nanite'): [unreal.MaterialEditingLibrary.set_base_material_usage(b, u) if hasattr(unreal.MaterialEditingLibrary, 'set_base_material_usage') else unreal.MaterialEditingLibrary.set_material_usage(b, u) for u in (unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, unreal.MaterialUsage.MATUSAGE_NANITE)]; unreal.MaterialEditingLibrary.recompile_material(b); EL.save_loaded_asset(b, False) # else the game draws them grey
    i = m.static_materials[0].material_interface; o = i.get_editor_property('base_property_overrides'); o.set_editor_property('override_two_sided', True); o.set_editor_property('two_sided', True); i.set_editor_property('base_property_overrides', o); unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(i, 'Saturation', .72); unreal.MaterialEditingLibrary.update_material_instance(i); EL.save_loaded_asset(i, False) # most are open at the back
    for p in EL.list_assets(os.path.dirname(os.path.dirname(I[k]['path'])) + '/Textures'): # colour and relief stay 4K, the rest need not: the pool holds 1000 MB
        t = EL.load_asset(p.split('.')[0])
        if isinstance(t, unreal.Texture2D) and t.get_name().rsplit('_', 1)[-1] in ('ORM', 'H', 'F') and t.get_editor_property('max_texture_size') != 2048: t.set_editor_property('max_texture_size', 2048); EL.save_loaded_asset(t, False)
    c = EV.make_instances(m, T, [], True, 0, 'cliff_' + k).get_component_by_class(unreal.InstancedStaticMeshComponent); c.set_collision_profile_name('BlockAll'); c.set_editor_property('can_ever_affect_navigation', True); c.set_editor_property('affect_dynamic_indirect_lighting', True)
[AS.destroy_actor(x) for x in AS.get_all_level_actors() if isinstance(x, unreal.RecastNavMesh)] # made when the map was opened, empty: saved with it, it would keep the game from laying its own
unreal.log(f'EMBER cliffs {sum(map(len, K.values()))}'); LS.save_current_level()

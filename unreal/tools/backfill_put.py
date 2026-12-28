# lays Export/cores/backfill.glb (tools/backfill.py) into the abbey:  sh unreal/tools/ue.sh unreal/tools/backfill_put.py      (build_level.py runs it too)
import unreal, os
R_ = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; E_ = unreal.EditorAssetLibrary; own = 'MAP' not in globals(); D_ = '/Game/Emberfall/Cores/backfill'; A_ = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if own: unreal.EditorLoadingAndSavingUtils.load_map('/Game/Emberfall/Maps/Abbey')
for a in A_.get_all_level_actors():
    if a.get_actor_label().startswith('backfill'): A_.destroy_actor(a)
t = unreal.AssetImportTask(); t.filename = R_ + 'Export/cores/backfill.glb'; t.destination_path = D_; t.automated = True; t.replace_existing = True; t.save = False; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
for m in [unreal.load_asset(p.split('.')[0]) for p in E_.list_assets(D_) if '/StaticMeshes/' in p]:
    m.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); m.set_editor_property('allow_cpu_access', True); a = A_.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0)); c = a.static_mesh_component; c.set_static_mesh(m); c.set_material(0, unreal.load_asset('/Game/Emberfall/Mat/M_backfill')); c.set_collision_profile_name('BlockAll'); c.set_editor_property('can_ever_affect_navigation', False); a.set_actor_label('backfill'); b = m.get_bounding_box(); unreal.log(f'EM backfill {b.min} {b.max}')
E_.save_directory(D_, only_if_is_dirty=False)
if own: [A_.destroy_actor(a) for a in A_.get_all_level_actors() if isinstance(a, unreal.RecastNavMesh)] # made when the map was opened and still empty: saved with it, it would keep the game from laying its own
if own: unreal.EditorLoadingAndSavingUtils.save_map(unreal.EditorLevelLibrary.get_editor_world(), '/Game/Emberfall/Maps/Abbey'); unreal.log('EM backfill laid')

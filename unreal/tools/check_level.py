import unreal
unreal.EditorLoadingAndSavingUtils.load_map('/Game/Emberfall/Maps/Abbey')
n=0
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if a.get_name()=='StaticMeshActor_43' or (isinstance(a,unreal.StaticMeshActor) and 'col' in a.get_actor_label().lower() and n<3):
        n+=1; c=a.static_mesh_component; m=c.static_mesh; b=m.get_editor_property('body_setup'); o,e=a.get_actor_bounds(False)
        unreal.log(f"EM {a.get_name()} {a.get_actor_label()} {m.get_path_name()} nav {c.get_editor_property('can_ever_affect_navigation')} data {m.get_editor_property('has_navigation_data')} trace {b.get_editor_property('collision_trace_flag')} col {c.get_collision_enabled()} prof {c.get_collision_profile_name()} at {o.to_tuple()} ext {e.to_tuple()}")
    if isinstance(a,(unreal.RecastNavMesh,unreal.NavMeshBoundsVolume)): unreal.log(f'EM nav {a.get_name()} {a.get_actor_bounds(False)[0].to_tuple()} {a.get_actor_bounds(False)[1].to_tuple()}')

bad=[c for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() for c in a.get_components_by_class(unreal.StaticMeshComponent) if c.get_collision_enabled()!=unreal.CollisionEnabled.NO_COLLISION and '/Col/' not in c.static_mesh.get_path_name()]
unreal.log(f"EM solid but not of the collision set: {len(bad)} {sorted({c.static_mesh.get_name() for c in bad})[:12]}")

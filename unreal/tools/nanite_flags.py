# tools/ue.sh unreal/tools/nanite_flags.py : before every package, and after materials were made anew. The editor quietly switches on what a material is used for; a packaged game cannot, and draws the grey default in its place
import unreal
EL = unreal.EditorAssetLibrary; B = unreal.BlendMode; LEAVE = {'M_melt', 'M_slab', 'M_gob'} # these are kept off it on purpose (mat_deep.py)
def base(m):
    while isinstance(m, unreal.MaterialInstance): m = m.get_editor_property('parent')
    return m
L = {base(EL.load_asset(p)) for d in ('/Game/Emberfall/Mat', '/Game/Emberfall/Wake', '/Game/Fab/Megascans/3D') for p in EL.list_assets(d) if EL.find_asset_data(p).asset_class_path.asset_name in ('Material', 'MaterialInstanceConstant')}
for m in L:
    if not m or not m.get_path_name().startswith('/Game/') or m.get_name() in LEAVE or m.get_editor_property('blend_mode') not in (B.BLEND_OPAQUE, B.BLEND_MASKED): continue
    f = [q for q in ('used_with_nanite', 'used_with_instanced_static_meshes') if not m.get_editor_property(q)]
    if f: [m.set_editor_property(q, True) for q in f]; unreal.MaterialEditingLibrary.recompile_material(m); unreal.log(f'EMBER flags {m.get_name()} {len(f)} saved {EL.save_loaded_asset(m)}')

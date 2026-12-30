# the meshes drawn where there is no Nanite (telephones): sh unreal/tools/ue.sh unreal/tools/coarse.py [Stages/belfry ...]
# left to itself the engine keeps so little of a wall piece that stairs become ramps and railings vanish. Run it after stage.py; the feet use meshes of their own (_col)
import unreal, sys
EL = unreal.EditorAssetLibrary; T = unreal.NaniteFallbackTarget; ES = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.StaticMeshEditorSubsystem()
def coarse(d, whole=4000, err=.12):
    n = was = now = 0
    for p in EL.list_assets('/Game/Emberfall/' + d):
        if '/StaticMeshes/' not in p or '_col/' in p: continue
        m = unreal.load_asset(p.split('.')[0])
        if not isinstance(m, unreal.StaticMesh): continue
        s = m.get_editor_property('nanite_settings')
        if not s.enabled: continue
        a = unreal.EditorAssetLibrary.find_asset_data(p).get_tag_value('NaniteTriangles'); full = float(a or 0); was += m.get_num_triangles(0)
        s.set_editor_property('fallback_target', T.PERCENT_TRIANGLES if full <= whole else T.RELATIVE_ERROR); s.set_editor_property('fallback_percent_triangles', 1.0); s.set_editor_property('fallback_relative_error', 1.0 if full <= whole else err)
        m.set_editor_property('nanite_settings', s); n += 1; now += m.get_num_triangles(0); EL.save_loaded_asset(m, False)
    unreal.log(f'EMBER coarse {d}: {n} meshes, {was} triangles before, {now} now')
for d in sys.argv[1:] or ('Stages/belfry', 'Stages/cradle', 'Stages/cruise', 'Kit'): coarse(d)

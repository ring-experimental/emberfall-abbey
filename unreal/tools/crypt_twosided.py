# The scanned pieces are shells, some open at the back or at a broken end: from there one looked right through them. Draws every material of theirs in the abbey from both sides:  ue.sh unreal/tools/crypt_twosided.py [off]
import unreal, os, sys, json
EL = unreal.EditorAssetLibrary; RC = '/Game/RuinedCrypt/Environment/'; on = 'off' not in sys.argv
J = json.load(open(os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/Export/crypt.json')); S = {}
for q in {p[1] for p in J['pieces']}:
    for s in EL.load_asset(RC + q).static_materials:
        if s.material_interface: S[s.material_interface.get_path_name()] = s.material_interface
n = 0; bases = set()
for m in S.values():
    if isinstance(m, unreal.MaterialInstanceConstant):
        o = m.get_editor_property('base_property_overrides'); o.set_editor_property('override_two_sided', on); o.set_editor_property('two_sided', on); m.set_editor_property('base_property_overrides', o); unreal.MaterialEditingLibrary.update_material_instance(m); EL.save_loaded_asset(m, False); n += 1; bases.add(m.get_base_material().get_name())
    else: unreal.log(f'EMBER not an instance: {m.get_path_name()}')
unreal.log(f'EMBER two-sided {on}: {n} of {len(S)} materials, over {bases}')

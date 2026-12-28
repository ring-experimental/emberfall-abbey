# the ribbon of NS_SlashTrail_Basic_Loop (Fab, "Slash Trail FX") is red by its material; here it becomes the glint of steel. Run again after a fresh download of the pack
import unreal
ML = unreal.MaterialEditingLibrary; p = '/Game/SlashTrail_SoftTofu/Material/SlashTrail/Instances/MI_SlashTrail_Distort_'; m = unreal.load_asset(p)
ML.set_material_instance_vector_parameter_value(m, 'emissive color', unreal.LinearColor(26, 21, 15, 1)); ML.update_material_instance(m); unreal.EditorAssetLibrary.save_loaded_asset(m, False); unreal.log(f"EM trail {ML.get_material_instance_vector_parameter_value(m, 'emissive color').to_tuple()}")

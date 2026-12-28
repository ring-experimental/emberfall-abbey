# M_backdbg: paints the inside of open shells magenta, for "run.sh -EmTour -EmBack" (see holes.py)
import unreal
ML = unreal.MaterialEditingLibrary; EL = unreal.EditorAssetLibrary; p = '/Game/Emberfall/Mat/M_backdbg'
if EL.does_asset_exist(p): EL.delete_asset(p)
m = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_backdbg', '/Game/Emberfall/Mat', unreal.Material, unreal.MaterialFactoryNew())
for a, v in dict(two_sided=True, used_with_nanite=True, used_with_instanced_static_meshes=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT).items(): m.set_editor_property(a, v)
s = ML.create_material_expression(m, unreal.MaterialExpressionTwoSidedSign, -500, 0); c = ML.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0); i = unreal.CustomInput(); i.set_editor_property('input_name', 'S'); c.set_editor_property('inputs', [i]); c.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3); c.set_editor_property('code', 'return S<0?float3(.6,0,.6):float3(.05,.09,.05);')
unreal.log(f"EM {ML.connect_material_expressions(s, '', c, 'S')} {ML.connect_material_property(c, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)}"); ML.recompile_material(m); EL.save_asset(p)
B = lambda n: [f"{x.get_name()} {[round(v) for v in (x.get_bounding_box().max - x.get_bounding_box().min).to_tuple()]} min {[round(v) for v in x.get_bounding_box().min.to_tuple()]}" for x in (unreal.load_asset(q.split('.')[0]) for q in EL.list_assets('/Game/Emberfall/Props/' + n)) if isinstance(x, unreal.StaticMesh)]
for n in ('cliff1', 'cliff2', 'crag', 'crag3', 'rocksB', 'rocksC', 'mossrock', 'mossrock2', 'boulderA', 'boulderB'): unreal.log(f'EM {n} {B(n)}')

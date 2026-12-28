# single pictures of Export/tex into the game:  sh unreal/tools/ue.sh unreal/tools/tex_add.py T_peel_diff ...
import unreal, sys, os
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/Export/tex/'; G = '/Game/Emberfall/Tex'; EL = unreal.EditorAssetLibrary; C = unreal.TextureCompressionSettings; T = []
for n in sys.argv[1:]: t = unreal.AssetImportTask(); t.filename = R + n + '.png'; t.destination_path = G; t.destination_name = n; t.automated = True; t.replace_existing = True; t.save = False; T.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(T)
for n in sys.argv[1:]:
    t = EL.load_asset(f'{G}/{n}'); t.set_editor_property('never_stream', True)
    if n.endswith('_arm'): t.set_editor_property('compression_settings', C.TC_MASKS); t.set_editor_property('srgb', False)
    elif n.endswith('_nor'): t.set_editor_property('compression_settings', C.TC_NORMALMAP); t.set_editor_property('srgb', False); t.set_editor_property('flip_green_channel', True)
    else: t.set_editor_property('compression_settings', C.TC_BC7)
    EL.save_loaded_asset(t); unreal.log(f'EM picture {n} {t.blueprint_get_size_x()}')

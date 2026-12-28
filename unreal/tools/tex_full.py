# pictures laid by the place in the world, and those of the characters, always whole:  sh unreal/tools/ue.sh unreal/tools/tex_full.py
import unreal
EL = unreal.EditorAssetLibrary; n = 0
for d in ('/Game/Emberfall/Tex', '/Game/Emberfall/Chars'):
    for p in EL.list_assets(d):
        t = EL.load_asset(p.split('.')[0])
        if isinstance(t, unreal.Texture2D) and not t.get_editor_property('never_stream'): t.set_editor_property('never_stream', True); EL.save_loaded_asset(t); n += 1
unreal.log(f'EM {n} pictures are always whole now')

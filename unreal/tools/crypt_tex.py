# the scans of Ruined Crypt carry a colour and a normal map of 4096 for every 2.5 m of wall: more than the streaming pool (1000 MB) holds in the church. The normals are kept at 2048, the colours stay.   ue.sh unreal/tools/crypt_tex.py [4096 to undo]
import unreal, sys
S = int(sys.argv[1]) if len(sys.argv) > 1 and sys.argv[1].isdigit() else 2048; EL = unreal.EditorAssetLibrary; n = 0
for p in EL.list_assets('/Game/RuinedCrypt/Environment'):
    if not p.split('.')[0].endswith('_n'): continue
    t = EL.load_asset(p.split('.')[0])
    if isinstance(t, unreal.Texture2D) and t.get_editor_property('max_texture_size') != S: t.set_editor_property('max_texture_size', S); EL.save_loaded_asset(t); n += 1
unreal.log(f'EMBER normals at most {S}: {n}')

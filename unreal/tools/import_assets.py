# Export/* -> /Game/Emberfall. Parts are independent:  meshes [only names] | tex | audio      (world/riev: first smooth_scan.py)
import unreal, sys, os, json
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/Export/'; G = '/Game/Emberfall/'
AT = unreal.AssetToolsHelpers.get_asset_tools(); EL = unreal.EditorAssetLibrary; what = sys.argv[1:] or ['meshes', 'tex', 'audio']
def task(f, dst, name=''):
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = dst; t.destination_name = name; t.automated = True; t.replace_existing = True; t.save = False; return t
only = [w for w in what if w not in ('meshes', 'tex', 'audio')]
if 'meshes' in what:
    for d in ('props', 'weapons', 'world'):
        for f in sorted(os.listdir(R + d)):
            if not f.endswith('.glb'): continue
            n = f[:-4]; dst = f'{G}{d.capitalize()}/{n}'; q = f'{R}{d}/smooth/{f}'
            if only and n not in only: continue
            AT.import_asset_tasks([task(q if os.path.exists(q) else R + d + '/' + f, dst)]); L = [EL.load_asset(p) for p in EL.list_assets(dst)]; M = [a for a in L if isinstance(a, unreal.StaticMesh)]
            for m in M:
                b = m.get_bounding_box()
                if d != 'weapons': s = m.get_editor_property('nanite_settings'); s.enabled = True; s.keep_percent_triangles = .4 if n == 'bay' else 1.; m.set_editor_property('nanite_settings', s) # the new masonry is cut finer than it needs on flat faces
                unreal.log(f'EMBER {d}/{n} {m.get_name()} min {[round(v) for v in b.min.to_tuple()]} max {[round(v) for v in b.max.to_tuple()]} mats {len(m.static_materials)}')
            EL.save_directory(dst, only_if_is_dirty=True)
if 'tex' in what:
    T = []
    for d in ('tex', 'worldtex', 'sky'):
        for f in sorted(os.listdir(R + d)): T.append(task(R + d + '/' + f, G + 'Tex', os.path.splitext(f)[0]))
    AT.import_asset_tasks(T); C = unreal.TextureCompressionSettings
    for p in EL.list_assets(G + 'Tex'):
        t = EL.load_asset(p); n = t.get_name()
        if not isinstance(t, unreal.Texture2D): continue
        if n.endswith('_arm') or n == 'T_splat': t.set_editor_property('compression_settings', C.TC_MASKS); t.set_editor_property('srgb', False)
        elif n.endswith('_nor'): t.set_editor_property('compression_settings', C.TC_NORMALMAP); t.set_editor_property('srgb', False); t.set_editor_property('flip_green_channel', True)
        elif n.endswith('_nrm'): t.set_editor_property('compression_settings', C.TC_BC7); t.set_editor_property('srgb', False)
        t.set_editor_property('never_stream', True) # the grain is laid by the place in the world: the streamer cannot tell its size and leaves 32 pixels of 2048
        unreal.log(f'EMBER tex {n} {t.blueprint_get_size_x()} {t.get_editor_property("compression_settings")}')
    EL.save_directory(G + 'Tex', only_if_is_dirty=True)
for w in what:
    if w.startswith('audio:'): AT.import_asset_tasks([task(R + 'audio/' + f, G + 'Audio', 'S_' + f[:-4]) for f in sorted(os.listdir(R + 'audio')) if f.startswith(w[6:]) and f.endswith('.ogg')]); EL.save_directory(G + 'Audio', only_if_is_dirty=True) # only some: audio:splash
if 'audio' in what:
    AT.import_asset_tasks([task(R + 'audio/' + f, G + 'Audio', 'S_' + f[:-4]) for f in sorted(os.listdir(R + 'audio')) if f.endswith('.ogg')]); L = EL.list_assets(G + 'Audio')
    for p in L:
        a = EL.load_asset(p)
        if a.get_name().startswith(('S_mus', 'S_amb')): a.set_editor_property('looping', True)
    EL.save_directory(G + 'Audio', only_if_is_dirty=True); unreal.log(f'EMBER audio {len(L)}')

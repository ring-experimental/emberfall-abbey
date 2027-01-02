# one prop out of many parts: joined, thinned, with one material of three pictures (colour, normal, ORM)
#   blender -b -P tools/prop_bake.py -- <out folder> <job.json>      job: [[name, file, triangles, picture edge, {"yaw":0,"tip":0 (round x, before the yaw),"scale":1,"skip":["part of a name"],"only":[".." or "=whole name"],"leaf":1 (keeps the holes of its pictures),"drop":["material"],"panel":[picture,width,height],"cut":["x",from,to] (only the loose parts whose middle lies there, metres from its low end),"tex":{"part of a material's name":{"C","N","R","M","A": picture beside "dir","col":[r,g,b],"rough","metal"}}}], ..]
import bpy, bmesh, re, sys, os, json, math, time
from mathutils import Matrix, Vector
OUT, JOB = sys.argv[sys.argv.index('--') + 1:][:2]; os.makedirs(OUT, exist_ok=True); C = bpy.context
def paint(m, q, d): # a material out of loose pictures: many of these files come without theirs
    m.use_nodes = True; t = m.node_tree; t.nodes.clear(); u = t.nodes.new('ShaderNodeOutputMaterial'); p = t.nodes.new('ShaderNodeBsdfPrincipled'); t.links.new(p.outputs[0], u.inputs[0]); p.inputs['Base Color'].default_value = (*q.get('col', (.8, .8, .8)), 1); p.inputs['Roughness'].default_value = q.get('rough', .5); p.inputs['Metallic'].default_value = q.get('metal', 0)
    for k, n in (('C', 'Base Color'), ('R', 'Roughness'), ('M', 'Metallic'), ('A', 'Alpha'), ('N', 'Normal')):
        if k not in q: continue
        i = t.nodes.new('ShaderNodeTexImage'); i.image = bpy.data.images.load(f'{d}/{q[k]}', check_existing=True); own = k == 'A' and q.get('C') == q[k]
        if k != 'C' and not own: i.image.colorspace_settings.name = 'Non-Color'
        if k == 'N': w = t.nodes.new('ShaderNodeNormalMap'); w.uv_map = 'src'; t.links.new(i.outputs[0], w.inputs[1]); t.links.new(w.outputs[0], p.inputs[n])
        else: t.links.new(i.outputs[1 if own else 0], p.inputs[n])
def rows(o): return [o.matrix_world @ Vector(c) for c in o.bound_box]
def make(name, src, budget, edge, opt):
    T0 = time.time(); bpy.ops.wm.read_factory_settings(use_empty=True); S = C.scene
    for src in [src] if isinstance(src, str) else src:
        e = src.lower().rsplit('.', 1)[1]; bpy.ops.import_scene.gltf(filepath=src) if e in ('glb', 'gltf') else bpy.ops.import_scene.fbx(filepath=src) if e == 'fbx' else bpy.ops.wm.obj_import(filepath=src)
    if 'panel' in opt: # a picture for a frame: a flat sheet in its middle, looking along -y
        C.view_layer.update(); b = [v for o in S.objects if o.type == 'MESH' for v in rows(o)]; c = [(min(v[i] for v in b) + max(v[i] for v in b)) / 2 for i in range(3)]; f, w, h = opt['panel']; bpy.ops.mesh.primitive_plane_add(size=1, location=c, rotation=(math.pi / 2, 0, 0)); o = C.object; o.scale = (w, h, 1); m = bpy.data.materials.new('panel'); paint(m, {'C': os.path.basename(f), 'rough': .35}, os.path.dirname(f)); o.data.materials.append(m); C.view_layer.update()
    M = []; lod = sorted({x for o in S.objects if o.type == 'MESH' for x in re.findall(r'_lod\d', o.name.lower())}); plain = any(o.type == 'MESH' and '_lod' not in o.name.lower() and 'billboard' not in o.name.lower() for o in S.objects)
    for o in list(S.objects):
        n = o.name.lower()
        if o.type != 'MESH' or o.hide_render or any(w in n for w in ('ucx_', 'collider', 'collision', *(lod if plain else lod[1:]), 'billboard', *[s.lower() for s in opt.get('skip', [])])) or opt.get('only') and not any(w[1:].lower() == n if w[0] == '=' else w.lower() in n for w in opt['only']): continue
        M.append(o)
    bpy.ops.object.select_all(action='DESELECT')
    for o in M:
        o.hide_set(False); o.select_set(True)
        if o.data.users > 1: o.data = o.data.copy()
        C.view_layer.objects.active = o
        for m in list(o.modifiers):
            if m.type != 'ARMATURE': bpy.ops.object.modifier_apply(modifier=m.name)
        L = o.data.uv_layers # the first picture coordinates of every part get one name: a join would else drop them
        if L: L[0].name = 'src'; [L.remove(q) for q in list(L)[1:]]
        else: L.new(name='src')
        A = o.data.color_attributes; a = A[0] if A else A.new('vc', 'FLOAT_COLOR', 'CORNER') # some parts are tinted by their points: the others get white
        if len(A) and a.name != 'vc': a.name = 'vc'
        elif a.name == 'vc' and not o.get('tinted'): a.data.foreach_set('color', [1.] * (4 * len(a.data)))
        [A.remove(A[n]) for n in [q.name for q in A if q.name != 'vc']]
    for o in M: w = o.matrix_world.copy(); o.parent = None; o.matrix_world = w
    C.view_layer.objects.active = M[0]
    if len(M) > 1: bpy.ops.object.join()
    o = C.view_layer.objects.active; o.name = o.data.name = name; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    if 'tip' in opt: o.data.transform(Matrix.Rotation(math.radians(opt['tip']), 4, 'X'))
    o.data.transform(Matrix.Rotation(math.radians(opt.get('yaw', 0)), 4, 'Z') @ Matrix.Scale(opt.get('scale', 1), 4));
    if not any(s.material for s in o.material_slots): o.data.materials.clear(); o.data.materials.append(bpy.data.materials.new('plain'))
    for i, s in enumerate(o.material_slots):
        for k, q in opt.get('tex', {}).items():
            if s.material and k.lower() in s.material.name.lower(): paint(s.material, q, opt['dir'])
    bm = bmesh.new(); bm.from_mesh(o.data); gone = {i for i, s in enumerate(o.material_slots) if s.material and any(k.lower() in s.material.name.lower() for k in opt.get('drop', []))}
    if gone: bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.material_index in gone], context='FACES')
    if 'cut' in opt:
        ax = 'xyz'.index(opt['cut'][0]); low = min(v.co[ax] for v in bm.verts); seen = set(); out = []
        for v in bm.verts:
            if v in seen: continue
            L = [v]; seen.add(v)
            for w in L:
                for e in w.link_edges:
                    h = e.other_vert(w)
                    if h not in seen: seen.add(h); L.append(h)
            c = [w.co[ax] - low for w in L]
            if not opt['cut'][1] <= (min(c) + max(c)) / 2 <= opt['cut'][2]: out += L
        bmesh.ops.delete(bm, geom=out, context='VERTS')
    bm.to_mesh(o.data); bm.free(); o.data.update(); b = [v.co for v in o.data.vertices]; lo = [min(v[i] for v in b) for i in range(3)]; hi = [max(v[i] for v in b) for i in range(3)]
    o.data.transform(Matrix.Translation((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))); o.data.update(); was = sum(len(p.vertices) - 2 for p in o.data.polygons)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=.00005); bpy.ops.object.mode_set(mode='OBJECT'); now = sum(len(p.vertices) - 2 for p in o.data.polygons)
    if now > budget and not opt.get('leaf'): d = o.modifiers.new('d', 'DECIMATE'); d.ratio = budget / now; d.use_collapse_triangulate = True; bpy.ops.object.modifier_apply(modifier='d')
    U = o.data.uv_layers; U.new(name='bake'); U.active = U['bake']; bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=.0015, correct_aspect=True, scale_to_bounds=False); bpy.ops.object.mode_set(mode='OBJECT'); U['src'].active_render = True
    S.render.engine = 'CYCLES'; S.cycles.samples = 1; S.cycles.use_denoising = False; P = C.preferences.addons['cycles'].preferences
    if os.environ.get('GPU'): # quicker while nothing else fills the card
     try: P.compute_device_type = 'OPTIX'; P.get_devices(); [setattr(d, 'use', d.type == 'OPTIX') for d in P.devices]; S.cycles.device = 'GPU'
     except Exception: pass
    img = {k: bpy.data.images.new(f'{name}_{k}', edge, edge, alpha=False, is_data=k != 'C') for k in 'CNRMAL'}; mats = [s.material for s in o.material_slots if s.material]; K = []
    if not mats: m = bpy.data.materials.new('plain'); m.use_nodes = True; o.data.materials.append(m); mats = [m]
    for m in set(mats):
        m.use_nodes = True; t = m.node_tree; p = next((n for n in t.nodes if n.type == 'BSDF_PRINCIPLED'), None); u = next((n for n in t.nodes if n.type == 'OUTPUT_MATERIAL' and n.is_active_output), None) or t.nodes.new('ShaderNodeOutputMaterial')
        if not p: p = t.nodes.new('ShaderNodeBsdfPrincipled'); t.links.new(p.outputs[0], u.inputs[0])
        for n in t.nodes: # the pictures were mapped with the first coordinates
            if n.type == 'TEX_IMAGE' and not n.inputs[0].is_linked: q = t.nodes.new('ShaderNodeUVMap'); q.uv_map = 'src'; t.links.new(q.outputs[0], n.inputs[0])
            if n.type == 'UVMAP': n.uv_map = 'src'
            if n.type == 'VERTEX_COLOR': n.layer_name = 'vc'
            if n.type == 'ATTRIBUTE' and n.attribute_type == 'GEOMETRY': n.attribute_name = 'vc'
        k = t.nodes.new('ShaderNodeTexImage'); t.nodes.active = k; [setattr(n, 'select', n == k) for n in t.nodes]; em = t.nodes.new('ShaderNodeEmission'); K.append((t, p, u, k, em))
    def bake(ch, kind, sock=None):
        for t, p, u, k, em in K:
            k.image = img[ch]
            if sock:
                q = p.inputs[sock]; [t.links.remove(l) for l in list(em.inputs[0].links)]
                if q.is_linked: t.links.new(q.links[0].from_socket, em.inputs[0])
                else: v = q.default_value; em.inputs[0].default_value = tuple(v) if hasattr(v, '__len__') else (v, v, v, 1)
                t.links.new(em.outputs[0], u.inputs[0])
            else: t.links.new(p.outputs[0], u.inputs[0])
        bpy.ops.object.bake(type=kind, margin=max(4, edge // 128), use_clear=True)
    bake('C', 'EMIT', 'Base Color'); bake('R', 'EMIT', 'Roughness'); bake('M', 'EMIT', 'Metallic'); leaf = opt.get('leaf'); leaf and bake('L', 'EMIT', 'Alpha'); bake('N', 'NORMAL'); S.cycles.samples = 24; bake('A', 'AO')
    import numpy as np
    def px(k): a = np.empty(edge * edge * 4, np.float32); img[k].pixels.foreach_get(a); return a.reshape(-1, 4)
    a, r, q = px('A'), px('R'), px('M'); orm = np.ones_like(a); orm[:, 0] = a[:, 0]; orm[:, 1] = r[:, 0]; orm[:, 2] = q[:, 0]; I = bpy.data.images.new(f'{name}_ORM', edge, edge, alpha=False, is_data=True); I.pixels.foreach_set(orm.ravel())
    if leaf: c = px('C'); c[:, 3] = px('L')[:, 0]; q2 = bpy.data.images.new(f'{name}_CA', edge, edge, alpha=True); q2.alpha_mode = 'CHANNEL_PACKED'; q2.pixels.foreach_set(c.ravel()); img['C'] = q2
    for k, i in (('C', img['C']), ('N', img['N']), ('ORM', I)): i.filepath_raw = f'{OUT}/T_{name}_{k}.png'; i.file_format = 'PNG'; i.save()
    [o.data.color_attributes.remove(q) for q in list(o.data.color_attributes)]; U = o.data.uv_layers; U.remove(U['src']); f = bpy.data.materials.new('prop'); o.data.materials.clear(); o.data.materials.append(f)
    for p in o.data.polygons: p.material_index = 0
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.export_scene.gltf(filepath=f'{OUT}/{name}.glb', use_selection=True, export_yup=True, export_tangents=True, export_materials='EXPORT')
    b = rows(o); d = [max(v[i] for v in b) - min(v[i] for v in b) for i in range(3)]; print('BAKED', name, 'triangles', was, '->', sum(len(p.vertices) - 2 for p in o.data.polygons), 'size', [round(x, 2) for x in d], f'colour {px("C")[:, :3].mean():.2f} metal {q[:, 0].mean():.2f} rough {r[:, 0].mean():.2f}', f'{time.time() - T0:.0f}s', flush=True)
for row in json.load(open(JOB, encoding='utf8')):
    try: make(*row)
    except Exception as e: import traceback; print('FAILED', row[0], repr(e)[:200], traceback.format_exc()[-300:].replace('\n', ' '), flush=True)

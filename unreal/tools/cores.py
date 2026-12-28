# blender -b -P unreal/tools/cores.py -- cliff2 crag3 ... : scanned cliffs are fronts only. Builds for each a closed body of rock that follows the back of the shell -> Export/cores/<name>_core.glb
import bpy, sys, os, math, numpy as np
from mathutils import Vector, noise; from mathutils.bvhtree import BVHTree
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/Export/'; G = .3
for n in sys.argv[sys.argv.index('--') + 1:]:
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'{R}props/{n}.glb'); V, F, ny = [], [], 0
    for o in bpy.data.objects:
        if o.type != 'MESH': continue
        m, w = o.data, o.matrix_world; k = len(V); V += [w @ v.co for v in m.vertices]; m.calc_loop_triangles(); F += [[k + i for i in t.vertices] for t in m.loop_triangles]; ny += sum((w.to_3x3() @ p.normal).y * p.area for p in m.polygons)
    s = -1 if ny > 0 else 1; T = BVHTree.FromPolygons(V, F); lo = [min(v[i] for v in V) for i in range(3)]; hi = [max(v[i] for v in V) for i in range(3)]; nx, nz = int((hi[0] - lo[0]) / G) + 3, int((hi[2] - lo[2]) / G) + 3; Y = np.full((nx, nz), np.nan)
    for i in range(nx):
        for j in range(nz): # looking from behind, what is the first thing met
            h = T.ray_cast(Vector((lo[0] + (i - 1) * G, s * 100, lo[2] + (j - 1) * G)), Vector((0, -s, 0)))[0]
            if h: Y[i, j] = h.y * s
    on = ~np.isnan(Y); near = lambda a, f: f.reduce([np.roll(np.roll(a, i, 0), j, 1) for i in (-1, 0, 1) for j in (-1, 0, 1)])
    c = on
    for _ in range(3): c = near(c, np.logical_or)
    for _ in range(3): c = near(c, np.logical_and)
    on = on | c; Z = np.where(np.isnan(Y), -1e9, Y)
    for _ in range(12): Z = np.where((Z < -1e8) & on, near(Z, np.maximum), Z)
    d = np.zeros_like(Z); e = on.copy()
    for _ in range(12): d += e; e = near(e, np.logical_and); e[0] = e[-1] = False; e[:, 0] = e[:, -1] = False
    B = np.where(on, Z, 0)
    for _ in range(10): W = sum(np.roll(np.roll(on * 1., i, 0), j, 1) for i in (-1, 0, 1) for j in (-1, 0, 1)); B = np.where(on, np.maximum(Z, sum(np.roll(np.roll(B * on, i, 0), j, 1) for i in (-1, 0, 1) for j in (-1, 0, 1)) / np.maximum(1, W)), 0)
    vs, fs, ix = [], [], {}
    def vert(i, j, b):
        if (i, j, b) not in ix:
            x, z = lo[0] + (i - 1) * G, lo[2] + (j - 1) * G; q = [(a, c) for a in (i - 1, i) for c in (j - 1, j) if 0 <= a < nx and 0 <= c < nz and on[a, c]]; t = min(d[a, c] for a, c in q); full = len(q) == 4; p = Vector((x * .35, z * .35, 3)); nn = noise.fractal(p, .9, 2.1, 5) ; r = 1 - abs(noise.noise(p * 1.7)) * 2
            y = max(B[a, c] for a, c in q) + .06 + min(1, t / 7) ** .6 * (1.5 + .9 * nn + .5 * r) * (1 if full else 0) if b else min(Z[a, c] for a, c in q) - .02
            ix[i, j, b] = len(vs); vs.append((x + .12 * noise.noise(p * 5), y * s, z + .12 * noise.noise(p * 5 + Vector((9, 0, 0)))))
        return ix[i, j, b]
    for i in range(nx):
        for j in range(nz):
            if not on[i, j]: continue
            C = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]; fs.append([vert(*q, 1) for q in C]); fs.append([vert(*q, 0) for q in C[::-1]])
            for a, (q, r) in enumerate(zip(C, C[1:] + C[:1])):
                k = [(i, j - 1), (i + 1, j), (i, j + 1), (i - 1, j)][a]
                if not (0 <= k[0] < nx and 0 <= k[1] < nz and on[k]): fs.append([vert(*q, 0), vert(*r, 0), vert(*r, 1), vert(*q, 1)])
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    m = bpy.data.meshes.new(n + '_core'); m.from_pydata(vs, [], fs); m.update(); o = bpy.data.objects.new(n + '_core', m); bpy.context.collection.objects.link(o); bpy.context.view_layer.objects.active = o; o.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.object.mode_set(mode='OBJECT')
    import bmesh; q = bmesh.new(); q.from_mesh(m); vol = q.calc_volume(signed=True); q.free()
    if vol < 0: m.flip_normals()
    q = o.modifiers.new('s', 'SUBSURF'); q.levels = 1; bpy.ops.object.modifier_apply(modifier='s'); m = o.data
    for v in m.vertices: v.co += v.normal * .10 * noise.fractal(v.co * 1.6, .8, 2.2, 4)
    for p in m.polygons: p.use_smooth = True
    bpy.ops.export_scene.gltf(filepath=f'{R}cores/{n}_core.glb', use_selection=True, export_materials='NONE'); print('CORE', n, 'back towards', s, 'tris', len(m.polygons) * 2, 'cells', int(on.sum()), 'of', nx * nz)

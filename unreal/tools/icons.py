# blender.exe -b -P unreal/tools/icons.py [-- name ...] : the little pictures of the bag -> Emberfall/Data/icons/<name>.png (256, no ground). Weapons are the models themselves; what is worn or carried in a pocket has no model in the game and is made here
import bpy, math, os, sys, random
from mathutils import Vector as V, Matrix, noise
R = os.path.normpath(os.path.dirname(os.path.abspath(__file__)) + '/..'); OUT = R + '/Emberfall/Content/Emberfall/Data/icons/'; os.makedirs(OUT, exist_ok=True); W = R + '/Export/weapons/'
WEAPONS = 'rustsword estoc falchion mace bastard maul lordblade hammer shortsword odranmaul obsidian hotmaul fang'.split(); ask = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.samples = 48; s.cycles.use_denoising = True; s.render.film_transparent = True; s.render.resolution_x = s.render.resolution_y = 256; s.render.image_settings.color_mode = 'RGBA'; s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'
    try: p = bpy.context.preferences.addons['cycles'].preferences; p.compute_device_type = 'OPTIX'; p.get_devices(); [setattr(d, 'use', True) for d in p.devices]; s.cycles.device = 'GPU'
    except Exception as e: print('ICONS on the processor', e)
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.20, .17, .15, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 1.8
    for at, size, e, c in (((-3, -4, 5), 2.5, 420, (1, .86, .70)), ((4, -1, 1.5), 1.2, 260, (1, .45, .18)), ((-4, 2, 0), 2, 160, (.55, .68, 1)), ((0, -6, 0), 4, 130, (1, .95, .88))):
        l = bpy.data.lights.new('l', 'AREA'); l.size = size; l.energy = e * 2.2; l.color = c; o = bpy.data.objects.new('l', l); s.collection.objects.link(o); o.location = at; o.rotation_euler = (-V(at)).to_track_quat('-Z', 'Y').to_euler()
    c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = 2.16; o = bpy.data.objects.new('c', c); s.collection.objects.link(o); o.location = (0, -8, 0); o.rotation_euler = (math.pi / 2, 0, 0); s.camera = o; return s
def mat(c, m=0, r=.5, glow=None, glass=0, rough=0, n=8):
    k = bpy.data.materials.new('m'); k.use_nodes = True; t = k.node_tree; b = t.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (*c, 1); b.inputs['Metallic'].default_value = m; b.inputs['Roughness'].default_value = r; b.inputs['Transmission Weight'].default_value = glass
    if glow: b.inputs['Emission Color'].default_value = (*glow[0], 1); b.inputs['Emission Strength'].default_value = glow[1] * .28
    if rough: # wear: spots in the colour and small dents
        q = t.nodes.new('ShaderNodeTexNoise'); q.inputs['Scale'].default_value = n; q.inputs['Detail'].default_value = 8; x = t.nodes.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.inputs[6].default_value = (*[v * .28 for v in c], 1); x.inputs[7].default_value = (*c, 1); p = t.nodes.new('ShaderNodeValToRGB'); p.color_ramp.elements[0].position = .38; p.color_ramp.elements[1].position = .62; t.links.new(q.outputs[0], p.inputs[0]); t.links.new(p.outputs[0], x.inputs[0]); t.links.new(x.outputs[2], b.inputs['Base Color']); u = t.nodes.new('ShaderNodeBump'); u.inputs['Strength'].default_value = rough; u.inputs['Distance'].default_value = .05; t.links.new(q.outputs[0], u.inputs['Height']); t.links.new(u.outputs[0], b.inputs['Normal'])
    return k
def mesh(v, f, m, smooth=True):
    d = bpy.data.meshes.new('x'); d.from_pydata(v, [], f); d.update(); o = bpy.data.objects.new('x', d); bpy.context.scene.collection.objects.link(o); d.materials.append(m); [setattr(p, 'use_smooth', smooth) for p in d.polygons]; return o
def ball(at, r, m, k=3, bump=0, n=2, smooth=True, s=(1, 1, 1)):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=k, radius=1); o = bpy.context.object
    for q in o.data.vertices: d = 1 + bump * noise.fractal(q.co * n + V(at) * 3, 1, 2, 5); q.co = V([q.co[i] * r * d * s[i] for i in range(3)])
    o.location = at; o.data.materials.append(m); [setattr(p, 'use_smooth', smooth) for p in o.data.polygons]; return o
def lathe(P, m, turn=1, n=64, thick=0): # P: radius, height from below
    v = []; f = []; e = n + (turn < 1)
    for i in range(e): a = i / n * math.tau * turn; v += [(r * math.cos(a), r * math.sin(a), z) for r, z in P]
    k = len(P)
    for i in range(n):
        for j in range(k - 1): a, b = i * k, (i + 1) % e * k; f.append((a + j, b + j, b + j + 1, a + j + 1))
    o = mesh(v, f, m)
    if thick: q = o.modifiers.new('s', 'SOLIDIFY'); q.thickness = thick
    return o
def tube(P, r, m, closed=False): # a round rod along points; r may be a list
    c = bpy.data.curves.new('c', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = 1; c.bevel_resolution = 4; c.use_fill_caps = True; s = c.splines.new('POLY'); s.points.add(len(P) - 1); s.use_cyclic_u = closed; s.use_smooth = True
    for i, p in enumerate(P): s.points[i].co = (*p, 1); s.points[i].radius = r[i] if isinstance(r, list) else r
    o = bpy.data.objects.new('c', c); bpy.context.scene.collection.objects.link(o); c.materials.append(m); return o
def ring(at, R0, r, m, n=48, up=(0, 1, 0), wave=0, k=0): q = V(up).to_track_quat('Z', 'Y'); return tube([V(at) + q @ V((R0 * math.cos(i / n * math.tau), R0 * math.sin(i / n * math.tau), 0)) for i in range(n)], [r * (1 + wave * math.cos(i / n * math.tau * k)) for i in range(n)], m, True)
iron = lambda: mat((.20, .19, .19), 1, .42, rough=.5); brass = lambda: mat((.72, .46, .17), 1, .30, rough=.3, n=5); silver = lambda: mat((.66, .66, .70), 1, .24, rough=.2, n=5); ember = lambda s=9: mat((.02, .01, .01), 0, .6, ((1, .22, .03), s))
def cord(z0=.55, w=.34, c=(.16, .09, .05)): tube([(w * math.sin(a) * (1 - .35 * abs(a) / 3.2), .05 * math.sin(a), z0 + .42 * (1 - math.cos(a)) / 2) for a in [i * math.tau / 24 - math.pi for i in range(25)]], .028, mat(c, 0, .9))
def flow(m, hot, k=3.2): # stone, and fire in its cracks
    t = m.node_tree; b = t.nodes['Principled BSDF']; q = t.nodes.new('ShaderNodeTexVoronoi'); q.feature = 'DISTANCE_TO_EDGE'; q.inputs['Scale'].default_value = k; p = t.nodes.new('ShaderNodeValToRGB'); p.color_ramp.elements[0].color = (1, 1, 1, 1); p.color_ramp.elements[1].color = (0, 0, 0, 1); p.color_ramp.elements[0].position = .015; p.color_ramp.elements[1].position = .085; x = t.nodes.new('ShaderNodeMath'); x.operation = 'MULTIPLY'; x.inputs[1].default_value = hot[1] * .16; c = t.nodes.new('ShaderNodeTexCoord'); t.links.new(c.outputs['Object'], q.inputs['Vector']); t.links.new(q.outputs[0], p.inputs[0]); t.links.new(p.outputs[0], x.inputs[0]); t.links.new(x.outputs[0], b.inputs['Emission Strength']); b.inputs['Emission Color'].default_value = (*hot[0], 1); return m
def t_ember():
    w = mat((.13, .055, .03), 0, .35, rough=.3); n = 22
    for i in range(n): a = i / n * math.tau + math.pi / n; ball((.56 * math.cos(a), 0, .26 + .60 * math.sin(a)), .085, w if i % 6 else ember(6), 3)
    tube([(0, 0, -.34), (0, 0, -.95)], .055, brass()); tube([(-.2, 0, -.55), (.2, 0, -.55)], .055, brass()); ball((0, -.05, -.55), .07, ember(10))
def t_saint():
    P = [(0, -.85)] + [(.50 * math.sin(t * math.pi) ** .8 * (1 - t) ** .55 * 1.35, -.85 + 1.35 * t) for t in [i / 24 for i in range(1, 24)]] + [(.02, .5)]; lathe(P, mat((.55, .80, 1), 0, .04, ((.25, .5, 1), .25), .92)); ball((0, 0, -.42), .16, mat((.8, .9, 1), 0, .2, ((.5, .75, 1), 5))); lathe([(.0, .62), (.1, .6), (.15, .5), (.2, .36), (.19, .30), (.1, .42)], silver()); ring((0, 0, .68), .09, .025, silver()); cord(.58, .3, (.3, .3, .34))
def t_iron():
    i = iron(); lathe([(0, -.1), (.60, -.1), (.72, -.06), (.74, 0), (.72, .06), (.64, .1), (.58, .05), (0, .05)], i).rotation_euler = (math.pi / 2, 0, 0)
    for a in range(8): ball((.66 * math.cos(a * math.pi / 4 + .39), -.09, .66 * math.sin(a * math.pi / 4 + .39)), .05, mat((.42, .40, .38), 1, .3))
    for P in ([(0, -.1, -.42), (0, -.1, .42)], [(-.3, -.1, .12), (.3, -.1, .12)]): tube(P, .075, mat((.45, .42, .40), 1, .35, rough=.3))
def t_zeal():
    for a, x in ((-.5, -.1), (0, 0), (.45, .12)):
        q = Matrix.Rotation(a, 3, 'Y'); tube([q @ V((x + .05 * math.sin(t * 5), -abs(a) * .2, .8 - 1.65 * t)) for t in [i / 12 for i in range(13)]], [.085 * (1 - i / 12) ** .7 + .006 for i in range(13)], mat((.30, .20, .15), 1, .45, rough=.6)); o = lathe([(0, .0), (.17, 0), (.19, .05), (.12, .12), (0, .14)], iron(), n=7); o.matrix_world = Matrix.Translation(q @ V((x, -abs(a) * .2, .78))) @ q.to_4x4()
    for z in (.10, .02, -.06): ring((0, -.05, z), .22, .035, mat((.35, .05, .03), 0, .8), up=(0, .2, 1))
def t_feather():
    m = mat((.72, .68, .62), 0, .65); d = mat((.20, .16, .14), 0, .7); S = lambda t: V((-.42 + .78 * t + .22 * math.sin(t * 2.6), 0, -.85 + 1.68 * t)); tube([S(i / 20) for i in range(21)], [.030 * (1 - i / 21) + .005 for i in range(21)], mat((.85, .78, .62), 0, .4)); random.seed(4)
    for i in range(230):
        t = .2 + .8 * i / 230; L = .36 * math.sin(min(1, (t - .17) * 1.35) * math.pi) ** .55 * (1.0 if t < .75 else 1.05) + .04; D = (S(t + .01) - S(t)).normalized()
        for s in (-1, 1):
            N = V((-D.z, 0, D.x)) * s; g = .0 if random.random() < .93 else .05; P = [S(t) + N * L * q * (1 if s < 0 else .72) + D * (.30 * L / .36 * q ** 1.5 + g) + V((0, -.05 * math.sin(q * 3), 0)) for q in (0, .3, .6, .85, 1)]; tube(P, [.011, .011, .010, .008, .003], d if t > .80 or i % 29 < 3 else m)
def t_toll():
    b = brass(); lathe([(0, -.9), (.05, -.82), (.34, -.30), (.40, -.18), (.38, -.10), (.30, -.05), (.12, .02), (.10, .12), (0, .13)], b); ring((0, 0, -.2), .395, .03, iron(), up=(0, 0, 1)); [ring((0, 0, .22 + i * .17), .085, .027, iron(), up=(0, 1, 0) if i % 2 else (1, .35, 0)) for i in range(5)]
def t_rubber():
    m = mat((.035, .035, .04), 0, .38, rough=.15, n=14); s = mat((.10, .055, .03), 0, .7); n = 28; v = []; f = []; K = 20
    for i in range(K + 1): # slices from the heel to the toe
        t = i / K; x = -.82 + 1.62 * t; w = .27 * (1 - (2 * t - 1) ** 6) ** .5 * (1 - .22 * math.exp(-((t - .38) / .16) ** 2)) + .004; h = (.62 if t < .30 else .62 - .36 * min(1, (t - .30) / .36)) * (1 - max(0, (t - .82) / .18) ** 2.2 * .85) * (1 - max(0, (.06 - t) / .06) ** 2 * .3)
        for j in range(n): a = j / n * math.tau; c, q = math.cos(a), math.sin(a); v.append((x, w * (abs(c) ** .7) * (1 if c > 0 else -1), -.42 + h / 2 + h / 2 * (abs(q) ** .6) * (1 if q > 0 else -1)))
    for i in range(K): f += [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for j in range(n)]
    f += [tuple(range(n))[::-1], tuple(range(K * n, K * n + n))]; o = mesh(v, f, m); so = [(x * 1.05, y * 1.12, z) for x, y, _ in [v[i * n + j] for i in range(K + 1) for j in (0,)] + [v[i * n + n // 2] for i in range(K, -1, -1)] for z in (0,)]; k = len(so); u = mesh([(x, y, -.53) for x, y, _ in so] + [(x, y, -.40) for x, y, _ in so], [tuple(range(k))[::-1], tuple(range(k, 2 * k))] + [(i, (i + 1) % k, k + (i + 1) % k, k + i) for i in range(k)], s, False); c = lathe([(.19, 0), (.235, .0), (.25, .05), (.235, .10), (.19, .10), (.16, -.02), (0, -.03)], mat((.05, .05, .055), 0, .5)); c.scale = (1.28, 1, 1); c.location = (-.53, 0, .17); ring((-.53, -.0, .27), .25, .03, s, up=(0, 0, 1)).scale = (1.0, 1, 1)
    e = bpy.data.objects.new('e', None); bpy.context.scene.collection.objects.link(e); [setattr(q, 'parent', e) for q in (o, u, c, bpy.context.scene.collection.objects[-2])]; e.rotation_euler = (.42, 0, .55)
def t_halo():
    g = mat((.95, .62, .22), 1, .18); ring((0, 0, -.12), .52, .085, g, 72); ring((0, -.03, -.12), .44, .02, ember(5), 72)
    lathe([(0, -.06), (.2, -.06), (.23, 0), (.2, .06), (0, .06)], mat((.01, .01, .012), .3, .15)).matrix_world = Matrix.Translation((0, -.1, .48)) @ Matrix.Rotation(math.pi / 2, 4, 'X'); ring((0, -.12, .48), .235, .028, mat((1, .6, .2), 0, .3, ((1, .55, .16), 9)), 48)
    for i in range(16): a = i / 16 * math.tau; d = V((math.cos(a), 0, math.sin(a))); tube([V((0, -.1, .48)) + d * .26, V((0, -.1, .48)) + d * (.44 if i % 2 else .36)], [.032, .002], g)
def t_baton():
    o = lathe([(0, -.02), (.50, -.02), (.58, -.06), (.68, -.05), (.72, .02), (.68, .09), (0, .09)], brass(), n=96); o.rotation_euler = (math.pi / 2 - .0, 0, 0); ring((0, -.03, 0), .50, .02, brass(), 64); m = mat((.95, .70, .30), 1, .22)
    tube([(.12, -.07, .34), (.12, -.07, -.24)], .035, m); tube([(.12, -.07, .34), (.25, -.07, .22), (.30, -.07, .06), (.24, -.07, -.04)], [.045, .04, .03, .01], m); ball((.01, -.07, -.26), .14, m, s=(1, .5, .75)); [tube([(-.46 + .0 * i, -.05, -.18 + i * .11), (-.18, -.05, -.18 + i * .11)], .012, m) for i in range(4)]
def t_echo():
    b = silver(); ball((0, 0, -.15), .55, b, 4); ring((0, 0, -.13), .56, .045, b, up=(0, 0, 1)); k = mat((.005, .005, .005), 0, .9); tube([(0, -.50, -.36), (0, -.43, -.52), (0, -.28, -.63)], .035, k); ball((0, -.51, -.33), .075, k); ring((0, 0, .50), .13, .04, b); cord(.58, .28, (.35, .07, .05))
def t_slag(): ball((0, 0, 0), .74, flow(mat((.022, .019, .02), 0, .55, rough=1), ((1, .16, .02), 7), 2.3), 6, .55, 1.3)
def t_bellows(): ring((0, 0, 0), .56, .20, mat((.28, .13, .06), 0, .55, rough=.3), 360, wave=.17, k=30); [ring((.56 * math.cos(a), 0, .56 * math.sin(a)), .225, .04, brass(), up=(-math.sin(a), 0, math.cos(a))) for a in (.5, 2.6, 4.7)]
def t_scale():
    def one(x, y, z, s, a):
        v = []; f = []; n = 24
        for i in range(n + 1):
            t = i / n; w = .50 * math.sin(min(1, .12 + t * .95) * math.pi) ** .62 * (1 if t < .5 else 1 - .25 * (t - .5))
            for j in range(n + 1): u = j / n * 2 - 1; v.append((w * u, -.20 * (1 - u * u) * math.sin(t * 2.6 + .4) - .06 * math.exp(-(u / .08) ** 2) + .012 * math.sin(t * 60), .8 - 1.62 * t - .10 * (u * u) * (1 - 2 * t)))
        for i in range(n): f += [(i * (n + 1) + j, i * (n + 1) + j + 1, (i + 1) * (n + 1) + j + 1, (i + 1) * (n + 1) + j) for j in range(n)]
        o = mesh(v, f, mat((.34, .035, .02), .75, .26, rough=.45, n=9)); o.modifiers.new('s', 'SOLIDIFY').thickness = .05; o.location = (x, y, z); o.scale = (s, s, s); o.rotation_euler = (0, a, 0)
    one(0, 0, 0, 1.05, .0); one(-.40, .22, .22, .72, .5); one(.40, .22, .22, .72, -.5)
CUP = [(0, -.86), (.36, -.86), (.38, -.81), (.30, -.76), (.10, -.66), (.07, -.48), (.13, -.40), (.13, -.34), (.07, -.27), (.08, -.16), (.30, -.04), (.46, .18), (.50, .48), (.52, .72), (.49, .72), (.46, .48), (.42, .20), (.27, .02), (0, -.06)]
def cup(m, c, stones): lathe(CUP, m); o = lathe([(0, .52), (.455, .52)], mat(c, 0, .2, (c, 7))); ring((0, 0, .68), .51, .03, m, up=(0, 0, 1)); ring((0, 0, .1), .415, .022, m, up=(0, 0, 1)); [ball((.47 * math.sin(a), -.47 * math.cos(a), .30), .06, mat(c, 0, .1, (c, stones))) for a in (-.9, -.3, .3, .9)]; e = bpy.data.objects.new('e', None); bpy.context.scene.collection.objects.link(e); [setattr(q, 'parent', e) for q in bpy.context.scene.collection.objects if q.type in ('MESH', 'CURVE')]; e.rotation_euler = (.38, .1, 0)
def i_flask(): cup(brass(), (1, .22, .03), 3)
def i_flaskfp(): cup(silver(), (.06, .28, 1), 3)
def i_stone(): o = ball((0, 0, 0), .78, mat((.07, .07, .08), .55, .32, rough=.5, n=6), 2, .9, 1.1, False); o.scale = (1, .8, .85); ball((.42, -.45, -.48), .24, mat((.10, .10, .115), .55, .3, rough=.5), 1, .8, 1.5, False)
def i_emberA(): ball((0, 0, 0), .66, flow(mat((.05, .022, .012), 0, .7, rough=.8), ((1, .30, .05), 34), 1.9), 5, .45, 1.6)
def i_emberB(): ball((0, 0, -.05), .66, flow(mat((.06, .05, .028), 0, .9, rough=1), ((1, .50, .08), 20), 2.8), 5, .7, 1.2); [ball((.60 * math.cos(a), -.30, -.55 + .10 * math.sin(a * 3)), .13, mat((.07, .05, .03), 0, .95, rough=1), 2, .8, 2, False) for a in (.4, 1.3, 2.2, 3.0)]
def i_shard(): o = lathe(CUP[11:16], brass(), .22, 20, .03); o.scale = (2.1, 2.1, 2.1); o.location = (-.45, .6, -.9); o.rotation_euler = (.1, -.45, -2.0); o.modifiers.new('b', 'BEVEL').width = .01; ball((.02, -.35, -.05), .07, ember(8))
def i_letter():
    p = mat((.66, .55, .38), 0, .85, rough=.25, n=4); e = bpy.data.objects.new('e', None); bpy.context.scene.collection.objects.link(e); L = [mesh([(-.78, 0, -.5), (.78, .0, -.5), (.78, .02, .5), (-.78, .02, .5)], [(0, 1, 2, 3)], p, False), mesh([(-.78, -.02, .5), (.78, -.02, .5), (.02, -.09, -.10)], [(0, 1, 2)], mat((.74, .63, .45), 0, .85, rough=.25, n=4), False), mesh([(-.78, -.015, -.5), (.78, -.015, -.5), (0, -.05, .06)], [(0, 1, 2)], mat((.60, .49, .33), 0, .85, rough=.25, n=4), False), ball((.02, -.13, -.08), .17, mat((.42, .02, .015), 0, .3), 4, .22, 2, True, (1, .35, 1))]; [setattr(q, 'parent', e) for q in L]; e.rotation_euler = (0, .28, .12); [q.modifiers.new('s', 'SOLIDIFY') for q in L[:3]]
def model(n):
    bpy.ops.import_scene.gltf(filepath=W + n + '.glb'); O = [o for o in bpy.context.scene.objects if o.type == 'MESH']; bpy.context.view_layer.update(); P = [o.matrix_world @ v.co for o in O for v in o.data.vertices]; lo = [min(p[i] for p in P) for i in range(3)]; hi = [max(p[i] for p in P) for i in range(3)]; s = [hi[i] - lo[i] for i in range(3)]; a = s.index(max(s)); t = s.index(min(s)); X = V([i == a for i in range(3)]) * (1 if hi[a] > -lo[a] else -1); Y = V([i == t for i in range(3)]); b = V([(lo[i] + hi[i]) / 2 for i in range(3)])
    if n == 'shield': M = Matrix((Y.cross(X), Y, X)); k = 1.9 / s[a]; Q = Matrix.Rotation(-.35, 3, 'Z') @ M
    else: M = Matrix((Y.cross(X), Y, X)); w = sorted(s)[1]; k = 2.0 / ((s[a] + w * 1.45) * .7071); Q = Matrix.Rotation(math.pi / 4, 3, 'Y')
    T = (Q @ Matrix.Diagonal((1.0 if n == 'shield' else 1.45, 1, 1)) * k @ (Matrix.Identity(3) if n == 'shield' else M)).to_4x4() @ Matrix.Translation(-b) # a little broader than it is: a blade is a hair in so small a picture
    for o in [o for o in bpy.context.scene.objects if not o.parent and o.type in ('MESH', 'EMPTY')]: o.matrix_world = T @ o.matrix_world
J = {n: (lambda n=n: model(n)) for n in WEAPONS + ['shield']}; J.update({k[2:]: f for k, f in list(globals().items()) if k[:2] in ('t_', 'i_') and callable(f)})
J = {n: f for n, f in J.items() if n not in WEAPONS or os.path.exists(W + n + '.glb')}
for n in [n for n in ask or J if n in J]: s = clear(); J[n](); s.view_settings.exposure = {'falchion': 1.3, 'maul': 1.5, 'rustsword': .9, 'bastard': .5, 'shortsword': .5, 'lordblade': .4}.get(n, 0); s.render.filepath = OUT + n + '.png'; bpy.ops.render.render(write_still=True); print('ICONS', n, flush=True)
for n in [n for n in ask or WEAPONS if n in WEAPONS and n not in J]: # four weapons are put together by the browser version, which has taken their pictures already
    i = bpy.data.images.load(f'{R}/../public/assets/ui/icon_{n}.webp'); i.scale(256, 256); i.filepath_raw = OUT + n + '.png'; i.file_format = 'PNG'; i.save(); print('ICONS', n)

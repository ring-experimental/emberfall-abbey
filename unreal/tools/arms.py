# What the people of the liner carry: made here, nothing is loaded but the pictures of rust and planks (Poly Haven, CC0) and the arm of the mannequin.
#   <Blender> -b --factory-startup -P unreal/tools/arms.py            -> Export/weapons/<name>.glb, then import_assets.py meshes <names> and materials.py prop
# As every weapon: the grip at 0, the head up, the edge along x, metres. The reach of the weapon it stands in for is kept (FEmData::WeaponLen).
import bpy, os, math, sys
from mathutils import Vector, Matrix
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')).replace('\\', '/') + '/'; D = bpy.data; V = Vector; O = bpy.ops
bpy.ops.wm.read_factory_settings(use_empty=True); IM = {}
def pic(f, crop=None, data=False):
    if f not in IM:
        i = D.images.load(R + 'Export/tex/' + f + '.png'); i.scale(512, 512)
        if data: i.colorspace_settings.name = 'Non-Color'
        i.pack(); IM[f] = i
    return IM[f]
def stuff(name, tex, rgb, rough, metal, orm=True):
    m = D.materials.new(name); m.use_nodes = True; N, K = m.node_tree.nodes, m.node_tree.links; b = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); t = N.new('ShaderNodeTexImage'); t.image = pic(tex + '_diff'); x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; x.inputs[7].default_value = (*rgb, 1); K.new(t.outputs[0], x.inputs[6]); K.new(x.outputs[2], b.inputs['Base Color'])
    n = N.new('ShaderNodeTexImage'); n.image = pic(tex + '_nor', data=True); q = N.new('ShaderNodeNormalMap'); K.new(n.outputs[0], q.inputs['Color']); K.new(q.outputs[0], b.inputs['Normal']); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
    if orm: a = N.new('ShaderNodeTexImage'); a.image = pic(tex + '_arm', data=True); s = N.new('ShaderNodeSeparateColor'); K.new(a.outputs[0], s.inputs[0]); K.new(s.outputs[1], b.inputs['Roughness']); K.new(s.outputs[2], b.inputs['Metallic'])
    return m
RUST = stuff('rust', 'T_peel', (.75, .72, .7), .6, 1); STEEL = stuff('steel', 'T_wallpaint', (.42, .43, .45), .34, 1, False); BRASS = stuff('brass', 'T_wallpaint', (1, .62, .26), .3, 1, False); WOOD = stuff('wood', 'T_deck', (.55, .5, .48), .7, 0); ROPE = stuff('rope', 'T_dry', (.8, .72, .6), .95, 0, False); BLACK = stuff('black', 'T_wallpaint', (.05, .05, .055), .5, 0, False); IVORY = stuff('ivory', 'T_wallpaint', (1, .95, .84), .35, 0, False); GLASS = stuff('glass', 'T_wallpaint', (.06, .1, .1), .08, 0, False); FLAME = stuff('flame', 'T_wallpaint', (1, .8, .4), .4, 0, False); RED = stuff('red', 'T_peel', (1, .3, .24), .6, 0)
P = []
def fin(m, bev=0, smooth=True):
    o = bpy.context.object; o.data.materials.clear(); o.data.materials.append(m)
    if bev: b = o.modifiers.new('b', 'BEVEL'); b.width = bev; b.segments = 2; b.limit_method = 'ANGLE'; O.object.modifier_apply(modifier='b')
    if smooth: O.object.shade_smooth_by_angle(angle=.7)
    P.append(o); return o
def rod(a, b, r, m, r2=None, n=16, bev=0): a, b = V(a), V(b); O.mesh.primitive_cone_add(vertices=n, radius1=r, radius2=r if r2 is None else r2, depth=(b - a).length, location=(a + b) / 2, rotation=(b - a).to_track_quat('Z', 'Y').to_euler()); return fin(m, bev)
def turn(prof, m, n=24): # lathe: (radius, z)
    vs = [(r * math.cos(6.28318531 * i / n), r * math.sin(6.28318531 * i / n), z) for r, z in prof for i in range(n)]; fs = [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(len(prof) - 1) for i in range(n)]; return mesh(vs, fs, m)
def mesh(vs, fs, m, bev=0): q = D.meshes.new('q'); q.from_pydata(vs, [], fs); o = D.objects.new('q', q); bpy.context.scene.collection.objects.link(o); O.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o; O.object.mode_set(mode='EDIT'); O.mesh.select_all(action='SELECT'); O.mesh.normals_make_consistent(); O.object.mode_set(mode='OBJECT'); return fin(m, bev)
def plate(pts, th, m, bev=.004): # an outline in x, z with a thickness along y
    n = len(pts); vs = [(x, s * th / 2, z) for s in (-1, 1) for x, z in pts]; return mesh(vs, [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], m, bev)
def ring(p, R_, r, m, ax=(0, 0, 1), n=32): O.mesh.primitive_torus_add(location=p, rotation=V(ax).to_track_quat('Z', 'Y').to_euler(), major_radius=R_, minor_radius=r, major_segments=n, minor_segments=10); return fin(m)
def ball(p, r, m, s=(1, 1, 1)): O.mesh.primitive_uv_sphere_add(segments=16, ring_count=10, radius=r, location=p, scale=s); return fin(m)
def box(p, s, m, bev=.005, rot=(0, 0, 0)): O.mesh.primitive_cube_add(size=1, location=p, rotation=rot, scale=s); O.object.transform_apply(location=False, rotation=False, scale=True); return fin(m, bev)
def tube(pts, r, m, taper=None, n=12):
    c = D.curves.new('c', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r; c.bevel_resolution = n // 4; c.use_fill_caps = True; s = c.splines.new('POLY'); s.points.add(len(pts) - 1)
    for i, p in enumerate(pts): s.points[i].co = (*p, 1); s.points[i].radius = taper(i / (len(pts) - 1)) if taper else 1
    o = D.objects.new('c', c); bpy.context.scene.collection.objects.link(o); O.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o; O.object.convert(target='MESH'); return fin(m)
def wound(z0, z1, r, m=ROPE, t=.006): k = int((z1 - z0) / (t * 1.75)); tube([(r * math.cos(a), r * math.sin(a), z0 + (z1 - z0) * a / (6.2832 * k)) for a in (6.2832 * i / 14 for i in range(14 * k + 1))], t, m, n=4)
def wrench(): # a boiler-room spanner
    plate([(-.028, -.17), (.028, -.17), (.024, .4), (-.024, .4)], .022, RUST); plate([(-.012, .0), (.012, .0), (.011, .38), (-.011, .38)], .032, STEEL, .002); ring((0, 0, -.2), .038, .013, RUST, (0, 1, 0)); wound(-.13, .1, .027, BLACK, .005)
    plate([(-.024, .38), (.024, .38), (.075, .44), (.125, .5), (.13, .58), (.1, .655), (.062, .66), (.05, .57), (.03, .53), (-.02, .525), (-.045, .56), (-.05, .68), (-.085, .7), (-.115, .62), (-.11, .5), (-.07, .43)], .045, RUST, .007); [rod((x, -.03, .47), (x, .03, .47), .014, STEEL, n=6) for x in (-.03, .035)]
def hatch(): # the round lid of a port, taken along
    turn([(0, -.02), (.3, -.02), (.33, -.03), (.355, -.02), (.355, .02), (.33, .035), (.3, .022), (.17, .03), (.165, .05), (.13, .05), (.125, .02), (0, .02)], RUST, 48); turn([(0, .032), (.08, .034), (.128, .028)], GLASS, 32); ring((0, 0, .045), .148, .016, BRASS); [ball((.33 * math.cos(a), .33 * math.sin(a), .03), .014, STEEL) for a in (6.2832 * i / 16 for i in range(16))]; [ball((.148 * math.cos(a), .148 * math.sin(a), .058), .011, BRASS) for a in (6.2832 * i / 8 for i in range(8))]; [rod((-.13, y, .045), (.13, y, .045), .007, BRASS, n=8) for y in (-.05, .05)]
    box((.37, 0, 0), (.07, .12, .04), RUST); rod((.4, -.09, 0), (.4, .09, 0), .016, STEEL); box((-.37, 0, .01), (.08, .05, .03), BRASS)
    for o in P: o.data.transform(o.matrix_world); o.matrix_world = Matrix(); o.data.transform(Matrix.Rotation(math.pi / 2, 4, 'X')) # its face to -y
def signallamp(): # the lamp of the signalman on a short staff
    rod((0, 0, -.16), (0, 0, .28), .015, WOOD); ball((0, 0, -.165), .024, BRASS); wound(-.09, .08, .016); turn([(0, .26), (.03, .26), (.034, .29), (.075, .305), (.08, .32), (0, .32)], BRASS); turn([(.052, .32), (.052, .5)], FLAME, 16); turn([(.08, .5), (.085, .515), (.05, .555), (.042, .6), (.05, .605), (.02, .625), (0, .625)], BRASS); ring((0, 0, .41), .07, .006, BRASS); [rod((.07 * math.cos(a), .07 * math.sin(a), .315), (.07 * math.cos(a), .07 * math.sin(a), .505), .007, BRASS, n=8) for a in (.785 + 1.5708 * i for i in range(4))]; plate([(.062, .33), (.1, .33), (.1, .49), (.062, .49)], .1, RED, .004)
def harpoon():
    rod((0, 0, -.98), (0, 0, .62), .018, WOOD); rod((0, 0, -1), (0, 0, -.9), .022, RUST, .023); wound(-.16, .16, .019); wound(.44, .6, .02); rod((0, 0, .56), (0, 0, .7), .027, RUST, .016); rod((0, 0, .68), (0, 0, 1.16), .012, STEEL)
    plate([(0, 1.37), (.02, 1.29), (.032, 1.2), (.085, 1.04), (.05, 1.07), (.014, 1.12), (-.014, 1.12), (-.05, 1.07), (-.085, 1.04), (-.032, 1.2), (-.02, 1.29)], .02, STEEL, .008); tube([(.02 + .05 * math.sin(i * .5) * min(1, i / 4), .02 * math.cos(i * .8), .5 - i * .035) for i in range(18)], .007, ROPE, n=4); ring((0, .03, .52), .025, .006, RUST, (0, 1, 0))
def anchor():
    rod((0, 0, -.27), (0, 0, .98), .034, RUST, .044, 10); ring((0, 0, -.3), .062, .014, RUST, (0, 1, 0)); rod((0, -.24, -.16), (0, .24, -.16), .02, RUST); [ball((0, y, -.16), .033, RUST) for y in (-.24, .24)]; wound(-.08, .12, .037, ROPE, .008)
    A = [(.36 * math.sin(a), 0, .62 + .38 * math.cos(a)) for a in (-1.45 + 2.9 * i / 24 for i in range(25))]; tube(A, .046, RUST, lambda t: 1 - .55 * abs(2 * t - 1) ** 2); ball((0, 0, 1.01), .058, RUST, (1, .9, .9))
    for s in (1, -1): plate([(s * .3, .8), (s * .43, .72), (s * .41, .6), (s * .355, .5), (s * .3, .62)], .15, RUST, .012)
def piston(): # what drove the ship drives the hammer
    rod((0, 0, -.3), (0, 0, .8), .03, STEEL); ball((0, 0, -.31), .05, BRASS); ring((0, 0, -.2), .034, .012, BRASS); ring((0, 0, .2), .034, .012, BRASS); turn([(0, .6), (.055, .6), (.06, .7), (.045, .76), (0, .76)], BRASS)
    L = [(0, -.29), (.13, -.29), (.145, -.275), (.145, -.24), (.13, -.23), (.13, -.2), (.145, -.19), (.145, -.15), (.115, -.14), (.115, .14), (.145, .15), (.145, .19), (.13, .2), (.13, .23), (.145, .24), (.145, .275), (.13, .29), (0, .29)]; o = turn(L, RUST, 32); o.data.transform(Matrix.Translation((0, 0, .86)) @ Matrix.Rotation(math.pi / 2, 4, 'Y')); [ring((x, 0, .86), .118, .014, BRASS, (1, 0, 0)) for x in (-.08, 0, .08)]; [rod((x, .1 * math.cos(a), .86 + .1 * math.sin(a)), (x + math.copysign(.02, x), .1 * math.cos(a), .86 + .1 * math.sin(a)), .014, STEEL, n=6) for x in (-.29, .29) for a in (6.2832 * i / 8 for i in range(8))]; rod((0, 0, .98), (0, 0, 1.05), .04, BRASS, .025)
def baton(): # of a conductor whose orchestra never stops
    turn([(0, -.17), (.018, -.168), (.03, -.13), (.032, -.08), (.024, .0), (.018, .08), (.015, .1)], BLACK); ring((0, 0, .1), .015, .006, BRASS); ring((0, 0, -.12), .031, .005, BRASS); rod((0, 0, .1), (0, 0, 1.17), .016, IVORY, .007); rod((0, 0, 1.15), (0, 0, 1.19), .007, BRASS, .002); ring((0, 0, .16), .0125, .004, BRASS)
def dollarm(): # a visitor of the shop window swings what came off another one: the hand is the head
    old = set(D.objects); O.import_scene.gltf(filepath=R + '../assets-src/fixed/f_mannequin.glb'); bpy.context.view_layer.update(); new = [o for o in D.objects if o not in old]; rig = next(o for o in new if o.type == 'ARMATURE'); J = {b.name: rig.matrix_world @ b.head_local for b in rig.data.bones}; a, h = J['LeftForeArm'], J['LeftHand']; keep = []
    for o in new:
        if o.type != 'MESH': continue
        g = {o.vertex_groups[x.group].name for v in o.data.vertices for x in v.groups if x.weight > .5}
        if g and all(n == 'LeftForeArm' or n.startswith('LeftHand') for n in g): keep.append(o)
    M = Matrix.Rotation(math.pi / 2, 4, 'Z') @ (h - a).rotation_difference(V((0, 0, 1))).to_matrix().to_4x4() @ Matrix.Translation(-a); lo = 9; hi = -9
    for o in keep: o.modifiers.clear(); w = o.matrix_world.copy(); o.parent = None; o.matrix_world = Matrix(); o.data.transform(M @ w); o.vertex_groups.clear(); z = [v.co.z for v in o.data.vertices]; lo = min(lo, min(z)); hi = max(hi, max(z)); P.append(o)
    k = .8 / (hi - lo); print('dollarm parts', len(keep), 'length', round(hi - lo, 2)); [o.data.transform(Matrix.Translation((0, 0, -.16)) @ Matrix.Diagonal((1.15, 1.15, k, 1)) @ Matrix.Translation((0, 0, -lo))) for o in keep]
    [D.objects.remove(o, do_unlink=True) for o in new if o not in keep]; rod((0, 0, -.2), (0, 0, -.12), .012, STEEL)
ALL = dict(wrench=wrench, hatch=hatch, signallamp=signallamp, harpoon=harpoon, anchor=anchor, piston=piston, baton=baton, dollarm=dollarm)
for n in ([a for a in sys.argv[sys.argv.index('--') + 1:]] if '--' in sys.argv else ALL):
    P.clear(); ALL[n](); own = {o.name for o in P if n == 'dollarm' and o.data.uv_layers and 'MannequinMat' in str([m.name for m in o.data.materials])}
    for o in P:
        if o.name in own: continue
        O.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o; O.object.transform_apply(location=True, rotation=True, scale=True); O.object.mode_set(mode='EDIT'); O.mesh.select_all(action='SELECT'); O.uv.cube_project(cube_size=.7, scale_to_bounds=False); O.object.mode_set(mode='OBJECT')
    for o in P: # one name for the layer of the picture, or joining keeps them apart
        while len(o.data.uv_layers) > 1: o.data.uv_layers.remove(o.data.uv_layers[-1])
        o.data.uv_layers[0].name = 'UV'
    O.object.select_all(action='DESELECT'); [o.select_set(True) for o in P]; bpy.context.view_layer.objects.active = P[0]; O.object.join(); o = bpy.context.object; o.name = o.data.name = n; z = [v.co for v in o.data.vertices]; print('ARM', n, 'triangles', sum(len(p.vertices) - 2 for p in o.data.polygons), [round(f(c[i] for c in z), 2) for i in range(3) for f in (min, max)], [m.name for m in o.data.materials])
    O.export_scene.gltf(filepath=R + f'Export/weapons/{n}.glb', export_format='GLB', use_selection=True, export_animations=False, export_yup=True, export_tangents=False); o.hide_render = True; o.select_set(False); o['arm'] = 1
if '--' not in sys.argv: # a look at them side by side
    sc = bpy.context.scene; sc.world = D.worlds.new('w'); sc.world.use_nodes = True; sc.world.node_tree.nodes['Background'].inputs[0].default_value = (.35, .4, .45, 1); x = 0
    for o in [o for o in D.objects if 'arm' in o]: o.hide_render = False; o.location = (x, 0, 0); o.rotation_euler = (0, 0, .5); x += .85
    c = D.objects.new('c', D.cameras.new('c')); sc.collection.objects.link(c); c.data.type = 'ORTHO'; c.data.ortho_scale = 6.9; c.location = (2.97, -6, .25); c.rotation_euler = (math.pi / 2, 0, 0); sc.camera = c; l = D.objects.new('l', D.lights.new('l', 'SUN')); l.data.energy = 4; l.rotation_euler = (.8, .3, .4); sc.collection.objects.link(l); sc.render.engine = 'BLENDER_EEVEE'; sc.render.resolution_x = 2000; sc.render.resolution_y = 760; sc.render.filepath = R + 'Export/arms.png'; O.render.render(write_still=True)

# the captain's sabre (Dragoon Officer's Sabre, ArmsMuseum, Objaverse d300828c, CC0) -> Export/weapons/harosaber.glb : hilt in the hand, blade up +Y, edge +X, metres
import bpy, glob, numpy as np
from mathutils import Matrix
Q='D:/fable-effect/maximum-quality/'; bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=Q+'assets-src/objaverse/d300828cfd274b9fa289cf4d5b1021ec.glb'); bpy.context.view_layer.update()
L=[o for o in bpy.data.objects if o.type=='MESH']
for o in L: m=o.matrix_world.copy(); o.parent=None; o.matrix_world=Matrix(); o.data=o.data.copy(); o.data.transform(m)
bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in L]; bpy.context.view_layer.objects.active=L[0]; bpy.ops.object.join(); o=L[0]; V=np.array([v.co for v in o.data.vertices]); print('SAB',V.min(0),V.max(0),[m.name for m in o.data.materials])
gx=77.; sc=.0047; x=V[:,0].copy(); bl=np.minimum(0,x-57); x=x+bl*.13; P=np.stack([-(V[:,2]-32.)*sc, -(V[:,1]-(3.2+ (84.-x)*0))*sc, -(x-gx)*sc],1)
o.data.vertices.foreach_set('co',P.ravel()); o.data.update(); o.matrix_world=Matrix(); n=sum(len(p.vertices)-2 for p in o.data.polygons); m=o.modifiers.new('d','DECIMATE'); m.ratio=12000/n; bpy.ops.object.modifier_apply(modifier='d'); o.name=o.data.name='harosaber'
import math; print('SAB det',np.linalg.det(np.array([[0,0,-1],[0,-1,0],[-1,0,0]])))
for m in o.data.materials:
    b=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'); print('SAB',m.name,[(q,b.inputs[q].links[0].from_node.type if b.inputs[q].links else [round(v,2) for v in np.atleast_1d(b.inputs[q].default_value)]) for q in ('Base Color','Metallic','Roughness','Normal')])
V=np.array([v.co for v in o.data.vertices]); print('SAB box',V.min(0),V.max(0),len(o.data.polygons)); [ (setattr(x_,'use_smooth',True)) for x_ in o.data.polygons]
for q in [x for x in bpy.data.objects if x is not o]: bpy.data.objects.remove(q)
o.select_set(True); bpy.ops.export_scene.gltf(filepath='D:/fable-effect/maximum-quality/unreal/Export/weapons/harosaber.glb',export_format='GLB',use_selection=True,export_yup=True,export_animations=False)

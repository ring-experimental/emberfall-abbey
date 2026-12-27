# blender -b --python blender/level.py : terrain + placed scans -> level.blend
import bpy,sys,os,numpy as np,math,time; from mathutils import Matrix
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,R+'/blender'); import terrain as T
t=time.time(); O=T.O; bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
H,W,M=T.build(); np.savez(O+'terrain.npz',H=H,W=W); print('TERRAIN',round(float(H.min()),1),round(float(H.max()),1),round(time.time()-t,1),'s')
n=T.N; v=np.stack([T.X,T.Y,H],-1).reshape(-1,3); i=np.arange(n*n).reshape(n,n); q=np.stack([i[:-1,:-1],i[:-1,1:],i[1:,1:],i[1:,:-1]],-1).reshape(-1,4)
me=bpy.data.meshes.new('terrain'); me.vertices.add(len(v)); me.vertices.foreach_set('co',v.ravel()); me.loops.add(q.size); me.loops.foreach_set('vertex_index',q.ravel()); me.polygons.add(len(q)); me.polygons.foreach_set('loop_start',np.arange(0,q.size,4)); me.update(calc_edges=True); me.validate()
cl=np.array([[.10,.13,.05],[.20,.15,.10],[.16,.15,.14],[.36,.30,.22]]); col=np.concatenate([W.reshape(-1,4)@cl,np.ones((n*n,1))],1).astype(np.float32); ca=me.color_attributes.new('Col','FLOAT_COLOR','POINT'); ca.data.foreach_set('color',col.ravel())
mt=bpy.data.materials.new('terrain'); mt.use_nodes=True; a=mt.node_tree.nodes.new('ShaderNodeVertexColor'); a.layer_name='Col'; bs=[x for x in mt.node_tree.nodes if x.type=='BSDF_PRINCIPLED'][0]; mt.node_tree.links.new(a.outputs[0],bs.inputs['Base Color']); bs.inputs['Roughness'].default_value=.95; me.materials.append(mt); me.shade_smooth(); ob=bpy.data.objects.new('terrain',me); sc.collection.objects.link(ob)
import detail as D, shell as S
def link(o,M): sc.collection.objects.link(o); o.data.transform(M); o.matrix_world=Matrix(); return o
stone=bpy.data.materials.new('stone'); stone.use_nodes=True; [x for x in stone.node_tree.nodes if x.type=='BSDF_PRINCIPLED'][0].inputs['Base Color'].default_value=(.13,.115,.10,1)
for name,(x,y,z,r) in T.PLACE.items():
    with bpy.data.libraries.load(O+name+'.blend') as (s,d): d.objects=[o for o in s.objects if o==name]
    M=Matrix.Translation((x,y,z))@Matrix.Rotation(math.radians(r),4,'Z')
    for o in d.objects:
        if name=='clois':
            S.cut(o)
            for q in S.shell(): q.data.materials.append(stone); link(q,M); print('SHELL',q.name,D.refine(q,.2,'rock_wall_08',.38,.08,1))
        link(o,M)
        if name=='alphage':
            import bmesh; bm=bmesh.new(); bm.from_mesh(o.data); bmesh.ops.delete(bm,geom=[f for f in bm.faces if (lambda c:-5.3<c.x<-.3 and -51.9<c.y<-49.3 and c.z<27)(f.calc_center_median())],context='FACES'); bm.to_mesh(o.data); bm.free(); print('ALPH',D.refine(o,.2,'rock_wall_08',.42,.075,1))
        if name=='olav': print('OLAV',D.refine(o,.2,'rock_wall_08',.5,.06,1))
        if name=='riev':
            import bmesh; bm=bmesh.new(); bm.from_mesh(o.data); k=[f for f in bm.faces if (lambda m:m>1.6 and f.calc_area()<m*m*.035)(max(e.calc_length() for e in f.edges))]; print('SLIVER',len(k)); bmesh.ops.delete(bm,geom=k,context='FACES'); bm.to_mesh(o.data); bm.free()
        if name=='riev': print('RIEV',D.refine(o,.24,'rock_wall_08',.38,.1,2,near=(30.5,.13,.17)),round(time.time()-t,1))
        if name=='bally': print('BALLY',D.refine(o,.3,'medieval_blocks_05',.3,.06,1))
bpy.ops.wm.save_as_mainfile(filepath=O+'level.blend',compress=False); print('LEVEL',round(time.time()-t,1),'s')

# blender -b --python blender/prep.py -- <name> : scan -> metre space (origin = footprint centre, z=0 ground level), ground raster, cleaned + decimated mesh, object-space normal bake
import bpy, sys, math, numpy as np, os, time, bmesh
from mathutils import Vector, Matrix, Euler
from mathutils.bvhtree import BVHTree
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); O=R+'/blender/out/'
# s scale, rot euler deg applied first, crop = (x0,x1,y0,y1) in raw units, tris target, bake size
C={
 'alphage':dict(f='6979d7da',s=1.12,crop=(-9.6,11.2,-9.4,3.6),tris=360000,bake=4096,win=4.5),
 'riev':dict(f='680de202',s=3.0,crop=(-13.6,12.6,-16.3,21.6),tris=0,bake=0,win=9),
 'clois':dict(f='001972f4',s=1.36,crop=None,tris=0,bake=0,win=0),
 'olav':dict(f='3a6c7c34',s=1.3,crop=(-11.4,8.0,-3.3,11.9),tris=300000,bake=4096,win=4),
 'bally':dict(f='26ea562f',s=3.4,crop=None,tris=0,bake=0,win=15),
 'corner':dict(f='69f43512',s=1.0,crop=None,tris=300000,bake=4096,win=0),
 'hrus':dict(f='3debc29c',s=70,rot=(-34,0,0),crop=None,tris=180000,bake=0,win=0),
}
name=sys.argv[sys.argv.index('--')+1]; c=C[name]; T=time.time()
import glob
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=glob.glob(R+'/assets-src/objaverse/'+c['f']+'*.glb')[0],merge_vertices=True)
ms=[o for o in bpy.context.scene.objects if o.type=='MESH']
for o in ms:
    o.data.transform(o.matrix_world); o.parent=None; o.matrix_world=Matrix()
bpy.ops.object.select_all(action='DESELECT')
for o in ms: o.select_set(True)
bpy.context.view_layer.objects.active=ms[0]
if len(ms)>1: bpy.ops.object.join()
ob=bpy.context.view_layer.objects.active; ob.name=name; me=ob.data
for o in list(bpy.data.objects):
    if o!=ob: bpy.data.objects.remove(o)
if 'rot' in c: me.transform(Euler([math.radians(a) for a in c['rot']]).to_matrix().to_4x4())
def co(): a=np.empty(len(me.vertices)*3,np.float32); me.vertices.foreach_get('co',a); return a.reshape(-1,3)
if c['crop']:
    x0,x1,y0,y1=c['crop']; v=co(); out=(v[:,0]<x0)|(v[:,0]>x1)|(v[:,1]<y0)|(v[:,1]>y1); bm=bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table(); bmesh.ops.delete(bm,geom=[bm.verts[i] for i in np.nonzero(out)[0]],context='VERTS'); bm.to_mesh(me); bm.free()
v=co(); lo,hi=v.min(0),v.max(0); ctr=(lo+hi)/2; me.transform(Matrix.Scale(c['s'],4)@Matrix.Translation((-ctr[0],-ctr[1],0))); v=co(); lo,hi=v.min(0),v.max(0)
# ground raster by casting down
def box_min(a,r):
    for ax in (0,1):
        b=a.copy()
        for k in range(1,r+1):
            for sg in (1,-1):
                q=np.roll(a,k*sg,ax); 
                if ax==0: q[(slice(0,k) if sg>0 else slice(-k,None)),:]=np.inf
                else: q[:,(slice(0,k) if sg>0 else slice(-k,None))]=np.inf
                b=np.minimum(b,q)
        a=b
    return a
def blur(a,s):
    r=int(s*3)+1; k=np.exp(-.5*(np.arange(-r,r+1)/s)**2); k/=k.sum()
    for ax in (0,1): a=np.apply_along_axis(lambda m:np.convolve(np.pad(m,r,mode='edge'),k,'valid'),ax,a)
    return a
base=0.
if c['f'] not in ('001972f4','3debc29c','69f43512'):
    bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=.004); bm.to_mesh(me); bm.free(); v=co()
if c['win']:
    g=.4; nx,ny=int((hi[0]-lo[0])/g),int((hi[1]-lo[1])/g); bvh=BVHTree.FromObject(ob,bpy.context.evaluated_depsgraph_get()); H=np.full((ny,nx),np.inf); N=np.zeros((ny,nx))
    for j in range(ny):
        for i in range(nx):
            h=bvh.ray_cast(Vector((lo[0]+(i+.5)*g,lo[1]+(j+.5)*g,hi[2]+5)),Vector((0,0,-1)))
            # walk down through roofs/vaults to the lowest upward surface
            k=0; z=None
            while h[0] is not None and k<6:
                if h[1].z>.2: z=h[0].z; N[j,i]=h[1].z
                h=bvh.ray_cast(h[0]-Vector((0,0,.05)),Vector((0,0,-1))); k+=1
            if z is not None: H[j,i]=z
    # slab undersides: use the first hit when the lowest is the slab floor
    m=box_min(H,int(c['win']/g/2)); m2=np.where(np.isfinite(m),m,np.nan); fin=np.isfinite(H); isg=fin&(H<m+.28+.12*c['win']*.5)&(N>.75)
    w=blur(isg.astype(float),2.2); z=blur(np.where(isg,H,0),2.2); G=np.where(w>1e-3,z/np.maximum(w,1e-3),np.nan)
    for _ in range(60):
        bad=~np.isfinite(G)
        if not bad.any(): break
        f=np.where(bad,0,G); ww=blur((~bad).astype(float),3); zz=blur(f,3); G=np.where(bad&(ww>1e-4),zz/np.maximum(ww,1e-4),G)
    base=float(np.median(G)); G-=base; me.transform(Matrix.Translation((0,0,-base))); v=co()
    np.savez(O+name+'_ground.npz',G=G.astype(np.float32),isg=isg,fin=fin,x0=lo[0],y0=lo[1],g=g)
    # drop the scan's own ground
    P=len(me.polygons); cen=np.empty(P*3,np.float32); me.polygons.foreach_get('center',cen); cen=cen.reshape(-1,3); nor=np.empty(P*3,np.float32); me.polygons.foreach_get('normal',nor); nor=nor.reshape(-1,3)
    ii=np.clip(((cen[:,0]-lo[0])/g).astype(int),0,nx-1); jj=np.clip(((cen[:,1]-lo[1])/g).astype(int),0,ny-1); gz=G[jj,ii]; dz=cen[:,2]-gz
    edge=np.minimum(np.minimum(cen[:,0]-lo[0],hi[0]-cen[:,0]),np.minimum(cen[:,1]-lo[1],hi[1]-cen[:,1])); kill=((dz<.16)&(nor[:,2]>.55))|(dz<-.35)|((edge<1.6)&(dz<1.2))|((dz<.6)&(nor[:,2]>.93)&(name in('riev','bally'))); bm=bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table(); bmesh.ops.delete(bm,geom=[bm.faces[i] for i in np.nonzero(kill)[0]],context='FACES'); bmesh.ops.delete(bm,geom=[q for q in bm.verts if not q.link_faces],context='VERTS')
    # remove small floating islands
    bm.verts.ensure_lookup_table(); seen=np.zeros(len(bm.verts),bool); rm=[]
    for vv in bm.verts:
        if seen[vv.index]: continue
        st=[vv]; seen[vv.index]=True; isl=[]
        while st:
            q=st.pop(); isl.append(q)
            for e in q.link_edges:
                o=e.other_vert(q)
                if not seen[o.index]: seen[o.index]=True; st.append(o)
        if len(isl)<400:
            zz=[q.co.z for q in isl]; xx=[q.co.x for q in isl]; yy=[q.co.y for q in isl]
            if max(max(zz)-min(zz),max(xx)-min(xx),max(yy)-min(yy))<1.0 and min(zz)<float(G[min(ny-1,max(0,int((yy[0]-lo[1])/g))),min(nx-1,max(0,int((xx[0]-lo[0])/g)))])+.5: rm+=isl
    bmesh.ops.delete(bm,geom=rm,context='VERTS')
    def gh(p): return float(G[min(ny-1,max(0,int((p.y-lo[1])/g))),min(nx-1,max(0,int((p.x-lo[0])/g)))])
    E=[e for e in bm.edges if e.is_boundary and all(q.co.z-gh(q.co)<(1.6 if name in('riev','bally') else .7) for q in e.verts)]
    ex=bmesh.ops.extrude_edge_only(bm,edges=E); luv=bm.loops.layers.uv.active; nv=[q for q in ex['geom'] if isinstance(q,bmesh.types.BMVert)]
    for f in [q for q in ex['geom'] if isinstance(q,bmesh.types.BMFace)]:
        ref=None
        for e in f.edges:
            for o in e.link_faces:
                if o!=f and not ref and any(l.vert in f.verts for l in o.loops): ref=o
        if ref:
            for l in f.loops:
                k=min(ref.loops,key=lambda q:(q.vert.co-l.vert.co).length); l[luv].uv=k[luv].uv
    for q in nv: q.co.z=min(q.co.z-.05,gh(q.co)-.9)
    bm.to_mesh(me); bm.free(); print('GROUND',name,'base',round(base,2),'range',round(float(G.min()),2),round(float(G.max()),2),'killed',int(kill.sum()),'isl verts',len(rm))
print('SIZE',name,[round(float(x),2) for x in (co().max(0)-co().min(0))],'min',[round(float(x),2) for x in co().min(0)],'tris',len(me.polygons),round(time.time()-T,1),'s')
# one albedo atlas: images side by side, uv squeezed
def atlas():
    mi=np.empty(len(me.polygons),np.int32); me.polygons.foreach_get('material_index',mi); names=[[n.image for n in m.node_tree.nodes if n.type=='TEX_IMAGE'][0] for m in me.materials]; imgs=[]; 
    for i in names:
        if i not in imgs: imgs.append(i)
    n=len(imgs); sz=imgs[0].size[0]; A=np.zeros((sz,sz*n,4),np.float32); 
    for k,i in enumerate(imgs):
        if tuple(i.size)!=(sz,sz): i.scale(sz,sz)
        q=np.empty(sz*sz*4,np.float32); i.pixels.foreach_get(q); A[:,k*sz:(k+1)*sz]=q.reshape(sz,sz,4)
    A[...,3]=1; im=bpy.data.images.new(name+'_albedo',sz*n,sz,alpha=False); im.pixels.foreach_set(A.ravel()); im.filepath_raw=O+name+'_albedo.png'; im.file_format='PNG'; im.save()
    if n>1:
        uv=me.uv_layers[0].uv; U=np.empty(len(uv)*2,np.float32); uv.foreach_get('vector',U); U=U.reshape(-1,2); lt=np.empty(len(me.polygons),np.int32); me.polygons.foreach_get('loop_total',lt); mk=np.array([imgs.index(i) for i in names])[mi]; lk=np.repeat(mk,lt); U[:,0]=(np.clip(U[:,0],.0005,.9995)+lk)/n; uv.foreach_set('vector',U.ravel())
    me.polygons.foreach_set('material_index',np.zeros(len(me.polygons),np.int32)); return n
NI=atlas(); print('ATLAS',name,NI)
if c['tris'] and len(me.polygons)>c['tris']:
    hi_=ob; lo_=ob.copy(); lo_.data=ob.data.copy(); lo_.name=name+'_low'; bpy.context.collection.objects.link(lo_); mod=lo_.modifiers.new('d','DECIMATE'); mod.ratio=c['tris']/len(me.polygons); mod.use_collapse_triangulate=True
    bpy.ops.object.select_all(action='DESELECT'); lo_.select_set(True); bpy.context.view_layer.objects.active=lo_; bpy.ops.object.modifier_apply(modifier='d'); print('DECIM',len(lo_.data.polygons),round(time.time()-T,1),'s')
    if c['bake']:
        sc=bpy.context.scene; sc.render.engine='CYCLES'; pr=bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type='OPTIX'; pr.get_devices(); [setattr(d,'use',d.type=='OPTIX') for d in pr.devices]; sc.cycles.device='GPU'; sc.cycles.samples=1; sc.cycles.use_denoising=False
        im=bpy.data.images.new('nrm',c['bake']*NI,c['bake'],alpha=False,float_buffer=False); im.colorspace_settings.name='Non-Color'; mt=bpy.data.materials.new('bake'); mt.use_nodes=True; nd=mt.node_tree.nodes.new('ShaderNodeTexImage'); nd.image=im; mt.node_tree.nodes.active=nd; lo_.data.materials.clear(); lo_.data.materials.append(mt)
        for p in lo_.data.polygons: p.material_index=0
        for x in (hi_,lo_): x.data.shade_smooth()
        bpy.ops.object.select_all(action='DESELECT'); hi_.select_set(True); lo_.select_set(True); bpy.context.view_layer.objects.active=lo_
        sc.render.bake.use_selected_to_active=True; sc.render.bake.cage_extrusion=.06*c['s']; sc.render.bake.max_ray_distance=.15*c['s']; sc.render.bake.normal_space='OBJECT'; sc.render.bake.margin=6; bpy.ops.object.bake(type='NORMAL')
        im.filepath_raw=O+name+'_nrm.png'; im.file_format='PNG'; im.save(); print('BAKED',round(time.time()-T,1),'s')
    bpy.data.objects.remove(hi_); ob=lo_; ob.name=name
ob.data.materials.clear(); ob.data.shade_smooth()
for i in list(bpy.data.images): bpy.data.images.remove(i)
mt=bpy.data.materials.new('scan_'+name); mt.use_nodes=True; nt=mt.node_tree; t=nt.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(O+name+'_albedo.png'); bs=[n for n in nt.nodes if n.type=='BSDF_PRINCIPLED'][0]; nt.links.new(t.outputs[0],bs.inputs['Base Color']); nt.nodes.active=t; ob.data.materials.append(mt)
bpy.ops.outliner.orphans_purge(do_recursive=True); bpy.ops.wm.save_as_mainfile(filepath=O+name+'.blend',compress=False); print('DONE',name,len(ob.data.polygons),round(time.time()-T,1),'s')

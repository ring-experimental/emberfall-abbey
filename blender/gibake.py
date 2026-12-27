# blender -b level.blend --python blender/gibake.py -- <vol> <spp> : SH-L1 irradiance volume baked with Cycles (OptiX)
import bpy,sys,os,json,math,time,numpy as np; R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,R+'/blender'); W=R+'/public/assets/world/'
from mathutils.bvhtree import BVHTree; from mathutils import Vector
A=sys.argv[sys.argv.index('--')+1:]; name=A[0]; spp=int(A[1]); t0=time.time(); sc=bpy.context.scene
VOL=dict(world=((-90,-152,-1),(118,100,53),(3.2,3.2,2.7)),clois=((-3,-34,24.6),(39,8,35),(.75,.75,.8)),abbey=((-62,12,23.6),(14,56,46.),(1.35,1.35,1.4)))[name]
lo,hi,st=[np.array(v,float) for v in VOL]; n=np.maximum(2,np.round((hi-lo)/st).astype(int)+1); ax=[np.linspace(lo[i],hi[i],n[i]) for i in range(3)]; Z,Y,X=np.meshgrid(ax[2],ax[1],ax[0],indexing='ij'); P=np.stack([X,Y,Z],-1).reshape(-1,3); N=len(P)
# ---- materials : approximate game albedos
def setcol(ob,scale):
    for m in ob.data.materials:
        b=[x for x in m.node_tree.nodes if x.type=='BSDF_PRINCIPLED']
        if b: b[0].inputs['Roughness'].default_value=1; b[0].inputs['Specular IOR Level'].default_value=0
for ob in sc.objects:
    if ob.type=='MESH': setcol(ob,1)
L=json.load(open(W+'layout.json')); sky=json.load(open(W+'../sky/'+(A[2] if len(A)>2 else 'kloppenheim_06_puresky')+'.json')); SUN=np.array([-.93,-.30,.2]); SUN/=np.linalg.norm(SUN); G=json.load(open(R+'/src/world/light.json'))
srgb=lambda c:[(x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4) for x in c]
w=bpy.data.worlds.new('sky'); sc.world=w; w.use_nodes=True; nt=w.node_tree; bg=nt.nodes['Background']; im=nt.nodes.new('ShaderNodeTexEnvironment'); im.image=bpy.data.images.load(R+'/public/assets/sky/'+(A[2] if len(A)>2 else 'kloppenheim_06_puresky')+'.hdr'); mp=nt.nodes.new('ShaderNodeMapping'); tc=nt.nodes.new('ShaderNodeTexCoord'); mp.inputs['Rotation'].default_value[2]=-sky['az']-math.atan2(SUN[1],SUN[0]); nt.links.new(tc.outputs['Generated'],mp.inputs[0]); nt.links.new(mp.outputs[0],im.inputs[0]); nt.links.new(im.outputs[0],bg.inputs[0]); bg.inputs[1].default_value=G['env']
ld=bpy.data.lights.new('sun','SUN'); ld.energy=G['sun']; ld.color=srgb(G['sunColor']); ld.angle=.01; sun=bpy.data.objects.new('sun',ld); sun.rotation_euler=Vector(SUN).to_track_quat('Z','Y').to_euler(); sc.collection.objects.link(sun); LG=[]
for x,y,z,r,g,b,I,rg in L['lights']:
    # three point light: E = I/d^2 ; blender point W: E = W/(4 pi^2 d^2) -> W = 4 pi^2 I
    d=bpy.data.lights.new('p','POINT'); d.energy=4*math.pi**2*I; d.color=(r,g,b); d.shadow_soft_size=.12; o=bpy.data.objects.new('p',d); o.location=(x,-z,y); sc.collection.objects.link(o); LG.append(o)
# ---- probe validity: share of back faces seen
bv=[]
for ob in sc.objects:
    if ob.type=='MESH' and ob.name!='terrain': me=ob.data; me.calc_loop_triangles(); v=np.empty(len(me.vertices)*3,np.float32); me.vertices.foreach_get('co',v); f=np.empty(len(me.loop_triangles)*3,np.int32); me.loop_triangles.foreach_get('vertices',f); lo_,hi_=lo-3,hi+3; v=v.reshape(-1,3); f=f.reshape(-1,3); c=v[f[:,0]]; k=((c>lo_)&(c<hi_)).all(1); 
    else: continue
    if k.any(): bv.append(BVHTree.FromPolygons(v.tolist(),f[k].tolist(),all_triangles=True))
import terrain as T; tf=np.load(T.O+'terrain.npz'); hg=T.ground_at(tf['H'],P[:,0],P[:,1]); bad=P[:,2]<hg+.05
DD=[Vector(d).normalized() for d in [(1,0,.1),(-1,0,.1),(0,1,.1),(0,-1,.1),(.6,.6,.6),(-.6,.6,.6),(.6,-.6,.6),(-.6,-.6,.6),(.1,0,1)]]
if bv and name!='world':
    for i in np.nonzero(~bad)[0]:
        p=Vector(P[i]); b=h=0
        for d in DD:
            best=None
            for t in bv:
                r=t.ray_cast(p,d,12)
                if r[0] is not None and (best is None or r[3]<best[0]): best=(r[3],r[1].dot(d)>0)
            if best: h+=1; b+=best[1]
        if h>=3 and b/len(DD)>.34: bad[i]=True
print('PROBES',N,n,'bad',int(bad.sum()),round(time.time()-t0,1),'s')
# ---- probe mesh: 6 tiny triangles per point
idx=np.nonzero(~bad)[0]; Q=P[idx]; s=.004; dirs=np.array([[1,0,0],[-1,0,0],[0,1,0],[0,-1,0],[0,0,1],[0,0,-1]],float); V=[]
for d in dirs:
    a=np.array([0,0,1.]) if abs(d[2])<.5 else np.array([1.,0,0]); u=np.cross(a,d); u/=np.linalg.norm(u); v=np.cross(d,u); tri=np.stack([u*s,(-.5*u+.866*v)*s,(-.5*u-.866*v)*s])+d*.003; V.append(Q[:,None]+tri[None])
V=np.stack(V,1).reshape(-1,3); me=bpy.data.meshes.new('probes'); nv=len(V); me.vertices.add(nv); me.vertices.foreach_set('co',V.astype(np.float32).ravel()); me.loops.add(nv); me.loops.foreach_set('vertex_index',np.arange(nv)); me.polygons.add(nv//3); me.polygons.foreach_set('loop_start',np.arange(0,nv,3)); me.update(calc_edges=True)
m=bpy.data.materials.new('white'); m.use_nodes=True; nd=m.node_tree.nodes; [nd.remove(x) for x in list(nd)]; df=nd.new('ShaderNodeBsdfDiffuse'); df.inputs[0].default_value=(1,1,1,1); out=nd.new('ShaderNodeOutputMaterial'); m.node_tree.links.new(df.outputs[0],out.inputs[0]); me.materials.append(m); ca=me.color_attributes.new('c','FLOAT_COLOR','CORNER'); me.color_attributes.active_color=ca
ob=bpy.data.objects.new('probes',me); sc.collection.objects.link(ob); ob.visible_diffuse=ob.visible_glossy=ob.visible_shadow=ob.visible_transmission=False
bpy.context.view_layer.objects.active=ob; [o.select_set(False) for o in sc.objects]; ob.select_set(True)
sc.render.engine='CYCLES'; pr=bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type='OPTIX'; pr.get_devices(); [setattr(d,'use',d.type=='OPTIX') for d in pr.devices]; cy=sc.cycles; cy.device='GPU'; cy.samples=spp; cy.use_denoising=False; cy.max_bounces=6; cy.diffuse_bounces=5; cy.sample_clamp_indirect=12; cy.use_adaptive_sampling=False; sc.render.bake.margin=0; sc.render.bake.target='VERTEX_COLORS'
def bake(flt):
    bpy.ops.object.bake(type='DIFFUSE',pass_filter=flt,target='VERTEX_COLORS'); b=np.empty(nv*4,np.float32); ca=me.color_attributes['c']; ca.data.foreach_get('color',b); return b.reshape(-1,6,3,4)[...,:3].mean(2) # probe,dir,rgb  (irradiance/pi)
E=bake({'INDIRECT'}); print('INDIRECT',round(time.time()-t0,1),'s',E.mean()); sun.hide_render=True; k=.35
for o in LG: o.data.energy*=k
E+=bake({'DIRECT'}); print('DIRECT',round(time.time()-t0,1),'s')
E=np.minimum(E,5.)
E*=math.pi # irradiance; engine: E(n)= .8862 c0*... fit SH so that sampleGI() returns irradiance
full=np.zeros((N,4,3)); c0=E.mean(1)/.8862; full[idx,0]=c0
# three axes: engine y=blender z, z=-blender y
full[idx,1]=(E[:,0]-E[:,1])/2/1.0233; full[idx,2]=(E[:,4]-E[:,5])/2/1.0233; full[idx,3]=(E[:,3]-E[:,2])/2/1.0233
g=full.reshape(n[2],n[1],n[0],12); ok=(~bad).reshape(n[2],n[1],n[0]).astype(float)
def sh(a,d,axis): r=np.zeros_like(a); s1=[slice(None)]*a.ndim; s2=list(s1); s1[axis]=slice(max(d,0),a.shape[axis]+min(d,0)); s2[axis]=slice(max(-d,0),a.shape[axis]+min(-d,0)); r[tuple(s1)]=a[tuple(s2)]; return r
for it in range(10): # dilate valid probes into walls / ground
    acc=np.zeros_like(g); wt=np.zeros_like(ok)
    for a in range(3):
        for d in(-1,1): acc+=sh(g*ok[...,None],d,a); wt+=sh(ok,d,a)
    f=(ok<.5)&(wt>0); g[f]=acc[f]/wt[f][:,None]; ok[f]=1
g=g[:,::-1] # y index -> z index (z = -y)
g=g.reshape(-1,4,3); o=[np.stack([g[:,0,c],g[:,1,c],g[:,2,c],g[:,3,c]],-1) for c in range(3)]; B=np.concatenate([x.astype('<f2').ravel() for x in o]); 
# texture axes: x, z(three) , y -> store as [y][z][x]? sampler uses (x,y,z) so reorder to depth=z,height=y
a=B.reshape(3,n[2],n[1],n[0],4).transpose(0,2,1,3,4); a.tofile(W+f'gi_{name}.bin'); half=(hi-lo)/(n-1)/2
mn=[lo[0]-half[0],lo[2]-half[2],-hi[1]-half[1]]; sz=[hi[0]-lo[0]+2*half[0],hi[2]-lo[2]+2*half[2],hi[1]-lo[1]+2*half[1]]
json.dump(dict(file=f'gi_{name}.bin',min=mn,size=sz,n=[int(n[0]),int(n[2]),int(n[1])]),open(W+f'gi_{name}.json','w')); print('DONE',name,round(time.time()-t0,1),'s mean',float(E.mean()),'max',float(E.max()))

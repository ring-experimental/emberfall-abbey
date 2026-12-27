# geometry detailing in world space with the same triplanar projection the game shader uses (three axes: x=X, y=Z, z=-Y)
import bpy,bmesh,numpy as np,os
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_c={}
def disp(name):
    if name not in _c:
        im=bpy.data.images.load(R+f'/assets-src/polyhaven/textures/{name}/disp.png'); im.colorspace_settings.name='Non-Color'; w,h=im.size; a=np.empty(w*h*im.channels,np.float32); im.pixels.foreach_get(a); a=a.reshape(h,w,im.channels)[...,0]; a=a[::4,::4]; lo,hi=np.percentile(a,[2,98]); _c[name]=np.clip((a-lo)/(hi-lo),0,1); bpy.data.images.remove(im)
    return _c[name]
def samp(a,u,v): # rows bottom-up in blender, textures in three have flipY so v is up as well
    h,w=a.shape; x=(u%1)*w-.5; y=(v%1)*h-.5; i=np.floor(x).astype(int); j=np.floor(y).astype(int); f=x-i; g=y-j; return (a[j%h,i%w]*(1-f)+a[j%h,(i+1)%w]*f)*(1-g)+(a[(j+1)%h,i%w]*(1-f)+a[(j+1)%h,(i+1)%w]*f)*g
def tri_disp(P,N,name,scale,sharp=6):
    a=disp(name); p=np.stack([P[:,0],P[:,2],-P[:,1]],1)*scale; n=np.abs(np.stack([N[:,0],N[:,2],-N[:,1]],1))**sharp; n/=n.sum(1,keepdims=True); return samp(a,p[:,2],p[:,1])*n[:,0]+samp(a,p[:,0],p[:,2])*n[:,1]+samp(a,p[:,0],p[:,1])*n[:,2]
def refine(ob,edge,tex,scale,amp,relax=2,near=None):
    me=ob.data; bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>3])
    for k in range(6):
        E=[e for e in bm.edges if e.calc_length()>1.5*(edge if near is None or min(e.verts[0].co.z,e.verts[1].co.z)>near[0] else near[1])]
        if not E: break
        bmesh.ops.subdivide_edges(bm,edges=E,cuts=1,use_grid_fill=False); bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>3])
    for k in range(relax): bmesh.ops.smooth_vert(bm,verts=bm.verts,factor=.35,use_axis_x=True,use_axis_y=True,use_axis_z=True)
    bm.to_mesh(me); bm.free(); n=len(me.vertices); P=np.empty(n*3,np.float32); me.vertices.foreach_get('co',P); P=P.reshape(-1,3); N=np.empty(n*3,np.float32); me.vertices.foreach_get('normal',N); N=N.reshape(-1,3); d=tri_disp(P,N,tex,scale); A=np.full(n,amp) if near is None else np.where(P[:,2]<near[0],near[2],amp); P+=N*((d-.62)*A)[:,None]; me.vertices.foreach_set('co',P.ravel()); me.update(); return len(me.polygons)

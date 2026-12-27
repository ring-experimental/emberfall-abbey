# cloister: door cuts in the scan + outer shell (local space of 'clois')
import bpy,bmesh,math,numpy as np; from mathutils import Vector
CUTS=[(-1.4,1.4,-19.5,-15.2,.03,3.45),(-6.35,-4.15,16.0,19.8,.03,2.95),(-1.15,1.25,-11.9,-9.3,.1,3.0),(-1.15,1.25,9.3,11.9,.1,3.0),(-11.9,-9.3,-1.2,1.2,.1,3.0),(9.3,11.9,-1.2,1.2,.1,3.0)]
def cut(ob):
    me=ob.data; bm=bmesh.new(); bm.from_mesh(me)
    for x0,x1,y0,y1,z0,z1 in CUTS:
        mx,my=(x0+x1)/2,(y0+y1)/2; wx=(x1-x0)/2 if (y1-y0)>(x1-x0)*.99 or abs(my)>9 else None
        def inside(c):
            if not(x0<c.x<x1 and y0<c.y<y1 and z0<c.z<z1): return False
            # pointed arch head
            along=abs(c.x-mx)/((x1-x0)/2) if abs(my)>9 else abs(c.y-my)/((y1-y0)/2); return c.z<z1-(z1-z0)*.28*along**2
        bmesh.ops.delete(bm,geom=[f for f in bm.faces if inside(f.calc_center_median())],context='FACES')
    bmesh.ops.delete(bm,geom=[f for f in bm.faces if (lambda c:12.55<max(abs(c.x),abs(c.y))<14.7 and .14<c.z<3.9)(f.calc_center_median())],context='FACES') # scan noise floating in the walk
    # faces whose corners still reach into an opening (big wall triangles are kept, the frames cover them)
    def reach(f):
        return max(e.calc_length() for e in f.edges)<.8 and any(x0+.14<v.co.x<x1-.14 and y0+.12<v.co.y<y1-.12 and z0+.1<v.co.z<z1-(z1-z0)*.34 for v in f.verts for x0,x1,y0,y1,z0,z1 in CUTS)
    k=[f for f in bm.faces if reach(f)]; print('SKINS',len(k)); bmesh.ops.delete(bm,geom=k,context='FACES')
    bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=.003)
    # drop the small islands that the cuts leave behind
    bm.verts.ensure_lookup_table(); bm.faces.ensure_lookup_table(); seen=set(); kill=[]
    for f in bm.faces:
        if f.index in seen: continue
        st=[f]; seen.add(f.index); comp=[f]
        while st:
            for v in st.pop().verts:
                for g in v.link_faces:
                    if g.index not in seen: seen.add(g.index); st.append(g); comp.append(g)
        if len(comp)<700: kill+=comp
    print('ISLANDS',len(kill)); bmesh.ops.delete(bm,geom=kill,context='FACES')
    # morphological opening around the cuts: strips thinner than ~4 faces disappear
    bm.faces.ensure_lookup_table(); near=lambda c:any(x0-2.6<c.x<x1+2.6 and y0-2.6<c.y<y1+2.6 and c.z<z1+2.2 for x0,x1,y0,y1,z0,z1 in CUTS)
    R={f for f in bm.faces if near(f.calc_center_median())}; er=set(); front={v for f in R for e in f.edges if e.is_boundary for v in e.verts}
    for k in range(3):
        new={f for v in front for f in v.link_faces if f in R and f not in er}; er|=new; front={v for f in new for v in f.verts}
    core=R-er; front={v for f in core for v in f.verts}|{v for f in er for v in f.verts if any(g not in R for g in v.link_faces)}
    for k in range(4):
        new={f for v in front for f in v.link_faces if f in er}; er-=new; front={v for f in new for v in f.verts}
    print('OPENING',len(er)); bmesh.ops.delete(bm,geom=list(er),context='FACES'); bm.to_mesh(me); bm.free()
def frames():
    # stone linings that hide the raw edges of every cut
    bm=bmesh.new(); n=12
    for x0,x1,y0,y1,z0,z1 in CUTS:
        ns=abs((y0+y1)/2)>9 and abs((x0+x1)/2)<9; w=((x1-x0) if ns else (y1-y0))/2; c=((x0+x1) if ns else (y0+y1))/2; d0,d1=(y0,y1) if ns else (x0,x1)
        big=(d1-d0)>3; d0,d1=(d0+.55,d1+.12) if (big and d0<0) else (d0-.12,d1-.75) if big else (d0-.06,d1+.06); t=.40 if big else .30; h=z1-.06; lift=.28*(z1-z0)
        prof=lambda W,H,L:[(-W,-.25)]+[(-W*math.cos(math.pi*i/n),H-L*abs(math.cos(math.pi*i/n))**2) for i in range(n+1)]+[(W,-.25)]
        a=prof(w-.07,h-.05,lift); b=prof(w+t,h+t+.06,lift*.92); P=(lambda u,d,z:(c+u,d,z)) if ns else (lambda u,d,z:(d,c+u,z))
        g=[[bm.verts.new(P(u,d,z)) for u,z in q] for d in(d0,d1) for q in(a,b)]
        for i in range(len(a)-1):
            for q in((g[0][i],g[0][i+1],g[1][i+1],g[1][i]),(g[2][i],g[3][i],g[3][i+1],g[2][i+1]),(g[0][i],g[2][i],g[2][i+1],g[0][i+1]),(g[1][i],g[1][i+1],g[3][i+1],g[3][i])): bm.faces.new(q)
        for i in(0,-1): bm.faces.new((g[0][i],g[1][i],g[3][i],g[2][i]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('fr'); bm.to_mesh(me); bm.free(); ob=bpy.data.objects.new('fr',me); bpy.context.scene.collection.objects.link(ob); m=ob.modifiers.new('r','REMESH'); m.mode='VOXEL'; m.voxel_size=.055; dg=bpy.context.evaluated_depsgraph_get(); r=bpy.data.meshes.new_from_object(ob.evaluated_get(dg)); bpy.data.objects.remove(ob); print('FRAMES',len(r.polygons)); return r
def box(bm,a,b,seg=0):
    v=[bm.verts.new((x,y,z)) for z in(a[2],b[2]) for y in(a[1],b[1]) for x in(a[0],b[0])]; F=[(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)]; [bm.faces.new([v[i] for i in f]) for f in F]
def prism_arch(bm,cx,y0,y1,w,h,top,x0,x1,axis,n=10):
    # wall panel x0..x1, height 0..top with a pointed-arch hole of half width w and height h
    s=h*.62; pts=[(cx-w,0),(cx-w,s)]; R=[(cx-w+w*(t/n),s+(h-s)*math.sin(t/n*math.pi/2)**.85) for t in range(1,n+1)]; pts+=R; pts+=[(2*cx-x,z) for x,z in reversed(pts[:-1])]; out=[(x0,0),(x0,top)]+[(x0+(x1-x0)*i/8,top) for i in range(1,8)]+[(x1,top),(x1,0)]
    P=lambda x,y,z:(x,y,z) if axis=='x' else (y,x,z)
    f=[bm.verts.new(P(x,y0,z)) for x,z in out]; g=[bm.verts.new(P(x,y0,z)) for x,z in pts]; e=[bm.edges.new((q[i],q[i+1])) for q in(f,g) for i in range(len(q)-1)]; e+=[bm.edges.new((f[0],g[0])),bm.edges.new((f[-1],g[-1]))]; r=bmesh.ops.triangle_fill(bm,use_beauty=True,edges=e); fs=[x for x in r['geom'] if isinstance(x,bmesh.types.BMFace)]
    ex=bmesh.ops.extrude_face_region(bm,geom=fs); vs=[x for x in ex['geom'] if isinstance(x,bmesh.types.BMVert)]; d=(0,y1-y0,0) if axis=='x' else (y1-y0,0,0); bmesh.ops.translate(bm,verts=vs,vec=d)
def shell():
    bm=bmesh.new(); I,Oo=18.9,20.1; top=9.3; base=-1.2
    for s in(-1,1): box(bm,(-Oo,min(s*I,s*Oo),base),(Oo,max(s*I,s*Oo),.03))
    prism_arch(bm,0,-I,-Oo,1.35,3.7,top,-Oo,Oo,'x'); prism_arch(bm,-5.25,I,Oo,1.15,3.2,top,-Oo,Oo,'x')
    for sx in(-1,1): box(bm,(min(sx*I,sx*Oo),-I,base),(max(sx*I,sx*Oo),I,top))
    for s in(-1,1): # buttresses + footing
        for k in range(-2,3):
            c=k*8.6
            for ax in(0,1):
                if ax==0 and ((s<0 and abs(c)<2.4) or (s>0 and abs(c+5.25)<2.6)): c=c+ (4.2 if c>=0 else -4.2)
                a=(c-.55,s*Oo,base); b=(c+.55,s*(Oo+1.25),5.6); a2=(c-.45,s*Oo,5.6); b2=(c+.45,s*(Oo+.7),8.1)
                for p,q in((a,b),(a2,b2)):
                    l=[(min(p[0],q[0]),min(p[1],q[1]),p[2]),(max(p[0],q[0]),max(p[1],q[1]),q[2])]; l=l if ax==0 else [(v[1],v[0],v[2]) for v in l]; box(bm,*l)
    # string course + parapet
    for z0,z1,o in((6.1,6.45,.16),(9.1,9.45,.22)):
        for s in(-1,1): box(bm,(-Oo-o,min(s*Oo,s*(Oo+o)),z0),(Oo+o,max(s*Oo,s*(Oo+o)),z1)); box(bm,(min(s*Oo,s*(Oo+o)),-Oo-o,z0),(max(s*Oo,s*(Oo+o)),Oo+o,z1))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('shell'); bm.to_mesh(me); bm.free(); ob=bpy.data.objects.new('shell',me)
    bpy.context.scene.collection.objects.link(ob); m=ob.modifiers.new('r','REMESH'); m.mode='VOXEL'; m.voxel_size=.14; dg=bpy.context.evaluated_depsgraph_get(); me=bpy.data.meshes.new_from_object(ob.evaluated_get(dg)); bpy.data.objects.remove(ob); ob=bpy.data.objects.new('shell',me)
    bm=bmesh.new(); bm.from_mesh(me)
    def hid(f):
        c=f.calc_center_median(); n=f.normal; r=max(abs(c.x),abs(c.y))
        if c.z<-.7: return True
        if r<I+.12 and c.z<top-.5 and not(abs(c.x)<2 and c.y<0) and not(abs(c.x+5.25)<1.9 and c.y>0): return True
        return False
    bmesh.ops.delete(bm,geom=[f for f in bm.faces if hid(f)],context='FACES'); bm.from_mesh(frames()); bm.to_mesh(me); bm.free()
    bm=bmesh.new(); r0,r1,z0,z1=10.75,19.0,8.75,8.05; q=[[(r*sx,r*sy,z) for sx,sy in((-1,-1),(1,-1),(1,1),(-1,1))] for r,z in((r0,z0),(r1,z1))]
    V=[[bm.verts.new(p) for p in l] for l in q]; [bm.faces.new((V[0][i],V[1][i],V[1][(i+1)%4],V[0][(i+1)%4])) for i in range(4)]; bmesh.ops.recalc_face_normals(bm,faces=bm.faces); 
    if bm.faces[:][0].normal.z<0: bmesh.ops.reverse_faces(bm,faces=bm.faces)
    me=bpy.data.meshes.new('roof'); bm.to_mesh(me); bm.free(); return ob,bpy.data.objects.new('roof',me)

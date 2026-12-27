# blender -b level.blend --python blender/export.py : chunked structure GLBs (raw) + terrain binaries
import bpy,bmesh,numpy as np,os,sys,json,math
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,R+'/blender'); import terrain as T; O=T.O; os.makedirs(O+'raw',exist_ok=True)
f=np.load(O+'terrain.npz'); H,W=f['H'],f['W']; H[::-1].astype('<f4').tofile(O+'raw/height.f32'); (np.clip(W[::-1,:,1:],0,1)*255+.5).astype(np.uint8).tofile(O+'raw/splat.rgb')
json.dump(dict(n=T.N,size=T.SIZE,x0=T.X0,z0=-(T.Y0+T.SIZE),place={k:[v[0],v[2],-v[1],v[3]] for k,v in T.PLACE.items()}),open(O+'raw/terrain.json','w'))
CELL=dict(riev=20,clois=14,olav=40,alphage=40,bally=60,shell=22,roof=22)
ONLY=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None
for ob in [o for o in bpy.context.scene.objects if o.type=='MESH' and o.name!='terrain' and (not ONLY or o.name in ONLY)]:
    me=ob.data; n=len(me.polygons); c=np.empty(n*3,np.float32); me.polygons.foreach_get('center',c); c=c.reshape(-1,3); s=CELL.get(ob.name,30); k=(np.floor(c[:,0]/s)*1000+np.floor(c[:,1]/s)).astype(int); u,inv=np.unique(k,return_inverse=True); me.shade_smooth(); me.materials.clear(); parts=[]
    nr=np.empty(len(me.vertices)*3,np.float32); me.vertices.foreach_get('normal',nr); nr=nr.reshape(-1,3); a=me.attributes.new('vn','FLOAT_VECTOR','POINT'); a.data.foreach_set('vector',nr.ravel())
    for i in range(len(u)):
        bm=bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table(); bmesh.ops.delete(bm,geom=[bm.faces[j] for j in np.nonzero(inv!=i)[0]],context='FACES'); m=bpy.data.meshes.new(f'{ob.name}_{i}'); bm.to_mesh(m); bm.free(); q=np.empty(len(m.vertices)*3,np.float32); m.attributes['vn'].data.foreach_get('vector',q); m.normals_split_custom_set_from_vertices(q.reshape(-1,3)); m.attributes.remove(m.attributes['vn']); p=bpy.data.objects.new(m.name,m); bpy.context.scene.collection.objects.link(p); parts.append(p)
    bpy.ops.object.select_all(action='DESELECT'); [p.select_set(True) for p in parts]; bpy.context.view_layer.objects.active=parts[0]
    bpy.ops.export_scene.gltf(filepath=O+f'raw/{ob.name}.glb',use_selection=True,export_materials='NONE',export_yup=True,export_normals=True,export_texcoords=True,export_animations=False,export_attributes=False); print('EXP',ob.name,n,len(parts)); [bpy.data.objects.remove(p) for p in parts]

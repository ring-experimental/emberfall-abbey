# blender -b --python scanview.py -- in.glb out_prefix : top/front/side/persp workbench sheets, prints bounds
import bpy, sys, math, os
from mathutils import Vector
a=sys.argv[sys.argv.index('--')+1:]; src,out=a[0],a[1]
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=src)
ms=[o for o in bpy.context.scene.objects if o.type=='MESH']; pts=[]
for o in ms:
    M=o.matrix_world; n=len(o.data.vertices); st=max(1,n//4000)
    pts+=[M@o.data.vertices[i].co for i in range(0,n,st)]
lo=Vector((min(p[i] for p in pts) for i in range(3))); hi=Vector((max(p[i] for p in pts) for i in range(3))); c=(lo+hi)/2; s=hi-lo
print('BOUNDS',os.path.basename(src)[:8],[round(v,2) for v in lo],[round(v,2) for v in hi],'size',[round(v,2) for v in s],'tris',sum(len(o.data.polygons) for o in ms),'mats',[m.name for o in ms for m in o.data.materials][:6],'imgs',[(i.name,tuple(i.size)) for i in bpy.data.images][:6])
sc=bpy.context.scene; sc.render.engine='BLENDER_WORKBENCH'; sc.display.shading.light='STUDIO'; sc.display.shading.color_type='TEXTURE'; sc.display.shading.show_cavity=True; sc.render.resolution_x=900; sc.render.resolution_y=700; sc.render.image_settings.file_format='JPEG'
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.clip_end=1e5; cam.data.clip_start=.001*max(s)
def shot(n,d,up=False):
    d=Vector(d).normalized(); r=max(s)*3; cam.location=c+d*r; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.data.type='ORTHO'
    q=cam.rotation_euler.to_matrix(); x,y=q.col[0],q.col[1]; w=max(abs((p-c).dot(x)) for p in pts)*2.05; h=max(abs((p-c).dot(y)) for p in pts)*2.05; cam.data.ortho_scale=max(w,h*900/700); print('VIEW',n,'width',round(cam.data.ortho_scale,2)); sc.render.filepath=out+'_'+n+'.jpg'; bpy.ops.render.render(write_still=True)
shot('top',(0,0,1)); shot('front',(0,-1,.12)); shot('side',(1,0,.12)); shot('p',(.8,-1,.75))

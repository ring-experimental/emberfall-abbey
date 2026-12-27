# blender -b x.blend --python blender/view.py -- out.jpg "dir;dir" [ortho|persp eye;target;fov ...]
import bpy,sys; from mathutils import Vector
a=sys.argv[sys.argv.index('--')+1:]; out=a[0]; sc=bpy.context.scene; sc.render.engine='BLENDER_WORKBENCH'; sh=sc.display.shading; sh.light='STUDIO'; sh.color_type='TEXTURE'; sh.show_cavity=True; sc.view_settings.view_transform='Standard'; sc.render.resolution_x=960; sc.render.resolution_y=640; sc.render.image_settings.file_format='JPEG'
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.clip_end=5000; cam.data.clip_start=.05
ms=[o for o in sc.objects if o.type=='MESH']; P=[o.matrix_world@Vector(b) for o in ms for b in o.bound_box]; lo=Vector([min(p[i] for p in P) for i in range(3)]); hi=Vector([max(p[i] for p in P) for i in range(3)]); c=(lo+hi)/2; r=(hi-lo).length
for k,v in enumerate(a[1:]):
    if v.startswith('@'):
        e,t,f=v[1:].split(';'); e=Vector(map(float,e.split(','))); t=Vector(map(float,t.split(','))); cam.location=e; cam.rotation_euler=(t-e).to_track_quat('-Z','Y').to_euler(); cam.data.type='PERSP'; cam.data.lens_unit='FOV'; cam.data.angle=float(f)
    else:
        d=Vector(map(float,v.split(','))).normalized(); cam.location=c+d*r*1.5; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.data.type='ORTHO'; cam.data.ortho_scale=r*.95
    sc.render.filepath=out+f'_{k}.jpg'; bpy.ops.render.render(write_still=True)

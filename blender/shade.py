# blender -b level.blend --python blender/shade.py -- out w h samples "ex,ey,ez;tx,ty,tz;fov" ... : fast cycles preview with sun + sky
import bpy,sys,math; from mathutils import Vector
a=sys.argv[sys.argv.index('--')+1:]; out,w,h,sp=a[0],int(a[1]),int(a[2]),int(a[3]); sc=bpy.context.scene; sc.render.engine='CYCLES'; pr=bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type='OPTIX'; pr.get_devices(); [setattr(d,'use',d.type=='OPTIX') for d in pr.devices]; sc.cycles.device='GPU'; sc.cycles.samples=sp; sc.cycles.use_denoising=True; sc.cycles.denoiser='OPTIX'; sc.cycles.max_bounces=4; sc.view_settings.view_transform='AgX'; sc.view_settings.exposure=.8; sc.render.resolution_x=w; sc.render.resolution_y=h; sc.render.image_settings.file_format='JPEG'; sc.render.use_persistent_data=True
wd=bpy.data.worlds.new('w'); sc.world=wd; wd.use_nodes=True; wd.node_tree.nodes['Background'].inputs[0].default_value=(.32,.42,.6,1); wd.node_tree.nodes['Background'].inputs[1].default_value=.55
s=bpy.data.objects.new('sun',bpy.data.lights.new('sun','SUN')); s.data.energy=4.5; s.data.color=(1,.62,.34); s.data.angle=.02; sc.collection.objects.link(s); d=Vector((-.93,-.30,.24)).normalized(); s.rotation_euler=d.to_track_quat('Z','Y').to_euler()
sea=bpy.data.meshes.new('sea'); sea.from_pydata([(-3000,-3000,0),(3000,-3000,0),(3000,3000,0),(-3000,3000,0)],[],[(0,1,2,3)]); m=bpy.data.materials.new('sea'); m.use_nodes=True; b=[x for x in m.node_tree.nodes if x.type=='BSDF_PRINCIPLED'][0]; b.inputs['Base Color'].default_value=(.02,.05,.07,1); b.inputs['Roughness'].default_value=.25; sea.materials.append(m); sc.collection.objects.link(bpy.data.objects.new('sea',sea))
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.clip_end=5000; cam.data.clip_start=.1
for k,v in enumerate(a[4:]):
    e,t,f=v.split(';'); e=Vector(map(float,e.split(','))); t=Vector(map(float,t.split(','))); cam.location=e; cam.rotation_euler=(t-e).to_track_quat('-Z','Y').to_euler(); f=float(f)
    if f>10: cam.data.type='ORTHO'; cam.data.ortho_scale=f
    else: cam.data.type='PERSP'; cam.data.lens_unit='FOV'; cam.data.angle=f
    sc.render.filepath=out+f'_{k}.jpg'; bpy.ops.render.render(write_still=True)

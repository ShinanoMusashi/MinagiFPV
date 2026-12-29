"""Cycles views from the original shaded crest bands, with metric range for a depth mesh."""
from pathlib import Path
import bpy as b,sys,os,math,time,numpy as np,json
from mathutils import Euler
root=Path(__file__).resolve().parents[1]
out=root/'Bake/Ridge'
out.mkdir(exist_ok=True,parents=True)
s=b.context.scene;args=sys.argv[sys.argv.index('--')+1:]
s.frame_set(66)
s.timeline_markers.clear()
s.render.engine='CYCLES'
s.cycles.samples=int(args[1]);s.cycles.use_denoising=False
s.cycles.max_bounces=3;s.cycles.transparent_max_bounces=8
s.cycles.use_adaptive_sampling=True;s.cycles.adaptive_min_samples=min(4,int(args[1]));s.cycles.adaptive_threshold=.053
s.render.use_persistent_data=False
s.cycles.device='GPU'
p=b.context.preferences.addons['cycles'].preferences
p.compute_device_type='METAL';p.refresh_devices()
for d in p.devices:d.use=(d.type=='METAL')
assert any(d.use for d in p.devices)
s.render.resolution_percentage=100;s.render.film_transparent=True
s.render.use_border=False;s.render.use_compositing=True
s.render.image_settings.file_format='OPEN_EXR'
s.render.image_settings.color_mode='RGBA';s.render.image_settings.color_depth='16'
s.render.image_settings.exr_codec='ZIP'
s.view_settings.view_transform='Raw';s.view_settings.look='None';s.view_settings.gamma=1.;s.view_settings.exposure=0
v=s.view_layers[0];v.use_pass_z=True;v.update_render_passes()
g=b.data.node_groups.new('FPV Distance','CompositorNodeTree');s.compositing_node_group=g
g.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
output=g.nodes.new('NodeGroupOutput')
lay=g.nodes.new('CompositorNodeRLayers')
g.links.new(lay.outputs['Image'],output.inputs[0])
files=g.nodes.new('CompositorNodeOutputFile')
files.directory=str(out)+'/'
files.format.media_type='IMAGE';files.file_name='';files.format.file_format='OPEN_EXR';files.format.color_mode='RGB';files.format.color_depth='16'
f=files.file_output_items.new('RGBA','Z')
g.links.new(lay.outputs['Depth'],files.inputs['Z'])
cam=b.data.cameras.new('Range');cam.type='PANO';cam.panorama_type='EQUIRECTANGULAR'
cam.clip_start=.01;cam.clip_end=3000
obj=b.data.objects.new('Range',cam);s.collection.objects.link(obj)
obj.location=(0.,0.,0.);s.camera=obj
avail=[]
t0=time.time()
for c in b.data.collections:
 if c.name.startswith(('12.2','12.3','12.1','14.1')):
    avail.extend((c.name[:4],o) for o in c.objects if o.type=='MESH' and not o.hide_render)
avail.append(('sun',b.data.objects['Sun']))
for c in list(s.collection.children):s.collection.children.unlink(c)
for o in list(s.collection.objects):
 if o!=obj:s.collection.objects.unlink(o)
for _,o in avail:s.collection.objects.link(o)
print('found',len(avail),time.time()-t0,flush=True)
def load(path):
 im=b.data.images.load(str(path),check_existing=False)
 a=np.empty(im.size[0]*im.size[1]*4,'f')
 im.pixels.foreach_get(a)
 a=a.reshape(im.size[1],im.size[0],4)
 b.data.images.remove(im)
 return a
for part in args[2:]:
    nadir=part=='CAP'
    group='Z' if nadir else part[0]
    angle=0 if part.endswith('N') else math.pi
    keep=[]
    for c,o in avail:
        show=o.name=='Sun' or c=='14.1' and ('雲の影' in o.name or group in ['F','C'])
        if c.startswith('12'):
            key=o.name.split('/')[1].strip().split(' ')[0]
            show=key in {'P':['01'],'C':['02'],'F':['03','04'],'B':['湾','奥の岬'],'Z':['湾','奥の岬','01','02','03','04']}[group]
        if nadir and c.startswith('12'):show=key in ['01','02','湾','奥の岬']
        o.hide_render=not show
        if show:keep.append(o.name)
    print('LAYER',part,keep,flush=True)
    w=int(args[0]);h=w if nadir else w//8
    s.render.resolution_x=w;s.render.resolution_y=h
    cam.latitude_min=0;cam.latitude_max=math.pi/8
    cam.longitude_min=-math.pi/2;cam.longitude_max=math.pi/2
    cam.type='ORTHO' if nadir else 'PANO'
    obj.location=(0,0,172.) if nadir else (0,0,0)
    cam.ortho_scale=1072.
    obj.rotation_euler=Euler((0,0,0) if nadir else (math.pi/2,0,angle))
    s.camera=obj;b.context.view_layer.update()
    print('CAM',s.camera.name,cam.type,obj.rotation_euler[:],flush=True)
    files.file_name=part+'-'
    s.render.filepath=str(out/(part+'.exr'))
    b.ops.render.render(write_still=True)
    z=load(sorted(out.glob(part+'-Z*.exr'))[-1])[:,:,0]
    col=load(s.render.filepath)
    z=np.where(np.isfinite(z)&(z<1500),z,0)
    print('RESULT',part,'t',round(time.time()-t0,1),col.shape,np.round(np.quantile(col[:,:,:3],[.25,.5,.9,.99,1]),3),'z',np.quantile(z,[0,.1,.5,.9,.99,1]),'alpha',np.quantile(col[:,:,3],[0,.1,.5,.9,1]),flush=True)
    np.save(out/(part+'.npy'),np.concatenate([col,z[:,:,None]],2).astype('f2'))
print('DONE',time.time()-t0,flush=True)

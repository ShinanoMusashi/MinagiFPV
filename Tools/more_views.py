"""Matched views of additional details directly from the unmodified version 15 scene."""
import bpy as b, sys, time, math
from pathlib import Path
from mathutils import Vector
output=Path(__file__).resolve().parents[1]/'Preview'/'Base'
output.mkdir(exist_ok=True,parents=True)
s=b.context.scene;s.frame_set(66);s.timeline_markers.clear()
ground=all(int(k)>=300 for k in sys.argv[sys.argv.index('--')+1:])
if ground:
    output=Path(__file__).resolve().parents[1]/'Proof'/'PavingCycles'
    output.mkdir(exist_ok=True,parents=True)
s.render.engine='CYCLES';s.cycles.device='GPU'
p=b.context.preferences.addons['cycles'].preferences;p.compute_device_type='METAL';p.refresh_devices()
for d in p.devices:d.use=d.type=='METAL'
assert any(d.use for d in p.devices)
s.render.resolution_percentage=100
s.render.resolution_x=1440;s.render.resolution_y=810 if ground else 900;s.render.use_border=False
s.render.use_persistent_data=True
s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGB';s.render.image_settings.color_depth='8'
s.cycles.samples=40;s.cycles.max_bounces=7
s.cycles.use_denoising=True
t0=time.time()
for key in sys.argv[sys.argv.index('--')+1:]:
    j=int(key)
    if j<200:
        obj=next(c for c in s.objects if c.type=='CAMERA' and c.name.startswith('%02d_'%j))
    else:
        from ast import literal_eval
        path=output.parents[1]/'Source/MinagiFPV'/('PavingViews.inl' if ground else 'FlightViews.inl')
        vals=next(literal_eval('['+c.split('{')[1].split('}')[0]+']') for c in path.read_text().splitlines() if c.startswith('{'+key+','))
        nc=b.data.cameras.new('Compare');nc.sensor_fit='HORIZONTAL';nc.angle=math.radians(vals[-1])
        if ground:nc.clip_start=.035
        obj=b.data.objects.new('Compare',nc);s.collection.objects.link(obj)
        obj.location=(vals[1]*.01,-vals[2]*.01,vals[3]*.01)
        theta=math.radians(vals[4]);h=math.radians(vals[5])
        vec=Vector([math.cos(theta)*math.cos(h),-math.sin(theta)*math.cos(h),math.sin(h)])
        obj.rotation_euler=vec.to_track_quat('-Z','Y').to_euler()
    s.camera=obj
    b.context.view_layer.update()
    print('Render',key,s.camera.name,s.cycles.samples,s.view_settings.view_transform,flush=True)
    s.render.filepath=str(output/('B%03d.png'%j))
    b.ops.render.render(write_still=True)
    print('Finished',key,'elapsed',round(time.time()-t0,1),flush=True)

"""Ortho light and surface colour on the track, paving and garden along the approach."""
from pathlib import Path
import bpy as b
root=Path(__file__).resolve().parents[1]
s=b.context.scene
s.frame_set(66)
s.timeline_markers.clear()
s.render.engine='CYCLES'
s.cycles.samples=20;s.cycles.use_denoising=True
s.cycles.max_bounces=4
s.cycles.use_adaptive_sampling=True;s.cycles.adaptive_min_samples=6;s.cycles.adaptive_threshold=.042
s.render.use_persistent_data=True
s.cycles.device='GPU'
pref=b.context.preferences.addons['cycles'].preferences
pref.compute_device_type='METAL';pref.refresh_devices()
for d in pref.devices:d.use=(d.type=='METAL')
assert any(d.use for d in pref.devices)
s.render.resolution_percentage=100
s.render.film_transparent=True;s.render.use_border=False;s.render.use_compositing=False
s.render.image_settings.file_format='OPEN_EXR'
s.render.image_settings.color_mode='RGBA';s.render.image_settings.color_depth='16'
s.render.image_settings.exr_codec='ZIP'
s.view_settings.view_transform='Raw';s.view_settings.look='None';s.view_settings.gamma=1.;s.view_settings.exposure=0.
import json,sys,time
a,m,im=json.load(open(root/'Proof/survey.json'))
t0=time.time()
cam=b.data.cameras.new('Walk');cam.type='ORTHO';cam.clip_end=200.
obj=b.data.objects.new('Walk',cam)
relink=[o for o in s.objects if o.type=='LIGHT' and not o.hide_render]
for name,(c,n,bo,g,ma,ca,mods,vis,hid)in a.items():
    if hid or bo[0]>36.75 or bo[3]<-36.75:continue
    group=c.split()[0];o=b.data.objects[name]
    if group in ('14.1','14.2','14.3') and not vis:pass
    elif vis and c.startswith(('08 ','04 ','S03   04','S03   03','P   /   03','P   /   04','P   /   08','P   /   05','05.4','14R.1','14R.2','11    /    04','11    /    07')):pass
    elif vis and (name.startswith('NK  Roof') or name.startswith('05B') or group.startswith('15') or c.startswith('修   /   03') or c.startswith('修   /   04') and not '低木' in name and bo[4]<28. and bo[2]>4.):
        o.visible_camera=False
    else:continue
    relink.append(o)
for c in list(s.collection.children):s.collection.children.unlink(c)
for o in list(s.collection.objects):s.collection.objects.unlink(o)
for o in relink+[obj]:s.collection.objects.link(o)
s.camera=obj
print('Active',len(relink),'lights',sum(o.type=='LIGHT' for o in relink),'time',time.time()-t0,flush=True)
for key,x,y,span,w,h in [('West',-17.,2.1,34.,8192,2048),('East',17.,2.1,34.,8192,2048),('Path',-7.5,16.,22.,4096,4096)]:
    if len(sys.argv)>sys.argv.index('--')+1 and key not in sys.argv[sys.argv.index('--')+1:]:continue
    obj.location=(x,y,65.);cam.ortho_scale=span
    s.render.resolution_x=w;s.render.resolution_y=h
    s.render.filepath=str(root/('Bake/'+key+'.exr'))
    b.context.view_layer.update()
    print('RENDER',key,flush=True)
    b.ops.render.render(write_still=True)
    print('Saved',key,'time',time.time()-t0,flush=True)

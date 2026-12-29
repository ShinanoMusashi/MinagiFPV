"""True-scale lighting charts for the original hall. Objects around it keep casting shadows."""
from pathlib import Path
import bpy as b
import math,json,sys,time
root=Path(__file__).resolve().parents[1];dst=root/'Bake'/'Hall';dst.mkdir(parents=True,exist_ok=True)
s=b.context.scene;s.frame_set(66);s.timeline_markers.clear()
s.render.engine='CYCLES'
s.cycles.samples=24;s.cycles.max_bounces=6;s.cycles.use_denoising=True
s.cycles.use_adaptive_sampling=True;s.cycles.adaptive_min_samples=6;s.cycles.adaptive_threshold=.026
s.render.use_persistent_data=True
s.cycles.device='GPU'
pref=b.context.preferences.addons['cycles'].preferences
pref.compute_device_type='METAL';pref.refresh_devices()
for d in pref.devices:d.use=d.type=='METAL'
assert any(d.use for d in pref.devices)
s.render.resolution_percentage=100;s.render.film_transparent=True
s.render.use_border=False;s.render.use_compositing=False
s.render.image_settings.file_format='OPEN_EXR'
s.render.image_settings.color_mode='RGBA';s.render.image_settings.color_depth='16'
s.render.image_settings.exr_codec='ZIP'
s.view_settings.view_transform='Raw';s.view_settings.look='None';s.view_settings.gamma=1.;s.view_settings.exposure=0
a,m,im=json.load(open(root/'Proof/survey.json'))
db,lib=json.load(open(root/'Bake/Native/index.json'))
cam=b.data.cameras.new('Surface');cam.type='ORTHO';cam.ortho_scale=8.64
obj=b.data.objects.new('Surface',cam)
relink=[o for o in s.objects if o.type=='LIGHT' and not o.hide_render];show=[]
pieces=set([211,*range(216,224),*range(243,269)])
for name,(c,n,bo,me,ma,at,mo,vis,hid) in a.items():
    if hid or bo[0]>14 or bo[3]<-59 or bo[1]>56 or bo[4]<6 or bo[5]<.82:continue
    if not c.startswith(('11 ','修','14R','14.1','14.2','14.3','12.5','P   /   11','06 ','07 ')):continue
    o=b.data.objects[name]
    if name in db and int(db[name][0][1:]) in pieces and vis:
        show.append(name)
    else:o.visible_camera=False
    relink.append(o)
for c in list(s.collection.children):s.collection.children.unlink(c)
for o in list(s.collection.objects):s.collection.objects.unlink(o)
for o in relink+[obj]:s.collection.objects.link(o)
s.camera=obj
print('HALL',len(show),'of',len(relink),'pieces',(show[:3]),flush=True)
assert len(show)>24
for idx,key in enumerate(('Front','East','Back','West','Roof')):
    if len(sys.argv)>sys.argv.index('--')+1 and key not in sys.argv[sys.argv.index('--')+1:]:continue
    angle=math.pi*idx*.5
    if idx==4:
        obj.location=(-8.11,29.,24.);obj.rotation_euler=(0.,0.,0.)
    else:
        obj.location=(-8.11+9.3*math.sin(angle),29.-9.3*math.cos(angle),10.25)
        obj.rotation_euler=(math.pi/2,0.,angle)
    s.render.resolution_x=s.render.resolution_y=2048
    b.context.view_layer.update()
    s.render.filepath=str(dst/(key+'.exr'))
    b.ops.render.render(write_still=True)
    print('BAKED',key,flush=True)


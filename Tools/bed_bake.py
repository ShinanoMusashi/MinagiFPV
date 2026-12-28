"""Record the actual coloured 13.2 below-water light field. Keep the UE water, plants & cobbles separate."""
from pathlib import Path
import bpy as b
root=Path(__file__).resolve().parents[1]
s=b.context.scene
s.frame_set(66)
s.timeline_markers.clear()
s.render.engine='CYCLES'
s.cycles.samples=22;s.cycles.use_denoising=False
s.cycles.max_bounces=4
s.cycles.use_adaptive_sampling=True;s.cycles.adaptive_min_samples=6;s.cycles.adaptive_threshold=.042
s.render.use_persistent_data=False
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
relink=[b.data.objects['Sun']]
for c in b.data.collections:
 if c.name.startswith('13.2'):
    relink.extend(o for o in c.objects if o.type=='MESH' and not o.hide_render and 'offshore' not in o.name)
for c in list(s.collection.children):s.collection.children.unlink(c)
for o in list(s.collection.objects):s.collection.objects.unlink(o)
for o in relink:s.collection.objects.link(o)
cam=b.data.cameras.new('Sand');cam.type='ORTHO';cam.ortho_scale=84.;cam.clip_end=200.
obj=b.data.objects.new('Sand',cam);s.collection.objects.link(obj)
obj.location=(0.,-6.75,50.);s.camera=obj
s.render.resolution_x=8192;s.render.resolution_y=1024
s.render.filepath=str(root/'Bake/Sand.exr')
b.context.view_layer.update()
print('Visible',[(o.name,o.visible_camera) for o in relink],flush=True)
b.ops.render.render(write_still=True)

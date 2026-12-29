"""Camera-only floors in the original weather. No write to the linked .blend.
Other objects remain for bounce and contact. Diffuse and radiance are stored separately.
Run with -- [Indoor Apron Court ...] to bake the requested surfaces.
"""
from pathlib import Path
import sys, time, bpy
root=Path(__file__).resolve().parents[1]
names={'Indoor':('NK  Worn screed',0.,5.50,6.40), 'Apron':('R1   •   Root heave    /    east apron',8.75,3.94,9.70)}
names['Court']=(tuple('03   •   Threshold paver %02d'%i for i in range(1,10)),0.,2.86,8.96)
argv=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
s=bpy.context.scene
s.frame_set(66)
s.timeline_markers.clear()
s.render.engine='CYCLES'
s.cycles.device='GPU'
pref=bpy.context.preferences.addons['cycles'].preferences
pref.compute_device_type='METAL'
pref.refresh_devices()
for d in pref.devices:d.use=d.type=='METAL'
if not any(d.use for d in pref.devices):s.cycles.device='CPU'
s.cycles.samples=36
s.cycles.max_bounces=5
s.cycles.use_adaptive_sampling=True
s.cycles.adaptive_min_samples=10
s.cycles.adaptive_threshold=.033
s.cycles.use_denoising=True
s.render.film_transparent=True
s.render.use_persistent_data=True
s.render.use_border=False
s.render.use_compositing=True
s.render.resolution_percentage=100
s.render.resolution_x=4096
s.render.resolution_y=2048
s.render.image_settings.file_format='OPEN_EXR'
s.render.image_settings.color_mode='RGBA'
s.render.image_settings.color_depth='16'
s.render.image_settings.exr_codec='ZIP'
s.view_settings.view_transform='Raw'
s.view_settings.look='None'
s.view_settings.exposure=0.
s.view_settings.gamma=1.
bpy.context.view_layer.use_pass_diffuse_color=True
bpy.context.view_layer.use_pass_normal=True
bpy.context.view_layer.update_render_passes()
g=bpy.data.node_groups.new('Ground','CompositorNodeTree')
s.compositing_node_group=g
g.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
out=g.nodes.new('NodeGroupOutput')
lay=g.nodes.new('CompositorNodeRLayers')
g.links.new(lay.outputs['Image'],out.inputs[0])
files=g.nodes.new('CompositorNodeOutputFile')
files.format.media_type='IMAGE'
files.file_name=''
files.format.file_format='OPEN_EXR'
files.format.color_mode='RGB'
files.format.color_depth='16'
print('AOV',[(a.name,a.enabled) for a in lay.outputs if a.enabled],flush=True)
for label,choices in [('Colour',('DiffCol','Diffuse Color','Diffuse Colour')),('Normal',('Normal',))]:
    src=next((lay.outputs[k] for k in choices if k in lay.outputs),None)
    if src is not None:
        files.file_output_items.new('RGBA',label)
        g.links.new(src,files.inputs[label])
s.camera=None
cam=bpy.data.cameras.new('Plan')
cam.type='ORTHO'
cam.clip_end=120.
plan=bpy.data.objects.new('Plan',cam)
s.collection.objects.link(plan)
s.camera=plan
start=time.monotonic()
# The real-time scene changes the shape, curl and casting footprint of these
# leaves. Their new shadow belongs to the measured contact layer only.
windrows=[ob for ob in s.objects if ob.name in ('NK  Floor • windrows','NK  Windblown • sheltered leaves')]
assert len(windrows)==2
old_visibility=[ob.hide_render for ob in windrows]
for ob in s.objects:
    if ob.type not in ('LIGHT','CAMERA','EMPTY') and ob.visible_camera:
        ob.visible_camera=False
for key,(name,x,y,size) in names.items():
    if argv and key not in argv:continue
    for ob,orig in zip(windrows,old_visibility):
        ob.hide_render=True if key=='Indoor' else orig
    members=[s.objects[n] for n in (name if isinstance(name,tuple) else (name,))]
    assert not any(o.hide_render for o in members)
    for o in members:o.visible_camera=True
    s.render.resolution_y=1024 if key=='Court' else 2048
    plan.location=(x,y,20.)
    cam.ortho_scale=size
    folder=root/'Bake'/key
    folder.mkdir(parents=True,exist_ok=True)
    files.directory=str(folder)+'/'
    s.render.filepath=str(folder/'Lit.exr')
    bpy.context.view_layer.update()
    print('CEMENT',key,len(members),'start',flush=True)
    bpy.ops.render.render(write_still=True)
    print('CEMENT',key,'saved',time.monotonic()-start,flush=True)
    for o in members:o.visible_camera=False

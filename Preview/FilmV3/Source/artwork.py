"""Orthographic material bake of the three original Blender R6 prints.
Work in memory only. Preserve the ink meshes, paper losses, seal and foxing.
The pane's position carries the precomposed result in UE, with its own light.
"""
from pathlib import Path
import bpy as b
from mathutils import Matrix,Vector
import math,sys,json
root=Path(__file__).resolve().parents[3]
out=root/'Proof/FlightCut3/Art'
out.mkdir(exist_ok=True)
ctx=b.context
scene=ctx.scene
scene.frame_set(49)
ctx.view_layer.update()
originals=[o for o in scene.objects]
camera=b.data.objects.new('Copy stand',b.data.cameras.new('Plate back'));scene.collection.objects.link(camera)
camera.data.type='ORTHO';camera.data.clip_start=.01;camera.data.clip_end=3;camera.data.sensor_fit='HORIZONTAL'
scene.timeline_markers.clear()
scene.camera=camera
scene.render.engine='CYCLES'
scene.cycles.device='CPU';scene.cycles.samples=6;scene.cycles.use_denoising=False
scene.cycles.max_bounces=2;scene.cycles.diffuse_bounces=0
scene.render.resolution_x=scene.render.resolution_y=1024;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGB';scene.render.image_settings.color_depth='8'
scene.render.use_compositing=False;scene.render.use_sequencer=False;scene.render.use_border=False
scene.render.film_transparent=False;scene.render.use_persistent_data=False
scene.view_settings.view_transform='Standard';scene.view_settings.look='None';scene.view_settings.exposure=0;scene.view_settings.gamma=1
scene.world=b.data.worlds.new('Neutral card');scene.world.color=(.81,.81,.81)
info={}
for o in originals:
 if o.type in {'MESH','CURVE','LIGHT','FONT','VOLUME','SURFACE'}:o.hide_render=True
processed=set()
for prefix,key in [('NK  Certificate','AkiAward'),('NK  Handbill','AkiGarden'),('NK  湖岸線','AkiLake')]:
 parent=next(o for o in originals if o.name.startswith(prefix))
 pane=next(o for o in parent.children if o.name.startswith('NK  Pane'))
 pts=[parent.matrix_world.inverted()@pane.matrix_world@Vector(x) for x in pane.bound_box]
 w=max(x.x for x in pts)-min(x.x for x in pts);h=max(x.z for x in pts)-min(x.z for x in pts)
 info[key]=dict(matrix=[list(row) for row in parent.matrix_world],width=w,height=h,pane=min(x.y for x in pts))
 scene.render.pixel_aspect_x=max(w/h,1.);scene.render.pixel_aspect_y=max(h/w,1.)
 camera.data.ortho_scale=w
 camera.matrix_world=parent.matrix_world@Matrix.Translation((0,-1.,0))@Matrix.Rotation(math.pi/2,4,'X')
 for a in parent.children:
  if a.type not in ('MESH','CURVE','FONT') or a==pane:continue
  a.hide_render=False
  for slot in a.material_slots:
   m=slot.material
   if not m or m in processed or not m.node_tree:continue
   tree=m.node_tree
   bs=next((n for n in tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
   socket=next((n for n in tree.nodes if n.type=='OUTPUT_MATERIAL' and n.is_active_output),None)
   if not bs or not socket:continue
   emitted=tree.nodes.new('ShaderNodeEmission');color=bs.inputs['Base Color']
   if color.is_linked:tree.links.new(color.links[0].from_socket,emitted.inputs['Color'])
   else:emitted.inputs['Color'].default_value=color.default_value
   tree.links.new(emitted.outputs[0],socket.inputs['Surface']);processed.add(m)
 ctx.view_layer.update()
 scene.render.filepath=str(out/(key+'.png'))
 print('PANEL',key,w,h,len(parent.children),[round(x,3) for x in camera.matrix_world.translation],flush=True)
 b.ops.render.render(write_still=True)
 for a in parent.children:
  if a.type in ('MESH','CURVE','FONT'):a.hide_render=True
(out/'Frames.json').write_text(json.dumps(info,indent=2)+'\n')

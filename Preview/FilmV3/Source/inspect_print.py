import bpy as b,numpy as np
from mathutils import Vector
s=b.context.scene;s.frame_set(49);b.context.view_layer.update()
def val(v):return np.round(np.array(v),6).tolist()
for n in ['NK  Certificate','NK  Handbill','NK  湖岸線']:
 o=next(o for o in s.objects if o.name.startswith(n))
 print('PANEL',o.name,val(o.matrix_world),'scale',val(o.scale))
 for ob in sorted(o.children,key=lambda ob:ob.name):
  if ob.type not in ('MESH','CURVE','FONT'):continue
  M=o.matrix_world.inverted()@ob.matrix_world
  p=np.array([M@Vector(v) for v in ob.bound_box])
  print('   ',ob.name,ob.type,val(p.min(0)),val(p.max(0)),[x.name for x in ob.data.materials],ob.hide_render)
print('range',s.frame_start,s.frame_end)

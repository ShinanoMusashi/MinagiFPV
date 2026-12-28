from pathlib import Path
import bpy as b, numpy as np,math,json
from mathutils import Vector
s=b.context.scene;root=Path(__file__).resolve().parents[1]
s.frame_set(66)
cams={}
for o in s.objects:
 if o.type!='CAMERA':continue
 f=o.matrix_world.to_quaternion() @ Vector((0,0,-1))
 c=o.data
 cams[o.name]=[round(v,5)for v in [*o.matrix_world.translation,math.degrees(math.atan2(-f.y,f.x)),math.degrees(math.asin(f.z)),math.degrees(c.angle_x),c.shift_x,c.shift_y,c.lens]]
print('lens',s.render.resolution_x,s.render.resolution_y,s.view_settings.view_transform,s.view_settings.exposure,s.view_settings.look)
(root/'Proof/cams.json').write_text(json.dumps(cams,ensure_ascii=False,indent=1))
print('cams',len(cams))
for o in s.objects:
 if o.type=='LIGHT' and not o.hide_render:print(o.name,o.data.type,o.data.energy,o.data.color[:],tuple(o.matrix_world.to_quaternion()@Vector((0,0,-1))))

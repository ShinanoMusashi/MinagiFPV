import bpy as b,sys,os,numpy as np,json
from pathlib import Path
from collections import Counter
from mathutils import Vector as V
root=Path(__file__).resolve().parents[1]
s=b.context.scene
s.frame_set(66);b.context.view_layer.update()
out={};mats={};images={};cols={}
for i in b.data.images:
 if i.packed_file:images[i.name]=[i.packed_file.size,list(i.size),i.filepath]
for m in b.data.materials:
 tree=m.node_tree
 ims=[n.image.name for n in tree.nodes if n.type=='TEX_IMAGE' and n.image] if tree else []
 colors=[]
 if tree:
    for n in tree.nodes:
        if n.type not in ('BSDF_PRINCIPLED','MIX_RGB','RGB','MIX','VALTORGB','BSDF_DIFFUSE'):continue
        for inp in list(n.inputs)+list(n.outputs):
            if inp.type=='RGBA'and hasattr(inp,'default_value') and not inp.is_linked and inp.enabled:colors.append([round(x,4)for x in inp.default_value[:3]])
 mats[m.name]=[ims,[round(x,4)for x in m.diffuse_color[:3]],colors]
for o in s.objects:
 if o.type not in ('MESH','CURVE') or o.hide_render:continue
 me=o.data;co=o.users_collection[0];p=np.array([o.matrix_world@V(pt) for pt in o.bound_box])
 n=0 if o.type=='CURVE' else max(0,len(me.loops)-2*len(me.polygons))
 out[o.name]=[co.name,n,[round(float(t),3) for t in np.r_[p.min(0),p.max(0)]],me.name,[ms.material.name if ms.material else '' for ms in o.material_slots], [l.name for l in me.color_attributes]if o.type=='MESH'else[],[m.type for m in o.modifiers if m.show_render],o.visible_camera,co.hide_render]
(root/'Proof/survey.json').write_text(json.dumps([out,mats,images],ensure_ascii=False))
print('survey',len(out),sum(o[1] for o in out.values()),len(mats),len(images))

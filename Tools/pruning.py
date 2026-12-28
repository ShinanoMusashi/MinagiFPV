import bpy as b, numpy as np, json
from pathlib import Path
base=Path(__file__).resolve().parents[1];dst=base/'Bake/Native'
b.context.scene.frame_set(66);b.context.view_layer.update()
for i in b.data.images:
    if i.name in ['LeafSet029_Opacity.png','LeafSet029_Color.png']:
        (dst/i.name).write_bytes(i.packed_file.data)
for o in b.context.scene.objects:
 if o.name.startswith('05B'):
    sel=[v.index for v in o.data.vertices if any(g.weight>.5 for g in v.groups if '15 ' in o.vertex_groups[g.group].name)]
    print(o.name,'CUT',len(sel),len(o.data.vertices))
    np.save(dst/('trimWood' if 'shoots' in o.name else 'trimLeaf'),np.asarray(sel,int))
 if 'Foliage' in o.name and o.name.startswith('NK') and not o.hide_render and o.type=='MESH':
    me=o.data
    print(o.name,'verts',len(me.vertices),'faces',len(me.polygons),str([tuple(p.vertices) for p in me.polygons[:2]]),[u.name for u in me.uv_layers],[m.name[:32] for m in me.materials])
    if o.name.startswith('NK  Eaves ') and len(me.vertices)>150000:
        print(me.color_attributes[0].domain,'first',tuple(me.color_attributes[0].data[0].color),[tuple(round(a,3)for a in y.uv)for y in me.uv_layers.active.data[:9]])


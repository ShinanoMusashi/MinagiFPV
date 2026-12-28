"""Extract a read-only plant and surface catalogue for the real-time derivative."""
import bpy as b, numpy as np, json,sys,time,collections
from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=b.context.scene;s.frame_set(66);b.context.view_layer.update()
db=root/'Bake'/'Native';db.mkdir(exist_ok=True,parents=True)
a,m,im=json.load(open(root/'Proof/survey.json'))
t0=time.time()
def save(me,file):
    def arr(seq,key,k,dtype='f'):
        a=np.empty((len(seq),k),dtype)
        seq.foreach_get(key,a.ravel());return a
    p=arr(me.vertices,'co',3);n=arr(me.vertices,'normal',3)
    me.calc_loop_triangles();tri=arr(me.loop_triangles,'vertices',3,'i')
    q={'p':p,'n':n,'tri':tri,'mm':arr(me.loop_triangles,'material_index',1,'i')[:,0].astype('B')}
    if me.uv_layers:
        li=arr(me.loops,'vertex_index',1,'i')[:,0]
        for i,uv in enumerate(me.uv_layers):
            vert=np.zeros((len(p),2),'f');vert[li]=arr(uv.data,'uv',2);vert[:,1]=1-vert[:,1]
            q['uv'+str(i)]=vert
        q['uv']=q['uv'+str(me.uv_layers.active_index)]
    if me.color_attributes:
        ca=next((i for i in me.color_attributes if i.domain=='POINT'),None)
        if ca:q['col']=arr(ca.data,'color',4)[:,:3]
    np.savez(db/(file+'.npz'),**q)
    return [[i.name for i in me.uv_layers],len(p),len(tri),np.bincount(q['mm'].astype(int)).tolist(),[x.name for x in me.color_attributes]]
catalog={};instances={};legend={};gr=collections.Counter()
for name,(c,nt,bo,g,ma,attrs,mods,vis,hid) in a.items():
    if not vis or hid:continue
    # Keep the original instance transforms. Shared leaves and tufts are stored only once.
    o=b.data.objects[name]
    if o.type!='MESH':continue
    cat=c.split()[0]
    if not(c.startswith(('S03   05','03c','12.5','13.2','13.3','05.','06','07','11','修','09','04 ','P   /   0','S03   03','S03   04')) or cat in ('14R.1','14R.2')):continue
    key=o.data.name
    if key not in catalog:
        fn='M%04d'%len(catalog)
        catalog[key]=fn
        legend[fn]=[name,key,save(o.data,fn)]
    instances[name]=[catalog[key],[list(x)for x in o.matrix_world][:3]]
    gr[cat]+=1
(db/'index.json').write_text(json.dumps([instances,legend],ensure_ascii=False))
print('CACHED',len(catalog),len(instances),gr,time.time()-t0,flush=True)
for key,img in [('Bark','bark_brown_02'),('Slab','concrete_floor_01'),('Chip','damaged_concrete_floor'),('Andesite','Rock010'),('Schist','Rock028'),('Moss','Moss003'),('Planks','worn_planks'),('Patina','concrete_wall_008')]:
    for i in b.data.images:
        if i.name.startswith(img) and i.packed_file:
            j=i.name.lower()
            tag='n' if 'normalgl' in j or 'nor_gl' in j else 'r' if 'rough' in j else 'h' if 'displacement' in j else ''
            if tag:(db/(key+tag+Path(i.name).suffix)).write_bytes(i.packed_file.data)
print('DONE',time.time()-t0,flush=True)

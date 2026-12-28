"""Orthographic plant elements from 15. Sample real twigs and leaf fans, not silhouettes of the level."""
import bpy as b,numpy as np,json,sys,math,time
from pathlib import Path
from mathutils import Euler,Matrix,Vector
root=Path(__file__).resolve().parents[1];src=root/'Bake'/'Native'
out=root/'Bake'/'Plants';out.mkdir(parents=True,exist_ok=True)
instances,legend=json.load(open(src/'index.json'))
s=b.context.scene;s.frame_set(66);s.timeline_markers.clear()
sun=b.data.objects['Sun']
sun.data.angle=.19
for c in list(s.collection.children):s.collection.children.unlink(c)
for ob in list(s.collection.objects):s.collection.objects.unlink(ob)
s.collection.objects.link(sun)
s.render.engine='CYCLES';s.cycles.device='GPU'
s.cycles.max_bounces=3;s.cycles.transparent_max_bounces=8;s.cycles.use_denoising=False
s.cycles.use_adaptive_sampling=True;s.cycles.adaptive_min_samples=4;s.cycles.adaptive_threshold=.075
s.render.use_persistent_data=False
p=b.context.preferences.addons['cycles'].preferences
p.compute_device_type='METAL';p.refresh_devices()
for d in p.devices:d.use=(d.type=='METAL')
assert any(d.use for d in p.devices)
s.render.resolution_percentage=100;s.render.film_transparent=True
s.render.use_border=False;s.render.use_compositing=False;s.render.use_sequencer=False
s.render.image_settings.file_format='OPEN_EXR'
s.render.image_settings.color_mode='RGBA';s.render.image_settings.color_depth='16';s.render.image_settings.exr_codec='ZIP'
s.view_settings.view_transform='Raw';s.view_settings.look='None';s.view_settings.gamma=1.;s.view_settings.exposure=0
cam=b.data.cameras.new('Nursery');cam.type='ORTHO';cam.clip_end=400.
obj=b.data.objects.new('Nursery',cam);s.collection.objects.link(obj)
obj.rotation_euler=(math.pi/2,0,0);obj.location=(0,-86,0);s.camera=obj
rng=np.random.default_rng(1912)
cache={}
def code(j):return 'M%04d'%j
def ref(j):return b.data.objects[legend[code(j)][0]]
def data(j):
 if j not in cache:cache[j]=dict(np.load(src/(code(j)+'.npz')))
 return cache[j]
def basis(d,angle=0):
 w=Vector(d).normalized();u,v,w=map(np.array,(w.orthogonal().normalized(),w.cross(w.orthogonal().normalized()),w))
 return np.array([math.cos(angle)*u+math.sin(angle)*v,math.cos(angle)*v-math.sin(angle)*u,w])
def rot(axis,t):return np.array(Matrix.Rotation(t,3,axis))
def copy(j,p,t,mm=None,col=None):
    old=ref(j).data;me=b.data.meshes.new('Clip')
    me.from_pydata(p.tolist(),[],t.tolist());me.update()
    for mat in old.materials:me.materials.append(mat)
    if mm is not None:me.polygons.foreach_set('material_index',np.ascontiguousarray(mm,dtype='i'))
    if col is not None:
        ca=me.color_attributes.new(name=old.color_attributes[0].name,type='FLOAT_COLOR',domain='POINT')
        ca.data.foreach_set('color',np.ascontiguousarray(np.c_[col,np.ones(len(col))],dtype='f').ravel())
    me.polygons.foreach_set('use_smooth',np.ones(len(t),bool))
    return (me,p)
def young(reps):
    leaf=data(78);shoot=data(77);M=3192
    b0=shoot['p'][:8*M].reshape(-1,8,3)
    d=b0[:,4:].mean(1)-b0[:,:4].mean(1)
    L=np.linalg.norm(d,axis=1)
    pool=np.flatnonzero((L>.31)&(L<.66));leafbits=[];woodbits=[];colors=[]
    for i,h in enumerate(rng.choice(pool,reps,replace=False)):
        start=b0[h,:4].mean(0)
        align=rot('Z',i*2.398)@rot('Y',rng.uniform(.04,.68) if i else .06)@basis(d[h],rng.random()*6)
        a=leaf['p'][280*h:280*(h+1)]
        q=shoot['p'].reshape(-1,8,3)[[h]+list(range(M+5*h,M+5*h+5))].reshape(-1,3)
        leafbits.append((a-start)@align.T); woodbits.append((q-start)@align.T)
        colors.append(leaf['col'][280*h:280*(h+1)])
    return [copy(78,np.vstack(leafbits),leaf['tri'][:reps*280],None,np.vstack(colors)),copy(77,np.vstack(woodbits),shoot['tri'][:reps*48])]
def branch(j):
    q=data(j);p=q['p'];mm=q['mm'];tri=q['tri']
    nn=6 if j in (390,391,395) else 11
    starts=tri[mm==1].reshape(-1,nn,12,3)[:,0].min((1,2))
    roots=p[starts[:,None]+np.arange(8)].reshape(-1,2,4,3).mean(2)
    vec=roots[:,1]-roots[:,0];dist=np.linalg.norm(vec,axis=1)
    i=rng.choice(np.flatnonzero((dist>.76)&(dist<1.46)))
    lo,hi=starts[i],starts[i+1] if i<len(starts)-1 else len(p)
    good=(tri.min(1)>=lo)&(tri.max(1)<hi)&(mm>0)
    local=(p[lo:hi]-roots[i,0])@basis(vec[i],rng.random()*6).T
    return [copy(j,local,tri[good]-lo,mm[good],q['col'][lo:hi])]
def full(j):return [(ref(j).data,data(j)['p'])]
def grid(name,cols,rows,unit,n,seq):
    assert len(seq)==cols*rows
    meta=[]
    for ind,(parts,M,tag) in enumerate(seq):
        points=np.vstack([ps for _,ps in parts])@M.T
        hi=points.max(0);lo=points.min(0)
        offset=(hi+lo)*.5
        side=max((hi-lo)[[0,2]])/.927
        scale=unit/side
        center=np.array([(ind%cols-(cols-1)*.5)*unit,0,((rows-1)*.5-ind//cols)*unit])
        X=Matrix((M*scale).tolist()).to_4x4();X.translation=Vector(center-offset*scale)
        for me,ps in parts:
            ob=b.data.objects.new('Sprig',me);s.collection.objects.link(ob);ob.matrix_world=X
            # A plant should not cast across adjacent cells.
            ob.visible_shadow=False if name=='Clump' else True
        meta.append(dict(id=tag,scale=float(side),origin=(.5-offset[[0,2]]/side).tolist(),extent=(hi-lo).tolist(),M=M.tolist()))
    (out/(name+'.json')).write_text(json.dumps(dict(cols=cols,rows=rows,items=meta)))
    cam.ortho_scale=unit*cols;s.render.resolution_x=n*cols;s.render.resolution_y=n*rows
    s.render.filepath=str(out/(name+'.exr'));s.camera=obj;b.context.view_layer.update()
    print('RENDER',name,len(seq),s.render.resolution_x,s.render.resolution_y,flush=True)
    b.ops.render.render(write_still=True)
    for ob in list(s.collection.objects):
        if ob.type=='MESH':b.data.objects.remove(ob,do_unlink=True)
    print('DONE',name,flush=True)
opts=sys.argv[sys.argv.index('--')+1:];s.cycles.samples=int(opts[0]);fac=float(opts[1])
if 'Sprig' in opts:
 seq=[]
 for h in [1,1,2,2,3,4,4,6]:
    seq.append((young(h),np.eye(3),78))
 for j in [389,393,396,394,389,392,396,394,390,391,395,390,391,395,390,391]:seq.append((branch(j),np.eye(3),j))
 for j in [397,398,399,400,101,101,101,101]:
    seq.append((full(j),rot('X',[-.26,-.66,-.12,-.93][len(seq)%4])@rot('Z',len(seq)*1.65),j))
 grid('Sprig',8,4,2.,int(512*fac),seq)
if 'Clump' in opts:
 seq=[]
 for j in list(range(110,139))+[232,233,234]:
    for h in range(2):
        seq.append((full(j),rot('X',-.12 if h==0 else -.35)@rot('Z',1.5707963*h),j))
 grid('Clump',8,8,1.0,int(384*fac),seq)
if 'Crown' in opts:
 seq=[]
 for j in range(389,397):
    for h in range(2):seq.append((full(j),rot('Z',1.5707963*h),j))
 grid('Crown',4,4,13.,int(768*fac),seq)


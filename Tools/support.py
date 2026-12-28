"""Snapshot the visible station at the approved frame. Coordinates in cm, +Y looks across the lake."""
import bpy as b, numpy as np, json, ctypes as C, struct, re, os, zlib, time
from pathlib import Path
from collections import Counter,defaultdict
root=Path(__file__).resolve().parents[1]
meta,mats,ims=json.load(open(root/'Proof/survey.json'));tex=json.load(open(root/'Proof/textures.json'))
dst=root/'Bake';dst.mkdir(exist_ok=True)
import sys
sys.path.insert(0,str(root/'Tools'))

from mathutils.bvhtree import BVHTree
s=b.context.scene;s.frame_set(66);b.context.view_layer.update();dg=b.context.evaluated_depsgraph_get()
lib=C.CDLL('/Applications/Blender.app/Contents/Resources/lib/libmeshoptimizer.dylib')
simplify=lib.meshopt_simplify
V=C.c_void_p;Z=C.c_size_t
simplify.restype=Z;simplify.argtypes=[V,V,Z,V,Z,Z,Z,C.c_float,C.c_uint,V]
sloppy=lib.meshopt_simplifySloppy;sloppy.restype=Z;sloppy.argtypes=[V,V,Z,V,Z,Z,V,Z,C.c_float,V]
def reduce(p,tri,t,kind):
 if len(tri)<=t*1.08:return tri
 d=np.empty_like(tri)
 if kind in ('herb','chips'):
    # Keep complete original blades and stone fragments, never weld through the gaps.
    starts=tri.min(1)[1:]>np.maximum.accumulate(tri.max(1))[:-1]
    mark=np.cumsum(np.r_[0,starts])
    if mark[-1]>=5:
        counts=np.bincount(mark)
        seed=zlib.crc32(p[:8].tobytes())
        order=np.random.default_rng(seed).permutation(len(counts))
        limit=np.searchsorted(np.cumsum(counts[order]),t)
        keep=np.zeros(len(counts),bool);keep[order[:max(1,limit)]]=True
        if not np.any(counts[keep]>t*1.75):return tri[keep[mark]]
 if kind!='leaves' and len(tri)<1500000:
    size=simplify(d.ctypes.data,tri.ctypes.data,tri.size,p.ctypes.data,len(p),12,t*3,0.8,0,None)//3
    if 0<size<=t*1.48:return d[:size]
 if kind=='leaves':
    # Keep intact groups of leaves, instead of welding empty spaces between branches.
    start=np.linspace(0,max(0,len(tri)-13),max(1,t//12),dtype='i')
    return tri[((start[:,None]//6)*6+np.arange(12)[None,:]).ravel()%len(tri)]
 size=sloppy(d.ctypes.data,tri.ctypes.data,tri.size,p.ctypes.data,len(p),12,None,t*3,1.,None)//3
 if size>max(4,t*.09):return d[:size]
 return tri[np.linspace(0,len(tri)-1,t,dtype='i')]
def setup(k,c,n,bounds,mat,seed):
 x,y,z=(bounds[:3]+bounds[3:])/2;dx,dy,dz=bounds[3:]-bounds[:3];span=max(dx,dy,dz)
 d=abs(x);pre=c.split()[0];f=2;t=2200;kind=''
 if c.startswith(('13.','14.','12.','09 ','S03   05','修   /   04','修   /   03','14R.1','P   /   06','P   /   07')):return
 if c.startswith(('05.1','05.2','05.5','P   /   05','P   /   03')):return
 if pre=='06' and ('Sedges between' in k or 'Fallen camphor' in k):return
 if pre=='03c' and 'Foliage'in k:return
 if pre=='04' and 'Shore'in k:return
 if pre=='06' and n>300000:return
 if pre=='07' and 'Earth' not in c:return
 if pre=='11' and c.split()[2] in ['05','06']:return
 if d>70 and not c.startswith(('12','13')) and span<1.5:return
 if d>40 and not c.startswith(('12','13')) and span<.36:return
 if span<.024:return
 if c.startswith('12'):
    f=0;t=48000 if c.startswith('12.1') else 35000 if c.startswith('12.2') else 30000 if c.startswith('12.3') else 25000 if n>400000 else 660
    if c.startswith('12.5') and 'rail land' in k:t=67000;f=1
    if not c.startswith('12.5') and '森' in mat:kind='leaves'
 elif pre=='13.2':f=4;t=12000
 elif pre=='04':f=3;t=2000
 elif pre=='NK':
    if 'Milk glaze'in mat:return 2000,0,''
    if 'glass'in mat.lower() or '硝子'in mat or 'glaz'in mat.lower() and not 'bead' in mat.lower():return 500,4,''
    if span<.054 and n>100:return
    f=3 if span>.32 and 'Foliage' not in k and 'vine' not in k and 'R5' not in mat else 2
    t=16000 if n>50000 else 2300 if span>1.4 else 150 if span<.29 else 470
    if 'Hedera' in mat:t=max(850,min(55000,n//7));f=2
    if 'small foliage' in mat.lower():t=3800
 elif pre=='S03':
    t=32000 if n>60000 else 4600 if 'Threshold' in k else 2000
    f=3 if '05B' not in k and span>.32 else 2
    if 'Camphor leaves'in k:kind='leaves'
 elif pre=='03c':t=22000
 elif pre.startswith('05.'):t=5300 if n>30000 else 1200
 elif pre=='06':t=12100 if n>300000 else 1300
 elif pre=='07':
    if 'Tripo'in c:t=1250 if d<24 else 455
    elif 'Earth'in c:t=10832 if 'wet loam' in k else 1240
    else:
        if seed%3 and 'Flowers' not in c:return
        t=52 if 'Flowers'in c else 32
 elif pre=='08':
    part=c.split()[2]
    if part=='02':t=1400;f=3
    elif part=='04':t=392 if d<34 else 137;f=3
    elif part=='01':t=525 if d<33 else 185
    elif part=='03':t=118
    elif part=='05':
        if span>10:t=16500
        elif d<39:t=1533;kind='chips';f=4+(17<<8)
        else:return
    else:
        if d>39:return
        t=174 if d<28 else 92;kind='herb';f=4+(20<<8)
 elif pre=='09':
    t=4180 if 'Tripo'in c else 62 if 'stone'in c else 60
    if span>.61:f=3
 elif pre=='10':f=3;t=77000 if n>200000 else 11200
 elif pre=='11':
    part=c.split()[2]
    if part=='01':t=59000;f=3
    elif part in ['02','03','04','07']:f=3;t=30000 if part=='07' else 15600 if part=='04' else 4700
    elif 'ajisai'in mat:t=5160
    elif n>600000:t=6600;kind='leaves'
    elif n>120000:t=1480
    elif span>3:t=338
    else:
        if seed%3==1:return
        t=66
 elif pre=='修':
    if 'tree'in mat:t=7210;f=3
    elif '03' in c[:14]:t=1130;f=3
    elif '02' in c[:14]:t=1270
    else:t=480 if span>3 else 108
 elif pre=='P':
    if '07' in c and n>20000:t=27000;kind='leaves'
    elif n>600000:t=9700;kind='leaves'
    else:t=270 if span>2 else 70
 elif pre=='14R.1':t=654 if span>1 else 233;f=3
 elif pre=='14R.2':t=19000
 elif pre.startswith('14R'):t=1320 if span>.6 else 100;f=3 if span>.6 else 2
 elif pre=='15':
    if 'wire' in c.lower() and span>2:t=3400
    elif 'LeafSet029' in mat:t=2140;f=2
    elif n>200000:t=27400;f=3
    else:t=840 if span>.7 else 96
 else:print('unknown',k,flush=True);t=500
 return t,f,kind
def style(name):
 nm=' '.join(name.lower().split());ref=mats.get(name,[[],[1,1,1],[]])
 imgs=[tex[x]for x in ref[0]if x in tex]
 def has(*args):return any(i in nm for i in args)
 if has('folded drip','aged steel','roof field','zinc apron','mineral wash','zinc','fluted underlay','galvanised apron'):return 'Eave~Wall',(.73,.685,.64),.86
 if has('old posts','ceiling battens','soot & cedar','silvered grain','rain-streaked blocking','torn fibres','bare cedar','reeds','thatch','茅口'):return 'Timber~Wood',(.53,.48,.39),1.36
 if has('milk glaze'):return 'Letter~',(.79,.62,.38),1
 if has('print • blue'):return 'Letter~',(.027,.083,.088),1
 if has('remnant whitewash'):return 'Letter~',(.49,.42,.32),1
 if has('leafset029','雨の蔦'):return 'Vine~Ivy',(.29,.32,.27),0
 if has('glass','硝子'):return 'Pane~',(.79,.84,.77),1
 if has('hedera'):return 'Vine~Ivy',(.68,.79,.57),0
 if has('水たまり'):return 'Paving~Stone',(.7,.78,.82),2.32
 if has('stone ·','masonry','weathered cement','recessed mortar','笠石','rough sill','platform face'):return 'Masonry~Stone',(.7,.77,.8),1.47
 if has('enamel   •   washed'.replace('   ',' '),'frame','powdered','tracking','sill','rolled','jamb','サッシ','pvc','galvanised','aluminum','anodized','アルミ','chalk','enamel','guide','zinc','channel','aluminium','bead','fixed guide'):return 'Sill~Wall',(.97,.916,.805),1.17
 if has('ground 1','forest floor','bank ·','緑陰','ground 2'):return 'Earth~Moss',(.36,.47,.34),2.25
 if has('beam','wood','timber','rafter','board','siding','plank','杉板','grain','檜','柱','joist','runner') and not has('bloom','dead','charcoal','twigs','wire','scuff','scratch','sap','bolt','fluted','端','割れ','fissure','iron','lamp','rivet','steel','stain','leaf','hinge','bracket','tarnish'):return 'Timber~Wood',(.73,.66,.57),1.93
 if has('shallows'):return 'Rock',(.67,.68,.57),1.15
 if has('platform','asphalt','pavement','concrete','水たまり','masonry','block','cement','concrete','sill','tread'):return 'Crack',(.97,1.,1.),2.65
 if has('ground 1','forest floor','bank ·','緑陰','ground 2'):return 'Moss',(.56,.64,.53),2.7
 if has('new growth','maple','shaded','穂','leaf card','greenery','sugi','落葉','fresh shoots','こずえ','楓','sprays','葉','frond','杉の'):return '',(.068,.164,.022),1
 if imgs and imgs[0].startswith(('TP','Hut','Pole','Leaf')):
    return imgs[0],(.98,)*3,0
 if has('crests','mizunara','山裾','森の縁'):return '',(.065,.15,.048),1
 if has('porcelain','kozo','washi','enameled white','shide','paper'):return '',(.77,.74,.62),1
 if has('petal','bloom'):return '',(.70,.63,.37),1
 if has('苔','moss','蘚','velvet','lichen'):return 'Moss',(.64,.75,.50),.6
 if has('blade','leaf','meadow','fern','amphor leaves','ivy','foliage','leader','緑陰','greenery','frond','sedge','tree top','sugi','grove','笹','芽','canopy','bamboo','花','葉'):
    return '',(.065,.16,.019),1
 if has('vermilio','lacquer','crossbar','vermillion','朱'):return '',(.51,.043,.01),1
 if has('red oxide','iron','rust','black','rubber','cable','joint','sumi','gasket','stripping','陰影','錆','wire','epdm','weep','wet check','nail','ink','谷','shadowed','crack','窪','recess','oxide','seam','rot','split','checks','splinter','dust','tarry'):return '',(.037,.026,.02),1
 if has('bark','trunk','tree','cedar','幹','bole','根','branch','桜','twigs','杉皮'):return 'Bark',(.54,.48,.39),1.45
 if has('wood','timber','柱','板','rafter','board','soffit','sleeper','siding','杉','eaves','grain','shutter','roof','檜','oak','runners','deck'):return 'Wood',(.64,.54,.43),1.8
 if has('pvc','enamel','glaz','alumin','chrome','aluminium','bead','channel','サッシ','コー','frame','steel','guide','ironwork','plate','galvan','kick','steel','stamped'):return 'Wall',(.93,.91,.81),1.2
 if has('twine','rope','straw','曝','晒'):return '',(.44,.295,.15),1
 if has('rock','pebbl','andesite','curb','gravel','stone','bould','riprap','grit','ballast','fracture','chip','paving','rubble'):return ('Slate'if 'Slate'in imgs else 'Rock'),(.91,.94,.96),1.4
 if has('concrete','masonry','block','platform','mortar','cement','sill','crushed','apron','tread'):return 'Stone',(.88,.91,.94),2.55
 if has('earth','fill','soil','forest floor','shale','sediment','sand'):return 'Stone',(.36,.36,.22),1.45
 if imgs:return imgs[0],(.85,)*3,1.75
 return '',(.114,.081,.043),1
cache={};stats=Counter();layers=defaultdict(list);ns=Counter();total=0
def getmesh(o,t,kind,mo,colors):
 key=(o.data.name,t,kind) if not mo and o.type=='MESH' else (o.name,t,kind,'eval')
 if key in cache:return cache[key]
 obj=o.evaluated_get(dg)if mo or o.type!='MESH' else None
 me=obj.to_mesh() if obj else o.data
 if not me or not len(me.polygons):
    if obj:obj.to_mesh_clear()
    return []
 p=np.empty((len(me.vertices),3),'f');me.vertices.foreach_get('co',p.ravel())
 n=np.empty_like(p);me.vertices.foreach_get('normal',n.ravel())
 me.calc_loop_triangles();L=me.loop_triangles;tri=np.empty((len(L),3),'I');L.foreach_get('vertices',tri.view('i').ravel())
 mm=np.zeros(len(L),'i')
 if len(me.materials)>1:L.foreach_get('material_index',mm)
 uv=None
 if me.uv_layers.active:
    li=np.empty(len(me.loops),'i');me.loops.foreach_get('vertex_index',li)
    luv=np.empty((len(li),2),'f');me.uv_layers.active.data.foreach_get('uv',luv.ravel())
    uv=np.zeros((len(p),2),'f');uv[li]=luv;uv[:,1]=1-uv[:,1]
 col=None;ca=next((i for i in me.color_attributes if i.name in ('Summer','Blade','Pigment','Sap') and i.domain=='POINT'),None)
 if ca:
    col=np.empty((len(p),4),'f');ca.data.foreach_get('color',col.ravel());col=col[:,:3]
 if obj:obj.to_mesh_clear()
 out=[]
 for i in np.unique(mm):
    tr=tri[mm==i] if len(mm)>0 and mm.max()!=mm.min() else tri
    tr=reduce(p,tr,max(10,int(t*len(tr)/len(tri))),kind)
    if not len(tr):continue
    ix,idx=np.unique(tr.ravel(),return_inverse=True)
    out.append((int(i),p[ix],n[ix],uv[ix] if uv is not None else None,col[ix] if col is not None else None,idx.astype('I').reshape(-1,3)))
 if o.data.users>1:cache[key]=out
 return out
terrain=next(o for o in s.objects if 'pad below the' in o.name)
tt=terrain.data;worldpts=[terrain.matrix_world@v.co for v in tt.vertices]
surface=BVHTree.FromPolygons(worldpts,[p.vertices[:]for p in tt.polygons])
def ground(x,y):
    hit=surface.ray_cast((float(x),float(y),120.),(0.,0.,-1.))[0]
    return hit.z if hit else None
def above(v,tr):
    # Clip triangles at the shoreline rather than dragging the bottom out onto the surface.
    z=v[tr,2]
    both=(z.max(axis=1)>0)&(z.min(axis=1)<0)
    if not np.any(both):return v,tr
    pieces=[tr[~both]];extra=[];nv=len(v)
    def intersect(a,b):
        t=-a[:,2:3]/(b[:,2:3]-a[:,2:3])
        edge=a.copy()
        edge[:,:8]+=t*(b[:,:8]-a[:,:8]);edge[:,2]=0.
        return edge
    for single in [True,False]:
        cross=tr[both];keep=v[cross,2]>=0
        ids=cross[(keep.sum(1)==(1 if single else 2))]
        if len(ids)==0:continue
        q=np.argmax((v[ids,2]>=0)==single,axis=1)
        A,B,C=ids[np.arange(len(ids))[:,None],(q[:,None]+np.arange(3))%3].T
        I=np.arange(nv,nv+len(A));J=I+len(A);nv+=len(A)*2
        extra.extend([intersect(v[A],v[B]),intersect(v[A],v[C])])
        if single:pieces.append(np.stack([A,I,J],1))
        else:pieces.extend([np.stack([I,B,C],1),np.stack([I,C,J],1)])
    return np.concatenate([v]+extra),np.concatenate(pieces).astype('I')
start=time.time()
for it,(name,(c,nt,bo,g,ma,attrs,mods,vis,hid))in enumerate(meta.items()):
 if not vis or hid:continue
 o=b.data.objects[name];seed=zlib.crc32(name.encode());box=np.array(bo)
 setting=setup(name,c,nt,box,ma[0]if ma else '',seed)
 if not setting:continue
 t,f,kind=setting;mat=np.array(o.matrix_world,dtype='f');A=mat[:3,:3];off=mat[:3,3]
 if abs(np.linalg.det(A))<1e-14:continue
 normal=np.linalg.inv(A);rev=np.linalg.det(A)<0
 for j,p,n,uv,vc,tri in getmesh(o,t,kind,'MASK'in mods,attrs):
    nm=ma[j] if j<len(ma) else '';tx,col,scale=style(nm)
    pos=p@A.T+off;norm=n@normal;norm/=np.maximum(.00001,np.linalg.norm(norm,axis=1,keepdims=True))
    if c.startswith(('04','S03','05.4','NK','14R')) and scale>0 and len(tri)<=50:
        # Flat projection per face, including the top surface of the platform.
        ixs=tri.ravel()
        pos=pos[ixs]
        tri=np.arange(len(ixs),dtype='I').reshape(-1,3)
        a0,b0,c0=pos[tri].transpose(1,0,2)
        norm=np.cross(b0-a0,c0-a0)*(-1 if rev else 1)
        norm/=np.maximum(.00001,np.linalg.norm(norm,axis=1,keepdims=True))
        norm=norm.repeat(3,0)
        vc=vc[ixs] if vc is not None else vc
    if '林縁' in name and 'open camphor' in name:
        cen=pos[pos[:,2]<pos[:,2].min()+.18,:2].mean(0);z=ground(*cen)
        if z is not None:
            dif=pos[:,2].min()-z
            pos[:,2]-=np.clip(dif+.85,.6,2.8)*np.clip(1.-(pos[:,2]-pos[:,2].min())/1.45,0,1)
    if name.startswith('NK  Door glass'):tx='Pane~';scale=1;col=(.66,.73,.69)
    if name.startswith('NK  Lens'):tx='Pane~';scale=1
    if name.startswith('R11') and ('Uneven treads' in name or 'Stair bed' in name):tx='Crag~';scale=.94;col=(.97,.92,.79)
    if c.startswith('14R.') and tx in ('Wall','','Stone','Crack') and max(col)>.49:tx='Sill~Wall';scale=1.4
    if c.startswith('04 ') and name=='Riprap':tx='Masonry~Slate';scale=1.15;col=(.67,.6,.51)
    if c.startswith('08 '):
        if 'sleeper' in nm or 'oak' in nm:tx='Oak~Wood';scale=.93;col=(.59,.49,.44)
        elif 'ballast' in nm or 'gravel' in nm or tx=='TP08':tx='Gravel~Stone';scale=.38;col=(.7,.71,.73)
        elif 'steel' in nm or 'band ' in nm or 'iron ' in nm:tx='Track~Rust';scale=1.33;col=(.65,.61,.55) if 'band ' in nm else (.34,.265,.21)
    if kind=='herb':tx='Blade~';scale=1.;col=(.058,.145,.019)
    if c.startswith('07') and 'wet loam' in name:tx='Earth~Moss';scale=1.79;col=(.52,.507,.314)
    if c.startswith('15 '):
        if '焼杉' in nm or 'washed cedar' in nm or '支え' in nm or '腕木' in nm:tx='Bole~Bark';scale=1.39;col=(.243,.234,.194)
        if '錆' in nm or 'forge scale' in nm or '赤錆' in nm:tx='Track~Rust';scale=1.29;col=(.218,.201,.182)
        if '銘' in nm:tx='';col=(.02,.063,.075)
    if c.startswith('NK') and 'Fallen' in name:tx='';col=(.157,.09,.026)
    if c.startswith('11') and 'tripo' not in nm.lower() and ('roof' in nm.lower() or '杉皮' in nm or '萱' in nm or '茅' in nm):tx='Timber~Wood';scale=1.27;col=(.46,.395,.245)
    if c.startswith('10') and tx=='TP10':tx='Lacquer~TP10'
    if c.startswith('11') and '苔' in name and tx=='Moss':tx='Earth~Moss';scale=.77;col=(.46,.54,.35)
    if c.startswith('11') and 'pad below' in name:
        tx='Earth~Moss';scale=2.2;col=(.43,.48,.39)
    if tx=='Crack':tx='Masonry~Stone';scale=1.56;col=(.66,.69,.77)
    if tx=='Moss':tx='Earth~Moss'
    if tx=='Wall':tx='Sill~Wall'
    if c.startswith('12.2'):tx='Moss';scale=19;col=(.6,.75,.45)
    if c.startswith('12.5') and '森の縁' in nm:col=(.031,.09,.025)

    if (f&4)==0 and pos[:,2].min()<-.001:
        tri=tri[(pos[tri,2].max(1)>.002)]
        if not len(tri):continue

    v=np.empty((len(pos),9),'f');v[:,:3]=pos*(100,-100,100);v[:,3:6]=norm*(1,-1,1)
    if tx and scale==0 and uv is not None:v[:,6:8]=uv
    else:
        face=np.argmax(abs(norm),axis=1);v[:,6]=np.where(face==0,pos[:,1],pos[:,0])/max(scale,.01)
        v[:,7]=-np.where(face==2,pos[:,1],pos[:,2])/max(scale,.01)
    if tx=='Oak~Wood':v[:,6:8]=np.c_[pos[:,0]*1.81+pos[:,2]*.69+seed%97,-pos[:,1]*.58+pos[:,2]*.56]
    if tx=='Gravel~Stone':v[:,6:8]=pos[:,:2]*1.74+pos[:,2:]*.18
    if tx=='Bole~Bark':v[:,6:8]=np.c_[pos[:,0]*1.13+pos[:,1]*.72,-pos[:,2]*.68]
    if tx=='Track~Rust':v[:,6:8]=np.c_[pos[:,0]*.86,pos[:,1]*2.+pos[:,2]*1.77]
    color=np.array(col)
    if vc is not None and attrs and not tx and np.mean(vc)>.002 and np.mean(vc)<.49:
        color=vc
    if tx=='Moss' and 'Crests'in nm and vc is not None:color=np.minimum(1.,(vc+.025)*[4.1,2.65,6.0])*np.array([.95,.9,1.])
    if tx=='Moss' and 'pad below'in name:color=np.array([.41,.51,.35])*(.86+.14*np.sin(pos[:,0]*.83+np.sin(pos[:,1]*1.7)))[:,None]
    if tx=='Vine~Ivy' and vc is not None:color=np.array([.224,.265,.248])*(.73+vc[:,:1]*.62)
    if tx=='' and nm in mats:
        rgb=np.array(mats[nm][1][:3])
        if rgb.max()>.01 and rgb.max()<.77 and not (nm.startswith('14R') or 'dark' in nm.lower()) and not np.allclose(rgb,rgb.mean()):color=rgb*(.91 if vc is None else np.clip(vc.mean(1,keepdims=True),.52,1.13))
    if tx=='Pole':color=np.array([.261,.236,.191])
    if kind=='herb':
        if vc is not None:
            if vc.mean()<.42:color=np.clip(vc*[.72,.81,.41],0.,.49)
            else:color=np.clip(vc,.29,1.27)*np.array([.068,.167,.019])
        if 'Flower'in name and 'petal'in nm:color=np.array([.58,.52,.32])
        v[:,3:6]=norm*(1,-1,1)*np.where(norm[:,2:]>0.,1.,-1.)+np.array([0.,0.,.53])
        v[:,3:6]/=np.maximum(1.e-6,np.linalg.norm(v[:,3:6],axis=1,keepdims=True))
    if name.startswith('NK  Roof') and tx=='Sill~Wall':tx='Eave~Wall'
    if c.startswith('NK') and tx=='Masonry~Stone':color=color*np.array([1.32,1.19,.934])
    if 'Paper' in name or c.startswith('05.3'):color=np.array([.58,.53,.41])
    if not ('TP' in tx or tx=='Pole'):color=color*(.82+.27*(seed%107)/107)
    C8=v.view('B')[:,32:];C8[:,:3]=np.clip(color*255,1,255);C8[:,3]=255
    reg=999 if f==0 else min(4,max(-4,round((bo[0]+bo[3])/34)))
    if (f&4)==0 and v[:,2].min()<-.001:v,tri=above(v,tri)
    if tx=='TP05' and c.startswith('05.'):tx='Bole~Bark';v[:,6:8]=np.c_[pos[:,0]*.8+pos[:,1]*.21,-pos[:,2]*.63-pos[:,1]*.47]
    if tx=='Pane~':f=4
    if tx=='Vine~Ivy':f=2
    key=(tx,f,reg)
    layers[key].append((v, (tri[:,::-1]if rev else tri)+ns[key]));ns[key]+=len(v);stats[c.split()[0]]+=len(tri);total+=len(tri)
 if it%1500==0:print('mesh',it,'time',round(time.time()-start,2),'tri',total,flush=True)
if total<300000:raise ValueError(total)
tmp=dst/'Support.tmp'
with open(tmp,'wb')as out:
 out.write(struct.pack('<4sI',b'MNG1',len(layers)))
 for (tx,f,reg),rows in sorted(layers.items()):
    v=np.concatenate([i[0]for i in rows]);tr=np.concatenate([i[1]for i in rows]).astype('<u4')
    assert tr.max()<len(v) and np.isfinite(v[:,:8]).all()
    out.write(struct.pack('<32sIII',tx.encode(),f,len(v),tr.size));v.tofile(out);tr.tofile(out)
tmp.replace(dst/'Support.bin')
summary=dict(triangles=total,vertices=sum(ns.values()),sections=len(layers),by_part=dict(stats),cache=len(cache))
(root/'Proof/support.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2))
print(summary, 'time',round(time.time()-start,2))

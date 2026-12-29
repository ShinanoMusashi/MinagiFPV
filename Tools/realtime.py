"""Compile the measured geometry and paired light data into game and planar-capture batches.
Flags 1 contact, 2 direct shadow, 4 skip in the lake, 8 lake-only, 16 shadow-only. Upper bits are cull metres.
The proxy surfaces have no collision and cannot occlude the real flight scene.
"""
from nursery import *
from horizon import boundaries,stitch
from litter import season
from draw_order import groups as render_groups
from pack import read
from collections import Counter
import argparse
opts=argparse.ArgumentParser(description=__doc__)
opts.add_argument('--reference',action='store_true',help='write a pre-cache twin for the triangle audit')
opts.add_argument('--output',type=Path,help='export separately from the active flight scene')
opts=opts.parse_args()
logfile=root/'Proof/export.json'
if opts.reference:
    def render_groups(key,flags,v,t,L):
        yield key,flags,v,t,L
    flight=root/'Proof/Unordered'
if opts.output or opts.reference:
    if opts.output:flight=opts.output
    flight.mkdir(parents=True,exist_ok=True)
    logfile=flight/'export.json'
base=bake/'LightMesh.bin'
vis=bake/'LightMesh.sun'
rng=np.random.default_rng(1978)
bins={}
out=[]
measure={key:Counter() for key in ('flight','reflection','shadow','collision','batches')}
def add(ty,f,v,t,light):
 assert v.shape[1]==9 and len(v)==len(light) and t.max()<len(v)
 assert not(f&8) or not (f&7)
 for key,pick in [('flight',not f&24),('reflection',not f&4),('shadow',f&2),('collision',f&1)]:
    if pick:measure[key][ty]+=len(t)
 for row in render_groups(ty,f,v,np.ascontiguousarray(t,'I'),np.ascontiguousarray(light,'u1')):
    measure['batches'][ty]+=1
    out.append(row)
def proxy(ty,key,v,t,light):
 b=bins.setdefault((ty,key),[0,[],[],[]])
 b[1].append(v);b[2].append(t+b[0]);b[3].append(light);b[0]+=len(v)
def pack_mirror(key,v,t,l):
    spec={
      'Bole~Bark':(.099,[.115,.084,.046]),'Crag~':(.081,[.138,.136,.122]),
      'Stone~':(.26,[.144,.139,.12]),'Reef~TP09':(.21,[.097,.093,.068]),
      'Spray~Sprig':(.52,None),'Sward~Clump':(.38,None),'TP11':(.122,[.073,.045,.024]),'Hall~ScanHall':(.134,[.077,.049,.029]),
      'TP04':(.064,[.361,.313,.278]),'TP01':(.07,[.062,.085,.089]),'TP02':(.13,[.36,.35,.293]),
      'Earth~Moss':(.12,[.075,.105,.038]),'Timber~Wood':(.13,[.184,.119,.076]),
      'Eave~Wall':(.127,[.071,.068,.056]),'Masonry~Stone':(.19,[.17,.142,.112]),
      'Masonry~Slate':(1.,[.082,.081,.071]),'Sill~Wall':(.28,[.327,.295,.242]),
      'Court~ScanCourt':(.085,[.119,.117,.105]),'Screed~ScanIndoor':(.10,[.149,.114,.078]),'Apron~ScanApron':(.042,[.132,.128,.113]),
      'Trestle~Hutaf19':(.059,[.137,.092,.061]),
      'Paving~Stone':(.091,[.168,.165,.146]),'Gravel~Stone':(.045,[.092,.081,.077]),
      'Pole':(.46,[.128,.094,.06]),'Hutaf19':(.14,[.169,.096,.055]),
      'Hutaf2c':(.18,[.176,.107,.079]),'Oak~Wood':(.04,[.108,.079,.058]),
      'Vine~Ivy':(.061,[.051,.113,.006]),'Ajisai~TP06':(.078,[.053,.084,.036]),
      'Straw~':(.063,[1.,1.,1.]),'Track~Rust':(.22,[.19,.11,.072]),
      '':(.066,[.84,.806,.791])}
    if key not in spec:return
    qty,base_tint=spec[key]
    is_leaf=base_tint is None
    # Never merge across independent leaf islands. Keep each leaf cluster intact.
    if is_leaf:
        # Contiguous runs of indices with no shared vertex start new islands,
        # including partial cards along the tile boundaries.
        starts=t.min(1)[1:]>np.maximum.accumulate(t.max(1))[:-1]
        islands=np.cumsum(np.r_[0,starts])
        tr=t[rng.random(islands[-1]+1)[islands]<qty]
        if len(tr)==0:return
    else:
        tr=decimate(v[:,:3]*.01,t,max(24,int(qty*len(t))),True)
    idx,tr=selected(tr);s=v[idx].copy()
    loc=s[:,:3].mean(0)
    if is_leaf:
        ty='ReflectionLeaf~'+key.split('~')[-1]
    else:
        ty='Reflection~'
        color=s.view('B')[:,32:35]/255.
        if key=='Hall~ScanHall':color=np.maximum(.46,color*.25+.65)
        if key=='Bole~Bark': color=np.minimum(color*1.21,.97)
        # The floor colour channels hold rim, moisture and sediment masks, never tint.
        if key in ('Screed~ScanIndoor','Apron~ScanApron','Court~ScanCourt'):color=np.ones_like(color)
        hue=np.asarray(base_tint)[None,:]*color
        if key=='Ajisai~TP06':hue[::13]=[.078,.129,.26]
        colour(s,hue)
    proxy(ty,int(np.clip(round(loc[0]/2200),-2,2)),s,tr,l[idx])
# Solid shadow casters need only the light-space silhouette. The original surface
# keeps normals, contact lighting and collision. Don't simplify holes in leaves or window trim.
def shadow_shell(ty,f,v,t,L):
    if not f&2 or len(t)<4050:return f
    reduction={'Bole~Bark':.218,'Crag~':.19,'Stone~':.21,'Ajisai~TP06':.19,
        'Reef~TP09':.244,'TP11':.33,'Hall~ScanHall':.41,'Lacquer~TP10':.27,'Timber~Wood':.42,
        'Court~ScanCourt':.12,'Trestle~Hutaf19':.31,'Apron~ScanApron':.12,'Screed~ScanIndoor':.14,
        'Paving~Stone':.28,'TP02':.27,'TP01':.32}.get(ty)
    if not reduction:return f
    q=decimate(v[:,:3]*.01,t,int(len(t)*reduction),True)
    if not len(q) or len(q)>.76*len(t):return f
    idx,tri=selected(q)
    add('Reflection~',22+(f&~255),v[idx],tri,L[idx])
    return f&~2
def split_near(ty,f,v,t,light,cell):
    xy=v[t[:,0],:2]
    key=np.floor(xy[:,0]/cell).astype(int)*200+np.floor(xy[:,1]/cell).astype(int)
    order=np.argsort(key,kind='stable');tags=key[order]
    for tr in np.split(order,np.flatnonzero(tags[1:]!=tags[:-1])+1):
        ix,tri=selected(t[tr])
        add(ty,f,v[ix],tri,light[ix])
def trim_spurs(v):
    # The far tips of the two nearest headlands occupy only a few pixels
    # in a shore-level depth map. Use elevation from above at those tips.
    height=np.load(bake/'Ridge/CAP.npy',mmap_mode='r')
    p=v[:,:3]*.01
    angle=np.abs(np.arctan2(p[:,0],p[:,1]))
    influence=sat((.75-angle)/.239)
    col,row=np.rint(p[:,:2]*[4096./1072.,-4096./1072.]+2047.5).astype(int).T
    h=np.full(len(p),-12.,'f')
    for i in (-5,-2,0,2,5):
        for j in (-5,-2,0,2,5):
            d=height[row+i,col+j,4].astype('f')
            h=np.maximum(h,np.where(d>0.,172.-d,-12.))
    # The submerged toes are below 0m. A peak from a neighbouring tree can otherwise
    # prop up a narrow fin just above the surface. Bias to the measured centre there.
    centre=172.-height[row,col,4].astype('f')
    keep=sat((h-.9)/2.8)
    sampled=centre+(h-centre)*(.11+.89*keep)
    permitted=np.maximum(-.38,sampled*1.114+.03-.28*(1.-keep))
    alter=influence*(p[:,2]>permitted)
    v[:,2]-=(p[:,2]-permitted)*alter*100.
edges=boundaries(bake/'Ridges.bin')
with open(vis,'rb')as s:
    tag,bsize,num=struct.unpack('<4sII',s.read(12))
    assert bsize==base.stat().st_size and tag==b'SUN2'
    for k,(ty,f,v,t) in enumerate(raw(base)):
        key,fl,n,nt=struct.unpack('<32sIII',s.read(44))
        assert (key.strip(b'\0').decode(),fl,n,nt)==(ty,f,len(v),t.size)
        L=np.fromfile(s,'u1',len(v)*2).reshape(-1,2)
        if ty.endswith('N') and ty.startswith('Rid'):v,t,L=stitch(ty,v,t,L,edges)
        if ty=='RidPS':trim_spurs(v)
        if ty=='Drift~Ivy':v,t,L=season(v,t,L)
        if not f&4 and not (ty.startswith('Rid') or ty in ('Far~Crown','Far~Sprig','Cedar~','Lacquer~TP10','Ground~Moss')):
            pack_mirror(ty,v,t,L)
            f|=4
        # Tiny metalwork, masking on ivy, small blooms and bedding are already shadowed in the bake.
        if ty in ('Vine~Ivy','Gravel~Stone','Straw~','Sward~Clump','TP04','Oak~Wood','Earth~Moss'):
            f&=~2
        f=shadow_shell(ty,f,v,t,L)
        if ty=='Blade~' and (f>>8) and len(t)>68000:
            split_near(ty,f,v,t,L,1100)
        elif ty=='Bole~Bark' and len(t)>67000:
            split_near(ty,f,v,t,L,1370)
        elif ty=='StoneBed~':
            split_near(ty,(f&255)+(21<<8),v,t,L,850)
        else:add(ty,f,v,t,L)
    assert k+1==num and not s.read()
for (ty,key),(n,v,t,l) in bins.items():
    add(ty,8,np.concatenate(v),np.concatenate(t),np.concatenate(l))
# A shared nadir survey closes the backs of the spurs at altitude. Like the seven original
# capture layers, these meshes are emissive, distant and excluded from near-field occlusion.
if (bake/'Capes.bin').exists():
    for ty,f,v,t in raw(bake/'Capes.bin'):
        assert ty.startswith('Rid') and not f&3
        add(ty,f,v,t,np.tile(np.array([[211,200]],'u1'),(len(v),1)))
body=flight/'Minagi.bin.tmp';sky=flight/'Minagi.sun.tmp'
with open(body,'wb')as mesh,open(sky,'wb')as s:
    mesh.write(struct.pack('<4sI',b'MNG1',len(out)))
    s.write(struct.pack('<4sII',b'SUN2',0,len(out)))
    for ty,f,v,t,l in out:
        head=struct.pack('<32sIII',ty.encode(),f,len(v),t.size)
        mesh.write(head);s.write(head)
        v.tofile(mesh);t.tofile(mesh);l.tofile(s)
    s.seek(4);s.write(struct.pack('<I',mesh.tell()))
body.replace(flight/'Minagi.bin');sky.replace(flight/'Minagi.sun')
report={k:sum(v.values())for k,v in measure.items()}
report.update(total=sum(len(t) for _,_,v,t,l in out),vertices=sum(len(v) for _,_,v,t,l in out))
print(report,flush=True)
logfile.write_text(json.dumps(dict(report,detail=measure),indent=2))


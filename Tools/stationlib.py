"""Mesh stream helpers shared by the offline station baking tools."""
from pathlib import Path
import numpy as np,struct,collections,json
root=Path(__file__).resolve().parents[1]
bake=root/'Bake'
tiles=root/'Tools/Textures'
flight=root/'Content/Flight'
def srgb(x):
    return np.where(x<.0031308,x*12.92,1.055*np.maximum(0,x)**(1/2.4)-.055)
def raster(file,data):
    import OpenImageIO as oi
    pix=np.ascontiguousarray(np.clip(data*255+.5,0,255).astype('u1'))
    h,w,c=pix.shape
    # Store straight coverage for sampling in Unreal.
    import zlib
    header=struct.pack('>IIBBBBB',w,h,8,6 if c==4 else 2,0,0,0)
    def ck(t,d):return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    raw=np.hstack((np.zeros((h,1),'u1'),pix.reshape(h,-1)))
    with open(file,'wb')as f:
        f.write(b'\x89PNG\r\n\x1a\n'+ck(b'IHDR',header)+ck(b'IDAT',zlib.compress(raw.tobytes(),2))+ck(b'IEND',b''))
def unit(v):
    return v/np.maximum(1e-8,np.linalg.norm(v,axis=-1,keepdims=True))
def sat(x):return np.clip(x,0,1)
def colour(v,rgba):
    p=v.view('B')[:,32:]
    rgb=np.asarray(rgba)
    p[:,:3]=np.clip(rgb[...,:3]*255+.5,0,255)
    p[:,3]=np.clip(rgb[...,3]*255+.5,0,255) if rgb.shape[-1]==4 else 255
def coords(p,n,uv,rgb):
    v=np.empty((len(p),9),'f')
    v[:,:3]=p*(100,-100,100);v[:,3:6]=np.asarray(n)*(1,-1,1)
    v[:,6:8]=uv
    colour(v,rgb)
    return v
def raw(filename):
    with open(filename,'rb')as f:
        magic,n=struct.unpack('<4sI',f.read(8));assert magic==b'MNG1'
        for j in range(n):
            ty,fl,nv,ni=struct.unpack('<32sIII',f.read(44))
            p=np.fromfile(f,'f',nv*9).reshape(-1,9);ii=np.fromfile(f,'I',ni).reshape(-1,3)
            yield ty.strip(b'\0').decode(),fl,p,ii
        assert not f.read()
class Scene:
    def __init__(self):
        self.layers=collections.defaultdict(list)
        self.stats=collections.Counter()
        self.sizes=collections.Counter()
    def add(self,key,flags,tile,v,tri):
        if not len(tri):return
        t=key,int(flags),int(tile)
        self.layers[t].append((v,np.asarray(tri,dtype='I').reshape(-1,3)+self.sizes[t]))
        self.sizes[t]+=len(v);self.stats[key]+=int(tri.size//3)
    def save(self,file,report=None):
        stage=file.with_suffix('.tmp')
        with open(stage,'wb')as f:
            f.write(struct.pack('<4sI',b'MNG1',len(self.layers)))
            for (key,fl,reg),r in sorted(self.layers.items()):
                v=np.concatenate([p for p,q in r]);i=np.concatenate([q for p,q in r])
                assert i.max()<len(v) and np.isfinite(v[:,:8]).all(),key
                assert v.dtype=='f' and i.dtype=='I' and len(key)<32
                f.write(struct.pack('<32sIII',key.encode(),fl,len(v),i.size))
                v.tofile(f);i.tofile(f)
        stage.replace(file)
        stats=dict(triangles=sum(self.stats.values()),vertices=sum(self.sizes.values()),groups=len(self.layers),by_surface=dict(self.stats))
        if report:(root/'Proof'/report).write_text(json.dumps(stats,indent=2))
        print(file.name,stats['triangles'],stats['vertices'],stats['groups'],flush=True)
def combine(parts,filename,summary):
    stats=collections.Counter();nv=0;n=0
    path=filename.with_suffix('.new')
    with open(path,'wb') as f:
        f.write(struct.pack('<4sI',b'MNG1',0))
        for part in parts:
            for ty,fl,p,ix in raw(part):
                f.write(struct.pack('<32sIII',ty.encode(),fl,len(p),ix.size));p.tofile(f);ix.tofile(f)
                n+=1;stats[ty]+=len(ix);nv+=len(p)
        f.seek(0);f.write(struct.pack('<4sI',b'MNG1',n))
    path.replace(filename)
    (root/'Proof'/summary).write_text(json.dumps(dict(groups=n,triangles=sum(stats.values()),vertices=nv,surfaces=dict(stats)),indent=2))
    print(filename.name,sum(stats.values()),nv,n,flush=True)

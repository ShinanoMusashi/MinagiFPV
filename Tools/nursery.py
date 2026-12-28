"""Shared tools for preserving the positions of the Blender instances and placing fixed sprays."""
from stationlib import *
import functools,ctypes as C,zlib
native=bake/'Native'
db,library=json.load(open(native/'index.json'));info,materials,images=json.load(open(root/'Proof/survey.json'))
def ident(j):return 'M%04d'%j
@functools.lru_cache(maxsize=15)
def data(j):
 return dict(np.load(native/(ident(j)+'.npz')))
def instances(ns):
 return [(k,int(i[1:]),np.asarray(mat,'f')) for k,(i,mat) in db.items() if int(i[1:]) in ns]
def xform(p,M):
 return p@M[:,:3].T+M[:,3]
def normal(n,M):
 return unit(n@np.linalg.inv(M[:,:3]))
def mirror(t,M):
 return t[:,::-1] if np.linalg.det(M[:,:3])<0 else t
def seed(name):return zlib.crc32(name.encode())
def selected(tr):
 ix,t=np.unique(tr.ravel(),return_inverse=True);return ix,t.astype('I').reshape(-1,3)
lib=C.CDLL('/Applications/Blender.app/Contents/Resources/lib/libmeshoptimizer.dylib')
V=C.c_void_p;Z=C.c_size_t
simplify=lib.meshopt_simplify
simplify.restype=Z;simplify.argtypes=[V,V,Z,V,Z,Z,Z,C.c_float,C.c_uint,V]
sloppy=lib.meshopt_simplifySloppy;sloppy.restype=Z;sloppy.argtypes=[V,V,Z,V,Z,Z,V,Z,C.c_float,V]
def decimate(p,t,num,force=False):
 if len(t)<=num*1.05:return t
 ix,t0=selected(t)
 x=np.ascontiguousarray(p[ix],dtype='f')
 tr=np.ascontiguousarray(t0,dtype='I')
 out=np.empty_like(tr)
 sz=simplify(out.ctypes.data,tr.ctypes.data,tr.size,x.ctypes.data,len(x),12,num*3,0.9,0,None)//3
 if sz>num*1.45 and force:sz=sloppy(out.ctypes.data,tr.ctypes.data,tr.size,x.ctypes.data,len(x),12,None,num*3,1.,None)//3
 if sz==0:return t
 return ix[out[:sz]]
def lut(key):
 m=json.load(open(bake/('Plants/'+key+'.json')))
 return tuple(np.array([e[v] for e in m['items']],'f')for v in ('origin','scale'))+(m['cols'],m['rows'])
atlas={key:lut(key)for key in ('Sprig','Clump','Crown')}
def rig(q):
 r=np.array([0.,0.,1.],'f')
 u=unit(np.cross(q,np.where(abs(q[:,2:])>.90,[0,1,0],r)))
 return u,np.cross(q,u)
def right(q,h):
 u,v=rig(q)
 return u*np.cos(h)[:,None]+v*np.sin(h)[:,None]
def floating(r):return np.asarray(r,dtype='f').reshape(-1,1)
def cards(sheet,idx,p,u,v,hue,norm=None,bend=0.,extra=0.):
 # u and v are the authored local axes. They never track the player.
 idx=np.asarray(idx,int).ravel();O,S,N,M=atlas[sheet]
 anchor=O[idx];scale=S[idx,None]
 if bend:
    st=np.array([[0,0],[1,0],[0,.53],[1,.53],[0,1],[1,1]],'f')
    base=[[0,1,2],[2,1,3],[2,3,4],[4,3,5]]
 else:
    st=np.array([[0,0],[1,0],[0,1],[1,1]],'f')
    base=[[0,1,2],[2,1,3]]
 a=(st[None,:,:]-anchor[:,None,:])*scale[:,None,:]
 ps=p[:,None,:]+a[:,:,0:1]*u[:,None,:]+a[:,:,1:2]*v[:,None,:]
 normal0=unit(np.cross(u,v))
 if bend:
    ps[:,2:4]+=normal0[:,None,:]*(scale[:,None,:]*bend)
    ps[:,4:6,2]-=scale*bend*.55
 if norm is None:norm=unit(normal0*.39+np.array([0.,0.,.79]))
 norm=np.broadcast_to(np.asarray(norm)[:,None,:],ps.shape)
 uv=(np.column_stack([idx%N,idx//N])[:,None,:]+(st[:,0:2]*[1,-1]+[0,1]))/[N,M]
 tint=(.69+.37*st[:,1])[None,:,None]*np.broadcast_to(np.asarray(hue),(len(p),3))[:,None,:]
 if extra:tint*=1+extra*(st[None,:,0:1]-.5)
 verts=coords(ps.reshape(-1,3),norm.reshape(-1,3),uv.reshape(-1,2),tint.reshape(-1,3))
 if sheet in ('Sprig','Clump'):
    # Bend only beyond the root. Alpha is a per-vertex wind weight, independent of the leaf cut-out.
    root0=anchor[:,1:]
    motion=sat((st[None,:,1]-root0)/np.maximum(.18,1.-root0))
    verts.view('B')[:,35]=np.round(motion.ravel()*255).astype('B')
 t=(np.arange(len(p))[:,None,None]*len(st)+np.asarray(base)[None,:,:]).astype('I')
 return verts,t.reshape(-1,3)
def tubes(a,b,r0,r1,col,ns=4):
 d=unit(b-a);U,V=rig(d)
 phi=np.arange(ns)*2*np.pi/ns
 n=U[:,None,:]*np.cos(phi[None,:,None])+V[:,None,:]*np.sin(phi[None,:,None])
 ps=np.stack([a[:,None,:]+n*floating(r0)[:,None,:],b[:,None,:]+n*floating(r1)[:,None,:]],axis=1)
 ns0=np.repeat(n[:,None],2,axis=1)
 base=np.arange(ns);last=(base+1)%ns
 ix=np.concatenate([np.stack([base,last,base+ns],1),np.stack([last,last+ns,base+ns],1)])
 t=ix[None,:,:]+np.arange(len(a))[:,None,None]*ns*2
 verts=coords(ps.reshape(-1,3),ns0.reshape(-1,3),ps[:,:,:,[0,2]].reshape(-1,2),np.broadcast_to(col,(len(a),3)).repeat(2*ns,axis=0))
 return verts,t.reshape(-1,3)
def tile(x,span=17.):return max(-10,min(10,round(float(x)/span)))
def boxv(p,n,rgb,sc=1.35):
 return coords(p,n,np.stack([(p[:,0]+p[:,1]*.32)/sc,(-p[:,2]*.91-p[:,1]*.70)/sc],axis=1),rgb)
def pieces(scene,key,flags,v,tr,size=16,by_y=False):
 if not len(tr):return
 centers=v[tr[:,0],:3]
 tag=np.floor(centers[:,0]/(size*100)).astype(int)
 if by_y:tag+=np.floor(centers[:,1]/(size*100)).astype(int)*1000
 for j in np.unique(tag):
    idx,t=selected(tr[tag==j]);scene.add(key,flags,int(j),v[idx],t)
def to_plane(x,y):
 terrain=data(240);q=terrain['p'].reshape(193,217,3)
 # Find the nearest cell of the original regular slope using its own axes.
 if abs(q[0,0,0]-q[0,1,0])<.001:q=q.transpose(1,0,2)
 ix=np.clip(np.searchsorted(q[0,:,0],x),1,q.shape[1]-1)
 iy=np.clip(np.searchsorted(q[:,0,1],y),1,q.shape[0]-1)
 a=q[iy-1,ix-1];b=q[iy-1,ix];c=q[iy,ix-1];d=q[iy,ix]
 tx=sat((x-a[...,0])/(b[...,0]-a[...,0]));ty=sat((y-a[...,1])/(c[...,1]-a[...,1]))
 return (1-ty)*((1-tx)*a[...,2]+tx*b[...,2])+ty*((1-tx)*c[...,2]+tx*d[...,2])


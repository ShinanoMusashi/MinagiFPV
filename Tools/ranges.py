"""Build angularly sampled terrain meshes from Cycles' linear RGBA and Z passes."""
from stationlib import *
def blur(x,steps):
    for _ in range(steps):
        p=np.pad(x,1,mode='edge')
        x=x*.40+.15*(p[:-2,1:-1]+p[2:,1:-1]+p[1:-1,:-2]+p[1:-1,2:])
    return x
def layer(name,step):
    data=np.load(bake/('Ridge/'+name+'.npy'),mmap_mode='r')
    h,w=data.shape[:2]
    assert (h,w)==(1024,8192)
    fg=data[:,:,4]>30
    # Masked tree fringe with a little color bleed to protect mips.
    a=np.asarray(data[:,:,3],'f')
    a*=np.where(fg,1,np.where(a>.42,1,.0))
    good=a>.03
    col=data[:,:,:3].astype('f')/np.maximum(.05,a[:,:,None])
    rim=~good
    for j in range(5):
        for axis,d in ((0,1),(0,-1),(1,-1),(1,1)):
            loc=rim&np.roll(good,d,axis)
            y,x=np.nonzero(loc)
            col[y,x]=col[(y-(axis==0)*d)%h,(x-(axis==1)*d)%w]
            rim[y,x]=False;good[y,x]=True
    tex=np.dstack((srgb(np.minimum(1,col)),a))[::-1]
    if name.endswith('N'):
        tex=tex.reshape(h//2,2,w//2,2,4).mean((1,3))
    raster(tiles/('Rid'+name+'.png'),tex)
    del col,tex
    # The points describe visible facets at their measured depths. Regularize
    # sub-pixel foliage offsets while keeping valley parallax and ridge heights.
    def block(x):
        return x.reshape(h//step,step,w//step,step).sum((1,3),dtype='f')
    d=np.array(data[:,:,4],'f')
    nd=block(fg);inside=nd>0
    weights=blur(nd,8)
    means=blur(block(d),8)/np.maximum(.001,weights)
    weight=weights>.01
    means[~weight]=0
    for _ in range(6):
        nb=blur(weight.astype('f'),1)
        sel=(nb>0)&~weight
        means[sel]=(blur(means,1)/np.maximum(.001,nb))[sel]
        weight[sel]=True
    means=blur(means,2)
    means=np.maximum.accumulate(means,0)
    p=np.pad(means,((1,1),(1,1)),mode='edge')
    D=(p[:-1,:-1]+p[1:,:-1]+p[:-1,1:]+p[1:,1:])*.25
    M,N=inside.shape
    U,V=np.meshgrid(np.linspace(0,1,N+1),np.linspace(0,1,M+1))
    az=(U-.5)*np.pi+(np.pi if name.endswith('N')else 0.)
    lat=V*np.pi/8
    xyz=np.stack([-np.sin(az)*np.cos(lat),-np.cos(az)*np.cos(lat),np.sin(lat)],-1)*D[:,:,None]
    xyz[0,:,2]=-.26
    uv=np.stack([U,1-V],-1);p=xyz.reshape(-1,3)
    quads=np.arange((M+1)*(N+1)).reshape(M+1,N+1)[:-1,:-1][blur(inside.astype('f'),1)>.001]
    ids=(quads[:,None]+np.array([0,N+1,1,1,N+1,N+2])).reshape(-1,3)
    ii,t=np.unique(ids.ravel(),return_inverse=True)
    v=coords(p[ii],unit(-p[ii]),uv.reshape(-1,2)[ii],np.ones(3))
    mesh.add('Rid'+name,0,0,v,t.reshape(-1,3))
    print(name,len(ii),len(ids),np.percentile(D[D>1],[0,5,50,95,100]).round(),flush=True)
mesh=Scene()
for name in ('PS','BS','CS','FS','PN','CN','FN'):layer(name,16 if name.endswith('S') else 32)
mesh.save(bake/'Ridges.bin','ridges.json')

"""Terrain behind the visible shores of the coves, sampled from an ortho Cycles pass.
The elevation field lives in real metres. It changes the high views without a camera swap.
"""
from nursery import *
from pack import read
a=np.load(bake/'Ridge/CAP.npy',mmap_mode='r')
assert a.shape==(4096,4096,5)
N=len(a);L=1072.
z=172.-np.asarray(a[:,:,4],'f')
ok=(z>-5.7)&(z<80.)
z[~ok]=-6.
# Submerged foot gives the transition to the water a real, irregular shoreline.
def grid(x):return x.reshape(N//8,8,N//8,8)
h=grid(z).mean((1,3))
crown=grid(z).max((1,3))
height=h*.721+crown*.279
def soft(v):
    p=np.pad(v,1,mode='edge')
    return (.52*v+.12*(p[:-2,1:-1]+p[2:,1:-1]+p[1:-1,:-2]+p[1:-1,2:]))
height=soft(height)-.68
g=len(height)
U,V=np.meshgrid((np.arange(g)+.5)/g,(np.arange(g)+.5)/g)
X=(U-.5)*L;Y=(V-.5)*L
r=np.hypot(X,Y)
# Keep the detailed vertical survey on the exposed fronts of the promontories.
height-=1.52*sat((r-160.)/280.)
# Cut the upper surface at the reverse depth envelope of the measured front slopes.
# It fills disocclusions viewed from altitude but stays behind individual trees from the platform.
def inverse_height():
    angle=np.arctan2(-X,-Y)
    bound=np.zeros_like(X)
    for key,f,v,t in raw(bake/'Ridges.bin'):
        if key.startswith('RidF'):continue
        north=key.endswith('N')
        nu=256 if north else 512
        nv=nu//8
        d=np.full((nv+1,nu+1),1300.,'f')
        vi=np.rint((1.-v[:,7])*nv).astype(int)
        ui=np.rint(v[:,6]*nu).astype(int)
        d[vi,ui]=np.linalg.norm(v[:,:3],axis=1)*.01
        a=.5+angle/np.pi
        if north:a=np.remainder(a+1.,2.)
        rows,cols=np.nonzero((a>=0.)&(a<1.))
        val=a[rows,cols]*nu;j=val.astype(int);w=val-j
        D=d[:,j]*(1-w)+d[:,j+1]*w
        phi=np.arange(nv+1)*np.pi/(nu)
        rho=r[rows,cols]
        # Keep a margin for the horizontal baseline between platform ends.
        vert=phi[:,None]*((D*np.cos(phi)[:,None])<(rho-3.25))
        elev=np.maximum(0.,vert.max(0)-.81*np.pi/nu)
        bound[rows,cols]=np.maximum(bound[rows,cols],rho*np.tan(elev))
    return bound
limit=inverse_height()
height=np.minimum(height,soft(limit)-.447)
height=np.clip(height,-5.,52.)
p=np.stack((X,Y,height),-1)
uv=np.stack((U,1.-V),-1)
sel=np.maximum.reduce((height[:-1,:-1],height[1:,:-1],height[:-1,1:],height[1:,1:]))>-.151
tri=(np.arange(g*g).reshape(g,g)[:-1,:-1][sel,None]+np.array([0,g,1,1,g,g+1])).reshape(-1,3)
v=coords(p.reshape(-1,3),[0,0,1],uv.reshape(-1,2),[1,1,1])
# Eight culling cells keep most of the back side outside both the lens and the planar capture.
centres=p.reshape(-1,3)[tri[:,0]]
tags=np.floor(np.arctan2(centres[:,1],centres[:,0])*4./np.pi)
scene=Scene()
for i in np.unique(tags):
    part=tri[tags==i]
    ix,t=selected(part)
    mesh=decimate(v[ix,:3]*.01,t,int(len(part)*.42),False)
    chosen,f=selected(mesh)
    scene.add('RidTop',0,int(i),v[ix[chosen]],f)
scene.save(bake/'Capes.bin','capes.json')
if '--geometry' in __import__('sys').argv:raise SystemExit(0)
tile=np.asarray(a[:,:,:3],'f')
land=np.where(ok[:,:,None],tile*np.array([.827,.89,.85],'f'),np.array([.063,.104,.086],'f'))
# The image is an albedo on the height mesh, including its baked cloud shadows.
raster(tiles/'RidTop.png',srgb(sat(land[::-1])))


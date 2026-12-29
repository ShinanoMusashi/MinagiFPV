"""Fragments in the actual broken edges of the nine entrance slabs.

Generate in the measured hollows only. The fine pieces have their own facets
and get the same occlusion and sun as the rest of the paving during export.
They never affect collision, reflection or the solid silhouette.
"""
from runoff import survey
from stationlib import *
def between():
    decks=[(v,t) for k,f,v,t in raw(bake/'Support.bin') if k=='Court~ScanCourt']
    if not decks:return []
    assert len(decks)==1
    h,w=512,2048
    z=survey(*decks[0],w,h)
    dy=2.24/h
    v,u=np.indices((h,w))
    x=(u+.5)*dy-4.48
    y=(v+.5)*dy-3.98
    near=(np.abs(x)<3.979)&(y>-3.92)&(y<-1.809)
    # Test the existing bed (1.542 m) against the actual upper concrete.
    surface=np.maximum(z,1.542)
    rng=np.random.default_rng(432027)
    # Denser, smaller pieces beneath broken lips, some open dark silt.
    variation=.37+.25*np.sin(x*9.+y*22.)+.17*np.cos(x*39.-y*17.)+.21*rng.random(z.shape)
    heavy=(np.abs(x)<.19)&(np.abs(y+2.41)<.178)
    prob=(.12+.39*variation+.24*heavy)*np.where(surface<1.5424,1.,.198)
    mask=near&(surface<1.5469)&(rng.random(z.shape)<prob)
    yy,xx=np.where(mask)
    n=len(yy)
    loc=np.column_stack((x[mask],y[mask],surface[mask]))
    loc[:,:2]+=rng.uniform(-.43,.43,(n,2))*dy
    # A broken asymmetric five-sided flake. Vary orientation independently
    # of colour. Sink the rim to stop backs from showing in close flight.
    shape=(rng.random(n)**2)
    radius=.0012+shape*.0054
    height=.00042+radius*rng.uniform(.39,.81,n)
    angle=np.arange(5)*np.pi*.4+rng.uniform(0.,2.*np.pi,(n,1),)+rng.uniform(-.23,.23,(n,5))
    rr=rng.uniform(.74,1.2,(n,5))*radius[:,None]
    pts=np.zeros((n,6,3),'f')
    pts[:,:5]=np.stack([np.cos(angle)*rr,np.sin(angle)*rr*rng.uniform(.55,1.07,(n,1)),rng.uniform(-.00168,-.00012,(n,5))],2)
    pts[:,5,:2]=rng.uniform(-.21,.21,(n,2))*radius[:,None]
    pts[:,5,2]=height
    tris=np.array([[5,(i+1)%5,i]for i in range(5)])
    faces=pts[:,tris,:]+loc[:,None,None,:]
    a,b,c=faces.transpose(2,0,1,3)
    norm=unit(np.cross(c-a,b-a))
    normal=unit(norm+.58*np.array([0.,0.,1.]))
    assert np.min(normal[:,:,2])>0
    normal=np.repeat(normal.reshape(-1,3),3,0)
    val=rng.choice([.077,.141,.198,.277,.354,.475],n,p=[.18,.29,.23,.19,.089,.021])
    tint=val[:,None]*rng.uniform(.81,1.19,(n,3))*[1.12,1.013,.848]
    p=faces.reshape(-1,3)
    data=np.empty((len(p),9),'f')
    data[:,:3]=p*100;data[:,3:6]=normal
    data[:,6:8]=p[:,:2]*2.92
    colour(data,np.repeat(tint,15,0))
    path=bake/'Spalls.bin'
    scene=Scene()
    scene.add('Fines~Slate',4+(12<<8),0,data,np.arange(len(p),dtype='I').reshape(-1,3))
    scene.save(path)
    print('Spalled chips',n,'centre',int(heavy[mask].sum()))
    return ['Spalls']


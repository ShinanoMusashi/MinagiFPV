"""Baked drainage and contact maps for three non-overlapping pavement charts.
R damp edges, G shallow films of water, B soft local occlusion. All in
linear space. No view-dependent values, full-size light or shadows in here.
"""
from stationlib import *
from litter import season
from heapq import heappush,heappop

def survey(verts,tri,w,h):
    # Upper envelope, including both shoulders of an eroded joint. At most
    # a few million candidate samples even for the long, thin triangles.
    xy=verts[:,6:8]*[w,h]-.5
    pos=xy[tri]
    low=np.ceil(pos.min(1)).astype('i')
    n=np.maximum(0,np.floor(pos.max(1)).astype('i')-low+1)
    area=n[:,0]*n[:,1]
    ids=np.repeat(np.arange(len(n)),area)
    px=np.arange(len(ids))-np.repeat(np.cumsum(area)-area,area)
    x=low[ids,0]+px%n[ids,0]
    y=low[ids,1]+px//n[ids,0]
    a,b,c=pos.transpose(1,0,2)
    u=b-a;v=c-a
    det=u[:,0]*v[:,1]-u[:,1]*v[:,0]
    inv=np.divide(1.,det,out=np.zeros_like(det),where=np.abs(det)>1.e-7)
    dx=x-a[ids,0];dy=y-a[ids,1]
    du=(dx*v[ids,1]-dy*v[ids,0])*inv[ids]
    dv=(dy*u[ids,0]-dx*u[ids,1])*inv[ids]
    valid=(du>=-1.e-6)&(dv>=-1.e-6)&(du+dv<=1.000001)&(inv[ids]!=0)
    j,k,l=verts[tri,2].T
    val=(j[ids]+(k-j)[ids]*du+(l-j)[ids]*dv)*.01
    z=np.zeros((h,w),'f')
    np.maximum.at(z,(y[valid],x[valid]),val[valid])
    return z

def pond(z):
    # Priority flood from the exposed edge. A raised area by the trunk must
    # not grow a puddle just because it is in the shade.
    h,w=z.shape
    seen=np.zeros((h,w),'u1')
    border=[]
    out=z.copy()
    for y in range(h):
        for x in (range(w) if y in (0,h-1) else (0,w-1)):
            seen[y,x]=1
            heappush(border,(float(z[y,x]),y,x))
    while border:
        line,y,x=heappop(border)
        for j,i in ((y,x-1),(y,x+1),(y-1,x),(y+1,x)):
            if j<0 or i<0 or j>=h or i>=w or seen[j,i]:continue
            seen[j,i]=1
            val=max(line,float(z[j,i]))
            out[j,i]=val
            heappush(border,(val,j,i))
    return out-z

def ss(a,b,x):
    q=sat((x-a)/(b-a))
    return q*q*(3-2*q)

def blur(m,n=1):
    for k in range(n):
        for j in (0,1):m=.25*(2*m+np.roll(m,1,j)+np.roll(m,-1,j))
    return m

def spread(m,n=1):
    for k in range(n):
        for j in (0,1):m=np.maximum(m,np.maximum(np.roll(m,1,j),np.roll(m,-1,j)))
    return m

def value(rng,U,V,span):
    a=U*span;b=V*span*(U.shape[0]/U.shape[1])
    x=a.astype(int);y=b.astype(int)
    grid=rng.random((y.max()+2,x.max()+2))
    u=ss(0.,1.,a-x);v=ss(0.,1.,b-y)
    return (grid[y,x]*(1-u)+grid[y,x+1]*u)*(1-v)+(grid[y+1,x]*(1-u)+grid[y+1,x+1]*u)*v-.5

def chart(name,shape,west,south,dx,dy,section,near):
    h,w=shape
    v,t=section
    z=survey(v,t,w,h)
    rng=np.random.default_rng(633+int(dx*100.))
    V,U=np.indices(shape,dtype='f')
    V=(V+.5)/h;U=(U+.5)/w
    X=west+dx*U;Y=south+dy*V
    valid=z>1.47
    assert np.mean(valid)>.745
    small=value(rng,U,V,89)
    mid=value(rng,U,V,41)
    large=value(rng,U,V,14)
    g=large*.32+mid*.28+small*.203+.125*value(rng,U,V,227)+.073*value(rng,U,V,461)
    occlusion=np.zeros_like(z)
    for tag,cloud in near:
        if tag=='Bole' and name!='Apron':continue
        pts=cloud*.01
        ix=((pts[:,0]-west)*w/dx).astype(int);iy=((pts[:,1]-south)*h/dy).astype(int)
        ok=(ix>=0)&(ix<w)&(iy>=0)&(iy<h)
        ix=ix[ok];iy=iy[ok]
        height=pts[ok,2]-z[iy,ix]
        m=np.zeros_like(z)
        if tag=='Trestle':
            a=1.-ss(.003,.059,np.abs(height))
            np.maximum.at(m,(iy,ix),a)
            m=blur(spread(m,2),2)*.73+blur(spread(m,5),19)*.47
        elif tag=='Bole':
            a=1.-ss(.023,.134,np.abs(height))
            np.maximum.at(m,(iy,ix),a)
            m=blur(spread(m,2),5)*.66+blur(spread(m,7),24)*.42
        else:
            # Only the lowest few millimetres of a curl touch the ground.
            a=1.-ss(.001,.0095,np.abs(height))
            np.maximum.at(m,(iy,ix),a)
            m=blur(m,1)*.629+blur(spread(m),2)*.246
        occlusion=np.maximum(m,occlusion)
    if name=='Screed':
        sill=1.-ss(.023,.109+g*.112,-3.94-Y)
        walls=ss(2.783,3.127,np.abs(X)+.148*g)+ss(6.518,7.011,-Y+.149*g)
        wet=(.59+g)*sill+.47*walls+.211*(1.-ss(.07,.47,-3.94-Y))*(1.+g)
        pool=np.zeros_like(z)
    else:
        if name=='Apron':
            mask=pond(np.where(valid,z,0.))*1000
            mask=np.where(valid,mask,0)
            print('Retained mm',np.percentile(mask[valid],[5,50,75,90,95,99,99.9]))
            def ellipse(cx,cy,rx,ry):
                return np.exp(-((X-cx)/rx)**2-((Y-cy)/ry)**2)
            # Cap the water level after evaporation. Keep only two broad,
            # shallow depressions and a damp strip near the shaded root.
            wind=ellipse(5.37,-2.64,1.21,.53)+ellipse(10.72,-3.18,1.46,.46)
            mm=1000*(1.5506-z)+g*1.19
            retained=ss(-1.3,.76,mm)*ss(.132,.648,wind+.281*g)
            dive=ss(.26,2.1,mask+.41*g)
            pool=(.84*retained+.57*dive*ss(.23,.62,wind+.37*g))*ss(1.54,1.549,z)
            wet=ss(-3.47,1.4,mm)*ss(.01,.315,wind+.205*g)+.19*dive+.48*occlusion
            raster(root/'Proof/ApronDrain.png',np.dstack((sat(1.-(z-1.549)*38)*valid,ss(.05,2.,mask),occlusion)))
        else:
            # Concrete below the step dries from the lake side first.
            strip=1.-ss(.018,.283,Y+3.934+g*.22)
            wet=ss(-.23,.29,g)*(.235+.475*strip)+.241*strip
            # Court uses G for the chipped millimetres around open joints.
            # It never borrows the water coverage of the tree apron.
            pool=blur(1.-ss(1.5418,1.5489,z),3)
    out=np.stack([wet,pool,occlusion],2)
    print(name,'damp',round((wet[valid]>.316).mean(),4),'edge' if name=='Court' else 'wet',round((pool[valid]>.45).mean(),4),'contact',round((occlusion[valid]>.208).mean(),4))
    return sat(out)

def bake_masks():
    contact=[];surfaces={}
    for k,f,v,t in raw(bake/'LightMesh.bin'):
        key=k.split('~')[0]
        if key in ('Screed','Apron','Court'):surfaces[key]=(v,t)
        if key in ('Trestle','Bole','Drift'):
            if key=='Drift':
                v,t,_=season(v,t,np.zeros((len(v),2),'u1'))
            low=v[(v[:,2]>131)&(v[:,2]<194),:3]
            if len(low):contact.append((key,low))
    mask=np.zeros((2048,2048,3),'f')
    mask[:1024]=chart('Apron',(1024,2048),3.90,-6.365,9.7,4.85,surfaces['Apron'],contact)
    mask[1024:1536]=chart('Court',(512,2048),-4.48,-3.98,8.96,2.24,surfaces['Court'],contact)
    mask[1536:,:1024]=chart('Screed',(512,1024),-3.2,-7.1,6.40,3.20,surfaces['Screed'],contact)
    raster(tiles/'ReliefRain.png',mask)
if __name__=='__main__':bake_masks()


"""Groundcover: the station's own tufts, flower heads, hydrangeas, ferns and shrubs."""
from nursery import *
scene=Scene();rng=np.random.default_rng(522)
up=np.array([0.,0.,1.])
def flowers():
    # Conserve the individual blue flower heads and original UV charts on all hero bushes.
    for j in [101,102,103,104]:
        q=data(j)
        for hero in [True,False]:
            ix,t=selected(decimate(q['p'],q['tri'],16800 if hero else 8250,True))
            for k,_,M in instances([j]):
                if k.startswith('06')!=hero:continue
                a=M[:,3];P=xform(q['p'][ix],M);N=normal(q['n'][ix],M)
                coat=rng.uniform([.73,.79,.75],[.96,.98,.98])
                vc=coat*(.65+.39*sat((P[:,2:]-a[2])*.27+q['p'][ix,2:]*.9))
                v=coords(P,N,q['uv'][ix],vc)
                scene.add('Ajisai~TP06',2 if hero else 6+(50<<8),tile(a[0]),v,mirror(t,M))
def small():
    # Authored high-detail blades traced by the previous material pass.
    for j in (420,421):
        q=data(j);p=q['p'];m=q['mm'];t=q['tri'];palette=np.array([[.112,.14,.026],[.053,.143,.017],[.081,.126,.012],[.19,.135,.042]]) if j==420 else np.array([[.092,.138,.014],[.049,.139,.016],[.194,.178,.045]])
        col=np.empty_like(p);col[t.flatten()]=np.repeat(palette[m],3,0)
        col*=q['col']
        n=q['n'];n=unit(n*np.sign(n[:,2:])+.49*up)
        v=coords(p,n,[0.,0.],col)
        pieces(scene,'Blade~',4+(29<<8),v,t,14)
def emit(key,pts,M,idx,hue,size,flags,blade=False,nfaces=2):
    # Non-coplanar leaves in two to four planes with varying roll, inclinations and arcs.
    N=len(pts);sheet='Clump' if key=='Sward' else 'Sprig'
    for step in range(nfaces):
        h=np.pi*step/nfaces
        across=M[:,:,0]*np.cos(h)-M[:,:,1]*np.sin(h)
        axis=M[:,:,2]
        slope=(np.sin(h)*M[:,:,0]+np.cos(h)*M[:,:,1])
        u=across*size[:,None]
        v=(axis+(rng.uniform(-.21,.28,N)[:,None] if blade else rng.uniform(-.38,.34,N)[:,None])*slope)*size[:,None]
        if step>=2:
            v=v*.72+slope*.66*size[:,None]
        ind=idx+(step%2 if blade else 0)
        nor=unit(up*.73+unit(slope)*rng.uniform(-.52,.59,(N,1)))
        v0,t=cards(sheet,ind,pts,u,v,hue*rng.uniform(.87,1.09,(N,1)),nor,.086,.17)
        pieces(scene,key+'~'+sheet,flags,v0,t,18)
def on_stairs(x,y):
    # The original frond geometry is reserved for the narrow walk from the room to the temple.
    return (x>-12.38)&(x< -3.08)&(y>5.31)&(y<25.8)
def understory():
    total=0
    for j in range(232,236):
        fronds=instances([j])
        mesh=data(j)
        t,m,p=mesh['tri'],mesh['mm'],mesh['p']
        base=np.array([materials[k][1][:3] for k in info[fronds[0][0]][4]])
        col=np.zeros_like(p);col[t.ravel()]=base[m.repeat(3)]
        col=col*mesh['col']*[1.37,1.55,1.72]
        # Keep every original leaflet, flatten the pencil-thin stems into a strip.
        faces=t[m>0]
        starts=t[m==0].reshape(-1,12,3).min((1,2))
        stem=(starts[:,None,None]+np.array([[0,2,4],[2,6,4]])).reshape(-1,3)
        all_tr=np.vstack((faces,stem))
        ix,q=selected(all_tr)
        uv=np.zeros((len(p),2),'f')
        leaves=faces.reshape(-1,4,3).min((1,2))
        uv[leaves[:,None]+np.arange(5)]=[[.5,0],[.0,.49],[.50,.5],[1.,.49],[.5,1.]]
        n=mesh['n'][ix]
        n=unit(n*np.where(n[:,2:]>0.,1.,-1.)+.294*up)
        for name,_,mat in fronds:
            x,y,z=mat[:,3]
            if not on_stairs(x,y):continue
            total+=1
            v=coords(xform(p[ix],mat),normal(n,mat),uv[ix],col[ix])
            # The highest-frequency layer is backed by the existing bent clumps at distance.
            scene.add('Fern~',4+(17<<8),int(y//4)*20+int(x//4),v,mirror(q,mat))
    print('ground ferns',total,flush=True)
def grass():
    loc=instances(range(110,139))+instances(range(198,211))+instances(range(232,236))
    ids=np.asarray([j for k,j,M in loc])
    M=np.stack([m for k,j,m in loc]);p=M[:,:,3].copy();a=M[:,:,:3]
    near=(abs(p[:,0])<58)&(p[:,1]<36)
    p=p[near];a=a[near];ids=ids[near]
    n=len(p);print('tufts',n,flush=True)
    idx=(ids-110)*2;idx[ids>=232]=58+2*(ids[ids>=232]%3)
    other=(ids>=198)&(ids<232)
    idx[other]=2*rng.choice([9,13,14,15,16,17,18,20,21],other.sum())
    # Duplicate the role and footprints of 07's large, mixed, old clumps with bent blade groups.
    idx[ids==110]=2*rng.choice([2,9,14,16,17],sum(ids==110))
    weedy=(idx>=44)&(idx<58)
    idx[ids==111]=2
    sz=np.where(other,1.23,1.12)*rng.uniform(.88,1.12,n)
    sz[ids==110]*=1.23
    sz[(ids>=232)&on_stairs(p[:,0],p[:,1])]*=.58
    waterside=p[:,1]<-.55
    sz[waterside]*=np.where(other[waterside],.55,.846)
    sz[waterside]*=1.-.29*np.exp(-.7*p[waterside,0]**2)
    sz[other]*=np.clip((p[other,2]+.15)*1.32,.61,1.06)
    sz[(p[:,1]<-1.91)&(ids==112)]*=.68
    p[:,2]-=.010
    dry=rng.random((n,1))
    color=(dry*[.94,.86,.53]+(1.-dry)*[.52,.71,.48])*rng.uniform(.68,1.,(n,1))
    color[weedy]=[.95,.9,.84];color[ids>=232]*=[.85,.87,.91]
    for group in (0,1):
        hit=((p[:,1]>6.4)|(abs(p[:,0])>35))==bool(group)
        emit('Sward',p[hit],a[hit],idx[hit],color[hit],sz[hit],(6 if group else 2)+(53<<8),True,2 if group else 3)
    # The trefoil and tripo bunches also issue a ring of true blades, visible looking down.
    sel=np.where((ids==110)|(ids==111)|(ids==112)|((abs(p[:,0])<31)&(p[:,1]<6.3)&(~weedy)&(rng.random(len(p))<.21)))[0]
    pi=np.repeat(sel,31);rn=len(pi);phi=rng.uniform(0,2*np.pi,rn)
    fwd=np.c_[np.cos(phi),np.sin(phi),np.zeros(rn)];lat=np.cross(fwd,up)
    fac=(np.clip(np.linalg.norm(a[pi,:,2],axis=1),.28,1.15)*np.where(waterside[pi],.74,1.))[:,None]
    origin=p[pi]+fac*fwd*rng.uniform(.002,.095,(rn,1))
    d=rng.uniform(.09,.34,(rn,1))*fac
    w=fac*rng.uniform(.003,.014,(rn,1))
    mid=origin+d*.61*up+fwd*d*rng.uniform(.117,.329,(rn,1))
    end=mid+d*(up*rng.uniform(-.16,.47,(rn,1))+fwd*rng.uniform(.16,.52,(rn,1)))
    ps=np.stack([origin-w*lat,origin+w*lat,mid-w*.64*lat,mid+w*.64*lat,end],axis=1)
    normal=unit(up*.81+fwd*.47)
    col=np.array([.25,.34,.78,.86,1.12])[None,:,None]*color[pi,None,:]*np.array([.19,.30,.044])*rng.uniform(.61,1.31,(rn,1,1))
    vs=coords(ps.reshape(-1,3),normal.repeat(5,0),[0,0],col.reshape(-1,3))
    ts=(np.arange(rn)[:,None,None]*5+np.array([[0,1,2],[1,3,2],[2,3,4]])).reshape(-1,3)
    pieces(scene,'Blade~',4+(28<<8),vs,ts,13)
@functools.lru_cache(maxsize=8)
def twigs(j):
    # Preserve the three curved spans of each laurel. Midribs live in leaf coordinates.
    k,_,M=instances([j])[0]
    q=data(j);p=q['p'];t=q['tri']
    palette=np.array([materials[mat][1][:3] for mat in info[k][4]])
    col=np.zeros_like(p);col[t.flatten()]=np.repeat(palette[q['mm']],3,0)
    col*=q['col']*[1.15,1.08,1.76]
    cursor=0;leaves=[];sticks=[]
    for twig in range(13):
        for level in range(5):
            sticks.extend([[cursor,cursor+2,cursor+5],[cursor+2,cursor+7,cursor+5]])
            cursor+=10
            if level==0:continue
            for side in range(2):
                sticks.extend([[cursor,cursor+2,cursor+4],[cursor+2,cursor+6,cursor+4]])
                cursor+=8
                for l in range(6):
                    if j<300:
                        leaves.extend((cursor+np.array([[0,1,2],[0,2,3],[1,4,2],[3,2,4]])).tolist())
                        cursor+=5
                    else:
                        # The high-detail bush has nine rows of three vertices per blade.
                        keep=np.array([1,6,8,12,13,14,18,20,25])
                        patch=np.array([[0,1,2],[1,4,2],[1,3,4],[2,4,5],[3,6,4],[5,4,7],[6,7,4],[6,8,7]])
                        leaves.extend((cursor+32+keep[patch]).tolist())
                        cursor+=59
    assert cursor==len(p)
    out=[]
    for verts,stem in [(leaves,False),(sticks,True)]:
        ix,t=selected(np.asarray(verts));n=q['n'][ix]
        uv=np.zeros((len(ix),2),'f')
        if not stem:
            layout=[[.5,0],[0,.5],[.5,.5],[1,.5],[.5,1]] if j<300 else [
                [.5,0],[.131,.25],[.869,.25],[0,.5],[.5,.5],[1,.5],[.143,.75],[.857,.75],[.5,1]]
            stride=len(layout)
            uv=np.tile(np.array(layout,'f'),(len(ix)//stride,1))
            ref=n[::stride]+n[stride//2::stride]+n[stride-1::stride]
            n=unit(n*np.where(ref[:,2:]>=0.,1.,-1.).repeat(stride,0)+.068*up)
        out.append((p[ix],n,col[ix],t,uv))
    return out
def bush():
    group=instances([230,231,236,237,397,398,399,400])
    M=np.stack([t for k,j,t in group])
    pts=M[:,:,3].copy();size=rng.uniform(.9,1.35,len(pts));a=M[:,:,:3];n=len(a)
    high=np.asarray(['梢' in k for k,j,t in group])
    idx=rng.integers(24,28,n)
    color=rng.uniform([.48,.47,.35],[.72,.83,.63],(n,3))
    size[high]*=1.42
    x,y,z=pts.T
    beside=(x> -13.2)&(x< -3.32)&(y>4.8)&(y<24.4)&(z<9.3)&~high
    for plant in np.where(beside)[0]:
        k,j,transform=group[plant]
        for layer,(p0,n0,c0,t,uv) in enumerate(twigs(j)):
            v=coords(xform(p0,transform),normal(n0,transform),uv,c0)
            scene.add('Twig~' if layer else 'Fern~',4+(29<<8),int(y[plant]//6)*10+int((x[plant]+14.)//5),v,mirror(t,transform))
    print('Detail shrubs',beside.sum(),flush=True)
    size[~high&~beside]*=.86
    size[beside]*=.53
    for h in (True,False):
        ix=(high==h)&(~beside|((np.arange(len(pts))%3)==1))
        emit('Spray',pts[ix],a[ix],idx[ix],color[ix],size[ix],2 if h else 6+(51<<8),False,3)
    # Additional scattered growth on the original bare margins of the slope. Leave the path free.
    x=rng.uniform(-36.2,36.2,14400);y=rng.uniform(3.7,29.,len(x))
    z=to_plane(x,y)
    good=(z>.63)&((x< -10.54)|(x> -4.32))&((abs(x)>13.45)|(y>8.65))&((abs(x)<28)|(y>4.27))
    good&=(np.cos(.56*x-2.3*np.sin(1.34*y))+.64*np.sin(.47*y)+rng.normal(0,1.11,len(x))>-.26)
    good&=~((x>-13.15)&(x< -3.4)&(y<24)&(np.sin(x*4.6+y*3.2)>-.314))
    p=np.stack([x[good],y[good],z[good]-.044],1);n=len(p)
    h=rng.random(n)*6.28
    M=np.array([[np.cos(h),np.sin(h),np.zeros(n)],[-np.sin(h),np.cos(h),np.zeros(n)],[np.zeros(n),np.zeros(n),np.ones(n)]]).transpose(2,0,1)
    v=rng.uniform(.29,1.29,n)*(.39+.61*sat((p[:,1]-3.8)/3.7))
    tone=rng.uniform([.26,.35,.24],[.71,.79,.59],(n,3))
    emit('Spray',p,M,rng.integers(24,28,n),tone,v,2+(48<<8),False,2)
flowers();small();grass();bush();understory()
scene.save(bake/'Verge.bin','verge.json')

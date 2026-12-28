"""05/11/12. Rebuild an open crown instead of reducing the trees to solid volumes."""
from nursery import *
from pack import read
rng=np.random.default_rng(81226)
scene=Scene()
up=np.array([0.,0.,1.])
def wood(j,limit):
    q=data(j);p,n,t=q['p'],q['n'],q['tri']
    atlas=read(tiles/'TP05.png')
    uv=q['uv0'][t].mean(1)
    r,g,b=atlas[np.int32(uv[:,1]*len(atlas))%len(atlas),np.int32(uv[:,0]*len(atlas))%len(atlas),:3].T
    v=p[t].mean(1)
    green=(g>r*.97)&(g>b*1.13)&(v[:,2]>3.64)
    # Above the forks, remove mostly green geometry. The hundreds of thousands
    # of vertices in the original hull are replaced by open sprays at their roots.
    keep=~green
    t=decimate(p,t[keep],limit,True)
    ix,t=selected(t)
    P=p[ix];N=n[ix];uv=q['uv1'][ix].copy()
    # Split the back seam on the cylindrical grain, so no triangle stretches over it.
    bad=np.ptp(uv[t,0],axis=1)>1.85
    if bad.any():
        edge=t[bad].ravel()
        piv=uv[edge].copy();piv[:,0]+=4.*(piv[:,0]<0.)
        t[bad]=(np.arange(len(edge))+len(uv)).reshape(-1,3)
        uv=np.vstack([uv,piv]);P=np.vstack([P,P[edge]]);N=np.vstack([N,N[edge]])
    return P,N,uv,t
def camphor():
    for j,num in [(76,115000),(388,6650)]:
        p,n,uv,t=wood(j,num)
        print('bark',j,len(t),len(p),flush=True)
        for k,_,M in instances({j}):
            P=xform(p,M);N=normal(n,M)
            if j==388:
                cen=P[P[:,2]<P[:,2].min()+.26,:2].mean(0)
                if abs(cen[0])<37 and 0<cen[1]<59:
                    z=to_plane(*cen)
                    gap=P[:,2].min()-z
                    P[:,2]-=np.clip(gap+.55,.03,2.15)*sat(1-(P[:,2]-P[:,2].min())/1.75)
            z=p[:,2];rad=np.sqrt(p[:,0]**2+p[:,1]**2)
            light=.47+.42*sat((z+.03)*2.9)+.06*sat(n[:,2]*1.1)
            tint=np.array([.91,.84,.69]) if j==76 else rng.uniform([.55,.53,.4],[.93,.9,.81])
            # Surface weathering uses gravity and a continuous unwrapped grain.
            radial=(p[:,0]*n[:,0]+p[:,1]*n[:,1])/np.maximum(.02,rad)
            def soft(x):x=sat(x);return x*x*(3.-2.*x)
            angle=np.maximum(soft((.80-radial)/.42)*soft((3.44-z)/1.37),.51*soft((1.09-z)/.59))
            angle=np.maximum(angle,.84*soft((z-1.85)/1.77))
            v=coords(P,N,uv,np.c_[light[:,None]*tint,angle])
            scene.add('Bole~Bark',3,tile(M[0,-1]),v,mirror(t,M))
    q=data(77);Q=data(78);p=q['p'].reshape(-1,8,3)
    a=p[:,:4].mean(1);b=p[:,4:].mean(1)
    uncut=np.ones(len(p),bool);uncut[np.load(native/'trimWood.npy')//8]=False
    M=instances({78})[0][2]
    n=3192
    # Every retained near leaf has a tapered twig at its base.
    e=rng.random(n)<.434
    e|=(a[:n,2]<4.91)
    fronds=np.repeat(np.repeat(e,5),7)
    fronds[np.load(native/'trimLeaf.npy')//8]=False
    sg=(np.r_[e,np.repeat(e,5)])&uncut
    verts,tri=tubes(xform(a[sg],M),xform(b[sg],M),np.linalg.norm(p[sg,0]-a[sg],axis=1)+.00066,np.linalg.norm(p[sg,4]-b[sg],axis=1),[.095,.046,.017],3)
    scene.add('Twig~',4+(31<<8),1,verts,tri)
    g=Q['p'].reshape(-1,8,3)[fronds];co=Q['col'].reshape(-1,8,3)[fronds]
    tail=g[:,7]-g[:,0];wide=g[:,3]-g[:,1]
    N=unit(np.cross(tail,wide))
    N=unit(N*np.sign(N[:,2:])+.52*up)
    P=g[:,[0,1,4,7,6,3]];C=co[:,[0,1,4,7,6,3]]
    P=xform(P,M)
    C=C*(.33+.45*sat((P[:,:,2:]-5.2)/5)) *[.87,.79,.71]
    N=unit(N[:,None,:]*.84+.16*Q['n'].reshape(-1,8,3)[fronds][:,[0,1,4,7,6,3]])
    t=(np.arange(len(P))[:,None,None]*6+np.array([[0,1,5],[1,2,5],[2,4,5],[2,3,4]])).reshape(-1,3)
    scene.add('Blade~',6+(32<<8),1,coords(P.reshape(-1,3),N.reshape(-1,3),[0.,0.],C.reshape(-1,3)),t)
    print('3d leaves',len(P),'untrimmed shoots',uncut.sum(),flush=True)
    for k,j,M in instances({78,238}):
        hero=(j==78)
        ids=np.arange(n)
        if hero:ids=ids[~e&uncut[:n]]
        else:ids=ids[rng.choice(n,size=1775,replace=False)]
        A=xform(a[ids],M);D=(b[ids]-a[ids])@M[:,:3].T
        length=np.linalg.norm(D,axis=1)
        v0=unit(D);u0=right(v0,rng.random(len(D))*6.283)
        ix=rng.integers(0,4 if hero else 8,len(ids))
        # A true length along every source twig, with independent roll and breadth.
        size=np.clip((length+.22)/(atlas['Sprig'][1][ix]*.78),.45,1.65)
        if not hero:size*=1.22
        v=v0*size[:,None];u=u0*(size*rng.uniform(.78,1.14,len(ids)))[:,None]
        bright=.41+.42*sat((a[ids,2]+.57*b[ids,2]-6.9)/6.5)+rng.uniform(-.15,.16,len(ids))
        if not hero:bright*=rng.uniform(.52,.85)
        tint=bright[:,None]*np.array([.92,1.,.805])
        norm=unit(.42*v0+.32*np.cross(u0,v0)+up*.68)
        scene.add('Spray~Sprig',2,tile(M[0,3]),*cards('Sprig',ix,A,u,v,tint,norm,.094 if hero else 0,.17))
def trunks():
    for k,j,M in instances(set(range(280,388))):
        q=data(j);p=q['p'];tr=q['tri']
        trunk='uv' in q
        tt=decimate(p,tr,1990 if trunk else 675,True)
        ix,t=selected(tt);P=xform(p[ix],M);N=normal(q['n'][ix],M)
        lum=np.clip(q['col'][ix,:3],.21,1.26) if 'col'in q else np.ones((len(ix),3))
        hue={'杉':[.71,.59,.47],'山桜':[.83,.79,.75],'樫':[.5,.48,.38]}
        tone=next((c for s,c in hue.items() if s in k),[.49,.42,.32])
        uv=q['uv'][ix] if 'uv' in q else np.c_[P[:,0]*1.1+P[:,1]*.81,-P[:,2]*.47]
        scene.add('Bole~Bark',3 if trunk else 2,tile(P[:,0].mean()),coords(P,N,uv,lum*tone),mirror(t,M))
def fringe():
    for j in [26,28,30]:
        q=data(j);M=instances({j})[0][2]
        pp=xform(q['p'].reshape(-1,21,3),M)
        sel=rng.random(len(pp))<.48
        l=pp[sel]
        p=l[:,[1,6,20-1,8]]
        p[:,1]=l[:,9];p[:,3]=l[:,11]
        p[:,[1,3]]+=.29*(p[:,[1,3]]-l[:,10:11])
        c=unit(np.cross(p[:,2]-p[:,0],p[:,3]-p[:,1]))
        n=unit(c*np.sign(c[:,2:])+.32*up)
        w=rng.uniform(.61,1.31,len(l))*(.42+.52*sat((p[:,2,2]-2.)/5))
        col=w[:,None,None]*np.array([.043,.115,.012]) * np.array([.54,.89,1.19,1.])[:,None]
        v=coords(p.reshape(-1,3),n.repeat(4,axis=0),[0,0],col.reshape(-1,3))
        t=np.arange(len(l))[:,None,None]*4+np.array([[0,1,2],[0,2,3]])
        scene.add('Blade~',6+(31<<8),0,v,t.reshape(-1,3))
        # Sparse sprays between leaf tips maintain density at a distance.
        c=l[:,1];ix=np.arange(0,len(c),24)
        d=unit(l[ix,19]-c[ix]);u=right(d,rng.random(len(ix))*6.)
        scale=rng.uniform(.32,.65,len(ix))[:,None]
        v,t=cards('Sprig',rng.integers(1,7,len(ix)),c[ix],u*scale,d*scale,[.34,.49,.3])
        scene.add('Spray~Sprig',2,0,v,t)
camphor();trunks();fringe()
scene.save(bake/'Trees.bin','trees.json')

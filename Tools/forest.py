"""Mixed maples, sugi and oaks with distinct crowns and a slower shaded treeline."""
from nursery import *
scene=Scene();rng=np.random.default_rng(817)
up=np.array([0.,0.,1.])
def forest():
 for j in range(389,397):
    q=data(j);p=q['p'];t=q['tri'];mm=q['mm'];conifer=j in [390,391,395]
    n=6 if conifer else 11
    twig=t[mm==1].reshape(-1,n,12,3).min((2,3))
    mid=p[twig[:,:,None]+np.arange(8)].reshape(-1,n,2,4,3).mean(3)
    stem=t[mm==0]
    secondary=t[mm==1].reshape(-1,n,12,3)[:,0].reshape(-1,3)
    low=decimate(p,stem,1190,True)
    for k,_,M in instances({j}):
        loc=M[:,3];r=np.linalg.norm(loc[:2]);key=tile(loc[0],22)
        near=r<35;close=r<57 and loc[1]<48
        tone=rng.uniform(.57,.96,3)*[.97,1.,.92]
        if close:
            tr=np.vstack([stem,secondary]) if near else low
            ix,tr=selected(tr);P=xform(p[ix],M);N=normal(q['n'][ix],M)
            U=np.c_[P[:,0]+P[:,1]*.61,-P[:,2]*.54]
            v=coords(P,N,U,tone*[.77,.69,.56])
            scene.add('Bole~Bark',3,key,v,mirror(tr,M))
            a=xform(mid[:,0,0],M);d=xform(mid[:,0,1],M)-a
            l=np.linalg.norm(d,axis=1)
            nav=unit(d)
            # The angular planes run along different forks so the crown stays open above.
            turns=3 if near else 2
            for h in range(turns):
                idx=rng.integers(16 if conifer else 8,24 if conifer else 16,len(a))
                heading=unit(nav*.89+rng.normal(0,.24,(len(a),3)))
                across=right(heading,rng.random(len(a))*np.pi*2)
                size=((l+np.linalg.norm(M[:3,2])*(.63 if conifer else .84))/(atlas['Sprig'][1][idx]*.88))
                size=np.clip(size,.35,2.8)
                norm=unit(nav*.29+up*.86+across*.27)
                rgb=tone[None,:]*(.48+.38*sat((mid[:,0,0,2:]-.72)*.13))*rng.uniform(.68,1.15,(len(a),1))
                v,t0=cards('Sprig',idx,a,across*(size*1.27)[:,None],heading*size[:,None],rgb,norm,.096 if near else 0)
                scene.add('Spray~Sprig',2 if h<2 else 6,key,v,t0)
        else:
            # Outlying individual trees. Match both angular views to a single root.
            for h in (0,1):
                j0=(j-389)*2+h
                u=M[:,0] if h==0 else -M[:,1]
                v=M[:,2]
                scene.add('Far~Crown',0,key,*cards('Crown',[j0],loc[None,:],u[None,:],v[None,:],tone[None,:]))
def mass():
 q=data(429);p=q['p'];tr=q['tri']
 tr=tr[p[tr,2].max(1)>-.03];tr=decimate(p,tr,67000,True)
 ix,tr=selected(tr);a=p[ix];c=q['col'][ix]
 v=coords(a,q['n'][ix],a[:,:2]/6.7+.076*a[:,2:],sat(c*4.9+.04))
 scene.add('Ground~Moss',1,0,v,tr)
 # Low, interrupted vegetation at the headlands follows the irregular contour.
 rim=(p[:,2]>.064)&(p[:,2]<1.46)&(rng.random(len(p))<.328)
 x=p[rim].copy()
 x[:,2]-=.16
 aspect=rng.random(len(x))*6.283
 u=np.c_[np.cos(aspect),np.sin(aspect),np.zeros(len(x))]
 idx=rng.integers(24,28,len(x));sz=rng.uniform(.53,1.34,(len(x),1))
 col=rng.uniform([.23,.29,.19],[.68,.61,.35],(len(x),3))
 v,f=cards('Sprig',idx,x,u*sz*1.3,up[None,:]*sz*.81,col)
 pieces(scene,'Far~Sprig',0,v,f,96,True)
 # Plant the cut past the end of the railway using the original local terrain elevations.
 side=(np.abs(p[:,0])>149.)&(np.abs(p[:,0])<206.)&(np.abs(p[:,1])<4.7)&(p[:,2]>.42)
 X=p[side][rng.random(side.sum())<.57].copy();X[:,2]-=.157
 h=rng.random(len(X))*2.18-1.09
 U=np.c_[np.sin(h),np.cos(h),np.zeros(len(X))]
 k=rng.uniform(.46,1.71,(len(X),1))
 xcol=rng.uniform([.17,.26,.17],[.41,.485,.33],(len(X),3))
 v,f=cards('Sprig',rng.integers(24,28,len(X)),X,U*k*1.04,up[None,:]*k*.61,xcol)
 pieces(scene,'Far~Sprig',0,v,f,149,True)
 for j in [430,431,432]:
    q=data(j);p=q['p'].reshape(-1,14,3);c=q['col'].reshape(-1,14,3).mean(1)
    cent=p.mean(1);r=np.linalg.norm(cent[:,:2],axis=1)
    near_cap=(np.abs(cent[:,1])<51)&(r<221)
    sel=(r<244) if j==430 else (near_cap|((r<107)&(rng.random(len(p))<.56)))
    if j==430:
        # Retain Blender's measured sharp cedar and fir tips where they break the skyline.
        spread=np.ptp(p,1)
        conifer=(spread[:,2]>2.19*spread[:,0])&(spread[:,2]>3.457)&near_cap
        start=p[conifer].copy()
        ix=np.array([0,1,2,3,4,5,6,13]);g=start[:,ix].copy()
        g[:,7,2]+=.102*spread[conifer,2]
        g[:,1:7,2]=(start[:,1:7,2]*.76+start[:,7:13,2]*.24)
        nrm=q['n'].reshape(-1,14,3)[conifer][:,ix]
        tones=q['col'].reshape(-1,14,3)[conifer][:,ix]*[.63,.66,.71]
        vt=coords(g.reshape(-1,3),nrm.reshape(-1,3),[0.,0.],tones.reshape(-1,3)*np.array([.72,.71,.95]))
        face=np.array([[0,2,1],[1,2,7],[0,3,2],[2,3,7],[0,4,3],[3,4,7],[0,5,4],[4,5,7],[0,6,5],[5,6,7],[0,1,6],[6,1,7]])
        tt=(face[None,:,:]+8*np.arange(len(g))[:,None,None]).reshape(-1,3)
        pieces(scene,'Cedar~',0,vt,tt,138,True)
    pos=cent[sel];c=c[sel];p=p[sel];r=r[sel]
    diam=np.ptp(p,axis=1);sz=diam[:,2]
    T=np.clip((sz/(diam[:,0]+.075)-1.433)*1.16+.13,.055,.94)
    fir=rng.random(len(pos))<T
    j0=np.where(fir,rng.choice([390,391,395],len(pos)),rng.choice([389,392,393,394,396],len(pos)))
    height=sz*np.where(fir,1.162,1.48)
    width=diam[:,0]*np.where(fir,1.55,1.41)
    pos[:,2]=p[:,:,2].max(1)-height*.98
    pos[:,2]=np.maximum(.014,pos[:,2]-.098)
    phi=rng.random(len(pos))*np.pi
    sides=(np.abs(pos[:,1])<53.)&(np.abs(pos[:,0])>108.)
    phi[sides]=np.pi*.5+rng.uniform(-.85,.85,sides.sum())
    colour=sat(np.sqrt(np.maximum(c,.002)*[13.5,8.4,23.])+.112)*rng.uniform(.67,1.09,(len(pos),1))
    for h in (0,1):
        active=r<(154. if j==430 else 79.) if h else np.ones(len(pos),bool)
        idx=(j0[active]-389)*2+h
        u=np.c_[np.cos(phi[active]+np.pi*.5*h),np.sin(phi[active]+np.pi*.5*h),np.zeros(len(idx))]
        u*=width[active,None]/np.where(fir[active,None],7.43,11.47)
        v=up[None,:]*(height[active,None]/10.4)
        vs,tr=cards('Crown',idx,pos[active],u,v,colour[active])
        pieces(scene,'Far~Crown',0,vs,tr,92,True)
forest();mass()
scene.save(bake/'Grove.bin','grove.json')


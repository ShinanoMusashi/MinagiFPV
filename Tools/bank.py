"""The exact 09/13 intertidal boundary; below-water faces are omitted from the planar reflection."""
from nursery import *
rng=np.random.default_rng(10995);scene=Scene()
def clip(v,t,sign):
 z=sign*v[t,2]
 part=(z.max(axis=1)>0)&(z.min(axis=1)<0)
 pieces=[t[(z.min(axis=1)>=0)&(z.max(axis=1)>0)]]
 if not part.any():
    ix,f=selected(pieces[0]);return v[ix],f
 extra=[];nv=len(v)
 def cut(a,b):
    s=-a[:,2:3]/(b[:,2:3]-a[:,2:3])
    y=a.copy();y[:,:8]+=s*(b[:,:8]-a[:,:8]);y[:,2]=0.
    return y
 for single in [True,False]:
    cross=t[part];keep=v[cross,2]*sign>=0
    ids=cross[(keep.sum(1)==(1 if single else 2))]
    if not len(ids):continue
    q=np.argmax((v[ids,2]*sign>=0)==single,axis=1)
    A,B,C=ids[np.arange(len(ids))[:,None],(q[:,None]+np.arange(3))%3].T
    I=np.arange(nv,nv+len(A));J=I+len(A);nv+=len(A)*2
    extra.extend([cut(v[A],v[B]),cut(v[A],v[C])])
    if single:pieces.append(np.stack([A,I,J],1))
    else:pieces.extend([np.stack([I,B,C],1),np.stack([I,C,J],1)])
 ix,f=selected(np.concatenate(pieces));return np.concatenate([v]+extra)[ix],f
def divide(ty,flags,tile0,v,t):
 if v[:,2].max()>.0:
    if v[:,2].min()<0:
        a,i=clip(v,t,1)
    else:a,i=v,t
    scene.add(ty,flags,tile0,a,i)
 if v[:,2].min()<0:
    a,i=clip(v,t,-1)
    scene.add(ty,4+(34<<8),tile0,a,i)
def reef():
 for j in range(159,164):
    q=data(j)
    for close in [True,False]:
        ix,t=selected(decimate(q['p'],q['tri'],12000 if close else 4400,True))
        for name,_,M in instances({j}):
            if (abs(M[0,3])<33)!=close:continue
            p=xform(q['p'][ix],M);n=normal(q['n'][ix],M)
            rgb=rng.uniform([.77,.79,.71],[.99,1.,.98],3)
            v=coords(p,n,q['uv'][ix],rgb)
            divide('Reef~TP09',3,tile(M[0,3]),v,mirror(t,M))
 print('reef',scene.stats,flush=True)
def rocks():
 for j in range(164,196):
    q=data(j)
    for near in (False,True):
        size=len(q['tri'])
        limit=398 if size>15000 else 117 if size>2000 else 62 if size>390 else 34
        tt=decimate(q['p'],q['tri'],limit if near else int(limit*.51),True)
        ix,t=selected(tt)
        for name,_,M in instances({j}):
            if (abs(M[0,3])<34)!=near:continue
            p=xform(q['p'][ix],M);n=normal(q['n'][ix],M)
            color=rng.uniform(.48,.97)*rng.uniform([.73,.76,.79],[1.,1.02,1.0])
            v=boxv(p,n,color,.74)
            flags=3 if np.ptp(p,axis=0).max()>.55 else 2+(41<<8)
            divide('Stone~',flags,tile(M[0,3]),v,mirror(t,M))
 for name,j,M in instances(range(440,622)):
    q=data(j);p=q['p'];ix,t=selected(decimate(p,q['tri'],1230 if '庭石' in name else 238,True))
    P=xform(p[ix],M);n=normal(q['n'][ix],M)
    tone=rng.uniform([.53,.63,.56],[.92,.91,.91])
    v=boxv(P,n,tone,1.26)
    scene.add('Crag~',3,tile(P[:,0].mean()),v,mirror(t,M))
 print('stones',scene.stats,flush=True)
def shelf():
 for j,limit in [(196,23200),(197,7800),(433,19800)]:
    q=data(j);p=q['p'];tr=q['tri']
    if j==433:tr=tr[(abs(p[tr[:,0],0])<58)&(p[tr[:,0],1]>-18)&(p[tr[:,0],1]<1)]
    ix,t=selected(decimate(p,tr,limit,True))
    P=p[ix];n=q['n'][ix];h=rng.uniform(.9,1.02,(len(ix),1))
    col=h*np.array([.59,.52,.395])
    v=boxv(P,n,col,.97)
    if j==196:divide('Shale~Stone',3,0,v,t)
    else:scene.add('Shale~Stone',4+(111<<8),0,v,t)
 for j,nface,rate,limit in [(434,320,1,126),(435,80,.93,38),(436,80,.52,13),(437,20,.21,10)]:
    q=data(j);tr=q['tri'].reshape(-1,nface,3)
    a=q['p'][tr[:,0,0]]
    sel=(np.abs(a[:,0])<36.5)&(a[:,1]>-6.24)&(rng.random(len(tr))<rate)
    tr=tr[sel].reshape(-1,3)
    tr=decimate(q['p'],tr,int(sel.sum()*limit),True)
    ix,t=selected(tr)
    p=q['p'][ix];n=q['n'][ix];c=q['col'][ix]
    v=coords(p,n,p[:,:2]*2.8,np.minimum(.45,c*[.73,.76,.69]))
    pieces(scene,'StoneBed~',4+(24<<8),v,t,13)
 for j in [438,439]:
    q=data(j);p=q['p'];t=q['tri'];n=unit(q['n']+.62*np.array([0,0,1]))
    v=coords(p,n,[0.,0.],q['col']*[.51,.78,.68])
    pieces(scene,'Bed~',4+(20<<8),v,t,14)
def landward():
 # The old blockout used 12 vertices on each of the 04 landward rocks.
 # Reuse 09's scanned rock surfaces while keeping the original outline and waterline.
 shapes=[]
 for j in range(164,176):
    q=data(j);ix,tr=selected(decimate(q['p'],q['tri'],358,True))
    center=(q['p'].min(0)+q['p'].max(0))*.5
    shapes.append((q['p'][ix]-center,q['n'][ix],tr))
 for key,j,M in instances(range(6,26)):
    if not key.startswith('Shore') or abs(M[0,3])<13.21:continue
    a=data(j)['p'];c=.5*(a.max(0)+a.min(0))
    x,n,t=shapes[seed(key)%len(shapes)]
    out=M.copy();out[:,3]=xform(c,M)
    out[:,:3]*=np.ptp(a,0)/np.ptp(x,0)
    P=xform(x,out);N=normal(n,out)
    color=rng.uniform(.49,.94)*rng.uniform([.7,.74,.68],[.96,1.,.98])
    v=boxv(P,N,color,.83)
    divide('Stone~',3,tile(out[0,3]),v,mirror(t,out))
reef();rocks();shelf();landward()
scene.save(bake/'Bank.bin','bank.json')


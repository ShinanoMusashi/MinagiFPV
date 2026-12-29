"""Seat grass from the original grid in surveyed paver joints, then thin
the exposed face of the moss on the two torii pillars. All measurements are
in UE centimetres. The solid concrete and the wooden columns are untouched.
"""
from stationlib import *
from runoff import survey

def moved(v,t,z):
    # Each original sprig is a 4-segment strip. Keep its curved gesture,
    # change its origin, taper the tip and use the existing solid blade shader.
    assert len(v)%10==0 and t.size==len(v)//10*8*3
    assert np.all(t.reshape(-1,24)//10==np.arange(len(v)//10)[:,None])
    strips=v.copy().reshape(-1,5,2,9)
    roots=strips[:,0,:,:3].mean(1)
    x,y,b=roots.T
    pick=(np.abs(x)<396)&(y>-387)&(y<-181)&(abs(b-154.7)<.02)
    assert pick.any()
    a=strips[pick].copy()
    p=roots[pick]
    # Sampled from the actual export, in cm. Only accept exposed grit.
    dy=224./len(z)
    j,i=np.indices(z.shape)
    col=(i+.5)*dy-448.
    row=(j+.5)*dy-398.
    ok=(z<=1.5435)&(abs(col)<395)&(row>-392)&(row<-182)
    # A narrow strip of roots hidden below a pebble is preferable to roots
    # spread over the pore-free trowelled face next to it.
    choices=np.stack([col[ok],row[ok]],1)
    rng=np.random.default_rng(24691)
    anchor=np.empty_like(p)
    for idx,(u,w,h) in enumerate(p):
        # Slight lateral variation breaks up ties between parallel openings.
        # Preserve arclength along the original row, when possible.
        near=(choices-[u,w])*[1.,1.42]
        d=(near*near).sum(1)
        d+=rng.uniform(0.,2.4,len(d))**2.
        anchor[idx,:2]=choices[np.argmin(d)]
        anchor[idx,2]=154.01
    test=np.floor((anchor[:,:2]+[448.,398.])/dy).astype(int).T
    assert ok[test[1],test[0]].all()
    away=np.linalg.norm(anchor[:,:2]-p[:,:2],axis=1)
    mid=a[:,:,:,:3].mean(2)-p[:,None,:]
    width=a[:,:,:,:3]-a[:,:,:,:3].mean(2,keepdims=True)
    width*=np.array([.32,.48,.4,.27,.022])[None,:,None,None]
    mid*=rng.uniform(.79,1.15,(len(a),1,1))
    mid[:,:,2]+=np.array([0.,.37,.62,.71,.59])[None,:]
    a[:,:,:,:3]=anchor[:,None,None,:]+mid[:,:,None,:]+width
    a[:,:,:,3:6]=unit(a[:,:,:,3:6]*np.where(a[:,:,:,5:6]<0.,-1.,1.)+[0.,0.,.56])
    tone=rng.uniform(.76,1.12,(len(a),1,1,1))*[.096,.174,.036]
    tone*=np.where(rng.random((len(a),1,1,1))<.14,[1.63,.8,.86],[1.,1.,1.])
    hue=tone*np.array([.27,.67,1.03,1.16,.99])[None,:,None,None]*np.array([.89,1.02])[None,None,:,None]
    a=np.ascontiguousarray(a.reshape(-1,9))
    colour(a,hue.reshape(-1,3))
    def compact(mask):
        ids,ix=np.unique(t.reshape(-1,24)[mask].ravel(),return_inverse=True)
        return v[ids],ix.astype('I').reshape(-1,3)
    stay=compact(~pick)
    _,new_indices=compact(pick)
    assert len(a)==int(np.max(new_indices))+1
    assert len(stay[1])+len(new_indices)==len(t)
    result={'root_count':int(len(p)),'moved_over_10cm':int((away>10.).sum()),
            'max_move_cm':round(float(away.max()),2),'on_intact_paver':0,'other_cards':int((~pick).sum())}
    (root/'Proof/joints.json').write_text(json.dumps(result,indent=2)+'\n')
    print('Threshold',result)
    return stay,(a,new_indices)


def wash(v):
    """Thin exposed moss only. Preserve the wood and the shaded flank.
    Positions here are UE cm, the lake is at z=0. A continuous deformation
    across both moss meshes avoids splitting their shells at chart edges.
    """
    pos=v[:,:3].astype(float)
    p=pos-[0.,2200.5,0.]
    p[:,0]-=np.where(p[:,0]<0.,-183.2,182.9)
    inside=(np.linalg.norm(p[:,:2],axis=1)<33)&(p[:,2]>-7.)&(p[:,2]<51.)
    if not inside.any():return
    q=p[inside];side=np.sign(pos[inside,0])
    def edit(coords):
        x,y,z=coords.T
        a=np.arctan2(y,x)
        r=np.hypot(x,y)
        patch=.48+.25*np.sin(3*a+side*2.4)+.16*np.sin(6*a-.049*z)+.13*np.sin(8*a+side)
        exposed=sat(.52-y*.023)
        gap=sat((patch-.26)*2.4)*(.18+.82*exposed)
        drop=sat(gap*.91+exposed*.165+.066*side)
        radial=1.-(.32+3.68*drop)/r
        # Bow only the outer portion. The dipped base lies below the water.
        return np.stack([x*radial,y*radial,z*(1.-.17*exposed-.41*gap)-1.8*gap],1)
    # Correct normals using the cofactor of the local Jacobian.
    dx,dy,dz=[(edit(q+axis)-edit(q-axis))/.024 for axis in np.eye(3)*.012]
    nx,ny,nz=v[inside,3:6].T
    v[inside,3:6]=unit(nx[:,None]*np.cross(dy,dz)+ny[:,None]*np.cross(dz,dx)+nz[:,None]*np.cross(dx,dy))
    v[inside,:3]+=edit(q)-q
    C=v.view('u1')[:,32:35]
    C[inside]=np.rint(C[inside]*[.88,.692,.847])

def reseat():
    src=bake/'Support.bin'
    z=next(survey(v,t,2048,512) for key,f,v,t in raw(src) if key=='Court~ScanCourt')
    out=Scene()
    n=0
    for tile,(key,f,v,t) in enumerate(raw(src)):
        if key=='Earth~Moss':wash(v)
        if key=='Vine~Ivy' and f==(4+(18<<8)):
            (v,t),(q,s)=moved(v,t,z)
            out.add('Blade~',f,tile,q,s)
            n+=1
        out.add(key,f,tile,v,t)
    assert n==1
    out.save(bake/'Seated.bin')
    return 'Seated'

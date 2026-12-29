"""Replace a portion of the autumn maple leaves with curled camphor litter.
These are small faceted surfaces, not cutouts. Vertex A distinguishes their
vein coordinates from the alpha-tested source atlas on the other leaves.
The function is shared with the contact mask bake and never moves the seeds.
"""
from stationlib import np,unit,colour
def season(v,t,L):
    seed=np.random.default_rng(2724)
    leaves=np.split(t,np.flatnonzero(t.min(1)[1:]>np.maximum.accumulate(t.max(1))[:-1])+1)
    verts,indices,lights=[],[],[]
    offset=count=0
    for part in leaves:
        ix,tri=np.unique(part,return_inverse=True)
        src=v[ix]; tri=tri.reshape(-1,3)
        yz=src[:,:3]
        c=src.view('B')[:,32:35].mean(0)
        centre=yz.mean(0)
        u=yz[:,:2]-centre[:2]
        axis=np.linalg.eigh(u.T@u)[1][:,-1]*seed.choice([-1.,1.])
        cross=np.array([-axis[1],axis[0]])
        length=np.ptp(u@axis)
        threshold=.74 if c[0]>c[1]*1.26 else .21
        if 3.1<length<15. and seed.random()<threshold:
            count+=1
            length*=seed.uniform(.73,1.04)
            width=length*seed.uniform(.307,.512)
            # The last 12 percent is the stalk. Make small, asymmetric
            # insect bites along the margins, with a raised central rib.
            s=np.r_[-.12,-.006,.038,.106,.197,.299,.43,.55,.659,.763,.863,.944,.981,1.]
            X=np.array([-1.,-.44,0.,.44,1.])
            S,R=np.meshgrid(s,X,indexing='ij')
            belly=np.maximum(.024,np.sin(np.pi*sat_unit(S))**.785*(1.18-.44*S))
            belly[S<0.]=.031
            y=R*belly*width*.5
            for _ in range(int(seed.integers(0,4))):
                i=int(seed.integers(3,12));j=seed.choice([0,4])
                y[i,j]*=seed.uniform(.51,.95)
            y+=length*seed.uniform(-.068,.068)*np.sin(S*3.46)
            phase=seed.uniform(-3.,3.)
            z=length*(.037*np.abs(R)**1.4*belly+.054*(.5+.5*np.cos(6.1*S+phase))
                      +.026*R*belly*np.sin(5.4*S+phase)+.087*np.maximum(0.,S-.79)**2*12.)
            z+=.035*(R==0.)*belly+.016*np.sin(S*30.+phase)*np.abs(R)
            z-=z.min()
            # Rest on the same sill, bench or paving as the original piece.
            z+=max(yz[:,2].min(),164.03) if (-7.051<centre[1]*.01<-3.94 and abs(centre[0])<308) else yz[:,2].min()
            xy=centre[:2]+axis*(length*(S-.425))[...,None]+cross*y[...,None]
            points=np.dstack((xy,z))
            normals=unit(np.cross(np.gradient(points,axis=0),np.gradient(points,axis=1)))
            w=np.empty((S.size,9),'f')
            w[:,:3]=points.reshape(-1,3);w[:,3:6]=normals.reshape(-1,3)
            w[:,6:8]=np.stack((S,R*.5+.5),-1).reshape(-1,2)
            hue=np.array([[.116,.126,.031],[.18,.162,.047],[.238,.146,.063],[.095,.132,.046],[.213,.197,.087],[.143,.09,.044]])[seed.integers(6)]
            dye=(.67+.29*seed.random()+.21*S+.051*R)*seed.uniform(.74,1.32)
            colour(w,np.column_stack((hue*dye.reshape(-1,1),np.zeros(S.size))))
            a=np.arange(S.size).reshape(S.shape)[:-1,:-1].reshape(-1,1)
            tri=(a+np.array([[0,1,5,1,6,5]])).reshape(-1,3)
            l=np.tile(np.rint(L[ix].mean(0)).astype('u1'),(len(w),1))
        else:
            w=src.copy();l=L[ix]
        # Only low indoor windrows belong to the flat screed. Leave bench
        # seats, the door runners, litter outside and sill offsets alone.
        if abs(centre[0])<306 and -701<centre[1]<-405 and 163.82<yz[:,2].min()<165.0:
            low=w[:,2].min()
            rise=np.ptp(w[:,2])
            # The side curl is millimetric, with the central rib resting on
            # the floor. A curled tip can lift slightly further than the rib.
            scale=min(.81,(.32+.036*length)/max(rise,.001))
            w[:,2]=164.029+(w[:,2]-low)*scale
            w[:,5]/=scale
            w[:,3:6]=unit(w[:,3:6])
        verts.append(w);indices.append((tri+offset).astype('I'));lights.append(l)
        offset+=len(w)
    print('Camphor leaf substitutes',count,'of',len(leaves),flush=True)
    return np.concatenate(verts),np.concatenate(indices),np.concatenate(lights)

def sat_unit(s):
    return np.clip(s,0,1)


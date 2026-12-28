"""High-frequency local geometry: rope, shelf fungi, lichen and the original seams in the pavement."""
from nursery import *
rng=np.random.default_rng(731)
scene=Scene()
densities={79:6400,80:23600,81:22200,82:6100,83:5800,84:6000,98:21700,99:10500,108:47600,406:16400,408:6700,414:12900,416:23100}
for j in (79,80,81,82,83,84,97,98,99,100,108,109,406,407,408,409,414,415,416,417,418,419):
 k,_,M=instances([j])[0]
 q=data(j);p=q['p'];t=q['tri'];P=xform(p,M);n=normal(q['n'],M)
 mat=np.array([materials[z][1][:3]for z in info[k][4]])
 col=np.zeros_like(p);col[t.ravel()]=mat[q['mm']].repeat(3,axis=0)
 if 'col' in q:col*=np.clip(q['col'],.12,1.32)
 if j in (100,109):col=q['col']*[.21,.21,.12]
 if j<=84:col*=np.array([.64,.58,.52])
 if j in (406,407,408,409):col*=.66
 col*=rng.uniform(.91,1.075,(len(col),1))
 target=densities.get(j,len(t))
 if j in (99,108):
    if j==99:t=t[::4]
    else:
        assert len(t)%24==0
        t=t.reshape(-1,24,3)[::2].reshape(-1,3)
 elif j==81:
    # Keep complete strands of the rice straw. Do not join independent fibres.
    # The undamaged three-ply lay below still carries the full silhouette.
    keep=np.diff(np.r_[0,np.maximum.accumulate(t.max(1))+1])>=0
    t=decimate(p,t,target,True)
 else:t=decimate(p,t,target,True)
 ix,t=selected(t);pos=P[ix];N=n[ix]
 key='Traces~'
 if j in (97,407,108,418):
    N=unit(N*np.sign(N[:,2:])+.48*np.array([0,0,1.]));key='Blade~'
 if j in (79,):
    col[:]=[.58,.53,.44];key='Bole~Bark'
 if j in [80,81,82,83,84,415]:key='Straw~'
 v=boxv(pos,N,col[ix],.83)
 if key=='Straw~':v[:,6:8]=np.c_[pos[:,0]*.38+pos[:,1]*.54,pos[:,2]*1.04]
 flags=2 if j in (80,82,417,79) else 4+(32<<8 if j in (406,407,409)else 22<<8)
 scene.add(key,flags,0,v,mirror(t,M))
scene.save(bake/'Foot.bin','foot.json')

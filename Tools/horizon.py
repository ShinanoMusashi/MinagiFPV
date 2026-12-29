"""Join northern and southern chart boundaries in 3D, before rendering either eye.

The southern terrain uses twice as many samples per radian as the far side.
A shared azimuth isn't a shared world position when the two depth buffers
differ. On a drone several metres off centre the sky can show between them.
Retain the detailed south edge, weld the matching north corners and bisect its
boundary triangles. UVs stay on their own chart. No camera-dependent offset.
"""
from stationlib import np,raw

def boundaries(path):
    edges={}
    for key,f,v,t in raw(path):
        if key not in ('RidFS','RidCS','RidPS'):continue
        for side in (0,1):
            s=v[v[:,6]==side]
            j=np.rint((1.-s[:,7])*64).astype(int)
            if not len(j):continue
            assert len(set(j))==len(j) and set(j)==set(range(j.max()+1))
            dst=s[j.argsort(),:3].copy()
            dst[:,1]=0.
            edges[(key[:-1]+'N',1-side)]=dst
    return edges

def stitch(key,v,t,light,edges):
    start=len(v)
    original=t.copy()
    add_v,add_l,extra=[],[],[]
    for side in (0,1):
        line=edges.get((key,side))
        if line is None:continue
        rows=np.rint((1.-v[:,7])*64).astype(int)
        at=np.flatnonzero(v[:,6]==side)
        edge={rows[i]:i for i in at}
        assert all(i%2==0 for i in edge)
        # Ease the depth correction into a few adjacent columns. Match the
        # boundary exactly, with no bridge plane lurking behind the ridge.
        step=np.abs(v[:,6]-side)*256.
        for j,i in edge.items():
            if j>=len(line):continue
            sel=(step<5.)&(rows==j)
            a=(1.-step[sel]/5.)
            strength=(a*a*(3.-2.*a))[:,None]
            x0=v[i,0];scale=(line[j,0]-x0)/x0
            v[sel,:3]*=1.+scale*strength
            if j==0:v[sel,2]=line[j,2]
            v[i,:3]=line[j]
        on_edge=v[:,6]==side
        for idx in np.flatnonzero(on_edge[original].sum(axis=1)==2):
            a,b,c=t[idx]
            if not on_edge[a]:a,b,c=b,c,a
            elif not on_edge[b]:a,b,c=c,a,b
            assert abs(rows[a]-rows[b])==2
            j=(rows[a]+rows[b])//2
            if j>=len(line):continue
            new=v[a].copy()
            new[:3]=line[j]
            new[7]=1.-j/64.
            index=start+len(add_v)
            add_v.append(new)
            add_l.append(((light[a].astype('i')+light[b]+1)//2).astype('u1'))
            t[idx]=[a,index,c]
            # Keep the winding from the source face.
            extra.append([index,b,c])
    if not add_v:return v,t,light
    return np.vstack((v,add_v)),np.vstack((t,np.array(extra,'I'))),np.vstack((light,add_l))


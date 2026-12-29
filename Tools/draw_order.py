"""Conservative submission optimisation. Same triangles, positions and normals.
Only opaque and masked sections are reordered. Vertex illumination is moved
with its corresponding corner, after all shading and occlusion have been baked.
"""
from nursery import lib,V,Z,np
optimise=lib.meshopt_optimizeVertexCache
optimise.argtypes=[V,V,Z,Z];optimise.restype=None
fetch=lib.meshopt_optimizeVertexFetchRemap
fetch.argtypes=[V,V,Z,Z];fetch.restype=Z

def cache(v,t,L):
    src=np.ascontiguousarray(t,'I')
    dst=np.empty_like(src)
    optimise(dst.ctypes.data,src.ctypes.data,src.size,len(v))
    remap=np.empty(len(v),'I')
    num=fetch(remap.ctypes.data,dst.ctypes.data,dst.size,len(v))
    # Occlusion, UVs, colours and normal seams are vertex data. Don't weld.
    valid=np.flatnonzero(remap<num)
    inv=np.empty(num,'I')
    inv[remap[valid]]=valid
    assert len(valid)==num and np.all(remap[inv]==np.arange(num))
    return v[inv],remap[dst],L[inv]

def partition(v,t,rows,depth):
    # Split at median triangle centres. Only split an overlarge component when
    # a tighter volume actually becomes available. No distance popping or LOD.
    if len(rows)>32500 and depth:
        xy=v[t[rows],:3].mean(1)
        lo,hi=np.percentile(xy,[.35,99.65],axis=0)
        axis=np.argmax(hi-lo)
        if hi[axis]-lo[axis]>404:
            n=len(rows)//2
            order=np.argpartition(xy[:,axis],n)
            for half in (order[:n],order[n:]):
                yield from partition(v,t,rows[half],depth-1)
            return
    yield rows

def groups(key,f,v,t,L):
    # Leave the veneer shaders, translucent panes, range and sky charts alone.
    if len(t)<1200 or key.startswith(('Pane','Rid','Far~')):
        yield key,f,v,t,L
        return
    # Keep cull distances and shadow-only sections in precisely the old bounds.
    if not (f>>8 or f&24) and key in ('', 'Vine~Ivy','Bole~Bark','Gravel~Stone','Earth~Moss','Spray~Sprig','Traces~','Crag~','Oak~Wood','Reef~TP09'):
        rows=partition(v,t,np.arange(len(t)),3)
    else:rows=[slice(None)]
    total=0
    for pick in rows:
        a,q,b=cache(v,t[pick],L)
        total+=len(q)
        yield key,f,a,q,b
    assert total==len(t)


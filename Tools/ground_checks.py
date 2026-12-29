"""Verify the runtime streams, chart joins and (optionally) pre-reorder twin.
Intended for the Blender Python environment. A second argument directory
must contain the same scene before partitioning with its matching .sun.
"""
from stationlib import *
from horizon import boundaries
from itertools import groupby,zip_longest
import sys

def packets(folder):
    mesh=folder/'Minagi.bin'
    with (folder/'Minagi.sun').open('rb')as s:
        tag,nbytes,count=struct.unpack('<4sII',s.read(12))
        assert tag==b'SUN2' and nbytes==mesh.stat().st_size
        for idx,(key,flags,v,t) in enumerate(raw(mesh)):
            name,F,n,q=struct.unpack('<32sIII',s.read(44))
            assert (name.rstrip(b'\0').decode(),F,n,q)==(key,flags,len(v),t.size)
            assert t.max()<len(v) and np.isfinite(v[:,:8]).all()
            L=np.fromfile(s,'u1',len(v)*2).reshape(-1,2)
            yield key,flags,v,t,L
        assert idx+1==count and not s.read()

def inspect(folder):
    tri=collections.Counter();edges=boundaries(folder/'Minagi.bin')
    seams=[]
    for i,(key,F,v,t,L) in enumerate(packets(folder)):
        if not F&24:tri[key]+=len(t)
        if key.startswith(('Apron~','Screed~','Court~')):
            assert F&1 and v[:,6:8].min()>0 and v[:,6:8].max()<1
            assert np.min(np.linalg.norm(v[:,3:6],axis=1))>.97
        if key=='Screed~ScanIndoor':
            cap=(v[t,2].min(1)>=163.9995)
            nrm=v[t[cap],3:6]
            assert np.all(nrm[:,:,2]>.999),np.min(nrm[:,:,2])
        if not (key.startswith('Rid') and key.endswith('N')):continue
        for side in (0,1):
            ln=edges[(key,side)]
            a=v[v[:,6]==side]
            j=np.rint((1.-a[:,7])*64).astype(int)
            matched=j<len(ln)
            assert set(j[matched])==set(range(len(ln)))
            err=float(np.max(abs(a[matched,:3]-ln[j[matched]])))
            assert err<.0001
            seams.append(dict(section=key,edge=side,samples=len(ln),error_cm=err))
    assert len(seams)==6
    focus={k:int(tri[k]) for k in ['Screed~ScanIndoor','Apron~ScanApron','Court~ScanCourt','Drift~Ivy','Trestle~Hutaf19','Fines~Slate']}
    assert all(focus.values())
    return dict(batches=i+1,flight=sum(tri.values()),surfaces=focus,ridge_joins=seams)

def faces(folder):
    # Sort complete face records. Compare position, UV, normal, colour and
    # vertex lighting byte for byte, including triangle winding and duplicates.
    for (key,F),group in groupby(packets(folder),lambda row:row[:2]):
        blocks=[]
        for _,_,v,t,L in group:
            corners=np.ascontiguousarray(np.hstack([v.view('u1'),L]))
            blocks.append(corners[t].reshape(len(t),-1).view('V114').ravel())
        packed=np.concatenate(blocks)
        packed.sort()
        yield key,F,packed

def compare(a,b):
    total=0
    for A,B in zip_longest(faces(a),faces(b)):
        assert A and B and A[:2]==B[:2],A[0] if A else None
        assert np.array_equal(A[2],B[2]),A[0]
        total+=len(A[2])
    return total

if __name__=='__main__':
    folder=Path(sys.argv[1]) if len(sys.argv)>1 else flight
    result=inspect(folder)
    if len(sys.argv)>2:result['matched_triangles']=compare(folder,Path(sys.argv[2]))
    print(json.dumps(result,indent=2))

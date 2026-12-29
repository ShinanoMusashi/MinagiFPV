"""Reassign the existing 6 pane triangles in the UE film copy to their R6 art.
Uses the original UV rectangle in each tilted frame and copies the bake channels.
Run with python3.12. Original mesh stream is opened read-only.
"""
from pathlib import Path
import struct,json,numpy as np,os
root=Path(__file__).resolve().parents[3]
lab=root/'Proof/FlightCut3'
before=root/'Content/Flight'
after=lab/'Content/Flight'
db=json.loads((lab/'Art/Frames.json').read_text())
assert (lab/'.minagi-assembly').exists() and after.resolve()!=before.resolve()
out=[]
report={}
def emit(m,s,key,flags,v,i,d):
    h=struct.pack('<32sIII',key,flags,len(v),i.size)
    m.write(h);m.write(v.tobytes());m.write(i.tobytes())
    s.write(h);s.write(d.tobytes())
def adjust(key,f,v,i,d):
    # Decode Blender metres. UE uses the opposite Y axis.
    xyz=v[:,:3]/[100,-100,100]-[0,4.03,1.64]
    keep=np.ones(len(i),bool)
    for name,p in db.items():
        M=np.array(p['matrix'])
        local=(xyz-M[:3,3])@M[:3,:3]
        mask=(np.abs(local[:,1]-p['pane'])<.000025)&(np.abs(local[:,0])<p['width']/2+.00001)&(np.abs(local[:,2])<p['height']/2+.00001)
        faces=mask[i].all(1)
        assert faces.sum()==2 and keep[faces].all(), (name,faces.sum())
        keep[faces]=False
        ids,ji=np.unique(i[faces].ravel(),return_inverse=True)
        fresh=v[ids].copy()
        uv=.5+local[ids][:,(0,2)]/[p['width'],-p['height']]
        assert np.max(abs(uv-np.rint(uv)))<.00002 and np.all(fresh[:,4]>.99)
        fresh[:,6:8]=np.clip(uv,0,1)
        fresh.view('B')[:,32:35]=[255,255,255]
        idx=ji.reshape(-1,3).astype('<u4')
        assert np.array_equal(fresh[idx,:6],v[i[faces],:6])
        assert np.array_equal(d[ids][idx],d[i[faces]])
        report[name]=dict(original_faces=np.flatnonzero(faces).tolist(),flags=f,old_rgba=v[ids].view('B')[:1,32:36].tolist()[0],corners=np.round(uv,5).tolist())
        out.append((name.encode(),f,fresh,idx,d[ids]))
    assert (~keep).sum()==6
    return i[keep]
with (before/'Minagi.bin').open('rb') as m,(before/'Minagi.sun').open('rb') as s,(after/'Minagi.newbin').open('wb') as mo,(after/'Minagi.newsun').open('wb') as so:
    sig,count=struct.unpack('<4sI',m.read(8))
    sun,size,num=struct.unpack('<4sII',s.read(12))
    assert sig==b'MNG1' and sun==b'SUN2' and count==num and size==(before/'Minagi.bin').stat().st_size
    mo.write(struct.pack('<4sI',sig,count+len(db)))
    so.write(struct.pack('<4sII',sun,0,num+len(db)))
    n=0
    for j in range(count):
        h=m.read(44)
        assert h==s.read(44)
        key,f,nv,ni=struct.unpack('<32sIII',h)
        v=np.fromfile(m,'<f4',nv*9).reshape(-1,9)
        i=np.fromfile(m,'<u4',ni).reshape(-1,3)
        d=np.fromfile(s,'u1',nv*2).reshape(-1,2)
        n+=len(i)
        if j==9:
            assert not key.strip(b'\0') and f==7
            i=adjust(key,f,v,i,d)
        emit(mo,so,key,f,v,i,d)
    assert not m.read(1) and not s.read(1) and len(out)==3
    for a in out:emit(mo,so,*a)
    assert mo.tell()==size+3*44+18*36
    so.seek(4);so.write(struct.pack('<I',mo.tell()))
for ext in ('bin','sun'):os.replace(after/('Minagi.new'+ext),after/('Minagi.'+ext))
(lab/'Art/Remap.json').write_text(json.dumps(dict(old_triangles=n,new_triangles=n,remapped=report),indent=2)+'\n')
print('Preserved',n,'triangles. New materials',list(report))

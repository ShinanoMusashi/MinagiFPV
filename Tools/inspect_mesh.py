from pathlib import Path
import struct, numpy as np, collections
root=Path(__file__).resolve().parents[1]
def sections():
    with open(root/'Content/Flight/Minagi.bin','rb')as f:
        magic,n=struct.unpack('<4sI',f.read(8));assert magic==b'MNG1'
        for j in range(n):
            ty,flags,nv,ni=struct.unpack('<32sIII',f.read(44))
            p=np.fromfile(f,'f',nv*9).reshape(-1,9);ii=np.fromfile(f,'I',ni).reshape(-1,3)
            assert ii.max()<nv and np.isfinite(p[:,:8]).all()
            yield ty.strip(b'\0').decode(),flags,p,ii
        assert not f.read()
if __name__=='__main__':
    stats=collections.defaultdict(lambda:np.zeros(5))
    for ty,flags,p,ii in sections():
        x,y,z=p[:,:3].T
        A,B,C=p[ii,:3].transpose(1,0,2)
        N=np.cross(B-A,C-A)
        sg=np.einsum('ij,ij->i',N,p[ii[:,0],3:6])
        stats[ty]+=[len(ii),(sg<0).sum(),(((sg>=0))&(abs(sg)>1.e-6)).sum(),(flags&1)*len(ii),len(p)]
        if flags&1:
            for yy in [-653,-600,-470,-320,2200]:
                target=np.array([0,yy,310])
                # Broad-phase collision candidates
                near=np.all((np.minimum.reduce([A,B,C])<=target+12)&(np.maximum.reduce([A,B,C])>=target-12),axis=1)
                if near.any():print('check',ty,yy,int(near.sum()),(A[near][0]/100).round(2),(C[near][0]/100).round(2))
    for key,val in sorted(stats.items()):print(key or 'flat',val.astype('i'))

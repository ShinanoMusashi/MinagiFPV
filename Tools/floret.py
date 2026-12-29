from nursery import *
import subprocess
from pack import read
q=data(101);p=q['p'];t=q['tri']
mat=np.zeros((len(p),9),'f')
mat[:,:3]=p;mat[:,3:6]=q['n'];mat[:,6:8]=q['uv']
with open(bake/'Hydrangea.geom','wb') as f:
    f.write(struct.pack('<II',len(p),len(t)))
    mat.tofile(f);t.astype('I').tofile(f)
subprocess.run([str(bake/'Chart')],cwd=root,check=True)
a=np.fromfile(bake/'Hydrangea.light','f').reshape(2048,2048)
valid=a>=0
print('hydrangea sky fraction',valid.mean(),np.percentile(a[valid],[10,40,60,85,95,99]),flush=True)
for j in range(6):
    for axis,d in ((0,1),(0,-1),(1,1),(1,-1)):
        mask=~valid&np.roll(valid,d,axis)
        v=np.roll(a,d,axis)
        a[mask]=v[mask];valid|=mask
a[~valid]=.22
# Store independent of the normal map so that shadowed petals keep a separate mip chain.
raster(tiles/'ReliefCalyx.png',np.repeat(sat(a)[:,:,None],3,axis=2))

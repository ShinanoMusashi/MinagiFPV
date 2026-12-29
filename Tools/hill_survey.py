from nursery import *
x=np.load(bake/'Ridge/CAP.npy',mmap_mode='r');N=len(x)
# The ortho camera looks straight down, so the ray depth gives a metric elevation.
for layer in (3,4):
    a=x[:,:,layer].astype('f');print(layer,np.percentile(a[a>0],[0,1,10,25,50,75,90,99,100]),(a>.5).mean())
z=172-x[:,:,4].astype('f')
h=(z>0)&(z<90)
print(np.percentile(x[h][:,:3],[8,20,50,80,95],axis=0))
rgb=np.where(h[:,:,None],x[:,:,:3],np.array([.032,.112,.15],'f'))
s=rgb.reshape(N//8,8,N//8,8,3).mean((1,3),dtype='f')
raster(root/'Proof/FromAbove.png',srgb(sat(s[::-1])))


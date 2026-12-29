"""Real-world plan UV atlas per slab. Colours are sRGB, relief is linear.
The RGB plate keeps local indirect light under furniture and at the roots.
The alpha channel holds the isotropic substrate brightness, without shadows.
The second packed map carries tangent relief (RG) and micro-roughness (B).
"""
from pack import read, bake, root, tiles, srgb, sat, raster, np
from pathlib import Path
import sys

def band(x):
    return .28*x[...,0]+.59*x[...,1]+.13*x[...,2]

def write(key):
    room=key=='Indoor'
    folder=bake/key
    light=read(folder/'Lit.exr')
    a=light[:,:,3]
    valid=a>.88
    assert valid.mean()>.72,key
    light=np.maximum(light[:,:,:3],0.)/np.maximum(a[:,:,None],.3)
    diffuse=np.clip(read(folder/'Colour.exr')[:,:,:3],0.,1.)
    # Keep the real, fine contact shadow beneath curled leaves and stones. Suppress
    # the diffuse floor a little directly underneath bench feet and bark.
    light=light/(1.+light*(.52 if room else .48))
    d=band(diffuse)
    print(key,'valid',valid.mean(),'colour',np.quantile(d[valid],[.1,.5,.9]),'lit',np.quantile(band(light)[valid],[.1,.5,.9]),flush=True)
    out=np.dstack((light,np.sqrt(d)))
    # Dilate the last valid texel out to 16 pixels past the skirt for trilinear minification.
    # Rectangular scan windows extend past the matching support on every side.
    h,w=valid.shape
    for step in (1,2,4,8,16):
        for axis in (0,1):
            for dx in (-step,step):
                ok=~valid & np.roll(valid,dx,axis)
                y,x=np.where(ok)
                out[y,x]=out[(y-(axis==0)*dx)%h,(x-(axis==1)*dx)%w]
                valid[y,x]=1
    out[:,:,:3]=srgb(sat(out[:,:,:3]))
    raster(tiles/('Scan'+key+'.png'),out)
    if key=='Court':return
    # One photographic close-up layer that does not carry sun or AO.
    src='Chip' if room else 'Slab'
    n=read(next((bake/'Native').glob(src+'n.*')),2048)
    r=read(next((bake/'Native').glob(src+'r.*')),2048)[:,:,0]
    normal=read(folder/'Normal.exr')[:,:,:3]
    print(key,'normal range',np.quantile(normal[::9,::9,2],[.05,.5,.95]),'roughness',np.quantile(r,[.05,.5,.95]),flush=True)
    raster(tiles/('Relief'+key+'.png'),np.stack([n[:,:,0],1.-n[:,:,1],r],2))
if __name__=='__main__':
    for key in sys.argv[1:] or ['Indoor','Apron','Court']:write(key)

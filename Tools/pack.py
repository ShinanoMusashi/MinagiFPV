"""Convert native linear light and surface maps to Unreal-ready, straight-alpha textures."""
from stationlib import *
import OpenImageIO as oi,sys
def read(file,limit=None):
    a=oi.ImageBuf(str(file))
    w,h=a.spec().width,a.spec().height
    if limit and (w!=limit or h!=limit):
        a=oi.ImageBufAlgo.resize(a,roi=oi.ROI(0,limit,0,limit))
    return a.get_pixels(oi.FLOAT)
def plants(key):
    x=read(bake/('Plants/'+key+'.exr'))
    a=sat(x[:,:,3]);ok=a>.025
    rgb=np.maximum(0,x[:,:,:3])/np.maximum(.055,a[:,:,None])
    print(key,round(a.mean(),3),np.quantile(rgb[ok][::7],[.25,.5,.75,.96],axis=0).round(3),flush=True)
    strength={'Sprig':1.,'Crown':1.,'Clump':.79}[key]
    rgb=rgb*strength
    rgb=rgb/(1.+rgb*.77)+.0017
    # Extend the nearest RGB, including through narrow gaps between individual leaves.
    for j in range(6):
        for axis,d in ((1,-1),(0,1),(1,1),(0,-1)):
            mask=~ok&np.roll(ok,d,axis)
            r,c=np.nonzero(mask)
            rgb[r,c]=rgb[(r-d*(axis==0))%len(rgb),(c-d*(axis==1))%rgb.shape[1]]
            ok[r,c]=True
    rgb[~ok]=[.022,.052,.007]
    opacity=sat((a-.013)*1.32)
    raster(tiles/(key+'.png'),np.dstack([srgb(sat(rgb)),opacity]))
    raster(root/('Proof/'+key+'.png'),np.dstack([srgb(sat(rgb)),a]))
def pbr():
    folder=bake/'Native'
    for key in ['Bark','Andesite','Schist','Slab','Planks','Moss','Patina']:
        n=2048 if key in ('Bark','Andesite') else 1024
        v=read(next(folder.glob(key+'n.*')),n)
        r=read(next(folder.glob(key+'r.*')),n)[:,:,0]
        # The red/green tangent components and the original linear roughness.
        raster(tiles/('Relief'+key+'.png'),np.stack([v[:,:,0],1-v[:,:,1],r],2))
        print('Relief',key,float(v[:,:,:2].std()),float(r.mean()),flush=True)
if __name__=='__main__':
 for item in sys.argv[1:]:
    if item in ['West','East','Path']:
        # Cycles colour in plan coordinates. Retain shadowing but leave headroom for direct UE illumination.
        col=np.maximum(read(bake/(item+'.exr'))[:,:,:3],0.)
        raster(tiles/('Scan'+item+'.png'),srgb(sat(col/(1.+.35*col))))
    elif item=='sand':
        col=np.maximum(read(bake/'Sand.exr')[:,:,:3],0.)
        raster(tiles/'Sand.png',srgb(sat(col/(1.+.49*col))))
    elif item=='stone':pbr()
    else:plants(item)

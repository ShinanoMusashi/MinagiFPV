"""Pack the four orthographic charts and the roof, expanding seams in linear light."""
from pack import *
def light(key):
    src=read(bake/('Hall/'+key+'.exr'))
    assert src.shape==(2048,2048,4)
    wet=src[:,:,3]>.045
    rgb=src[:,:,:3]/np.maximum(.036,src[:,:,3:])
    # Fill the chart border with real neighbouring colours before mip generation.
    for _ in range(11):
        for axis,sign in [(0,1),(0,-1),(1,1),(1,-1)]:
            y,x=np.nonzero((~wet)&np.roll(wet,sign,axis))
            rgb[y,x]=rgb[(y-sign*(axis==0))%len(rgb),(x-sign*(axis==1))%len(rgb)]
            wet[y,x]=True
    rgb[~wet]=[.016,.012,.007]
    return srgb(sat(rgb/(1.+.26*rgb)))
faces=np.zeros((4096,4096,3),'f')
for index,key in enumerate(('Front','East','Back','West')):
    y,x=divmod(index,2)
    faces[y*2048:y*2048+2048,x*2048:x*2048+2048]=light(key)
raster(tiles/'ScanHall.png',faces)
raster(tiles/'ScanGable.png',light('Roof'))


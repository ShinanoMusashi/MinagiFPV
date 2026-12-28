from pack import *
native=bake/'Native'
a=read(native/'LeafSet029_Opacity.png',2048)
c=read(native/'LeafSet029_Color.png',2048)
raster(tiles/'Ivy.png',np.dstack([c[:,:,:3],a[:,:,0]]))

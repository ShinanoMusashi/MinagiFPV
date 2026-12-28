"""Repeatable capillary ripples. Two wind scales reference the slope field in metres."""
from stationlib import *
N=1024
r=np.random.default_rng(8301)
k=np.fft.fftfreq(N,1./N)
x,y=np.meshgrid(k,k);rho=np.sqrt(x*x+y*y)
def ripple(freq,width,dx,dy):
    k0=x*dx+y*dy;k1=y*dx-x*dy
    radius=np.sqrt(k0*k0+k1*k1*4.8)
    spec=np.exp(-np.log(np.maximum(1,radius)/freq)**2/(2*width**2))/np.maximum(1,radius)**2.15
    spec*=1-np.exp(-rho**2*.04)
    h=np.fft.ifft2(np.fft.fft2(r.standard_normal((N,N)))*spec).real
    return h/np.std(h)
h=ripple(14,.63,.93,.38)*.91+ripple(33,.48,-.2,1)*.34+ripple(89,.49,1,-.14)*.13+ripple(160,.34,1,.22)*.077
def grad(i):
    z=np.roll(h,1,i)-np.roll(h,-1,i)
    return sat(.5+.15*z/z.std())
raster(tiles/'Wake.png',srgb(np.stack([grad(1),grad(0),sat(.5+.155*h)],2)))

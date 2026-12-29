"""Station piano: align stereo attack, balance the two channels, gently shape
the presence range. Original source is retained in the private recording folder."""
from pathlib import Path
import argparse,wave
import numpy as np
def db(x):return 20*np.log10(max(1e-12,float(x)))
def measure(x):
    print('rms',np.round(db(np.sqrt(np.mean(x*x))),3),'peak',np.round(db(np.abs(x).max()),2),'correlation',round(np.corrcoef(x.T)[0,1],3))
def master(src,dst):
    with wave.open(str(src),'rb') as f:
        assert (f.getframerate(),f.getnchannels(),f.getsampwidth())==(48000,2,2)
        x=np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,2)/32768.
    measure(x)
    # The right side lags the left by about 10 ms, which audibly cancels the
    # softest piano notes on mono speakers. Align the main arrival first.
    x[:,1]=np.r_[x[483:,1],np.zeros(483)]
    x*=np.sqrt(np.mean(x*x)/np.mean(x*x,axis=0))
    mid=x.mean(axis=1)
    x=.69*x+.31*mid[:,None]
    # Offload subsonics, lift the quiet upper partials where keys and
    # rotors overlap. Do not add notes or trim the final reverb.
    hz=np.fft.rfftfreq(len(x),1/48000)
    w=np.interp(hz,[0,34,64,129,229,386,535,751,1200,2300,5190,12900,24000],
                    [0,0,.84,.88,.97,1.053,1.47,1.91,2.1,2.05,1.46,.92,0])
    for j in range(2):
        x[:,j]=np.fft.irfft(np.fft.rfft(x[:,j])*w,n=len(x))
    # The first 45 s are slightly louder. Leave internal rests intact, with
    # a very slow linked stereo gain rider that never lifts silence.
    sub=4800
    m=np.mean((x*x).reshape(-1,sub,2),axis=(1,2))
    win=np.hanning(121);env=np.sqrt(np.convolve(m,win/win.sum(),'same'))
    g=np.clip((.020/np.maximum(env,.0001))**.36,.78,1.34)
    x*=np.interp(np.arange(len(x))/sub,np.arange(len(g))+.5,g)[:,None]
    x*=min(.79/np.max(np.abs(x)),.052/np.sqrt(np.mean(x*x)))
    x[:9600]*=np.linspace(0,1,9600)[:,None]
    x[-96000:]*=np.linspace(1,0,96000)[:,None]**2
    measure(x)
    with wave.open(str(dst),'wb') as f:
        f.setparams((2,2,48000,0,'NONE','not compressed'))
        f.writeframes(np.rint(x*32767).astype('<i2').tobytes())
if __name__=='__main__':
    a=argparse.ArgumentParser()
    a.add_argument('source',type=Path)
    a.add_argument('output',type=Path)
    args=a.parse_args()
    master(args.source,args.output)


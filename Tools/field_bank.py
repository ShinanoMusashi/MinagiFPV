"""Prepare the Minagi 02.3 ambient bank offline. Python 3, NumPy and ffmpeg.
Input names and sources are in Content/Flight/FieldCredits.txt. All cue times
are in the original recording. The music master is not overwritten.
"""
from pathlib import Path
import argparse, subprocess, struct, hashlib
import numpy as np

RATE=24000
def decode(p,ch=1):
    data=subprocess.check_output(['ffmpeg','-nostdin','-loglevel','error','-i',str(p),
        '-vn','-ar',str(RATE),'-ac',str(ch),'-f','f32le','-'])
    x=np.frombuffer(data,'<f4').reshape(-1,ch).astype(np.float64)
    if not np.all(np.isfinite(x)):raise ValueError(p)
    return x if ch==2 else x[:,0]

def sec(x,a,b):
    assert 0<=a<b<=len(x)/RATE
    return x[round(a*RATE):round(b*RATE)].copy()

def colour(x,points):
    f=np.fft.rfftfreq(len(x),1/RATE)
    spec=np.fft.rfft(x)
    spec*=np.interp(f,*zip(*points))
    return np.fft.irfft(spec,n=len(x))

def separate(x,forest=False,weak=False):
    # Frequency-bin gating. Preserve band-limited transients for the bird
    # one-shots. For the forest, retain the broadband changes in leaf noise
    # while rejecting narrow chirps. No fixed white-noise layer.
    n,h=1024,256
    w=np.hanning(n)
    pad=np.pad(x,(n,n+h),'reflect')
    windows=np.lib.stride_tricks.sliding_window_view(pad,n)[::h]
    spectrum=np.fft.rfft(windows*w,axis=1)
    a=np.abs(spectrum)
    base=np.maximum(1e-8,np.quantile(a,.52,axis=0))
    def blur(x,k):
        return sum(np.roll(x,j,axis=0) for j in range(-k,k+1))/(2*k+1)
    if forest:
        # Compress only extreme narrow peaks per band. Wider gusts stay intact.
        env=np.quantile(a[:,10:245]/base[10:245],.52,axis=1)
        ratio=a/np.maximum(1e-7,base[None,:]*blur(env,6)[:,None])
        avg=blur(ratio,4)
        maximum=np.clip(1.88*np.power(1.26/np.maximum(.1,avg),1.64),.32,3.8)
        gain=np.minimum(1,maximum/(ratio+.0001))
        spectrum*=gain
    else:
        ratio=(.5*a+.5*blur(a,1))/base
        at=np.clip((ratio-(1.94 if weak else 1.88))/(2.1 if weak else 3.1),0,1)
        keep=at*at*(3-2*at)
        # Frequency and time smoothing keeps the call's reverb intact.
        gain=.023+.977*(.66*keep+.21*blur(keep,2)+.065*np.roll(keep,1,axis=1)+.065*np.roll(keep,-1,axis=1))
        spectrum*=gain
    vec=np.fft.irfft(spectrum,n=n,axis=1)*w
    out=np.zeros_like(pad)
    for i,frame in enumerate(vec):out[i*h:i*h+n]+=frame
    return out[n:n+len(x)]*(h/np.sum(w*w))

def rustle(x):
    # Keep the fine moving leaves, excise the hard branch knock around 15s.
    # Tame the few remaining close crackles before mixing along the canopy.
    v=colour(x,[(0,0),(235,0),(760,.12),(1690,.76),(2790,.84),(5430,.62),(8100,.43),(10430,0)])
    gain=.044/max(1e-6,np.std(v))
    return np.tanh(v*gain*6)/6
def wrap(x,fade):
    n=int(RATE*fade)
    theta=np.linspace(0,np.pi*.5,n)
    x[:n]=x[-n:]*np.cos(theta)+x[:n]*np.sin(theta)
    return x[:-n]
def fade(x,first,last):
    n,m=round(first*RATE),round(last*RATE)
    x[:n]*=np.sin(np.linspace(0,np.pi/2,n))**2
    x[-m:]*=np.cos(np.linspace(0,np.pi/2,m))**2
    return x
def level(x,goal,peak=.85):
    x=x-x.mean(axis=0)
    gain=min(goal/max(1e-9,np.sqrt(np.mean(x*x))),peak/np.max(np.abs(x)))
    return x*gain
def encode(key,src,out,check):
    assert 1000<len(src)<RATE*178 and np.max(abs(src))<1.
    p=np.rint(src*32767).astype('<i2')
    ch=1 if src.ndim==1 else 2
    out.write(struct.pack('<II',len(src),ch))
    out.write(p.tobytes())
    if check and key!='music':
        (check/(key+'.s16')).write_bytes(p.tobytes())
    print(key,'%.3fs rms %.4f peak %.4f'%(len(src)/RATE,np.mean(src*src)**.5,np.max(abs(src))))

def build(root,master,file,check):
    w=decode(root/'Ontario.ogg')
    tree=decode(root/'Canopy.ogg',2)
    rust=decode(root/'Rustle.wav',2)
    b=decode(root/'Nara.ogg')
    c=decode(root/'Evening.ogg')
    tracks=[]
    # Laps at several different sections of the rock bank, and light water
    # movement in open water. Reduce the boom of wind on the shotgun mic.
    for i,(start,end,joint) in enumerate(((118.2,141.1,2.15),(249.7,273.4,2.89),(146.7,164.3,1.41),(55.3,68.24,1.12))):
        v=colour(sec(w,start,end),[(0,0),(73,0),(149,.12),(250,.63),(505,.89),(1170,1.14),(3710,1.06),(7590,.8),(10900,0)])
        tracks.append(('water'+str(i),level(wrap(v,joint),.098)))
    for i,(a,z,xf) in enumerate(((.08,22.47,2.37),(19.62,39.80,1.67))):
        v=separate(sec(tree[:,i],a,z),forest=True)
        v=colour(v,[(0,0),(80,0),(173,.44),(395,1.17),(951,1.13),(2210,.76),(3390,.57),(5100,.58),(6900,.77),(9630,.14),(11300,0)])
        v=level(wrap(v,xf),.095)
        t=np.arange(len(v))/RATE
        gust=.68+.29*np.cos(t*2*np.pi/np.max(t)*(2+i)+2.6*i)+.095*np.cos(t*2*np.pi/np.max(t)*5+.7*i)
        tracks.append(('leaf'+str(i),level(v*gust,.088)))
    # Strong calls, distant answers and short twitter. Keep the original pitch.
    for i,(a,z) in enumerate(((5.87,9.1),(16.85,20.28),(28.81,31.97),(43.08,45.23),(13.21,16.3),(22.93,26.41),(37.41,41.14))):
        v=separate(sec(b,a,z),weak=i>=4)
        v=colour(v,[(0,0),(830,0),(1160,.53),(1570,1),(2610,.86),(3100,.68),(4600,.56),(5240,0)])
        tracks.append(('bird'+str(i),level(fade(v,.24,.35),.072 if i<4 else .049,.53)))
    # No clicks / handling noises at 18 s and 44 s. Stagger naturally fading
    # insects instead of keeping a continuous high tone under the music.
    for i,(a,z) in enumerate(((20.43,29.53),(30.61,42.39),(6.91,16.2))):
        v=colour(sec(c,a,z),[(0,0),(980,0),(1500,.31),(2300,.87),(2820,1),(3320,.70),(3770,.21),(3900,0)])
        tracks.append(('cicada'+str(i),level(fade(v,1.35,2.3),.080,.58)))
    tracks.append(('leaves',level(wrap(rustle(sec(rust[:,0],.47,14.19)),1.18),.078)))
    tracks.append(('leaves2',level(wrap(rustle(sec(rust[:,1],2.05,12.7)),1.33),.078)))
    piano=decode(master,2)
    assert abs(len(piano)-132*RATE)<100
    # Conservatively trim infrasonic energy in the game copy. Preserve
    # stereo, pitch, internal rests, natural tail and musical dynamics.
    eq=[(0,0),(24,0),(55,.75),(164,.96),(435,1.07),(869,1.21),(2800,1.31),(8300,.90),(10910,0)]
    song=np.stack([fade(colour(ch,eq),.25,2) for ch in piano.T],axis=1)
    # Do the linked peak trim once on the offline waveform. A 35 ms
    # look-ahead and 240 ms release leave a struck note clean and avoid
    # changing the stereo image. In the mixer the piano stays linear.
    song=level(song,.046,.76)
    block=RATE//200
    n=len(song)
    x=np.pad(song,((0,-n%block),(0,0)))
    peaks=np.max(abs(x.reshape(-1,block,2)),axis=(1,2))
    trim=np.maximum(0.,np.log(np.maximum(peaks,1e-7)/.344))
    envelope=trim.copy()
    for j in range(1,50):
        envelope[j:]=np.maximum(envelope[j:],trim[:-j]*max(0.,1-(j-1)/48)**2)
        envelope[:-j]=np.maximum(envelope[:-j],trim[j:]*max(0.,1-(j-1)/7)**2)
    song*=np.exp(-np.interp(np.arange(n)/block,np.arange(len(peaks))+.5,envelope))[:,None]
    tracks.append(('music',song))
    assert len(tracks)==19
    with open(file,'wb') as out:
        out.write(struct.pack('<4sII',b'MSF1',RATE,len(tracks)))
        for tag,v in tracks:encode(tag,v,out,check)
    print(hashlib.sha256(file.read_bytes()).hexdigest())
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('source',type=Path)
    ap.add_argument('master',type=Path)
    ap.add_argument('--check',type=Path)
    ap.add_argument('--out',type=Path,default=Path(__file__).resolve().parents[1]/'Content/Flight/Field.bin')
    opts=ap.parse_args()
    if opts.check:opts.check.mkdir(exist_ok=True,parents=True)
    build(opts.source,opts.master,opts.out,opts.check)


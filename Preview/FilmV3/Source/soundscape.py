"""Scoreless ending. Pencil is dry Sound foley. Other samples are the live
stereo output of Minagi's listener moving from the platform to the lake."""
from score import *
from paths import SPAN,smooth
import json
sr=48000
def shape(x,*points):
    t=np.arange(len(x),dtype='f8')/sr
    return np.interp(t,*np.array(points).T)[:,None]
def assembly_mix(samples=None):
    buf=np.fromfile(samples if samples else take('finish')/'mixer.f32',np.float32).reshape(-1,2)
    t=np.arange(len(buf))/sr
    if not samples:assert len(buf)==SPAN*sr
    # A low-level establishing bed under the sketch, bringing forward the
    # water as the dolly recedes and the near wave detail becomes quieter.
    gain=shape(buf,(0,.11),(1.3,.38),(1.9,.71),(2.7,2.30),(4.8,2.95),(6.4,5.13),(9.5,7.98),(12.4,8.18),(14.5,9.6),(16.,10.1))
    gate=smooth(t/.82)*smooth((len(buf)/sr-t)/1.21)
    ambience=buf*gain*gate[:,None]
    raw=sp.check_output(['ffmpeg','-loglevel','error','-i',str(base/'Source/Assets/Pencil.wav'),'-af','highpass=f=145,lowpass=f=8800','-ar','48000','-ac','2','-f','f32le','-'])
    pen=np.frombuffer(raw,dtype=np.float32).reshape(-1,2)
    subt=np.arange(len(pen))/sr
    pen=pen*10**(33.5/20)*shape(pen,(0,1.),(.95,1.),(1.7,.68),(2.25,.76),(2.8,0.))*smooth((subt-.18)/.28)[:,None]
    # The first stroke travels subtly left to right, like the ink on screen.
    u=smooth(subt/1.5)
    pen*=np.stack([1.07-.20*u,.88+.22*u],axis=1)
    pad=round(.095*sr)
    ambience[pad:pad+len(pen)]+=pen
    assert np.isfinite(ambience).all() and max(abs(ambience.ravel()))<.87
    return ambience.astype('f')
def print_mix():
    from finish import meters
    p=edit/'assembly.wav'
    m=assembly_mix()
    def save(db):
        sp.run(['ffmpeg','-nostdin','-y','-v','error','-f','f32le','-ar','48000','-ac','2','-i','-','-af',f'highpass=f=40,volume={db:.2f}dB,alimiter=limit=.70:attack=5:release=92:level=0:latency=1','-c:a','pcm_s24le',str(p)],input=m.tobytes(),check=True)
    save(0)
    initial=meters(p);db=min(13,-22.3-initial[0]);save(db)
    print('epilogue',initial,'gain',db,'after',meters(p),flush=True)
    return p
def mux_short():
    from assembly import steps,cn,en
    from finish import meters
    m=lab/'assembly.txt'
    j=[round(t*60) for t in steps]+[SPAN*60]
    m.write_text(';FFMETADATA1\n'+''.join(f'[CHAPTER]\nTIMEBASE=1/60\nSTART={j[i]}\nEND={j[i+1]}\ntitle={c} · {en[i]}\n' for i,c in enumerate(cn)))
    out=base/'Minagi-Breakdown.mp4'
    tmp=edit/('mux-'+out.name)
    title='水凪駅   /   场景分解   ·   MINAGI'
    credit=credits().split('"雨後の水凪')[0]+'\nGraphite pencil foley created with OpenAI Sound. No score. Live environmental mix from Minagi FPV.\n'
    sp.run(['ffmpeg','-nostdin','-y','-v','error','-i',str(edit/'assembly.mp4'),'-i',str(edit/'assembly.wav'),'-f','ffmetadata','-i',str(m),'-map','0:v:0','-map','1:a','-map_chapters','2','-metadata','title='+title,'-metadata','comment='+credit,'-c:v','copy','-video_track_timescale','60000','-c:a','aac','-b:a','256k','-ar','48000','-movflags','+faststart',str(tmp)],check=True)
    dest=tag_sdr(tmp)
    print(out.name,meters(dest))
    dest.replace(out)
if __name__=='__main__':print_mix();mux_short()

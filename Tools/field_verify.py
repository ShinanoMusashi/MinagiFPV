"""Audit the matching 54 s UE sound flights. Generate the offline listening guide.
Requires NumPy and FFmpeg. No network, microphone, or system audio access.
"""
from pathlib import Path
import argparse, csv, hashlib, json, subprocess
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
RATE,FRAMES=48000,3240
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def floats(path):
    x=np.fromfile(path,'<f4').reshape(-1,2)
    assert x.shape==(FRAMES*800,2) and np.isfinite(x).all() and np.abs(x).max()<.98,path
    return x
def db(x):
    return round(float(10*np.log10(1e-15+np.mean(np.square(x.astype('float64'))))),2)
def stats(a):
    return dict(rms_dBFS=db(a),peak_dBFS=db(np.asarray([abs(a).max()])),
                seconds=len(a)/RATE,stereo_correlation=round(float(np.corrcoef(a.T)[0,1]),3))
def meter(a):
    vals=np.mean((a*a).reshape(-1,RATE//10,2),axis=(1,2))
    return np.clip(np.rint(10*np.log10(vals+1.e-12)),-90,0).astype(int).tolist()
def media(p,t,video=False):
    info=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_format','-of','json',str(p)]))
    audio=[s for s in info['streams'] if s['codec_type']=='audio']
    assert len(audio)==1
    a=audio[0]
    assert int(a['sample_rate'])==RATE and a['channels']==2 and abs(float(a['duration'])-t)<.032,p
    if video:
        v=next(s for s in info['streams'] if s['codec_type']=='video')
        assert v['width']==1440 and v['height']==810 and v['r_frame_rate']=='60/1'
        assert int(v['nb_frames'])==FRAMES and abs(float(v['duration'])-t)<.002
        subprocess.run(['ffmpeg','-nostdin','-v','error','-xerror','-i',str(p),'-map','0:v','-f','null','-'],check=True)
    if p.name in ('Flight.mp4','Nature.mp3'):
        tags=json.dumps(info['format'].get('tags',{}))
        assert 'Gravity Sound' in tags and 'ISAKA Yoji' in tags,p
        if video:assert 'DV8 Racing' in tags
    pcm=subprocess.check_output(['ffmpeg','-nostdin','-v','error','-xerror','-i',str(p),'-map','0:a','-f','f32le','-'])
    buf=np.frombuffer(pcm,'<f4').reshape(-1,2)
    assert t*RATE<=len(buf)<t*RATE+1200 and np.isfinite(buf).all() and np.max(abs(buf))<.95,p
    buf=buf[:t*RATE]
    assert db(buf)>-60 and db(buf[-1200:])<-54,(p,db(buf[-1200:]))
    return buf
def similarity(a,b):
    return round(float(np.corrcoef(a[:RATE*51].ravel(),b[:RATE*51].ravel())[0,1]),6)
def main(q):
    out=q.out
    with (q.nature/'flight.csv').open() as f:
        seq=list(csv.DictReader(f))
    assert len(seq)==FRAMES and all(int(x['frame'])==i and int(x['hit'])==0 for i,x in enumerate(seq))
    y=np.array([float(r['z']) for r in seq])*.01
    assert y.max()>18 and .2<y.min()<1
    b={k:floats(q.buses/(k+'.f32')) for k in ('water','leaves','bird','cicada','nature','score','mix')}
    envi=floats(q.nature/'mixer.f32')
    assert db(envi-b['nature'])<-94,db(envi-b['nature'])
    assert db(sum(b[k] for k in ('water','leaves','bird','cicada'))-b['nature'])<-125
    assert db(b['nature']+b['score']-b['mix'])<-125
    def cut(k,t,u):return db(b[k][t*RATE:u*RATE])
    assert cut('water',28,35)>cut('water',0,7)+30
    assert cut('leaves',15,23)>cut('leaves',38,45)+20
    assert cut('bird',2,7)>-59 and cut('cicada',4,9)>-55 and cut('bird',44,54)<-100
    assert cut('nature',47,54)<cut('nature',29,35)-27
    assert cut('score',0,2)<-118 and cut('score',3,10)>-50
    wave=media(out/'AfterRain.wav',132)
    mp3=media(out/'AfterRain.mp3',132)
    atmos=media(out/'Nature.mp3',54)
    assert similarity(atmos,envi)>.97 and similarity(wave,mp3)>.97
    measures={'frames':len(seq),'seconds':54,'stereo_samples':len(envi),'collision_count':0,
        'altitude_over_lake_m':[round(float(y.min()),2),round(float(y.max()),2)],
        'field_sha256':sha(ROOT/'Content/Flight/Field.bin'),
        'replay_residual_dBFS':db(envi-b['nature']),
        'buses':{k:stats(v) for k,v in b.items()},
        'listening_windows_dBFS':{f'{t}-{u}s':{k:cut(k,t,u) for k in b} for t,u in [(0,7),(15,23),(28,35),(38,42),(47,54)]},
        'files':{'AfterRain.wav':stats(wave),'AfterRain.mp3':stats(mp3),'Nature.mp3':stats(atmos)}}
    trace={'height':np.round(y[::6],2).tolist(),**{k:meter(b[k]) for k in ('water','leaves','bird','cicada')}}
    for k,f in [('theme',wave),('nature',envi)]:
        rms=np.sqrt(np.mean(f.reshape(180,-1,2)**2,axis=(1,2)))
        trace[k]=np.clip(np.round(98*np.sqrt(rms/max(rms))),2,98).astype(int).tolist()
    (out/'readings.js').write_text('window.MinagiField='+json.dumps(trace,separators=(',',':'))+';\n')
    if q.flight:
        assert sha(q.flight/'flight.csv')==sha(q.nature/'flight.csv')
        full=floats(q.flight/'mixer.f32')
        take=media(out/'Flight.mp4',54,True)
        assert similarity(full,take)>.97
        assert -37<db(full)<-24 and np.abs(full).max()<.45
        measures.update(game_mix=stats(full),video_pcm_correlation=similarity(full,take),csv_sha256=sha(q.flight/'flight.csv'))
        measures['files']['Flight.mp4']=stats(take)
    for name,m in measures['files'].items():
        m['sha256']=sha(out/name)
        print(name,m['rms_dBFS'],m['peak_dBFS'])
    if q.flight:(out/'audit.json').write_text(json.dumps(measures,indent=2)+'\n')
    print('Nature replay residual',measures['replay_residual_dBFS'],'dBFS')
if __name__=='__main__':
    a=argparse.ArgumentParser()
    a.add_argument('--nature',type=Path,required=True)
    a.add_argument('--buses',type=Path,required=True)
    a.add_argument('--flight',type=Path)
    a.add_argument('--out',type=Path,default=ROOT/'Preview'/'Sound')
    main(a.parse_args())

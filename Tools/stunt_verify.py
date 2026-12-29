"""Verify Minagi's real pawn run. Requires Python 3, plus ffprobe/ffmpeg for an MP4."""
import array
import csv
import json
import math
import subprocess
import sys
from pathlib import Path

def require(ok, label):
    if not ok:
        raise ValueError(label)

def verify_run(path, perf=False):
    with (path/'flight.csv').open() as f:
        data=[{k:float(v) for k,v in r.items()} for r in csv.DictReader(f)]
    require(len(data)==1860 and all(i==s['frame'] and all(map(math.isfinite,s.values()))
            for i,s in enumerate(data)),'sequence length or invalid data')
    def values(k,a,b):
        return [x[k] for x in data[a:b]]
    def travel(a,b):
        return math.sqrt(sum((data[a][k]-data[b][k])**2 for k in ('x','y','z')))/100
    if not perf:
        require(all(values('paused',31,162)) and travel(33,161)<.01,'pause')
        require(data[65]['mode']==0 and data[140]['mode']==1,'normal to sports')
    require(max(values('contacts',162,1020))==0,'unexpected aerobatics impact')
    require(min(values('up',196,270))<-.95 and data[275]['up']>.95,'complete roll')
    require(max(values('up',370,465))<-.94 and travel(375,460)>10,'inverted flight')
    require(data[539]['up']>.97 and min(values('up',558,635))<-.96 and
            min(values('pitch',558,635))<-82 and max(values('pitch',558,635))>82 and
            data[649]['up']>.98,'inversion recovery and flip')
    require(min(values('bank',670,700))<-78 and data[750]['up']>.98,'manual roll and C')
    require(max(values('vz',831,900))>1900 and data[928]['z']-data[803]['z']>1500,'punch')
    impacts=[]
    for start,stop,surface,phase in [(1020,1260,1,2),(1260,1500,2,2),(1500,1674,6,3)]:
        crash=next(i for i in range(start,stop) if data[i]['phase'])
        end=next(i for i in range(crash,stop) if data[i]['phase']==phase)
        hit=data[crash]
        require(hit['surface']==surface and hit['into_kmh']>15 and max(values('amp',crash,stop))==0,'impact or cutoff')
        require(all(s==phase for s in values('phase',end,stop)) and
                max(values('speed',end,stop))==0,'resting velocity')
        if phase==2:
            require(hit['z']-data[end]['z']>125 and data[end]['turns']>.7 and
                    data[end]['bounce']>=1 and travel(end,stop-1)<.01,'fall, rotation, support')
        else:
            require(data[stop-1]['z']<=13 and max(values('wash',end,end+25))>.03,'splash')
        impacts.append(dict(surface=surface,frame=crash,kmh=hit['hit_kmh'],
                            normal_kmh=hit['into_kmh'],settled=end,turns=data[end]['turns'],
                            drop_m=round((hit['z']-data[end]['z'])/100,3)))
    require(data[-1]['mode']==0 and data[-1]['spot']==2 and data[-1]['contacts']==0 and
            data[-1]['y']>1000 and data[-1]['amp']>0,'normal mode return through door')
    result=dict(frames=len(data),inverted_m=round(travel(375,460),2),
                punch_ms=round(max(values('vz',831,900))/100,2),impacts=impacts)
    if not perf:
        raw=(path/'mixer.f32').read_bytes()
        require(len(raw)==len(data)*800*2*4,'PCM duration')
        pcm=array.array('f',raw)
        if sys.byteorder=='big':
            pcm.byteswap()
        peak=max(map(abs,pcm))
        require(.015<peak<.96 and all(map(math.isfinite,pcm)),'sample peak or NaNs')
        require(max(map(abs,pcm[120*1600:160*1600]))<.0001,'menu silence')
        result['peak_dBFS']=round(20*math.log10(peak),2)
    return result

def verify_movie(file):
    m=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_chapters',
                                         '-show_format','-of','json',str(file)]))
    v,=[s for s in m['streams'] if s['codec_type']=='video']
    a,=[s for s in m['streams'] if s['codec_type']=='audio']
    require((v['width'],v['height'],v['r_frame_rate'],int(v['nb_frames']))==
            (1440,810,'60/1',1860),'video format')
    require(a['channels']==2 and int(a['sample_rate'])==48000 and abs(float(a['duration'])-31)<.024,'AAC duration')
    tags=json.dumps(m['format']['tags'])
    require(all(name in tags for name in ['DV8 Racing','ISAKA Yoji','Gravity Sound']),'attribution')
    require(len(m['chapters'])>=6,'chapters')
    subprocess.run(['ffmpeg','-nostdin','-v','error','-xerror','-i',str(file),'-map','0:v:0','-map','0:a:0',
                    '-f','null','-'],check=True)
    return dict(video=v['codec_name'],fps=v['r_frame_rate'],audio=a['codec_name'],chapters=len(m['chapters']))

if __name__=='__main__':
    folder=Path(sys.argv[1])
    result=verify_run(folder, '--perf' in sys.argv)
    if '--movie' in sys.argv:
        result.update(verify_movie(folder.with_suffix('.mp4')))
    print(json.dumps(result,indent=2))


from score import *
from finish import meters,instructions
import json,sys,hashlib,re
def readcsv(d):return np.genfromtxt(d/'flight.csv',names=True,delimiter=',')
def check_review(video,full,chap):
    page=(base/'index.html').read_text()
    for name in re.findall(r'(?:href|src|poster)="(.*?)"',page):
        assert (base/name).is_file(),name
    tracks,tips=[json.loads(line.split('=',1)[1][:-1]) for line in (base/'Route.js').read_text().splitlines()]
    assert len(tracks)==len(seq) and tips==[list(x) for x in instructions()]
    offset=0 if full else 18
    count=0
    for s,c in zip(tracks[0 if full else 3:],chap,strict=True):
        assert s['name']==c['tags']['title'] and s['id']+':' in page
        assert s['start']==float(c['start_time'])+offset and s['length']==float(c['end_time'])-float(c['start_time'])
        assert len(s['data'])==s['length']*15
        assert all(10<151+row[0]*3.8<292 and 10<139+row[1]*3.8<380 for row in s['data'])
        count+=len(s['data'])
    def seconds(ts):
        h,m,s=ts.replace(',','.').split(':')
        return int(h)*3600+int(m)*60+float(s)+offset
    stream=sp.check_output(['ffmpeg','-v','error','-i',str(video),'-map','0:s:0','-f','srt','-'],text=True)
    for block,(a,b,text) in zip(stream.strip().split('\n\n'),tips,strict=True):
        _,t,cue=block.splitlines()
        first,last=map(seconds,t.split(' --> '))
        assert text==cue and max(abs(first-a),abs(last-b))<.002
    return {'map_samples_15Hz':count,'matched_chapters':len(chap),'matched_subtitles':len(tips)}
def inspect():
    rep={'output':{},'chapters':{},'weather':[],'distance_m':0.,'speed_kmh':0.,'mismatch_max':0.}
    tour=readcsv(root/'Proof/FilmPlayer026/Proof/LiveTour')
    assert len(tour)==6840
    modes=set()
    for i,n in enumerate(seq):
        d=take(n)
        if not (d/'flight.csv').exists() and ('--partial' in sys.argv or ('--flight' in sys.argv and n=='desk')):continue
        a=readcsv(d)
        assert len(a)==len(list(program(n)))
        assert (d/'mixer.f32').stat().st_size==len(a)*800*2*4
        assert np.isfinite(a.view(float)).all()
        assert np.max(a['contacts'])==0 or n=='strike'
        e=0
        if i>=3:
            r=tour[(cuts[i]-18)*60:(cuts[i+1]-18)*60]
            assert len(a)==len(r)
            e=max(abs(r[k]-a[k]).max() for k in 'x y z pitch yaw bank'.split())
            rep['mismatch_max']=float(max(e,rep['mismatch_max']))
            rep['distance_m']+=float(a['path'].max())
            rep['speed_kmh']=float(max(rep['speed_kmh'],max(a['kph'])))
            modes.update((a['weather']*10+a['hour']).astype(int).tolist())
        print(n,round(a['path'].max(),2),round(a['kph'].max(),1),int(a['contacts'].max()),'error:',e)
        if n in blends:
            b=readcsv(take(n+'pre'))
            assert max(abs(a[:len(b)][k]-b[k]).max() for k in 'x y z pitch yaw bank'.split())<.01
        if n=='strike':assert max(a['fall'])==2 and a['fall'][-1]==0 and a['material'][80]==2
        if n=='platform':assert a['onroad'][0] and not a['onroad'][-1] and a['link'].max() and not a['link'][-1]
        if n=='radio':assert a['radio'].sum()>350 and np.ptp(a['stickPitch'])>.8
        if n=='acro':assert np.count_nonzero(abs(a['bank'])>170)>57 and set(a['move'])=={0,1,2,3,4}
        if n=='punch':assert max(a['kph'])>90 and max(a['boost'])>0
        if n=='lamp':assert max(a['fireflies'])>0 and max(a['snowrain'])>0
        rep['chapters'][n]={'distance_m':float(a['path'].max()),'top_kmh':float(max(a['kph'])),'contacts':int(max(a['contacts'])),'replay_max_delta_cm_or_deg':float(e)}
    if '--partial' in sys.argv:return
    assert rep['mismatch_max']<.015 and modes=={0,1,2,10,11,12,20,21,22}
    rep['weather']=sorted(modes);rep['distance_m']=round(rep['distance_m'],3)
    for full in ([False] if '--flight' in sys.argv else [True,False]):
        p=base/('Minagi-FPV.mp4' if full else 'Minagi-Flight.mp4')
        dur=132 if full else 114
        j=json.loads(sp.check_output(['ffprobe','-v','error','-of','json','-show_streams','-show_chapters','-show_format',str(p)]))
        v,a,s=j['streams'][:3]
        assert v['codec_name']=='h264' and v['width']==1920 and v['height']==1080 and v['pix_fmt']=='yuv420p' and int(v['nb_frames'])==dur*60 and v['avg_frame_rate']=='60/1'
        assert a['codec_name']=='aac' and a['channels']==2 and a['sample_rate']=='48000'
        assert abs(float(a['duration'])-dur)<.023 and abs(float(v['duration'])-dur)<.0001
        assert s['codec_name']=='mov_text' and s['disposition']['default']==0
        assert 'DV8 Racing' in j['format']['tags']['comment']
        assert [round(float(c['start_time']),3) for c in j['chapters']]==[int(t)-(0 if full else 18) for t in cuts[(0 if full else 3):-1]]
        sp.run(['ffmpeg','-v','error','-xerror','-threads','4','-i',str(p),'-map','0:v','-map','0:a','-f','null','-'],check=True)
        t=np.array([float(x) for x in sp.check_output(['ffprobe','-loglevel','error','-select_streams','v:0','-show_entries','packet=pts_time','-of','csv=p=0',str(p)],text=True).splitlines()])
        assert len(t)==dur*60 and max(abs(np.sort(t)-np.arange(len(t))/60))<.000002
        stats=meters(p)
        print(p.name,dur,len(t),stats);assert stats[2]<0
        rep['output'][p.name]={'duration_s':dur,'frames':len(t),'LUFS_LRA_dBTP':stats,'bytes':p.stat().st_size,'sha256':hashlib.file_digest(p.open('rb'),'sha256').hexdigest()}
        if '--flight' not in sys.argv:rep['output'][p.name].update(check_review(p,full,j['chapters']))
    audited=json.loads((root/'Proof/Weather026Audit/Files.json').read_text())
    assert all(hashlib.file_digest((root/n).open('rb'),'sha256').hexdigest()==sig for n,sig in audited.items())
    rep['verified_game_files']=len(audited)
    (lab/'early.json' if '--flight' in sys.argv else base/'Verification.json').write_text(json.dumps(rep,ensure_ascii=False,indent=2)+'\n')
    print('verified',rep['distance_m'],rep['speed_kmh'])
if __name__=='__main__':inspect()

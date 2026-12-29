from score import *
from finish import meters,instructions
import json,sys,hashlib,re
def readcsv(d):return np.genfromtxt(d/'flight.csv',names=True,delimiter=',')
def check_review(video,full,chap):
    page=(base/'index.html').read_text()
    for name in re.findall(r'(?:href|src|poster)="(.*?)"',page):
        assert name=='Verification.json' or (base/name).is_file(),name
    tracks,tips,stages,swaps,sweeps=[json.loads(line.split('=',1)[1][:-1]) for line in (base/'Route.js').read_text().splitlines()]
    assert len(stages)==5 and len(swaps)==9 and len(sweeps)==4 and abs(sum(z['length'] for z in stages)-16)<.001
    assert len(tracks)==len(seq)+1 and tips==[list(x) for x in instructions()]
    offset=0 if full else 18
    count=0
    for s,c in zip(tracks if full else tracks[3:-1],chap,strict=True):
        assert s['name']==c['tags']['title'] and (s['id']=='making' or s['id']+':' in page)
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
from assembly import cn,en,steps,path_report
from steady import compare_open
def tours():
    return (np.concatenate([readcsv(root/'Proof/FlightCut2/Proof'/('F_'+n)) for n in ('run','home')]),
            np.concatenate([raw(n) for n in ('run','home')]))

def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def compare_measures(d):
    def at(sec):return round((sec-18)*60)
    def block(k,u,v):return d[k][at(u):at(v)]
    pos=np.array([d[c] for c in 'xyz']).T*.01
    jumps=np.linalg.norm(np.diff(pos,axis=0),axis=1)
    return dict(
        top_speed_kmh=float(max(d['kph'])),
        slow_percent_51_62_under_3kmh=round(float(100*np.mean(block('kph',51,62)<3)),2),
        slowest_kmh_51_62=float(min(block('kph',51,62))),
        max_bank_deg_37_51=float(max(abs(block('bank',37,51)))),
        sample={str(t):dict(kmh=float(d['kph'][at(t)]),delta_metres=round(float(jumps[at(t)-1]),4),z_metres=round(float(d['z'][at(t)]*.01),3)) for t in [37,51,54.6,54.73,55.15,62,62.75,64.57,68,71,78,94,106,116]},
        largest_displacement_m_excluding_relaunch=round(float(max(np.delete(jumps,at(71)-1))),4))
def flight():
    old,new=tours()
    rep={'output':{},'chapters':{},'trajectory':{'v2':compare_measures(old),'v3':compare_measures(new)}}
    prior=root/'Preview/FilmV2'
    prev=json.loads((prior/'Verification.json').read_text())['output']
    assert all(sha(prior/n)==a['sha256'] for n,a in prev.items())
    rep['preserved_original_files']=list(prev)
    live=readcsv(rush/'LiveTour')
    path=np.loadtxt(base/'Source/Live.csv',delimiter=',')
    assert len(new)==len(live)==len(path)==6840
    assert np.array_equal(np.flatnonzero(path[:,0]>=10),[0,3180])
    assert np.all(path[:,10]==100) and np.max(path[:,0]%10)<=6 and 5 not in path[:,0]%10
    assert sha(base/'Source/Live.csv')==sha(lab/'Live.csv')
    assert sha(base/'Source/WeatherTrip.inl')==sha(lab/'Source/MinagiFPV/WeatherTrip.inl')
    keys='x y z pitch yaw bank'.split()
    errors={k:float(abs(live[k]-new[k]).max()) for k in keys+['kph','contacts','fall','weather','hour','radio','sport']}
    rep['tour_max_difference_cm_deg_or_flag']=errors
    rep['flight_max_delta_vs_v2']={k:float(abs(old[k]-new[k]).max()) for k in errors}
    assert max(rep['flight_max_delta_vs_v2'].values())<.001
    assert sha(base/'Source/Study.inl')==sha(lab/'Source/MinagiFPV/Study.inl')
    print('replay',errors,flush=True)
    assert max(errors.values())<.01
    rep['tour_frames']=len(live);rep['fov_degrees']=int(path[0,10]); rep['flight_duration_s']=[53,61]
    assert rep['trajectory']['v3']['largest_displacement_m_excluding_relaunch']<.32
    modes=set((new['weather']*10+new['hour']).astype(int).tolist())
    assert modes=={0,1,2,10,11,12,20,21,22}
    rep['weather']=sorted(modes)
    rep['distance_m']=round(float(raw('run')['path'][-1]+raw('home')['path'][-1]),3)
    rep['weather_passes']={}
    for n in ('open','run','runalt','home','homealt'):
        d=take(n);a=raw(n);b=program(n)
        assert len(a)==len(b) and np.isfinite(a.view(float)).all()
        assert np.max(abs(np.loadtxt(d/'input.csv',delimiter=',')-b))<.000001
        assert (d/'mixer.f32').stat().st_size==len(a)*6400
        count=int(np.sum(b[:,19]>.5))
        assert int(a['recorded'].sum())==count and np.all((a['recorded']>0)==(b[:,19]>.5))
        assert int(sp.check_output(['ffprobe','-v','error','-count_packets','-select_streams','v','-show_entries','stream=nb_read_packets','-of','csv=p=0',str(d/'source.mkv')]))==count
        if n.endswith('alt'):
            which=n[:-3];other=raw(which)[:len(a)];q=a['recorded']>0
            err=max(float(abs(a[k][q]-other[k][q]).max()) for k in keys)
            assert err<.005 and np.all((a['weather'][q]!=other['weather'][q])|(a['hour'][q]!=other['hour'][q]))
            rep['weather_passes'][which]=dict(frames=count,changes=len(shifts[which]),max_delta_cm_or_deg=err)
        if n=='run':
            first=int(np.flatnonzero(a['contacts'])[0]);t=18+first/60
            assert a[first]['material']==2 and 69<=t<69.5 and max(a['fall'])==2
            assert a['onroad'][0] and not a['onroad'][-1] and a['link'].max() and not a['link'][-1]
            assert set(a['move'])=={0,1,2,3} and np.count_nonzero(abs(a['bank'])>170)>27 and max(a['boost'])==1
            rep['first_strike_s']=t
        else:assert not max(a['contacts'])
        if n=='home':
            assert a['radio'].sum()==150 and np.ptp(a['stickPitch'])>1 and a[0]['amps']>0
            assert max(a['fireflies'])>0 and max(a['snowrain'])>0 and min(a[148:154]['kph'])>17
            rep['simulated_radio_frames']=int(a['radio'].sum());rep['first_radio_current_A']=float(a[0]['amps'])
    for i,n in enumerate(seq[3:],3):
        a=new[(cuts[i]-18)*60:(cuts[i+1]-18)*60]
        rep['chapters'][n]=dict(start_movie_s=int(cuts[i]),minutes_seconds=divmod(int(cuts[i]),60),top_kmh=float(max(a['kph'])),min_kmh=float(min(a['kph'])))
    print(rep['distance_m'],rep['weather_passes'],rep['trajectory']['v3']['max_bank_deg_37_51'])
    return rep
def inspect():
    rep=flight()
    if '--route' in sys.argv:return
    whole=base/'Minagi-FPV-V3.mp4';fly=base/'Minagi-Flight-V3.mp4';short=base/'Minagi-Breakdown.mp4'
    rep['cameras']=path_report()
    for p,dur,mode in [(whole,148,'full'),(fly,114,'flight'),(short,16,'study')]:
        j=json.loads(sp.check_output(['ffprobe','-v','error','-of','json','-show_streams','-show_chapters','-show_format',str(p)]))
        v,a=j['streams'][:2]
        assert v['codec_name']=='h264' and v['width']==1920 and v['height']==1080 and v['pix_fmt']=='yuv420p' and int(v['nb_frames'])==dur*60 and v['avg_frame_rate']=='60/1'
        assert v['color_space']==v['color_transfer']==v['color_primaries']=='bt709'
        assert a['codec_name']=='aac' and a['channels']==2 and a['sample_rate']=='48000'
        assert abs(float(a['duration'])-dur)<.023 and abs(float(v['duration'])-dur)<.0001
        assert ('DV8 Racing' if mode!='study' else 'Pencil'.lower()) in j['format']['tags']['comment']
        full=mode=='full'
        if mode!='study':
            s=j['streams'][2]
            assert s['codec_name']=='mov_text' and s['disposition']['default']==0
            assert [round(float(c['start_time']),3) for c in j['chapters']]==[int(t)-(0 if full else 18) for t in (cuts if full else cuts[3:-1])]
        else:
            assert [r['tags']['title'] for r in j['chapters']]==[f'{x} · {y}' for x,y in zip(cn,en)]
            starts=[float(c['start_time']) for c in j['chapters']]
            assert len(starts)==5 and np.max(np.abs(np.array(starts)-np.round(np.array(steps)*60)/60))<.002
        sp.run(['ffmpeg','-v','error','-xerror','-threads','6','-i',str(p),'-map','0:v','-map','0:a','-f','null','-'],check=True)
        t=np.array([float(x) for x in sp.check_output(['ffprobe','-loglevel','error','-select_streams','v:0','-show_entries','packet=pts_time','-of','csv=p=0',str(p)],text=True).splitlines()])
        assert len(t)==dur*60 and max(abs(np.sort(t)-np.arange(len(t))/60))<.000002
        stats=meters(p)
        print(p.name,dur,len(t),stats,flush=True);assert stats[2]<0
        rep['output'][p.name]=dict(duration_s=dur,frames=len(t),LUFS_LRA_dBTP=stats,bytes=p.stat().st_size,sha256=sha(p),chapters=len(j['chapters']))
        if mode!='study':rep['output'][p.name].update(check_review(p,full,j['chapters']))
    sp.run(['node',str(base/'Source/test_page.cjs')],check=True)
    rep['timeline_unit_test']='pass'
    rep['opening']=compare_open(base.parent/'FilmV2/Minagi-FPV-V2.mp4',whole)
    speed=[rep['opening'][n]['beam_pixels']['largest_step'] for n in ['V2','V3']]
    assert speed[1]<speed[0]*.45
    rep['print_frames']=check_art(whole,fly)
    rep['sync']=match_cuts(whole,fly,short)
    rep['panels']=json.loads((lab/'Art/Remap.json').read_text())
    assert rep['panels']['old_triangles']==rep['panels']['new_triangles']==9493073
    for f in (base/'Source/Assets/Studies').glob('*.uasset'):assert sha(f)==sha(lab/'Content/Studies'/f.name)
    for f in (base/'Source/Assets/Textures').glob('*.uasset'):assert sha(f)==sha(lab/'Content/Textures'/f.name)
    audited=json.loads((root/'Proof/Weather026Audit/Files.json').read_text())
    assert all(sha(root/n)==sig for n,sig in audited.items())
    rep['verified_game_files']=len(audited)
    (base/'Verification.json').write_text(json.dumps(rep,ensure_ascii=False,indent=2)+'\n')
    print('Verified 3 cuts, registered passes and official copy',len(audited),flush=True)

def cutframes(path,t,quantity,width=1920):
    flt=['-vf',f'scale={width}:-2:flags=bilinear,format=rgb24'] if width!=1920 else ['-vf','format=rgb24']
    data=sp.check_output(['ffmpeg','-loglevel','error','-nostdin','-threads','4','-ss',str(t),'-i',str(path),'-frames:v',str(quantity),'-filter_threads','2']+flt+['-f','rawvideo','-'])
    return np.frombuffer(data,'u1').reshape(quantity,width*9//16,width,3)
def check_art(full,flight):
    # Three fixed interior polygons at frame 1350, safely inside their rims.
    before=cutframes(base.parent/'FilmV2/Minagi-FPV-V2.mp4',22.5,1)[0]
    now=cutframes(full,22.5,1)[0]
    assert np.array_equal(now,cutframes(flight,4.5,1)[0])
    measures={}
    for name,x,y,w,h in [('Lake',457,254,125,185),('Award',946,286,100,91),('Garden',1098,332,85,57)]:
        def stats(img):
            region=img[y:y+h,x:x+w].astype('f')
            return dict(rgb=np.round(region.mean((0,1)).astype('d'),2).tolist(),colour_deviation=round(float(region.std((0,1)).mean()),3))
        a,b=stats(before),stats(now)
        assert a['rgb'][1]>a['rgb'][0] and b['rgb'][0]>b['rgb'][2]
        assert b['colour_deviation']>a['colour_deviation']+4
        measures[name]=dict(before=a,after=b)
    return measures

def hashes(path):
    m=sp.check_output(['ffmpeg','-v','error','-nostdin','-threads','4','-i',str(path),'-map','0:v:0','-filter_threads','2','-vf','scale=320:180:flags=area,format=gray','-f','framemd5','-'],text=True)
    return [q.split(',')[-1].strip() for q in m.splitlines() if q and q[0]!='#']
def match_cuts(whole,fly,short):
    h=hashes(whole);f=hashes(fly);s=hashes(short)
    assert len(h)==8880 and len(f)==6840 and len(s)==960
    assert h[1080:7680]==f[:6600] and h[-960:]==s
    repeated=[i for i in range(1,960) if s[i]==s[i-1]]
    assert all(n>=955 for n in repeated)
    return dict(full_vs_flight_before_credits=6600,full_vs_breakdown=960,consecutive_duplicate_frames_breakdown=repeated,checked_resolution='320 x 180 luma')
if __name__=='__main__':inspect()

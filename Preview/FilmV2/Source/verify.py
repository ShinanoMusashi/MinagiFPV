from score import *
from finish import meters,instructions
import json,sys,hashlib,re
def readcsv(d):return np.genfromtxt(d/'flight.csv',names=True,delimiter=',')
def check_review(video,full,chap):
    page=(base/'index.html').read_text()
    for name in re.findall(r'(?:href|src|poster)="(.*?)"',page):
        assert name=='Verification.json' or (base/name).is_file(),name
    tracks,tips,ab,swaps=[json.loads(line.split('=',1)[1][:-1]) for line in (base/'Route.js').read_text().splitlines()]
    assert len(ab)==7 and len(swaps)==9 and sum(z["length"] for z in ab)==duration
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
from compare import parts,duration,out,tours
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
    rep={'output':{},'chapters':{},'trajectory':{'v1':compare_measures(old),'v2':compare_measures(new)}}
    prior=root/'Preview/Film'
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
    print('replay',errors,flush=True)
    assert max(errors.values())<.01
    rep['tour_frames']=len(live);rep['fov_degrees']=int(path[0,10]); rep['flight_duration_s']=[53,61]
    assert rep['trajectory']['v2']['largest_displacement_m_excluding_relaunch']<.32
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
    print(rep['distance_m'],rep['weather_passes'],rep['trajectory']['v2']['max_bank_deg_37_51'])
    return rep
def inspect():
    rep=flight()
    if '--route' in sys.argv:return
    for p,dur,mode in [(base/'Minagi-FPV-V2.mp4',132,'full'),(base/'Minagi-Flight-V2.mp4',114,'flight'),(out,duration,'pair')]:
        j=json.loads(sp.check_output(['ffprobe','-v','error','-of','json','-show_streams','-show_chapters','-show_format',str(p)]))
        v,a=j['streams'][:2]
        assert v['codec_name']=='h264' and v['width']==1920 and v['height']==1080 and v['pix_fmt']=='yuv420p' and int(v['nb_frames'])==dur*60 and v['avg_frame_rate']=='60/1'
        assert v['color_space']==v['color_transfer']==v['color_primaries']=='bt709'
        assert a['codec_name']=='aac' and a['channels']==2 and a['sample_rate']=='48000'
        assert abs(float(a['duration'])-dur)<.023 and abs(float(v['duration'])-dur)<.0001
        assert 'DV8 Racing' in j['format']['tags']['comment']
        full=mode=='full'
        if mode!='pair':
            s=j['streams'][2]
            assert s['codec_name']=='mov_text' and s['disposition']['default']==0
            assert [round(float(c['start_time']),3) for c in j['chapters']]==[int(t)-(0 if full else 18) for t in cuts[(0 if full else 3):-1]]
        else:
            assert [r['tags']['title'] for r in j['chapters']]==[r[2] for r in parts]
            assert [round(float(c['start_time']),3) for c in j['chapters']]==list(np.cumsum([0]+[b-a for a,b,*_ in parts[:-1]]))
        sp.run(['ffmpeg','-v','error','-xerror','-threads','6','-i',str(p),'-map','0:v','-map','0:a','-f','null','-'],check=True)
        t=np.array([float(x) for x in sp.check_output(['ffprobe','-loglevel','error','-select_streams','v:0','-show_entries','packet=pts_time','-of','csv=p=0',str(p)],text=True).splitlines()])
        assert len(t)==dur*60 and max(abs(np.sort(t)-np.arange(len(t))/60))<.000002
        stats=meters(p)
        print(p.name,dur,len(t),stats,flush=True);assert stats[2]<0
        rep['output'][p.name]=dict(duration_s=dur,frames=len(t),LUFS_LRA_dBTP=stats,bytes=p.stat().st_size,sha256=sha(p),chapters=len(j['chapters']))
        if mode!='pair':rep['output'][p.name].update(check_review(p,full,j['chapters']))
    sp.run(['node',str(base/'Source/test_page.cjs')],check=True)
    rep['timeline_unit_test']='pass'
    import sync_check
    samples=sync_check.verify()
    assert all(s['left_best_frame_delta']==s['right_best_frame_delta']==0 and s['full_vs_flight_mae_8bit']==0 and max(s['left_mae_8bit'],s['right_mae_8bit'])<3 for s in samples)
    rep['side_by_side_decoder_checks']=samples
    audited=json.loads((root/'Proof/Weather026Audit/Files.json').read_text())
    assert all(sha(root/n)==sig for n,sig in audited.items())
    rep['verified_game_files']=len(audited)
    (base/'Verification.json').write_text(json.dumps(rep,ensure_ascii=False,indent=2)+'\n')
    for n in re.findall(r'(?:href|src|poster)="(.*?)"',(base/'index.html').read_text()):
        assert (base/n).is_file(),n
    for doc in (base/'README.md',base/'Review.md',base/'Source/README.md'):
        for target in re.findall(r'\]\(([^)]+)\)',doc.read_text()):
            if not target.startswith(('http://','https://')):
                assert (doc.parent/target).is_file(),target
    print('verified',rep['distance_m'],rep['verified_game_files'])
if __name__=='__main__':inspect()

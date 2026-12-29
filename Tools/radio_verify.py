"""Decode the UE receiver flight, check dynamics and create a chaptered local recording."""
from pathlib import Path
import array,csv,hashlib,json,math,statistics,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
CHAPTERS=[(0,'八通道测试',22),(60,'校准四轴',366),(572,'核对方向',610),(646,'通道映射',692),(749,'角速率曲线',788),(824,'三枚拨杆',850),
          (882,'机体和风场',975),(1032,'中位定高',1205),(1500,'Acro 滚转',1650),(1908,'横风和收油',2060),(2304,'复飞与失联',2430)]
def check(v,why):
    if not v: raise ValueError(why)
def probe(folder):
    flight=folder/'flight.csv'
    with flight.open() as f:
        data=[{k:float(v) for k,v in row.items()} for row in csv.DictReader(f)]
    check(len(data)==2520 and all(x['frame']==i and all(map(math.isfinite,x.values())) for i,x in enumerate(data)),'invalid frame data')
    def col(k,a=0,b=2520): return [row[k] for row in data[a:b]]
    check(set(col('stage',60,648))==set(range(6)),'wizard')
    check(data[615]['stage']==5 and all(col('paused',0,1032)) and not any(col('armed',0,1032)),'setup freezes flight')
    check(all(col('armed',1100,1499)) and not any(col('sports',1100,1499)),'angle')
    check(set(col('subpage',824,882))=={3},'switch screen')
    check(not any(col('sports',1908,2304)) and .49<data[1096]['throttle']<.52,'normal mid and switches')
    check(min(col('pitch',1100,1260))<-18 and abs(data[1498]['pitch'])<1 and abs(data[1498]['bank'])<1,'pitch release')
    check(data[1498]['y']<40 and abs(data[1498]['vx'])>.3,'residual speed')
    check(all(col('armed',1558,1907)) and all(col('sports',1558,1907)),'acro')
    low=min(col('up',1620,1690))
    check(low<-.91 and data[1750]['up']>.86 and abs(data[1750]['pitch'])>14,'acro retention')
    check(max(col('r0',1620,1665))>9000 and max(abs(x['r0']-x['r1']) for x in data[1620:1665])>500,'motor differential')
    check(all(col('armed',1970,2215)) and max(col('windx',1980,2120))<-1 and data[2160]['x']<-8,'wind drift')
    water=next((i for i,r in enumerate(data) if r['phase']==3),None)
    check(water and 2215<water<2304 and data[water-1]['vz']<-7 and data[water]['amps']==0,'cut, gravity and splash')
    check(data[2380]['armed'] and not data[2380]['phase'],'restart')
    check(not any(col('source',2390)) and not any(col('active',2390)) and all(col('paused',2390)) and
          all(len(set(col(k,2390)))==1 for k in ('x','y','z')),'loss must hold')
    check(max(col('contacts',0,2200))==0,'early clipping')
    result=dict(source='scripted 8-channel RC input, no physical receiver',frames=len(data),rate_hz=60,
                seconds=len(data)/60,inverted_up=low,roll_speed_dps=round(max(
                    ((b['bank']-a['bank']+180)%360-180)*60 for a,b in zip(data[1620:1680],data[1621:1681])),1),
                pitch_after_release=data[1750]['pitch'],crosswind_drift_m=round(data[2160]['x']-data[1908]['x'],3),
                splash=water,sink_before_splash_mps=data[water-1]['vz'],lost=2390,
                flight_sha256=hashlib.sha256(flight.read_bytes()).hexdigest())
    if (folder/'mixer.f32').exists():
        a=array.array('f',(folder/'mixer.f32').read_bytes())
        if sys.byteorder=='big':a.byteswap()
        check(len(a)==2520*1600 and all(map(math.isfinite,a)),'PCM')
        peak=max(map(abs,a))
        check(.01<peak<.95,'peak')
        check(max(map(abs,a[1140*1600:1900*1600]))>.01,'no flight audio')
        result['peak_dBFS']=round(20*math.log10(peak),2)
    if (folder/'timing.csv').exists():
        from summary import metrics
        with (folder/'timing.csv').open() as f: t=list(csv.DictReader(f))
        check(len(t)==2520 and all(i==int(r['frame']) and float(r['ms'])>0 for i,r in enumerate(t)),'wall data')
        for name,a,b in [('all',0,2520),('flight',1032,2390)]:
            result[name]=metrics([float(r['ms']) for r in t[a:b]],[float(r['gpu_ms']) for r in t[a:b]])
            result[name]['stalls']=[int(r['frame']) for r in t[a:b] if float(r['ms'])>33.4]
    return result
def inspect(movie):
    m=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_chapters','-show_format','-of','json',str(movie)]))
    v,=[s for s in m['streams'] if s['codec_type']=='video']
    a,=[s for s in m['streams'] if s['codec_type']=='audio']
    check((v['width'],v['height'],v['r_frame_rate'],int(v['nb_frames']))==(1440,810,'60/1',2520),'video')
    check(a['channels']==2 and int(a['sample_rate'])==48000 and abs(float(a['duration'])-42)<.021,'audio duration')
    check(all(x in str(m['format']['tags']) for x in ['DV8 Racing','ISAKA Yoji','Gravity Sound']),'credits')
    check(len(m['chapters'])==len(CHAPTERS) and all(abs(float(w['start_time'])*60-s[0])<.1 for w,s in zip(m['chapters'],CHAPTERS)),'chapters')
    subprocess.run(['ffmpeg','-nostdin','-v','error','-xerror','-i',str(movie),'-map','0:v:0','-map','0:a:0','-f','null','-'],check=True)
    return dict(video=v['codec_name'],chapters=len(CHAPTERS),audio=a['codec_name'],movie_sha256=hashlib.sha256(movie.read_bytes()).hexdigest())
def encode(p):
    metadata=[';FFMETADATA1']
    for (a,title,_),b in zip(CHAPTERS,[s[0] for s in CHAPTERS[1:]]+[2520]):
        metadata+=['[CHAPTER]','TIMEBASE=1/60','START='+str(a),'END='+str(b),'title='+title]
    (p/'chapters.txt').write_text('\n'.join(metadata)+'\n')
    credits='\n'.join((ROOT/'Content'/'Flight'/f).read_text() for f in ['RotorCredits.txt','FieldCredits.txt'])
    subprocess.run(['ffmpeg','-n','-nostdin','-v','warning','-framerate','60','-i',str(p/'%04d.png'),'-f','f32le','-ar','48000','-ac','2','-i',str(p/'mixer.f32'),
        '-f','ffmetadata','-i',str(p/'chapters.txt'),'-map','0:v:0','-map','1:a:0','-map_chapters','2',
        '-vf','scale=iw:ih:out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p','-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709',
        '-c:v','libx264','-preset','fast','-crf','16','-g','60','-bf','3','-threads','6','-af','afade=t=in:st=0:d=0.07,afade=t=out:st=41.3:d=0.7',
        '-c:a','aac','-b:a','224k','-ar','48000','-metadata','title=水凪站   /   02.5  ·  Mode 2  八通道信号回放','-metadata','comment='+credits,
        '-movflags','+faststart',str(p.with_suffix('.mp4'))],check=True)
if __name__=='__main__':
    folder=Path(sys.argv[1]);r=probe(folder)
    if '--encode' in sys.argv:encode(folder)
    if '--encode' in sys.argv or '--movie' in sys.argv:r.update(inspect(folder.with_suffix('.mp4')))
    print(json.dumps(r,indent=2))
    (folder/'verification.json').write_text(json.dumps(r,indent=2)+'\n')


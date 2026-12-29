"""Verify in-engine output and produce the H.264 review without changing UE frames."""
import csv, json, math, re, shutil, statistics, struct, subprocess, sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
tag,mode=sys.argv[1:]
assert re.fullmatch('[A-Za-z0-9_]+',tag)
folder=root/'Proof'/tag
log=folder.with_suffix('.log').read_text(errors='replace')
assert re.search(r'MINAGI SHADERS \d+ parent materials',log)
assert 'MINAGI WEATHER probes ready=9' in log
assert 'MINAGI WEATHER fitted powder' in log and 'MINAGI WEATHER stereo rain 991200' in log
assert not re.search('Failed to compile Material|LogMaterial: Error:|WEATHER QA FAIL|Fatal error:|Assertion failed:|ensure condition failed|LogTemp: Error:|missing or malformed station',log,re.I)
def check_png(p):
    with p.open('rb')as inp:head=inp.read(24)
    assert head.startswith(b'\x89PNG\r\n\x1a\n') and p.stat().st_size>4096,p
    return struct.unpack('>II',head[16:24])
shots=sorted(folder.glob('*.png'))
if mode=='views':
    expected={f'{s}{w}{t}'for s in ('Lake','Station','Door','Garden')for w in range(3)for t in range(3)}
    expected.update('Start Solar NightFPV Lamp SnowLamp PoolClose Glass DryLens Ripple Gate Ice Roof Bough Fireflies Stars'.split())
    assert expected<={p.stem for p in shots},expected-{p.stem for p in shots}
    assert len(set(check_png(p) for p in shots))==1
    assert int(re.search('WEATHER VIEWS END (\\d+)',log)[1])==len(shots)
    print(len(shots),'in-game screenshots checked',check_png(shots[0]))
elif mode=='check':
    assert 'WEATHER CHECK END' in log
    n=int(re.search('WEATHER CHECK END checks=(\\d+) failed=0',log)[1])
    assert len(re.findall('WEATHER QA OK',log))==n and n>=69
    assert {'Ground','Menu','AnglePad','AcroPad','UnderRoof'}<={p.stem for p in shots}
    print(n,'station / flight / menu checks passed')
else:
    with (folder/'route.csv').open() as f:rows=list(csv.DictReader(f))
    assert len(rows)==3186
    assert all(int(t['frame'])==i for i,t in enumerate(rows))
    assert {(i['weather'],i['time'])for i in rows}=={(str(a),str(b))for a in range(3)for b in range(3)}
    assert all(math.isfinite(float(t[k])) for t in rows for k in ('x','y','z','pitch','yaw','ms'))
    assert int(rows[0]['aground'])==1 and float(rows[0]['z'])<167 and float(rows[180]['z'])>250
    passes=list(dict.fromkeys(t['pass'] for t in rows))
    assert len(passes)==14
    if mode=='bench':
        def summary(group):
            wall=sorted(float(i['ms'])for i in group)
            gpu=sorted(float(i['gpu_ms'])for i in group)
            def pct(data,p):
                return round(data[math.ceil(p*len(data))-1],3)
            return dict(n=len(group),fps=round(1000/statistics.mean(wall),2),
                median_ms=pct(wall,.5),p95_ms=pct(wall,.95),p99_ms=pct(wall,.99),max_ms=wall[-1],
                gpu_med_ms=pct(gpu,.5),gpu95_ms=pct(gpu,.95),over25=sum(d>25 for d in wall),over33=sum(d>33.33 for d in wall))
        data={'all':summary(rows)}
        for j,name in enumerate(('sun','rain','snow')):data[name]=summary([i for i in rows if i['weather']==str(j)])
        for name in passes:data[name]=summary([i for i in rows if i['pass']==name])
        data['liveMixer']='MINAGI AUDIO creating' in log
        gpu=re.search(r'GPU: ([^\r\n]+)',log)
        percentage=re.search(r'\[\[r.ScreenPercentage:(\d+)\]\]',log)
        data['device']=gpu[1].strip() if gpu else 'Mac'
        data['scale']=int(percentage[1]) if percentage else None
        if (folder/'switches.csv').is_file():
            with (folder/'switches.csv').open() as f:sw=list(csv.DictReader(f))
            assert 'WEATHER SWITCH finished=1 frames=396' in log and len(sw)==396
            order=('10','20','21','01','11','12','22','02','00')
            for i,row in enumerate(sw):
                assert (int(row['change']), int(row['after']))==(i//44,1+i%44)
                # Injected UE key events enter the input queue and are consumed
                # in the next player tick. Keep this first frame in the timing.
                prior=order[i//44-1]
                accepted={prior,order[i//44]} if i%44==0 else {order[i//44]}
                assert row['weather']+row['time'] in accepted,(i,row)
                assert int(row['spot'])==3 and not int(row['contacts'])
                assert i==0 or float(row['airtime_msec'])>float(sw[i-1]['airtime_msec'])
            data['switches']=summary(sw)
            data['switch_peaks_ms']={preset:summary(sw[i*44:i*44+44])['max_ms'] for i,preset in enumerate(order)}
            print('9 changes during flight',data['switches'])
        (folder/'summary.json').write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n')
        for name in ['all','sun','rain','snow']:print(name,data[name])
        print('Mixer',data['liveMixer'])
    elif mode=='contact':
        assert len(shots)==len(passes)*3
        print(len(shots),'stills across 14 shots')
    elif mode=='movie':
        n=len(rows)//2
        assert len(shots)==n and [p.stem for p in shots]==[f'W{i:05d}' for i in range(n)]
        assert len(set(check_png(p) for p in shots))==1
        audio=folder/'mixer.f32'
        assert audio.stat().st_size==n*1600*2*4
        movie=folder/'Weather.mp4'
        print('Encoding',n,check_png(shots[0]),'with stereo PCM')
        assert not movie.exists()
        meta=folder/'chapters.txt'
        names=['站台起飞','迎面日光','站台积水','镜头雨滴','水面雨纹','雪落车站','鸟居雪沿','落日与倒影','暮雨','暮雪','月下湖面','雨夜站台','林下萤火','石灯与雪']
        with meta.open('w')as m:
            print(';FFMETADATA1',file=m)
            print('title=水凪站 · 天气与时间',file=m)
            for passkey,title in zip(passes,names):
                ids=[int(i['frame'])for i in rows if i['pass']==passkey]
                print('[CHAPTER]','TIMEBASE=1/60',f'START={ids[0]}',f'END={ids[-1]+1}',f'title={title}',sep='\n',file=m)
        subprocess.run(['ffmpeg','-nostdin','-v','warning','-framerate','30','-i',str(folder/'W%05d.png'),
            '-f','f32le','-ar','48000','-ac','2','-i',str(audio),'-i',str(meta),'-map','0:v','-map','1:a','-map_metadata','2','-map_chapters','2',
            '-c:v','libx264','-pix_fmt','yuv420p','-preset','medium','-crf','16','-threads','6','-g','60',
            '-vf','scale=iw:ih:out_color_matrix=bt709','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
            '-c:a','aac','-b:a','192k','-af',f'volume=7.3dB,afade=in:st=0:d=0.24,afade=out:st={n/30-.42}:d=0.42','-movflags','+faststart',str(movie)],check=True)
        r=json.loads(subprocess.check_output(['ffprobe','-loglevel','error','-show_chapters','-show_format','-show_streams','-of','json',str(movie)]))
        assert int(r['streams'][0]['nb_frames'])==n
        assert len(r['chapters'])==14 and int(r['streams'][1]['channels'])==2
        assert r['streams'][0]['codec_name']=='h264' and r['streams'][1]['codec_name']=='aac'
        assert int(r['streams'][1]['sample_rate'])==48000
        report=subprocess.run(['ffmpeg','-nostdin','-hide_banner','-i',str(movie),'-vn','-af','ebur128=peak=true','-f','null','-'],stderr=subprocess.PIPE,text=True,check=True).stderr.split('Summary:')[-1]
        lufs=float(re.search(r'I:\s+(-?[0-9.]+) LUFS',report)[1])
        peak=float(re.search(r'Peak:\s+(-?[0-9.]+) dBFS',report)[1])
        assert -30<lufs<-19 and peak<-.8, (lufs,peak)
        print('Audio',lufs,'LUFS / true peak',peak,'dBFS')
        assert abs(float(r['format']['duration'])-n/30)<.05
        print(movie,'verified at',n/30,'seconds',movie.stat().st_size,'bytes')
    else:raise ValueError(mode)


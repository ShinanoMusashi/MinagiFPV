"""Verify Minagi air takes and produce an offline, file:-safe telemetry chart.
No third-party Python packages. See DOWNWASH.md for the capture commands.
"""
import argparse,array,csv,hashlib,json,math,struct,subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WEB = ROOT/'Preview'/'Rotor'
def load(take,n):
    with (take/'flight.csv').open() as stream:
        seq=[{k:float(v) for k,v in r.items()} for r in csv.DictReader(stream)]
    assert len(seq)==n and all(r['frame']==i and r['hit']==0 and all(map(math.isfinite,r.values())) for i,r in enumerate(seq))
    raw=take/'mixer.f32'
    assert raw.stat().st_size==n*2*800*4
    samples=array.array('f')
    with raw.open('rb') as f:samples.fromfile(f,n*1600)
    assert all(math.isfinite(x) and abs(x)<.98 for x in samples)
    rms=[math.sqrt(sum(x*x for x in samples[i*1600:(i+1)*1600])/1600.) for i in range(n)]
    assert min(rms[2:])>.002
    def lohi(key):return [min(r[key] for r in seq),max(r[key] for r in seq)]
    report=dict(frames=n,seconds=n/60,samples_per_channel=n*800,rpm=lohi('rpm'),power_W=lohi('watt'),
                speed_kmh=lohi('kph'),vertical_ms=lohi('up'),contacts=0,
                peak_db=round(20*math.log10(max(map(abs,samples))),2),
                mix_sha256=hashlib.sha256(raw.read_bytes()).hexdigest())
    return seq,report
def throttle(folder):
    s,r=load(folder,840)
    assert s[300]['rpm'] < s[60]['rpm'] < s[180]['rpm'] < s[600]['rpm']
    assert s[180]['up']>3 and s[300]['up']<-2.9 and s[600]['kph']>68
    assert s[785]['kph']<.1 and abs(s[785]['rpm']-s[61]['rpm'])<40
    # Export 20 Hz sensor readings for the native HTML audio timeline.
    ps=[[round(row['rpm']),round(row['watt']),round(row['up'],1),round(row['kph'],1)] for row in s[::3]+s[-1:]]
    (WEB/'readings.js').write_text('window.minagiReadings='+json.dumps(ps,separators=(',',':'))+';\n')
    return r
def holds(folder):
    records,r=load(folder,480)
    for start,key in ((0,'flex'),(240,'slope')):
        seg=records[start:start+240]
        assert len({(s['x'],s['y'],s['z'],s['pitch'],s['yaw']) for s in seg})==1
        assert max(s[key] for s in seg[:43])==0
        assert all(int(s['wash'])==int(43<=i<165) for i,s in enumerate(seg))
        crest=max(s[key] for s in seg[60:165])
        assert crest>(.25 if key=='flex' else .01) and seg[-1][key]<.26*crest
        assert seg[166][key]>.0001
        r[key]=[crest,seg[166][key],seg[-1][key]]
    assert max(s['slope'] for s in records[:240])==0
    assert max(s['flex'] for s in records[240:])==0
    assert records[235]['moving']==0
    return r
def route(folder):
    s,r=load(folder,1860)
    assert max(x['flex'] for x in s[320:485])>.37
    assert max(x['slope'] for x in s[805:1050])>.03
    assert max(x['slope'] for x in s[1420:1590])<.01
    assert min(x['z'] for x in s)>=22.99
    assert max(x['y'] for x in s)>4400 and s[-1]['y']<2900
    return r
def media(file,n):
    result=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_format','-of','json',str(file)]))
    stream=result['streams']
    assert 'DV8 Racing' in result['format']['tags']['comment']
    track=next(x for x in stream if x['codec_type']=='audio')
    assert int(track['sample_rate'])==48000 and int(track['channels'])==2
    assert abs(float(track['duration'])-n/60)<.03
    if file.suffix=='.mp4':
        video=next(x for x in stream if x['codec_type']=='video')
        assert (video['width'],video['height'],video['r_frame_rate'],int(video['nb_frames']))==(1440,810,'60/1',n)
        assert video['codec_name']=='h264' and track['codec_name']=='aac'
        assert abs(float(video['duration'])-float(track['duration']))<=.022
    subprocess.run(['ffmpeg','-nostdin','-xerror','-v','error','-i',str(file),'-f','null','-'],check=True)
    return hashlib.sha256(file.read_bytes()).hexdigest()
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('base',type=Path,help='Path to Proof folder containing UE exports')
    p.add_argument('sound')
    p.add_argument('fixed')
    p.add_argument('flight',nargs='?')
    a=p.parse_args()
    data={'throttle':throttle(a.base/a.sound),'close':holds(a.base/a.fixed)}
    for name,key,n in [('Throttle.mp3','throttle',840),('Wake.mp4','close',480)]:
        data[key]['file_sha256']=media(WEB/name,n)
    if a.flight:
        data['flight']=route(a.base/a.flight)
        data['flight']['file_sha256']=media(WEB/'Flight.mp4',1860)
        (WEB/'audit.json').write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n')
    print(json.dumps(data,ensure_ascii=False,indent=2))

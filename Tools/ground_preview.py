"""Collect real engine stills and movies from Proof and validate local links.

Run stages explicitly. They do not replace source captures or older releases.
Example: python3 -B Tools/ground_preview.py --stills FinalClear FinalRadio
"""
from pathlib import Path
import argparse, re, hashlib, json, shutil, struct, subprocess
from summary import report, read, metrics
root=Path(__file__).resolve().parents[1]
out=root/'Preview/Ground'; proofs=root/'Proof';data=out/'Data'
for name in ('Base','Old','New','Thumbs','Data'):(out/name).mkdir(exist_ok=True,parents=True)
N=[int(k) for k in re.findall(r"^ \[(3\d\d),",(out/'pass.js').read_text(),re.M)]
assert len(N)==11 and N[:2]==[301,302] and len(set(N))==len(N)

def still(path):
    with path.open('rb')as src:
        png=src.read(24)
    assert png[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',png[16:])==(1440,810),path
    return path

def copy(a,b):
    if b.is_file() and b.read_bytes()==a.read_bytes():return
    tmp=b.with_suffix(b.suffix+'.tmp')
    shutil.copyfile(a,tmp)
    tmp.replace(b)

def thumb(n,path):
    subprocess.run(['magick',str(path),'-resize','360x203>','-strip','-quality','90',str(out/'Thumbs'/(n+'.jpg'))],check=True)

def course(src):
    path=(data/(src+'.txt')).read_text()
    keys=re.findall(r'MINAGI TRAIL (\d{4}) (.*? heading [\d.-]+ hits \d+)',path)
    assert [int(f) for f,_ in keys]==list(range(0,1861,60)),src
    assert all(pose.endswith('hits 0') for _,pose in keys),src
    return keys

def check_passes():
    # Samples are taken once a second. The filter can add a few hundredths
    # of a degree of optical vibration, independent of position and heading.
    a,b,old=map(course,('Pass','Radio','FirstPass'))
    assert a==b,'clean and radio tapes are on different routes'
    assert a==course('Original'),'original UE 02 tape has different checkpoints'
    assert a[:23]==old[:23] and old[-1]!=a[-1],'unexpected first-cut route'
    print('Clean / FPV matched at',len(a),'position and heading samples')
    ev=json.loads((data/'Review/frames.json').read_text())
    assert ev['sha256']==json.loads((data/'FirstPass.audit.json').read_text())['digest']
    assert all((data/'Review'/p).is_file() for p in ev['frames'])
    samples=[f for seq in ev['frames'].values() for f in seq]
    assert (len(ev['frames']),len(samples),len(set(samples)))==(20,102,98)

def images(clear,hud):
    for key in N:
        b='B%d'%key
        r='R%d'%key
        for take,filename in (('BeforePlate','Old/'+b),('BeforeRadio','Old/'+r),('PavingCycles','Base/'+b),
                              (clear,'New/'+b),(hud,r)):
            path=still(proofs/take/(b+'.png'))
            copy(path,out/(filename+'.png'))
        thumb(b,out/('New/'+b+'.png'))
        thumb(r,out/(r+'.png'))
    subprocess.run(['magick','montage',*[str(out/p/('B%d.png'%key))for key in N[:2]for p in ('Old','New')],
                    '-tile','2x2','-geometry','884x+2+2','-background','#101614','-quality','94',str(out/'BeforeAfter.jpg')],check=True)
    subprocess.run(['magick','montage',*[str(out/p/('R%d.png'%key))for key in N[:2]for p in ('Old','')],
                    '-tile','2x2','-geometry','960x+2+2','-background','#101614','-quality','96',str(out/'BeforeAfterHUD.jpg')],check=True)
    print('Frames published',len(N)*5)

def reels(clear,hud):
    for src,title,poster,frame in ((clear,'Pass','Clear',397),(hud,'Radio','Pilot',1311),
                                  ('PaveRush01','FirstPass','Initial',591)):
        info=json.loads((proofs/(src+'.audit.json')).read_text())
        movie=proofs/(src+'.mp4')
        assert info['digest']==hashlib.sha256(movie.read_bytes()).hexdigest()
        assert info['frames']==1860 and info['seconds']==31.
        assert 'TRAIL 1860' in (proofs/(src+'.txt')).read_text()
        assert not re.search(r'hits [1-9]',(proofs/(src+'.txt')).read_text())
        target=out/(title+'.mp4')
        copy(movie,target)
        copy(proofs/(src+'.txt'),data/(title+'.txt'))
        info['filename']=target.name
        (data/(title+'.audit.json')).write_text(json.dumps(info,indent=2)+'\n')
        still_name=out/(poster+'.png')
        # Poster from the actual stream so it can be regenerated after frame cleanup.
        subprocess.run(['ffmpeg','-v','error','-nostdin','-y','-i',str(target),
                        '-vf','select=eq(n\\,%d)'%frame,'-frames:v','1',str(still_name)],check=True)
        thumb(poster,still(still_name))
        print('Video',title,info['digest'][:14],info['frames'])
    # The sixth review point is after the paths diverge. Use the locked B322
    # camera for that one instead of comparing mismatched silhouettes.
    cuts=out/'Details'
    cuts.mkdir(exist_ok=True)
    frames=[24,413,591,843,1356]
    expr='+'.join(r'eq(n\,%d)'%f for f in frames)
    for src in ('FirstPass','Pass'):
        subprocess.run(['ffmpeg','-v','error','-nostdin','-xerror','-y','-i',str(out/(src+'.mp4')),
                        '-vf','select='+expr,'-fps_mode','passthrough','-frames:v',str(len(frames)),
                        '-start_number','1',str(cuts/(src+'%d.png'))],check=True)
        for idx in range(1,len(frames)+1):still(cuts/(src+str(idx)+'.png'))
    (cuts/'frames.json').write_text(json.dumps({'source_fps':60,'index_to_frame':dict(enumerate(frames,1)),
        '6':'Old/B322.png and New/B322.png, fixed camera'},indent=2)+'\n')

def wipe(original,comparison):
    for tag,title in ((original,'Original'),(comparison,'Wipe')):
        info=json.loads((proofs/(tag+'.audit.json')).read_text())
        movie=proofs/(tag+'.mp4')
        assert info['digest']==hashlib.sha256(movie.read_bytes()).hexdigest()
        assert info['frames']==1860 and info['seconds']==31.
        copy(movie,out/(title+'.mp4'))
        info['filename']=title+'.mp4'
        (data/(title+'.audit.json')).write_text(json.dumps(info,indent=2)+'\n')
    copy(proofs/(original+'.txt'),data/'Original.txt')
    poster=out/'Divide.png'
    subprocess.run(['ffmpeg','-v','error','-nostdin','-y','-i',str(out/'Wipe.mp4'),
                    '-vf',r'select=eq(n\,42)','-frames:v','1',str(poster)],check=True)
    thumb('Divide',still(poster))
    print('Wipe and original published')

def seconds(rows):
    """Align by the flight controller's 60 simulation steps, not by wall time."""
    result=[]
    for row in rows[:2]:
        takes=[read(proofs/(name+'.csv')) for name in row['runs']]
        assert all(len(w)==len(g)==1860 for w,g in takes)
        track=[]
        for start in range(0,1860,60):
            chunk=metrics(*([t[channel][i] for t in takes for i in range(start,start+60)]
                            for channel in (0,1)))
            highest,frame=max((w[i],i) for w,_ in takes for i in range(start,start+60))
            assert round(highest,2)==chunk['max']
            track.append({**{key:chunk[key] for key in ('avg','p95','max','n')},'peak_frame':frame})
        assert sum(m['n'] for m in track)==row['n']
        assert max(m['max'] for m in track)==row['max']
        result.append(track)
    return result

def benchmarks(labels, simultaneous=None, paced=None):
    assert len(labels)==6
    runs=[]
    itineraries={}
    seen=set()
    table=[(i,l,0,2,runs) for i,l in enumerate(labels)]
    dual,target=[],[]
    table.extend((i,l,0,1,dual) for i,l in enumerate(simultaneous or []))
    table.extend((i,l,60,1,target) for i,l in enumerate(paced or []))
    for idx,label,limit,min_runs,dest in table:
        names=label.split('+')
        assert len(names)>=min_runs
        route=('Pave','Line','Grove')[idx//2]
        version='Before' if idx%2==0 else 'Finish'
        assert all(n.startswith(route+version) for n in names)
        m=report(names);dest.append(m)
        for n in names:
            assert n not in seen,n
            seen.add(n)
            text=(proofs/(n+'Bench.log')).read_text(errors='replace')
            assert 'MINAGI PROFILE %s frames 1860'%n in text
            assert 'MINAGI SETTING r.ScreenPercentage 90' in text
            assert re.search(r'MINAGI SETTING t.MaxFPS %d(?:\.0+)?\s'%limit,text),n
            assert 'MINAGI SETTING r.VSync 0' in text
            assert 'MINAGI SETTING r.Shadow.MaxCSMResolution 2048' in text
            assert not re.search(r'MINAGI ROUTE .+ contacts [1-9]',text)
            path=re.findall(r'MINAGI ROUTE (.+? contacts 0)',text)
            assert len(path)==4,n
            assert itineraries.setdefault(route,path)==path,n
            assert 'Failed to compile Material' not in text
            assert 'LogTemp: Error:' not in text
            lines=[q.split('MINAGI ',1)[1] for q in text.splitlines() if re.search(r'MINAGI (WORLD|ROUTE|PROFILE|SETTING) ',q)]
            (data/(n+'.txt')).write_text('\n'.join(lines)+'\n')
            copy(proofs/(n+'.csv'),data/(n+'.csv'))
        print(label, m['avg'],m['p95'],m['p99'],m['max'],m['over'])
    for filename,table in [('simultaneous',dual),('paced',target)]:
        if table:(data/(filename+'.json')).write_text(json.dumps(table,indent=2)+'\n')
    assert all(a['n']==b['n'] for a,b in zip(runs[::2],runs[1::2]))
    track=seconds(runs)
    (out/'numbers.js').write_text('window.samples = '+json.dumps(runs,indent=2)+';\n'
                                  'window.groundTiming = '+json.dumps(track)+';\n'
                                  'window.pacedSamples = '+json.dumps(target)+';\n')
    (data/'ground_timing.json').write_text(json.dumps(track,indent=2)+'\n')
    (data/'timing.json').write_text(json.dumps(runs,indent=2)+'\n')

def verify():
    for key in N:
        for p in ('Base/B','New/B','Old/B','Old/R','R'):still(out/(p+str(key)+'.png'))
        for prefix in ('B','R'):assert (out/'Thumbs'/(prefix+str(key)+'.jpg')).is_file()
    for name,poster in (('Pass','Clear'),('Radio','Pilot'),('FirstPass','Initial'),('Wipe','Divide'),('Original',None)):
        f=out/(name+'.mp4')
        j=json.loads((data/(name+'.audit.json')).read_text())
        assert j['digest']==hashlib.sha256(f.read_bytes()).hexdigest()
        assert j['seconds']==31 and j['rate']=='60/1' and j['frames']==1860
        if not poster:continue
        assert (out/'Thumbs'/(poster+'.jpg')).is_file()
        still(out/(poster+'.png'))
    for i in range(1,6):
        for take in ('FirstPass','Pass'):still(out/'Details'/(take+str(i)+'.png'))
    check_passes()
    split=json.loads((data/'wipe_check.json').read_text())['samples']
    assert len(split)==20 and split[0]['frame']==0 and split[-1]['frame']==1859
    assert all(max(z['left_mae'],z['right_mae'])<2.5 for z in split)
    r=json.loads((data/'timing.json').read_text())
    assert len(r)==6
    assert seconds(r)==json.loads((data/'ground_timing.json').read_text())
    extra=[]
    for name in ['simultaneous','paced']:
        path=data/(name+'.json')
        if path.exists():extra.extend(json.loads(path.read_text()))
    for row in r+extra:
        assert row==report(row['runs'].keys())
        for key in row['runs']:
            assert (data/(key+'.csv')).read_bytes()==(proofs/(key+'.csv')).read_bytes()
    for test,limit in [('continuity',0),('continuity60',60)]:
        results=json.loads((data/(test+'.json')).read_text())
        name=results['name']
        w,g=read(data/(name+'.csv'))
        assert results['summary']==metrics(w,g) and results['limit']==limit
        assert len(w)==9300 and results['checkpoints']==20
        assert (data/(name+'.csv')).read_bytes()==(proofs/(name+'.csv')).read_bytes()
        assert (data/(name+'.txt')).read_text().count('contacts 0')==20
    events=json.loads((data/'frame_events.json').read_text())
    for profile in ('continuous','single','concurrent','paced'):
        for entry in events[profile]:
            w,g=read(data/(entry['tag']+'.csv'))
            assert [i for i,v in enumerate(w) if v>=100]==[p['frame'] for p in entry['events']]
    assert 'QA checks=12 failed=0' in (data/'verification.txt').read_text()
    for ref in re.findall(r'(?:href|src)="([^"#]+)"',(out/'index.html').read_text()):
        if not ref.startswith('https://'):assert (out/ref).is_file(),ref
    print('Verified %d camera sets, five streams including matched wipe, %d timing summaries, two 5-lap checks and 12 game checks' % (len(N),len(r+extra)))

if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--stills',nargs=2)
    ap.add_argument('--films',nargs=2)
    ap.add_argument('--wipe',nargs=2)
    ap.add_argument('--metrics',nargs=6)
    ap.add_argument('--simultaneous',nargs=2,help='Separate pair of ground profiles while another game was running')
    ap.add_argument('--paced',nargs=6,help='Three additional pairs with t.MaxFPS 60')
    ap.add_argument('--verify',action='store_true')
    args=ap.parse_args()
    if args.stills:images(*args.stills)
    if args.films:reels(*args.films)
    if args.wipe:wipe(*args.wipe)
    if args.metrics:benchmarks(args.metrics,args.simultaneous,args.paced)
    if args.verify:verify()

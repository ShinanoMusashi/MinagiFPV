"""Check an isolated pause against repeated passes at the same simulation step.
Usage after publishing timing data:
  MINAGI_LAPS=5 bash Tools/profile.sh LineLong
  python3 -B Tools/repeat_check.py LineLong
"""
import json, re, sys
from ground_preview import out, data, proofs, copy
from summary import read, metrics

def continuity(tag,limit=0):
    assert limit in (0,60)
    assert re.fullmatch(r'Line[A-Za-z0-9_]+',tag)
    r=json.loads((data/'timing.json').read_text())[3]
    first=next(iter(r['runs']))
    costs,_=read(data/(first+'.csv'))
    peak=max(range(len(costs)),key=costs.__getitem__)
    assert len(costs)==1860
    txt=(proofs/(tag+'Bench.log')).read_text(errors='replace')
    w,g=read(proofs/(tag+'.csv'))
    L=len(w)//1860
    assert L>1 and ('MINAGI PROFILE %s frames %d '%(tag,len(w))) in txt
    assert 'Failed to compile Material' not in txt and 'LogTemp: Error:' not in txt
    assert re.search(r'MINAGI SETTING t.MaxFPS %d(?:\.0+)?\s'%limit,txt)
    assert 'MINAGI SETTING r.VSync 0' in txt
    assert 'MINAGI SETTING r.ScreenPercentage 90' in txt
    checks=re.findall(r'MINAGI ROUTE (.+? contacts \d+)',txt)
    reference=re.findall(r'ROUTE (.+? contacts \d+)',(data/(first+'.txt')).read_text())
    assert len(reference)==4 and all(line.endswith('contacts 0') for line in reference)
    assert checks==reference*L
    lines=[s.split('MINAGI ',1)[1] for s in txt.splitlines()
           if re.search(r'MINAGI (WORLD|ROUTE|PROFILE|SETTING) ',s)]
    (data/(tag+'.txt')).write_text('\n'.join(lines)+'\n')
    copy(proofs/(tag+'.csv'),data/(tag+'.csv'))
    result=dict(source=first,peak_index=peak,range_each_side=30,checkpoints=len(checks),limit=limit,
                name=tag,summary=metrics(w,g),windows=[],laps=[])
    def window(label,wall,gpu):
        near=wall[max(0,peak-30):peak+31]
        result['windows'].append(dict(label=label,ms=wall[peak],gpu_ms=gpu[peak],window_max=max(near)))
    for name in r['runs']:
        window(name,*read(data/(name+'.csv')))
    for i in range(L):
        block=slice(i*1860,(i+1)*1860)
        result['laps'].append(metrics(w[block],g[block]))
        window(tag+'-'+str(i+1),w[block],g[block])
    target='continuity60.json' if limit else 'continuity.json'
    (data/target).write_text(json.dumps(result,indent=2)+'\n')
    print('Checkpoints matched',len(checks),result['summary'])
    for item in result['windows']: print(item)

if __name__=='__main__':
    continuity(sys.argv[1],int(sys.argv[2]) if len(sys.argv)>2 else 0)

"""Compare long game-frame durations with nearby times from each take.
The GPU timer may be delayed, so do not assign a cause from a single row.
"""
from pathlib import Path
import json, statistics
from summary import read
root=Path(__file__).resolve().parents[1]/'Preview/Ground/Data'

def inspect(tag):
    w,g=read(root/(tag+'.csv'))
    fps60=1000/60
    def around(i,j):
        z=w[i:j]
        if not z:return None
        return dict(n=len(z),median=round(statistics.median(z),3),
                    near_60hz=sum(abs(d-fps60)<.65 for d in z),
                    gpu_median=round(statistics.median(g[i:j]),3))
    peaks=[]
    for i,v in enumerate(w):
        if v < 100.:continue
        peaks.append(dict(frame=i,position=i%1860,ms=v,gpu_ms=g[i],
                          before=around(max(0,i-60),i),after=around(i+1,i+61)))
    return dict(tag=tag,frames=len(w),ms_over_33_4=sum(t>33.4 for t in w),
                max_ms=max(w),near_60hz=sum(abs(t-fps60)<.65 for t in w),events=peaks)

def main():
    tracks=json.loads((root/'timing.json').read_text())
    single=[inspect(t) for row in tracks for t in row['runs']]
    concurrent=[inspect(t) for row in json.loads((root/'simultaneous.json').read_text()) for t in row['runs']]
    long=[inspect(json.loads(p.read_text())['name']) for p in [root/'continuity.json',root/'continuity60.json'] if p.exists()]
    limited=[inspect(t) for row in json.loads((root/'paced.json').read_text()) for t in row['runs']] if (root/'paced.json').exists() else []
    for r in single+concurrent+long+limited:
        for p in r['events']:
            print(r['tag'],p['frame'],p['ms'],p['gpu_ms'],p['before'],p['after'])
    result=dict(single=single,concurrent=concurrent,continuous=long,paced=limited,
                notes='Events >= 100 ms. Medians in ms for up to 60 frames either side. near_60hz counts intervals within 0.65 ms of 1000/60. GPU samples can be delayed.')
    (root/'frame_events.json').write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()

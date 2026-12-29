"""Report all measured frames. No truncation of large times and no averaging of fps values."""
import argparse,csv,json,math,statistics,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(p):
    with open(p) as f: rows=list(csv.DictReader(f))
    assert len(rows)>0 and len(rows)%1860==0 and all(int(r['frame'])==i for i,r in enumerate(rows)),p
    wall=[float(r['ms']) for r in rows]
    gpu=[float(r.get('gpu_ms',0)) for r in rows]
    assert all(0<t<6e4 and math.isfinite(t) for t in wall),p
    return wall,gpu
def pct(s,q):
    x=(len(s)-1)*q
    a=math.floor(x)
    return round(s[a]+(s[a+1]-s[a])*(x-a),2)
def metrics(wall,gpu):
    s=sorted(wall)
    return dict(n=len(s),avg=round(1000/statistics.mean(s),1),p50=pct(s,.5),p95=pct(s,.95),p99=pct(s,.99),max=round(s[-1],2),
                over=sum(t>33.4 for t in s),slow=sum(t>50 for t in s),long=sum(t>100 for t in s),
                g50=pct(sorted(gpu),.5),g95=pct(sorted(gpu),.95))
def report(names):
    times=[];dev=[];runs={}
    for name in names:
        w,g=read(ROOT/'Proof'/(name+'.csv'))
        times.extend(w);dev.extend(g);runs[name]=metrics(w,g)
    return {**metrics(times,dev),'runs':runs}
def show(d,n):
    print('%-19s%5.1f fps   %5.2f/%5.2f/%5.2f  slow %3d   max %7.2f ms   GPU %5.2f/%5.2f '%(n,d['avg'],d['p50'],d['p95'],d['p99'],d['over'],d['max'],d['g50'],d['g95']))
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('tags',nargs='+',help='Profile tags. Join tags with + to pool multiple runs.')
    ap.add_argument('--publish',action='store_true')
    args=ap.parse_args();data=[]
    for tag in args.tags:
        d=report(tag.split('+'))
        for n,r in d['runs'].items():show(r,n)
        if len(d['runs'])>1:show(d,'total')
        data.append(d)
    if args.publish:
        assert len(data)==4
        import shutil
        out=ROOT/'Preview'/'Data'
        out.mkdir(parents=True,exist_ok=True)
        for r in data:
            for tag in r['runs']:
                shutil.copyfile(ROOT/'Proof'/(tag+'.csv'),out/(tag+'.csv'))
        (ROOT/'Preview'/'numbers.js').write_text('window.samples = '+json.dumps(data,ensure_ascii=False,indent=2)+';\n')


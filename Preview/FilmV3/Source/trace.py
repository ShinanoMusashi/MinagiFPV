"""Export physical pilot telemetry and the separate dolly path at 15 Hz."""
from score import *
from finish import instructions
from assembly import cn,steps,sweeps,SPAN
import json
def trace():
    info=[]
    for i,n in enumerate(seq+['making']):
        if n=='making':
            a=raw('finish')
            ids=list(range(SPAN*60))
        else:
            a=raw(source(n));ids=imagesec(n)
        data=[]
        for j in ids[::4]:
            s=a[j]
            data.append([round(float(x),2) for x in [s['x']*.01,s['y']*.01,s['z']*.01,s['yaw'],s['pitch'],s['bank'],s['kph'],s['weather']*10+s['hour'],s['fall'],s['sport'],s['radio']]])
        info.append(dict(id=n,name=chapters[i] if n!='making' else '场景分解 · 从线稿到水凪駅',start=int(cuts[i]),length=len(ids)//60,data=data))
    def js(v):return json.dumps(v,separators=(',',':'),ensure_ascii=False,allow_nan=False)
    swaps=[]
    for group,initial in [('run',0),('home',11)]:
        for a,b,condition in shifts[group]:
            swaps.append([a,b,initial,condition]);initial=condition
    stops=[round(t*60)/60 for t in steps]+[SPAN]
    stages=[dict(id=str(i+1),name=x,start=132+stops[i],length=stops[i+1]-stops[i],at=stops[i]) for i,x in enumerate(cn)]
    arrays={'track':info,'hints':instructions(),'stages':stages,'lightChanges':swaps,'sweeps':sweeps}
    (base/'Route.js').write_text(''.join(f'const {key}={js(v)};\n' for key,v in arrays.items()))
if __name__=='__main__':trace()

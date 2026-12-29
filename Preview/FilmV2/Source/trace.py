"""Export recorded UE telemetry, downsampled at 15 Hz for the local scrubber."""
from score import *
from finish import instructions
from compare import parts
import json
def trace():
    info=[]
    for i,n in enumerate(seq):
        a=raw(source(n))
        ids=imagesec(n)
        data=[]
        for j in ids[::4]:
            s=a[j]
            data.append([round(float(x),2) for x in [s['x']*.01,s['y']*.01,s['z']*.01,s['yaw'],s['pitch'],s['bank'],s['kph'],s['weather']*10+s['hour'],s['fall'],s['sport'],s['radio']]])
        info.append(dict(id=n,name=chapters[i],start=int(cuts[i]),length=length[n],data=data))
    def js(v):return json.dumps(v,separators=(',',':'),ensure_ascii=False,allow_nan=False)
    ab=[];offset=0
    for u,v,title,note,_ in parts:
        ab.append(dict(start=u,at=offset,length=v-u,name=title,question=note))
        offset+=v-u
    swaps=[]
    for group,initial in [('run',0),('home',11)]:
        for a,b,condition in shifts[group]:
            swaps.append([a,b,initial,condition]);initial=condition
    arrays={'track':info,'hints':instructions(),'pairs':ab,'lightChanges':swaps}
    (base/'Route.js').write_text(''.join(f'const {key}={js(v)};\n' for key,v in arrays.items()))
if __name__=='__main__':trace()

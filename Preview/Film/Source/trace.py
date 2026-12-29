"""Export recorded UE telemetry, downsampled at 15 Hz for the local scrubber."""
from score import *
from finish import instructions
import json
def trace():
    info=[]
    for i,n in enumerate(seq):
        a=np.genfromtxt(take(n)/'flight.csv',delimiter=',',names=True)
        ids=imagesec(n)
        data=[]
        for j in ids[::4]:
            s=a[j]
            data.append([round(float(x),2) for x in [s['x']*.01,s['y']*.01,s['z']*.01,s['yaw'],s['pitch'],s['bank'],s['kph'],s['weather']*10+s['hour'],s['fall'],s['sport'],s['radio']]])
        info.append(dict(id=n,name=chapters[i],start=int(cuts[i]),length=length[n],data=data))
    def js(v):return json.dumps(v,separators=(',',':'),ensure_ascii=False,allow_nan=False)
    (base/'Route.js').write_text('const track='+js(info)+';\nconst hints='+js(instructions())+';\n')
if __name__=='__main__':trace()

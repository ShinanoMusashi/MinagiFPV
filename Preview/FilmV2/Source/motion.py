from pathlib import Path
import numpy as np,sys
lab=Path(__file__).resolve().parents[3]/'Proof/FlightCut2'
def show(n,start,end,step):
 d=lab/'Proof'/n;data=np.genfromtxt(d/'flight.csv',delimiter=',',names=True)
 a=np.loadtxt(d/'input.csv',delimiter=',')
 pos=np.stack([data[k] for k in 'xyz'],axis=1)*.01
 speed=data['kph']
 st=dict(open=0,run=18,probe=71,home=71,rail=6,title=0)[n.split('_')[-1].removesuffix('alt')]
 ticks=np.arange(len(a))/60+st
 er=np.linalg.norm(pos-a[:,5:8]*.01,axis=1)
 print(n,'metres',round(data['path'][-1],1),'kmh',round(max(speed),1),'contacts',[(round(ticks[i],3),int(data['material'][i]),list(pos[i].round(2))) for i in np.flatnonzero(np.diff(data['contacts'],prepend=0))[:5]],'fall',np.unique(data['fall']),'min agl',min(data['agl']))
 print('time      x     y     z    v    yaw  pit  roll   amps   err  agl')
 for i,t in enumerate(ticks):
    if start<=t<=end and (i-round((start-st)*60))%max(1,round(step*60))==0:
      print('%5.2f %5.1f %5.1f %5.2f %5.1f %5.0f %4.0f %5.0f %5.1f %5.2f %5.2f'%(t,*pos[i],speed[i],data['yaw'][i],data['pitch'][i],data['bank'][i],data['amps'][i],er[i],data['agl'][i]/100))
if __name__=='__main__':show(sys.argv[1],*map(float,sys.argv[2:]))

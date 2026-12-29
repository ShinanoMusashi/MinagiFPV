from PIL import Image,ImageDraw
from pathlib import Path
import numpy as np,sys,math
root=Path(__file__).resolve().parents[3]/'Proof/FlightCut2'
for n in sys.argv[1:]:
 d=root/'Proof'/n
 if (d/'flight.csv').exists():
  a=np.genfromtxt(d/'flight.csv',delimiter=',',names=True)
  print(n,'distance',a['path'][-1], 'flight',sum(a['radio']), 'contact at', list(np.flatnonzero(np.diff(a['contacts']))[:5]),'fall',list(np.flatnonzero(a['fall'])[:2]), 'agl',min(a['agl']), 'bank',max(abs(a['bank'])))
 files=sorted(d.glob('f*.png'))
 if not files:continue
 stride=math.ceil(len(files)/45)
 files=files[::stride]
 w=256;h=144
 out=Image.new('RGB',(w*4,(h+15)*math.ceil(len(files)/4)));draw=ImageDraw.Draw(out)
 for i,f in enumerate(files):
  x=i%4*w;y=i//4*(h+15)
  out.paste(Image.open(f).resize((w,h)),(x,y));draw.text((x,y+h),'%.2f'%(int(f.stem[1:])/60))
 out.save(root/(n+'.jpg'),quality=88)

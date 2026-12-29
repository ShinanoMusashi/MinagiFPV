"""Audit encoded pictures. No inference about interactive performance from playback."""
from pathlib import Path
import sys,json,subprocess,hashlib
import numpy as np
movie=Path(sys.argv[1])
data=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0',
    '-show_streams','-show_entries','frame=best_effort_timestamp_time','-of','json',str(movie)]))
s=data['streams'][0]; ts=np.array([float(x['best_effort_timestamp_time']) for x in data['frames']])
assert s['width']==1440 and s['height']==810 and s['r_frame_rate']=='60/1'
assert ts.size==1860 and np.max(abs(ts-np.arange(len(ts))/60.))<.00001
cmd=['ffmpeg','-nostdin','-xerror','-v','error','-i',str(movie),'-an','-vf','scale=320:180:flags=area,format=gray',
    '-fps_mode','passthrough','-c:v','rawvideo','-f','rawvideo','pipe:1']
pix=np.frombuffer(subprocess.check_output(cmd),np.uint8).reshape(1860,180,320)
luma=pix.mean((1,2))
assert luma.min()>4 and luma.max()<251
err=np.abs(np.diff(pix.astype('i2'),axis=0)).mean((1,2))
jump=np.abs(np.diff(luma))
top=np.argsort(jump)[-5:][::-1]+1
print(json.dumps(dict(filename=movie.name,digest=hashlib.sha256(movie.read_bytes()).hexdigest(),frames=int(ts.size),
 seconds=round(float(ts[-1]+1/60.),4),size=[s['width'],s['height']],rate=s['r_frame_rate'],
 darkest=round(luma.min(),3),brightest=round(luma.max(),3),identical_luma_thumbnails=int(np.sum(err==0.)),
 peak_luma_steps=[dict(frame=int(i),sec=round(i/60.,3),luma_jump=round(jump[i-1],4)) for i in top]),indent=2))


"""Extract a review set from the actual encoded 60 Hz rush, no re-rendering.
A sheet is four seconds in reading order, with two samples per second. Exact
indices for the extra details are in the manifest, independent of GOP spacing.
"""
from pathlib import Path
from subprocess import check_output,run
import hashlib,json,sys
movie=Path(sys.argv[1]).resolve(strict=True)
dest=Path(sys.argv[2]);dest.mkdir(exist_ok=False,parents=True)
video=json.loads(check_output(['ffprobe','-v','error','-select_streams','v:0',
    '-show_entries','stream=nb_frames,width,height,duration,r_frame_rate','-of','json',str(movie)]))['streams'][0]
assert video['nb_frames']=='1860' and video['r_frame_rate']=='60/1'
manifest=dict(movie=movie.name,sha256=hashlib.sha256(movie.read_bytes()).hexdigest(),stream=video,frames={})
def screen(n,width):
    return check_output(['ffmpeg','-nostdin','-v','error','-ss',f'{n/60:.8f}','-i',str(movie),
      '-frames:v','1','-vf',f'scale={width}:-2:flags=lanczos','-f','image2pipe','-vcodec','ppm','pipe:1'])
def jpg(out,framesList,w,cols):
    samples=[screen(i,w) for i in framesList]
    cmd=['magick','montage','ppm:-','-tile',str(cols)+'x','-geometry','+1+1','-background','#111716'] if cols>1 else ['magick','ppm:-']
    run(cmd+['-sampling-factor','4:4:4','-quality','94',str(dest/out)],input=b''.join(samples),check=True)
    manifest["frames"][out]=framesList
for i in range(8):
    jpg(f'reel_{i*4:02d}.jpg',list(range(i*240,min(1860,i*240+240),30)),544,2)
for i in (24,215,413,591,843,965,1368,1800):
    jpg(f'full_{i:04d}.jpg',[i],1440,1)
for i in (328,795,1032,1308):
    jpg(f'burst_{i:04d}.jpg',list(range(i,i+48,6)),432,2)
assert len(list(dest.glob('*.jpg')))==20
(dest/'frames.json').write_text(json.dumps(manifest,indent=2)+'\n')
print('Reviewed media',manifest['sha256'],sum(map(len,manifest['frames'].values())),'samples')


"""Rebuild the local player data and thumbnails from a completed UE take."""
import csv
import json
import shutil
import subprocess
import sys
from pathlib import Path
from stunt_verify import verify_run, verify_movie

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'Preview'/'Sport'

def export(tag):
    assert tag.isascii() and all(x.isalnum() or x=='_' for x in tag)
    src=ROOT/'Proof'/tag
    movie=src.with_suffix('.mp4')
    checks=verify_run(src)
    checks.update(verify_movie(movie))
    thumbs=OUT/'Shots'
    thumbs.mkdir(parents=True,exist_ok=True)
    with (src/'flight.csv').open() as file:
        rows=[{k:float(v) for k,v in r.items()} for r in csv.DictReader(file)]
    samples=[[round(r['speed'],1),round(r['z']*.01,2),round(r['bank'],1),round(r['amp'],1),
              int(r['phase']),round(r['hit_kmh'],1),int(r['mode']),int(r['paused'])] for r in rows]
    chapters=[
        (0,'模式切换',103),(162,'湖上滚转',207),(333,'倒飞过鸟居',394),
        (536,'后空翻与回正',690),(762,'贴水拔升',820),(1020,'撞击老樟树',1086),
        (1260,'撞击电线杆',1307),(1500,'落水',1634),(1674,'复飞穿门',1777)]
    def extract(frame,dest,width):
        subprocess.run(['ffmpeg','-nostdin','-loglevel','error','-y','-ss',str(frame/60),'-i',str(movie),
            '-frames:v','1','-vf','scale='+str(width)+':-2:flags=lanczos','-q:v','2','-update','1',str(dest)],check=True)
        assert dest.is_file() and dest.stat().st_size>1024
    extract(0,OUT/'Lake.jpg',1440)
    for i,(_,_,f) in enumerate(chapters):
        extract(f,thumbs/(str(i)+'.jpg'),256)
    hits=[dict(name=name,f=h['frame'],until=until) for name,h,until in
          zip(('撞树','撞杆','落水'),checks['impacts'],(1260,1500,1674))]
    export_data=dict(samples=samples,segments=[dict(from_=n,label=name) for n,name,_ in chapters],hits=hits)
    for segment in export_data['segments']:
        segment['from']=segment.pop('from_')
    (OUT/'samples.js').write_text('window.minagi='+json.dumps(export_data,ensure_ascii=False,separators=(',',':'))+';\n')
    (OUT/'verification.json').write_text(json.dumps(checks,ensure_ascii=False,indent=2)+'\n')
    shutil.copyfile(movie,OUT/'Flight.mp4')
    shutil.copyfile(src/'flight.csv',OUT/'flight.csv')
    for filename in ['RotorCredits.txt','FieldCredits.txt']:
        shutil.copyfile(ROOT/'Content'/'Flight'/filename,OUT/filename)
    print(OUT/'index.html')

if __name__=='__main__':
    export(sys.argv[1])


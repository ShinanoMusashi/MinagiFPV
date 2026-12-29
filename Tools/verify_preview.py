"""Check a published local preview and its raw timings without loading Unreal."""
import json
from pathlib import Path
import re
import struct
import subprocess
from summary import ROOT, metrics, read

preview = ROOT / 'Preview'
data = preview / 'Data'
js = (preview / 'viewer.js').read_text()
shots = re.findall(r"^ \[(\d+),'", js, re.MULTILINE)
hud = re.findall(r"^ \['(\d\d-[A-Za-z]+)',", js, re.MULTILINE)
assert len(set(shots)) == len(shots) == 26
assert len(set(hud)) == len(hud) == 11

def png(path, expected):
    with path.open('rb') as src:
        head = src.read(24)
    assert head[:8] == b'\x89PNG\r\n\x1a\n' and struct.unpack('>II', head[16:])[0:2] in expected, path

def thumb(name):
    p = preview / 'Thumbs' / (name + '.jpg')
    with p.open('rb') as src:
        assert src.read(2) == b'\xff\xd8' and p.stat().st_size > 512, p

for idx in shots:
    n = 'B' + idx.zfill(3)
    thumb(n)
    png(preview / 'Base' / (n+'.png'), [(1440,900),(1728,1080)])
    for folder in ('New','Old'):
        png(preview / folder / (n+'.png'), [(1440,900)])
for n in hud:
    thumb(n)
    for folder in (preview, preview/'Old'):
        png(folder / (n+'.png'), [(1440,810)])
png(preview / 'Grove.png', [(1440,810)])
png(preview / 'Passage.png', [(1440,810)])
for n in ('Grove','First','Minagi','Passage'):
    thumb(n)

for name, fps, frames in [('UnderLeaves',60,1860),('Compare',30,390),('Minagi',30,390),('Old/Minagi',30,390)]:
    info = subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_streams','-of','json',str(preview / (name+'.mp4'))])
    v = json.loads(info)['streams'][0]
    assert (v['width'],v['height'],v['r_frame_rate'],int(v['nb_frames'])) == (1440,810,str(fps)+'/1',frames),name
    if fps == 30:
        # The three aligned videos must also seek reliably while paused.
        marks = subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0',
            '-show_entries','packet=flags','-of','csv=p=0',str(preview / (name+'.mp4'))], text=True).splitlines()
        keys = [i for i, flag in enumerate(marks) if 'K' in flag] + [frames]
        assert keys[0] == 0 and len(marks) == frames and not v['has_b_frames'],name
        assert max(j-i for i,j in zip(keys,keys[1:])) <= 15, name
    print(name, v['duration'], 's',v['codec_name'])

published = json.loads((preview/'numbers.js').read_text().split('=',1)[1].strip().rstrip(';'))
assert len(published)==4
for group in published:
    wall, gpu = [], []
    for tag, record in group['runs'].items():
        w,g = read(data / (tag+'.csv'))
        assert record == metrics(w,g), tag
        wall.extend(w)
        gpu.extend(g)
    assert group == {**metrics(wall,gpu),'runs':group['runs']}
if (data/'Canopy4.csv').is_file():
    wall, gpu = read(data / 'Canopy4.csv')
    assert len(wall) == 4 * 1860
    waypoints = re.findall(r'MINAGI ROUTE .*', (data / 'Canopy4.txt').read_text())
    assert len(waypoints) == 16 and waypoints == waypoints[:4] * 4
    assert all('contacts 0' in item for item in waypoints)
    print('Four continuous laps', metrics(wall, gpu))
assert 'MINAGI QA checks=12 failed=0' in (data/'verification.txt').read_text()
for file, mark in [('take.txt','FILM 390'),('GroveFilm.txt','TRAIL 1860')]:
    s=(data/file).read_text()
    assert mark in s and not re.search(r'hits [1-9]',s)
print(len(shots),'matched triples,',len(hud),'flight pairs,',sum(g['n'] for g in published),'frame times, 12 QA checks verified')

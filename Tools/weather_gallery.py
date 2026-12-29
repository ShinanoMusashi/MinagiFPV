"""Prepare baked-in UE frames for the offline review, without web requests or regrading."""
from pathlib import Path
import sys, re, shutil, subprocess, concurrent.futures, json
from itertools import product
base=Path(__file__).resolve().parents[1]
root=base/'Preview'/'Weather'
def run(*args):subprocess.run([str(x) for x in args],check=True)
def copy(a,b):
    if a.resolve()!=b.resolve():
        shutil.copyfile(a,b)
def photo(src):
    dest=root/'Frames'/(src.stem+'.jpg')
    # Unchanged framing, full resolution. Strip only metadata and UE's unused alpha.
    run('magick',src,'-alpha','off','-sampling-factor','4:4:4','-strip','-quality','94',dest)
    if re.match('(?:Lake|Door|Station|Garden)[0-2]{2}$',src.stem):
        run('magick',src,'-alpha','off','-resize','384x216!','-strip','-quality','89',root/'Thumb'/(src.stem+'.jpg'))
def update(tag,kind):
    assert re.fullmatch(r'[a-zA-Z0-9_]+',tag)
    folder=base/'Proof'/tag
    if kind=='views':
        images=list(folder.glob('*.png'))
        items=[f'{station}{weather}{tod}' for station,weather,tod in product(('Lake','Door','Station','Garden'),range(3),range(3))]
        assert set(items)<={p.stem for p in images}
        with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
            list(pool.map(photo,images))
        def grid(stems,target,tile='3x3',size='512x288'):
            run('magick','montage',*[folder/(name+'.png') for name in stems],
                '-alpha','off','-background','#0d191c','-tile',tile,'-geometry',size+'+2+2',
                '-quality','94','-strip',root/(target+'.jpg'))
        for idx,place in enumerate(('Nine','Door','Station','Garden')):
            grid(items[idx*9:(idx+1)*9],place)
        grid(['Glint','PoolClose','Ice','Lake01','Fireflies','SnowLamp'],'Highlights','3x2','544x306')
        print(len(images),'frames, 36 thumbnails and five contact sheets')
    elif kind=='check':
        for n in ['Ground','Menu','MenuRain','AnglePad','AcroPad','UnderRoof','LaunchRain']:
            copy(folder/(n+'.png'),root/'Frames'/(n+'.png'))
        print('7 game interface stills')
    elif kind=='movie':
        copy(folder/'Weather.mp4',root/'Weather.mp4')
        data=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_chapters','-of','json',str(root/'Weather.mp4')]))
        chapters=[[float(c['start_time']),c['tags']['title']] for c in data['chapters']]
        assert len(chapters)==14
        (root/'chapters.js').write_text('window.chapters='+json.dumps(chapters,ensure_ascii=False)+'\n')
        print('H.264 + AAC and chapter markers')
    elif kind=='bench':
        data=json.loads((folder/'summary.json').read_text())
        copy(folder/'summary.json',root/'timing.json')
        (root/'timing.js').write_text('window.weatherTiming='+json.dumps(data,ensure_ascii=False)+'\n')
    else:raise ValueError(kind)
if __name__=='__main__':
    (root/'Frames').mkdir(parents=True,exist_ok=True)
    (root/'Thumb').mkdir(parents=True,exist_ok=True)
    copy(base/'Content'/'Flight'/'WeatherCredits.txt',root/'Credits.txt')
    update(*sys.argv[1:])

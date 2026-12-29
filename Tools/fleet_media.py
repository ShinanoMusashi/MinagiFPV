"""Chaptered 60 Hz previews. No interpolation, fades or edits to images."""
from array import array
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
from fleet_verify import require, verify

FPS, BLOCK = 60, 800
HERE = Path(__file__).resolve().parents[1]
LAYOUT = {
    "Water": [(22,442,"鸟居边轻触水面"), (472,892,"近岸浅滩"), (922,1282,"尾随固定翼入水")],
    "Fleet": [(1344,1680,"高翼教练机"), (1704,2040,"短距机 · 三档襟翼"),
              (2064,2400,"电动滑翔 · 收桨与扰流"), (2424,2760,"后推三角翼")],
}
KEYS = ('z','cz','depth','speed','air','roll','pitch','rpm','throttle','device','fold','load','phase','grounded')


def run(cmd):
    return subprocess.run(cmd, check=True, stdout=subprocess.PIPE).stdout


def movie(name, sections, rows, root, out, audio, credits):
    filename = f'Minagi-{name}-028.mp4'
    chapters, meta, track = [], [';FFMETADATA1'], []
    master = array('f')
    dst = out/filename
    require(not dst.exists(), f'Already exists: {dst}')
    with tempfile.TemporaryDirectory(dir=root) as folder:
        scratch = Path(folder)
        for first, end, label in sections:
            take = rows[first:end]
            require(len({r['shot'] for r in take}) == 1, 'cut inside a take')
            start = len(track)
            chapters.append(dict(name=label, start=start, frames=end-first, first=first))
            meta.extend(['[CHAPTER]', 'TIMEBASE=1/60', f'START={start}', f'END={start+len(take)}', f'title={label}'])
            for source, r in enumerate(take,first):
                (scratch/f'{len(track):04d}.png').symlink_to(root/f'Frame{source:04d}.png')
                track.append([round(r[k],4) for k in KEYS])
            chunk = audio[first*BLOCK*2:end*BLOCK*2]
            # Only the very ends of each audio chapter, to avoid a click.
            ramp = 1920
            for i in range(ramp):
                for channel in (0,1):
                    point = i*2+channel
                    chunk[point] *= i/ramp
                    chunk[-1-point] *= i/ramp
            master.extend(chunk)
        (scratch/'chapters.ffmeta').write_text('\n'.join(meta)+'\n')
        (scratch/'stereo.f32').write_bytes(master.tobytes())
        stamps = ','.join('%.8f'%(c['start']/FPS) for c in chapters)
        run(['ffmpeg','-hide_banner','-nostdin','-loglevel','error','-n','-framerate','60','-i',scratch/'%04d.png',
             '-f','f32le','-ar','48000','-ac','2','-i',scratch/'stereo.f32',
             '-f','ffmetadata','-i',scratch/'chapters.ffmeta','-map','0:v:0','-map','1:a:0',
             '-map_metadata','2','-map_chapters','2','-metadata',f'comment={credits}',
             '-metadata',f'title=Minagi FPV 02.8 · {name}',
             '-c:v','libx264','-crf','16','-preset','fast','-pix_fmt','yuv420p','-force_key_frames',stamps,
             '-vf','scale=out_color_matrix=bt709','-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709',
             '-c:a','aac','-b:a','192k','-movflags','+faststart',dst])
    probe = json.loads(run(['ffprobe','-v','error','-show_streams','-show_format','-show_chapters','-of','json',dst]))
    v, a = probe['streams'][:2]
    require(v['codec_name']=='h264' and v['avg_frame_rate']=='60/1' and int(v['nb_frames'])==len(track),'video clock')
    require(a['codec_name']=='aac' and a['channels']==2 and int(a['sample_rate'])==48000 and
            abs(float(a['duration'])-len(track)/FPS)<1./FPS,'audio clock')
    require(len(probe['chapters'])==len(chapters) and 'Gravity Sound' in probe['format']['tags']['comment'],'metadata')
    for c, target in zip(probe['chapters'],chapters):
        require(abs(float(c['start_time'])-target['start']/FPS)<.002,'chapter sync')
    run(['ffmpeg','-v','error','-xerror','-nostdin','-i',dst,'-f','null','-'])
    print(f'{dst.name}  {len(track)/FPS:.2f}s, {v["width"]}x{v["height"]} / 60, stereo, {len(chapters)} chapters')
    return dict(src=filename,chapters=chapters,track=track)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('take',type=Path)
    ap.add_argument('output',type=Path)
    args = ap.parse_args()
    root, out = args.take.resolve(), args.output.resolve()
    records = verify(root,capture=True)
    out.mkdir(parents=True,exist_ok=True)
    audio = array('f')
    audio.frombytes((root/'mixer.f32').read_bytes())
    src = HERE/'Content'/'Flight'
    credits = ('UE 5.9 engine capture with simulated RC sticks. Splash and bubbles by OpenAI Sound, '
               'processed and mixed by Minagi. This preview contains no music.\n\n' +
               (src/'RotorCredits.txt').read_text() + '\n' +
               (src/'FieldCredits.txt').read_text().split('"雨後')[0])
    data = {n:movie(n,s,records,root,out,audio,credits) for n,s in LAYOUT.items()}
    data['keys'] = KEYS
    (out/'Telemetry.js').write_text('window.MINAGI='+json.dumps(data,ensure_ascii=False,separators=(',',':'))+';\n')
    # Keep the inspection page usable offline in a new take directory.
    reference = HERE/'Preview'/'Flight28'
    if out != reference:
        link = os.path.relpath(reference/'README.md', out)
        optical_link = os.path.relpath(reference/'Optics'/'index.html', out)
        html = (reference/'index.html').read_text().replace('href="README.md"', f'href="{link}"')
        (out/'index.html').write_text(html.replace('href="Optics/index.html"', f'href="{optical_link}"'))
        (out/'review.js').write_bytes((reference/'review.js').read_bytes())
    for name, shots in {'Water':(202,650,1046),'Fleet':(1507,1798,2131,2520)}.items():
        run(['ffmpeg','-nostdin','-loglevel','error','-n','-i',out/data[name]['src'],
             '-q:v','2','-frames:v','1',out/f'First{name}.jpg'])
        for i, source in enumerate(shots):
            jpg = out/f'{name}{i}.jpg'
            if not jpg.exists():
                run(['ffmpeg','-nostdin','-loglevel','error','-n','-i',root/f'Frame{source:04d}.png',
                     '-q:v','2','-frames:v','1',jpg])
    print('Verified both streams and matched every sample to source telemetry.')


if __name__ == '__main__':
    main()

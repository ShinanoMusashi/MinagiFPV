from pathlib import Path
import argparse,subprocess,os,sys,time,json,shutil
from paths import program,np,STUDIES
root=Path(__file__).resolve().parents[3]; lab=root/'Proof/FlightCut3'
if os.getenv('STUDY_PROJECT')=='1':lab=root/'Proof/StudyFilm3'
os.chdir(lab)
ap=argparse.ArgumentParser()
ap.add_argument('version');ap.add_argument('stride',type=int);ap.add_argument('takes',nargs='+')
ap.add_argument('--width',type=int,default=768)
args=ap.parse_args()
for name in args.takes:
    tag=args.version+'_'+name; assert tag.replace('_','').isalnum()
    d=Path('Proof')/tag;d.mkdir(parents=True)
    a=np.array(list(program(name)),dtype=float);assert a.shape[1]==20 and np.isfinite(a).all()
    np.savetxt(d/'input.csv',a,fmt='%.6f',delimiter=',')
    w=args.width
    if shutil.disk_usage('.').free<8*2**30:raise RuntimeError('disk space')
    st=time.time()
    print('recording',tag,len(a),flush=True)
    stream=args.stride==1
    if stream:
        pipe=d/'frames.fifo';os.mkfifo(pipe)
        dest=d/'source.mkv'
        size=min(1920,w)
        convert='scale='+('1920:1080:flags=lanczos+accurate_rnd+full_chroma_int:' if w>1920 else 'flags=accurate_rnd+full_chroma_int:')+'out_color_matrix=bt709,format=yuv444p'
        enc=subprocess.Popen(['ffmpeg','-nostdin','-loglevel','error','-f','rawvideo','-pixel_format','bgra','-video_size',f'{w}x{w*9//16}','-framerate','60','-i',str(pipe),'-filter_threads','3','-vf',convert,'-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-c:v','libx264','-preset','veryfast','-crf','10','-g','60','-threads','5','-an',str(dest)])
    try:
      with (d/'capture.log').open('w') as log:
        subprocess.run(['./Tools/ue.sh','-game','-windowed','-ForceRes',f'-ResX={w}',f'-ResY={w*9//16}','-RenderOffScreen','-unattended','-stdout','-FullStdOutLogOutput',f'-Variant={tag}',f'-abslog={d.absolute()}/ue.log','-UseFixedTimeStep','-FPS=60','-NoSound','-WeatherFilm',f'-Stride={args.stride}']+(['-StreamFrames'] if stream else [])+(['-BatchFlight'] if args.stride!=1 or name.endswith('alt') or name in STUDIES else []),timeout=2000,check=True,stdout=log,stderr=subprocess.STDOUT)
      if stream:
        assert enc.wait(timeout=90)==0
        stat=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_streams','-of','json',str(dest)]))['streams'][0]
        assert int(stat['nb_read_frames'])==int((a[:,19]>.5).sum()) and stat['width']==size and stat['height']==size*9//16
    finally:
      if stream:
        if enc.poll() is None:enc.terminate();enc.wait()
        pipe.unlink(missing_ok=True)
    s=np.genfromtxt(d/'flight.csv',delimiter=',',names=True)
    assert len(s)==len(a) and (d/'mixer.f32').stat().st_size==len(s)*6400
    assert stream or args.stride==0 or all((d/f'f{i:05}.png').stat().st_size>5000 for i in range(0,len(a),args.stride) if a[i,19]>.5)
    print('elapsed',round(time.time()-st,1),tag, 'm',s['path'][-1],'km/h',max(s['kph']),'contacts',max(s['contacts']),'fall',max(s['fall']),'radio',sum(s['radio']),flush=True)

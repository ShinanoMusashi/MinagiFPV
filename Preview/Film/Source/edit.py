"""Offline conform. A single frame of flight always maps to one frame of picture."""
from score import *
from lettering import apply,ease,Image,W,H
import time,sys,json,math
edit=lab/'Cut'
edit.mkdir(exist_ok=True)
def decode(n,start=0,end=None):
    args=['ffmpeg','-v','error','-threads','3','-filter_threads','2','-i',str(take(n)/'source.mkv'),'-vf',f'trim=start_frame={start}'+(f':end_frame={end}' if end else '')+',scale=in_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=rgb24','-fps_mode','passthrough','-f','rawvideo','-']
    with sp.Popen(args,stdout=sp.PIPE) as reader:
        while True:
            data=reader.stdout.read(W*H*3)
            if not data:break
            assert len(data)==W*H*3
            yield data
        assert reader.wait()==0
def render(item):
    clean=item=='last';n='lamp' if clean else item
    dest=edit/(item+'.mp4')
    if dest.exists():return
    count=length[n]*60
    assert (take(n)/'flight.csv').exists()
    start=time.time()
    print('conform',item,flush=True)
    tmp=edit/(item+'.part.mp4')
    gamma={'radio':1.10,'cedar':1.065,'moon':1.07,'lamp':1.09}.get(n,1.018)
    vf='scale=out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p,eq=gamma=%.3f:gamma_weight=.80:saturation=1.013'%gamma
    output=['-vf',vf,'-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-c:v','libx264','-preset','fast','-crf','16.5','-g','60','-bf','3','-threads','5','-video_track_timescale','60000','-an',str(tmp)]
    common=['ffmpeg','-nostdin','-y','-loglevel','error','-filter_threads','2']
    if n not in ('title','rail','desk') and n not in blends:
        sp.run(common+['-threads','3','-i',str(take(n)/'source.mkv'),'-r','60']+output,check=True)
    else:
        frames=imagesec(n)
        assert len(frames)==count
        if n in blends:
            t1,t2=blends[n];s=math.ceil(t1*60);end=math.ceil(t2*60)
            prev=decode(n+'pre',s,end)
        with sp.Popen(common+['-f','rawvideo','-pix_fmt','rgb24','-s','1920x1080','-r','60','-i','-']+output,stdin=sp.PIPE) as writer:
            j=0
            for i,data in enumerate(decode(n)):
                if j==len(frames) or i!=frames[j]:continue
                t=j/60
                if n in blends and s<=i<end:
                    before=Image.frombytes('RGB',(W,H),next(prev))
                    after=Image.frombytes('RGB',(W,H),data)
                    data=Image.blend(before,after,ease((t-t1)/(t2-t1))).tobytes()
                if (n in ('title','rail','desk') or (n=='lamp' and t>12)):
                    im=Image.frombytes('RGB',(W,H),data)
                    if clean:
                        if t>15.34:im=Image.blend(im,Image.new('RGB',(W,H)),ease((t-15.34)/.66))
                    else:im=apply(im,n,t)
                    data=im.tobytes()
                writer.stdin.write(data)
                j+=1
            assert j==count
            if n in blends:assert next(prev,None)==None
            writer.stdin.close();assert writer.wait()==0
    meta=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(tmp)]))['streams'][0]
    assert int(meta['nb_frames'])==count and meta['avg_frame_rate']=='60/1'
    tmp.replace(dest)
    print('finished',item,count,'frames in',round(time.time()-start,1),'sec',flush=True)
if __name__=='__main__':

    for n in sys.argv[1:] or seq+['last']:render(n)

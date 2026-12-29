"""Match the moving weather passes by frame number without changing the flight clock."""
from score import *
from lettering import apply,ease,Image,W,H
import time,sys,json
edit.mkdir(exist_ok=True)
countsec={'open':12,'desk':6,'run':53,'home':57,'lamp':4,'last':4}
def decode(n,start=0,end=None):
    args=['ffmpeg','-v','error','-threads','3','-filter_threads','2','-i',str(take(n)/'source.mkv'),'-vf',f'trim=start_frame={start}'+(f':end_frame={end}' if end else '')+',scale=in_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=rgb24','-fps_mode','passthrough','-f','rawvideo','-']
    with sp.Popen(args,stdout=sp.PIPE) as reader:
        while True:
            data=reader.stdout.read(W*H*3)
            if not data:break
            assert len(data)==W*H*3
            yield data
        assert reader.wait()==0
def resample(reader,ids):
    j=0
    for i,data in enumerate(reader):
        while j<len(ids) and ids[j]==i:
            yield data
            j+=1
    assert j==len(ids)
def mask(t,u,v):
    # Light arrives over the hills first. Match the direction to the banking
    # camera. The two layers are full UE exposures from the SAME fly-through.
    x=np.linspace(-.5,.5,208,dtype='f')[None,:]
    y=np.linspace(-.5,.5,117,dtype='f')[:,None]
    mid=int(u)
    if mid==44:f=np.sqrt((x-.06)**2+(y+.12)**2)-.37
    elif mid==57:f=.48*x+.65*y
    elif mid==77:f=-.66*x+.31*y
    elif mid==86:f=.66*x+.25*y
    elif mid==93:f=-.45*x+.26*y
    elif mid==105:f=.43*x+.14*y
    elif mid==110:f=-.56*x+.32*y
    else:f=y*.81+x*.24
    q=np.clip((t-u)/(v-u),0,1)
    a=np.clip(q-f*4*q*(1-q)*.82,0,1)
    return Image.fromarray(np.rint(255*a*a*(3-2*a)).astype('uint8')).resize((W,H),Image.Resampling.BILINEAR)
def dropout(im,t):
    # One short link break AFTER the aircraft hits the platform. No masking
    # the approach, actual roll or angular speed of the collision.
    if 70.64<t<70.88:
        rng=np.random.default_rng(round(t*60))
        f=np.asarray(im).copy()
        for j in range(8):
            y=8*int(rng.integers(1,131));h=8*int(rng.integers(1,5))
            f[y:y+h]=np.roll(f[y:y+h],int(rng.integers(-4,5))*7,axis=1)
        im=Image.fromarray(f)
    amt=ease((70.946-t)/.29) if t<71 else ease((t-71)/.21)
    return Image.blend(Image.new('RGB',im.size,(3,8,11)),im,amt)
def render(item):
    dest=edit/(item+'.mp4')
    if dest.exists():return
    count=countsec[item]*60
    baseclip='home' if item in ('lamp','last') else item
    offset=3420 if item in ('lamp','last') else 0
    start=time.time()
    print('conform',item,flush=True)
    args=['ffmpeg','-nostdin','-y','-loglevel','error','-filter_threads','2','-f','rawvideo','-pix_fmt','rgb24','-s','1920x1080','-r','60','-i','-']
    gamma='1.018' if item in ('run','open') else '1.0' if item=='desk' else '1.098' if item in ('lamp','last') else '1.085-0.052*clip((t-17)/5,0,1)+0.071*clip((t-34)/2,0,1)'
    vf="scale=out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p,eq=gamma='"+gamma+"':eval=frame:gamma_weight=.83:saturation=1.01"
    tmp=edit/(item+'.part.mp4')
    args+=['-vf',vf,'-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-c:v','libx264','-preset','fast','-crf','16.5','-g','60','-bf','3','-threads','5','-video_track_timescale','60000','-an',str(tmp)]
    startframe=offset+(OPEN_LEAD if item=='open' else 0)
    main=decode(baseclip,startframe,None if item=='desk' else startframe+count)
    alt=None
    if item in shifts:
        ctl=program(item+'alt')
        needle=np.flatnonzero(ctl[:,19]>0)
        source=raw(item);other=raw(item+'alt')
        assert np.array_equal(np.flatnonzero(other['recorded']),needle)
        assert max(abs(source[key][needle]-other[key][needle]).max() for key in ('x','y','z','yaw','pitch','bank'))<.005
        alt=decode(item+'alt')
    ids=imagesec('desk') if item=='desk' else range(count)
    j=0;consumed=0
    with sp.Popen(args,stdin=sp.PIPE) as writer:
        for data in resample(main,ids):
            t=j/60+(12 if item=='desk' else limits[baseclip][0]+offset/60)
            im=None
            if item=='open':im=apply(Image.frombytes('RGB',(W,H),data),'title' if j<360 else 'rail',t%6)
            if item=='desk':im=apply(Image.frombytes('RGB',(W,H),data),'desk',j/60)
            if alt is not None and consumed<len(needle) and j==needle[consumed]:
                u,v,_=next((a,b,c) for a,b,c in shifts[item] if a-1e-7<=t<b-1e-7)
                im=Image.composite(Image.frombytes('RGB',(W,H),data),Image.frombytes('RGB',(W,H),next(alt)),mask(t,u,v))
                consumed+=1
            if 70.64<t<71.22:im=dropout(Image.frombytes('RGB',(W,H),data),t)
            if item=='lamp':im=apply(Image.frombytes('RGB',(W,H),data),'lamp',t-116)
            if item=='last' and t>131.34:im=Image.blend(Image.frombytes('RGB',(W,H),data),Image.new('RGB',(W,H)),ease((t-131.34)/.66))
            if im is not None:
                if item=='open' and j==140:im.save(base/'Cover.jpg',quality=95)
                if item in ('open','desk') and j in (154,214,475,644):im.resize((864,486),Image.Resampling.LANCZOS).save(lab/f'{item}-{j}.jpg',quality=91)
                data=im.tobytes()
            writer.stdin.write(data)
            j+=1
        assert j==count
        if alt is not None:assert consumed==len(needle) and next(alt,None) is None
        writer.stdin.close()
        assert writer.wait()==0
    meta=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(tmp)]))['streams'][0]
    assert int(meta['nb_frames'])==count and meta['avg_frame_rate']=='60/1'
    tmp.replace(dest)
    print('finished',item,count,'frames',consumed,'matched exposures in',round(time.time()-start,1),'sec',flush=True)
if __name__=='__main__':
    for n in sys.argv[1:] or countsec:render(n)

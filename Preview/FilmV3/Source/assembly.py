"""Conform the five separate Unreal passes. Frame j always represents the
same optical centre and projection. No still-frame movement or reprojection."""
from edit import decode
from score import *
from lettering import W,H,Image,ImageDraw,emblem,label,ease,gate
from paths import STUDIES,SPAN
from functools import lru_cache
import math,sys,time,json
names=list(STUDIES)
cn=['线稿','白模型','贴图','渲染','最终成果']
en=['LINEWORK','CLAY','ALBEDO','LIGHTING','FINAL']
sweeps=[(2.03,3.17),(4.72,5.90),(7.46,8.81),(9.98,11.60)]
turns=[(x+y)*.5 for x,y in sweeps]
steps=[0]+turns
def span(n):
    _,i,j=STUDIES[n];return round(i*60),round(j*60)
def path_report():
    pilot=program('finish')
    note=[]
    for k,n in enumerate(names):
        p=program(n);r=raw(n);a,b=span(n)
        assert len(p)==len(r)==b and np.array_equal(p[:,5:16],pilot[:b,5:16])
        assert np.array_equal(np.flatnonzero(r['recorded']),np.arange(a,b))
        pp=np.loadtxt(take(n)/'input.csv',delimiter=',')
        assert np.abs(pp-p).max()<1.01e-6
        for col,j in zip(('x','y','z','yaw','pitch','bank'),(5,6,7,8,9,15)):
            assert abs(r[col]-p[:,j]).max()<.002
        if k>0:
            beg,end=sweeps[k-1]
            assert beg*60>=a and end*60<=span(names[k-1])[1]
        nframes=int(sp.check_output(['ffprobe','-v','error','-select_streams','v','-count_packets','-show_entries','stream=nb_read_packets','-of','csv=p=0',str(take(n)/'source.mkv')]))
        assert nframes==b-a
        log=(take(n)/'capture.log').read_text(errors='replace')
        assert 'Failed to compile Material' not in log and 'Study missing' not in log
        if k<3:assert 'STUDY style='+str(k+1) in log
        note.append(dict(name=n,cn=cn[k],first=a,end_exclusive=b,frames=nframes,source_width=int('3840' if 'ResX=3840' in log else '1920')))
    return note
@lru_cache(None)
def pane(light):
    y=np.arange(H,dtype='f')/H
    q=np.clip((y-.696)/.251,0,1);q=q*q*(3.-2.*q)
    tone=(248,245,232) if light else (3,15,22)
    a=Image.new('RGBA',(W,H),tone)
    a.putalpha(Image.fromarray(np.uint8((q*(.968 if light else .89)*255)[:,None])).resize((W,H)))
    return a
stops=[628,902,1176,1450,1724]
@lru_cache(None)
def route(light,at):
    c='#163742' if light else '#fff9ec'
    b='#34525d' if light else '#c8d8d7'
    accent='#bf492e' if light else '#ff795e'
    lay=Image.new('RGBA',(W,212))
    d=ImageDraw.Draw(lay)
    d.ellipse((99,60,148,109),fill=accent)
    # Japanese railway stamp. The evening sun is cut by three reflected strokes.
    d.rectangle((94,86,153,110),fill=(0,0,0,0))
    for yy,r in [(91,32),(99,24),(107,12)]:d.line((124-r,yy,124+r,yy),fill=c,width=3)
    label(lay,186,72,'水凪駅','title',52,c,9)
    label(lay,188,134,'场景分解','cn',24,b,8)
    d.line((459,52,459,151),fill=tuple([69,92,97,120] if light else [187,215,217,104]),width=2)
    d.line((stops[0],99,stops[-1],99),fill=tuple([56,82,90,120] if light else [206,224,224,105]),width=2)
    for i,x in enumerate(stops):
        label(lay,x,54,cn[i],'b' if i==at else 'cn',33,accent if i==at else c,3,1,True)
        label(lay,x,146,en[i],'latin',20,b,3,1,True)
        d.ellipse((x-5,94,x+5,104),fill=b)
    return lay
def burnin(im,k,t):
    # Five stops on one thin rail. The marker travels during each plate wipe.
    vis=gate(t,.10,13.34,.54)
    if vis<=0:return im
    light=k<2
    accent='#bb4226' if light else '#ff7256'
    bg='#f8f4e8' if light else '#0d2025'
    at=0;pos=stops[0]
    for i,(u,v) in enumerate(sweeps):
        q=ease((t-u)/(v-u))
        if q>0:pos=round(stops[i]*(1-q)+stops[i+1]*q)
        if q>.5:at=i+1
    lay=route(light,at).copy()
    for i,center in enumerate(turns):
        if abs(t-center)<.16:
            lay=Image.blend(route(light,i),route(light,i+1),ease((t-center+.16)/.32))
    d=ImageDraw.Draw(lay)
    d.line((stops[0],99,pos,99),fill=accent,width=3)
    for x in stops:
        if x>pos:break
        d.ellipse((x-6,93,x+6,105),fill=accent)
    d.ellipse((pos-14,85,pos+14,113),outline=accent,fill=bg,width=3)
    d.ellipse((pos-7,92,pos+7,106),fill=accent)
    over=pane(light)
    if vis<1:
        lay.putalpha(lay.getchannel(3).point(lambda c:round(c*vis)))
        over=over.copy();over.putalpha(over.getchannel(3).point(lambda c:round(c*vis)))
    result=Image.alpha_composite(im.convert('RGBA'),over)
    result.alpha_composite(lay,(0,H-lay.height))
    return result.convert('RGB')
@lru_cache(None)
def paper():
    rng=np.random.default_rng(812)
    val=rng.normal(0,1.23,size=(H,W,1))
    return Image.fromarray(np.uint8(np.clip(val+np.array([246,243,233]),0,255)))
@lru_cache(4)
def reveal_field(idx):
    # Short overlapping pencil strokes, then a ruled section line; the two
    # lighting stages arrive in broader washes, following the lake.
    y,x=np.mgrid[0:270,0:480].astype('f')/np.array([[[269]],[[479]]],dtype='f')
    if idx<0:
        v=x*.55+y*.23+.15*np.sin(38*y+2.1*x)**2+.035*np.sin(131*y-5*x)
    elif idx<2:v=(x+.175*y)/1.175
    elif idx==2:v=(x*.67+y*.33+.033*np.sin(4.3*y+4.7*x))
    else:v=.46*(1-x)+.54*y-.028*np.sin(7.2*x-2.5*y)
    return v.astype('f')
def sweep(a,b,time,i):
    blur=.106 if i<0 else .016 if i<2 else .089 if i==2 else .185
    q=(time-.5)*(1.+2*blur)+.5
    d=q-reveal_field(i)
    x=np.clip(.5+d/(2*blur),0,1);x=x*x*(3.-2.*x)
    mask=Image.fromarray(np.uint8(x*255+.5)).resize((W,H),Image.Resampling.BILINEAR)
    view=Image.composite(b,a,mask)
    if 0<=i<2:
        # An exact, subpixel antialiased draughtsman's rule across the registered geometry.
        first=q*1.175*(W-1)
        right=first-.175*(W-1)
        if first>=-3 and right<=W+3:
            row=np.arange(H,dtype='f')
            lx=first+(right-first)*row/(H-1)
            line=np.zeros((H,W),'uint8')
            for dx in range(-2,4):
                xx=np.floor(lx).astype(int)+dx;ok=(xx>=0)&(xx<W)
                line[np.arange(H)[ok],xx[ok]]=np.uint8(219*np.clip(1.55-abs(xx[ok]-lx[ok]),0,1))
            view.paste((250,249,230),mask=Image.fromarray(line))
    return view
def grade(im,k):
    # Slightly open the shadows in the two colour passes and balance the
    # evening reds. Nothing from the noon camera is superimposed on the sunset.
    if k<2:return im
    g=[0,0,1.017,1.079,1.126][k]
    vals=np.power(np.arange(256)/255.,1/g)*255
    lut=[]
    for m in ([(.995,0),(1.,3),(1.007,4)] if k==4 else [(1.,0)]*3):
        lut+=np.clip(vals*m[0]+m[1]*(1-vals/255)+.5,0,255).astype('i').tolist()
    return im.point(lut)
def compose(layers,t):
    active=sum(t>=u for u,v in sweeps)
    def picture(k):return burnin(grade(layers[k],k),k,t)
    if active and t<sweeps[active-1][1]:
        i=active-1;u,v=sweeps[i]
        shot=sweep(picture(i),picture(i+1),(t-u)/(v-u),i)
    else:shot=picture(active)
    if t<1.01:
        # A very short left-to-right dry stroke. The camera is already moving
        # behind it. The sheet keeps a trace of the pending outlines.
        clean=paper()
        drawn=Image.blend(clean,shot,.26)
        shot=sweep(drawn,shot,min(1.,(t+.08)/1.03),-1)
        if t<.40:shot=Image.blend(Image.new('RGB',(W,H),(3,8,11)),shot,ease(t/.40))
    if t>SPAN-.61:
        shot=Image.blend(shot,Image.new('RGB',(W,H),(3,8,11)),ease((t-(SPAN-.61))/.59))
    return shot
def still(k,i):
    a,b=span(names[k]);assert a<=i<b
    r=decode(names[k],i-a,i-a+1);scene=Image.frombytes('RGB',(W,H),next(r))
    assert next(r,None) is None
    return scene
def test(frames,folder=edit):
    for i in frames:
        active=[k for k,n in enumerate(names) if span(n)[0]<=i<span(n)[1]]
        shot=compose({k:still(k,i) for k in active},i/60)
        shot.resize((1152,648),Image.Resampling.LANCZOS).save(folder/f'phase-{i:03}.jpg',quality=94)
def sequence():
    readers={n:decode(n) for n in names}
    for j in range(SPAN*60):
        layers={}
        for k,n in enumerate(names):
            a,b=span(n)
            if a<=j<b:
                layers[k]=Image.frombytes('RGB',(W,H),next(readers[n]))
        yield compose(layers,j/60)
    assert all(next(r,None) is None for r in readers.values())
def encode():
    note=path_report();print(note,flush=True)
    tmp=edit/'assembly.part.mp4'
    out=edit/'assembly.mp4'
    args=['ffmpeg','-nostdin','-y','-loglevel','error','-filter_threads','3','-f','rawvideo','-pix_fmt','rgb24','-s','1920x1080','-r','60','-i','-','-vf','scale=out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p','-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-c:v','libx264','-preset','slow','-crf','15.5','-g','60','-bf','3','-threads','6','-video_track_timescale','60000','-an',str(tmp)]
    now=time.time()
    with sp.Popen(args,stdin=sp.PIPE) as writer:
        for j,img in enumerate(sequence()):
            if j in [90,157,223,319,372,489,560,656,714,770,895]:
                img.resize((1152,648),Image.Resampling.LANCZOS).save(edit/f'phase-{j:03}.jpg',quality=94)
            if j==90:img.save(base/'Drawing.jpg',quality=96,subsampling=0)
            if j==895:img.save(base/'Dusk.jpg',quality=96,subsampling=0)
            if j%180==0:print('frame',j,'elapsed',round(time.time()-now,2),flush=True)
            writer.stdin.write(img.tobytes())
        writer.stdin.close();assert writer.wait()==0
    meta=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(tmp)]))['streams'][0]
    assert int(meta['nb_frames'])==SPAN*60 and meta['avg_frame_rate']=='60/1'
    tmp.replace(out)
    (edit/'studies.json').write_text(json.dumps(note,ensure_ascii=False,indent=2))
    print('assembled',out,round(time.time()-now,1))
if __name__=='__main__':
    if sys.argv[1:]:test(map(int,sys.argv[1:]))
    else:encode()

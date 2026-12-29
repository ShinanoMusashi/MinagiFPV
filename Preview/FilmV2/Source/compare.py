"""Side-by-side, original clocks. No time remap. Line graphs use UE 60 Hz samples."""
from score import *
import sys,json
from PIL import Image,ImageDraw
from lettering import font,label,paper,mint,red
from functools import lru_cache
parts=[
 (31,40,'从铁轨切入湖面','看枕木的流速和入弯时的地平线',[37]),
 (51,61,'横滚、倒飞与出翻','看倒飞中高度的先升后降',[51]),
 (61,71,'越顶后俯冲','看过顶时的余速和电线杆的接近过程',[62,68]),
 (71,79,'复飞、接管与进山','看空中的电机读数和换景前后的位移',[78]),
 (93,102,'穿门与绕柱','看近柱离开画面时，远岸如何接上',[94]),
 (104,110,'暮色转入雨夜','看湖岸和鸟居在换光时是否连续',[106]),
 (112,120,'从水面飞回树下','看铁轨、站台、树根依次掠过',[116])]
duration=sum(b-a for a,b,*_ in parts)
out=base/'Compare-V1-V2.mp4'
def tours():
    old=np.genfromtxt(root/'Proof/FilmPlayer026/Proof/LiveTour/flight.csv',delimiter=',',names=True)
    new=np.concatenate([raw('run'),raw('home')])
    assert len(old)==len(new)==6840
    return [old,new]
def timecode(t):
    q=round(t*60)
    return f'{q//3600:02d}:{q//60%60:02d}:{q%60:02d}'
grey='#93b0b3';ink='#0b1a1f';dark='#10272d';line='#2b4348';muted='#62838a'
cols=['#edac88',mint];X=[24,968];W=928;H=522;Y=169
def layout(i,feeds):
    a,b,title,desc,marks=parts[i]
    im=Image.new('RGBA',(1920,1080),ink)
    d=ImageDraw.Draw(im)
    label(im,28,49,f'{i+1:02} / {len(parts):02}','mono',25,mint)
    label(im,192,48,title,'b',39,paper,2)
    label(im,614,50,desc,'cn',28,'#b1caca')
    label(im,1493,50,'正片时间  /  60 fps','cn',21,grey)
    d.line((24,98,1896,98),line,2)
    charts=[]
    for j,x in enumerate(X):
        col=cols[j]
        d.rectangle((x,124,x+10,148),col)
        label(im,x+23,136,['初版','第二版'][j],'b',28,paper,2)
        label(im,x+157,136,['V1    /    10 段分镜','V2    /    2 趟连续飞行'][j],'cn',22,col,1)
        label(im,x+W-223,136,['原版游戏画面','新航线游戏画面'][j],'cn',20,grey)
        d.rectangle((x,Y+H+10,x+W-1,1004),dark)
        label(im,x+16,757,'总速','cn',24,col)
        label(im,x+228,757,'km/h','mono',21,col)
        label(im,x+362,757,'湖面以上','cn',22,grey)
        label(im,x+590,757,'m','mono',21,grey)
        label(im,x+673,757,'横滚','cn',22,grey)
        label(im,x+893,749,'°','mono',28,grey)
        series=feeds[j][(a-18)*60:(b-18)*60]
        left=x+65;right=x+W-24;top=808;bottom=956
        def xx(t):return left+round(t*(right-left)/(len(series)-1))
        def yy(v):return bottom-round(v*(bottom-top)/100)
        for n in [0,50,100]:
            y=yy(n)
            d.line((left,y,right,y),line,1)
            d.text((left-10,y),str(n),fill=muted,font=font('mono',17),anchor='rm')
        for t in range(a,b+1):
            u=xx(min(len(series)-1,(t-a)*60))
            d.line((u,bottom,u,bottom+4),muted,2)
            d.text((u,979),f'{t//60}:{t%60:02d}',fill=grey,font=font('mono',16),anchor='mm')
        for z in marks:
            q=xx((z-a)*60)
            for k in range(top,bottom,9):d.line((q,k,q,k+4),'#a38270',2)
        pts=[(xx(h),yy(z)) for h,z in enumerate(series['kph'])]
        d.line(pts,'#577177',3,joint='curve')
        charts.append((series,pts))
    label(im,28,1041,'水凪駅    /    MINAGI FPV    02.6','cn',22,paper,2)
    label(im,520,1041,'曲线含升降速度，机内仪表单列水平速度。虚线标出初版切镜位置。','cn',21,grey)
    label(im,1600,1041,'声音来自第二版','cn',21,mint,3)
    return im.convert('RGB'),charts
@lru_cache(maxsize=256)
def glyph(c,n,col):
    f=font('mono',n);m=Image.new('L',(n*2,n*2));ImageDraw.Draw(m).text((n,n),c,fill=255,font=f,anchor='mm')
    return Image.new('RGB',m.size,col),m
def number(im,x,y,s,n,col):
    for k,c in enumerate(s):
        if c==' ':continue
        a,m=glyph(c,n,col);im.paste(a,(x+round((k+.5)*n*.603)-n,y-n),m)
def frame(bg,charts,q,t,pair):
    im=bg.copy();d=ImageDraw.Draw(im)
    number(im,1716,48,timecode(t),32,paper)
    for j,x in enumerate(X):
        s,pts=charts[j];r=s[q];col=cols[j]
        im.paste(pair.crop((W*j,0,W*(j+1),H)),(x,Y))
        number(im,x+90,750,f"{r['kph']:5.1f}",42,col)
        number(im,x+463,752,f"{r['z']/100:5.2f}",36,paper)
        number(im,x+748,752,f"{r['bank']:+6.1f}",36,paper)
        if q:d.line(pts[:q+1],col,4,joint='curve')
        u,v=pts[q];d.line((u,801,u,958),paper,2)
        d.ellipse((u-7,v-7,u+7,v+7),fill=col,outline=ink,width=2)
    return im
def paired(a,b):
    count=(b-a)*60
    args=['ffmpeg','-nostdin','-v','error','-filter_complex_threads','3']
    for path in [root/'Preview/Film/Minagi-Flight.mp4',base/'Minagi-Flight-V2.mp4']:
        args+=['-ss',str(a-18),'-t',str(b-a),'-threads','3','-i',str(path)]
    filt=';'.join(f'[{j}:v]scale={W}:{H}:flags=lanczos:in_color_matrix=bt709,format=rgb24[v{j}]' for j in range(2))+';[v0][v1]hstack=inputs=2:shortest=1[paired]'
    with sp.Popen(args+['-filter_complex',filt,'-map','[paired]','-frames:v',str(count),'-pix_fmt','rgb24','-f','rawvideo','-'],stdout=sp.PIPE) as reader:
        for q in range(count):
            data=reader.stdout.read(W*H*6)
            assert len(data)==W*H*6
            yield Image.frombytes('RGB',(2*W,H),data)
        assert reader.wait()==0
def render():
    feeds=tours();meta=edit/'versus.txt';tm=0;mix=[]
    with meta.open('w') as f:
        print(';FFMETADATA1',file=f)
        for i,(a,b,title,*_) in enumerate(parts):
            print(f'[CHAPTER]\nTIMEBASE=1/60\nSTART={tm*60}\nEND={(tm+b-a)*60}\ntitle={title}',file=f)
            fadein='' if i and parts[i-1][1]==a else ',afade=t=in:d=0.085'
            fadeout='' if i+1<len(parts) and parts[i+1][0]==b else f',afade=t=out:st={b-a-.085}:d=0.085'
            mix.append(f'[1:a]atrim=start={a-18}:end={b-18},asetpts=PTS-STARTPTS{fadein}{fadeout}[s{i}]')
            tm+=b-a
    mix.append(''.join(f'[s{i}]' for i in range(len(parts)))+f'concat=n={len(parts)}:v=0:a=1[sound]')
    tmp=edit/'Compare.part.mp4'
    args=['ffmpeg','-v','error','-y','-nostdin','-filter_threads','2','-f','rawvideo','-video_size','1920x1080','-pixel_format','rgb24','-framerate','60','-i','-','-i',str(edit/'flight.wav'),'-f','ffmetadata','-i',str(meta),'-filter_complex',';'.join(mix),'-map','0:v','-map','[sound]','-map_chapters','2','-vf','scale=out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p','-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-c:v','libx264','-preset','fast','-threads','6','-crf','16','-g','60','-video_track_timescale','60000','-c:a','aac','-b:a','224k','-metadata','title=水凪駅  /  对比飞行  /  V1 + V2','-metadata','comment=Audio from V2 flight, no score.\n'+credits(),'-movflags','+faststart',str(tmp)]
    with sp.Popen(args,stdin=sp.PIPE) as writer:
        for i,(a,b,*_) in enumerate(parts):
            bg,charts=layout(i,feeds)
            for q,pair in enumerate(paired(a,b)):
                im=frame(bg,charts,q,a+q/60,pair)
                if q==216:im.resize((1280,720),Image.Resampling.LANCZOS).save(lab/f'sync-{i+1}.jpg',quality=93)
                writer.stdin.write(im.tobytes())
            print('pair',i+1,a,b,flush=True)
        writer.stdin.close()
        assert writer.wait()==0
    assert int(sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-of','csv=p=0','-show_entries','stream=nb_frames',str(tmp)]))==duration*60
    tag_sdr(tmp).replace(out)
    sp.run(['ffmpeg','-v','error','-y','-ss','22.60','-i',str(out),'-frames:v','1','-q:v','2',str(base/'Compare.jpg')],check=True)
if __name__=='__main__':render()

"""Build stereo mixes, three chaptered MP4s and switchable simplified Chinese cues."""
from score import *
import sys,re,json
RATE=48000
edit=lab/'Cut'
def meters(p):
    q=sp.run(['ffmpeg','-hide_banner','-nostats','-i',str(p),'-vn','-af','ebur128=peak=true','-f','null','-'],stderr=sp.PIPE,check=True,text=True).stderr.split('Summary:')[-1]
    return [float(re.search(k+r':\s+(-?[0-9.]+)',q)[1]) for k in ('I','LRA','Peak')]
def mix():
    from paths import smooth
    layers=[]
    for n in ('open','desk','run','home'):
        first,end=limits[n] if n!='desk' else (12,18)
        frames=(end-first)*RATE
        buf=np.zeros((frames,2),dtype=np.float32) if n=='desk' else np.fromfile(take(n)/'mixer.f32',np.float32).reshape(-1,2).copy()
        if n=='open':buf=buf[OPEN_LEAD*800:]
        assert len(buf)==frames and np.isfinite(buf).all()
        # Print the actual stereo motors continuously. On a weather edit both
        # buses have the same flight, so matched phase needs a constant-sum fade.
        if n in shifts:
            old=np.fromfile(take(n+'alt')/'mixer.f32',np.float32).reshape(-1,2)
            for u,v,_ in shifts[n]:
                i,j=round((u-first)*RATE),round((v-first)*RATE)
                q=smooth(np.linspace(0,1,j-i,dtype=np.float32))[:,None]
                buf[i:j]=old[i:j]*(1-q)+buf[i:j]*q
        sec=first+np.arange(frames)/RATE
        gain=np.interp(sec,[0,1,7,11.5,18,21,31,37,39,48,52,58,61,63,65,68.6,69.6,70.4,71.3,75.6,79,85,90,99,106,111,116,122,126,129,132],
              [.58,.66,.87,.67,1.13,1.57,1.34,1.18,1.08,1.24,1.43,1.30,1.26,1.05,1.12,1.17,1.01,.93,1.18,1.27,1.34,1.42,1.32,1.40,1.33,1.31,1.36,1.3,1.2,.92,.13])
        fadeIn=smooth((sec-first)/(.21 if n=='home' else .17))
        fadeOut=smooth((end-sec)/(1.16 if n=='home' else .27 if n=='run' else .42))
        buf*=(gain*fadeIn*fadeOut)[:,None]
        layers.append(buf)
    game=np.concatenate(layers)
    song=np.frombuffer(sp.check_output(['ffmpeg','-v','error','-i',str(root/'Preview/Sound/AfterRain.wav'),'-ac','2','-ar','48000','-f','f32le','-']),np.float32).reshape(-1,2)
    assert song.shape==game.shape
    sec=np.arange(len(game))/RATE
    level=np.interp(sec,[0,4.6,7,12,16,18,24,32,38,44,46,51,53,66,68,71,78,81,96,103,112,122,131,132],
                   [.79,.78,.60,.68,.86,.68,.61,.62,.50,.70,.64,.53,.46,.45,.34,.43,.58,.73,.76,.78,.76,.90,.80,0])
    # The music is the project's existing 132 s master. Leave air around the first lift and crash.
    scene=game.copy()
    scene[:18*RATE]*=.7
    scene+=song*level[:,None]
    for k,a in [('full',scene),('flight',game[18*RATE:])]:
        wav=edit/(k+'.wav')
        def write(db):
            sp.run(['ffmpeg','-y','-v','error','-f','f32le','-ar','48000','-ac','2','-i','-','-af',f'highpass=f=33,volume={db:.2f}dB,alimiter=limit=0.79:attack=5:release=92:level=0:latency=1','-c:a','pcm_s24le',str(wav)],check=True,input=a.tobytes())
        write(0); before=meters(wav)
        db=min(14,(-16.8 if k=='full' else -19.2)-before[0]);write(db)
        print(k,'before',before,'gain',db,'final',meters(wav))
    from soundscape import print_mix
    tail=print_mix()
    # Append after the undisturbed 132-second mix. Keep the ambient
    # ending a little quieter than the game and the preceding score.
    tmp=edit/'joined.wav'
    sp.run(['ffmpeg','-v','error','-y','-i',str(edit/'full.wav'),'-i',str(tail),'-filter_complex','[1:a]volume=-1.4dB[b];[0:a][b]concat=n=2:v=0:a=1[out]','-map','[out]','-c:a','pcm_s24le',str(tmp)],check=True)
    tmp.replace(edit/'full.wav')
def stamp(s):
    t=round(s*1000);return f'{t//3600000:02}:{t//60000%60:02}:{t//1000%60:02},{t%1000:03}'
def instructions():
    return [(18.18,20.58,'Space 起飞　·　鼠标转向'),(21,23.13,'WASD 移动，向左转进候车室'),(23.65,26.41,'H 隐藏仪表　·　F 关闭图传滤镜'),
          (29.3,32.2,'沿枕木低飞　·　J 开关下洗气流'),(35.48,38.54,'贴水转弯　·　观察雨滴与水纹'),(43.64,46.77,'Y 切换天气　·　带坡度迎光爬升'),
          (50.02,52.71,'P 切换 Sports　·　Z 整圈滚转'),(53.60,56.13,'X 半滚　·　带着上升惯性倒飞，再翻回'),
          (56.53,58.49,'G 后空翻　·　出翻接俯冲'),(58.83,61.26,'Q / E 控制横滚　·　C 回正刹停'),
          (61.66,64.24,'Shift 加速　·　Space 拔升　·　T 查看四路电机'),
          (68.73,70.57,'撞杆停桨　·　R 复飞'),(71.2,73.57,'模拟美国手　·　左杆油门与偏航，右杆俯仰与横滚'),
          (75.40,77.65,'穿过鸟居，沿参道进山'),(85.84,88.62,'O 切换时段　·　沿石阶转身下行'),
          (96.92,99.12,'从鸟居下方穿过，提前带入转向'),(105.70,108.71,'雨夜　·　从鸟居上方寻找月亮'),
          (116.0,118.71,'老樟树下的萤火虫'),(122.31,125.67,'沿积雪的石阶飞向寺灯')]
def notes(k):
    tips=instructions()
    with (edit/(k+'.srt')).open('w') as out:
        d=0 if k=='full' else 18
        for i,(a,b,s) in enumerate(tips):print(f'{i+1}\n{stamp(a-d)} --> {stamp(b-d)}\n{s}\n',file=out)
def make_optional(p):
    """Clear track_enabled only on sbtl. FFmpeg sets it even for -disposition:s:0 0."""
    import struct
    with p.open('r+b') as file:
        def boxes(a,b):
            at=a
            while at+8<=b:
                file.seek(at);n,tag=struct.unpack('>I4s',file.read(8))
                assert 8<=n<=b-at
                yield tag,at+8,at+n
                at+=n
        def child(x,y,key):
            return next((a,b) for tag,a,b in boxes(x,y) if tag==key)
        main=child(0,p.stat().st_size,b'moov');edits=0
        for kind,x,y in boxes(*main):
            if kind!=b'trak':continue
            h,_=child(*child(x,y,b'mdia'),b'hdlr')
            file.seek(h+8)
            if file.read(4)!=b'sbtl':continue
            off,_=child(x,y,b'tkhd')
            file.seek(off+3);flags=file.read(1)[0]
            file.seek(off+3);file.write(bytes([flags&~1]));edits+=1
        assert edits==1
def mux(k):
    full=k=='full'
    from edit import countsec
    countsec=dict(countsec,assembly=16)
    shots=['open','desk','run','home','lamp','assembly'] if full else ['run','home','last']
    lst=edit/(k+'.ffconcat')
    lst.write_text('ffconcat version 1.0\n'+''.join(f'file {n}.mp4\nduration {countsec[n]}\n' for n in shots))
    notes(k)
    out=base/('Minagi-FPV-V3.mp4' if full else 'Minagi-Flight-V3.mp4')
    dest=out;out=edit/('new-'+dest.name)
    title='水凪駅  /  MINAGI FPV 02.6   /   III   ·   '+('湖畔飞行' if full else '实飞原声')
    credit=credits()+'\nEnd study / Graphite pencil foley created with OpenAI Sound.\n' if full else credits().replace('"雨後の水凪 / After Rain at Minagi"','Score omitted in this cut. Project score "雨後の水凪 / After Rain at Minagi"')
    sp.run(['ffmpeg','-nostdin','-y','-v','warning','-f','concat','-safe','1','-i',str(lst),'-i',str(edit/(k+'.wav')),'-f','ffmetadata','-i',str(lab/(k+'.txt')),'-i',str(edit/(k+'.srt')),'-map','0:v','-map','1:a','-map','3:s','-map_chapters','2','-c:v','copy','-video_track_timescale','60000','-c:a','aac','-b:a','256k','-ar','48000','-c:s','mov_text','-metadata:s:s:0','language=zho','-metadata:s:s:0','title=飞行操作提示','-metadata:s:s:0','handler_name=飞行操作提示','-disposition:s:0','0','-metadata','title='+title,'-metadata','comment='+credit,'-movflags','+faststart',str(out)],check=True)
    out=tag_sdr(out)
    make_optional(out)
    stats=meters(out);assert stats[2]<0
    out.replace(dest)
    print(dest.name,stats,dest.stat().st_size)
if __name__=='__main__':
    export()
    if '--mux' not in sys.argv:mix()
    if '--mix' not in sys.argv:
        for k in ['full','flight']:mux(k)
        from soundscape import mux_short
        mux_short()

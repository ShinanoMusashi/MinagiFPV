"""Build stereo mixes, two chaptered MP4s and switchable simplified Chinese cues."""
from score import *
import sys,re,json
RATE=48000
edit=lab/'Cut'
def meters(p):
    q=sp.run(['ffmpeg','-hide_banner','-nostats','-i',str(p),'-vn','-af','ebur128=peak=true','-f','null','-'],stderr=sp.PIPE,check=True,text=True).stderr.split('Summary:')[-1]
    return [float(re.search(k+r':\s+(-?[0-9.]+)',q)[1]) for k in ('I','LRA','Peak')]
def mix():
    gain=dict(title=.64,rail=.77,desk=0,platform=1.42,rain=1.08,acro=1.54,punch=1.31,strike=1.01,radio=1.24,cedar=1.66,gold=1.51,moon=1.36,lamp=1.17)
    layers=[]
    for n in seq:
        frames=length[n]*RATE
        buf=np.zeros((frames,2),dtype=np.float32) if n=='desk' else np.fromfile(take(n)/'mixer.f32',np.float32).reshape(-1,2)[:frames].copy()
        assert len(buf)==frames and np.isfinite(buf).all()
        # Smooth the motor phase discontinuity between separate sorties, keep the hit transient.
        tt=np.arange(frames)/RATE
        ramp=np.minimum(np.clip(tt/(.05 if n=='strike' else .13),0,1),np.clip((length[n]-tt)/(.11 if n!='lamp' else 1.27),0,1))
        buf*=np.sin(np.pi/2*ramp)[:,None]*gain[n]
        if n=='lamp':buf*=np.interp(tt,[0,10,14,16],[1,1,.43,.2])[:,None]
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
def stamp(s):
    t=round(s*1000);return f'{t//3600000:02}:{t//60000%60:02}:{t//1000%60:02},{t%1000:03}'
def instructions():
    return [(18.04,20.38,'Space 起飞　·　鼠标转向'),(21,23,'WASD 穿过站台，向左转进候车室'),(23.6,26.3,'H 隐藏仪表　·　F 关闭图传滤镜'),
          (30.65,33.9,'J 开关旋翼下洗　·　观察草丛'),(36.5,39,'注意近处的水纹和镜头上的雨滴'),(43.58,46.8,'Y 切换天气　·　迎光爬升'),
          (51,53.55,'P 切到 Sports　·　Z 整圈滚转'),(53.9,56.6,'X 半滚倒飞　·　再按 X 翻回'),(57,59.05,'G 后空翻'),(59.2,61.4,'Q 手动横滚　·　C 回正刹停'),
          (62,64.6,'Shift + Space 拔升　·　T 查看四路电机'),(68,70.78,'撞杆停桨　·　R 回到起点复飞'),
          (71,74.1,'模拟美国手输入　·　左杆油门与偏航'),(74.5,77.85,'右杆控制俯仰与横滚　·　湖风开启'),
          (82.38,85.65,'O 切换时段　·　沿参道下行'),(94.55,97.75,'黄昏　·　从鸟居下穿过，绕柱回望站台'),
          (107,110,'雨夜　·　仰看云层后的月亮'),(116,119,'老樟树下的萤火虫'),(122.6,125.6,'雪夜　·　沿石阶飞向灯笼')]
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
    shots=seq if full else seq[3:-1]+['last']
    lst=edit/(k+'.ffconcat')
    lst.write_text('ffconcat version 1.0\n'+''.join(f'file {n}.mp4\nduration {length.get(n,16)}\n' for n in shots))
    notes(k)
    out=base/('Minagi-FPV.mp4' if full else 'Minagi-Flight.mp4')
    title='水凪駅  /  MINAGI FPV 02.6   ·   '+('湖畔飞行' if full else '实飞原声')
    credit=credits() if full else credits().replace('"雨後の水凪 / After Rain at Minagi"','Score omitted in this cut. Project score "雨後の水凪 / After Rain at Minagi"')
    sp.run(['ffmpeg','-nostdin','-y','-v','warning','-f','concat','-safe','1','-i',str(lst),'-i',str(edit/(k+'.wav')),'-f','ffmetadata','-i',str(lab/(k+'.txt')),'-i',str(edit/(k+'.srt')),'-map','0:v','-map','1:a','-map','3:s','-map_chapters','2','-c:v','copy','-video_track_timescale','60000','-c:a','aac','-b:a','256k','-ar','48000','-c:s','mov_text','-metadata:s:s:0','language=zho','-metadata:s:s:0','title=飞行操作提示','-metadata:s:s:0','handler_name=飞行操作提示','-disposition:s:0','0','-metadata','title='+title,'-metadata','comment='+credit,'-movflags','+faststart',str(out)],check=True)
    make_optional(out)
    print(out.name,meters(out),out.stat().st_size)
if __name__=='__main__':
    export()
    if '--mux' not in sys.argv:mix()
    if '--mix' not in sys.argv:
        for k in ['full','flight']:mux(k)

"""Media, trajectories and chapter map for the third edit."""
from pathlib import Path
import subprocess as sp,numpy as np
from paths import program,limits,shifts,OPEN_LEAD
base=Path(__file__).resolve().parents[1];root=base.parents[1];lab=root/'Proof/FlightCut3';rush=lab/'Proof';edit=lab/'Cut'
seq='title rail desk platform rain acro punch strike radio cedar gold moon lamp'.split()
chapters=['水凪駅 · 穿门入站','键鼠 · 起飞准备','遥控器与天气设置','站台地面起飞 · 候车室折返','贴湖 · 雨幕与日光','Sports · 横滚与倒飞','雪线 · 拔升与侧转','俯冲 · 撞杆','复飞 · 模拟美国手','参道 · 飞向雪寺','夕照 · 绕柱','月出 · 夜航','萤火 · 寺灯']
cuts=np.array([0,6,12,18,35,51,61,68,71,77,93,105,116,132])
length=dict(zip(seq,np.diff(cuts).tolist()))
def take(n):
    if n=='desk':return root/'Proof/Film026/Proof/F_desk'
    d=rush/('F_'+n)
    study=root/'Proof/StudyFilm3/Proof'/('F_'+n)
    return study if not d.is_dir() and study.is_dir() else d
def credits():
    files=[root/'Content/Flight'/f'{k}Credits.txt' for k in ('Field','Weather','Rotor')]
    return '\n\n'.join(p.read_text().strip() for p in files)+'\n'
def export():
    edit.mkdir(exist_ok=True)
    (base/'Credits.txt').write_text(credits()+'\nV3 / The making-of epilogue uses live station ambience and pencil foley created with OpenAI Sound. No music in either standalone clip.\n')
    for offset in [0,3]:
        intro=cuts[offset]
        with (lab/('full.txt' if not offset else 'flight.txt')).open('w') as f:
            print(';FFMETADATA1',file=f)
            for i in range(offset,len(seq)):
                print(f'[CHAPTER]\nTIMEBASE=1/60\nSTART={(cuts[i]-intro)*60}\nEND={(cuts[i+1]-intro)*60}\ntitle={chapters[i]}',file=f)
            if not offset:
                print(f'[CHAPTER]\nTIMEBASE=1/60\nSTART={132*60}\nEND={148*60}\ntitle=场景分解 · 从线稿到水凪駅',file=f)
    with (base/'Source/Live.csv').open('w') as f:
        for n in ('run','home'):
            a=np.array(program(n),float);a[0,0]+=10
            np.savetxt(f,a,delimiter=',',fmt='%.6f')
def imagesec(n):
    # Give the viewer ~2s to read each of three working game panels.
    if n=='desk':return [int(x) for i,j,c in [(71,570,123),(824,882,116),(1032,1152,121)] for x in np.linspace(i,j,c,endpoint=False)]
    i=seq.index(n);shot=source(n)
    offset=(cuts[i]-limits[shot][0])*60
    if shot=='open':offset+=OPEN_LEAD
    return list(range(offset,offset+length[n]*60))
def source(n):
    i=seq.index(n)
    return 'open' if i<2 else 'desk' if i==2 else 'run' if i<8 else 'home'
def raw(n):return np.genfromtxt(take(n)/'flight.csv',delimiter=',',names=True)
if __name__=='__main__':export()

def tag_sdr(p):
    """Signal the BT.709 deliverable in AVC SPS and MP4 colr, without a new encode."""
    temp=edit/('rec709-'+p.name)
    flags='h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1:video_full_range_flag=0'
    sp.run(['ffmpeg','-v','error','-nostdin','-y','-i',str(p),'-map','0:v:0','-map','0:a:0','-map','0:s?','-map_chapters','0','-map_metadata','0','-c','copy','-bsf:v',flags,'-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-movflags','+faststart+write_colr','-video_track_timescale','60000',str(temp)],check=True)
    return temp

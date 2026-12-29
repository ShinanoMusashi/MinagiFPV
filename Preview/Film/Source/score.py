from pathlib import Path
import subprocess as sp, numpy as np
from paths import program
base=Path(__file__).resolve().parents[1];root=base.parents[1];lab=root/'Proof/Film026';rush=lab/'Proof'
seq='title rail desk platform rain acro punch strike radio cedar gold moon lamp'.split()
length=dict(zip(seq,[6,6,6,19,14,11,6,3,7,16,12,10,16]))
chapters=['水凪駅 · 湖畔穿越机','键鼠操作','美国手与天气设置','站台起飞 · 穿过候车室','雨线 · 贴湖穿鸟居','Sports · 翻滚与倒飞','雪线 · 拔升回头','撞杆与复飞','模拟遥控 · 湖风与阵雨','寺前石阶 · 雪落黄昏','晚霞 · 绕飞鸟居','雨夜 · 月出','萤火 · 寺灯']
cuts=np.cumsum([0]+list(length.values()))
assert cuts[-1]==132
blends={'rain':(7.42,7.94),'cedar':(5.36,5.94),'moon':(4.9,6.28),'lamp':(6.1,7.72)}
def take(n):return rush/('F_'+n)
def credits():
    files=[root/'Content/Flight'/f'{k}Credits.txt' for k in ('Field','Weather','Rotor')]
    return '\n\n'.join(p.read_text().strip() for p in files)+'\n'
def export():
    (base/'Credits.txt').write_text(credits())
    for offset in [0,3]:
        intro=cuts[offset]
        with (lab/('full.txt' if not offset else 'flight.txt')).open('w') as f:
            print(';FFMETADATA1',file=f)
            for i in range(offset,len(seq)):
                print(f'[CHAPTER]\nTIMEBASE=1/60\nSTART={(cuts[i]-intro)*60}\nEND={(cuts[i+1]-intro)*60}\ntitle={chapters[i]}',file=f)
    with (base/'Source/Live.csv').open('w') as f:
        for n in seq[3:]:
            a=np.array(list(program(n)),float);a[0,0]+=10
            np.savetxt(f,a,delimiter=',',fmt='%.6f')
def imagesec(n):
    # 360 frames covering calibration, endpoints, rates, switches, wind and weather.
    if n!='desk':return list(range(length[n]*60))
    return [int(x) for first,end,count in [(0,60,25),(60,646,78),(646,749,45),(749,824,41),(824,882,36),(960,1032,38),(1032,1152,97)] for x in np.linspace(first,end,count,endpoint=False)]
if __name__=='__main__':export()

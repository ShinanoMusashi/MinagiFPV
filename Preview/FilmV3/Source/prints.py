"""Sample exactly matching times from the two delivered MP4s. No artwork is
pasted onto the video. These files are review frames only."""
from score import *
import json
def sample(f,t,crop,dest):
    cmd=['ffmpeg','-v','error','-y','-nostdin','-ss',str(t),'-i',str(f),'-frames:v','1','-filter_threads','2','-vf',crop+',scale=in_color_matrix=bt709:out_color_matrix=bt601:flags=accurate_rnd+full_chroma_int,format=yuvj444p','-q:v','1',str(dest)]
    sp.run(cmd,check=True)
def export_prints():
    old=root/'Preview/FilmV2/Minagi-FPV-V2.mp4'
    now=base/'Minagi-FPV-V3.mp4'
    if not now.exists():now=edit/'run.mp4'
    for name,path,t in [('Before',old,22.5),('Prints',now,4.5 if now.name=='run.mp4' else 22.5)]:
        sample(path,t,'crop=956:364:338:151',base/(name+'.jpg'))
if __name__=='__main__':export_prints()

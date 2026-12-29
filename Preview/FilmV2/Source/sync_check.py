"""Verify output against both game films at a moving sample within each pair.
Pixel comparisons use the decoded luma, not graph labels, container metadata, or audio.
"""
import numpy as np
from compare import parts,out
from score import base,root,sp
def frames(path,i,amount=1,pair=False):
    width=1872 if pair else 928
    # Crop independently so the timeline and metric readout are never sampled.
    vf=('crop=1872:522:24:169:exact=1' if pair else 'scale=928:522:flags=lanczos:in_color_matrix=bt709,format=rgb24,scale=out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p')+',extractplanes=y'
    x=sp.check_output(['ffmpeg','-v','error','-filter_threads','1','-threads','3','-ss',f'{i/60:.9f}','-i',str(path),'-map','0:v:0','-vf',vf,'-frames:v',str(amount),'-pix_fmt','gray','-f','rawvideo','-'])
    d=np.frombuffer(x,np.uint8).reshape(amount,522,width).astype('f')
    if pair:
        assert d.shape[2]==1872
        return np.stack((d[0,:,:928],d[0,:,944:]))
    assert d.shape[2]==width
    return d
def verify():
    seconds=0;log=[]
    for (a,b,title,*_),q in zip(parts,(116,64,178,247,403,99,251),strict=True):
        assert q<(b-a)*60
        pic=frames(out,60*seconds+q,pair=True)
        record={'pair_frame':seconds*60+q,'full_movie_frame':a*60+q}
        for j,original in enumerate([root/'Preview/Film/Minagi-Flight.mp4',base/'Minagi-Flight-V2.mp4']):
            key='left' if j==0 else 'right'
            imgs=frames(original,(a-18)*60+q-2,5)
            error=np.mean(abs(imgs-pic[j]),axis=(1,2))
            record[key+'_mae_8bit']=round(float(error[2]),3)
            record[key+'_best_frame_delta']=int(np.argmin(error))-2
            if j==1:
                check=frames(base/'Minagi-FPV-V2.mp4',a*60+q)
                record['full_vs_flight_mae_8bit']=float(np.mean(abs(imgs[2]-check[0])))
        log.append(record)
        print(title,record,flush=True)
        seconds+=b-a
    return log
if __name__=='__main__':verify()

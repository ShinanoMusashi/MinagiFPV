"""Check camera acceleration in the stored telemetry and on the real encoded picture.
The red crossbeam is the only bright red object inside this crop. Compare top edge
and centre of mass, from frame 9 onwards for exposure during the common fade-in.
"""
from score import *
import json
def compare_open(old,now):
    frames=61
    result={}
    for name,clip,lead,sheet in [('V2',old,0,root/'Proof/FlightCut2/Proof/F_open/flight.csv'),('V3',now,OPEN_LEAD,take('open')/'flight.csv')]:
        a=np.genfromtxt(sheet,delimiter=',',names=True)[lead:lead+frames]
        measures={}
        for k in ['bank','pitch','kph','yaw']:
            x=a[k]
            measures[k]=dict(minimum=round(float(x.min()),4),maximum=round(float(x.max()),4),max_step=round(float(abs(np.diff(x)).max()),4))
        rgb=sp.check_output(['ffmpeg','-threads','3','-v','error','-i',str(clip),'-frames:v',str(frames),'-vf','crop=650:566:914:300,scale=in_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=rgb24','-f','rawvideo','-'])
        decoded=np.frombuffer(rgb,dtype='uint8').reshape(-1,566,650,3)
        track=[]
        xvec=914+np.arange(650);yvec=300+np.arange(566)
        for f in decoded[9:]:
            red,green,blue=f.astype('f').transpose(2,0,1)
            signal=np.maximum(0.,red-.52*green-.48*blue)
            risk=np.quantile(signal,.986)
            ink=np.maximum(0.,signal/risk-.26)
            ink=np.minimum(ink,1.)**1.5
            line=ink.sum(axis=1)
            top=np.searchsorted(line.cumsum(),.04*ink.sum())
            basis=ink[top-6:top+84]
            x=float((basis.sum(axis=0)*xvec).sum()/basis.sum())
            y=float((basis.sum(axis=1)*yvec[top-6:top+84]).sum()/basis.sum())
            track.append([x,y])
        traj=np.array(track)
        dist=np.linalg.norm(np.diff(traj,axis=0),axis=1)
        measures['beam_pixels']={'start_frame':9,'last_frame':60,'largest_step':round(float(max(dist)),3),'median_step':round(float(np.median(dist)),3),'p95_step':round(float(np.quantile(dist,.95)),3)}
        result[name]=measures
        print(name,measures['beam_pixels'],'pitch',measures['pitch']['max_step'],'bank',measures['bank']['max_step'])
        np.savetxt(edit/('beam-'+name+'.csv'),traj,delimiter=',',fmt='%.3f')
    assert result['V3']['bank']['max_step']<.03 and result['V3']['pitch']['max_step']<.01
    return result
if __name__=='__main__':compare_open(root/'Preview/FilmV2/Minagi-FPV-V2.mp4',edit/'open.mp4')

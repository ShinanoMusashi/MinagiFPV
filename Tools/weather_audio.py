"""Cut and level the CC0 stereo field recording. Leaves all previous audio banks intact."""
from pathlib import Path
import numpy as np
import struct,subprocess
root=Path(__file__).resolve().parents[1]
hz=24000
source=root/'SourceArt/Weather/Canopy.wav'
data=subprocess.check_output(['ffmpeg','-v','error','-nostdin','-ss','31.2','-t','43.3','-i',str(source),
    '-af','highpass=f=86,lowpass=f=10200','-ar',str(hz),'-ac','2','-f','f32le','-'])
x=np.frombuffer(data,'<f4').reshape(-1,2).astype('float64')
assert len(x)>43*hz
# Gently limit the four very close isolated splats without losing the quieter canopy.
w=2*hz
x=.21*np.tanh(x/.21)
p=np.linspace(0,np.pi/2,w)[:,None]
loop=x[w:].copy()
loop[-w:]=x[-w:]*np.cos(p)+x[:w]*np.sin(p)
loop*=.061/np.sqrt(np.mean(loop*loop))
pcm=np.rint(loop*32767)
assert np.abs(pcm).max()<32765
with (root/'Content/Flight/Rain.bin').open('wb') as f:
    f.write(struct.pack('<4sII',b'RNS1',hz,len(pcm)))
    pcm.astype('<i2').tofile(f)
print('Rain',len(pcm)/hz,'s at',hz,'Hz, peak',round(float(np.abs(loop).max()),3),'RMS',np.sqrt(np.mean(loop**2)))


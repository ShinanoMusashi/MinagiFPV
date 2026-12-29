"""Pack the original Sound plunge as a one-shot. The runtime only needs Plunge.bin."""
import argparse
import struct
import subprocess
from pathlib import Path

import numpy as np

parser = argparse.ArgumentParser()
parser.add_argument('source', type=Path)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
hz = 24000
raw = subprocess.check_output([
    'ffmpeg', '-v', 'error', '-nostdin', '-i', str(args.source),
    '-af', 'atrim=start=0.033,asetrate=34000,aresample=24000,highpass=f=40,lowpass=f=7100',
    '-t', '3.89', '-ac', '2', '-f', 'f32le', '-'])
a = np.frombuffer(raw, dtype='<f4').reshape(-1, 2).astype(float)
t = np.arange(len(a)) / hz
# Preserve the plunk, bring up the quieter tail with a smooth gain ramp.
def rise(lo, hi):
    x = np.clip((t-lo)/(hi-lo), 0., 1.)
    return x*x*(3.-2.*x)

gain = (1.+20.*rise(.084,.22)+18.*rise(1.6,2.5))*rise(0,.006)*(1.-rise(2.48,3.86))
a = .86*np.tanh(a*gain[:, None]/.70)
assert 3.8*hz < len(a) < 4*hz and .34 < np.max(np.abs(a)) < .87
with (root/'Content/Flight/Plunge.bin').open('wb') as f:
    f.write(struct.pack('<4sII', b'PLG1', hz, len(a)))
    np.rint(32767*a).astype('<i2').tofile(f)
print('Plunge stereo', len(a)/hz, 'sec, pk', np.max(np.abs(a)), 'rms', np.sqrt(np.mean(a*a)))

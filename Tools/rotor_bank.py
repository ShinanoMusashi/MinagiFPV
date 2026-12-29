"""Build the compact rotor bank, 48 kHz mono per voice. No UE plugins needed.

python rotor_bank.py DV8.wav  (ffmpeg -i original.webm -vn -ac 1 -ar 48000 -c:a pcm_s16le DV8.wav)
Source, download and adaptation credits in Content/Flight/RotorCredits.txt
"""
import argparse
from pathlib import Path
import struct
import wave
import numpy as np

RATE = 48000

def portion(start, stop):
    return audio[round(start*RATE):round(stop*RATE)].copy()

def bed(start, stop, overlap, eq):
    x = portion(start, stop)
    # Suppress subsonic camera buffeting. Even out the levels over two tenths of
    # a second, preserving propeller beating and the different ESC overtones.
    f = np.fft.rfftfreq(len(x), 1./RATE)
    x = np.fft.irfft(np.fft.rfft(x)*np.interp(f, *zip(*eq)), n=len(x))
    ticks = np.arange(0, len(x), 840)
    rms = [np.mean(x[max(0,i-5240):i+5240]**2)**.5 for i in ticks]
    x /= np.interp(np.arange(len(x)),ticks,rms)**.84
    # The two overlapping takes cross at constant power. The saved wrap itself
    # lies in the middle of one continuous original take.
    n = round(overlap*RATE)
    a = np.linspace(0, np.pi*.5,n)
    x[:n] = x[-n:]*np.cos(a) + x[:n]*np.sin(a)
    return x[:-n]

def air():
    # Use the broad-band residual of the airborne recording, with its harmonic
    # lines suppressed. Randomise phase to avoid periodic audible pitch ramps.
    x = portion(59,88)
    rng = np.random.default_rng(6599)
    win = np.hanning(2048)
    sp = np.abs(np.fft.rfft(x[:len(x)//2048*2048].reshape(-1,2048)*win))
    s = np.quantile(sp,.24,axis=0)
    s = np.convolve(s,np.hanning(21),'same')
    N=round(3.73*RATE)
    f=np.fft.rfftfreq(N,1./RATE)
    s=np.interp(f,np.fft.rfftfreq(len(win),1./RATE),s)
    s*=np.interp(f,[0,27,90,285,475,930,3300,9000,15000,24000],[0,0,.96,.37,.68,1,2.4,1.3,0,0])
    return np.fft.irfft(np.fft.rfft(rng.standard_normal(N))*s)

def build(dst):
    hover = [(0,0),(51,0),(135,.18),(235,.49),(330,.48),(519,.86),(784,.85),
             (1020,1.26),(1700,1.25),(3100,.76),(8100,.4),(13000,0)]
    lift = [(0,0),(65,0),(245,.54),(390,.7),(760,.95),(1100,1.23),
            (1900,1.45),(3200,.94),(8100,.5),(12000,0)]
    slow = [(0,0),(72,0),(142,.8),(250,1.08),(595,.95),(1220,.94),(3100,.74),(9000,.24),(14500,0)]
    voices = [bed(106.266,108.457,.343,hover),bed(66.58,67.412,.19,lift),
              bed(80.043,80.842,.163,lift),bed(10.485,12.052,.248,slow),air()]
    out = bytearray(b'RTA1')
    for v in voices:
        v-=v.mean()
        v*=.168/np.std(v)
        assert np.max(np.abs(v))<1.0
        out+=struct.pack('<I',len(v))
        out+=np.round(v*32767).astype('<i2').tobytes()
        print(len(v), 'frames, peak %+.2f dB, seam %+.3f RMS'%(20*np.log10(np.max(np.abs(v))),(v[0]-v[-1])/v.std()))
    dst.write_bytes(out)

if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('wav')
    args.add_argument('--output',type=Path,default=Path(__file__).resolve().parents[1]/'Content/Flight/Rotors.bin')
    opts=args.parse_args()
    with wave.open(opts.wav,'rb') as src:
        assert (src.getnchannels(),src.getsampwidth(),src.getframerate())==(1,2,RATE)
        audio=np.frombuffer(src.readframes(src.getnframes()),'<i2')/32768.
        assert len(audio)>110*RATE
    build(opts.output)

"""Compare two Sega-driver captures. Only the bass return is simulated offline."""
from pathlib import Path
from collections import Counter
import sys
import subprocess
import numpy as np
from scipy import signal

RATE = 44100
FRAME = 735
HAT = 394932
work = Path(sys.argv[1])
dest = Path(sys.argv[2])
dest.mkdir(parents=True,exist_ok=True)


def capture(name):
    raw = np.memmap(work / (name+'.raw'), '<i4', 'r').reshape(-1,3,2,FRAME)
    assert np.array_equal(raw[:,:,0],raw[:,:,1])
    keys = [tuple(map(int,line.split()[1:])) for line in (work/(name+'.log')).read_text().splitlines()
            if line.startswith('KEY ')]
    on = np.array([f for f,sa in keys if sa == HAT][:513])
    assert len(on)==513
    assert Counter(sa for f,sa in keys if on[0]<=f<on[-1]) == {
        337544:376,371048:332,376060:96,385004:42,HAT:512}
    return raw[:,:,0], on


def room(channel):
    # Schroeder network. Measure each feedback path against its own delay.
    taps = [(15,1), (21.4,.72), (28.1,-.54), (36.3,.47), (45.7,-.35), (53,.24)]
    ir = np.zeros(3*RATE)
    for i,(ms,weight) in enumerate(taps):
        ir[round(RATE*.001*(ms+channel*(i%3)*1.15))] = weight
    late = np.zeros_like(ir)
    for n in (1187,1277,1423,1559,1699,1847,1999,2131):
        n += channel*32
        points = np.arange(n,len(late),n)
        late[points] += 10**(-3*points/(1.75*RATE))
    for n in (173,293,443,601):
        n += channel*12
        # All-pass impulse, g=.62.
        h = np.zeros(24*n)
        h[0] = -.62
        h[n::n] = (1-.62**2)*.62**np.arange(23)
        late = signal.fftconvolve(late,h)[:len(ir)]
    delay = round(.015*RATE)
    ir[delay:] += late[:-delay]*(1.8/np.linalg.norm(late))
    return signal.sosfilt(signal.butter(2,[90,6500],btype='bandpass',fs=RATE,output='sos'),ir)


def rms(x):
    return np.sqrt(np.mean(x*x))


def encode(name, audio):
    peak = np.max(np.abs(audio))
    print(name, 'peak dBFS',20*np.log10(peak), 'RMS dBFS',20*np.log10(rms(audio)))
    assert peak < .95
    subprocess.run(['ffmpeg','-y','-loglevel','error','-f','f32le','-ar',str(RATE),
                    '-ac','2','-i','pipe:0','-c:a','libmp3lame','-b:a','320k',
                    '-compression_level','0',str(dest/name)],input=audio.astype('<f4').tobytes(),check=True)


original, on = capture('original')
short, revised = capture('short')
print('Loop frames',on[::256], 'hat offsets',Counter(revised-on))
assert max(abs(revised-on))<=1
# Reuse the exact dry pass. Align isolated revised hits to the reference
# VBlank where driver execution falls on opposite sides of a frame.
hats = np.zeros_like(original[:,2])
for a,b in zip(on[:-1],revised[:-1]):
    hats[a:a+8] = short[b:b+8,2]
assert np.diff(on).min()>=8 and np.max(abs(hats[on[:-1]+7,600:]))==0
print('Last nonzero hat ms', np.flatnonzero(hats[on[0]:on[0]+8])[-1]*1000/RATE)
sel = slice(on[0],on[-1])
dry,bass,long_hat = (original[sel,i].flatten()/32768 for i in range(3))
short_hat = hats[sel].flatten()/32768
# The same fixed digital transfer for both takes. No master gain or limiter.
encode('sneaky-original.mp3',np.repeat((dry+bass+long_hat)[:,None],2,axis=1))
wet = np.column_stack([signal.oaconvolve(bass,room(ch))[:len(bass)] for ch in (0,1)])
# Calibrate the return alone to dry bass RMS before the linear crossfade.
trim = rms(bass)/rms(wet)
print('Return calibration',trim)
wet *= trim
mix = (dry+short_hat+.70*bass)[:,None]+.30*wet
encode('sneaky-room-reverb-short-hats-offline-simulation.mp3',mix)

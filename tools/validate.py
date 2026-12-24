"""Validate the compiled mono render on 8 seconds excluded from fitting."""
from pathlib import Path
import tempfile
import subprocess
import sys
import numpy as np
import train

RATE = 44100
def db(p):
    return 10*np.log10(1e-30+p)
def compare(ref, out):
    ref, out = ref[2*RATE:], out[2*RATE:]
    power = lambda x: (x*x).mean()
    corr = np.corrcoef(ref,out)[0,1]
    delta = db(power(out)/power(ref))
    n=8192
    hz = np.fft.rfftfreq(n,1/RATE)
    def spectrum(x):
        blocks=np.lib.stride_tricks.sliding_window_view(x,n)[::n//2]
        return (abs(np.fft.rfft(blocks*np.hanning(n)))**2).sum(axis=0)
    a,b = spectrum(ref),spectrum(out)
    bands = np.array([80,125,250,500,1000,2000,4000,6000,8000])
    band_diff = [db(b[(hz>=l)&(hz<r)].sum()/a[(hz>=l)&(hz<r)].sum()) for l,r in zip(bands,bands[1:])]
    print('r = %.4f, RMS delta = %+.2f dB; bands = '%(corr,delta),np.round(band_diff,2))
    if corr < .85 or abs(delta)>.75 or np.max(np.abs(band_diff))>3:
        raise ValueError('Reference mismatch')

def run(exe, scratch):
    for i, group in enumerate(train.names):
        segment = slice(57*RATE,67*RATE)
        x = train.read(group[0])[segment]
        x.tofile(scratch/'di.raw')
        mics = [train.read(n)[segment] for n in group[1:]]
        for j,y in enumerate(mics):
            print(group[j+1],flush=True)
            out = scratch / ('render%d%d.raw'%(i,j))
            subprocess.run([exe,str(scratch/'di.raw'),str(out),str(i),str(-60*j),str(-60*(1-j)),str(RATE)],check=True)
            compare(y,np.fromfile(out,dtype=np.float32))

if __name__ == '__main__':
    train.root=Path(sys.argv[1])
    with tempfile.TemporaryDirectory() as temp:
        run(sys.argv[2],Path(temp))

"""Identify the two microphone responses, preserving their relative phase."""
from pathlib import Path
import sys
import numpy as np
from numpy.fft import rfft, irfft, rfftfreq
import train

RATE = 44100
SIZE = 32768
TAPS = 2048

def filter_fir(x, w):
    n = 2 ** 18
    k = len(w) - 1
    H = rfft(w, n=n)
    sig = np.pad(x, (k, n))
    out = np.empty_like(x)
    for t in range(0, len(x), n - k):
        block = out[t:t+n-k]
        block[:] = irfft(rfft(sig[t:t+n]) * H)[k:k+len(block)]
    return out

def drive(x, p):
    s = x * 10
    for w, bias, linear in zip(p[:-6].reshape(3, -1), p[-6:-3], p[-3:]):
        z = filter_fir(s, w)
        s = np.tanh(z + bias) - np.tanh(bias) + linear * z
    return s

def frames(x, start):
    # Use only the training interval. Exclude the gaps where DI was gated.
    segment = x[start*RATE:56*RATE]
    return np.lib.stride_tricks.sliding_window_view(segment, SIZE)[::SIZE//2]

def project(z, y, start):
    Z = frames(z, start)
    use = np.std(Z, axis=1) > .27
    window = np.hanning(SIZE)
    X = rfft(Z[use] * window)
    Y = rfft(frames(y, start)[use] * window)
    xx = (abs(X)**2).mean(axis=0)
    yy = (abs(Y)**2).mean(axis=0)
    xy = (Y * X.conj()).mean(axis=0)
    freq = rfftfreq(SIZE, 1/RATE)
    # First estimate complex transfer. Attenuate uncertain out-of-band estimates.
    least_squares = xy / (xx + .001)
    edge = np.hanning(1024)[512:]
    def causal(H):
        h = irfft(H)[:TAPS].copy()
        h[-512:] *= edge
        h[:8] *= np.linspace(0,1,8)
        return h
    h = causal(least_squares)
    # Spectral calibration restores harmonics decorrelated by nonlinear distortion.
    for i in range(3):
        H = rfft(h, n=SIZE)
        yhat = abs(H)**2 * xx
        ratio = np.ones_like(freq)
        for begin, end, radius in [(0,370,9),(370,1300,19),(1300,6000,36),(6000,22051,110)]:
            use = (freq >= begin) & (freq < end)
            ratio[use] = np.sqrt((train.smooth(yy,radius)[use]+1e-10) /
                                 (train.smooth(yhat,radius)[use]+1e-10))
        correction = np.interp(freq,[0,45,90,7600,11500,17500,22050],[0,0,.98,.98,.69,0,0])
        radius = [4.1,1.48,1.2][i]
        G = np.clip(ratio, 1/radius, radius)**correction
        h = causal(H * G)
    h -= h.sum() * np.hanning(TAPS) * (2/(TAPS-1))
    return h.astype('f')

def dump(name, x):
    s = ['inline constexpr float ' + name + '[] = {']
    for i in range(0,len(x),8):
        s.append('    ' + ', '.join(format(float(f), '.8e') + 'f' for f in x[i:i+8]) + ',')
    return '\n'.join(s) + '\n};\n'

def export(folder, filename):
    text = ['// Generated from measured input/output pairs by tools/export.py.\n#pragma once\nnamespace profile {\n']
    for i, names in enumerate(train.names):
        p = np.load(folder / ('triple%d.npz' % i))['p']
        x = train.read(names[0])
        z = drive(x,p)
        text.append(dump('drive'+str(i),p))
        start = [8,14,9][i]
        for j, nm in enumerate(names[1:]):
            y = train.read(nm)
            assert len(y) == len(x)
            h = project(z,y,start)
            pred = filter_fir(z,h)
            sl = slice(RATE*59,RATE*67)
            rms = lambda a: np.sqrt(np.mean(a*a))
            print(nm, 'correlation %.4f, delta %.3f dB' %
                  (np.corrcoef(y[sl],pred[sl])[0,1],20*np.log10(rms(pred[sl])/rms(y[sl]))))
            text.append(dump(('off' if j else 'on')+str(i),h))
    Path(filename).write_text(''.join(text)+'}\n',encoding='ascii',newline='\n')

if __name__ == '__main__':
    train.root = Path(sys.argv[1])
    export(Path(sys.argv[2]), sys.argv[3])

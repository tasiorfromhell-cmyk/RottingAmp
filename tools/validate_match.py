"""Compare Blackstar DI reamped through the VST3 with the actual 5150 mic mix."""
from pathlib import Path
import subprocess
import sys
import tempfile
import numpy as np
import train
from di_match import BLOCK, RATE

BANDS = (80, 125, 250, 500, 1000, 2000, 4000, 6000, 8000)


def band_power(x):
    frames = np.lib.stride_tricks.sliding_window_view(x, BLOCK)[::BLOCK//2]
    psd = np.mean(abs(np.fft.rfft(frames * np.hanning(BLOCK)))**2, axis=0)
    hz = np.fft.rfftfreq(BLOCK, 1/RATE)
    return np.array([psd[(hz >= lo) & (hz < hi)].sum() for lo, hi in zip(BANDS, BANDS[1:])])


def measure(y, ref):
    if len(y) != len(ref) or not np.isfinite(y).all():
        raise ValueError("Invalid output")
    level = 10 * np.log10(np.mean(y**2)/np.mean(ref**2))
    errors = 10 * np.log10(band_power(y)/band_power(ref))
    return level, errors


def compare(host, bundle, scratch):
    # Different performances. Compare average spectra, never waveform correlation.
    source = train.read(train.names[1][0])[55*RATE:69*RATE]
    target = sum(train.read(n)[56*RATE:69*RATE] for n in train.names[0][1:])
    src, dst = scratch/'source.f32', scratch/'render.f32'
    source.tofile(src)
    means = []
    for enabled in (0, 1):
        subprocess.run([host, bundle, src, dst, '0', str(RATE), '128', '1', '5', str(enabled)], check=True)
        result = np.fromfile(dst, dtype='<f4')[RATE:]  # allow 1 s for filter state
        level, errors = measure(result, target)
        means.append(np.abs(errors).mean())
        print('Match %d, RMS %+.3f dB, mean absolute band difference %.3f dB' %
              (enabled, level, means[-1]), np.round(errors, 3))
    if not (means[1] < means[0] and means[1] < .6 and abs(level) < .75):
        raise ValueError("DI Match reference comparison failed")


if __name__ == '__main__':
    train.root = Path(sys.argv[1])
    with tempfile.TemporaryDirectory() as tmp:
        compare(Path(sys.argv[2]).resolve(), Path(sys.argv[3]).resolve(), Path(tmp))

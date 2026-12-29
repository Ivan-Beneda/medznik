"""Turn an original stereo ambience into a self-looping 32 kHz PCM16 asset.

Call for each scene with its licensed source recording. Writes to a new file.
Uses FFmpeg on PATH and NumPy. No microphone, network or metadata copying.
"""
from argparse import ArgumentParser
import hashlib
import io
from pathlib import Path
import subprocess
import wave

import numpy as np


RATE = 32000
# In/out trim (s), crossfade length (s), HP/LP (Hz), side gain, RMS aim (dBFS).
SCENES = {
    'Larch':  (0.50, 0.50, 3.50, 50, 10200, 0.86, -31.0),
    'Shore':  (0.55, 0.95, 4.00, 60, 12300, 0.53, -32.5),
    'Squall': (0.45, 1.55, 5.00, 42, 11600, 0.95, -28.0),
    'Stove':  (0.45, 0.55, 4.00, 67,  8200, 0.73, -33.0),
}


def db(x):
    return 20.0 * np.log10(max(x, 1e-12))


def soften(x):
    """Turn down short close clicks without pumping the entire ambient bed."""
    # 5 ms linked peak analysis, wrapping both the look-ahead and release at the seam.
    block = RATE//200
    if len(x) % block:
        raise ValueError('Expected whole 5 ms blocks')
    peaks = np.max(np.abs(x).reshape(-1, block, 2), axis=(1, 2))
    need = np.maximum(20*np.log10(np.maximum(peaks, 1e-8)) + 18, 0) * 0.75
    reduction = np.zeros_like(need)
    for i in range(-9, 47):
        f = abs(i) / (9.0 if i < 0 else 47.0)
        weight = 1 - f*f*(3-2*f)
        reduction = np.maximum(reduction, weight*np.roll(need, i))
    # Smooth the gain around each block boundary.
    phase = (np.arange(len(x)) + 0.5)/block - 0.5
    scale = np.interp(phase, np.arange(len(peaks)), reduction, period=len(peaks))
    return x * np.power(10, -scale[:,None]/20)


def shape(x, target):
    """Linked stereo soft knee to keep small splashes and iron ticks in scale."""
    x = x - x.mean(axis=0)
    if not np.isfinite(x).all() or x.std() < 1e-6:
        raise ValueError('Missing or invalid programme')
    x = x * (10.0 ** (target / 20) / x.std())
    if target < -32:
        x = soften(x)
        x *= 10.0 ** (target / 20) / x.std()
    peak = np.max(np.abs(x), axis=1, keepdims=True)
    knee, ceiling = 0.27, 0.51
    head = ceiling - knee
    reduced = knee + head * np.tanh((peak - knee) / head)
    x = x * np.where(peak > knee, reduced / np.maximum(peak, 1e-9), 1.0)
    return x


def loop(x, width):
    """Join the take inside the file. The actual wrap is continuous source audio."""
    if width < 2 or width * 3 >= len(x):
        raise ValueError('Crossfade must be shorter than a third of the recording')
    # Link the two channels throughout the transition to preserve the sound image.
    t = np.linspace(0, 1, width)[:, None]
    phase = (t*t*(3-2*t)) * (np.pi / 2)
    blend = x[-width:] * np.cos(phase) + x[:width] * np.sin(phase)
    # A quiet section without a sudden amplitude change makes a better split.
    half = int(round(0.5*RATE))
    middle = len(x) // 2
    region = x[middle-half:middle+half]
    steps = np.diff(region, axis=0)
    k = (np.abs(steps).max(axis=1) + 0.15*np.abs(region[1:]).max(axis=1)).argmin()
    cut = int(middle-half + k + 1)
    result = np.concatenate((x[cut:-width], blend, x[width:cut]))
    if len(result) != len(x)-width:
        raise ValueError('Frame count mismatch')
    return result


def pcm(data, seed):
    rng = np.random.default_rng(seed)
    dither = rng.random(data.shape) - rng.random(data.shape)
    samples = np.rint(data * 32768 + dither)
    if not np.isfinite(samples).all() or np.max(np.abs(samples)) > 32767:
        raise ValueError('Unrepresentable value')
    return samples.astype('<i2').tobytes()


def main():
    parser = ArgumentParser()
    parser.add_argument('scene', choices=SCENES)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--ffmpeg', default='ffmpeg')
    args = parser.parse_args()
    start, tail, seconds, high, low, side_gain, target = SCENES[args.scene]
    with wave.open(str(args.source), 'rb') as src:
        if src.getnchannels() != 2 or src.getframerate() != 48000:
            raise ValueError('Expected 48 kHz stereo WAV')
        expected = round(src.getnframes()*RATE/src.getframerate())
    raw = subprocess.check_output([
        args.ffmpeg, '-nostdin', '-v', 'error', '-i', str(args.source.resolve()),
        '-map', '0:a:0', '-af', f'highpass=f={high},lowpass=f={low},aresample={RATE}',
        '-ac', '2', '-f', 'f32le', 'pipe:1'
    ])
    x = np.frombuffer(raw, '<f4').reshape(-1, 2).astype('float64')
    if len(x) != expected:
        raise ValueError('Resampling length')
    x = x[round(start*RATE):len(x)-round(tail*RATE)]
    mid = x.mean(axis=1, keepdims=True)
    x = mid + side_gain * (x - mid)
    y = shape(loop(x, round(seconds*RATE)), target)
    data = pcm(y, list(SCENES).index(args.scene)+121)
    stream = io.BytesIO()
    with wave.open(stream, 'wb') as out:
        out.setparams((2, 2, RATE, 0, 'NONE', 'not compressed'))
        out.writeframes(data)
    wav = stream.getvalue()
    with args.output.open('xb') as f:
        f.write(wav)
    if args.output.read_bytes() != wav:
        raise IOError('Readback mismatch')
    a = np.frombuffer(data, '<i2').reshape(-1, 2).astype('float64') / 32768
    seam = db(np.abs(a[0]-a[-1]).max())
    typical = db(np.quantile(np.abs(np.diff(a, axis=0)), 0.5))
    if seam > typical + 3 or db(np.abs(a).max()) > -5.7 or abs(db(a.std())-target) > 0.3:
        raise ValueError('Check the seam, peak and RMS for this take')
    digest = hashlib.sha256(wav).hexdigest()
    print(f'{args.scene} {len(a)/RATE:g}s peak {db(np.abs(a).max()):.2f} rms {db(a.std()):.2f}'
          f' seam {seam:.2f} typical {typical:.2f} {digest}')


if __name__ == '__main__':
    main()

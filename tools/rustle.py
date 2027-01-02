"""rustle.py <out.wav>: leaves in the wind, without beginning or end: many small brushes of hiss, more at times"""
import struct, sys, numpy as np
r, n = 22050, 22050 * 6; g = np.random.default_rng(4); f = np.fft.rfftfreq(n, 1 / r)
def band(lo, hi): return np.fft.irfft(np.fft.rfft(g.standard_normal(n)) * np.exp(-(np.log(np.maximum(f, 1) / np.sqrt(lo * hi)) / np.log(hi / lo) * 2)**2), n) # goes round: its end fits its start
out = np.zeros(n)
for lo, hi, many, long in ((1100, 2600, 90, .16), (2200, 5200, 260, .07), (4500, 9000, 300, .035)):
    b = band(lo, hi); b /= b.std(); swell = np.zeros(n); t = np.arange(n) / r
    for at, size in zip(g.uniform(0, 6, many), g.uniform(.2, 1, many)**2): d = (t - at + 3) % 6 - 3; swell += size * np.exp(-(d / long)**2 * np.where(d < 0, 6, 1))
    out += b * swell * (.75 + .25 * np.sin(2 * np.pi * t / 6 + lo))
out = (out / abs(out).max() * 30000).astype('<i2'); data = out.tobytes()
smpl = struct.pack('<9I', 0, 0, 1000000000 // r, 60, 0, 0, 0, 1, 0) + struct.pack('<6I', 0, 0, 0, n - 1, 0, 0) # the game repeats what says so
chunks = b'WAVE' + b'fmt ' + struct.pack('<IHHIIHH', 16, 1, 1, r, r * 2, 2, 16) + b'data' + struct.pack('<I', len(data)) + data + b'smpl' + struct.pack('<I', len(smpl)) + smpl
open(sys.argv[1], 'wb').write(b'RIFF' + struct.pack('<I', len(chunks)) + chunks)

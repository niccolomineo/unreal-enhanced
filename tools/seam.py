"""seam.py <pictures>: makes textures meet themselves without a join where they repeat, and tells how much of one a picture has: 1 = no more than anywhere else in it"""
import sys
import numpy as np
from scipy.ndimage import gaussian_filter1d as blur

def joins(a): # across and down: how far apart its two edges are, against what lies next to each other elsewhere. First from dot to dot, then from strip to strip
    o = []
    for b in (a, a.swapaxes(0, 1)):
        d = np.abs(np.diff(np.concatenate([b, b[:, :1]], 1), axis=1)).mean((0, 2)); q = b.mean(2); w = max(4, q.shape[1] // 16); q = np.concatenate([q[:, -w:], q, q[:, :w]], 1); step = lambda i: np.abs(q[:, i:i+w].mean(1) - q[:, i-w:i].mean(1)).mean()
        o += [d[-1] / max(np.percentile(d[:-1], 90), .3), step(w) / max(np.percentile([step(i) for i in range(2 * w, q.shape[1] - 2 * w + 1, max(w // 2, 1))], 90), .5)]
    return o
def seamless(a): # a: h, w, 3 of 0..255. What is lighter on one side than on the other is shared out, the broad differences over a wide strip and the fine ones over a narrow one
    a = np.asarray(a, float)
    for _ in range(2):
        a = a.swapaxes(0, 1); w = a.shape[1]; x = np.arange(w)
        for k, reach in ((max(w // 20, 4), w * .22), (max(w // 56, 2), w * .08), (2, w / 28), (1, w / 64)):
            l, r = (b.mean(1) + 2 for b in (a[:, :k], a[:, -k:]))
            if k > 2: l, r = (blur(b, k * .8, axis=0, mode='wrap') for b in (l, r))
            d = np.clip(np.log(l / r) / 2, -.7, .7)[:, None]; s = np.clip(1 - x / max(reach, 2), 0, 1); s = (s * s * (3 - 2 * s))[None, :, None]; a = np.clip((a + 2) * np.exp(d * (s[:, ::-1] - s)) - 2, 0, 255)
    return a
if __name__ == '__main__':
    from PIL import Image
    y, x = np.mgrid[:128, :128] / 128; t = np.stack([60 + 90 * x + 20 * np.sin(y * 40 + x * 31)] * 3, -1); assert max(joins(t)) > 3 and max(joins(seamless(t))) < 1.5, (joins(t), joins(seamless(t)))
    for f in sys.argv[1:]: a = np.asarray(Image.open(f).convert('RGB'), float); print('%-40s' % f.split('/')[-1], *('%.1f' % v for v in joins(a)), ' then', *('%.1f' % v for v in joins(seamless(a))))

"""dxt.py <in.png> <out.dds>: a picture with its smaller copies, packed for the graphics card: DXT1 (an eighth of the size), DXT5 (a quarter) if parts are transparent.
Not BC7, which would be finer: the Mac game shows its dark tones wrong"""
import struct, sys
import numpy as np

def tiles(a): h, w = a.shape[:2]; return a.reshape(h // 4, 4, w // 4, 4, -1).swapaxes(1, 2).reshape(-1, 16, a.shape[-1]).astype('f4')
def short(c): q = np.round(np.clip(c, 0, 255) / 255 * [31, 63, 31]).astype('u2'); return q[:, 0] << 11 | q[:, 1] << 5 | q[:, 2], (q / [31, 63, 31] * 255).astype('f4')
STEP = np.array([0, 1, 1/3, 2/3], 'f4') # of the way from the first colour to the second
def colours(B): # B: tiles, 16, 3
    m = B.mean(1, keepdims=True); D = B - m; C = np.einsum('bik,bil->bkl', D, D); v = D[np.arange(len(D)), (D * D).sum(-1).argmax(1)] + 1e-3
    for _ in range(6): v = np.einsum('bkl,bl->bk', C, v) + v * 1e-3; v /= np.linalg.norm(v, axis=1, keepdims=True) + 1e-12
    t = np.einsum('bik,bk->bi', D, v); a, b = m[:, 0] + v * t.max(1)[:, None], m[:, 0] + v * t.min(1)[:, None]; best = None
    for _ in range(3):
        p, e = short(a); q, f = short(b); s = p < q; p[s], q[s] = q[s], p[s]; e[s], f[s] = f[s], e[s].copy() # the larger number first: that means four colours
        i = ((B[:, :, None] - (e[:, None] + STEP[:, None] * (f - e)[:, None])[:, None])**2).sum(-1).argmin(-1); i[p == q] = 0; x = STEP[i]; err = ((e[:, None] + x[..., None] * (f - e)[:, None] - B)**2).sum((1, 2))
        if best is None: best = [err, p, q, i]
        else:
            k = err < best[0]
            for o, n in zip(best, (err, p, q, i)): o[k] = n[k]
        aa, bb, ab = ((1 - x)**2).sum(1), (x * x).sum(1), (x * (1 - x)).sum(1); d = aa * bb - ab * ab; ok = (d > 1e-3)[:, None]; d[d <= 1e-3] = 1 # the ends that fit these steps best
        u, y = np.einsum('bi,bik->bk', 1 - x, B), np.einsum('bi,bik->bk', x, B); a, b = np.where(ok, (bb[:, None] * u - ab[:, None] * y) / d[:, None], e), np.where(ok, (aa[:, None] * y - ab[:, None] * u) / d[:, None], f)
    _, p, q, i = best; r = np.zeros(len(B), [('a', '<u2'), ('b', '<u2'), ('i', '<u4')]); r['a'], r['b'] = p, q; r['i'] = (i.astype('u4') << (2 * np.arange(16, dtype='u4'))).sum(1); return r
def cover(A): # A: tiles, 16
    hi, lo = A.max(1), A.min(1); same = hi == lo; i = np.round((hi[:, None] - A) / np.maximum(hi - lo, 1)[:, None] * 7).astype('u8'); i = np.array([0, 2, 3, 4, 5, 6, 7, 1], 'u8')[i]; i[same] = 0
    return (hi.astype('u8') | lo.astype('u8') << np.uint64(8) | (i << (np.uint64(16) + np.uint64(3) * np.arange(16, dtype='u8'))).sum(1, dtype='u8')).astype('<u8')
def thick(f, full): # the smaller copies of what has holes would lose ever more of it: as much as in the whole picture stays above a half
    lo, hi = 1, 8
    for _ in range(12): s = (lo + hi)/2; lo, hi = (s, hi) if (f[..., 3]*s > 127.5).mean() < full else (lo, s)
    g = f.copy(); g[..., 3] = np.minimum(g[..., 3]*lo, 255); return g
def dds(path, a, holes=False): # a: h, w, 3 or 4 bytes, both sides powers of two. holes: it is drawn or not, nothing in between
    full = (a[..., 3] > 127).mean() if holes else 0; clear = a.shape[-1] == 4 and a[..., 3].min() < 255; h, w = a.shape[:2]; data, n, f = b'', 0, a.astype('f4')
    while True:
        hh, ww = f.shape[:2]; g = thick(f, full) if holes and n else f; B = tiles((np.pad(g, ((0, -hh % 4), (0, -ww % 4), (0, 0)), 'edge') + 0.5).astype('u1')); c = colours(B[..., :3]); n += 1
        if clear: r = np.zeros(len(c), [('a', '<u8'), ('c', c.dtype)]); r['a'] = cover(B[..., 3]); r['c'] = c; c = r
        data += c.tobytes()
        if hh == ww == 1: break
        if holes: f = f.copy(); f[..., :3] *= f[..., 3:] # what is not there has no colour to give
        if hh > 1: f = (f[::2] + f[1::2]) / 2
        if ww > 1: f = (f[:, ::2] + f[:, 1::2]) / 2
        if holes: f[..., :3] /= np.maximum(f[..., 3:], 1e-3)
    open(path, 'wb').write(struct.pack('<4s7I44x', b'DDS ', 124, 0xA1007, h, w, h * w // (1 if clear else 2), 0, n) + struct.pack('<2I4s5I', 32, 4, b'DXT5' if clear else b'DXT1', 0, 0, 0, 0, 0) + struct.pack('<5I', 0x401008, 0, 0, 0, 0) + data)
if __name__ == '__main__':
    from PIL import Image
    a = Image.open(sys.argv[1]).convert('RGBA'); a = np.asarray(a); dds(sys.argv[2], a); print(a.shape, 'mean error', np.abs(np.asarray(Image.open(sys.argv[2]).convert('RGBA')).astype(int) - a).mean((0, 1)).round(2), 'of 255')

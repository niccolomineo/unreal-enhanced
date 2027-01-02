"""grounds.py <folder> <pieces.txt>: where two grounds of the game meet, pictures with a quarter, a half and three quarters of the second in the first"""
import os, sys, numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
from upkg import Package
import dxt
GAME = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/home/Library/Application Support/Unreal/Textures/'; packages = {}
def ground(name):
    p, n = name.split('.'); p = packages.setdefault(p, None) or packages.setdefault(p + '!', Package(GAME + p + '.utx')); a, c = p.skin(n); return c[a].astype(float)
def fit(a, w, h, n): # n repeats of it in that size
    return np.tile(np.asarray(Image.fromarray(a.astype('u1')).resize((w // n, h // n), Image.Resampling.LANCZOS)).astype(float), (n, n, 1))
def soft(a, s): return gaussian_filter(a, s, mode='wrap')
def even(a): return (a.argsort(None).argsort() / a.size).reshape(a.shape) # as much of every height
def whole(a, b, n, seed=3):
    h, w = [max(x, min(y * n, 512)) for x, y in zip(a.shape[:2], b.shape[:2])]; n = 2 ** round(np.log2(n)); a, b = fit(a, w, h, 1), fit(b, w, h, n); r = np.random.default_rng(seed).standard_normal((4, h, w)); z = lambda x: (x - x.mean()) / x.std()
    high = lambda c: z(soft(c.mean(-1), w / 200) - soft(c.mean(-1), w / 25)) # its own ups and downs: the lower parts of one are covered first
    m = even(z(soft(r[0], w / 16)) + .7 * z(soft(r[1], w / 40)) + .3 * z(soft(r[2], w / 130)) + .45 * (high(b) - high(a)))
    for part in (.25, .5, .75):
        on = np.clip((m - (1 - part)) * 14 + .5, 0, 1)[..., None]; rim = 1 - .22 * np.clip(soft(on[..., 0], w / 110) - on[..., 0], 0, 1)[..., None] * 2 # a little shade beside what lies on top
        yield (a * rim * (1 - on) + b * on).clip(0, 255).astype('u1')
if __name__ == '__main__':
    lines = open(sys.argv[2]).read().split('\n'); used = {g.split(',')[0] for l in lines if l[:3] == 'lod' for g in l.split()[1:]}; made = {}
    for l in lines:
        f = l.split()
        if f and f[0] == 'mix' and f[1] in used:
            if f[2:5] != made.get('of'): made = {'of': f[2:5], 'all': list(whole(ground(f[2]), ground(f[3]), int(f[4])))}
            dxt.dds('%s/%s.dds' % (sys.argv[1], f[1]), made['all'][int(f[5]) - 1])

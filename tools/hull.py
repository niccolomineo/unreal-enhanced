# Hull: the ship's plates as a texture that repeats every 1280 units; after hull() in the engine's shader
import sys, numpy as np
from PIL import Image
n, units = 1024, 1280.0
rng = np.random.default_rng(7)
Y, X = np.mgrid[0:n, 0:n] * units / n
def noise(w, h):  # repeats; w, h: size of its cells in units
    a, b = max(1, round(units / w)), max(1, round(units / h)); g = rng.uniform(-1, 1, (b, a))
    u, v = X * a / units, Y * b / units; i, j = u.astype(int), v.astype(int); u, v = u - i, v - j; u, v = u*u*(3-2*u), v*v*(3-2*v)
    return (g[j % b, i % a]*(1-u) + g[j % b, (i+1) % a]*u)*(1-v) + (g[(j+1) % b, i % a]*(1-u) + g[(j+1) % b, (i+1) % a]*u)*v
def smooth(a, b, x): x = np.clip((x - a) / (b - a), 0, 1); return x*x*(3-2*x)
edge, along, chance = np.full((n, n), 1e3), np.zeros((n, n)), np.zeros((n, n))
def plate(x0, y0, w, h):
    x, y = (X - x0) % units, Y - y0; m = (x < w) & (y >= 0) & (y < h)
    dx, dy = np.minimum(x, w - x)[m], np.minimum(y, h - y)[m]
    edge[m], along[m], chance[m] = np.minimum(dx, dy), np.where(dx < dy, y[m], x[m]), rng.random()
for row in range(8):
    count = rng.integers(4, 8); w = units / count; shift = rng.random() * w
    for k in range(count):
        x0, y0, cut = (shift + k*w) % units, row*160.0, .3 + .1*rng.integers(0, 4)
        c = rng.random()
        if c < .4: plate(x0, y0, w, 160)
        elif c < .7: plate(x0, y0, w*cut, 160); plate((x0 + w*cut) % units, y0, w*(1-cut), 160)
        else: plate(x0, y0, w, 160*cut); plate(x0, y0 + 160*cut, w, 160*(1-cut))
grain = lambda s: .6*noise(s, s) + .5*noise(s/2, s/2)
patches = noise(83, 83) + .55*noise(29, 29) + .3*grain(7)
rust = smooth(.05, .75, patches + .45*smooth(16, 0, -edge + 16)*(edge < 16) - .25*chance)
runs = noise(5.5, 150) + .5*noise(2.5, 60)
rivet = (edge < 11) & (chance > .25); r = np.hypot(edge - 8, ((along/15) % 1 - .5)*15); head = smooth(-2.4, -1.2, -r)*rivet
c = np.array([.09, .07, .055])
m = c * (np.array([2., 2.08, 2.2])*(1-chance[..., None]) + np.array([2.4, 2.3, 2.15])*chance[..., None]) + np.array([.018, .02, .022])
k = (rust*.8)[..., None]; m = m*(1-k) + (np.array([.135, .058, .026])*(.75 + .5*grain(3))[..., None] + c*.35)*k
m *= (1 - .4*smooth(.15, .8, runs)*(.4 + .6*smooth(-.2, .4, patches)))[..., None]
k = (smooth(-6.5, -2.4, -edge)*smooth(0, .55, grain(9) + .4*grain(3))*(1 - .6*rust)*.75)[..., None]; m = m*(1-k) + np.array([.33, .31, .28])*k
m *= (1 - .55*smooth(-3, -1, -edge))[..., None] * (1 + .35*head)[..., None]
mean = m.mean((0, 1)); t = np.clip(.40 * (mean/mean.max()) * (m/mean)**1.45, 0, 1)  # the engine softens contrast: see Light::Ink
print('looks %.3f %.3f %.3f' % tuple(mean), 'texture %.3f %.3f %.3f' % tuple(t.mean((0, 1))))
Image.fromarray((t*255).astype('uint8')).save(sys.argv[1])

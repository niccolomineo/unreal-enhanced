# water.py: the lakes and the falls, from what exw.sh wrote: models and textures into src/EnhancedLake, what stands where into EnhancedLakes.uc
import numpy as np, os, shutil, math
from PIL import Image
from scipy.ndimage import gaussian_filter, distance_transform_edt, map_coordinates
src = 'src/EnhancedLake/'
for d in ('Classes', 'Models', 'Textures'): shutil.rmtree(src+d, ignore_errors=True); os.makedirs(src+d)
rng = np.random.default_rng(3); execs = []; bits = []
expose = lambda l: l*6.8/(1 + 2.04*l.max(-1, keepdims=True))
ink = lambda seen: np.clip(seen, 0, 1)**1.7  # that engine shows it ^ (1 / 1.7)
SUN = np.array([.5, .265, .12])
def save(name, a, extra=''):
    Image.fromarray((np.clip(a, 0, 1)*255 + .5).astype('uint8')).save(src+'Textures/%s.png' % name)
    execs.append('#exec TEXTURE IMPORT NAME=%s FILE="../EnhancedLake/Textures/%s.png" MIPS=ON LODSET=LODSET_None%s' % (name, name, extra))
def model(name, points, normals, uv, faces, texture, flags, lod=None):  # y and z change places in these files, textures stand on their head, faces turn the other way
    with open(src+'Models/%s.obj' % name, 'w') as f:
        for p in points: f.write('v %.3f %.3f %.3f\n' % (p[0], p[2], p[1]))
        for t in uv: f.write('vt %.5f %.5f\n' % (t[0], 1 - t[1]))
        for n in normals: f.write('vn %.4f %.4f %.4f\n' % (n[0], n[2], n[1]))
        f.write('g Group0\nusemtl 0\n')
        for a, b, c in faces: f.write('f %d/%d/%d %d/%d/%d %d/%d/%d\n' % (c+1, c+1, c+1, b+1, b+1, b+1, a+1, a+1, a+1))
    execs.append('#exec MESH MODELIMPORT STATICMESH MODELFILE="../EnhancedLake/Models/%s.obj" NAME=%s' % (name, name))
    execs.append('#exec MESHMAP SETTEXTURE MESHMAP=%s NUM=0 TEXTURE=%s' % (name, texture))
    execs.append('#exec STATICMESH GROUP NAME=%s INDEX=0 FLAGS="%s" TEX=0 SMOOTH=0' % (name, flags))
def lattice(rows, columns, at=0): # faces of a grid of points, row after row
    i = np.arange(rows*(columns+1)).reshape(rows, columns+1)[:, :-1].ravel() + at; w = columns + 1
    return np.concatenate([np.stack([i, i+1, i+w+1], 1), np.stack([i, i+w+1, i+w], 1)])
def periodic(w, h, cells, seed): # smooth noise that repeats; cells across and down; -1..1
    g = np.random.default_rng(seed).uniform(-1, 1, (cells[1], cells[0])); y, x = np.mgrid[0:h, 0:w]; u, v = x*cells[0]/w, y*cells[1]/h; i, j = u.astype(int), v.astype(int); u, v = u-i, v-j; u, v = u*u*(3-2*u), v*v*(3-2*v)
    a, b = (i+1) % cells[0], (j+1) % cells[1]
    return (g[j, i]*(1-u) + g[j, a]*u)*(1-v) + (g[b, i]*(1-u) + g[b, a]*u)*v
smooth = lambda a, b, x: (lambda t: t*t*(3-2*t))(np.clip((x-a)/(b-a), 0, 1))

# ---- ripples: two squares that repeat, short waves and a long swell; they slide over each other. What they mirror is looked up by where the mirrored ray goes
T = 512
def waves(seed, low, high, steep): # heights; the engine works out by itself which way a face looks
    r = np.random.default_rng(seed); k = []
    while len(k) < 26:
        a, b = r.integers(-high, high+1, 2)
        if low <= math.hypot(a, b) <= high: k.append((a, b, r.uniform(0, 6.283), 1/math.hypot(a, b)))
    steep /= math.sqrt(sum((w*w*(a*a + b*b))/2 for a, b, f, w in k))
    return lambda x, y, top: sum(steep*w*T/6.28318*np.sin((a*x + b*y)*6.28318/T + f) for a, b, f, w in k if math.hypot(a, b) <= top)
for name, n, height in (('RippleA', 24, waves(1, 3, 9, .09)), ('RippleB', 12, waves(2, 1, 4, .06))):
    for l, m in (('a', n), ('b', 8), ('c', 2)):
        y, x = np.mgrid[0:m+1, 0:m+1]*T/m - T/2; z = height(x, y, m/2.6)*(l != 'c') + 0*x
        model(name + l, np.stack([x, y, z], -1).reshape(-1, 3), np.tile([0, 0, 1.], (x.size, 1)), np.stack([x/T, y/T], -1).reshape(-1, 2), lattice(m, m), 'Mirror1320', 'Translucent,Unlit,TwoSided')
    execs += ['#exec STATICMESH LOD NAME=%sa BIAS=%.4f LODMESH=%s%s' % (name, 800/d, name, l) for l, d in (('b', 900), ('c', 3200))]
    y, x = np.mgrid[0:64, 0:64]*8.; h = height(x, y, 99); print(name, 'height', h.min().round(1), h.max().round(1))

# ---- the lakes
facts = {n: list(map(float, l.split())) for n in (1320, 6270) for l in [open('out/lake%d.txt' % n).readline()]}
boxes = {}
for l in open('out/seen.txt'):
    f = l.split()
    if f[0] != 'see': break
    boxes[f[1]] = list(map(float, f[2:8]))
origin = {f[1]: list(map(float, f[2:5])) for f in map(str.split, open('out/pieces.txt')) if f[0] == 'piece'}
def shore(z): # where our rock meets the water: pieces of line, with the side the water is on
    out = []
    for name, b in boxes.items():
        if name[:4] != 'Rock' or not b[2] < z < b[5]: continue
        v, f = [], []
        for l in open('out/Models/%sa.obj' % name):
            if l[:2] == 'v ': v.append(l.split()[1:])
            elif l[:2] == 'f ': f.append([int(c.split('/')[0]) - 1 for c in l.split()[1:]])
        v = np.array(v, float)[:, [0, 2, 1]] + origin[name]; f = np.array(f); h = v[f][:, :, 2] - z
        t = v[f][(h.min(1) < 0) & (h.max(1) > 0)]
        for a in t:
            p = [a[i] + (a[j] - a[i])*((z - a[i][2])/(a[j][2] - a[i][2])) for i, j in ((0, 1), (1, 2), (2, 0)) if (a[i][2] - z)*(a[j][2] - z) < 0]
            if len(p) == 2 and np.hypot(*(p[1]-p[0])[:2]) > .5: out.append((p[0][:2], p[1][:2]))
    return np.array(out)
for which, (n, head) in enumerate(facts.items()):
    z, x0, y0, step, nx, ny = head[0], head[1], head[2], head[3], int(head[4]), int(head[5])
    a = np.loadtxt('out/lake%d.txt' % n, skiprows=1).reshape(ny, nx, 5); wet = a[:, :, 0] >= 0; far, near = distance_transform_edt(~wet, return_indices=True); a = a[near[0], near[1]]  # beyond the bank as at the bank
    deep = gaussian_filter(a[:, :, 0], 1.0); around = np.stack([gaussian_filter(a[:, :, 1+k], 4) for k in range(3)], -1); sun = gaussian_filter(a[:, :, 4], 9/step*8)[..., None]
    grey = (around @ [.25, .5, .25])[..., None]; light = (around*.6 + grey*.4)*[1.3, 1.6, 1.3] + (SUN*.4 + (SUN @ [.3, .6, .1])*.6)*sun*.3
    water = expose(light*[.02, .088, .092]); thick = .12 + .8*(1 - np.exp(-np.maximum(deep, 0)/110))
    size = 256 if n == 1320 else 1024
    both = np.concatenate([ink(water), thick[..., None]], -1); yy, xx = np.mgrid[0:size, 0:size]; at = [(yy+.5)/size*ny - .5, (xx+.5)/size*nx - .5]
    save('Body%d' % n, np.stack([map_coordinates(both[..., k], at, order=1, mode='nearest') for k in range(4)], -1))
    print('lake', n, 'water looks', water[wet].mean(0).round(3), 'covers', thick[wet].mean().round(2))
    # its body: cells of 64 wherever there is water, and a little under the banks
    c = int(64/step); grown = far*step < 56; gy, gx = ny//c, nx//c; cell = grown[:gy*c, :gx*c].reshape(gy, c, gx, c).any((1, 3)); big = {}
    for j in range(gy):
        i = 0
        while i < gx:
            if not cell[j, i]: i += 1; continue
            e = i
            while e < gx and cell[j, e] and e//16 == i//16: e += 1
            big.setdefault((i//16, j//16), []).append((i, e, j)); i = e
    for (I, J), runs in big.items():
        mid = np.array([x0 + (I+.5)*1024, y0 + (J+.5)*1024, z]); P, F = [], []
        for i, e, j in runs:
            k = len(P); P += [(x0 + q*64, y0 + r*64, z) for q, r in ((i, j), (e, j), (e, j+1), (i, j+1))]; F += [(k, k+1, k+2), (k, k+2, k+3)]
        P = np.array(P, float); name = 'Body%d_%d_%d' % (n, I, J)
        model(name, P - mid, np.tile([0, 0, 1.], (len(P), 1)), np.stack([(P[:, 0]-x0)/(nx*step), (P[:, 1]-y0)/(ny*step)], 1), F, 'Body%d' % n, 'AlphaBlend,Unlit,TwoSided'); bits.append((name, mid, (0, 0, 0), 0, which))
    # ripples over it
    k = 0
    for J in range(-1, int(ny*step//T) + 2):
        for I in range(-1, int(nx*step//T) + 2):
            lo = [int(max(((q - .55)*T)//step, 0)) for q in (I, J)]; hi = [int(max(((q + 1.05 - .5)*T + T*.5)//step, 0)) for q in (I, J)]
            if wet[lo[1]:hi[1], lo[0]:hi[0]].any():
                k += 1
                for m, kind in (('RippleAa', 1), ('RippleBa', 2)): bits.append((m, np.array([x0 + I*T, y0 + J*T, z + 1 + .5*kind]), (0, 0, 0), kind, which + (which == 1 and y0 + J*T > -11500))) # the arm of the lake has other surroundings
    # foam along the banks
    lines = shore(z); ribbon = {}; wide = 30 if n == 1320 else 44; ends = {}; key = lambda p: (round(p[0]/3), round(p[1]/3)) # chained into long lines, so that the foam runs along without a seam
    for i, (p, q) in enumerate(lines): ends.setdefault(key(p), []).append((i, 1)); ends.setdefault(key(q), []).append((i, 0))
    def after(p): # the next piece that starts here, and its other end
        x, y = key(p)
        for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (-1, -1), (1, -1), (-1, 1)):
            for i, e in ends.get((x+dx, y+dy), ()):
                if i not in used: used.add(i); return lines[i][e]
    used = set(); runs = []
    for i, (p, q) in enumerate(lines):
        if i in used: continue
        used.add(i); run = [p, q]
        while (r := after(run[-1])) is not None: run.append(r)
        while (r := after(run[0])) is not None: run.insert(0, r)
        runs.append(np.array(run))
    def deep_at(m): X, Y = (m - [x0, y0])/step; return a[int(Y), int(X), 0] if 0 <= int(Y) < ny and 0 <= int(X) < nx and wet[int(Y), int(X)] else -1
    for run in runs:
        d = np.r_[0, np.cumsum(np.hypot(*np.diff(run, axis=0).T))]
        if d[-1] < 40: continue
        t = np.linspace(0, d[-1], max(int(d[-1]/24), 2) + 1); line = np.stack([np.interp(t, d, run[:, k]) for k in (0, 1)], -1); ring = np.hypot(*(run[0] - run[-1])) < 12
        ease = gaussian_filter(line, (1.2, 0), mode='wrap' if ring else 'nearest'); way = np.gradient(gaussian_filter(line, (3, 0), mode='wrap' if ring else 'nearest'), axis=0); side = np.stack([-way[:, 1], way[:, 0]], -1)/np.maximum(np.hypot(*way.T), 1e-6)[:, None]
        votes = sum(np.sign(deep_at(m + s*26) - deep_at(m - s*26)) for m, s in zip(ease, side)); side = side if votes >= 0 else -side
        for i in range(len(t) - 1):
            m = (ease[i] + ease[i+1])/2 + side[i]*26
            if deep_at(m) > 20: ribbon.setdefault((int((m[0]-x0)//1024), int((m[1]-y0)//1024)), []).append([(ease[j], side[j], t[j]) for j in (i, i+1)])
    for (I, J), list_ in ribbon.items():
        mid = np.array([x0 + (I+.5)*1024, y0 + (J+.5)*1024, z + 3]); P, U, F = [], [], []
        for (p, s, u), (q, r, v) in list_:
            k = len(P); P += [(*(p-s*5), 0), (*(q-r*5), 0), (*(q+r*wide), 0), (*(p+s*wide), 0)]; U += [(u/128, .02), (v/128, .02), (v/128, .98), (u/128, .98)]; F += [(k, k+1, k+2), (k, k+2, k+3)]
        P = np.array(P); M = P[:, :2].mean(0); Y, X = np.clip(((M - [x0, y0])/step).astype(int)[::-1], 0, [ny-1, nx-1]); P[:, :2] -= mid[:2]; name = 'Foam%d_%d_%d' % (n, I, J)
        tone = ink(expose((around[Y, X] + SUN*sun[Y, X]*.6)*.55))*.7
        model(name, P, np.tile([0, 0, 1.], (len(P), 1)), U, F, 'Foam', 'Translucent,Unlit,TwoSided'); bits.append((name, mid, tone, 3, which))
    print('  bodies', len(big), 'ripples', k, 'banks', len(ribbon), 'with', sum(map(len, ribbon.values())), 'pieces of', len(lines), 'in', len(runs))

# ---- what the lakes mirror: by where the mirrored ray goes, seen from above; the nearer to the rim, the flatter one looks and the more it mirrors
n = 1024; y, x = np.mgrid[0:n, 0:n]; u, v = (x+.5)/n*2 - 1, (y+.5)/n*2 - 1; r = np.minimum(np.hypot(u, v), .9999); up = np.sqrt(1 - r*r)
glance = .02 + .98*(1 - up)**5; glance = np.minimum(glance, .62)
for k in (*facts, 6271):
    if os.path.exists('art/Around%d.png' % k): seen = np.asarray(Image.open('art/Around%d.png' % k).convert('RGB').resize((n, n)), float)/255 # env.sh
    else: seen = np.stack([.25 + .15*up, .32 + .15*up, .38 + .2*up], -1)
    save('Mirror%d' % k, ink(seen)*glance[..., None]*.5) # half from each of the two layers
below = smooth(.62, .8, r); save('MirrorUnder', np.stack([.02 + .25*(1-below), .10 + .42*(1-below), .12 + .5*(1-below)], -1)*.5) # from underneath: the world above in a round window, the deep around it

# ---- foam: along the banks, and in patches where a fall lands
def bubbles(w, h, seed, cells):
    a = sum(k*(1 - np.abs(periodic(w, h, (c*cells[0], c*cells[1]), seed+c)) * 2.2) for c, k in ((4, .5), (9, .35), (19, .25))); return np.clip(a, 0, 1.2)
w, h = 256, 64; yy = (np.mgrid[0:h, 0:w][0]+.5)/h
f = bubbles(w, h, 11, (2, 1))*np.clip(1.25 - yy*1.25 + .35*periodic(w, h, (7, 2), 5), 0, 1)**1.6 * smooth(0, .06, yy)*smooth(1, .85, yy)
save('Foam', np.repeat(f[..., None], 3, -1)*.85)
yy, xx = np.mgrid[0:128, 0:128]/63.5 - 1; d = np.hypot(xx, yy); f = bubbles(128, 128, 21, (1, 1))*smooth(1, .25, d + .25*periodic(128, 128, (5, 5), 8)); save('Patch', np.repeat(f[..., None], 3, -1)*.8)
p = np.array([(-64, -64, 0), (64, -64, 0), (64, 64, 0), (-64, 64, 0)], float); model('Patch0', p, np.tile([0, 0, 1.], (4, 1)), p[:, :2]/128 + .5, [(0, 1, 2), (0, 2, 3)], 'Patch', 'Translucent,Unlit,TwoSided')
f = smooth(.06, 0, np.abs(d - .86)) *.5 + smooth(.05, 0, np.abs(d - .68))*.22; save('Ring', np.repeat(f[..., None], 3, -1)*.5)
model('Ring0', p, np.tile([0, 0, 1.], (4, 1)), p[:, :2]/128 + .5, [(0, 1, 2), (0, 2, 3)], 'Ring', 'Translucent,Unlit,TwoSided')
for k in range(3):
    f = np.clip(1 - d*d, 0, 1)**2*np.clip(.42 + .5*periodic(128, 128, (4, 4), 31+k) + .28*periodic(128, 128, (9, 9), 41+k) + .14*periodic(128, 128, (19, 19), 51+k), 0, 1); save('Mist%d' % k, np.stack([f*.92, f*.96, f], -1))
f = np.zeros((128, 128))
for k in range(170): # drops thrown up
    a, l = rng.uniform(0, 6.283), rng.uniform(0, .9)**.8; c = (xx - l*math.cos(a))**2 + (yy - l*math.sin(a))**2; f = np.maximum(f, np.exp(-c*rng.uniform(900, 4200))*(1 - l*.7))
save('Drops', np.repeat(f[..., None], 3, -1))

f = np.exp(-d*d*7); save('Mote', np.repeat(f[:, :, None], 3, -1)[::4, ::4])
# the fall as the lake shows it: a strip from its foot towards whoever looks, in eight pictures that follow each other, broken up by the ripples
yy, xx = np.mgrid[0:128, 0:256]; u, v = (xx+.5)/256, (yy+.5)/64 - 1 # along, across
for k in range(8):
    q = k/8; roll = lambda n, s: periodic(256, 128, n, s)
    bend = .5*np.sin(6.283*(9*u**1.6 - q) + 2*v)*roll((7, 2), 91) + .35*np.sin(6.283*(21*u**1.6 - 2*q) - 3*v)*roll((13, 3), 92); edge = np.abs(v + bend*(.25 + .5*u))
    f = smooth(.95, .45, edge)*(.55 + .45*np.sin(6.283*(15*u**1.6 - q) + 4*roll((5, 3), 93)))*(.7 + .3*roll((4, 40), 94))*(1-u)**1.3*smooth(0, .02, u); save('Streak%d' % k, np.repeat(f[..., None], 3, -1)*.5)
r, c = np.mgrid[0:13, 0:3]; r = r/12; model('Streak', np.stack([r, (c/2 - .5)*(1 - .93*r), 0*r], -1).reshape(-1, 3)*64, np.tile([0, 0, 1.], (39, 1)), np.stack([r, c/2], -1).reshape(-1, 2), lattice(12, 2), 'Streak0', 'Translucent,Unlit,TwoSided')
# light that falls into the lake in shafts; the surface from below
u, v = (xx+.5)/256, (yy+.5)/128
f = np.clip(.5 + .8*periodic(256, 128, (9, 1), 95) + .5*periodic(256, 128, (23, 1), 96), 0, 1)*smooth(0, .35, u)*smooth(1, .65, u)*smooth(0, .05, v)*(1-v)**1.2; save('Shaft', np.repeat(f[..., None], 3, -1)*[.5, .9, .8])
p = np.array([(0, -64, 0), (0, 64, 0), (0, 64, -128), (0, -64, -128)], float); model('Shaft0', p, np.tile([1., 0, 0], (4, 1)), np.array([(0, 0), (1, 0), (1, 1), (0, 1)], float), [(0, 1, 2), (0, 2, 3)], 'Shaft', 'Translucent,Unlit,TwoSided')
save('BodyUnder', np.tile([*ink(np.array([.05, .19, .19])), .8], (8, 8, 1)))
# murky water: shells around whoever dives, each a little see-through. The Mac renderer knows no distance fog
save('Murk', np.tile([*ink(np.array([.03, .17, .17])), .21], (8, 8, 1))); P, F = [], []
for R in np.geomspace(170, 2300, 9):
    a, b = np.meshgrid(np.linspace(0, 6.28318, 15), np.linspace(-1.5708, 1.5708, 9)); a = a + R; F += [f for f in lattice(8, 14, len(P))]; P += [*np.stack([R*np.cos(b)*np.cos(a), R*np.cos(b)*np.sin(a), R*np.sin(b)], -1).reshape(-1, 3)]
P = np.array(P); model('Murk0', P, P/np.linalg.norm(P, axis=1, keepdims=True), P[:, :2]*0 + .5, F, 'Murk', 'AlphaBlend,Unlit,TwoSided')

# ---- the falls. Their texture is drawn along the time of the fall, so it stretches as the water speeds up. Water comes down in comets: a dense head, a trail that thins out
w, h, span = 512, 1024, 1.5; yy, xx = np.mgrid[0:h, 0:w]; u, t = (xx+.5)/w, (yy+.5)/h; clumps = 0; weight = .62
for i, (across, along) in enumerate(((10, 6), (21, 10), (43, 17))):
    sway = u*across + .25*periodic(w, h, (6, 5), 60+i); col = np.floor(sway).astype(int); g = np.random.default_rng(70+i); start, strong = g.uniform(0, 1, across+2), g.uniform(.45, 1, (along, across+2))
    def comet(c): a = (-t*along + start[c % (across+2)]*along); f = a % 1; return f*smooth(1, .86, f)*strong[np.floor(a).astype(int) % along, c % (across+2)]
    f = sway - col; other = np.where(f < .5, col-1, col+1); k = np.abs(f - .5)**2*2; clumps = clumps + weight*(comet(col)*(1-k) + comet(other)*k); weight *= .6
strands = periodic(w, h, (27, 13), 81) + .7*periodic(w, h, (73, 31), 82); edge = np.abs(u*2 - 1)
ragged = smooth(1, .62, edge + .22*periodic(w, h, (9, 8), 83)); thin = .02 + .4*edge**3
cover = smooth(thin - .12, thin + .55, clumps + strands*.3)*ragged; shape = np.clip(.45 + .75*clumps + .25*strands, .25, 1.15)/1.15
save('Fall', np.concatenate([np.repeat(ink(shape)[..., None], 3, -1)*[.9, .98, 1], cover[..., None]*.92], -1))
feet = []
for which, l in enumerate(open('out/falls.txt')):
    f = l.split()[1:]; tx, ty, high, low, width, ox, oy = map(float, f[:7]); lights = np.array([list(map(float, c.split(','))) for c in f[7:]]); out, side = np.array([ox, oy, 0]), np.array([-oy, ox, 0]); tall = high - low; parts = 48
    lights = gaussian_filter(np.stack([np.interp((np.arange(parts)+.5)/parts*16 - .5, np.arange(16), lights[:, k]) for k in range(4)], -1), (2.2, 0), mode='nearest')
    at = lambda s: out*(40*smooth(0, .35, s)[..., None] + 38*s[..., None])
    for veil in range(3):
        for part in range(parts):
            rows, columns = 2, 5 if width > 200 else 2; r, c = np.mgrid[0:rows+1, 0:columns+1]; fallen = (part + r/rows)*tall/parts; s = np.sqrt(fallen/475); far = fallen/tall; q = c/columns - .5
            billow = 6*np.sin(q*9 + veil*2 + s*3)*far
            P = np.array([tx, ty, high]) + at(s) + side*(q*width*(.95 + .55*far + .12*veil))[..., None] + out*((veil - .6)*(10 + 34*far)*(1 if width > 200 else .5) + billow)[..., None]; P[..., 2] -= fallen
            mid = P.reshape(-1, 3).mean(0).round(); name = 'Fall%d%d_%02d' % (which, veil, part); U = [q + .5, .5 - q, (q + .5)*.9 + .05][veil] if width > 200 else .3 + .25*veil*.5 + (q + .5)*.3
            li = lights[part]; l3 = li[:3]*.9 + SUN*li[3]*.34; tone = ink(expose(l3*[.84, .98, 1.])); 
            model(name, P.reshape(-1, 3) - mid, np.tile(out, (P.size//3, 1)), np.stack([U, s/span], -1).reshape(-1, 2), lattice(rows, columns), 'Fall', 'AlphaBlend,Unlit,TwoSided'); bits.append((name, mid, tone*(1 if veil else .8), 4 + veil, which))
    s = np.float64(math.sqrt(tall/475)); foot = np.array([tx, ty, low]) + at(s); feet.append((foot, out, width, ink(expose((lights[-2:, :3].mean(0)*1.0))), np.array([tx, ty, high])))
# what of our ground lies under each: water is in sight where that is
import re
where = {n: int(i) for i, n in re.findall(r'\tA\((\d+)\)=\(N="(\w+)"', open('src/UnrealEnhanced/Classes/EnhancedPlaces.uc').read())}; ground = [(where[n], np.array(b)) for n, b in boxes.items() if n in where and n[:4] in ('Rock', 'Hous')]
def below(m, p, kind):
    if kind < 1 or kind == 3 or kind > 3: q = np.array([list(map(float, l.split()[1:])) for l in open(src+'Models/%s.obj' % m) if l[:2] == 'v '])[:, [0, 2, 1]] + p; lo, hi = q.min(0), q.max(0)
    else: lo, hi = p - 380, p + 380
    found = []
    for i, b in ground:
        over = min(hi[0], b[3]) - max(lo[0], b[0]), min(hi[1], b[4]) - max(lo[1], b[1])
        if min(over) > 0 and b[2] < hi[2] + 20 and (kind < 4 or b[5] > lo[2]): found.append((-over[0]*over[1], i))
    return [i for _, i in sorted(found)[:8]]
V = lambda v: '(X=%.1f,Y=%.1f,Z=%.1f)' % tuple(v); C = lambda c: '(R=%d,G=%d,B=%d)' % tuple(int(min(max(q*255, 0), 255)) for q in c)
open(src+'Classes/EnhancedLake.uc', 'w').write('// Lakes and falls\nclass EnhancedLake extends Object;\n' + '\n'.join(sorted(execs, key=lambda e: ' TEXTURE IMPORT' not in e)) + '\n')
open('src/UnrealEnhanced/Classes/EnhancedLakes.uc', 'w').write('''// Written by water.py: the lakes and falls of NyLeve's Falls
class EnhancedLakes extends Actor;
struct BitIs { var string M; var vector P; var color C; var byte K, Of; var int B[8]; }; // K: 0 the body of a lake, 1 and 2 ripples, 3 foam along a bank, 4 to 6 the veils of a fall. Of: which lake or fall. B: what lies under it, counted from 1, of Enhanced.A
struct FootIs { var vector P, Out, Top; var float Wide; var color C; }; // where a fall lands
var BitIs W[%d];
var FootIs Foot[%d];
defaultproperties
{
%s
}
''' % (len(bits), len(feet), '\n'.join(['\tW(%d)=(M="%s",P=%s,C=%s,K=%d,Of=%d%s)' % (i, m, V(p), C(c), k, o, ''.join(',B[%d]=%d' % (j, q + 1) for j, q in enumerate(below(m, np.asarray(p, float), k)))) for i, (m, p, c, k, o) in enumerate(bits)] + ['\tFoot(%d)=(P=%s,Out=(X=%.4f,Y=%.4f),Top=%s,Wide=%g,C=%s)' % (i, V(p), o[0], o[1], V(t), w, C(c)) for i, (p, o, w, c, t) in enumerate(feet)])))
print(len(bits), 'bits', len(execs), 'commands')

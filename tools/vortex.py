"""vortex.py: the Vortex Rikers with walls that have a shape, and light of their own: reads the game's map, writes the package EnhancedVortex and what stands where (EnhancedDecks). Before it: enlarge.py"""
import sys, os, time, math, collections, struct, subprocess, shutil, types
from multiprocessing import Pool
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter as blur
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, HERE + '/tools'); os.chdir(HERE)
import solid, recipes, dxt, larger, fittings, seam
from level import Level, Package
GAME = 'home/Library/Application Support/Unreal/'; SRC = 'src/EnhancedVortex/'; OUT = 'out-vortex/'
CELL, SHIFT, CUBE = 512, 5.3, 128; NEAR = (700, 1700) # from where on a model gets simpler
LEAVE = {'Energy', 'cststeam', 'cbstatic', 'oddlitnin', 'CBlood2', 'Glassh', 'Glassg', 'vscreen3', 'Vwarn1', 'Vscreen1', 'MGrateM', 'scrn_A00', 'scrnbrok'} # glass, gratings, and what moves by itself: the map goes on showing them
FAR = {2} # zones that are only looked into
SHINES = ('Lights9', 'Lights9d', 'Clngwk1', 'LIGHTX', 'VLight1', 'lights9a')
L = Level(GAME + 'Maps/Vortex2.unr'); packs = {}
def short(t): return t.split('.')[-1]
def pack(p):
    if p not in packs: packs[p] = Package(GAME + 'Textures/' + next(x for x in os.listdir(GAME + 'Textures') if x.lower() == p.lower() + '.utx'))
    return packs[p]
def about(t):
    try: a = pack(t.split('.')[0]).about(short(t)); return a['USize'], a['VSize']
    except StopIteration: return 128, 128
MOVERS = [a for a in L.actors if a['class'] == 'Mover']; BRUSH = {a['name']: L.brush(a) for a in MOVERS}; TEX = sorted({L.full(s['tex']) for s in L.surfs if s['tex']} | {f[0] for b in BRUSH.values() for f in b}); SIZE = {t: about(t) for t in TEX}
GONE = set() # blocks of the map that a model of their own stands in for
def leave(s, t, z): return not s['tex'] or s['brush'] in GONE or s['flags'] & 0x04000001 or s['flags'] & 0x08000004 == 4 or short(t) in LEAVE
def own(t): return 'Fit' + t[4:] if t[:4] == 'Fit.' else 'V' + ''.join(c for c in short(t).upper() if c.isalnum())

def smooth(t): # normals of every corner: round where the faces turn little. Large faces count more
    n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); a = np.linalg.norm(n, axis=1); u = n / np.maximum(a, 1e-9)[:, None]
    _, i = np.unique(np.round(t.reshape(-1, 3) * 50).astype(np.int64), axis=0, return_inverse=True); i = i.ravel(); o = np.argsort(i, kind='stable'); c = np.bincount(i); first = np.cumsum(c) - c
    k = np.repeat(np.arange(len(i)), c[i]); j = o[first[i[k]] + np.arange(len(k)) - np.repeat(np.cumsum(c[i]) - c[i], c[i])] # all pairs of corners in one place
    w = ((u[k // 3] * u[j // 3]).sum(1) > .64) * a[j // 3]; r = np.stack([np.bincount(k, w * u[j // 3, q], len(i)) for q in range(3)], 1); return (r / np.maximum(np.linalg.norm(r, axis=1), 1e-9)[:, None]).reshape(-1, 3, 3)
def one(r): # a region in its three stages: triangles in its plane, normals, glow
    full = recipes.RECIPE.get(short(r.tex)) if r.zone not in FAR else None; out = []
    for l in range(3):
        R = full if l == 0 else [dict(q, n=min(q.get('n', 1), 6 if q['kind'] == 'knob' else 1)) for q in full if not q.get('small')] if full and l == 1 else None
        t, e = solid.shape(r, R, SIZE[r.tex], l < 2 and r.zone not in FAR); out.append((t, smooth(t), e))
    return out
def cells(job): # cuts the triangles where the cells of the level meet
    r, stages = job; out = {}
    for l, (t, n, e) in enumerate(stages):
        parts = [((), t, n, e)]
        for axis in range(3):
            more = []
            for k, t, n, e in parts:
                while len(t):
                    w = solid.place(r, t)[..., axis]; c = math.floor((w.min() + .01 - SHIFT) / CELL); edge = (c + 1) * CELL + SHIFT
                    if w.max() <= edge + .01: more.append((k + (c,), t, n, e)); break
                    (i, a), (j, b) = solid.cut(t, w - edge); f = lambda x, i, a: np.einsum('mkc,mcx->mkx', a, x[i]); more.append((k + (c,), f(t, i, a), f(n, i, a), e[i])); t, n, e = f(t, j, b), f(n, j, b), e[j]
            parts = more
        for k, t, n, e in parts:
            big = np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1) > .004
            if big.any(): out.setdefault(k, {})[l] = (t[big], n[big], e[big]) # not what the compiler would leave out
    return out

def pack_(sizes): # places boxes in a picture as small as can be: width, height, where each goes
    order = sorted(range(len(sizes)), key=lambda i: -sizes[i][1]); best = None
    for W in (64, 128, 256, 512, 1024, 2048):
        if max(s[0] for s in sizes) > W: continue
        x = y = tall = 0; at = [None] * len(sizes)
        for i in order:
            w, h = sizes[i]
            if x + w > W: x, y, tall = 0, y + tall, 0
            at[i] = (x, y); x += w; tall = max(tall, h)
        H = max(1 << max(6, math.ceil(math.log2(y + tall))), W // 8)
        if H <= 2048 and W <= 8 * H and H <= 8 * W and (best is None or W * H < best[0] * best[1]): best = (W, H, at)
    assert best, 'too much for one picture: %s' % sum(w * h for w, h in sizes); return best
def obj(job): # y and z change places in these files, and pictures stand on their head
    name, groups = job; P, UV, S, N, F = [], [], [], [], []; base = 0
    for g, (p, uv, s, n) in enumerate(groups): # mirrored, so they turn the other way
        P.append(p[:, ::-1].reshape(-1, 3)); UV.append(uv[:, ::-1].reshape(-1, 2)); S.append(s[:, ::-1].reshape(-1, 2)); N.append(n[:, ::-1].reshape(-1, 3))
    p, i = np.unique(np.round(np.concatenate(P)[:, [0, 2, 1]], 3) + 0, axis=0, return_inverse=True); n, j = np.unique(np.round(np.concatenate(N)[:, [0, 2, 1]], 3) + 0, axis=0, return_inverse=True); i, j = i.ravel() + 1, j.ravel() + 1
    head = ''.join('v %.3f %.3f %.3f\n' % tuple(v) for v in p.tolist()); mid = ''.join('vn %.3f %.3f %.3f\n' % tuple(v) for v in n.tolist()); k = 0
    for g, q in enumerate(P): F.append('g Group%d\nusemtl %d\n' % (g, g)); F += ['f %d/%d/%d %d/%d/%d %d/%d/%d\n' % (i[c], c + 1, j[c], i[c+1], c + 2, j[c+1], i[c+2], c + 3, j[c+2]) for c in range(k, k + len(q), 3)]; k += len(q)
    for end, uv in (('', UV), ('_uv2', S)): open(SRC + 'Models/%s%s.obj' % (name, end), 'w').write(head + ''.join('vt %.5f %.5f\n' % (a, 1 - b) for a, b in np.concatenate(uv).tolist()) + mid + ''.join(F))
    return len(p), k // 3

def skin(t): # the game's picture four times as large, with worn edges and dirt where the parts meet
    n = own(t); keep = 'keep/tex/%s.%s.png' % (t.split('.')[0], short(t)); w, h = SIZE[t]
    if not os.path.exists(keep): return None
    a = seam.seamless(np.asarray(Image.open(keep).convert("RGB"))); S = a.shape[1] // w; H = np.zeros((h * S, w * S))
    for q in recipes.RECIPE.get(short(t)) or []:
        m = Image.new('L', (w * S, h * S)); d = ImageDraw.Draw(m); tile = [(i * w, j * h) for i in (-1, 0, 1) for j in (-1, 0, 1)]
        if q['kind'] == 'sheet': d.rectangle((0, 0, w * S, h * S), fill=255); [d.polygon([((x + i) * S, (y + j) * S) for x, y in o], fill=0) for o in q['holes'] for i, j in tile]
        else:
            p = solid.ring(q['x'], q['y'], q['r']) if q['kind'] == 'knob' else q['p']
            for i, j in tile: d.polygon([((x + i) * S, (y + j) * S) for x, y in p], fill=255); [d.polygon([((x + i) * S, (y + j) * S) for x, y in o], fill=0) for o in q.get('holes', ())]
        H = np.maximum(H, np.asarray(m, float) / 255 * (q['h'] + q.get('z', 0)))
    rng = np.random.default_rng(len(n) * 77 + sum(map(ord, n))); grain = blur(rng.normal(size=H.shape), .6, mode='wrap'); grain /= grain.std(); blot = blur(rng.normal(size=H.shape), 9, mode='wrap'); blot /= blot.std()
    d = blur(H, .7, mode='wrap') - blur(H, 4, mode='wrap'); worn = np.clip(d * 1.2, 0, 1) * np.clip(.5 + .5 * blot, 0, 1); dirt = np.clip(-d * .9, 0, .55); a = a * (1 - dirt)[..., None] * (1 + .045 * grain)[..., None]; a = a + (a * .55 + 12) * worn[..., None]
    dxt.dds(SRC + 'Textures/%s.dds' % n, (np.clip(a, 0, 255) + .5).astype('u1')); return n

def light_(job): Image.fromarray(job[1]).quantize(256, Image.Quantize.MEDIANCUT, 2, dither=Image.Dither.FLOYDSTEINBERG).save(SRC + 'Textures/%s.pcx' % job[0])
def hue(h, s, b): # the engine's colour of a lamp, against a half of what its light can do
    v = b * 1.4 / 255; v = min(v * .7 / (.01 + math.sqrt(v)), 1); c = np.array([(85 - h) / 85, h / 85, 0] if h < 86 else [0, (170 - h) / 85, (h - 85) / 85] if h < 171 else [(h - 170) / 85, 0, (255 - h) / 84]); return (c + s / 255 * (1 - c)) * v * .5
def turned(r): # the axes of something that is turned so, in rows
    p, y, l = [a * math.pi / 32768 for a in r]; sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(l), math.cos(l)
    return np.array([[cp*cy, cp*sy, sp], [sr*sp*cy - cr*sy, sr*sp*sy + cr*cy, -sr*cp], [-(cr*sp*cy + sr*sy), cy*sr - cr*sp*sy, cr*cp]])
def passes(a): # the corners of the box around all places that a mover gets to
    c = np.concatenate([f[7] for f in BRUSH[a['name']]]); w = (c - a.get('PrePivot', np.zeros(3))) @ turned(a.get('Rotation', (0, 0, 0))) + a['Location']; w = np.concatenate([w] + [w + a[k] for k in a if k.startswith('KeyPos')]); return w.min(0), w.max(0)
def table(f, a): a = a.astype('f4') if isinstance(a, np.ndarray) else a; f.write(struct.pack('<i', len(a))); f.write(a.tobytes() if isinstance(a, np.ndarray) else b''.join(a))
RELIEF, STEEP = {}, [] # of each texture: how large, and where it begins; and how steep it is at every place, in units, across and down, and how smooth
def carve(t): # a normal map out of a picture: what is darker lies deeper. The large forms are models anyway, and so are left out
    keep = 'keep/tex/%s.%s.png' % (t.split('.')[0], short(t)); w, h = SIZE[t]
    if t in RELIEF or not os.path.exists(keep): return
    a = np.asarray(Image.fromarray(seam.seamless(np.asarray(Image.open(keep).convert("RGB"))).mean(2)).resize((w * 2, h * 2), Image.Resampling.BOX), float) / 255; a = blur(a, .8, mode='wrap') - blur(a, 7, mode='wrap'); s = np.clip(.5 + a * 5, .1, 1); a = a * CARVED # what stands out is worn smooth, what lies deep is dull
    g = np.stack([np.roll(a, -1, 1) - np.roll(a, 1, 1), np.roll(a, -1, 0) - np.roll(a, 1, 0), s * 2], -1) / 2
    RELIEF[t] = (w * 2, h * 2, sum(len(s) for s in STEEP) // 3); STEEP.append(g.astype('f4').ravel())
def bake(what, solids, lamps, faces, charts, atlases, knobs, starts, name):
    with open(OUT + what + '.in', 'wb') as f: table(f, solids); table(f, lamps); table(f, faces); table(f, charts); table(f, atlases); table(f, np.array(knobs)); table(f, np.array(starts, 'f4').reshape(-1, 3)); table(f, [struct.pack('<3i', *q) for q in RELIEF.values()]); table(f, np.concatenate(STEEP + [np.zeros(0, 'f4')]))
    subprocess.run([OUT + 'bake', what, OUT + what + '.in', OUT + what + '.out'], check=True); return np.fromfile(OUT + what + '.out', name)
class Chart: # the part of a region that lies in one cell of the level, or all of it for a mover
    def __init__(c, r, got, step, frame=None):
        c.r, c.got, c.step, c.frame = r, got, step, frame; t = np.concatenate([s[0] for s in got.values()]); c.lo2, c.hi2 = t[..., :2].reshape(-1, 2).min(0), t[..., :2].reshape(-1, 2).max(0); c.fit(step); w = c.at(t).reshape(-1, 3); c.lo, c.hi = w.min(0), w.max(0)
    def fit(c, step): c.step = step; c.o = np.floor(c.lo2 / step) - 1; c.size = (np.ceil(c.hi2 / step) + 1 - c.o).astype(int)
    def at(c, t): p = solid.place(c.r, t); return p if c.frame is None else (p - c.frame[0]) @ c.frame[1] + c.frame[2]
    def own(c, t): return solid.place(c.r, t) if c.frame is None else solid.place(c.r, t) - c.frame[0] # a mover's model stands around its own middle
    def way(c, n, world=False): n = n[..., :1] * c.r.X + n[..., 1:2] * c.r.Y + n[..., 2:] * c.r.N; return n @ c.frame[1] if world and c.frame is not None else n
    def faces(c): t, n, e = c.got[min(c.got)]; T = np.zeros((len(t), 3, 9), 'f4'); T[..., :2] = t[..., :2] / c.step - c.o; T[..., 2:5] = c.at(t); T[..., 5:8] = c.way(n, True); T[..., 8] = t[..., 2]; return np.concatenate([T.reshape(-1, 27), e[:, None].astype('f4')], 1)
    def skins(c): # of each stage: corners, place in the picture, in the dots, which way they face
        for q, (t, n, e) in c.got.items(): yield q, c.own(t), np.concatenate([t[..., :2], np.ones(t.shape[:2] + (1,))], -1) @ c.r.M.T / SIZE[c.r.tex], t[..., :2] / c.step - c.o, c.way(n)
class Bit(Chart): # a piece of something that lies or hangs about
    def __init__(c, p, step): c.p, c.frame, c.step, c.r = p, None, step, types.SimpleNamespace(tex=p.tex if '.' in p.tex else 'Fit.' + p.tex[3:], unlit=False); c.n = smooth(p.t); far = p.t.reshape(-1, 3)[p.far[0]]; c.got = {0: (p.t,), 1: (far, smooth(far))}; f = p.flat.reshape(-1, 2); c.lo2, c.hi2 = f.min(0), f.max(0); c.fit(step); w = p.t.reshape(-1, 3); c.lo, c.hi = w.min(0), w.max(0)
    def faces(c): T = np.zeros((len(c.p.t), 3, 9), 'f4'); T[..., :2] = c.p.flat / c.step - c.o; T[..., 2:5] = c.p.t; T[..., 5:8] = c.n; return np.concatenate([T.reshape(-1, 27), np.full((len(T), 1), c.p.glow, 'f4')], 1)
    def skins(c): yield 0, c.p.t, c.p.uv, c.p.flat / c.step - c.o, c.n; yield 1, c.got[1][0], c.p.far[1], c.p.flat.reshape(-1, 2)[c.p.far[0]] / c.step - c.o, c.got[1][1]
def broken(r, t): # r: the wall, t: its plain triangles. The same once more just before it, with a picture of broken glass
    p = object.__new__(fittings.Piece); p.t, p.flat, p.uv, p.tex, p.glow = solid.place(r, t) + r.N * .7, t[..., :2], np.concatenate([t[..., :2], np.ones(t.shape[:2] + (1,))], -1) @ r.M.T / SIZE[r.tex], 'FitCracks', 0; p.far = np.arange(len(t) * 3).reshape(-1, 3), p.uv; return p
def furnish(): # where things lie and hang, from the plain map
    dark = [a['Location'] for a in L.actors if a['class'] in ('ExplosionChain', 'SmokeGenerator') or a['class'] == 'Light' and a.get('LightType', 1) not in (1, 2)]
    return fittings.furnish(L, [passes(a) for a in MOVERS], FAR, SHINES, np.array(dark), LEAVE, turned)
def fit_skin(n): dxt.dds(SRC + 'Textures/%s.dds' % n, (fittings.paint(n) + .5).astype('u1')); return n
def relief(c): # which normal map, and how the dots lie on it
    if isinstance(c, Bit) or c.r.tex not in RELIEF or c.r.unlit or c.r.mirror: return struct.pack('<i12f', -1, *[0] * 12)
    M = c.r.M * 2; A = M[:, :2] * c.step; o = M[:, :2] @ (c.o * c.step) + M[:, 2]; X, Y = (c.way(np.array([e], float), True)[0] for e in ((1, 0, 0), (0, 1, 0))); return struct.pack('<i12f', list(RELIEF).index(c.r.tex), A[0, 0], A[0, 1], o[0], A[1, 0], A[1, 1], o[1], *X, *Y)
def chart(c, atlas, x, y, first): return struct.pack('<8if', atlas, x, y, *c.size.tolist(), first, len(c.got[min(c.got)][0]), c.r.unlit, c.step) + relief(c)
def three(n): return chr(48 + (n & 31)) + chr(48 + (n >> 5 & 31)) + chr(48 + (n >> 10))
V = lambda v: '(X=%g,Y=%g,Z=%g)' % tuple(v)
CARVED = 3.2 # units from black to white
GLAZE = .5 # the brightest that a polished floor gets by itself
CYCLE, LEVELS, ROUGH = 8, 5, 1.4 # pictures of a lamp that swells and ebbs; of one that flickers or is switched; how much coarser those are

if __name__ == '__main__':
    started = time.time(); say = lambda *a: print('%5.1f' % (time.time() - started), *a, flush=True)
    os.makedirs(SRC + 'Classes', exist_ok=True); os.makedirs(OUT, exist_ok=True); subprocess.run(['c++', '-std=c++20', '-O3', '-ffast-math', '-o', OUT + 'bake', 'tools/bake.cpp'], check=True)
    for d in ('Models', 'Textures'):
        if os.path.isdir(SRC + d): shutil.move(SRC + d, 'old/v%s-%d' % (d, len(os.listdir('old'))))
        os.makedirs(SRC + d)
    lie, hang, rooms_ = furnish(); GONE |= rooms_.gone; say(len(lie), 'things', len(hang), 'pieces of furniture, cables and heaps')
    R = solid.regions(L, lambda t: SIZE[t], leave); solid.meet(R, L.points); own_by = [None] * len(R); frames = {}
    for a in MOVERS:
        f = [f for f in BRUSH[a['name']] if not f[1] & 0x04000005 and short(f[0]) not in LEAVE]; new = [solid.region(t, -1, bool(g & 0x400000), pan[0] - B @ U, pan[1] - B @ V_, N, N @ c[0], U, V_, [c]) for t, g, B, N, U, V_, pan, c in f]; new = [r for r in new if r]
        if new: solid.meet(new, np.unique(np.round(np.concatenate([f[7] for f in f]), 3), axis=0)); R += new; own_by += [a['name']] * len(new); frames[a['name']] = (a.get('PrePivot', np.zeros(3)), turned(a.get('Rotation', (0, 0, 0))), a['Location'])
        for f in BRUSH[a['name']]: # a screen that the game goes on showing, close to a wall: nothing sticks out of that behind it
            if short(f[0]) not in LEAVE: continue
            c = (f[7] - a.get('PrePivot', np.zeros(3))) @ turned(a.get('Rotation', (0, 0, 0))) + a['Location']; n = np.cross(c[1] - c[0], c[2] - c[0]); n /= np.linalg.norm(n)
            for r, o in zip(R, own_by):
                if o is None and abs(n @ r.N) > .99 and .05 < (c @ r.N).mean() - r.d < 6: r.bare = r.bare.union(solid.g.Polygon(np.stack([c @ r.X, c @ r.Y], 1)).buffer(1))
    lamps = [a for a in L.actors if a['class'] in ('Light', 'TriggerLight', 'Spotlight') and 'Location' in a and not a.get('bSpecialLit')]; vary = [a for a in lamps if a['class'] == 'TriggerLight' or a.get('LightType', 1) != 1]; number = {id(a): i for i, a in enumerate(vary)}
    shining = [struct.pack('<8f2i', *a['Location'], *hue(a.get('LightHue', 0), a.get('LightSaturation', 255), a.get('LightBrightness', 64)), 25 * (a.get('LightRadius', 64) + 1), 5, a.get('LightEffect', 0), number.get(id(a), -1)) for a in lamps]
    with Pool(10) as pool:
        used = {r.tex for r in R} | rooms_.textures | {p.tex for _, l, *_ in lie + hang for p in l if '.' in p.tex}; skins = pool.map_async(skin, sorted(used)); stages = pool.map(one, R, chunksize=8); still = [i for i in range(len(R)) if not own_by[i]]; parts = dict(zip(still, pool.map(cells, [(R[i], stages[i]) for i in still], chunksize=32))); say(len(R), 'walls', [sum(len(s[l][0]) for s in stages) for l in range(3)], 'triangles')
        cuts = [(R[k], cell, got) for k, c in parts.items() for cell, got in c.items()]; charts = [Chart(r, got, 8 if r.zone in FAR else .5 if r.mirror else 1) for r, _, got in cuts]; level = {r.zone: r.d for r in R if r.mirror}; keys = [(r.zone, *cell, *('M' if r.mirror else 'B' if c.hi[2] < level.get(r.zone, -1e9) + 1 else '')) for (r, cell, _), c in zip(cuts, charts)] # what lies under a mirror is left out of what that shows
        charts += [Chart(R[i], dict(enumerate(stages[i])), 1, frames[own_by[i]]) for i in range(len(R)) if own_by[i]]; keys += [o for o in own_by if o]
        # Things stand on what rises from the floor, not on the plane of it
        ground = [solid.place(R[i], stages[i][0][0]) for i in still if R[i].N[2] > .99]; ground = np.concatenate([np.stack([t.min(1)[:, 0], t.min(1)[:, 1], t.max(1)[:, 0], t.max(1)[:, 1], t.max(1)[:, 2]], 1) for t in ground])
        def top(p, e): g = ground[(ground[:, 0] < p[0] + e[0]) & (ground[:, 2] > p[0] - e[0]) & (ground[:, 1] < p[1] + e[1]) & (ground[:, 3] > p[1] - e[1]) & (np.abs(ground[:, 4] - p[2]) < 6)]; return g[:, 4].max() if len(g) else p[2]
        things, fit, blobs, tips, screens = [], {}, [], [], [] # fit: what each of our small models is turned around
        for i, (kind, pieces, p) in enumerate(lie):
            t = np.concatenate([q.t.reshape(-1, 3) for q in pieces]); lo, hi = t.min(0), t.max(0); foot = np.array([p[0], p[1], top(p + (lo + hi) / 2 * [1, 1, 0], (hi - lo) / 2)]); E = (hi - lo) / 2; mid = foot + (lo + hi) / 2; n = 'Kit%03d' % i; fit[n] = mid; E_ = np.maximum(E, 1)
            charts += [Bit(q.moved(foot), .7) for q in pieces]; keys += [n] * len(pieces); things.append((kind, mid, E_)); blobs.append(('Shade%03d' % i, foot + [(lo + hi)[0] / 2, (lo + hi)[1] / 2, .15], E + 2 + .18 * E[2]))
        for k, i in enumerate(i for i in still if short(R[i].tex) == 'gscr1' and R[i].zone not in FAR):
            p = broken(R[i], stages[i][2][0]); q = p.t.reshape(-1, 3); lo, hi = q.min(0), q.max(0); n = 'Gap%03d' % k; fit[n] = (lo + hi) / 2; screens.append((n, len(things) + k, fit[n], np.maximum((hi - lo) / 2, 1))); charts.append(Bit(p, 1)); keys.append(n)
        for i, (kind, pieces, hold, end) in enumerate(hang):
            n = '%s%03d' % (kind, i); t = np.concatenate([q.t.reshape(-1, 3) for q in pieces]); fit[n] = np.round((t.min(0) + t.max(0)) / 2) if hold is None else hold; charts += [Bit(q, 1.3 if kind in ('Cord', 'Hang') else 1) for q in pieces]; keys += [n] * len(pieces)
            if end is not None: tips.append((n, end))
        for t in sorted(used): carve(t)
        ink = {t: np.asarray(Image.open(f).convert('RGB'), float).mean((0, 1)) / 255 if os.path.exists(f := 'keep/tex/%s.%s.png' % (t.split('.')[0], short(t))) else np.full(3, .3) for t in used}; stuff = []
        for i, c in enumerate(charts): # what stops light: the plain walls
            if isinstance(c, Bit) and keys[i][:3] == 'Fix': stuff.append((i, np.concatenate([c.p.t.reshape(-1, 9), np.broadcast_to([.2, .2, .2, 0, 0, 0], (len(c.p.t), 6))], 1).astype('<f4'))); continue
            if c.frame is not None or isinstance(c, Bit): continue
            t = c.at(c.got[2][0]).reshape(-1, 9) if 2 in c.got else np.zeros((0, 9)); shine = 1.5 if c.r.unlit else .7 if short(c.r.tex) in SHINES else 0; stuff.append((i, np.concatenate([t, np.broadcast_to([*ink[c.r.tex], *(ink[c.r.tex] * shine)], (len(t), 6))], 1).astype('<f4')))
        solids = lambda of, all_=True: [x.tobytes() for x in (np.frombuffer(np.concatenate([a, np.full((len(a), 1), of[i], '<i4').view('<f4')], 1).tobytes(), 'V64') for i, a in stuff if all_ or not isinstance(charts[i], Bit)) for x in x]
        counts = np.cumsum([0] + [len(c.got[min(c.got)][0]) for c in charts]); faces = np.concatenate([c.faces() for c in charts]); knobs = [1.35, 1, .003]
        most = bake('touch', solids([0] * len(charts)), shining, faces, [chart(c, 0, 0, 0, int(counts[i])) for i, c in enumerate(charts)], [], knobs, [], 'f4').reshape(len(charts), -1)
        # A model for each cell; what a changing lamp shines on is one of its own, with a picture for each state of that lamp
        def state(a): return ('T', a['name'], LEVELS) if a['class'] == 'TriggerLight' else ('P', a.get('LightPeriod', 32), CYCLE) if a['LightType'] == 2 else ('F', a['name'], LEVELS)
        group = collections.defaultdict(list); whole = collections.defaultdict(lambda: np.zeros(len(vary)))
        for i, k in enumerate(keys):
            if k in fit: whole[k] = np.maximum(whole[k], most[i]) # these stay in one piece
        for i, k in enumerate(keys): m = whole[k] if k in fit else most[i]; first = int(m.argmax()); group[(k if isinstance(k, tuple) else (k,)), state(vary[first]) if m[first] > .035 else ()].append(i)
        models, jobs, atlases, sheets, looked_into, of, glaze = [], [], [], [], set(), [0] * len(charts), collections.defaultdict(list); order = sorted(group, key=str)
        for (k, wane) in order:
            mine = [charts[i] for i in group[k, wane]]; frame = mine[0].frame; taken = sum(m[0].split('Z')[0] == k[0] for m in models); name = k[0] if k[0] in fit else k[0] + 'Z%d' % taken if frame is not None else ('Pool%03d' if k[-1] == 'M' else 'Hull%03d') % len(models)
            if wane: [c.fit(c.step * ROUGH) for c in mine]
            shiny = name[:4] == 'Pool'
            if name in fit or shiny or frame is None and k[0] in FAR: looked_into.add(name)
            at = pack_([tuple(c.size) for c in mine]); steps = [c.step for c in mine]
            for f in (1.15, 1.3): # half the picture if the light need only be a little coarser for that
                [c.fit(s * f) for c, s in zip(mine, steps)]; less = pack_([tuple(c.size) for c in mine])
                if less[0] * less[1] < at[0] * at[1]: at = less; break
            else: [c.fit(s) for c, s in zip(mine, steps)]
            W, H, spots = at; lo, hi = np.min([c.lo for c in mine], 0), np.max([c.hi for c in mine], 0); mid = fit[name] if name in fit else np.round((lo + hi) / 2) if frame is None else frame[2]; stage = [collections.defaultdict(list) for _ in range(3)]
            for i, c, (x, y) in zip(group[k, wane], mine, spots):
                of[i] = len(models); sheets.append((i, chart(c, len(models), x, y, int(counts[i]))))
                if shiny: glaze[name].append((c, x, y))
                for q, t, p, s, n in c.skins(): s = (s + (x, y)) / (W, H); stage[q]['FitBlob' if shiny else own(c.r.tex)].append((t - (mid if frame is None else 0), s if shiny else p, s, n))
            with_ = [i for i in np.argsort(-most[group[k, wane]].max(0)) if wane and state(vary[i])[:2] == wane[:2]][:6]; weight = np.zeros((16, 6), 'f4')
            for f in range(wane[2] if wane else 1): weight[f, :len(with_)] = [.6 + .39 * math.sin(2 * math.pi * (f / CYCLE + vary[i].get('LightPhase', 0) / 256)) if wane[0] == 'P' else f / (LEVELS - 1) for i in with_]
            if shiny: mid = mid + [0, 0, .4] # just over the mirror
            atlases.append(struct.pack('<4i6i', W, H, wane[2] if wane else 1, len(with_), *([int(i) for i in with_] + [0] * 6)[:6]) + weight.tobytes()); models.append((name, mid, lo, hi, wane, W, H, [sorted(s) for s in stage]))
            jobs += [(name + 'abc'[q], [tuple(np.concatenate(x) for x in zip(*stage[q][t])) for t in sorted(stage[q])]) for q in range(3) if stage[q]]
        say(len(models), 'models', round(sum(m[5] * m[6] for m in models) / 1e6, 1), 'M dots,', round(sum(m[5] * m[6] * (m[4][2] if m[4] else 1) for m in models) / 1e6, 1), 'with all states of the lamps;', sum(bool(m[4]) for m in models), 'change'); made = pool.map(obj, jobs, chunksize=4); say('most corners', max(a for a, _ in made), 'most triangles', max(b for _, b in made))
        box = np.concatenate([p for p in ([a['Location']] for a in L.actors if a['class'] in ('PlayerStart', 'PathNode', 'Light', 'InventorySpot', 'Teleporter'))]); corner = np.floor(box.min(0) / CUBE) * CUBE - CUBE * 3; span = np.ceil((box.max(0) + CUBE * 3 - corner) / CUBE).astype(int)
        x, y, z = np.meshgrid(*(np.arange(k * 2) for k in span), indexing='ij'); grid = (np.stack([x, y, z], -1).transpose(2, 1, 0, 3).reshape(-1, 3) + .5) * 64 + corner # how light it is there, for what one carries about
        raw = bake('light', solids(of), shining, np.concatenate([c.faces() for c in charts]), [c for _, c in sorted(sheets)], atlases, knobs, grid, 'u1'); at = 0; lit = []; tone = {}
        for name, *_, wane, W, H, _ in models:
            n = wane[2] if wane else 1; l = raw[at:at+W*H*3*n].reshape(n, H, W, 3); at += W * H * 3 * n
            if name[:3] == 'Kit': tone[name] = min(1, max(np.percentile(l, 99.5) / 235, .15)); l = np.minimum(l / tone[name], 255).astype('u1') # room to get lighter where one carries it
            if name in glaze: # a mirror shows through this one: floor and light in one picture, which is added to what it shows
                face = np.zeros((H, W, 3))
                for c, x, y in glaze[name]:
                    w, h = c.size; i, j = np.meshgrid(np.arange(w) + .5, np.arange(h) + .5); u = np.stack([(c.o[0] + i) * c.step, (c.o[1] + j) * c.step, np.ones_like(i)], -1) @ c.r.M.T; im = Image.open('keep/tex/%s.%s.png' % (c.r.tex.split('.')[0], short(c.r.tex))).convert('RGB'); a, b = (2 * k for k in SIZE[c.r.tex])
                    im = np.asarray(im.resize((a, b), Image.Resampling.BOX), float) / 255; face[y:y+h, x:x+w] = im[(u[..., 1] * 2).astype(int) % b, (u[..., 0] * 2).astype(int) % a]
                l = np.minimum(2 * face * l / GLAZE, 255).astype('u1')
            for f in range(n): lit.append((name + '_%d' % f if wane else name, l[f]))
        glow = raw[at:].view('<f4').reshape(-1, 3); pool.map(light_, lit, chunksize=4); skins.get(); fits = pool.map(fit_skin, sorted({'Fit' + c.r.tex[4:] for c in charts if isinstance(c, Bit) and c.r.tex[:4] == 'Fit.'})); Image.fromarray((fittings.blob() + .5).astype('u1')).quantize(256).save(SRC + 'Textures/FitBlob.pcx')
        for name, p, e in blobs: # the shade under each thing, to be taken away with it
            q = np.array([(-1, -1), (1, -1), (1, 1), (-1, -1), (1, 1), (-1, 1)], float).reshape(2, 3, 2); t = np.concatenate([q * e[:2], np.zeros((2, 3, 1))], 2); pool.apply(obj, ((name + 'a', [(t, q / 2 + .5, q / 2 + .5, np.broadcast_to([0, 0, 1.], (2, 3, 3)))]),)); models.append((name, p, p - [*e[:2], 0], p + [*e[:2], 0], (), 1, 1, [['FitBlob'], [], []])); looked_into.add(name)
        say(len(lit), 'pictures of light')
        # What is in sight from where
        sight = bake('see', solids(of, False), [], np.zeros((0, 28)), [], [], knobs + [*corner, CUBE, *span, len(models)], [a['Location'] for a in L.actors if a['class'] in ('PlayerStart', 'PathNode', 'InventorySpot', 'Teleporter')], 'u1').reshape(-1, len(models) + 1); say('sight')
    number = {m[0]: k for k, m in enumerate(models)}; walls_ = [k for k, m in enumerate(models) if m[0][:4] == 'Hull' and m[0] not in looked_into] # small things are in sight when the walls around them are
    for name in fit: m = models[number[name]]; near = [k for k in walls_ if (models[k][2] < m[3] + 90).all() and (models[k][3] > m[2] - 90).all()]; sight[:, number[name] + 1] = sight[:, [k + 1 for k in near]].max(1)
    for name, _, _ in blobs: sight[:, number[name] + 1] = sight[:, number['Kit' + name[5:]] + 1]
    sets, column = {}, ['000' * span[2]] * (span[0] * span[1])
    bits = np.pad(sight[:, 1:], ((0, 0), (0, -len(models) % 5))).reshape(len(sight), -1, 5) @ [1, 2, 4, 8, 16] + 48
    for i in range(span[0] * span[1]): column[i] = ''.join(three(sets.setdefault(bytes(bits[i + z * span[0] * span[1]].astype('u1')).decode(), len(sets) + 1) if sight[i + z * span[0] * span[1], 0] else 0) for z in range(span[2]))
    say(len(sets), 'sets,', round(sight[sight[:, 0] > 0, 1:].sum(1).mean()), 'models in sight on average')
    own_ = set(fits) | {own(t) for t in used if os.path.exists(SRC + 'Textures/%s.dds' % own(t))}; execs = ['#exec TEXTURE IMPORT NAME=%s FILE="../EnhancedVortex/Textures/%s.dds" MIPS=ON LODSET=LODSET_None' % (t, t) for t in sorted(own_)] + ['#exec TEXTURE IMPORT NAME=FitBlob FILE="../EnhancedVortex/Textures/FitBlob.pcx" MIPS=ON LODSET=LODSET_None']
    for name, _, _, _, _, _, _, stage in models: # no name may be one of EnhancedArt's: the compiler takes the first it finds
        for q in (2, 1, 0):
            if not stage[q]: continue
            m = name + 'abc'[q]; execs += ['#exec MESH MODELIMPORT STATICMESH MODELFILE="../EnhancedVortex/Models/%s.obj" UV2="../EnhancedVortex/Models/%s_uv2.obj" NAME=%s' % (m, m, m)] + ['#exec STATICMESH UV2 MESH=%s MODE=UV2_TextureOverlay STYLE=STY_Modulated' % m] * (name[:5] != 'Shade' and name not in glaze)
            for i, t in enumerate(stage[q]):
                execs.append('#exec MESHMAP SETTEXTURE MESHMAP=%s NUM=%d TEXTURE=%s' % (m, i, t))
                if i: execs.append('#exec STATICMESH GROUP NAME=%s INDEX=%d FLAGS="" TEX=%d SMOOTH=0' % (m, i, i))
        for q in (1, 2):
            if stage[q]: execs.append('#exec STATICMESH LOD NAME=%sa BIAS=%.4f LODMESH=%s' % (name, 800 / NEAR[q-1], name + 'abc'[q]))
        if name in looked_into: continue
        for q in (1, 0): # once more, for the light of moving lamps: added to what is there, and shadows fall on it
            if not stage[q]: continue
            m = name + 'abc'[q]; execs.append('#exec MESH MODELIMPORT STATICMESH MODELFILE="../EnhancedVortex/Models/%s.obj" NAME=G%s' % (m, m))
            for i, t in enumerate(stage[q]): execs += ['#exec MESHMAP SETTEXTURE MESHMAP=G%s NUM=%d TEXTURE=%s' % (m, i, t), '#exec STATICMESH GROUP NAME=G%s INDEX=%d FLAGS="Translucent" TEX=%d SMOOTH=0' % (m, i, i)]
        if stage[1]: execs.append('#exec STATICMESH LOD NAME=G%sa BIAS=%.4f LODMESH=G%sb' % (name, 800 / NEAR[0], name))
    execs += ['#exec TEXTURE IMPORT NAME=L%s FILE="../EnhancedVortex/Textures/%s.pcx" MIPS=OFF LODSET=LODSET_None' % (name, name) for name, _ in lit]
    open(SRC + 'Classes/EnhancedVortex.uc', 'w').write('// The models of the Vortex Rikers and their light\nclass EnhancedVortex extends Object;\n' + '\n'.join(execs) + '\n')
    step = np.where(glow.max(1) > 0, 62 + 12 / 1.7 * np.log2(np.maximum(glow, 1e-3)).T, 0).T.round().clip(0, 74).astype(int); step[step == 44] = 43 # twelfths of a doubling as one sees it; 0 = not known, and 44 would be a backslash
    rows = [''.join(chr(48 + k) for k in r.ravel()) if r.any() else '' for r in step.reshape(span[2] * 2 * span[1] * 2, span[0] * 2, 3)]
    of_screen = {n: k for n, k, _, _ in screens}; wanes = [(i, m[4]) for i, m in enumerate(models) if m[4]]
    open('src/UnrealEnhanced/Classes/EnhancedDecks.uc', 'w').write('''// Written by vortex.py: what stands where in the Vortex Rikers, and which textures of the game it takes the place of
class EnhancedDecks extends Enhanced;
struct WaneIs { var int Of, Kind, Count; var float Period; var name By; }; // models whose light changes. Kind: 0 swells and ebbs, 1 flickers, 2 is switched. Count: of pictures. By: the lamp
var array<WaneIs> Wane;
struct TipIs { var int Of; var vector P; }; // the loose end of a cable, and which model that is
var array<TipIs> Tip;
defaultproperties
{
	Art="EnhancedVortex"
%s
}
''' % '\n'.join(['\tCorner=' + V(corner), '\tCube=%d' % CUBE, '\tWide=%d' % span[0], '\tHigh=%d' % span[2]] + ['\tSeen(%d)="%s"' % (k, t) for t, k in sets.items()] + ['\tColumn(%d)="%s"' % c for c in enumerate(column)]
        + ['\tWane(%d)=(Of=%d,Kind=%d,Count=%d,Period=%g,By=%s)' % (k, i, 'PFT'.index(w[0]), w[2], w[1] / 35 if w[0] == 'P' else 0, 'None' if w[0] == 'P' else w[1]) for k, (i, w) in enumerate(wanes)]
        + ['\tA(%d)=(N="%s",P=%s,Lo=%s,Hi=%s%s)' % (i, m[0], V(np.round(m[1], 2)), V(np.round(m[2], 1)), V(np.round(m[3], 1)), ',T=%d,G=%s' % (int(m[0][3:]) + 1, V(np.round([tone[m[0]]] * 3, 3))) if m[0] in tone else ',T=%d' % (of_screen[m[0]] + 1) if m[0] in of_screen else '') for i, m in enumerate(models)]
        + ['\tT(%d)=(Of=%d,Health=%d,Hole=-1,P=%s,E=%s,bLight=True,Under="Shade%03d")' % (i, 5 if k in fittings.PRESSED else 7 if k in ('flask', 'mug') else 4, 4 if k in ('flask', 'mug') else 30, V(np.round(p, 2)), V(np.round(e, 2)), i) for i, (k, p, e) in enumerate(things)] + ['\tT(%d)=(Of=6,Health=12,Hole=-1,P=%s,E=%s)' % (k, V(np.round(p, 2)), V(np.round(e, 2))) for _, k, p, e in screens] + ['\tSlab(%d)=(P=%s,E=%s,Yaw=%d,T=0)' % (i, V(np.round(p, 1)), V(np.round(e, 1)), a / math.pi * 32768) for i, (p, e, a) in enumerate(rooms_.solid)] + ['\tTip(%d)=(Of=%d,P=%s)' % (i, number[n], V(np.round(p, 1))) for i, (n, p) in enumerate(tips)]
        + ['\tLit(0)=(P=%s,X=%d,Y=%d,Z=%d,First=0)' % (V(corner), *span * 2)] + ['\tRow(%d)="%s"' % (i, r) for i, r in enumerate(rows) if r] + ['\tHide(%d)=(From="%s.",N="%s")' % (i, t.split('.')[0], short(t)) for i, t in enumerate(sorted(used))]))
    say('done', len(execs), 'commands', len(wanes), 'with changing light')

"""fittings.py: what lies and hangs about in the Vortex Rikers: canisters, cases, trays, cables and scrap. Their shapes, their pictures, and where there is room for them. vortex.py gives them their light"""
import math
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter as blur

# ---- shapes: closed skins of rings. t: triangles; uv: in the picture, 0 to 1; flat: where on the unrolled skin, in units
NEAR, FAR = .07, .8 # so far may a skin be off where it is made of fewer triangles: close by, and from afar
def fewer(P, off): # which rings of a skin one cannot do without
    keep = [0]; l = np.concatenate([[0], np.cumsum(np.linalg.norm(P[1:] - P[:-1], axis=2).max(1))])
    while keep[-1] < len(P) - 1:
        i = keep[-1]; k = i + 1
        while k < len(P) - 1 and l[k] > l[i]:
            f = ((l[i+1:k+1] - l[i]) / (l[k+1] - l[i]))[:, None, None]
            if np.linalg.norm(P[i] * (1 - f) + P[k+1] * f - P[i+1:k+1], axis=2).max() > off: break
            k += 1
        keep.append(k)
    return keep
class Piece:
    def __init__(s, P, tex, uv=None, glow=0, axes=None): # P: rings, around, 3. uv: the same, 2; or axes: size of a picture, laid on flat from all sides
        P = np.asarray(P, float); i, j = np.ix_(fewer(P, NEAR), fewer(P.swapaxes(0, 1), NEAR)); P = P[i, j]; uv = None if uv is None else np.asarray(uv, float)[i, j]; s.tex, s.glow = tex, glow; s.t, s.flat, s.uv, no = s.skin(P, uv, axes, np.arange(P[..., 0].size).reshape(P.shape[:2]), True)
        i, j = np.ix_(fewer(P, FAR), fewer(P.swapaxes(0, 1), FAR)); at = np.full(P[..., 0].size, -1); at[no.ravel()] = np.arange(no.size); _, _, far, no = s.skin(P[i, j], None if uv is None else uv[i, j], axes, np.arange(P[..., 0].size).reshape(P.shape[:2])[i, j], False); c = at[no]; good = (c >= 0).all(1); s.far = c[good], far[good] # from afar: which corners of t, and where in the picture
    def skin(s, P, uv, axes, no, first):
        across = np.concatenate([[0], np.cumsum(np.linalg.norm(P[:, 1:] - P[:, :-1], axis=2).max(0))]); along = np.concatenate([[0], np.cumsum(np.linalg.norm(P[1:] - P[:-1], axis=2).max(1))])
        F = np.stack(np.broadcast_arrays(across[None], along[:, None]), -1); q = lambda A: np.concatenate([np.stack([A[:-1, :-1], A[:-1, 1:], A[1:, 1:]], 2).reshape(-1, 3, A.shape[-1]), np.stack([A[:-1, :-1], A[1:, 1:], A[1:, :-1]], 2).reshape(-1, 3, A.shape[-1])])
        t, f, w, no = q(P), q(F), None if uv is None else q(uv), q(no[..., None])[..., 0]; n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); good = np.linalg.norm(n, axis=1) > 1e-4
        t, f, n, no = t[good], f[good], n[good], no[good]; w = None if w is None else w[good]
        if first: s.out = np.einsum('ij,ij', t[:, 0] - t[0, 0], n) < 0
        if s.out: t, f, n, no = t[:, ::-1], f[:, ::-1], -n, no[:, ::-1]; w = None if w is None else w[:, ::-1] # it is to face outwards
        if w is None: # seen from outside nothing may be mirrored
            a = np.abs(n).argmax(1); g = np.sign(n[np.arange(len(n)), a])[:, None]; x, y, z = (t[..., k] for k in range(3)); u = np.where(a[:, None] == 0, -y * g, np.where(a[:, None] == 1, x * g, y)); v = np.where(a[:, None] == 2, -x * g, -z); w = np.stack([u / axes[0] + .5, v / axes[1] + np.where(a[:, None] == 2, .5, 1)], -1)
        return t, f, w, no
    def moved(s, at=(0, 0, 0), yaw=0, pitch=0, roll=0):
        (sy, cy), (sp, cp), (sr, cr) = ((math.sin(a), math.cos(a)) for a in (yaw, pitch, roll)); M = np.array([[cy, -sy, 0], [sy, cy, 0], [0, 0, 1]]) @ np.array([[cp, 0, -sp], [0, 1, 0], [sp, 0, cp]]) @ np.array([[1, 0, 0], [0, cr, -sr], [0, sr, cr]])
        r = object.__new__(Piece); r.__dict__.update(s.__dict__); r.t = s.t @ M.T + np.asarray(at, float); return r
def moved(l, *a, **k): return [p.moved(*a, **k) for p in l]
def lathe(prof, tex, n=18, v=None, glow=0, wide=1): # prof: radius and height from one end of the axis to the other. v: how far down the picture each is
    a = np.arange(n + 1) / n * 2 * math.pi; r, z = np.array([p[:2] for p in prof], float).T; P = np.stack(np.broadcast_arrays(r[:, None] * np.cos(a), r[:, None] * np.sin(a), z[:, None]), -1)
    if v is None: l = np.concatenate([[0], np.cumsum(np.hypot(np.diff(r), np.diff(z)))]); v = l / 12
    return Piece(P, tex, np.stack(np.broadcast_arrays(-a / (2 * math.pi) * wide, np.asarray(v, float)[:, None]), -1), glow)
def tube(path, r, tex, n=8, scale=8, glow=0): # r: one, or one for each place
    p = np.asarray(path, float); d = np.gradient(p, axis=0); d /= np.linalg.norm(d, axis=1)[:, None]; x = np.cross(d[0], [0, 0, 1] if abs(d[0][2]) < .9 else [1, 0, 0]); R = np.broadcast_to(r, len(p)); rows, l = [], 0; a = np.arange(n + 1) / n * 2 * math.pi
    rows.append(np.broadcast_to(p[0], (n + 1, 3)))
    for i in range(len(p)): x = x - d[i] * (x @ d[i]); x /= np.linalg.norm(x); y = np.cross(d[i], x); rows.append(p[i] + R[i] * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y))
    rows.append(np.broadcast_to(p[-1], (n + 1, 3))); l = np.concatenate([[0, 0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1)), [0]]); l[-1] = l[-2]; return Piece(rows, tex, np.stack(np.broadcast_arrays(a / (2 * math.pi), (l / scale)[:, None]), -1), glow)
def slab(w, d, h, r, tex, b=.5, z=0, fit=None, rows=None, glow=0): # a box with round edges. rows: how far in from its edge at which height
    c = [(sx * (w / 2 - r) + r * math.cos(a), sy * (d / 2 - r) + r * math.sin(a)) for sx, sy, q in ((1, 1, 0), (-1, 1, 1), (-1, -1, 2), (1, -1, 3)) for a in (math.pi / 2 * (q + k / 3) for k in range(4))]; c = np.array(c + c[:1])
    rows = rows or [(1e3, 0), (b, 0), (b * .3, b * .3), (0, b), (0, h - b), (b * .3, h - b * .3), (b, h), (1e3, h)]
    return Piece([np.concatenate([c * [max(0, 1 - 2 * i / w), max(0, 1 - 2 * i / d)], np.full((len(c), 1), z + q)], 1) for i, q in rows], tex, axes=fit or (16, 16), glow=glow)
def ring(R, r, tex, at=(0, 0, 0), n=16): a = np.arange(n + 1) / n * 2 * math.pi; b = np.arange(7) / 6 * 2 * math.pi; return Piece(np.stack(np.broadcast_arrays((R + r * np.cos(b)[:, None]) * np.cos(a) + at[0], (R + r * np.cos(b)[:, None]) * np.sin(a) + at[1], r * np.sin(b)[:, None] + at[2]), -1), tex, np.stack(np.broadcast_arrays(a * R / 8, b[:, None] / 6), -1))
def bow(p, k=8): # through four points, round
    t = np.linspace(0, 1, k)[:, None]; a, b, c, d = np.asarray(p, float); return a * (1 - t) ** 3 + 3 * b * t * (1 - t) ** 2 + 3 * c * t * t * (1 - t) + d * t ** 3

def canister(tex='FitCan', r=5.5, h=25):
    body = lathe([(0, 1.2), (r - 2.2, 1.2), (r - 2.2, 0), (r - .6, 0), (r - .1, 1.6), (r, 3), (r, h - 4), (r * .96, h - 2.4), (r * .8, h - .8), (r * .5, h), (0, h + .2)], tex, 20, [.985, .985, .99, .99, .97, .94, .08, .05, .03, .02, .01])
    return [body, lathe([(0, h - .5), (1.3, h - .5), (1.3, h + 2), (.8, h + 2.4), (.8, h + 3.6), (0, h + 3.6)], 'FitSteel', 10), ring(1.9, .35, 'FitRed', (0, 0, h + 3.4)), tube([(-1.7, 0, h + 3.4), (1.7, 0, h + 3.4)], .25, 'FitRed', 5),
        tube([(0, 0, h + 1.1), (0, 2.6, h + 1.1)], .6, 'FitSteel', 7), *(tube(bow([(r * .75 * c, r * .75 * s, h - 1.2), (r * .85 * c, r * .85 * s, h + 3), (r * .8 * c, r * .8 * s, h + 4.5), (r * .62 * c, r * .62 * s, h + 5.2)], 7), .45, 'FitSteel', 6) for c, s in ((math.cos(q), math.sin(q)) for q in (.5, 2.6, 4.7))), ring(r * .62, .5, 'FitSteel', (0, 0, h + 5.2))]
def extinguisher():
    r, h = 3.4, 16; return [lathe([(0, .8), (r - 1, .6), (r - .5, 0), (r, .9), (r, h - 3), (r * .9, h - 1.2), (r * .6, h), (0, h + .3)], 'FitExt', 18, [.99, .99, .99, .96, .08, .05, .02, .01]), lathe([(0, h - .3), (1, h - .3), (1, h + 1.6), (0, h + 1.6)], 'FitSteel', 9),
        tube(bow([(-1, 0, h + 1.5), (0, 0, h + 2), (3, 0, h + 2.2), (5, 0, h + 1.6)], 6), [.5] * 5 + [.35], 'FitRubber', 6), tube(bow([(-1, 0, h + 2), (0, 0, h + 3.4), (3, 0, h + 3.8), (5.2, 0, h + 3.2)], 6), [.5] * 5 + [.35], 'FitRed', 6), ring(.9, .18, 'FitSteel', (-1.4, 0, h + 2), 9),
        tube(bow([(-.8, 0, h + 1), (-5.5, 0, h + 1), (-5, 0, h - 3), (-r - .9, 0, 5)], 12), .5, 'FitRubber', 7), tube([(-r - .9, 0, 5.2), (-r - .9, 0, 4), (-r - .9, 0, 1.2)], [.6, .8, 1.3], 'FitRubber', 9)]
def case(tex='FitCase', w=26, d=9, h=18): # stands on its edge, with the handle up
    o = [slab(w, d, h, 1.6, tex, .9, fit=(w, h)), slab(w + .6, d * .16, h + .6, .5, 'FitRubber', .3, z=-.0)]
    for x in (-w * .32, w * .32): o += moved([slab(2.6, 1, 3, .3, 'FitSteel', .25), slab(1.4, 1.7, 1.2, .3, 'FitSteel', .2, z=.3)], (x, -d / 2, h * .66))
    for x in (-w * .46, -w * .1, w * .1, w * .46): o += moved([slab(1.3, d * .96, h * .9, .4, tex, .3)], (x * .9, 0, h * .05 + .6)) if abs(x) > w * .3 else []
    return o + [tube(bow([(-4, 0, h - .3), (-4.2, 0, h + 3.4), (4.2, 0, h + 3.4), (4, 0, h - .3)], 10), .65, 'FitRubber', 7)]
def crate(w=22, d=15, h=13): # of sheet metal, with a lid
    o = [slab(w, d, h - 3, 1, 'FitTin', .5, fit=(w, h)), slab(w + 1, d + 1, 2.6, 1.3, 'FitTin', .7, z=h - 2.8, fit=(w, h))]
    for s in (-1, 1): o += [tube(np.array([(s * w / 2, -3, h * .45), (s * (w / 2 + 1.3), -3, h * .45), (s * (w / 2 + 1.3), 0, h * .42), (s * (w / 2 + 1.3), 3, h * .45), (s * w / 2, 3, h * .45)]), .35, 'FitSteel', 6)]
    for x in (-w * .3, w * .3): o += moved([slab(2.2, .9, 4, .3, 'FitSteel', .2)], (x, -d / 2 - .4, h - 5.2))
    return o
def cell(): # gives power: a core that glows in a cage
    o = [lathe([(0, z), (3.6, z), (3.9, z + .4), (3.9, z + 2.4), (3.4, z + 3), (0, z + 3)], 'FitSteel', 14) for z in (0, 13)]
    return o + [lathe([(0, 2.5), (2.3, 2.5), (2.3, 13.5), (0, 13.5)], 'FitGlow', 14, glow=1)] + [tube([(3.1 * math.cos(a), 3.1 * math.sin(a), 2), (3.1 * math.cos(a), 3.1 * math.sin(a), 14)], .45, 'FitSteel', 6) for a in (.3, 1.87, 3.44, 5.01)] + [tube(bow([(-2.4, 0, 15.8), (-2.4, 0, 18.4), (2.4, 0, 18.4), (2.4, 0, 15.8)], 8), .4, 'FitRubber', 6)]
def tray(): return [slab(19, 13, 1.1, 2, 'FitSteel', .3, rows=[(1e3, 0), (1.4, 0), (.5, .5), (0, 1), (.15, 1.2), (.5, 1.1), (1.5, .35), (1e3, .35)]), *(moved([slab(w, d, 1, .8, 'FitSteel', .3, rows=[(1e3, .5), (0, .5), (.25, 1), (.6, .95), (.9, .5), (1e3, .5)])], (x, y, 0))[0] for x, y, w, d in ((-4.4, 2.3, 7, 5), (-4.4, -3.2, 7, 4)))]
def cup(tex='FitSteel'): return [lathe([(0, .2), (1.5, .2), (1.6, 0), (1.8, .2), (2.1, 4.7), (2.2, 4.9), (2, 4.9), (1.65, .7), (0, .6)], tex, 14), tube(bow([(2, 0, 4), (3.9, 0, 4.3), (3.6, 0, 1.2), (1.85, 0, 1.2)], 8), .28, tex, 6)]
def bowl(): return [lathe([(0, .3), (1.5, 0), (1.9, .3), (3.4, 2.4), (3.6, 2.6), (3.3, 2.6), (1.7, .8), (0, .6)], 'FitSteel', 16)]
def bucket(): return [lathe([(0, .6), (4, .6), (4.1, 0), (4.5, .2), (5.5, 11), (6, 11.2), (6, 11.7), (5.3, 11.7), (4.1, 1.2), (0, 1)], 'FitSteel', 20), tube([(5.9 * math.cos(a), -5.9 * math.sin(a) * .88, 11.3 - 2.8 * math.sin(a)) for a in np.linspace(0, math.pi, 12)], .3, 'FitSteel', 6)]
def flask(): return [lathe([(0, .2), (1.5, 0), (1.9, .4), (1.9, 4.6), (1.6, 5.3), (1, 5.6), (1, 5.9), (0, 5.9)], 'FitFlask', 14, [.99, .98, .96, .1, .05, .03, .02, .01]), lathe([(0, 5.7), (1.25, 5.7), (1.25, 7), (1.1, 7.2), (0, 7.2)], 'FitRubber', 12)]
def dish(): return [slab(13, 7, 2, 3, 'FitSteel', .3, rows=[(1e3, 0), (1.2, 0), (.4, .8), (0, 2), (-.2, 2.2), (.3, 2.1), (1, .9), (1.6, .3), (1e3, .3)])]
def pad(): return [slab(8, 11, .9, .9, 'FitRubber', .3), slab(6.8, 8.6, .2, .3, 'FitPad', .08, z=.8, fit=(8.6, 6.8), glow=.6)]
def pipe(l=34): return [lathe([(.9, 0), (1.5, 0), (1.5, l), (.9, l), (.9, 0)], 'FitSteel', 12).moved((-l / 2, 0, 1.9), pitch=-math.pi / 2, roll=0), *(lathe([(1, 0), (1.9, 0), (1.9, 2), (1, 2), (1, 0)], 'FitRed', 12).moved((x, 0, 1.9), pitch=-math.pi / 2) for x in (-l / 2 - .2, l / 2 - 1.8))]
KINDS = dict(can=canister, can2=lambda: canister('FitCan2', 4.4, 29), ext=extinguisher, case=case, medic=lambda: case('FitMedic', 20, 8, 13), crate=crate, small=lambda: crate(15, 11, 9), cell=cell, tray=tray, cup=cup, mug=lambda: cup('FitRed'), bowl=bowl, bucket=bucket, flask=flask, dish=dish, pad=pad, pipe=pipe)
PRESSED = ('can', 'can2', 'ext') # when shot they fly off

# ---- pictures
def noise(rng, h, w, s): a = blur(rng.normal(size=(h, w)), s, mode='wrap'); return a / a.std()
def paint(name):
    rng = np.random.default_rng(sum(map(ord, name)) * 7); S = 128 if name in ('FitRubber', 'FitGlow', 'FitRed', 'FitCopper') else 512 if name in ('FitCan', 'FitCan2', 'FitExt', 'FitTin', 'FitMedic', 'FitCase') else 256
    flat = dict(FitSteel=(92, 93, 95), FitRubber=(30, 30, 33), FitRed=(138, 30, 24), FitGlow=(12, 78, 140), FitCopper=(196, 112, 60), FitCan=(62, 76, 66), FitCan2=(112, 114, 112), FitExt=(126, 20, 15), FitTin=(62, 65, 50), FitMedic=(146, 147, 141), FitCase=(38, 41, 46), FitFlask=(150, 150, 143), FitPad=(8, 22, 14))
    if name not in flat: import rooms; return rooms.paint(name)
    im = Image.new('RGB', (S, S), flat[name]); d = ImageDraw.Draw(im); font = lambda s: ImageFont.load_default(s); ink = (28, 28, 28)
    def words(x, y, s, t, fill=ink): d.text((x, y), t, fill=fill, font=font(s), anchor='mm')
    def bars(x, y, w, h): [d.rectangle((x + k, y, x + k + rng.integers(0, 3), y + h), fill=ink) for k in range(0, w, 5)]
    if name in ('FitCan', 'FitCan2'):
        c = (196, 156, 30) if name == 'FitCan' else (40, 84, 140); d.rectangle((0, 70, S, 130), fill=c); d.rectangle((0, 440, S, 470), fill=c)
        for x in (0, 256):
            if name == 'FitCan': [d.polygon([(x + k, 130), (x + k + 16, 130), (x + k + 46, 70), (x + k + 30, 70)], fill=ink) for k in range(-32, 256, 32)]
            d.rectangle((x + 60, 170, x + 196, 330), fill=(150, 148, 138)); words(x + 128, 200, 34, 'N2' if name == 'FitCan' else 'O2'); words(x + 128, 236, 15, 'COOLANT' if name == 'FitCan' else 'OXYGEN'); words(x + 128, 258, 12, '200 BAR'); bars(x + 76, 276, 104, 34)
    elif name == 'FitExt': d.rectangle((0, 90, S, 104), fill=(200, 196, 186)); [(d.rectangle((x + 50, 160, x + 206, 380), fill=(150, 147, 137)), d.rectangle((x + 50, 160, x + 206, 206), fill=ink), words(x + 128, 184, 30, 'FIRE', (230, 190, 40)), *(d.rectangle((x + 66, y, x + 66 + rng.integers(60, 124), y + 5), fill=(90, 88, 84)) for y in range(224, 300, 14)), bars(x + 76, 320, 104, 40)) for x in (0, 256)]
    elif name == 'FitTin': d.rectangle((14, 14, S - 14, S - 14), outline=(62, 66, 52), width=7); words(256, 210, 74, 'RIKERS', (176, 172, 140)); words(256, 284, 40, 'STORES 07', (176, 172, 140)); [d.polygon([(k, 440), (k + 30, 440), (k + 60, 400), (k + 30, 400)], fill=(178, 144, 32)) for k in range(40, 420, 60)]
    elif name == 'FitMedic': d.rectangle((226, 130, 286, 340), fill=(168, 24, 22)); d.rectangle((151, 205, 361, 265), fill=(168, 24, 22)); words(256, 400, 34, 'MEDICAL')
    elif name == 'FitCase': d.rectangle((170, 200, 342, 268), fill=(176, 172, 156)); words(256, 234, 34, 'UMS 41')
    elif name == 'FitFlask': d.rectangle((0, 70, S, 190), fill=(60, 120, 130)); [(words(x + 64, 105, 22, 'MORPHINE' if x == 0 else 'SALINE', (230, 230, 220)), *(d.rectangle((x + 20, y, x + 106, y + 3), fill=(214, 214, 204)) for y in (130, 142, 154))) for x in (0, 128)]
    elif name == 'FitPad': [d.rectangle((16, y, 16 + rng.integers(40, 215), y + 7), fill=(70, 210, 110) if rng.random() < .85 else (220, 90, 50)) for y in range(18, 236, 16) if rng.random() < .85]
    a = np.asarray(im, float); rough = noise(rng, S, S, 1); blot = noise(rng, S, S, S / 40); big = noise(rng, S, S, S / 14)
    if name in ('FitGlow', 'FitPad'): return np.clip(a * (1 + .03 * rough[..., None]), 0, 255)
    if name in ('FitSteel', 'FitCopper'): lines = blur(rng.normal(size=(S, S)), (.5, 14), mode='wrap'); lines /= lines.std(); a = a * (1 + .07 * lines + .04 * rough + .1 * blot + .06 * big)[..., None]; rust = np.clip(noise(rng, S, S, S / 60) - 1.7, 0, 1)[..., None]; return np.clip(a * (1 - rust) + np.array([104, 66, 42]) * rust, 0, 255)
    a = a * (1 + .035 * rough + .07 * blot + .05 * big)[..., None]
    if name != 'FitRubber':
        chips = np.clip((noise(rng, S, S, S / 150) + .55 * big - 2.5) * 3, 0, 1); m = Image.new('L', (S, S)); e = ImageDraw.Draw(m)
        for _ in range(34): x, y, t, l = *rng.uniform(0, S, 2), rng.normal(0, .5), rng.uniform(.02, .16) * S; e.line((x, y, x + l * math.cos(t), y + l * math.sin(t)), fill=int(rng.uniform(70, 200)))
        bare = np.maximum(chips, np.asarray(m, float) / 255)[..., None] * (.35 if name in ('FitMedic', 'FitFlask', 'FitCase') else 1); a = a * (1 - bare) + np.array([118, 114, 108]) * bare; dirt = np.clip(.5 * np.linspace(0, 1, S)[:, None] ** 3 + .22 * np.clip(big + .2, 0, 2), 0, .7)[..., None]; a = a * (1 - dirt) + np.array([40, 36, 30]) * dirt
    return np.clip(a, 0, 255)
def blob(): y, x = np.mgrid[-1:1:64j, -1:1:64j]; d = np.hypot(np.maximum(np.abs(x) - .3, 0), np.maximum(np.abs(y) - .3, 0)) / .66; s = np.clip(1 - d, 0, 1); s = s * s * (3 - 2 * s); return np.repeat((128 - 104 * s)[..., None], 3, 2) # laid over the ground: 128 leaves it as it is

# ---- where there is room
class Room:
    def __init__(s, L, movers, far): # movers: low and high corner of all that they pass
        t, k = [], []
        for n in L.nodes:
            f = L.surfs[n['surf']]
            if n['count'] < 3 or f['flags'] & 0x04000008: continue
            c = L.corners(n); t += [(c[0], c[i], c[i+1]) for i in range(1, len(c) - 1)]; k += [(n['surf'], n['zone'][1])] * (len(c) - 2)
        s.t = np.array(t, 'f4'); s.of = k; s.lo, s.hi = s.t.min(1), s.t.max(1); s.a, s.u, s.v = s.t[:, 0], s.t[:, 1] - s.t[:, 0], s.t[:, 2] - s.t[:, 0]; n = np.cross(s.u, s.v); s.n = n / np.maximum(np.linalg.norm(n, axis=1), 1e-9)[:, None]; s.L, s.movers, s.far = L, movers, far
    def cast(s, o, d, small=False): # how far to what is met, which triangle (-1: none), and how that faces
        o, d = np.broadcast_arrays(np.asarray(o, 'f4'), np.asarray(d, 'f4')); far, who = np.full(len(o), 1e6, 'f4'), np.full(len(o), -1)
        if len(o) < 20 and not small: # only what is on their way, as far as it matters
            e = np.concatenate([o, o + d * 900]); k = np.flatnonzero((s.hi > e.min(0) - .1).all(1) & (s.lo < e.max(0) + .1).all(1)); r = object.__new__(Room); r.a, r.u, r.v, r.n = (x[k] for x in (s.a, s.u, s.v, s.n))
            if not len(k): return far, who, np.zeros((len(o), 3))
            far, who, n = r.cast(o, d, True); return far, np.where(who < 0, -1, k[who]), n
        def some(i):
            O, D = o[i:i+128, None], d[i:i+128, None]; p = np.cross(D, s.v[None]); det = (s.u[None] * p).sum(-1); f = 1 / np.where(np.abs(det) < 1e-6, 1e9, det); q = O - s.a[None]; u = (q * p).sum(-1) * f; r = np.cross(q, s.u[None]); v = (D * r).sum(-1) * f; x = (s.v[None] * r).sum(-1) * f
            x = np.where((u >= -1e-4) & (v >= -1e-4) & (u + v <= 1.0001) & (x > .05) & (np.abs(det) > 1e-6), x, 1e6); k = x.argmin(1); far[i:i+128] = x[np.arange(len(k)), k]; who[i:i+128] = np.where(far[i:i+128] < 9e5, k, -1)
        if len(o) > 128:
            with ThreadPoolExecutor(4) as pool: list(pool.map(some, range(0, len(o), 128)))
        else: some(0)
        n = s.n[who]; return far, who, np.where(((n * d).sum(1) > 0)[:, None], -n, n)
    def clear(s, a, b): a, b = np.atleast_2d(a), np.atleast_2d(b); d = b - a; l = np.linalg.norm(d, axis=1); return s.cast(a, d / l[:, None])[0] > l
    def moves(s, p, room): return any((p > lo - room).all() and (p < hi + room).all() for lo, hi in s.movers)
def sag(a, b, deep, k=18): t = np.linspace(0, 1, k)[:, None]; return a + (b - a) * t - np.array([0, 0, 1]) * 4 * deep * t * (1 - t)
def clamp(at, n=(0, 0, -1)): return moved([slab(5, 5, 2.6, .8, 'FitSteel', .5), lathe([(0, 2), (1.7, 2), (1.7, 4.2), (0, 4.2)], 'FitRubber', 9)], at, roll=math.pi)

def eyes(L, R, far, rng): # places that one can look from: each, the floor under it, and the zone
    names = ('PathNode', 'PlayerStart', 'InventorySpot', 'Light', 'TriggerLight', 'Health', 'MaleBody', 'MaleBodyTwo', 'FemaleBody', 'Flare', 'Camera'); eye = np.array([a['Location'] for a in L.actors if a['class'] in names and 'Location' in a], float); down = np.array([0, 0, -1.])
    a = rng.uniform(0, 2 * math.pi, (len(eye), 14)); D = np.stack([np.cos(a), np.sin(a), 0 * a], -1).reshape(-1, 3); O = np.repeat(eye, 14, 0); t, _, _ = R.cast(O, D); more = O + D * (np.minimum(t, 500) * rng.uniform(.3, .85, len(t)))[:, None]; eye = np.concatenate([eye, more[t > 60]])
    t, who, n = R.cast(eye, down[None].repeat(len(eye), 0)); good = (who >= 0) & (n[:, 2] > .99) & (t < 700); eye, foot, zone = eye[good], eye[good] + down * t[good][:, None], np.array([R.of[k][1] for k in who[good]]); good = ~np.isin(zone, list(far)); return eye[good], foot[good], zone[good]
def furnish(L, movers, far, lit, dark, leave, turned):
    """lit: textures that shine; dark: where it was blown up; leave: textures that the map goes on showing. Returns things (kind, pieces around 0, where their foot is), what hangs or stands there for good (name, pieces in the level, where it is held, its loose end), and the Rooms"""
    import rooms
    rng = np.random.default_rng(41); R = Room(L, movers, far); up, down = np.array([0, 0, 1.]), np.array([0, 0, -1.]); keep = np.array([a['Location'] for a in L.actors if a['class'] in ('PathNode', 'PlayerStart', 'SkaarjWarrior', 'Teleporter')], float); busy = [a['Location'] for a in L.actors if 'Location' in a and ('Body' in a['class'] or a['class'] in ('Health', 'Flare', 'Clip', 'KevlarSuit', 'Bandages', 'Translator', 'DispersionPistol', 'DeadChairMale', 'FemaleTorso', 'YellowBook', 'GreenBook'))]
    eye, foot, zone = eyes(L, R, far, rng); S = rooms.Rooms(L, R, movers, far, lit, leave, turned); S.dress(eye, zone)
    T, H = [], []
    flat = lambda p, r: (lambda t, n: (np.abs(t - 8) < .5).all() and (n[:, 2] > .99).all())(*(lambda x: (x[0], x[2]))(R.cast(np.array([p + [x * r, y * r, 8] for x, y in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1), (.7, .7), (-.7, .7), (.7, -.7), (-.7, -.7))]), down[None].repeat(9, 0))))
    # Along the walls, a few together
    def room(p): return 'cells' if p[0] < -2000 and -500 < p[2] < -230 else 'sick' if -450 < p[0] < 250 and -1150 < p[1] < -420 else 'ship'
    SETS = dict(cells=[['tray', 'cup'], ['bucket'], ['cup', 'bowl'], ['bucket', 'tray'], ['bowl']], sick=[['medic'], ['can2', 'can2'], ['medic', 'flask', 'flask'], ['dish', 'flask'], ['can2', 'case']],
        ship=[['can', 'can'], ['ext'], ['case', 'small'], ['crate', 'can'], ['cell', 'cell', 'crate'], ['ext', 'pipe'], ['can', 'crate', 'mug'], ['case', 'case'], ['small', 'cell'], ['pipe'], ['can2', 'can', 'can'], ['medic', 'pad']]); turn = dict.fromkeys(SETS, 0); made = {k: f() for k, f in KINDS.items()}
    left = dict(cells=12, sick=6, ship=26); half = {k: np.abs(np.concatenate([p.t.reshape(-1, 3) for p in v])).max(0) for k, v in made.items()}; centre = []
    for i in rng.permutation(len(foot)):
        if sum(left.values()) == 0: break
        a = rng.uniform(0, 2 * math.pi); d = np.array([math.cos(a), math.sin(a), 0]); t, _, n = R.cast(np.array([foot[i] + up * h for h in (6, 24, 60)]), d[None].repeat(3, 0)); n = n[0]
        if t[0] > 500 or t[0] < 50 or max(abs(n[0]), abs(n[1])) < .995 or n @ d > -.5 or np.ptp(t) > 30 or t[1] < t[0] - 1: continue
        kind = room(foot[i]); left_ = left[kind]; wall = foot[i] + d * t[0]; side = np.array([-n[1], n[0], 0]); set_ = SETS[kind][turn[kind] % len(SETS[kind])]; x = 0; now = []; yaw = math.atan2(side[1], side[0])
        if left_ == 0 or any(np.linalg.norm(wall - c) < (210 if kind == 'cells' else 260) for c in centre): continue
        for k in set_:
            w = half[k][0]; x += w; p = wall + n * (half[k][1] + 6 + rng.uniform(0, 3)) + side * x; x += w + rng.uniform(3, 9)
            if not flat(p, max(half[k][0], half[k][1]) + 1) or R.moves(p, 70) or np.linalg.norm(keep - p, axis=1).min() < 75 or min(np.linalg.norm(p - b) for b in busy) < 44 or not S.free(p - np.append(half[k][:2].max() + 1, 0).repeat([2, 1]), p + np.append(half[k][:2].max() + 1, 40).repeat([2, 1])) or R.cast(p[None] + up * 4, n[None])[0][0] < 110 or R.cast(p[None] + up * 4, up[None])[0][0] < 100 or abs(R.cast(p[None] + up * 6, -n[None])[0][0] - half[k][1] - 7.5) > 4: break
            round_ = k in ('can', 'can2', 'ext', 'cell', 'cup', 'mug', 'bowl', 'bucket', 'flask'); now.append((k, moved(made[k], yaw=rng.uniform(0, 6.3) if round_ else yaw + rng.normal(0, .05) + math.pi * (rng.random() < .0)), p))
        else: centre.append(wall); T += now; turn[kind] += 1; left[kind] -= 1
    # On consoles and benches
    at = eye[rng.integers(0, len(eye), 2500)]; o = at + np.concatenate([rng.uniform(-170, 170, (2500, 2)), np.zeros((2500, 1))], 1); o = o[R.clear(at, o)]; t, who, n = R.cast(o, down[None].repeat(len(o), 0)); top = o - up * t[:, None]; tops = []
    for p, k, m in zip(top, who, n):
        if len(tops) >= 12: break
        if k < 0 or m[2] < .99 or R.of[k][1] in far or any(np.linalg.norm(p - c) < 200 for c in tops) or R.moves(p, 40): continue
        g, _, _ = R.cast(np.array([p + [x, y, 3] for x, y in ((45, 0), (-45, 0), (0, 45), (0, -45))]), down[None].repeat(4, 0)); g = g[(g > 18) & (g < 75)]
        if not len(g) or not flat(p, 7) or not S.free(p - [7, 7, -2], p + [7, 7, 10]) or R.cast(p[None] + up * 3, up[None])[0][0] < 30: continue
        tops.append(p); k = {'sick': ('flask', 'dish'), 'cells': ('cup', 'bowl')}.get(room(p), ('mug', 'pad', 'cup', 'flask'))[len(tops) % (4 if room(p) == 'ship' else 2)]; T.append((k, moved(made[k], yaw=rng.uniform(0, 6.3)), p))
    # Cables from place to place on the ceiling, and some that were torn off
    def ceiling(o, d): t, who, n = R.cast(o, d); return o + d * t[:, None], np.array([k >= 0 and m[2] < -.9 and (f := L.full(L.surfs[R.of[k][0]]['tex'])) and f.split('.')[-1] not in lit and R.of[k][1] not in far for k, m in zip(who, n)])
    q = eye[rng.integers(0, len(eye), 2600)]; d = rng.normal(size=(2600, 3)); d[:, 2] = np.abs(d[:, 2]) * .5 + .15; d /= np.linalg.norm(d, axis=1)[:, None]; A, a_ = ceiling(q, d); d[:, :2] = -d[:, :2] * rng.uniform(.3, 1, (2600, 1)); d /= np.linalg.norm(d, axis=1)[:, None]; B, b_ = ceiling(q, d); floor = lambda p: R.cast(np.atleast_2d(p), down[None].repeat(len(np.atleast_2d(p)), 0))[0]; hung = []
    for a, b in zip(A[a_ & b_], B[a_ & b_]):
        if len(hung) >= 30: break
        l = np.linalg.norm(a - b); mid = (a + b) / 2
        if not 90 < l < 300 or abs(a[2] - b[2]) > 50 or any(np.linalg.norm(mid - h) < 230 for h in hung) or R.moves(a, 20) or R.moves(b, 20) or R.moves(mid, 20): continue
        deep = l * rng.uniform(.07, .14); low = sag(a - up * 5, b - up * 5, deep * 1.35, 7)
        if floor(low).min() < 105 or not R.clear(low[:-1], low[1:]).all() or not all(S.free(q - 7, q + 7) for q in sag(a - up * 5, b - up * 5, deep, 30)): continue
        side = np.cross((b - a) / l, up); pieces = clamp(a) + clamp(b); hung.append(mid)
        for k in range(rng.integers(2, 5)): r = rng.choice([.7, .95, 1.5]); o = side * rng.uniform(-1.2, 1.2); way = sag(a - up * 4 + o, b - up * 4 + o, deep * rng.uniform(.72, 1.35), 20); way[1:-1] += side * (rng.normal(0, .5, 18) + rng.uniform(-5, 5) * np.sin(np.linspace(0, math.pi, 18)))[:, None]; pieces.append(tube(way, r, 'FitRubber' if rng.random() < .8 else 'FitRed', 7))
        H.append(('Cord', pieces, None, None))
    q = np.concatenate([np.repeat(dark, 30, 0), eye[rng.integers(0, len(eye), 600)]]); d = rng.normal(size=(len(q), 3)) * [.5, .5, 0] + up; d /= np.linalg.norm(d, axis=1)[:, None]; A, a_ = ceiling(q, d); torn = []
    for a in A[a_]:
        if len(torn) >= 18: break
        high = floor(a - up)[0]
        if not 125 < high < 420 or any(np.linalg.norm(a - h) < 190 for h in torn) or any(np.linalg.norm(a - h) < 60 for h in hung) or R.moves(a, 30) or not S.free(a - [26, 26, 94], a + [26, 26, 0]): continue
        pieces = clamp(a); torn.append(a); end = None
        for k in range(rng.integers(1, 4)):
            l = min(high - 92, rng.uniform(34, 90)) * (1 if k == 0 else rng.uniform(.4, .9)); w = rng.uniform(0, 6.3); c = np.array([math.cos(w), math.sin(w), 0]); p = a - up * 4 + bow([(0, 0, 0), c * 2 - up * l * .4, c * l * .22 - up * l * .7, c * l * .1 - up * l], 16); r = rng.choice([.8, 1.1, 1.5]); pieces.append(tube(p, r, 'FitRubber', 7)); way = p[-1] - p[-2]; way /= np.linalg.norm(way)
            for _ in range(4): z = way * 2.6 + rng.normal(0, .9, 3); pieces.append(tube(np.array([p[-1] - way * .4, p[-1] + z * .5, p[-1] + z]), .16, 'FitCopper', 4))
            if end is None: end = p[-1] + way * 2
        H.append(('Hang', pieces, a, end))
    # What came down when it was hit
    q = dark[rng.integers(0, len(dark), 500)] + rng.normal(0, 70, (500, 3)) * [1, 1, 0]; t, who, n = R.cast(q, down[None].repeat(500, 0)); heap = []
    for p, k, m in zip(q - up * t[:, None], who, n):
        if len(heap) >= 16: break
        if k < 0 or m[2] < .99 or R.of[k][1] in far or any(np.linalg.norm(p - h) < 130 for h in heap) or R.moves(p, 45) or not flat(p, 14) or not S.free(p - [24, 24, 0], p + [24, 24, 20]): continue
        heap.append(p); pieces = []
        for _ in range(rng.integers(9, 17)):
            o = p + np.append(rng.normal(0, 17, 2), 0); s = rng.uniform(2.5, 9)
            if not flat(o, s * .8): continue
            if rng.random() < .68: # a bit of plate, bent
                u = np.linspace(-1, 1, 5); g = np.stack(np.meshgrid(u, u, indexing='ij'), -1); z = (g[..., 0] ** 2 * rng.uniform(0, .35) + g[..., 1] * rng.uniform(0, .18) + .18) * s + rng.normal(0, .03, (5, 5)) * s; e = g * s * [1, rng.uniform(.4, 1)] * (1 + rng.uniform(-.22, .22, (5, 5, 1))); up_ = np.concatenate([e, z[..., None]], -1); low_ = up_ - [0, 0, .45]; edge = [(0, j) for j in range(5)] + [(i, 4) for i in range(1, 5)] + [(4, j) for j in range(3, -1, -1)] + [(i, 0) for i in range(3, -1, -1)]; rings = []
                for Q, order in ((low_, (0, .5, 1)), (up_, (1, .5, 0))):
                    for f in order: rings.append([Q[2, 2] * (1 - f) + Q[i, j] * f if f != .5 else Q[2 + (i - 2 > 0) * (abs(i - 2) > 1) - (i - 2 < 0) * (abs(i - 2) > 1), 2 + (j - 2 > 0) * (abs(j - 2) > 1) - (j - 2 < 0) * (abs(j - 2) > 1)] for i, j in edge])
                x = Piece(np.array(rings), rng.choice(['FitSteel', 'FitSteel', 'FitCase', 'FitTin']), axes=(22, 22))
            else: l = rng.uniform(4, 15); x = tube(bow([(-l, 0, .8), (-l * .3, rng.normal(0, 3), .8), (l * .3, rng.normal(0, 3), .8 + rng.uniform(0, 2)), (l, 0, .8)], 7), rng.uniform(.3, .8), rng.choice(['FitSteel', 'FitRubber', 'FitCopper']), 6)
            pieces.append(x.moved(o, yaw=rng.uniform(0, 6.3)))
        if len(pieces) > 4: H.append(('Junk', pieces, None, None))
    return T + S.loose, H + [('Fix', l, None, None) for l in S.fixed], S
if __name__ == '__main__':
    for k, f in KINDS.items():
        q = f(); t = np.concatenate([p.t for p in q]); assert np.isfinite(t).all() and all((np.einsum('ij,ij->i', p.t[:, 0], np.cross(p.t[:, 1], p.t[:, 2])).sum() > 0) for p in q if not p.glow or 1), k; print(k, len(t), 'triangles', np.round(np.ptp(t.reshape(-1, 3), 0), 1), 'from', round(t[..., 2].min(), 2))

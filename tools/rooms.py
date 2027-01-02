"""rooms.py: what makes the Vortex Rikers look lived in. Bunks, toilets, tables and chairs take the place of the map's blocks of that shape, which stay solid underneath; lockers, racks, pictures, signs and pipes are new. fittings.py has the small things and the basic shapes"""
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont
import fittings
from fittings import Piece, moved, lathe, tube, slab, ring, bow

# ---- shapes
def flat(P): # as Piece counts it: how far around and along each point of a skin is
    across = np.concatenate([[0], np.cumsum(np.linalg.norm(P[:, 1:] - P[:, :-1], axis=2).max(0))]); along = np.concatenate([[0], np.cumsum(np.linalg.norm(P[1:] - P[:-1], axis=2).max(1))]); return np.stack(np.broadcast_arrays(across[None], along[:, None]), -1)
def loft(rings, tex, size=(64, 64)): # a closed skin through rings of points, with its picture wound around it
    P = np.asarray(rings, float); P = np.concatenate([P[:1] * 0 + P[0].mean(0), P, P[:1] * 0 + P[-1].mean(0)]); return Piece(P, tex, flat(P)[..., ::-1] / size)
def wave(rng, big, n=6): # folds: a height for every place, some big units from one to the next
    k, f = rng.normal(size=(n, 2)), rng.uniform(0, 6.3, n); k *= (2 * math.pi / big / np.linalg.norm(k, axis=1) * rng.uniform(.5, 1.6, n))[:, None]; return lambda x, y: sum(np.sin(k[i, 0] * x + k[i, 1] * y + f[i]) for i in range(n)) / math.sqrt(n)
def pad(w, d, h, tex, r=2.2, tufts=(0, 0), deep=.9, size=(64, 64), rng=None, soft=.25, n=22): # a cushion: its foot at 0, with round edges, and dents where it is stitched
    y = np.linspace(-1, 1, 15); q = np.linspace(0, math.pi / 2, 4); D, H = d / 2, h / 2
    loop = [(s * v * (D - r), H) for s, v in ((-1, t) for t in y)] + [(-(D - r) - r * math.sin(a), H - r + r * math.cos(a)) for a in q[1:]] + [(-(D - r) - r * math.cos(a), -H + r - r * math.sin(a)) for a in q] + [(v * (D - r), -H) for v in np.linspace(-1, 1, 5)[1:-1]] + [(D - r + r * math.sin(a), -H + r - r * math.cos(a)) for a in q] + [(D - r + r * math.cos(a), H - r + r * math.sin(a)) for a in q[:-1]]
    c = np.array(loop + loop[:1]); rings = []; f = wave(rng or np.random.default_rng(5), 26); xs = [-w / 2 + r - r * math.cos(a) for a in q] + list(np.linspace(-w / 2 + r, w / 2 - r, n)[1:-1]) + [w / 2 - r + r * math.cos(a) for a in q[::-1]]
    for x in xs:
        e = max(0, abs(x) - w / 2 + r) / r; s = math.sqrt(max(0, 1 - e * e)); p = c * [(D - r + r * s) / D, (H - r + r * s) / H]; z = p[:, 1] + H; top = np.clip((p[:, 1] / H - .2) / .8, 0, 1)
        if tufts[0]: z = z - top * deep * sum(np.exp(-((x - (i + .5) / tufts[0] * w + w / 2) ** 2 + (p[:, 0] - (j + .5) / tufts[1] * d + D) ** 2) / 7) for i in range(tufts[0]) for j in range(tufts[1]))
        rings.append(np.stack([np.full(len(p), x), p[:, 0], z + top * soft * f(x, p[:, 0])], -1))
    return loft(rings, tex, size)
def pillow(w, d, h, tex, rng, size=(64, 64)):
    f = wave(rng, 15); a = np.linspace(0, 2 * math.pi, 29); u = np.linspace(-1, 1, 15); rings = []
    for x in u[1:-1]:
        s = (1 - abs(x) ** 3.2) ** (1 / 3.2); c, n = np.cos(a), np.sin(a); y = np.sign(c) * np.abs(c) ** .7 * d / 2 * (.9 + .1 * s); z = np.sign(n) * np.abs(n) ** 1.1 * h / 2 * s; z = np.where(z > 0, z * (1 + .16 * f(x * w / 2, y)), np.maximum(z, -h * .28)); rings.append(np.stack([np.full(len(a), x * w / 2 * (1 - .05 * c * c)), y, z + h * .28], -1))
    return loft(rings, tex, size)
def cloth(G, tex, thick=.7, size=(64, 64)): # a sheet of any form: a grid of places, made thick
    G = np.asarray(G, float); a, b = np.gradient(G, axis=0), np.gradient(G, axis=1); n = np.cross(a, b); n /= np.maximum(np.linalg.norm(n, axis=2), 1e-9)[..., None]; low = G - n * thick; return loft(np.concatenate([G, low[:, ::-1], G[:, :1]], 1), tex, size)
def taper(a, b, h, tex, shift=(0, 0), r=1.2, size=(32, 32)): # from one oblong up to another
    rows = []
    for k, (w, d) in ((0, (a[0] * .9, a[1] * .9)), (.04, a), (.96, b), (1, (b[0] * .9, b[1] * .9))): c = np.array([(sx * (w / 2 - r) + r * math.cos(q), sy * (d / 2 - r) + r * math.sin(q)) for sx, sy, o in ((1, 1, 0), (-1, 1, 1), (-1, -1, 2), (1, -1, 3)) for q in (math.pi / 2 * (o + i / 3) for i in range(4))]); c = np.concatenate([c, c[:1]]); rows.append(np.concatenate([c + np.multiply(shift, k), np.full((len(c), 1), k * h)], 1))
    return loft(rows, tex, size)
def card(w, h, tex, box, rng=None, curl=0, z=0): # something flat with a picture, standing in x and z, seen from +y, where x goes to the right as the engine has it. box: its part of the picture, left, top, right, bottom, 0 to 1
    u, v = np.linspace(-1, 1, 9), np.linspace(-1, 1, 9); f = wave(rng, max(w, h)) if rng is not None else lambda x, y: 0 * x; X, Z = np.meshgrid(u, v, indexing='ij'); Y = .35 + curl * (.25 * f(X * w / 2, Z * h / 2) + .9 * np.clip(np.abs(X) + np.abs(Z) - 1.5, 0, 1) * (1 + X * Z * .6)); F = np.stack([X * w / 2, Y, Z * h / 2 + z], -1)
    back = F * [1, 0, 1]; P = np.concatenate([F, back[:, ::-1], F[:, :1]], 1); W = np.stack([box[0] + (box[2] - box[0]) * (P[..., 0] / w + .5), box[1] + (box[3] - box[1]) * (.5 - (P[..., 2] - z) / h)], -1); P = np.concatenate([P[:1] * 0 + P[0].mean(0), P, P[:1] * 0 + P[-1].mean(0)]); return Piece(P, tex, np.concatenate([W[:1], W, W[-1:]]))
def rod(a, b, r, tex='FitSteel', n=8): return tube(np.linspace(a, b, 3), r, tex, n)
def bar(path, r, tex='FitSteel', n=7, bend=3): # a pipe with round corners
    p = [np.array(q, float) for q in path]; out = [p[0]]
    for a, b, c in zip(p, p[1:], p[2:]): u, v = (a - b) / np.linalg.norm(a - b), (c - b) / np.linalg.norm(c - b); k = min(bend, np.linalg.norm(a - b) * .45, np.linalg.norm(c - b) * .45); out += [b + u * k * (1 - t) ** 2 + v * k * t ** 2 for t in (0, .33, .67, 1)]
    return tube(np.array(out + [p[-1]]), r, tex, n)
def screws(*at, tex='FitSteel', r=.7): return [lathe([(0, 0), (r, 0), (r * .8, .5), (0, .6)], tex, 7).moved(p, roll=-math.pi / 2) for p in at] # on what faces +y
def upto(l, M, at): # somewhere else, turned. M: where x, y and z go, in rows
    out = []
    for p in l: r = object.__new__(Piece); r.__dict__.update(p.__dict__); r.t = p.t @ np.asarray(M, float) + at; out.append(r)
    return out

# ---- in place of the map's own. Each in the axes of the block it stands for
CLOTH, STEEL, SKIN = 'GenIn.Cloth.Gclth2d', 'PlayrShp.Base.Bstl23c', 'GenIn.Cloth.Vblnkt1'
def blanket(rng, x0, x1, y0, y1, z, drop, tex='FitWool', how='made'): # y1: the edge it may hang over, by so much
    f, g = wave(rng, 17), wave(rng, 40); s = np.linspace(0, abs(y1 - y0) + drop + 1.5, 20); side = np.sign(y1 - y0); X = np.linspace(x0, x1, 22); L = abs(y1 - y0); G = np.zeros((22, 20, 3))
    for i, x in enumerate(X):
        o = np.minimum(s, L); h = np.clip(s - L, 0, None); bulge = .9 * f(np.full(20, x), s) + .7 * g(np.full(20, x), s); skew = 2.2 * g(np.full(20, x), s * 0) if how != 'made' else 0
        G[i] = np.stack([x + 1.3 * g(s, np.full(20, x)) * (how != 'made'), y0 + side * (o + np.minimum(h, 1.5) + .5 * np.abs(bulge) * (h > 1) + (skew if how != 'made' else 0) * (s < L)), z + .9 + np.clip(bulge, -.5, 2.5) * np.where(s > L, .2, 1) * (1 if how == 'made' else 1.7) - np.clip(h - 1.5, 0, None) * (1 + .1 * math.sin(x * .3))], -1)
    return cloth(G if side > 0 else G[:, ::-1], tex)
def folded(rng, w, d, n, tex='FitWool'): return [pad(w * rng.uniform(.95, 1), d * rng.uniform(.95, 1), 1.9, tex, .9, soft=.3, rng=rng, n=9).moved((rng.normal(0, .5), rng.normal(0, .5), k * 1.65), yaw=rng.normal(0, .04)) for k in range(n)]
def heap(rng, r, h, tex): # clothes on the floor
    a = np.linspace(0, 2 * math.pi, 31); f, g = wave(rng, 9, 8), wave(rng, 5, 8); rows = []
    for k in np.linspace(0, 1, 11): R = r * (1 - k ** 2.2) * (1 + .16 * f(np.cos(a) * r * 2, np.sin(a) * r * 2)); R = np.append(R[:-1], R[0]); x, y = R * np.cos(a), R * np.sin(a) * .8; z = h * k ** .8 * (1 + .22 * g(x, y)) * (k > 0); z = np.append(z[:-1], z[0]); rows.append(np.stack([x, y, z], -1))
    return loft(rows, tex)
def bunk(rng, wall, k, broken=False): # two beds side by side, head at -x, 128 by 96; the top at 8, where the heads lie at 16. wall: +1 if that is at +y. k: how it was left
    o = [slab(125, 93, 1.4, 1, STEEL, .3, z=.6, fit=(128, 128))] + [slab(128, 3.4, 5.2, .8, STEEL, .5, fit=(128, 128)).moved((0, s * 46.3, 0)) for s in (-1, 1)] + [slab(3.4, 92, 5.2, .8, STEEL, .5, fit=(128, 128)).moved((s * 62.3, 0, 0)) for s in (-1, 1)]
    o += [slab(96, 2.4, 7.6, .7, STEEL, .5, fit=(128, 128)).moved((-14, 0, .5))] + [slab(40, 92, 5, 1, STEEL, .6, z=1.4, fit=(128, 128)).moved((-43, 0, 0))] # between them, and under the heads
    for s in (-1, 1): # at the feet a box for what one owns
        o += [slab(27, 44.5, 7.2, 1, 'FitLocker', .6, fit=(64, 64)).moved((48.6, s * 23.2, .9)), slab(1.4, 9, 1.6, .5, 'FitSteel', .3).moved((34.6, s * 23.2, 4)), tube(bow([(48, s * 23 - 4, 8), (48, s * 23 - 4, 9.6), (48, s * 23 + 4, 9.6), (48, s * 23 + 4, 8)], 8), .45, 'FitSteel', 6)]
        if broken and s == 1: continue
        lift = pad(97, 42.5, 6.4, CLOTH, 2.4, (7, 3), 1, (128, 128), rng, .35); t = lift.t; t[..., 2] += 1.9 + np.clip(-25 - t[..., 0], 0, 9) * .58; t[..., 0] -= 13.8; t[..., 1] += s * 23.3; o.append(lift) # it rises with the head of the bed
        way = (k // (1 if s == 1 else 5) + (s == 1)) % 5; z = 8.3
        if not broken: o += [p.moved((-50 + rng.normal(0, 1), s * 23 + rng.normal(0, 3), 13.4), yaw=rng.normal(0, .14)) for p in [pillow(17, 29, 7, 'FitLinen', rng)]]
        front = -wall; hang = s == front
        if way == 0: o.append(blanket(rng, -28, 33.5, s * 23 - front * 20.5, s * 23 + front * (24.5 if hang else 20), z, rng.uniform(6, 15) if hang else 0))
        elif way == 1: o += moved(folded(rng, 21, 30, 3), (20, s * 23, z - .2))
        elif way == 2: o.append(blanket(rng, rng.uniform(-22, -8), 30, s * 23 - front * 13, s * 23 + front * (24.5 if hang else 18), z, rng.uniform(12, 22) if hang else 0, how='thrown'))
        elif way == 3: o += [heap(rng, 15, 6, 'FitWool').moved((8 + rng.uniform(-14, 14), s * 23, z - .6), yaw=rng.uniform(0, 6)), *moved(folded(rng, 13, 15, 2, 'FitOrange'), (-22, s * 23, z + 1))]
    y = -wall * 45; back = wall * 47; o += [rod((x, y, 1), (x, back, -26), 1.1) for x in (-52, 52)] if not broken else [] # it is held from below
    return o
def toilet(rng, k): # of steel, with a basin on top, as prisons have them: the wall at y = 64, the floor at -72
    f = -72; o = [slab(42, 25, 36, 3, STEEL, 1.2, fit=(128, 128)).moved((0, 51.2, f)), slab(44, 27.4, 2.6, 4, STEEL, .9, z=36, fit=(128, 128), rows=[(1e3, 0), (1, 0), (0, .9), (0, 1.9), (.7, 2.6), (3.2, 2.6), (4.8, .2), (7.5, -2.6), (1e3, -3.4)]).moved((0, 50.1, f))]
    a = np.linspace(0, 2 * math.pi, 29); egg = lambda w, l, z, y: np.stack([w * np.cos(a), y + np.where(np.sin(a) < 0, l, l * .72) * np.sin(a), np.full(29, z)], -1)
    o.append(loft([egg(8, 9, f, 30), egg(8.6, 10, f + .8, 30), egg(8, 10, f + 7, 29), egg(12.5, 17, f + 17, 27), egg(14.4, 21, f + 20.6, 26), egg(14.6, 21.4, f + 21.6, 26), egg(13.8, 20.6, f + 22.3, 26), egg(10.3, 16, f + 22, 26), egg(9.4, 14.8, f + 20.6, 26), egg(7, 10, f + 14, 28), egg(3, 4, f + 11.5, 30)], STEEL, (64, 64)))
    o += [lathe([(0, 0), (1.5, 0), (1.3, 1), (0, 1.1)], 'FitSteel', 10).moved((x, 38.6, f + 31), roll=math.pi / 2) for x in (-3.5, 3.5)] + [bar([(0, 58, f + 38), (0, 58, f + 44), (0, 50.5, f + 45), (0, 50.5, f + 42.5)], .85, bend=2.4)] + [rod((x, 57.6, f + 38), (x, 57.6, f + 40.4), .9) for x in (-5.5, 5.5)]
    o += [lathe([(0, 0), (1.2, 0), (1.5, .3), (1.5, 1), (0, 1)], 'FitRubber', 9).moved((0, 50.5, f + 35.3))] + screws(*((s * 18.5, 38.3, f + z) for s in (-1, 1) for z in (4, 32)), r=.8)[::1]
    o = [p.moved() for p in o]; roll = lathe([(.9, 0), (2.3, 0), (2.3, 4.6), (.9, 4.6), (.9, 0)], 'FitLinen', 14)
    if k % 3: o += [roll.moved((-21.2, 46 + k, f + 27), pitch=math.pi / 2), rod((-21, 46 + k, f + 27), (-27, 46 + k, f + 27), .4)]
    return o
def couch(rng, k, floor): # one to operate on, between two rows of instruments; the same block as the bunks, the floor at so much below it
    o = [pad(30, 42, 6.2, SKIN, 2.2, (0, 0), size=(128, 128), rng=rng).moved((-48, 0, 6.2), pitch=.07), pad(52, 42, 6.2, SKIN, 2.2, size=(128, 128), rng=rng).moved((-6, 0, 2.6)), pad(42, 42, 6.2, SKIN, 2.2, size=(128, 128), rng=rng).moved((42.3, 0, 2.6))] + [slab(122, 36, 2.2, 1.6, 'FitSteel', .6).moved((0, 0, .6))]
    for s in (-1, 1):
        o += [bar([(-58, s * 22.5, 2), (-58, s * 23.8, 3.2), (60, s * 23.8, 3.2), (60, s * 22.5, 2)], .8, bend=1), slab(74, 20, 1.4, 2, 'FitSteel', .3, rows=[(1e3, 0), (1, 0), (.3, .5), (0, 2), (.25, 2.2), (.7, 2), (1.6, .6), (1e3, .6)]).moved((s * 8, s * 37, 4.4))] + [bar([(x, s * 20, 1.6), (x, s * 37, 1.6), (x, s * 37, 4.6)], 1, bend=2) for x in (s * 8 - 24, s * 8 + 24)]
        for _ in range(7): x, l = s * 8 + rng.uniform(-31, 31), rng.uniform(4, 8); o.append(rod((0, -l / 2, 0), (0, l / 2, 0), .3, n=5).moved((x, s * 37 + rng.uniform(-4, 4), 5.4), yaw=rng.normal(0, .25)))
        o += moved(fittings.flask(), (s * 8 + s * 30, s * 41, 5)) + moved(fittings.bowl(), (s * 8 - s * 29, s * 36, 5)); o.append(tube(bow([(28 * s + 6, s * 21, 9), (28 * s + 6, s * 27, 8), (28 * s + 6, s * 25, -2), (28 * s + 7, s * 24.5, -9)], 9), [1.3] * 9, 'FitLeather', 6)) # a strap that hangs down
    h = floor - 1; return o + [slab(44, 30, 5, 3, STEEL, 1.2, fit=(64, 64)).moved((0, 0, -floor)), lathe([(0, 4), (9, 4), (8, 6), (6.5, 7), (6.5, h * .55), (5, h * .57), (5, h), (11, h + 1.5), (0, h + 1.5)], 'FitSteel', 22).moved((0, 0, -floor)), *(ring(6.1, .5, 'FitRubber', (0, 0, -floor + h * .5 - i * 1.5), 18) for i in range(4))]
def helm(): # a chair at a console: the back at +x, the floor at -16
    o = [lathe([(0, 0), (13, 0), (13.4, .7), (12.6, 2), (5, 3.4), (4.2, 5), (4.2, 15), (3, 15.6), (3, 24), (0, 24)], 'FitSteel', 26).moved((0, 0, -16)), *(ring(3.9 + .3 * (i % 2), .55, 'FitRubber', (0, 0, -.2 + i * 1.05), 18) for i in range(7))] + [lathe([(0, 0), (1, 0), (.8, .6), (0, .7)], 'FitSteel', 7).moved((10.6 * math.cos(a), 10.6 * math.sin(a), -13.9)) for a in np.arange(6) * math.pi / 3]
    s = math.atan2(7.7, 31.7); b = math.atan2(21.4, 7.3); o += [pad(33, 28, 5.6, 'FitLeather', 2.2, (3, 3), .8).moved((-7.6, 0, 12), pitch=s), slab(30, 27, 2.4, 3, 'FitLocker', .9).moved((-6.8, 0, 9.4), pitch=s)]
    o += [pad(25, 27, 5, 'FitLeather', 2.2, (3, 3), .8).moved((14.4, 0, 31), pitch=b), slab(33, 25, 2.6, 4, 'FitLocker', 1, fit=(32, 32)).moved((17.6, 0, 31.5), pitch=b), pad(12, 19, 4.6, 'FitLeather', 2).moved((21, 0, 51), pitch=b), *(rod((19.5, y, 40), (23.5, y, 52), .8) for y in (-5, 5))]
    for y in (-16.6, 16.6): o += [bar([(6, y * .8, 13), (6, y, 15), (4.5, y, 29), (-15, y, 27.5)], 1.1, bend=3), pad(21, 5, 2.6, 'FitLeather', 1.1, n=9).moved((-5.5, y, 28.6), pitch=.06)]
    return o + [*(bar([(-20, y, 12), (-26.5, y, 9), (-31, y, -9), (-36, y, -10.5)], .9, bend=3) for y in (-9, 9)), slab(13, 23, 1.5, 1.5, 'FitSteel', .5).moved((-33, 0, -11), pitch=-.12), pad(15, 21, 3, 'FitLeather', 1.3, n=9).moved((-25.6, 0, 1.5), pitch=1.28)]
def electric(rng): # the chair: who sits in it looks along +y; the floor at -64
    o = [slab(97, 97, 13, 3, 'PlayrShp.Ceiling.Hull3', 1.5, z=-38.5, fit=(128, 128)), slab(102, 102, 4.5, 4, STEEL, 1.4, z=-40.5, fit=(128, 128)), slab(100, 100, 3, 4, 'FitSteel', 1, z=-26.6, rows=[(1e3, 0), (.5, 0), (0, .6), (0, 2), (.6, 2.6), (4, 2.6), (4.6, 2), (1e3, 2)], fit=(64, 64))]
    o += [taper((16, 18), (13, 15), 25, STEEL, (-9, 0)).moved((55, 0, -64)), taper((16, 18), (13, 15), 25, STEEL, (9, 0)).moved((-55, 0, -64)), taper((18, 16), (15, 13), 25, STEEL, (0, 9)).moved((0, -55, -64)), *(slab(24, 24, 2, 3, 'FitRubber', .6).moved(p) for p in ((56, 0, -64), (-56, 0, -64), (0, -56, -64)))]
    for s in (-1, 1):
        o += [taper((15, 15), (12, 13), 72, STEEL, r=3, size=(64, 64)).moved((s * 24, -24, -25)), slab(13.5, 14.5, 2, 3, 'FitSteel', .7).moved((s * 24, -24, 46.5)), lathe([(0, 0), (2.6, 0), (2.9, 1), (2.2, 1.8), (3, 2.6), (2.2, 3.5), (2.8, 4.4), (1.8, 5.4), (1, 6.4), (0, 6.6)], 'FitLinen', 14).moved((s * 24, -24, 48.4))]
        o += [rod((s * 20, 17, -24.5), (s * 20, -4, -4), 1.9), slab(8, 9, 1.6, 1.5, 'FitSteel', .5).moved((s * 20, 17.5, -24.6)), rod((s * 16, -21, -2), (s * 16, -21, 46), 1.3)]
        o += [tube(bow([(s * 18, -17, z), (s * 15, -13, z - 1), (s * 21, -13, z - 7), (s * 20, -14, z - 15)], 10), 1.3, 'FitLeather', 6) for z in (18, 33)] + [ring(2.3, .5, 'FitSteel', (0, 0, 0), 12).moved((s * 20, -14, z - 17), roll=1.57) for z in (18, 33)]
    o += [pad(46, 25, 6.5, 'FitLeather', 2.4, (4, 2), .9).moved((0, -4, -2.3)), slab(48, 26, 3.4, 2, STEEL, 1).moved((0, -4, -5)), pad(30, 15, 4, 'FitLeather', 1.8, (3, 2), .7).moved((0, -19.5, 24), roll=-1.57), pad(30, 12, 4, 'FitLeather', 1.8).moved((0, -19.5, 7), roll=-1.57), slab(7.5, 7.5, 80, 1.4, 'FitSteel', .6, z=-25, fit=(64, 64)).moved((0, -32, 0)), slab(7, 31, 7, 1.4, 'FitSteel', .8, fit=(64, 64)).moved((0, -19, 49))]
    o += [lathe([(0, 6.4), (3, 6.2), (7.5, 4.6), (10.6, 1.8), (11.4, 0), (10.7, -.5), (9.6, 1.4), (6.8, 3.4), (0, 4.8)], 'FitSteel', 24).moved((0, -8, 42)), ring(11, .7, 'FitLeather', (0, -8, 41.9), 22), *(lathe([(0, 0), (1.3, 0), (1.3, 2.4), (.6, 3), (0, 3)], 'FitCopper', 9).moved((9.2 * math.cos(a) * .7, -8 + 9.2 * math.sin(a) * .7, 46)) for a in (.5, 2.1, 3.7, 5.3))]
    for s, x in ((1, 9.2), (-1, -9.2)): o.append(tube(np.concatenate([bow([(x * .55, -4, 48), (x, -6, 60), (s * 20, -20, 64), (s * 24, -24, 54.5)], 14)]), .7, 'FitRed' if s > 0 else 'FitRubber', 7)); o.append(tube(bow([(s * 24, -25, 54), (s * 38, -40, 56), (s * 36, -40, 0), (s * 30, -40, -24.5)], 18), .9, 'FitRubber', 7))
    o += moved(fuses(16, 8, 20, lambda: [])[0:3], (34, -42, -14), yaw=math.pi / 2)
    return o
def ruined(rng): # a mattress that was torn from its bed and lies on the toilet
    m = pad(92, 42, 7.5, CLOTH, 2.4, (7, 3), 1, (128, 128), rng, .7, 34); x = m.t[..., 0]; m.t[..., 2] += 1.1 * np.sin(x * .07) - np.clip(x - 20, 0, None) ** 2 * .028; return [m]

# ---- new: on the wall. x along it, y away from it, z up, the middle at 0
def picture(k, w, h): return lambda rng: [card(w, h, 'FitPost', (k % 4 / 4, k // 4 / 2, k % 4 / 4 + .25, k // 4 / 2 + .5), rng, .8)] + [slab(3.2, .9, .25, .2, 'FitLinen', .08).moved((x * w * .46, .6, z * h * .46), roll=-math.pi / 2, yaw=0) for x, z in ((-1, 1), (1, 1))]
def sign(k, w=28, h=14): return lambda rng: [slab(w, h, 1.3, 1, 'FitSteel', .35).moved((0, 0, 0), roll=-math.pi / 2), card(w - 1.6, h - 1.6, 'FitSign', (k % 2 / 2, k // 2 / 4, k % 2 / 2 + .5, k // 2 / 4 + .25)).moved((0, 1.15, 0))] + screws(*((x * (w / 2 - 1.4), 1.5, z * (h / 2 - 1.4)) for x in (-1, 1) for z in (-1, 1)), r=.5)
def tally(rng): # days, scratched into the wall
    o = []; n = rng.integers(3, 7)
    for r in range(rng.integers(2, 4)):
        for g in range(n):
            x = (g - n / 2) * 7.4 + rng.normal(0, .4); z = 6 - r * 8 + rng.normal(0, .4); full = r < 1 or g < n - 2
            o += [rod((x + i * 1.25 + rng.normal(0, .12), .55, z - 2.7 + rng.normal(0, .2)), (x + i * 1.25 + rng.normal(0, .2), .55, z + 2.7 + rng.normal(0, .2)), .17, 'FitChalk', 4) for i in range(4 if full else rng.integers(1, 4))] + ([rod((x - 1, .6, z - 2.2), (x + 4.9, .6, z + 2.2), .17, 'FitChalk', 4)] if full else [])
    return o
def shelf(rng): # with books and a few other things
    o = [slab(38, 9, 1.1, .6, 'FitSteel', .3).moved((0, 5.2, 0)), slab(38, 1, 2.6, .3, 'FitSteel', .25).moved((0, 9.4, .2))] + [tube(np.array([(x, .6, -7), (x, 1, -6.6), (x, 7.6, -.2), (x, 8.2, 0)]), .55, 'FitSteel', 6) for x in (-14, 14)]; x = -17
    while x < 5: w, h = rng.uniform(1.1, 2.6), rng.uniform(7.5, 10.5); lean = rng.random() < .18; o += [p.moved((x + w / 2, 4.9, 1.1), pitch=.2 if lean else 0) for p in book(rng, w, h)]; x += w + .15 + 2 * lean
    return o + moved(rng.choice([fittings.cup, fittings.bowl, fittings.flask])(), (10 + rng.uniform(-2, 2), 5, 1.1), yaw=rng.uniform(0, 6))
def book(rng, w, h): t = str(rng.choice(['FitRed', 'FitBlue', 'FitSand', 'FitLeather'])); return [slab(w, 6.4, h, .25, t, .15), slab(w * .72, 6.2, h + .05, .1, 'FitLinen', .05).moved((0, .35, -.0))]
def towel(rng): # on a rail
    f = wave(rng, 7); u, s = np.linspace(-8, 8, 20), np.linspace(-15, 17, 24); G = np.array([[(x + .3 * f(x, t), 3.5 + np.sign(t) * (1.1 + .35 * f(x * 1.6, t * .3)) * min(abs(t) / 1.5, 1), 1 - max(abs(t) - 1, 0) + (1 - min(abs(t), 1)) * .4) for t in s] for x in u]); return [bar([(-13, 0, 0), (-13, 3.5, 0), (13, 3.5, 0), (13, 0, 0)], .6, bend=1.5), cloth(G, str(rng.choice(['FitLinen', 'FitWool'])), .5)]
def overall(rng): # a prisoner's, on a hook
    f = wave(rng, 8); a = np.linspace(0, 2 * math.pi, 29)
    def body(rows, x0=0):
        R = []
        for z, x, w, d in rows: c, q = np.cos(a), np.sin(a); k = 1 + .17 * f(c * 9 + x0, np.full(29, z * .22)); R.append(np.stack([x0 + x + w * np.sign(c) * np.abs(c) ** .8 * (1 + .04 * k), 3.4 + d * q * k, z + .5 * f(c * 6 + x0, q * 0)], -1)); R[-1][-1] = R[-1][0]
        return loft(R, 'FitOrange')
    o = [body([(.6, 0, 2.2, 1.3), (-.6, 0, 4.6, 1.9), (-2.6, 0, 7.4, 2.3), (-6, 0, 8.2, 2.6), (-14, 0, 7.6, 2.8), (-22, 0, 7, 2.6), (-27, 0, 7.6, 2.7), (-31, 0, 7.9, 2.4)])] + [body([(-28, 0, 3.9, 2.3), (-36, s * .3, 3.9, 2.4), (-46, s * .7, 3.6, 2.2), (-57, s, 3.5, 2), (-58.5, s, 3.7, 2.1)], s * 3.9) for s in (-1, 1)]
    for s in (-1, 1): p = bow([(s * 5.2, 3.2, -2.6), (s * 9.4, 3.5, -5), (s * 10, 4, -16), (s * 9, 4.6, -27)], 13); o.append(tube(p, [1.6, 2.1, 2.4, 2.5, 2.4, 2.3, 2.2, 2.2, 2.1, 2, 2.1, 2.2, 2.3], 'FitOrange', 12, 30))
    return o + [tube(bow([(0, 0, 1), (0, 3.4, .4), (0, 4.6, 1), (0, 4.4, 3)], 8), .5, 'FitSteel', 6), slab(4, 6, 1, .8, 'FitSteel', .3).moved((0, 0, 1), roll=-math.pi / 2)]
def mirror(rng): return [slab(19, 26, .9, 1.5, 'FitSteel', .3).moved((0, 0, 0), roll=-math.pi / 2), slab(17.4, 24.4, .4, 1.2, 'FitMirror', .15).moved((0, .75, 0), roll=-math.pi / 2)] + screws((-8.4, 1, 11.8), (8.4, 1, 11.8), (-8.4, 1, -11.8), (8.4, 1, -11.8), r=.5)
def fuses(w, d, h, more=lambda: []): # a box with a door in front
    o = [slab(w, d, h, 1, 'FitLocker', .7, fit=(w * 2, h * 2)).moved((0, d / 2, -h / 2)), slab(w - 2.4, 1.2, h - 2.4, .8, 'FitLocker', .5, fit=(w, h)).moved((0, d + .3, -h / 2 + 1.2)), slab(1.5, 1.5, 4.5, .5, 'FitSteel', .4).moved((w * .34, d + 1.4, -2))] + [lathe([(0, 0), (.6, 0), (.6, 3.4), (0, 3.4)], 'FitSteel', 8).moved((-w / 2 + .7, d + .6, z)) for z in (-h * .33, h * .2)]; return o + more()
def board(rng, high): # a fuse box; its pipes go up to the ceiling, which is so much above
    o = fuses(24, 7, 34) + [card(9, 9, 'FitSign', (.5, .25, .75, .5)).moved((-2, 7.9, 4))]
    for x in (-7, 0, 7): o += [rod((x, 3.5, 16.5), (x, 3.5, high), 1.3), lathe([(0, 0), (2, 0), (2, 2.4), (0, 2.4)], 'FitSteel', 10).moved((x, 3.5, 16.6)), slab(5, 3.4, 1.6, .5, 'FitSteel', .4).moved((x, 1.9, high * .55))]
    return o + [lathe([(0, 0), (2.2, 0), (2, 1), (0, 1.3)], 'FitRed', 12).moved((-7, 7.9, -10), roll=-math.pi / 2), lathe([(0, 0), (1.5, 0), (1.4, .6), (0, .8)], 'FitGlow', 10, glow=.7).moved((-1, 7.9, -10), roll=-math.pi / 2)]
def talk(rng): # to speak to other decks
    return [slab(13, 4, 19, 1, 'FitLocker', .8, fit=(40, 40)).moved((0, 2, -9.5)), *(slab(8, .5, .7, .2, 'FitRubber', .2).moved((0, 4.1, z)) for z in np.arange(1.5, 7.6, 1.2)), lathe([(0, 0), (1.2, 0), (1, .8), (0, 1)], 'FitRed', 10).moved((-3, 4, -2.2), roll=-math.pi / 2), lathe([(0, 0), (.8, 0), (.7, .5), (0, .6)], 'FitGlow', 9, glow=1).moved((2.5, 4, -2.2), roll=-math.pi / 2),
        slab(3.4, 2.6, 11, 1, 'FitRubber', .8).moved((9.5, 3, -6)), tube(np.array([(9.5 - 5 * t + 1.1 * math.cos(t * 70), 3.4 + 1.1 * math.sin(t * 70), -6 - 9 * math.sin(math.pi * t * .96) - .5) for t in np.linspace(0, 1, 90)]), .3, 'FitRubber', 5)]
def reel(rng): # a hose against fire
    o = [slab(32, 32, 1.6, 3, 'FitExt', .7, fit=(900, 900)).moved((0, 0, 0), roll=-math.pi / 2), lathe([(0, 1), (3, 1), (3, 9), (4.4, 9.4), (4.4, 10.6), (0, 11)], 'FitSteel', 18).moved((0, 0, 0), roll=-math.pi / 2), *(lathe([(4, 0), (14, 0), (14.4, .5), (14, 1), (4, 1), (4, 0)], 'FitExt', 30, [.9] * 6).moved((0, y, 0), roll=-math.pi / 2) for y in (1.6, 8.6))]
    o += [ring(R, 1.15, 'FitRubber', (0, 0, 0), 30).moved((0, y, 0), roll=math.pi / 2) for y in (3.6, 5.9, 8) for R in (6.2, 8.5, 10.8)]; return o + [tube(bow([(10.8, 6, 0), (11.5, 6.5, -10), (13, 7, -18), (9, 7, -23)], 14), 1.15, 'FitRubber', 9), lathe([(0, 0), (1.5, 0), (1.5, 2), (1.1, 3), (.8, 7), (1, 7.4), (0, 7.4)], 'FitSteel', 12).moved((9.2, 7, -22.6), pitch=-2.3)]
def clip(rng): return [slab(11, 15, .7, .6, 'FitSand', .2).moved((0, .4, 0), roll=-math.pi / 2), *(card(9.4 + .0 * i, 12.5, 'FitNote', (0, 0, .5, .5) if i else (.5, 0, 1, .5), rng, .5).moved((rng.normal(0, .2), 1 + .3 * i, -.8), pitch=rng.normal(0, .03)) for i in (0, 1)), slab(5, 2.2, 1.2, .5, 'FitSteel', .3).moved((0, 1.2, 6.8), roll=-math.pi / 2)]
def notes(rng): # a board with papers
    o = [slab(44, 30, 1.4, 1, 'FitSteel', .5).moved((0, 0, 0), roll=-math.pi / 2), slab(41.6, 27.6, .5, .5, 'FitSand', .2).moved((0, 1.2, 0), roll=-math.pi / 2)]
    for k, (x, z) in enumerate(((-14, 5), (-3, 6), (9, 4), (16, -5), (-11, -7), (3, -7))): w = rng.uniform(7.5, 9.5); o += [card(w, w * 1.3, 'FitNote', (k % 2 / 2, k // 2 % 2 / 2, k % 2 / 2 + .5, k // 2 % 2 / 2 + .5), rng, .7).moved((x, 1.7, z), pitch=rng.normal(0, .07)), lathe([(0, 0), (.45, 0), (.5, .7), (0, .8)], str(rng.choice(['FitRed', 'FitBlue'])), 8).moved((x, 2.2, z + w * .55), roll=-math.pi / 2)]
    return o
def chest(rng): return [slab(26, 9, 30, 1.2, 'FitMedic', .8, fit=(26, 30)).moved((0, 4.5, -15)), slab(24, 1, 28, 1, 'FitMedic', .5, fit=(26, 30)).moved((0, 9.2, -14)), slab(1.2, 1.4, 4, .4, 'FitSteel', .3).moved((9.6, 10, -2))]
def risers(rng, high, low): # pipes from floor to ceiling, with a valve
    o, x = [], -11
    for k in range(rng.integers(3, 5)):
        r = float(rng.choice([1.5, 2.2, 3.2])); t = str(rng.choice(['FitSteel', 'FitSteel', 'FitRed', 'FitTinny'])); x += r; y = 2.2 + r
        o += [rod((x, y, -low), (x, y, high), r, t, 12)] + [lathe([(0, 0), (r + 1.1, 0), (r + 1.1, 1.7), (0, 1.7)], 'FitSteel', 14).moved((x, y, z)) for z in (-low + 1, high - 3, rng.uniform(-low * .3, high * .5))]
        if k == 1 or r > 3: z = rng.uniform(-8, 4); o += [lathe([(0, 0), (r + 1.6, 0), (r + 2, 1.4), (r + 2, 6), (r + 1.6, 7.4), (0, 7.4)], 'FitSteel', 14).moved((x, y, z)), rod((x, y + r, z + 3.7), (x, y + r + 5.5, z + 3.7), .7), ring(4.2, .6, 'FitRed', (0, 0, 0), 20).moved((x, y + r + 5.4, z + 3.7), roll=math.pi / 2), *(rod((x - 4 * math.cos(a), y + r + 5.4, z + 3.7 - 4 * math.sin(a)), (x + 4 * math.cos(a), y + r + 5.4, z + 3.7 + 4 * math.sin(a)), .4, 'FitRed', 6) for a in (.4, 1.45, 2.5))]
        x += r + rng.uniform(1, 2.4)
    return o + [slab(x + 14, 2, 2.4, .6, 'FitSteel', .5).moved(((x - 11) / 2, 1.2, z)) for z in (high * .62, -low * .55)]
# new: on the floor, against a wall. The same axes, 0 on the floor at the wall
def lockers(n, half=18.5): # one may be open
    def make(rng):
        o, W, D, H = [], half, 17, 78; ajar = int(rng.integers(0, n + 1))
        for k in range(n):
            x = (k - (n - 1) / 2) * W
            if k != ajar: o += [slab(W - .3, D, H, .7, 'FitLocker', .5, z=3, fit=(W, H * 1)).moved((x, D / 2 + .5, 0)), slab(W - 2, .9, H - 4, .6, 'FitLocker', .35, z=5, fit=(W, H)).moved((x, D + .8, 0))]
            else: # walls, and what is inside
                o += [slab(.8, D, H, .3, 'FitLocker', .2, z=3, fit=(32, 32)).moved((x + s * (W / 2 - .5), D / 2 + .5, 0)) for s in (-1, 1)] + [slab(W - 1, .8, H, .3, 'FitLocker', .2, z=3, fit=(32, 32)).moved((x, 1, 0))] + [slab(W - .6, D, .9, .4, 'FitLocker', .2, z=z, fit=(32, 32)).moved((x, D / 2 + .5, 0)) for z in (3, 3 + H - .9, 66)]
                o += [slab(W - 2, .9, H - 4, .6, 'FitLocker', .35, z=5, fit=(W, H)).moved((-(W / 2 - 1), 0, 0)).moved((x + W / 2 - .6, D + .8, 0), yaw=-rng.uniform(1.2, 1.9)), rod((x - W / 2 + .8, 9, 62), (x + W / 2 - .8, 9, 62), .5)] + moved(overall(rng), (x, 5.5, 60)) + moved(folded(rng, 11, 9, 2, 'FitLinen'), (x, 8, 67)) + moved(boots(rng), (x, 9, 3.9), yaw=1.57)
            if k != ajar: o += [slab(1.3, 1.5, 6, .4, 'FitSteel', .4, z=42).moved((x - W * .36, D + 1.8, 0))] + [slab(W * .5, .5, .7, .2, 'FitRubber', .2, z=z).moved((x, D + 1.3, 0)) for z in (68, 70, 72, 74, 11, 13, 15)]
        return o + [slab(n * W, D - 2, 3.2, .5, 'FitRubber', .3).moved((0, D / 2, 0))]
    return make
def boots(rng): # a pair
    o = []
    for s in (-1, 1):
        a = np.linspace(0, 2 * math.pi, 21); rows = [np.stack([cx + lx * np.cos(a), ly * np.sin(a) * (1 - .12 * np.cos(a)), np.full(21, z)], -1) for z, cx, lx, ly in ((0, 2, 6.4, 2.3), (1.3, 2, 6.6, 2.5), (1.4, 2, 6.1, 2.2), (2.8, 1.8, 6, 2.2), (4.2, .8, 4.8, 2.1), (5.4, -1.2, 2.9, 2), (9, -1.7, 2.5, 1.9), (11.5, -1.7, 2.7, 2), (11.3, -1.7, 2.2, 1.5), (6, -1.5, 2, 1.3))]; o.append(loft(rows, 'FitLeather', (24, 24)).moved((rng.normal(0, .8), s * 3, 0), yaw=rng.normal(0, .15)))
    return o
def rack(rng): # shelves with stores
    W, D, H = 62, 18, 84; o = [slab(2.2, 2.2, H, .4, 'FitSteel', .3, fit=(32, 32)).moved((sx * (W / 2 - 1.1), y, 0)) for sx in (-1, 1) for y in (2, D)] + [rod((sx * (W / 2 - 1.1), 2, 8), (sx * (W / 2 - 1.1), D, 40), .45, n=5) for sx in (-1, 1)] + [rod((-W / 2, 1.3, 20), (W / 2, 1.3, 74), .45, n=5)]
    for z in (6, 32, 57, 81):
        o += [slab(W - 1, D, 1.6, .4, 'FitSteel', .4, z=z, fit=(32, 32)).moved((0, D / 2 + 1, 0))]
        x = -W / 2 + 3
        while z < 80 and x < W / 2 - 8:
            k = str(rng.choice(['box', 'box', 'small', 'flask', 'tin', 'tin', 'gap', 'roll']))
            if k == 'gap': x += rng.uniform(3, 9); continue
            if k == 'box': w, h = rng.uniform(12, 17), rng.uniform(9, 15); o += [p.moved((x + w / 2, D / 2 + 1, z + 1.6), yaw=rng.normal(0, .05)) for p in (slab(w, 13, h, .5, str(rng.choice(['FitSand', 'FitTin', 'FitCase'])), .35, fit=(w * 1.15, h * 1.2)), slab(w + .2, 2.2, h + .15, .3, 'FitLinen', .1))]
            elif k == 'small': w = 15.5; o += moved(fittings.crate(14, 11, 9), (x + w / 2, D / 2 + 1, z + 1.6), yaw=rng.normal(0, .05))
            elif k == 'flask': w = 5; o += moved(fittings.flask(), (x + w / 2, D / 2 + rng.uniform(-2, 4), z + 1.6), yaw=rng.uniform(0, 6))
            elif k == 'tin': w = 7.6; o += [lathe([(0, 0), (3.3, 0), (3.4, .3), (3.3, .7), (3.3, 7), (3.4, 7.4), (3.2, 7.6), (0, 7.3)], str(rng.choice(['FitBlue', 'FitRed', 'FitSteel'])), 16).moved((x + w / 2, D / 2 + rng.uniform(-2, 4), z + 1.6 + 7.4 * i), yaw=rng.uniform(0, 6)) for i in range(rng.integers(1, 3))]
            else: w = 9; o += [ring(3.1, 1, 'FitRubber', (0, 0, 1 + 1.7 * i), 18).moved((x + w / 2, D / 2 + 1, z + 1.6)) for i in range(4)]
            x += w + rng.uniform(.6, 2.5)
    return o
def desk(rng): # with a lamp, papers and somebody's mug
    o = [slab(64, 30, 1.8, 1.5, 'FitSteel', .6, z=31, fit=(64, 64)).moved((0, 16, 0)), slab(17, 27, 27, .8, 'FitLocker', .6, z=3, fit=(34, 54)).moved((-21, 15.5, 0)), *(slab(15, 1, 7.4, .5, 'FitLocker', .4, z=z, fit=(40, 40)).moved((-21, 29.4, 0)) for z in (4.4, 12.6, 20.8)), *(slab(5, 1.1, 1.1, .3, 'FitSteel', .3, z=z).moved((-21, 30.3, 0)) for z in (8, 16.2, 24.4)), *(bar([(27, y, 31), (27, y, 0)], 1.2) for y in (4, 28)), rod((27, 4, 9), (27, 28, 9), .8)]
    o += [lathe([(0, 0), (4, 0), (3.8, 1.2), (0, 1.6)], 'FitLocker', 16).moved((22, 8, 32.8)), tube(np.array([(22, 8, 34), (20, 9, 43), (19.6, 9.1, 44), (14, 13, 49)]), .5, 'FitSteel', 7), lathe([(.8, 4), (1.6, 3.6), (4.2, 0), (4, 0), (1.4, 3.2), (.8, 3.5), (.8, 4)], 'FitLocker', 16).moved((12.8, 14, 45.5), pitch=-.3)]
    o += [slab(8.6, 11.5, .16 + .5 * (i == 0), .2, 'FitLinen', .06).moved((rng.uniform(-16, 4), rng.uniform(13, 22), 32.8 + .2 * i), yaw=rng.uniform(-.7, .7)) for i in range(5)] + moved(fittings.cup('FitRed'), (8, 24, 32.8), yaw=2) + [p.moved((-24, 9, 32.8 + 2.1 * i), yaw=rng.uniform(1.3, 1.9), roll=0) for i in range(3) for p in [slab(9, 7, 2, .3, str(rng.choice(['FitBlue', 'FitRed', 'FitSand'])), .2)]]
    return o
def bench(rng): return [pad(74, 17, 3.4, 'FitLeather', 1.5, (8, 2), .6).moved((0, 11, 18.4)), slab(74, 16, 1.6, .8, 'FitSteel', .5, z=17).moved((0, 11, 0)), *(bar([(x, 4.5, 17), (x, 4.5, 1), (x, 18.5, 1), (x, 18.5, 17)], 1.3, bend=3) for x in (-29, 0, 29)), rod((-29, 11, 1), (29, 11, 1), .8)]
def bottles(rng): # tall ones, chained to the wall
    o = []
    for k, x in enumerate((-13, 0, 13)):
        if k == 1 and rng.random() < .3: continue
        t = str(rng.choice(['FitCan', 'FitCan2'])); o += [p.moved((x, 9, 0), yaw=rng.uniform(0, 6)) for p in (lathe([(0, .5), (4, 0), (5.2, .5), (5.4, 1.5), (5.4, 52), (5, 55), (3.6, 57.6), (2, 59), (0, 59.4)], t, 20, [.99, .99, .98, .97, .05, .04, .03, .02, .01]), lathe([(0, 58), (1.3, 58), (1.3, 62), (2.4, 62.2), (2.4, 65), (0, 65.4)], 'FitSteel', 12))]
    return o + [bar([(-22, 0, 38), (-20, 14.5, 38), (20, 14.5, 38), (22, 0, 38)], .6, bend=6), bar([(-22, 0, 14), (-20, 14.5, 14), (20, 14.5, 14), (22, 0, 14)], .6, bend=6), slab(44, 18, 1.6, 1, 'FitSteel', .5).moved((0, 9.5, 0))]
def cart(rng): # for instruments
    o = [slab(30, 18, 1.2, 1.5, 'FitSteel', .3, z=z, rows=[(1e3, 0), (.6, 0), (0, .5), (0, 2), (.3, 2.2), (.8, 2), (1.3, .7), (1e3, .7)]) for z in (10, 32)] + [rod((x, y, 3), (x, y, 36), .7) for x in (-14, 14) for y in (-8, 8)] + [bar([(14, -8, 36), (18, -8, 38), (18, 8, 38), (14, 8, 36)], .7, bend=2)]
    o += [p for x in (-14, 14) for y in (-8, 8) for p in (lathe([(0, 0), (1.7, 0), (1.9, .4), (1.9, 1), (1.7, 1.4), (0, 1.4)], 'FitRubber', 12).moved((x, y - .7, 1.9), roll=-math.pi / 2), slab(1.4, 2.4, 2, .4, 'FitSteel', .3, z=2).moved((x, y, 0)))]
    return o + moved(fittings.flask(), (-9, 3, 32.8)) + moved(fittings.flask(), (-4, 4, 32.8)) + moved(fittings.dish(), (4, -2, 32.8), yaw=.3) + moved(fittings.bowl(), (-6, -3, 10.8)) + [p.moved((6, 0, 10.8)) for p in folded(rng, 11, 12, 3, 'FitLinen')]
def drip(rng): # holds a bag, over a bed
    o = [lathe([(0, 1.5), (1.4, 1.5), (1.4, 4), (.8, 4.4), (.8, 74), (0, 74)], 'FitSteel', 10)] + [rod((0, 0, 2.8), (10 * math.cos(a), 10 * math.sin(a), 1.9), .7) for a in np.arange(5) * 1.2566] + [lathe([(0, 0), (1.2, 0), (1.2, 1.4), (0, 1.4)], 'FitRubber', 9).moved((10 * math.cos(a) - .7, 10 * math.sin(a), 1.2), pitch=math.pi / 2) for a in np.arange(5) * 1.2566] + [bar([(-6, 0, 72), (-6, 0, 74), (6, 0, 74), (6, 0, 72)], .5, bend=2)]
    a = np.linspace(0, 2 * math.pi, 21); return o + [loft([np.stack([6 + w * np.cos(a), d * np.sin(a), np.full(21, z)], -1) for z, w, d in ((57, .6, .4), (58, 2.6, 1.2), (61, 3.2, 1.7), (66, 3, 1.3), (70, 2.8, .7), (71.5, 1, .3))], 'FitFlask', (24, 24)), tube(bow([(6, 0, 57), (6, 1, 44), (1, 6, 40), (2, 3, 30)], 14), .25, 'FitLinen', 5)]
def stool(rng): return [pad(17, 17, 3, 'FitLeather', 1.4, n=12).moved((0, 0, 17.5)), lathe([(0, 15.5), (7, 15.5), (7, 17.4), (0, 17.4)], 'FitSteel', 18), lathe([(0, 2), (1.5, 2), (1.5, 16), (0, 16)], 'FitSteel', 12), ring(6.4, .6, 'FitSteel', (0, 0, 7), 20)] + [bar([(0, 0, 4), (6 * math.cos(a), 6 * math.sin(a), 4), (9 * math.cos(a), 9 * math.sin(a), 0)], .8, bend=2) for a in np.arange(4) * 1.5708 + .78] + [rod((0, 0, 7), (6.4 * math.cos(a), 6.4 * math.sin(a), 7), .4, n=5) for a in np.arange(4) * 1.5708]
def drum(rng): # of sheet metal
    t = str(rng.choice(['FitCan2', 'FitCan', 'FitTinny'])); return [lathe([(0, 1), (10.3, 1), (10.6, 0), (11.1, .2), (11, 1.4), (10.7, 2), (10.7, 12.4), (11.3, 13.2), (10.7, 14), (10.7, 24), (11.3, 24.8), (10.7, 25.6), (10.7, 35), (11, 35.6), (11.1, 36.8), (10.6, 37), (10.2, 36), (0, 36)], t, 30, np.array([1, .98, .97, .96, .95, .94, .66, .64, .62, .34, .32, .3, .06, .05, .04, .03, .02, .01])), lathe([(0, 0), (1.6, 0), (1.5, 1), (0, 1.1)], 'FitSteel', 10).moved((6.5, 0, 36)), lathe([(0, 0), (.9, 0), (.8, .8), (0, .9)], 'FitSteel', 9).moved((-6.5, 1, 36))]
def bin_(rng): return [lathe([(0, .8), (5.6, .8), (5.9, 0), (6.2, .6), (7.4, 17), (7.8, 17.4), (7.6, 18), (7.1, 17.4), (5.6, 1.6), (0, 1.4)], 'FitSteel', 22)] + [pillow(7, 7, 6, 'FitLinen', rng).moved((rng.uniform(-2, 2), rng.uniform(-2, 2), 2 + 3.4 * i), yaw=rng.uniform(0, 6)) for i in range(3)]
def radio(rng): return [slab(19, 6, 11, 1.2, 'FitCase', .9, fit=(60, 60)), *(lathe([(0, 0), (3.1, 0), (3.3, .4), (2.8, .7), (1, .2), (0, .5)], 'FitRubber', 16).moved((x, -3, 4.6), roll=math.pi / 2) for x in (-5.4, 5.4)), slab(8, .5, 1.8, .2, 'FitGlow', .2, glow=.25).moved((0, -3.1, 8)), *(lathe([(0, 0), (.8, 0), (.7, .8), (0, .9)], 'FitSteel', 9).moved((x, -3, 2.4), roll=math.pi / 2) for x in (-1.2, 1.2)), rod((7, 1, 10.5), (11, 1, 23), .18, n=5), bar([(-7, 0, 10.5), (-7, 0, 13.5), (5, 0, 13.5), (5, 0, 10.5)], .5, bend=1.5)]
def lamp(rng, high): # over an operating table, from a ceiling so much above its disc
    return [lathe([(0, high), (5, high), (4.4, high - 2), (1.8, high - 2.6), (1.8, high * .55), (0, high * .55)], 'FitSteel', 16), bar([(0, 0, high * .55 + 1), (15, 0, high * .5), (15, 0, 12), (4, 0, 7)], 1.3, bend=5), lathe([(0, 6), (5, 5.4), (12, 3.4), (16.5, .6), (17, -.6), (16, -.9), (0, -.9)], 'FitMedical', 28), *(lathe([(0, 0), (3.4, 0), (3, -.5), (0, -.6)], 'FitSteel', 14).moved((9.6 * math.cos(a), 9.6 * math.sin(a), -.9)) for a in np.arange(6) * 1.0472), lathe([(0, 0), (.9, 0), (.9, -6), (0, -6)], 'FitRubber', 9).moved((0, 0, -.8))]
LOOSE = dict(stool=stool, drum=drum, cart=cart, drip=drip, bin=bin_, radio=radio, boots=boots, uniform=lambda r: [heap(r, 9, 5, 'FitOrange')], book=lambda r: [p.moved((0, 0, 1), roll=0, pitch=0) for p in [slab(6.4, 8.6, 1.7, .25, str(r.choice(['FitBlue', 'FitRed', 'FitSand'])), .2)]], fold=lambda r: folded(r, 15, 13, 3, 'FitWool'))

# ---- where it all goes
NOT = {'gscr1', 'Girdrwk3', 'Girdrwk2', 'Vdoor1a', 'VDoor', 'vDoor2', 'Conduit1', 'Conduit2', 'Slotted3', 'Sockets1', 'Vkbord1', 'Keybord1', 'Vmedlab1', 'Area_b', 'Area_c', 'varmory', 'Vname', 'vlogo', 'A1', 'B2', 'Locker1', 'Locker1b', 'pburn4', 'vbreakgls', 'Lights8', 'Hullrib1', 'HULLRI~1'} # nothing hangs on these
CELL, SICK, DECK, HALL, BRIDGE, TOP = (8,), (6,), (1, 3), (4, 5), (15,), (11, 16) # the zones of the map
def size(l): t = np.concatenate([p.t.reshape(-1, 3) for p in l]); return t.min(0), t.max(0)
class Rooms:
    def __init__(s, L, R, movers, far, lit, leave, turned):
        s.L, s.R, s.lit, s.rng = L, R, set(lit) | NOT | set(leave), np.random.default_rng(1998); s.gone, s.textures, s.fixed, s.loose, s.solid, s.taken, s.eyes, s.beds, s.cells = set(), set(), [], [], [], [], {}, [], []
        act = {a['name']: a for a in L.actors if a['class'] == 'Brush'}; keep = np.array([a['Location'] for a in L.actors if a['class'] in ('PathNode', 'PlayerStart', 'InventorySpot', 'SkaarjWarrior', 'Teleporter')], float)
        i, j = np.triu_indices(len(keep), 1); l = np.linalg.norm(keep[i] - keep[j], axis=1); k = (l < 1100) & (l > 1); i, j = i[k], j[k]; k = R.clear(keep[i], keep[j]); s.ways = keep[i[k]], keep[j[k]]
        for n in L.nodes: # pictures and screens of the map stay free
            f = L.surfs[n['surf']]
            if n['count'] >= 3 and (f['flags'] & 0x04000008 or L.full(f['tex']).split('.')[-1] in leave) and not f['flags'] & 0x04000000: c = L.corners(n); s.taken.append((c.min(0) - 4, c.max(0) + 4))
        s.taken += [(np.array(a['Location']) - 26, np.array(a['Location']) + 26) for a in L.actors if 'Location' in a and ('Body' in a['class'] or a['class'] in ('Health', 'Flare', 'Clip', 'KevlarSuit', 'Bandages', 'Translator', 'DispersionPistol', 'DeadChairMale', 'FemaleTorso', 'YellowBook', 'GreenBook', 'BreakingGlass'))]
        s.instead(act, turned)
    def put(s, pieces, M, at, block=None): # pieces that stay there. M: where their axes go
        l = upto(pieces, M, at); s.fixed.append(l); lo, hi = size(l); s.taken.append((lo - 1, hi + 1)); return l
    def instead(s, act, turned):
        kinds = {(11, 128, 96, 16): 'bunk', (35, 48, 73, 40): 'toilet', (58, 61, 38, 75): 'helm', (137, 128, 112, 120): 'electric'}; k = 0
        for b in sorted({s.L.surfs[n['surf']]['brush'] for n in s.L.nodes if n['count'] >= 3}):
            if b not in act: continue
            a = act[b]; f = s.L.brush(a); p = np.concatenate([x[7] for x in f]); kind = kinds.get((len(f), *np.round(np.ptp(p, 0)).astype(int).tolist()))
            if not kind: continue
            M = turned(a.get('Rotation', (0, 0, 0))); o = a['Location'] - a.get('PrePivot', np.zeros(3)) @ M; s.gone.add(b); k += 1; rng = np.random.default_rng(k * 31)
            if kind == 'bunk':
                B = np.diag([1, -1, -1]) @ M; c = np.array([0, 0, 12]) @ M + o; mid = np.array([0, 0, 10]) @ B + c; t = s.R.cast(np.array([mid + B[1] * 50, mid - B[1] * 50]), np.array([B[1], -B[1]]))[0]; wall = 1 if t[0] < t[1] else -1
                if any('Ribbed1' in x[0] and 'Cloth' not in x[0] for x in f) and sum('Gclth2d' in x[0] for x in f) < 5:
                    low = s.R.cast((c - [0, 0, 1])[None], np.array([[0, 0, -1.]]))[0][0] + 1; s.put(couch(rng, k, low), B, c); high = s.R.cast((c + [0, 0, 60])[None], np.array([[0, 0, 1.]]))[0][0]; s.beds.append(('sick', B, c, wall))
                    if 12 < high < 400: s.put(lamp(rng, high), np.eye(3), c + [0, 0, 60])
                else: bad = B[2, 2] < .995; s.put(bunk(rng, wall, k, bad), B, c); bad or s.beds.append(('cell', B, c, wall))
            elif kind == 'toilet':
                l = toilet(rng, k); up = abs(M[2, 2]) > .99; s.put(l, M, o)
                if up: s.cells.append((M, o))
            else: s.put(helm() if kind == 'helm' else electric(rng), M, o)
            s.taken[-1] = (s.taken[-1][0] - 3, s.taken[-1][1] + 3)
        for n in s.L.nodes: # the water in the toilets, as the map has it
            f = s.L.surfs[n['surf']]
            if n['count'] >= 3 and f['flags'] & 8 and L_short(s.L, f) == 'Gclth2d': s.gone.add(f['brush'])
        for n in s.L.nodes:
            f = s.L.surfs[n['surf']]
            if f['brush'] in s.gone and f['tex']: s.textures.add(s.L.full(f['tex']))
        for M, o in s.cells: # blood that the game goes on showing, as high as an old toilet: something lies over it
            if abs(o @ [1, 0, 0] + 2560) < 300 and any(L_short(s.L, s.L.surfs[n['surf']]) == 'CBlood2' and n['count'] >= 3 and np.linalg.norm(s.L.corners(n).mean(0) - ([0, 20, -36] @ M + o)) < 22 for n in s.L.nodes): s.put(ruined(s.rng), np.array([-M[1], M[0], M[2]]), np.array([0, 18, -39.5]) @ M + o)
    def free(s, lo, hi): return not any((lo < b).all() and (hi > a).all() for a, b in s.taken)
    def clear_way(s, p, room): # of those who walk there
        a, b = s.ways; d = b - a; t = np.clip(((p - a) * d).sum(1) / (d * d).sum(1), 0, 1); q = a + d * t[:, None] - p; return (np.hypot(q[:, 0], q[:, 1]) + 1e3 * (np.abs(q[:, 2]) > 110)).min() > room
    def spot(s, eyes, w, h, z, deep, floor=False, front=90, zones=None, tries=400): # a place on a wall: w wide, h high from z above the floor. Returns where x, y and z go, the foot of the wall, and how high the ceiling is
        R, up = s.R, np.array([0, 0, 1.])
        for _ in range(tries):
            e = eyes[s.rng.integers(len(eyes))]; a = s.rng.uniform(0, 2 * math.pi); d = np.array([math.cos(a), math.sin(a), 0]); t, who, n = R.cast(e[None], d[None]); t, who, n = t[0], who[0], n[0].astype(float)
            if who < 0 or t < 16 or t > 460 or abs(n[2]) > .01 or n @ d > -.2: continue
            n /= np.linalg.norm(n); x = np.cross(n, up); p = e + d * t; g, gw, gn = R.cast((p + n * (deep / 2 + 4))[None], -up[None])
            if gw[0] < 0 or gn[0][2] < .99 or g[0] > 190 or zones and R.of[gw[0]][1] not in zones: continue
            p[2] = p[2] - g[0]; q = np.array([p + n * 14 + x * u * w / 2 + up * (z + v * h) for u in np.linspace(-1, 1, 5) for v in (.02, .25, .5, .75, .98)]); t, who, m = R.cast(q, -n[None].repeat(25, 0))
            if np.abs(t - 14).max() > .6 or any(s.L.full(s.L.surfs[R.of[k][0]]['tex']).split('.')[-1] in s.lit for k in who if k >= 0): continue
            c = p + n * deep / 2 + up * (z + h / 2); half = np.abs(x) * w / 2 + np.abs(n) * deep / 2 + up * h / 2
            if not s.free(c - half - 2, c + half + 2) or R.moves(c, w / 2 + 12 if not floor else w / 2 + 30) or R.cast((p + n * (deep + 1) + up * (z + h / 2))[None], n[None])[0][0] < front: continue
            if floor:
                q = np.array([p + x * u * w / 2 + n * v * deep + up * 12 for u in np.linspace(-1, 1, 5) for v in (.1, .5, 1, 1.4)]); t, _, m = R.cast(q, -up[None].repeat(20, 0))
                if np.abs(t - 12).max() > .6 or not s.clear_way(c, deep / 2 + 40): continue
            high = R.cast((p + n * (deep / 2 + 3) + up * (z + h / 2))[None], up[None])[0][0] + z + h / 2; return np.array([x, n, up]), p, high
        return None
    def hang(s, make, eyes, w, h, z, deep=4, **k): # z: the middle of it
        g = s.spot(eyes, w, h, z - h / 2, deep, **k)
        if g: s.put(make(s.rng), g[0], g[1] + [0, 0, z])
        return g
    def stand(s, make, eyes, w, h, deep, **k): # something heavy on the floor
        g = s.spot(eyes, w, h, 0, deep, floor=True, front=k.pop('front', 100), **k)
        if not g: return None
        s.put(make(s.rng), g[0], g[1]); c = g[1] + g[0][1] * (deep / 2 + .5) + [0, 0, h / 2]; s.solid.append((c, np.array([w / 2 - .5, deep / 2, h / 2]), math.atan2(g[0][0][1], g[0][0][0]))); return g
    def lay(s, kind, p, r, yaw=None, on=False): # something one can pick up. on: on furniture, else on the floor there
        p = np.asarray(p, float)
        if not on:
            t, who, n = s.R.cast(np.array([p + [x * r, y * r, 30] for x, y in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1))]), np.array([[0, 0, -1.]]).repeat(5, 0))
            if np.ptp(t) > .6 or (n[:, 2] < .99).any() or t[0] > 190 or s.R.moves(p, 40) or not s.clear_way(p, 30): return False
            p = p + [0, 0, 30 - t[0]]; side = s.R.cast(p[None].repeat(8, 0) + [0, 0, 5], np.array([[math.cos(a), math.sin(a), 0] for a in np.arange(8) * math.pi / 4]))[0]
            if side.min() < r + 6 or not s.free(p - [r, r, 0], p + [r, r, 20]): return False
        l = moved(LOOSE[kind](s.rng) if kind in LOOSE else fittings.KINDS[kind](), yaw=s.rng.uniform(0, 6.28) if yaw is None else yaw); s.loose.append((kind, l, p)); s.taken.append((p - [r, r, 0], p + [r, r, 20])); return True
    def around(s, p, n=60, far=150): # places from which one sees the walls there
        a = s.rng.uniform(0, 2 * math.pi, n); d = np.stack([np.cos(a), np.sin(a), 0 * a], -1); t = s.R.cast(p[None].repeat(n, 0), d)[0]; return np.concatenate([p[None], p + d * (np.minimum(t, far) * s.rng.uniform(.1, .9, n))[:, None]])
    def dress(s, eyes, zone):
        rng = s.rng; cross_ = rng.permutation(8); n = 0
        for i, (M, o) in enumerate(s.cells): # no two alike
            at = np.array([0, -36, -30]) @ M + o; E = s.around(at, far=170); E[:, 2] += rng.uniform(-10, 24, len(E)); sink = np.array([0, 63.4, -6]) @ M + o
            if i % 4 != 3: s.put(mirror(rng), np.array([-M[0], -M[1], M[2]]), sink)
            for j in range(1 + i % 3): s.hang(picture(int(cross_[(n + j) % 8]), *((21, 42) if (n + j) % 3 else (16, 32))), E, 21, 42, rng.uniform(52, 64), 2, front=20)
            n += 1 + i % 3
            if i % 2 == 0: s.hang(shelf, E, 40, 20, rng.uniform(58, 68), 11, front=30)
            if i % 3 != 1: s.hang(tally, E, 48, 24, rng.uniform(40, 60), 2, front=20)
            if i % 2 == 1: s.hang(towel, E, 28, 20, 48, 6, front=24)
            if i % 3 == 1: s.hang(overall, E, 27, 64, 66, 8, front=24)
            for kind, r, when in (('boots', 9, i % 2 == 0), ('uniform', 10, i % 3 == 0), ('book', 5, i % 3 != 2), ('fold', 9, i % 4 == 1), ('radio', 11, i == 5), ('book', 5, i % 4 == 2)):
                for _ in range(40):
                    if not when or s.lay(kind, E[rng.integers(len(E))] + [rng.uniform(-40, 40), rng.uniform(-40, 40), 0], r): break
        for i, (kind, B, c, wall) in enumerate(s.beds): # something on every third bed; by the others one works
            if kind == 'cell' and i % 3 == 0: s.lay(['book', 'radio', 'fold', 'book'][i // 3 % 4], np.array([rng.uniform(4, 22), -wall * 23 * (1 if i % 2 else -1), 9.4]) @ B + c, 6, on=True)
            if kind == 'sick':
                for what, r in (('drip', 12), ('cart', 18), ('stool', 10)):
                    if what == 'cart' and i % 2: continue
                    for _ in range(60):
                        if s.lay(what, c + B[0] * rng.uniform(-90, 90) - B[1] * wall * rng.uniform(64, 90) * (1 if rng.random() < .7 else -1), r): break
        by = lambda z: eyes[np.isin(zone, z)]
        plan = [(SICK, 'hang', chest, 27, 31, 62, 11), (SICK, 'stand', rack, 64, 84, 20, 0), (SICK, 'hang', sign(2), 29, 15, 84, 3), (SICK, 'hang', clip, 12, 16, 58, 3), (SICK, 'stand', lockers(2), 38, 81, 20, 0), (SICK, 'hang', chest, 27, 31, 62, 11), (SICK, 'hang', talk, 24, 26, 62, 6),
            (BRIDGE, 'stand', desk, 66, 50, 32, 0), (BRIDGE, 'hang', notes, 45, 31, 64, 4), (BRIDGE, 'hang', picture(5, 26, 52), 27, 53, 62, 2), (BRIDGE, 'hang', talk, 24, 26, 60, 6), (BRIDGE, 'stand', lockers(3), 57, 81, 20, 0), (BRIDGE, 'hang', clip, 12, 16, 58, 3), (BRIDGE, 'hang', sign(1), 29, 15, 76, 3), (BRIDGE, 'hang', reel, 33, 46, 52, 12), (BRIDGE, 'stand', bench, 76, 24, 21, 0), (BRIDGE, 'rise', risers, 30, 96, 52, 15), (BRIDGE, 'up', board, 26, 38, 56, 11),
            (HALL, 'stand', lockers(4), 76, 81, 20, 0), (HALL, 'up', board, 26, 38, 56, 11), (HALL, 'hang', reel, 33, 46, 52, 12), (HALL, 'rise', risers, 30, 96, 52, 15), (HALL, 'hang', sign(4), 29, 15, 84, 3), (HALL, 'hang', talk, 24, 26, 60, 6), (HALL, 'stand', bench, 76, 24, 21, 0), (HALL, 'hang', sign(6), 29, 15, 84, 3), (HALL, 'stand', bottles, 46, 66, 20, 0), (HALL, 'hang', picture(1, 24, 48), 25, 49, 62, 2), (HALL, 'rise', risers, 30, 96, 52, 15), (HALL, 'stand', rack, 64, 84, 20, 0), (HALL, 'hang', sign(5), 29, 15, 84, 3), (HALL, 'hang', notes, 45, 31, 62, 4), (HALL, 'up', board, 26, 38, 56, 11), (HALL, 'hang', chest, 27, 31, 62, 11), (HALL, 'hang', sign(0), 29, 15, 84, 3), (HALL, 'rise', risers, 30, 96, 52, 15), (HALL, 'stand', lockers(3), 57, 81, 20, 0), (HALL, 'hang', talk, 24, 26, 60, 6), (HALL, 'stand', bench, 76, 24, 21, 0), (HALL, 'hang', reel, 33, 46, 52, 12),
            *[x for z in ((1,), (3,)) for x in ((z, 'stand', bottles, 46, 66, 20, 0), (z, 'up', board, 26, 38, 56, 11), (z, 'rise', risers, 30, 96, 52, 15), (z, 'hang', sign(0), 29, 15, 84, 3), (z, 'stand', rack, 64, 84, 20, 0), (z, 'hang', talk, 24, 26, 60, 6), (z, 'hang', sign(3, 14, 14), 15, 15, 76, 3), (z, 'hang', reel, 33, 46, 52, 12), (z, 'rise', risers, 30, 96, 52, 15), (z, 'hang', clip, 12, 16, 58, 3))],
            (TOP, 'hang', sign(7), 29, 15, 80, 3), (TOP, 'hang', talk, 24, 26, 60, 6), (TOP, 'up', board, 26, 38, 56, 11), (TOP, 'rise', risers, 30, 96, 52, 15), (TOP, 'stand', bottles, 46, 66, 20, 0), (TOP, 'hang', sign(0), 29, 15, 84, 3)]
        where = []; missed = []
        for z, how, make, w, h, a, deep in plan:
            E = by(z)
            if not len(E): continue
            for _ in range(6): # apart from what hangs or stands already
                near = E[rng.integers(len(E))]
                if all(np.linalg.norm(near - q) > 210 for q in where) or _ > 3:
                    F = E[np.linalg.norm(E - near, axis=1) < 260]
                    if how == 'stand': g = s.stand(make, F, w, h, a, zones=z, tries=160)
                    elif how == 'hang': g = s.hang(make, F, w, h, a, deep, zones=z, tries=160)
                    else:
                        g = s.spot(F, w, h, a - h / 2, deep, zones=z, tries=160) if how == 'up' else s.spot(F, w, h, 3, deep, zones=z, floor=True, tries=160)
                        if g and g[2] - a < 260: s.put(make(rng, g[2] - a) if how == 'up' else make(rng, g[2] - a, a), g[0], g[1] + [0, 0, a])
                    if g:
                        where.append(g[1] + [0, 0, 50])
                        if make is desk: s.lay('stool', g[1] + g[0][1] * 48, 10); s.lay('bin', g[1] + g[0][1] * 17 + g[0][0] * 46, 9); s.lay('radio', g[1] + g[0][1] * 12 + g[0][0] * 10 + [0, 0, 33], 6, yaw=math.atan2(g[0][0][1], g[0][0][0]) + math.pi, on=True)
                        if make is rack or make is bottles: [s.lay('drum', g[1] + g[0][1] * 20 + g[0][0] * q * (w / 2 + 16), 12) for q in (1, -1)]
                        break
            else: missed.append(make.__name__)
        print(len(s.cells), 'cells,', len(s.beds), 'beds,', len(s.fixed), 'pieces of furniture,', len(s.loose), 'loose things; no room for', missed)
def L_short(L, f): return L.full(f['tex']).split('.')[-1] if f['tex'] else ''

# ---- pictures
def poster(k, rng): # 256 by 512, eight of them
    im = Image.new('RGB', (256, 512), (214, 208, 190)); d = ImageDraw.Draw(im); F = lambda s: ImageFont.load_default(s); ink = (40, 38, 36); word = lambda x, y, s, t, c=ink: d.text((x, y), t, fill=c, font=F(s), anchor='mm')
    if k == 0: # a beach, somewhere on Earth
        for y in range(330): t = y / 330; d.line((0, y, 256, y), fill=tuple(int(a + (b - a) * t) for a, b in ((52, 240), (104, 190), (168, 150))))
        d.ellipse((150, 200, 206, 256), fill=(255, 232, 170)); d.rectangle((0, 300, 256, 400), fill=(30, 92, 116)); [d.line((rng.integers(0, 200), y, rng.integers(60, 256), y), fill=(120, 170, 180)) for y in range(306, 400, 7)]; d.polygon([(0, 400), (256, 380), (256, 440), (0, 440)], fill=(206, 176, 126)); d.line((52, 420, 74, 250), fill=(60, 42, 30), width=9); [d.polygon([(74, 250), (74 + 76 * math.cos(a), 250 + 44 * math.sin(a) + 22), (74 + 60 * math.cos(a + .3), 250 + 40 * math.sin(a + .3))], fill=(24, 62, 36)) for a in np.linspace(2.6, 6.9, 8)]; word(128, 474, 34, 'EARTH', (190, 60, 40))
    elif k == 1: # the rules of the house
        d.rectangle((0, 0, 256, 70), fill=(150, 34, 26)); word(128, 36, 30, 'PRISONERS', (236, 228, 210)); [(d.text((20, 92 + i * 52), str(i + 1), fill=(150, 34, 26), font=F(32)), d.text((54, 92 + i * 52), a, fill=ink, font=F(17)), d.text((54, 112 + i * 52), b, fill=ink, font=F(17))) for i, (a, b) in enumerate((('Stand back from', 'the force field.'), ('Lights out at', '20:00.'), ('Be kind to your', 'cellmate.'), ('No food in the', 'cells.'), ('Obey all orders', 'at once.'), ('Report all', 'damage.')))]; word(128, 452, 18, 'UMS VORTEX RIKERS'); word(128, 480, 14, 'PRISON VESSEL 254')
    elif k == 2: # a month, and how much of it is over
        word(128, 48, 44, 'MARCH', (150, 34, 26)); [d.text((14 + i * 33, 84), 'MTWTFSS'[i], fill=ink, font=F(20)) for i in range(7)]
        for n in range(31): x, y = 10 + (n + 2) % 7 * 33, 120 + (n + 2) // 7 * 62; d.rectangle((x, y, x + 30, y + 56), outline=(120, 116, 108)); d.text((x + 3, y + 2), str(n + 1), fill=ink, font=F(15)); n < 19 and [d.line((x + 4, y + 50, x + 26, y + 18), fill=(180, 30, 20), width=3), d.line((x + 4, y + 18, x + 26, y + 50), fill=(180, 30, 20), width=3)]
        word(128, 490, 15, 'DAY 93')
    elif k == 3: # a ringed planet
        d.rectangle((0, 0, 256, 512), fill=(14, 16, 30)); [d.point((rng.integers(0, 256), rng.integers(0, 512)), fill=(200, 200, 210)) for _ in range(260)]
        for r in range(74, 0, -2): s = 1 - r / 74; d.ellipse((120 - r - 10 * s, 210 - r - 14 * s, 120 + r - 10 * s, 210 + r - 14 * s), fill=(int(110 + 110 * s), int(60 + 100 * s), int(50 + 50 * s)))
        [d.arc((6 - i, 176 - i // 2, 234 + i, 246 + i // 2), -18, 198, fill=(180 - 5 * i, 160 - 5 * i, 130 - 4 * i), width=2) for i in range(0, 20, 3)]; word(128, 410, 30, 'SEE THE', (226, 210, 170)); word(128, 446, 30, 'OUTER RIM', (226, 210, 170))
    elif k == 4: # somebody small drew this
        d.rectangle((0, 0, 256, 512), fill=(226, 222, 206)); c = [(190, 50, 40), (40, 80, 170), (40, 130, 60)]; d.ellipse((180, 24, 236, 80), outline=(220, 170, 30), width=6); [d.line((208 + 34 * math.cos(a), 52 + 34 * math.sin(a), 208 + 48 * math.cos(a), 52 + 48 * math.sin(a)), fill=(220, 170, 30), width=5) for a in np.arange(9) * .7]; d.rectangle((26, 190, 130, 300), outline=(120, 70, 40), width=6); d.line((16, 196, 78, 120, 140, 196), fill=(190, 50, 40), width=7); d.rectangle((60, 240, 92, 300), outline=(40, 80, 170), width=5)
        for x, h, q in ((160, 130, 1), (198, 110, 0), (228, 70, 2)): d.ellipse((x - 11, 400 - h, x + 11, 422 - h), outline=c[q], width=4); d.line((x, 422 - h, x, 370), fill=c[q], width=5); d.line((x - 16, 440 - h, x + 16, 440 - h), fill=c[q], width=4); d.line((x - 12, 400, x, 370, x + 12, 400), fill=c[q], width=4)
        d.line((0, 402, 256, 402), fill=(40, 130, 60), width=7); word(128, 456, 30, 'COME HOME', (40, 80, 170)); word(128, 488, 26, 'DADDY', (190, 50, 40))
    elif k == 5: # the decks
        d.rectangle((0, 0, 256, 512), fill=(24, 52, 84)); L = (170, 200, 220); word(128, 34, 24, 'DECK PLAN', L); [d.line((0, y, 256, y), fill=(34, 66, 100)) for y in range(0, 512, 16)]; [d.line((x, 0, x, 512), fill=(34, 66, 100)) for x in range(0, 256, 16)]
        for i, t in enumerate(('BRIDGE', 'CELLS', 'MED LAB', 'ENGINES')): y = 70 + i * 104; d.polygon([(30, y + 40), (60, y), (200, y), (228, y + 40), (200, y + 80), (60, y + 80)], outline=L); [d.rectangle((70 + j * 32, y + 10 + 34 * (j % 2), 96 + j * 32, y + 34 + 34 * (j % 2)), outline=L) for j in range(4)]; d.text((74, y + 82), t, fill=L, font=F(15))
    elif k == 6: # wanted
        word(128, 56, 50, 'WANTED', (130, 26, 20)); d.rectangle((48, 92, 208, 300), fill=(96, 94, 90)); [d.line((48, y, 208, y), fill=(120, 118, 112)) for y in range(104, 300, 22)]; d.ellipse((92, 120, 164, 214), fill=(52, 50, 48)); d.polygon([(60, 300), (76, 240), (110, 214), (146, 214), (180, 240), (196, 300)], fill=(52, 50, 48)); word(128, 330, 22, 'PRISONER 849'); word(128, 366, 18, 'ESCAPED FROM DECK 2'); word(128, 412, 30, '5000 CREDITS', (130, 26, 20)); word(128, 460, 15, 'DO NOT APPROACH')
    else: # old faces: three people in front of a house
        d.rectangle((0, 0, 256, 512), fill=(206, 196, 168)); d.rectangle((20, 60, 236, 360), fill=(150, 126, 92)); d.rectangle((20, 60, 236, 190), fill=(196, 176, 138)); d.polygon([(40, 190), (40, 130), (100, 84), (160, 130), (160, 190)], fill=(116, 92, 64)); [(d.ellipse((x - 17, y - 20, x + 17, y + 20), fill=(92, 70, 50)), d.polygon([(x - 34, 360), (x - 26, y + 34), (x - 8, y + 20), (x + 8, y + 20), (x + 26, y + 34), (x + 34, 360)], fill=(74, 56, 42))) for x, y in ((82, 190), (142, 206), (192, 250))]; word(128, 420, 28, 'Home, 2211', (80, 62, 46))
    return im
def signs(rng): # two beside each other, four rows
    im = Image.new('RGB', (1024, 1024)); d = ImageDraw.Draw(im); F = lambda s: ImageFont.load_default(s)
    for k, (back, ink, big, small) in enumerate((((170, 138, 30), (26, 24, 22), 'DANGER', 'KEEP HANDS CLEAR'), ((150, 32, 24), (230, 224, 208), 'FIRE POINT', 'BREAK SEAL TO OPEN'), ((36, 72, 112), (220, 224, 226), 'MED LAB', 'DECK 2'), ((170, 138, 30), (26, 24, 22), '', ''), ((36, 92, 58), (224, 228, 216), 'EXIT', 'THIS WAY'), ((196, 192, 178), (34, 34, 34), 'NO ENTRY', 'AUTHORISED CREW ONLY'), ((36, 72, 112), (220, 224, 226), 'CELL BLOCK', 'PRISONERS WALK IN LINE'), ((170, 138, 30), (26, 24, 22), 'AIRLOCK', 'WAIT FOR PRESSURE'))):
        x, y = k % 2 * 512, k // 2 * 256; d.rectangle((x, y, x + 512, y + 256), fill=back); d.rectangle((x + 10, y + 10, x + 501, y + 245), outline=ink, width=6)
        if k == 3: d.rectangle((x, y, x + 512, y + 256), fill=back); d.polygon([(x + 128, y + 16), (x + 240, y + 232), (x + 16, y + 232)], outline=ink, width=14); d.polygon([(x + 138, y + 70), (x + 100, y + 160), (x + 126, y + 160), (x + 112, y + 216), (x + 160, y + 136), (x + 132, y + 136), (x + 152, y + 70)], fill=ink)
        else: d.text((x + 256, y + 104), big, fill=ink, font=F(74), anchor='mm'); d.text((x + 256, y + 190), small, fill=ink, font=F(32), anchor='mm')
    return im
def paint(name):
    """what fittings.paint doesn't know"""
    rng = np.random.default_rng(sum(map(ord, name)) * 11); noise = fittings.noise
    if name == 'FitCracks': # the game's monitors with their glass broken: dark, and cracks that run from where it was hit
        a = np.asarray(Image.open('keep/tex/PlayrShp.gscr1.png').convert('RGB'), float); H, W = a.shape[:2]; grey = fittings.blur(a.mean(2), 3); im = Image.new('L', (W, H)); d = ImageDraw.Draw(im); glass = np.clip((fittings.blur(a.std(2) + a.mean(2), 9) - 42) / 30, 0, 1)
        for cx, cy, R in [(W * (i + rng.uniform(.3, .7)) / 4, H * (j + rng.uniform(.3, .7)) / 4, W / 5) for i in range(4) for j in range(4)]:
            arms = np.sort(rng.uniform(0, 6.283, 11)); far = [[(cx, cy)] + [(cx + R * f * math.cos(a_ + rng.normal(0, .07)), cy + R * f * math.sin(a_ + rng.normal(0, .07))) for f in np.cumsum(rng.uniform(.1, .28, 5))] for a_ in arms]
            for p in far: d.line(p, fill=int(rng.uniform(110, 235)), width=2)
            for f in (1, 2, 3): [d.line([p[f], q[f]], fill=int(rng.uniform(60, 190)), width=1) for p, q in zip(far, far[1:] + far[:1]) if rng.random() < .75]
            d.polygon([(cx + R * .09 * math.cos(x) * rng.uniform(.6, 1.5), cy + R * .09 * math.sin(x) * rng.uniform(.6, 1.5)) for x in np.linspace(0, 6.283, 9)[:-1]], fill=0)
        c = fittings.blur(np.asarray(im, float), .5)[..., None]; dark = a * .16 + np.array([7, 8, 9]); g = glass[..., None]; return np.clip(a * .62 * (1 - g) + (dark * (1 - c / 255) + np.array([150, 158, 160]) * c / 255) * g, 0, 255)
    if name in ('FitPost', 'FitSign', 'FitNote'):
        if name == 'FitPost': im = Image.new('RGB', (1024, 1024)); [im.paste(poster(k, rng), (k % 4 * 256, k // 4 * 512)) for k in range(8)]
        elif name == 'FitSign': im = signs(rng)
        else:
            im = Image.new('RGB', (512, 512), (206, 202, 186)); d = ImageDraw.Draw(im)
            for k in range(4):
                x, y = k % 2 * 256, k // 2 * 256; d.rectangle((x, y, x + 256, y + 256), fill=[(208, 204, 190), (196, 190, 160), (200, 206, 208), (210, 196, 176)][k]); d.text((x + 128, y + 26), ['DUTY ROSTER', 'REPORT', 'INMATE LIST', 'MEMO'][k], fill=(40, 40, 44), font=ImageFont.load_default(24), anchor='mm')
                for l in range(13): d.line((x + 22, y + 56 + l * 14, x + 22 + rng.integers(90, 214), y + 56 + l * 14), fill=(84, 84, 92), width=3)
        a = np.asarray(im, float); S = a.shape[0]; fold = 1 - .1 * (np.abs(np.arange(S) % (S // 2) - S // 4) < 2)[:, None, None]; dirt = np.clip(noise(rng, S, S, S / 30) * .5 + .1, 0, .6)[..., None] * (.5 if name != 'FitSign' else .7)
        a = a * (fold if name == 'FitPost' else 1) * (1 + .03 * noise(rng, S, S, 1)[..., None]) * .78; a = a * (1 - dirt) + np.array([66, 54, 38]) * dirt
        if name == 'FitSign': chip = np.clip((noise(rng, S, S, 3) + .6 * noise(rng, S, S, 40) - 2.3) * 3, 0, 1)[..., None]; a = a * (1 - chip) + np.array([104, 100, 96]) * chip
        return np.clip(a, 0, 255)
    S = 256; flat_ = dict(FitWool=(66, 74, 70), FitLinen=(158, 152, 136), FitLeather=(44, 36, 32), FitOrange=(146, 70, 28), FitLocker=(70, 82, 90), FitChalk=(190, 186, 172), FitBlue=(38, 62, 96), FitSand=(134, 110, 74), FitMirror=(120, 124, 128), FitTinny=(122, 96, 34), FitMedical=(150, 152, 146))[name]
    a = np.ones((S, S, 3)) * flat_; y, x = np.mgrid[:S, :S]; fine, blot, big = noise(rng, S, S, .8), noise(rng, S, S, 5), noise(rng, S, S, 22)
    if name in ('FitWool', 'FitLinen', 'FitOrange'):
        weave = np.sin(x * math.pi / 2) * np.sin(y * math.pi / 2) if name != 'FitWool' else np.sin((x + y) * math.pi / 2); a = a * (1 + (.06 if name != 'FitWool' else .13) * weave + .05 * fine + .05 * blot + .08 * big)[..., None]
        if name == 'FitWool': a[(y % 128 > 104) & (y % 128 < 116)] *= (1.75, 1.6, 1.35)
        stain = np.clip(noise(rng, S, S, 26) - (.7 if name == 'FitLinen' else 1.2), 0, .5)[..., None]; a = a * (1 - stain) + np.array([82, 62, 38]) * stain
    elif name == 'FitLeather': # creased, and worn where it bends
        crease = 1 - np.exp(-np.abs(noise(rng, S, S, 3.2)) * 9); a = a * (.72 + .36 * crease + .05 * fine + .14 * big)[..., None]; w = np.clip(big - .9, 0, 1)[..., None] * .6; a = a * (1 - w) + np.array([104, 84, 64]) * w
    elif name == 'FitMirror': lines = fittings.blur(rng.normal(size=(S, S)), (.5, 20), mode='wrap'); a = a * (1 + .05 * lines / lines.std() + .2 * np.sin(y / S * 2 * math.pi) + .07 * blot)[..., None]
    else:
        a = a * (1 + .03 * fine + .06 * blot + .07 * big)[..., None]
        if name not in ('FitChalk',):
            chip = np.clip((noise(rng, S, S, 1.6) + .7 * big - 2.3) * 3, 0, 1)[..., None]; a = a * (1 - chip) + np.array([112, 106, 98]) * chip; run = np.clip(fittings.blur(rng.normal(size=(S, S)), (30, 1.5), mode='wrap') * 30 - 1.1, 0, .5)[..., None]; a = a * (1 - run) + np.array([74, 50, 32]) * run
    return np.clip(a, 0, 255)

if __name__ == '__main__': # every shape is closed and faces outwards
    r = lambda: np.random.default_rng(7)
    made = dict(bunk=bunk(r(), 1, 0), bunk2=bunk(r(), -1, 7), broken=bunk(r(), 1, 0, True), toilet=toilet(r(), 1), couch=couch(r(), 0, 32), helm=helm(), electric=electric(r()), ruined=ruined(r()), tally=tally(r()), shelf=shelf(r()), towel=towel(r()), overall=overall(r()), mirror=mirror(r()), board=board(r(), 60), talk=talk(r()), reel=reel(r()), clip=clip(r()), notes=notes(r()), chest=chest(r()), risers=risers(r(), 60, 50), lockers=lockers(3)(r()), rack=rack(r()), desk=desk(r()), bench=bench(r()), bottles=bottles(r()), lamp=lamp(r(), 60), poster=picture(0, 20, 30)(r()), sign=sign(1)(r()), **{k: f(r()) for k, f in LOOSE.items()})
    for k, q in made.items():
        for p in q: assert np.isfinite(p.t).all() and np.einsum('ij,ij->i', p.t[:, 0], np.cross(p.t[:, 1], p.t[:, 2])).sum() > 0, (k, p.tex)
        t = np.concatenate([p.t.reshape(-1, 3) for p in q]); print(k, len(t) // 3, 'triangles', t.min(0).round(1).tolist(), t.max(0).round(1).tolist())

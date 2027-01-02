"""solid.py: takes the flat walls of a level (level.py) and gives them the shape that their pictures only show: plates, ribs, rivets, rounded edges.
A recipe is a list of parts, in the texture's own dots: sheet(...) covers the whole wall except for its holes, plate(...) is one piece, knob(...) a rivet"""
import collections, math
import numpy as np, shapely
from shapely import geometry as g, affinity
from shapely.geometry.polygon import orient
from scipy.spatial import cKDTree

ROUND = 1.5 # of an edge that sticks out
def unit(v): return v / max(np.linalg.norm(v), 1e-9)
def polys(p): return [q for q in getattr(p, 'geoms', [p]) if q.geom_type == 'Polygon' and q.area > 1e-6]
class Region: pass # a flat part of a wall with one texture: poly in its plane (x along X, y along Y, h along N)

def regions(L, size, leave):
    """size: texture -> width, height; leave(surface, texture, zone) -> True if that is not for us"""
    got = collections.defaultdict(list)
    for n in L.nodes:
        if n['count'] < 3: continue
        s = L.surfs[n['surf']]; t = L.full(s['tex']); z = n['zone'][1]
        if leave(s, t, z): continue
        N, d = np.array(n['plane'][:3]), n['plane'][3]; U, V = L.vectors[s['u']], L.vectors[s['v']]; B = L.points[s['base']]; w, h = size(t)
        a, b = (s['pan'][0] - B @ U) % w, (s['pan'][1] - B @ V) % h
        got[t, z, tuple(np.round(N, 3) + 0), round(d * 4), tuple(np.round(U, 3) + 0), tuple(np.round(V, 3) + 0), round(a * 2) % (2 * w), round(b * 2) % (2 * h), s['flags'] & 0x8400000].append((n, a, b, N, d, U, V))
    R = []
    for k, l in got.items():
        r = region(k[0], k[1], bool(k[-1] & 0x400000), *l[0][1:], [L.corners(n) for n, *_ in l])
        if r: r.mirror = bool(k[-1] & 0x8000000); R.append(r)
    return R
def region(tex, zone, unlit, a, b, N, d, U, V, faces):
    r = Region(); r.tex, r.zone, r.unlit, r.N, r.d = tex, zone, unlit, unit(N), d; r.mirror, r.bare = False, g.Polygon(); X = U - r.N * (U @ r.N)
    r.X = unit(X if np.linalg.norm(X) > 1e-4 else np.cross(r.N, [1, 0, 0] if abs(r.N[0]) < .9 else [0, 1, 0])); r.Y = np.cross(r.N, r.X)
    r.M = np.array([[U @ r.X, U @ r.Y, a + r.d * (U @ r.N)], [V @ r.X, V @ r.Y, b + r.d * (V @ r.N)]]) # from the plane to the texture
    flat = [g.Polygon(np.stack([c @ r.X, c @ r.Y], 1)) for c in faces]; whole = polys(shapely.union_all([p if p.is_valid else p.buffer(0) for p in flat], grid_size=1/64))
    r.parts = [orient(p) for p in whole if p.area > .5]; return r if r.parts else None
def place(r, p): p = np.asarray(p, float); return p[..., :1] * r.X + p[..., 1:2] * r.Y + (r.d + (p[..., 2:3] if p.shape[-1] > 2 else 0)) * r.N # from the plane into the level

def meet(R, points):
    """finds where the walls meet, and how far each corner gives way so that what sticks out is round. r.parts gets every corner there is, r.out the edges that stick out, r.give where a corner goes (x, y, h)"""
    tree = cKDTree(points); rings = []; used = set()
    for k, r in enumerate(R):
        for p in r.parts:
            for h, ring in enumerate([p.exterior, *p.interiors]):
                c = np.array(ring.coords)[:-1]; e, i = tree.query(place(r, c)); who = [int(j) if q < .1 else -1 for j, q in zip(i, e)]; used.update(who); rings.append((k, h, c, who))
    used.discard(-1); ids = np.array(sorted(used)); own = cKDTree(points[ids]); sides = collections.defaultdict(list); new = [[] for _ in R]
    for k, h, c, who in rings:
        r, out = R[k], []
        for a, ia, b, ib in zip(c, who, np.roll(c, -1, 0), who[1:] + who[:1]):
            out.append((a, ia)); A, B = place(r, a), place(r, b); D = B - A; l = np.linalg.norm(D)
            if l < .05: continue
            near = ids[own.query_ball_point((A + B) / 2, l / 2 + .1)]; t = (points[near] - A) @ D / l; off = np.linalg.norm(points[near] - A - t[:, None] * D / l, axis=1)
            out += [(a + (b - a) * (t_ / l), j) for t_, j in sorted((t_, int(j)) for t_, o, j in zip(t, off, near) if o < .1 and .1 < t_ < l - .1 and j not in (ia, ib))]
        new[k].append((h, out))
        for (a, i), (b, j) in zip(out, out[1:] + out[:1]):
            if i >= 0 and j >= 0 and i != j: sides[min(i, j), max(i, j)].append((k, unit(r.X * (b - a)[1] - r.Y * (b - a)[0]), (a, b)))
    at = collections.defaultdict(set); sharp = collections.defaultdict(set)
    for r in R: r.out, r.give = [], {}; area = sum(p.area for p in r.parts); r.round = min(ROUND * (2 if 'clth' in r.tex.lower() else 1), .2 * 2 * area / sum(p.length for p in r.parts))
    for (i, j), l in sides.items():
        for k, o, line in l:
            at[i].add(k); at[j].add(k); m = [q for q, _, _ in l if R[q].N @ o > .17]
            if m: R[k].out.append(line); sharp[i].update([k, *m]); sharp[j].update([k, *m])
    for i, s in sharp.items():
        deep = .293 * min(R[k].round for k in s); A, b = [], []
        for k in at[i] | s:
            n = R[k].N
            if not any(n @ m > .999 for m in A): A.append(n); b.append(-deep if k in s else 0)
        D = np.linalg.lstsq(np.array(A), np.array(b), rcond=.1)[0]; l = np.linalg.norm(D); D *= min(1, 2 * deep / max(l, 1e-9))
        for k in at[i]: R[k].give[i] = D
    for r, l in zip(R, new):
        r.moved = {}; r.parts = []
        for h, out in l:
            c = [tuple(np.round(a, 6)) for a, _ in out]
            for a, (_, i) in zip(c, out):
                if i in r.give: D = r.give[i]; r.moved[key(a)] = (a[0] + D @ r.X, a[1] + D @ r.Y, D @ r.N)
            if h == 0: r.parts.append([c, []])
            else: r.parts[-1][1].append(c)
        r.parts = [q for q in (g.Polygon(a, b) for a, b in r.parts)]; r.parts = [q if q.is_valid else q.buffer(0) for q in r.parts]
def key(p): return round(p[0], 2), round(p[1], 2)

def cover(p): # triangles of a polygon, as corners, all the same way around: m, 3, 2
    t = [np.array(q.exterior.coords)[:3] for w in polys(p) for q in shapely.constrained_delaunay_triangles(w).geoms]
    if not t: return np.zeros((0, 3, 2))
    t = np.array(t); a = (t[:, 1, 0] - t[:, 0, 0]) * (t[:, 2, 1] - t[:, 0, 1]) - (t[:, 1, 1] - t[:, 0, 1]) * (t[:, 2, 0] - t[:, 0, 0]); t[a < 0] = t[a < 0][:, ::-1]; return t[np.abs(a) > 1e-4]
def lift(t, h): return np.concatenate([t, np.broadcast_to(np.asarray(h, float), t.shape[:2])[..., None]], -1)
def round_(b, h, n=3): return [(b * (1 - math.cos(math.pi / 2 * i / n)), h * math.sin(math.pi / 2 * i / n)) for i in range(1, n + 1)]
def rise(p, steps, z=0): # a polygon raised from z: at so far in from its edge it is so high
    out, low = [], 0; now = p
    for inset, h in steps:
        nxt = p.buffer(-inset, join_style='mitre', mitre_limit=2); nxt = nxt if nxt.area > .01 else g.Polygon()
        if nxt.is_empty: # it comes to a ridge
            r = p.minimum_rotated_rectangle; c = np.array(r.exterior.coords)[:4]; a, b = c[1] - c[0], c[2] - c[1]; (long, short), o = ((a, b), (c[0] + c[3]) / 2) if a @ a > b @ b else ((b, a), (c[0] + c[1]) / 2)
            out.append(lift(cover(now), z + low)); return np.concatenate(out)
        seam = {key(q) for w in polys(nxt) for ring in [w.exterior, *w.interiors] for q in ring.coords}; t = cover(now.difference(nxt))
        if len(t): out.append(lift(t, [[z + (h if key(q) in seam else low) for q in c] for c in t]))
        now, low = nxt, h
    out.append(lift(cover(now), z + low)); return np.concatenate(out)

# ---- recipes
def sheet(h, holes, b=None, **k): return dict(kind='sheet', h=h, holes=holes, b=b or h * .6, **k)
def plate(p, h, b=None, n=1, z=0, holes=(), **k): return dict(kind='plate', p=p, h=h, b=b or h * .6, n=n, z=z, holes=holes, **k) # n: in so many steps it gets round
def box(x0, y0, x1, y1, *a, **k): return plate([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], *a, **k)
def knob(x, y, r, h, z=0, n=8, **k): return dict(kind='knob', x=x, y=y, r=r, h=h, z=z, n=n, **k)
def rect(x0, y0, x1, y1): return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
def ring(x, y, rx, ry=None, n=24, turn=0): return [(x + rx * math.cos(2 * math.pi * (i + turn) / n), y + (ry or rx) * math.sin(2 * math.pi * (i + turn) / n)) for i in range(n)]
def soft(x0, y0, x1, y1, r, n=4): return [(cx + r * math.cos(a), cy + r * math.sin(a)) for cx, cy, s in ((x1 - r, y1 - r, 0), (x0 + r, y1 - r, 1), (x0 + r, y0 + r, 2), (x1 - r, y0 + r, 3)) for a in (math.pi / 2 * (s + i / n) for i in range(n + 1))]
def dome(x, y, r, h, z, n): # triangles of a rivet
    t, now = [], None
    for i in range(3):
        a = math.pi / 2 * i / 3 if h > r * .4 else math.pi / 2 * i / 3; now, old = ([(x + r * math.cos(a) * math.cos(2 * math.pi * k / n), y + r * math.cos(a) * math.sin(2 * math.pi * k / n), z + h * math.sin(a)) for k in range(n)]), now
        if old: t += [q for k in range(n) for q in ((old[k], old[k-n+1], now[k]), (old[k-n+1], now[k-n+1], now[k]))]
    return np.array(t + [(now[k], now[k-n+1], (x, y, z + h)) for k in range(n)])

def shape(r, recipe, size, full=True):
    """the triangles of a region, m, 3, 3 in its plane, and how much each glows. full: with all its parts; else only its plain face with round edges"""
    whole = shapely.union_all(r.parts); m = r.round; T, glow = [], []
    def add(t, e=0): T.append(t); glow.append(np.full(len(t), float(e)))
    def turn(t): # the corners that give way
        for c in t.reshape(-1, 3):
            k = key(c)
            if k in r.moved: c[0], c[1] = r.moved[k][:2]; c[2] = r.moved[k][2]
        return t
    rim = None
    if r.out and m > .1:
        lines = shapely.line_merge(g.MultiLineString([g.LineString(np.round(l, 6)) for l in r.out])); rim = lines.buffer(m, cap_style='flat', join_style='mitre', mitre_limit=2)
    if not full or rim is None or m < .25: add(turn(lift(cover(whole), 0)))
    else:
        inner = whole.difference(rim); add(turn(lift(cover(inner), 0))); add(turn(lift(cover(whole.intersection(rim)), 0)))
    if not full or not recipe or m < .5: return np.concatenate(T), np.concatenate(glow)
    A = r.M[:, :2]; s = math.sqrt(abs(np.linalg.det(A)))
    if s < 1e-3: return np.concatenate(T), np.concatenate(glow)
    I = np.linalg.inv(A); off = -I @ r.M[:, 2]; to = lambda p, i, j: (np.asarray(p, float) + [i * size[0], j * size[1]]) @ I.T + off; tall = min(1 / s, 2) # dots to units
    room = whole if rim is None else whole.difference(lines.buffer(m + .3, cap_style='square', join_style='mitre', mitre_limit=2))
    room = room.difference(r.bare) # where something of the game hangs just before the wall
    if room.area < 4: return np.concatenate(T), np.concatenate(glow)
    c = np.array(shapely.envelope(room).exterior.coords) @ A.T + r.M[:, 2]; x0, y0 = np.floor(c.min(0) / size).astype(int) - 1; x1, y1 = np.floor(c.max(0) / size).astype(int) + 1
    tiles = [(i, j) for i in range(x0, x1 + 1) for j in range(y0, y1 + 1)]; shapely.prepare(room)
    for q in recipe:
        e, z, h, b = q.get('glow', 0), q.get('z', 0) * tall, q['h'] * tall, q.get('b', 0) * tall; steps = round_(b, h, q.get('n', 1)) if q.get('n', 1) > 1 else [(b, h)]
        if q['kind'] == 'sheet' or q.get('join'):
            if q['kind'] == 'sheet': p = room.difference(shapely.union_all([w for w in (g.Polygon(to(o, i, j)).buffer(0) for o in q['holes'] for i, j in tiles) if w.intersects(room)]))
            else: p = shapely.union_all([w for w in (g.Polygon(to(q['p'], i, j)).buffer(.01, join_style='mitre') for i, j in tiles) if w.intersects(room)]).intersection(room)
            for w in polys(p):
                if w.area > 6: add(rise(w.simplify(.02), steps, z), e)
        elif q['kind'] == 'knob':
            n = q['n']; t = dome(0, 0, q['r'] / s, h, z, n)
            o = [to((q['x'], q['y']), i, j) for i, j in tiles]; o = [c for c in o if room.contains(g.Point(c).buffer(q['r'] / s * .96, 2))]
            if o: add(np.concatenate([t + [*c, 0] for c in o]), e)
        else:
            base = g.Polygon(to(q['p'], 0, 0), [to(o, 0, 0) for o in q['holes']]).buffer(0); t = None; step = [I @ [size[0], 0], I @ [0, size[1]]]
            for i, j in tiles:
                D = step[0] * i + step[1] * j; w = affinity.translate(base, *D)
                if room.contains(w):
                    if t is None: t = rise(base, steps, z)
                    add(t + [*D, 0], e)
                elif w.intersects(room):
                    for v in polys(w.intersection(room)):
                        if v.area > 6 and v.area / v.length > .5: add(rise(v.simplify(.02), steps, z), e)
    return np.concatenate(T), np.concatenate(glow)

def cut(t, d): # triangles in two by a plane: d, m,3: how far each corner is from it. Returns which triangle each came from, and the corners as shares of the old ones, below and above
    out = []
    for s in (-1, 1):
        e = d * s; n = (e > 1e-6).sum(1); keep = np.flatnonzero((e >= -1e-6).all(1) & (n > 0)) if s > 0 else np.flatnonzero((e >= -1e-6).all(1)); src, bar = [keep], [np.broadcast_to(np.eye(3), (len(keep), 3, 3))]; cross = (e > 1e-6).any(1) & (e < -1e-6).any(1)
        for count in (1, 2):
            i = np.flatnonzero(cross & (n == count)) # so many corners on this side
            if not len(i): continue
            lone = (e[i] > 1e-6).argmax(1) if count == 1 else (e[i] <= 1e-6).argmax(1); a, b, c = lone, (lone + 1) % 3, (lone + 2) % 3; k = np.arange(len(i)); E = np.eye(3)
            x = e[i, a] / (e[i, a] - e[i, b]); y = e[i, a] / (e[i, a] - e[i, c]); P = E[a] * (1 - x)[:, None] + E[b] * x[:, None]; Q = E[a] * (1 - y)[:, None] + E[c] * y[:, None]
            if count == 1: src.append(i); bar.append(np.stack([E[a], P, Q], 1))
            else: src += [i, i]; bar += [np.stack([P, E[b], E[c]], 1), np.stack([P, E[c], Q], 1)]
        out.append((np.concatenate(src), np.concatenate(bar)))
    return out
if __name__ == '__main__': # a cube of 10: every edge sticks out, and what is cut still covers as much
    t = rise(g.box(0, 0, 10, 10), [(1, 2)]); assert abs(t[..., 2].max() - 2) < 1e-9
    flat = lambda t: np.abs(np.linalg.det(np.stack([t[:, 1, :2] - t[:, 0, :2], t[:, 2, :2] - t[:, 0, :2]], 1))).sum() / 2
    assert abs(flat(t) - 100) < 1e-6; parts = cut(t, t[..., 0] - 3.3); assert abs(sum(flat(np.einsum('mkc,mcx->mkx', b, t[i])) for i, b in parts) - 100) < 1e-6; print('fine')

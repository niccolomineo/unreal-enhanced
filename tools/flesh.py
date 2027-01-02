"""flesh.py: makes the game's creatures from a few hundred faces into some thousand.
The game moves every corner of a model by itself, a place for each of its pictures. That wouldn't do for so many corners, so
bones are found that move in the same way (Le and Deng 2012, Smooth Skinning Decomposition with Rigid Bones), and the finer skin hangs on those"""
import struct
import numpy as np
from scipy.optimize import nnls
import scipy.sparse as sp, scipy.sparse.linalg as sl

def turn(r):
    p, y, l = [a * np.pi / 32768 for a in r]; sp_, cp, sy, cy, sr, cr = np.sin(p), np.cos(p), np.sin(y), np.cos(y), np.sin(l), np.cos(l)
    return np.array([[cp*cy, cp*sy, sp_], [sr*sp_*cy - cr*sy, sr*sp_*sy + cr*cy, -sr*cp], [-(cr*sp_*cy + sr*sy), cy*sr - cr*sp_*sy, cr*cp]])
def place(m): # as the engine puts it into the level
    return ((m['verts'] - m['origin']) * m['scale']) @ turn(m['turn'])

def fit(P, V, w): # the rigid move (one for each frame) that takes w*P nearest to V. P: n,3  V: f,n,3  w: n
    s = (w * w).sum(); p = (w[:, None]**2 * P).sum(0) / s; q = (w[:, None] * V).sum(1) / s
    A = np.einsum('ni,fnj->fij', w[:, None] * (P - p), V - w[:, None] * q[:, None])
    U, S, Vt = np.linalg.svd(A); d = np.sign(np.linalg.det(U @ Vt)); U[:, :, 2] *= d[:, None]
    R = U @ Vt # row vectors: x' = x R + t
    return R, q - p @ R
def moved(P, R, t): return np.einsum('ni,bfij->bfnj', P, R) + t[:, :, None]

def bones(V, rest, want, rounds=12, near=None):
    """V: frames, points, 3. Returns the moves of the bones (R, t) and the points' weights"""
    P = V[rest]; n = len(P); F = V.shape[0]
    lab = np.zeros(n, int); k = 1
    def moves(lab, k):
        R, t = [], []
        for b in range(k):
            i = np.flatnonzero(lab == b)
            if len(i) < 4: # too few to tell how it turns: its neighbours help
                i = np.argsort(((P - P[i].mean(0))**2).sum(1))[:4] if len(i) else np.arange(4)
            r, s = fit(P[i], V[:, i], np.ones(len(i))); R.append(r); t.append(s)
        return np.array(R), np.array(t)
    while True:
        for _ in range(6):
            R, t = moves(lab, k); e = ((moved(P, R, t) - V[None])**2).sum(-1).mean(1) + 1e-4 * np.array([((P - (P[lab == b].mean(0) if (lab == b).any() else 1e3))**2).sum(1) for b in range(k)]) * 0.02; lab = e.argmin(0)
        if k >= want: break
        err = e[lab, np.arange(n)]; tot = np.array([err[lab == b].sum() if (lab == b).sum() > 7 else 0 for b in range(k)]); b = tot.argmax()
        if tot[b] <= 0: break
        i = np.flatnonzero(lab == b); a = i[err[i].argmax()]; c = i[((V[:, i] - V[:, [a]])**2).sum(-1).mean(0).argmax()]
        D = lambda j: ((V[:, i] - V[:, [j]] - (P[i] - P[j]))**2).sum(-1).mean(0) + 0.05 * ((P[i] - P[j])**2).sum(-1)
        lab[i[D(a) < D(c)]] = k; k += 1
    for it in range(rounds):
        X = moved(P, R, t); W = np.zeros((n, k))
        for i in range(n):
            e = ((X[:, :, i] - V[None, :, i])**2).sum((1, 2)); c = np.argsort(e)[:8]
            for keep in (8, 4):
                A = X[c[:keep] if keep == 8 else c][:, :, i].reshape(len(c), -1).T; big = 30 * np.sqrt(F)
                w, _ = nnls(np.vstack([A, np.full((1, len(c)), big)]), np.append(V[:, i].reshape(-1), big))
                o = np.argsort(-w)[:4]; c = c[o[w[o] > 0.02]]
            w, _ = nnls(np.vstack([X[c][:, :, i].reshape(len(c), -1).T, np.full((1, len(c)), big)]), np.append(V[:, i].reshape(-1), big)); W[i, c] = w / w.sum()
        if it == rounds - 1: break
        S = np.einsum('nb,bfnj->fnj', W, X)
        for b in range(k):
            i = np.flatnonzero(W[:, b] > 0)
            if len(i) < 3: continue
            own = W[i, b][None, :, None] * X[b][:, i]; r, s = fit(P[i], V[:, i] - (S[:, i] - own), W[i, b]); R[b], t[b] = r, s
            new = P[i] @ r + s[:, None]; S[:, i] += W[i, b][None, :, None] * new - own; X[b][:, i] = new
    err = np.sqrt(((np.einsum('nb,bfnj->fnj', W, X) - V)**2).sum(-1))
    return R, t, W, err


# ---- the finer skin

def sharp(F, P, least): # the edges that stay edges: rims, and where two faces meet at more than so many degrees
    n = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); n /= np.linalg.norm(n, axis=1)[:, None] + 1e-9; E = {}
    for f, t in enumerate(F):
        for k in range(3): E.setdefault((min(t[k], t[(k+1) % 3]), max(t[k], t[(k+1) % 3])), []).append(f)
    return {e for e, f in E.items() if len(f) != 2 or n[f[0]] @ n[f[1]] < np.cos(np.radians(least))}
def loop(F, n, hard): # Loop's subdivision: new faces, the matrix that makes the new points from the old, the edges that stay edges
    mid, opp, ring = {}, {}, [set() for _ in range(n)]
    for t in F:
        for k in range(3):
            a, b, c = t[k], t[(k+1) % 3], t[(k+2) % 3]; e = (min(a, b), max(a, b)); mid.setdefault(e, n + len(mid)); opp.setdefault(e, []).append(c); ring[a].add(b); ring[b].add(a)
    I, J, X = [], [], []
    def row(i, d):
        for j, x in d: I.append(i); J.append(j); X.append(x)
    at = [[] for _ in range(n)]
    for a, b in hard: at[a].append(b); at[b].append(a)
    for v in range(n):
        k = len(ring[v])
        if k == 0 or len(at[v]) > 2: row(v, [(v, 1)])
        elif len(at[v]) == 2: row(v, [(v, .75), (at[v][0], .125), (at[v][1], .125)])
        else: b = (5/8 - (3/8 + np.cos(2 * np.pi / k) / 4)**2) / k; row(v, [(v, 1 - k * b)] + [(j, b) for j in ring[v]])
    new = set()
    for (a, b), m in mid.items():
        if (a, b) in hard: row(m, [(a, .5), (b, .5)]); new |= {(min(a, m), max(a, m)), (min(b, m), max(b, m))}
        else: row(m, [(a, 3/8), (b, 3/8)] + [(c, 1/8) for c in opp[(a, b)]])
    G = []
    for a, b, c in F: x, y, z = (mid[(min(p, q), max(p, q))] for p, q in ((a, b), (b, c), (c, a))); G += [(a, x, z), (x, b, y), (z, y, c), (x, y, z)]
    return np.array(G), sp.csr_matrix((X, (I, J)), (n + len(mid), n)), new
def finer(F, P, UV, levels, least=80, hold=0.5, flat=None): # UV: faces, 3, 2. hold: how closely the new skin passes through the old corners. flat: faces that stay as they are
    hard = sharp(F, P, least); S = sp.identity(len(P), format='csr')
    for _ in range(levels):
        if flat is not None: hard = hard | {(min(t[k], t[k-1]), max(t[k], t[k-1])) for t in F[flat] for k in range(3)}; flat = np.repeat(flat, 4)
        F, M, hard = loop(F, S.shape[0], hard); S = M @ S
        a, b, c = UV[:, 0], UV[:, 1], UV[:, 2]; x, y, z = (a + b) / 2, (b + c) / 2, (c + a) / 2; UV = np.stack([np.stack(t, 1) for t in ((a, x, z), (x, b, y), (z, y, c), (x, y, z))], 1).reshape(-1, 3, 2)
    A = S[:len(P)]; C = np.stack([sl.spsolve((A.T @ A + 0.01 * sp.identity(len(P))).tocsc(), A.T @ P[:, k] + 0.01 * P[:, k]) for k in range(3)], 1)
    return F, S @ (P + hold * (C - P)), UV, S
def normals(F, P):
    n = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); N = np.zeros_like(P)
    for k in range(3): np.add.at(N, F[:, k], n)
    return N / (np.linalg.norm(N, axis=1)[:, None] + 1e-9)

# ---- the files that the compiler takes

def chunk(name, size, data, flag=1999801): return struct.pack('<20siii', name.encode(), flag, size, len(data) // size) + data
def quat(R): # of rows (x' = x R)
    from scipy.spatial.transform import Rotation; return Rotation.from_matrix(np.swapaxes(R, -1, -2)).as_quat()
def joints(pos, parent, kids):
    d = np.zeros(len(pos), [('name', 'S64'), ('flags', '<u4'), ('kids', '<i4'), ('up', '<i4'), ('q', '<f4', 4), ('p', '<f4', 3), ('len', '<f4'), ('size', '<f4', 3)])
    d['name'] = [b'Root'] + [b'B%02d' % i for i in range(1, len(pos))]; d['kids'] = kids; d['up'] = parent; d['q'][:, 3] = 1; d['p'] = pos; return d
# In these files left and right are the other way round
MIRROR = np.array([1, -1, 1])
def psk(path, P, F, UV, mat, flags, W, pivot): # mat: of each face, flags: of each material
    P = P * MIRROR; pivot = pivot * MIRROR
    key = np.concatenate([F.reshape(-1, 1).astype(float), UV.reshape(-1, 2).round(5), np.repeat(mat, 3)[:, None]], 1); wedge, of = np.unique(key, axis=0, return_inverse=True); of = of.reshape(-1, 3); assert len(wedge) < 65536
    w = np.zeros(len(wedge), [('p', '<u4'), ('uv', '<f4', 2), ('m', 'u1'), ('r', 'u1'), ('x', '<u2')]); w['p'] = wedge[:, 0]; w['uv'] = wedge[:, 1:3]; w['m'] = wedge[:, 3]
    f = np.zeros(len(F), [('w', '<u2', 3), ('m', 'u1'), ('a', 'u1'), ('s', '<u4')]); f['w'] = of; f['m'] = mat; f['s'] = 1
    m = np.zeros(len(flags), [('name', 'S64'), ('t', '<i4'), ('f', '<u4'), ('x', '<i4', 4)]); m['name'] = [b'M%d' % i for i in range(len(flags))]; m['t'] = range(len(flags)); m['f'] = [(4 if x & 0x40 else 2 if x & 4 else 3 if x & 2 else 1 if x & 0x100 else 0) | (16 if x & 0x400000 else 0) for x in flags] # the game's flags, as these files call them
    i, b = np.nonzero(W); r = np.zeros(len(i), [('w', '<f4'), ('p', '<i4'), ('b', '<i4')]); r['w'] = W[i, b]; r['p'] = i; r['b'] = b + 1
    j = joints(np.vstack([np.zeros(3), pivot]), 0, [len(pivot)] + [0] * len(pivot))
    open(path, 'wb').write(chunk('ACTRHEAD', 1, b'')[:28] + b'\0\0\0\0' + chunk('PNTS0000', 12, P.astype('<f4').tobytes()) + chunk('VTXW0000', 16, w.tobytes()) + chunk('FACE0000', 12, f.tobytes()) + chunk('MATT0000', 88, m.tobytes()) + chunk('REFSKELT', 120, j.tobytes()) + chunk('RAWWEIGHTS', 12, r.tobytes()))
def psa(path, R, t, pivot, seqs): # seqs: (name, group, first, count, rate)
    R = R * MIRROR[:, None] * MIRROR; t = t * MIRROR; pivot = pivot * MIRROR
    n = len(pivot) + 1; a = np.zeros(len(seqs), [('name', 'S64'), ('group', 'S64'), ('bones', '<i4'), ('root', '<i4'), ('style', '<i4'), ('quotum', '<i4'), ('less', '<f4'), ('time', '<f4'), ('rate', '<f4'), ('start', '<i4'), ('first', '<i4'), ('count', '<i4')]); frames = []
    for i, (name, group, first, count, rate) in enumerate(seqs): a[i] = (name.encode(), group.encode(), n, 0, 0, n * count, 1, count, rate, 0, len(frames), count); frames += range(first, first + count)
    k = np.zeros((len(frames), n), [('p', '<f4', 3), ('q', '<f4', 4), ('t', '<f4')]); k['q'][:, 0, 3] = 1; k['t'] = 1; q = quat(R)
    for b in range(len(pivot)):
        for f in range(1, len(R[b])): # the short way from each picture to the next
            if q[b, f] @ q[b, f-1] < 0: q[b, f] *= -1
        k['q'][:, b+1] = q[b][frames] * SIGN; k['p'][:, b+1] = (pivot[b] @ R[b] + t[b])[frames]
    j = joints(np.vstack([np.zeros(3), pivot]), 0, [len(pivot)] + [0] * len(pivot))
    open(path, 'wb').write(chunk('ANIMHEAD', 1, b'')[:28] + b'\0\0\0\0' + chunk('BONENAMES', 120, j.tobytes()) + chunk('ANIMINFO', 168, a.tobytes()) + chunk('ANIMKEYS', 32, k.tobytes()))
SIGN = np.array([1, 1, 1, -1]) # the engine turns the other way round

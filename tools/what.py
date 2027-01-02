# what.py <x,y,z,pitch,yaw> <px,py>...: which faces of which models a pixel of a 1280 x 720 picture of that view shows, nearest first
import sys, math, numpy as np
at = list(map(float, sys.argv[1].split(','))); eye = np.array(at[:3]); p, y = (a*math.pi/32768 for a in at[3:5])
f = np.array([math.cos(p)*math.cos(y), math.cos(p)*math.sin(y), math.sin(p)]); r = np.array([-math.sin(y), math.cos(y), 0]); u = np.cross(f, r)*[1, 1, 1]
rays = [(s, f + r*((float(s.split(',')[0])+.5-640)/640) - u*((float(s.split(',')[1])+.5-360)/640)) for s in sys.argv[2:]]
if u[2] < 0: rays = [(s, d + 2*u*((float(s.split(',')[1])+.5-360)/640)) for s, d in rays]
box = {l.split()[1]: np.array(list(map(float, l.split()[2:8]))) for l in open('out/seen.txt') if l.startswith('see ')}
org = {l.split()[1]: np.array(list(map(float, l.split()[2:5]))) for l in open('out/pieces.txt') if l.startswith('piece ')}
tex, name = {}, None
for l in open('out/pieces.txt'):
    w = l.split()
    if w[0] == 'piece': name = w[1]; tex[name] = []
    elif w[0] == 'lod' and not tex[name]: tex[name] = [g for g in w[1:]]
hits = {s: [] for s, _ in rays}
for n, b in box.items():
    want = []
    for s, d in rays:
        d = np.where(abs(d) < 1e-9, 1e-9, d); a, c = (b[:3]-2-eye)/d, (b[3:]+2-eye)/d
        if max(np.minimum(a, c).max(), 0) <= np.maximum(a, c).min(): want.append((s, d))
    if not want: continue
    v, faces, g = [], [], 0
    for l in open('out/Models/%sa.obj' % n):
        if l[:2] == 'v ': x, z, yy = map(float, l.split()[1:]); v.append((x, yy, z))
        elif l[:2] == 'g ': g = int(l[7:])
        elif l[:2] == 'f ': faces.append([int(c.split('/')[0])-1 for c in l.split()[1:]] + [g])
    v = np.array(v) + org[n]; F = np.array(faces); A, B, C = v[F[:, 0]], v[F[:, 1]], v[F[:, 2]]
    for s, d in want:
        e1, e2 = B-A, C-A; q = np.cross(d, e2); det = (e1*q).sum(1); det = np.where(abs(det) < 1e-12, 1e-12, det); t = eye-A
        U = (t*q).sum(1)/det; k = np.cross(t, e1); W = (k@d)/det; h = (e2*k).sum(1)/det
        for i in np.where((U >= 0) & (W >= 0) & (U+W <= 1) & (h > .5))[0]: hits[s].append((round(float(h[i]), 2), n, tex[n][F[i, 3]], int(i), 'front' if det[i] > 0 else 'back', [np.round(x, 1).tolist() for x in (A[i], B[i], C[i])]))
for s in hits:
    print(s)
    for h in sorted(hits[s])[:8]: print('  ', *h)

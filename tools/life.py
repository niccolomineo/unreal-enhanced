"""life.py [model...]: the creatures and bodies of the game with finer models and skins, for the package EnhancedLife. Without names: all. The bones found and the larger skins are kept in keep/"""
import os, sys, numpy as np
from concurrent.futures import ProcessPoolExecutor
from PIL import Image, ImageFilter
from scipy.ndimage import distance_transform_edt, gaussian_filter, zoom
from upkg import Package
import dxt, flesh, larger
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = HERE + '/src/EnhancedLife/'; KEEP = HERE + '/keep/'; GAME = HERE + '/Unreal.app/Contents/Resources/System/UnrealShare.u'; NET = HERE + '/keep/x4plus.pth' # see larger.py
# model: (the picture of it to start from (None: the one with the least stretched skin), bones, times each face is divided in four, relief)
ALL = {'Brute1': (2, 26, 2, .35), 'Nali1': (30, 30, 2, .35), 'Tentacle1': (141, 32, 3, .6), 'Manta1': (26, 24, 2, .4), 'Rabbit': (0, 12, 3, .2), 'Bird': (0, 8, 2, .1), 'AmbientFish': (0, 5, 2, .05), 'Firefly': (0, 4, 1, 0), 'Skaarjw': (388, 44, 2, .35),
    'DeadMale1': (None, 26, 2, .2), 'DeadMale2': (None, 26, 2, .2), 'DeadMale3': (None, 26, 2, .2), 'Fem1Body': (None, 26, 2, .2)}
# what is left of them
ALL.update({n: (0, 1, 2, .2) for n in 'BruteHead BruteFoot BruteHand BrutePiece NaliHead NaliFoot NaliHand1 NaliHand2 NaliLeg NaliPart MantaHead MantaPart MantaTail MantaWing1 MantaWing2 TentArm TentBody TentHead TentPart Arm1M leg1M ThighM Male1Head FemHead1 LiverM stomachM PHeartM CowBody1 CowBody2 BigChunk1 bigchunk2 SkaarjHead SkaarjBody SkaarjHand SkaarjTail SkaarjLeg Body1'.split()})
P = Package(GAME)
MORE = {'Brute3': P, 'JNali2': P, **{n: Package('%s/home/Library/Application Support/Unreal/Textures/%s.utx' % (HERE, p)) for n, p in (('male1gib', 'Male1Skins'), ('male2gib', 'Male2Skins'), ('Kristoph', 'Male2Skins'), ('male3gib', 'Male3Skins'), ('femgib1', 'Female1Skins'))}} # skins that some of them wear instead, and where they are
def skin(name): return Image.fromarray((lambda a, c: c[a])(*P.skin(name)))
def rough(name): name = name.removesuffix('M'); q = MORE.get(name, P); d = q.about(name).get('DetailTexture'); return ' DETAIL=' + q.called(d) if d else '' # what one sees from very near
def own(name): return not (name.startswith('FireEffect') or 'HDTexture' in P.about(name)) # the engine has finer ones of some skins already
def worn(m, x): return m['skins'][x['tex']] + ('M' if x['flags'] & 2 else '') # the name of the skin of a part; M: with holes
def paint(name): # a skin four times as large
    out, holes = name, name.endswith('M'); name = name[:-1] if holes else name; a, c = MORE.get(name, P).skin(name); none = a == 0; keep = KEEP + name + '.png'; rgb = c[a].astype(float)
    if none.any() and not none.all(): i = distance_transform_edt(none, return_distances=False, return_indices=True); rgb = rgb[i[0], i[1]] # the colours go on under the parts left out, for clean rims
    if os.path.exists(keep): b = np.asarray(Image.open(keep)).astype(float)
    else: b = larger.larger(larger.weights(NET), np.pad(rgb, ((8, 8), (8, 8), (0, 0)), 'edge') / 255)[32:-32, 32:-32] * 255; Image.fromarray((b + .5).astype('u1')).save(keep)
    h, w = a.shape; small = b.reshape(h, 4, w, 4, 3).mean((1, 3)); b = b + zoom(gaussian_filter(rgb - small, (1.5, 1.5, 0)), (4, 4, 1), order=1, mode='nearest', grid_mode=True) # the game's own tints
    r = np.random.default_rng(len(name)); n = r.standard_normal((h * 4, w * 4)); n = gaussian_filter(n, .7) * 1.6 - gaussian_filter(n, 2.2) * 2; n += .6 * zoom(gaussian_filter(r.standard_normal((h * 2, w * 2)), 1) * 3, 2, order=1); b = b * (1 + .07 * np.clip(n, -2, 2))[..., None] # pores and grain
    cover = zoom(gaussian_filter((~none).astype(float), .6), 4, order=1, mode='nearest', grid_mode=True) > .5
    if not holes: b = np.where(cover[..., None], b, c[0])
    dxt.dds(OUT + 'Textures/%s.dds' % out, np.dstack([np.clip(b + .5, 0, 255), cover * 255 if holes else cover * 0 + 255]).astype('u1')); return out
def make(name):
    rest, want, levels, relief = ALL[name]; m = P.mesh(name); V = flesh.place(m); F = m['wedges']['v'][m['faces']['w']].astype(int) + m['sv']
    if rest is None: e = np.linalg.norm(V[:, F] - V[:, np.roll(F, 1, 1)], axis=-1); rest = int(((e - np.median(e, 0))**2).sum((1, 2)).argmin())
    keep = '%s%s-%d-%d.npz' % (KEEP, name, rest, want)
    if os.path.exists(keep): d = np.load(keep); R, t, W = d['R'], d['t'], d['W']
    else: R, t, W, err = flesh.bones(V, rest, want); np.savez(keep, R=R, t=t, W=W, err=err)
    UV = (m['wedges']['uv'][m['faces']['w']] + 0.5) / 256.0; mat = m['faces']['m'].astype(int)
    L = []; pivot = (W.T @ V[rest]) / np.maximum(W.sum(0), 1e-6)[:, None]; sizes = []
    flesh.psa(OUT + 'Models/%s.psa' % name, R, t, pivot, [(s['name'], s['group'], s['start'], s['count'], s['rate']) for s in m['seqs']])
    L += ['ANIM IMPORT ANIM=A%s ANIMFILE="../EnhancedLife/Models/%s.psa" COMPRESS=1 MAXKEYS=999999 IMPORTSEQS=1' % (name, name), 'ANIM DIGEST ANIM=A%s' % name]
    for s in m['seqs']: L += ['ANIM NOTIFY ANIM=A%s SEQ=%s TIME=%.4f FUNCTION=%s' % (name, s['name'], a, b) for a, b in s['notes']]
    blades = None
    if name == 'Skaarjw': e = np.linalg.norm(V[:, F] - V[:, np.roll(F, 1, 1)], axis=-1); blades = (e.max(0) > 3 * np.maximum(np.median(e, 0), .3)).any(1) # what comes out of its arms
    for kind, n in (('E', levels), ('F', levels - 1)) if len(F) * 4**levels > 2000 else (('E', levels),): # F: for when it is far away
        F2, Q, UV2, S = flesh.finer(F, V[rest], UV, n, flat=blades); mat2 = np.repeat(mat, 4**n)
        if blades is not None: k = ~np.repeat(blades, 4**n); F2, UV2, mat2 = (np.concatenate([a[k], b[blades]]) for a, b in ((F2, F), (UV2, UV), (mat2, mat))) # in one piece each: points in between would not stay in line as it slides out
        if relief: # what the skin shows as dark lies deeper
            d = np.zeros(len(Q)); c = np.zeros(len(Q))
            for k, x in enumerate(m['mats']):
                if x['flags'] & 6: continue
                i = skin(m['skins'][x['tex']]); g = np.asarray(i.convert('L'), float); big = 256 // g.shape[0] or 1; g = g - np.asarray(i.convert('L').filter(ImageFilter.GaussianBlur(7 / big)), float); g = np.clip(g / 45, -1, 1)
                f = F2[mat2 == k].reshape(-1); u = UV2[mat2 == k].reshape(-1, 2); y, x = (np.clip(u[:, 1] * g.shape[0], 0, g.shape[0] - 1).astype(int), np.clip(u[:, 0] * g.shape[1], 0, g.shape[1] - 1).astype(int)); np.add.at(d, f, g[y, x]); np.add.at(c, f, 1)
            Q = Q + flesh.normals(F2, Q) * (relief * d / np.maximum(c, 1))[:, None] * (1 if flip(V[rest], F) else -1)
        W2 = np.asarray(S @ W); o = np.argsort(-W2, 1)[:, 4:]; np.put_along_axis(W2, o, 0, 1); W2[W2 < 0.02] = 0; W2 /= W2.sum(1)[:, None]
        flesh.psk(OUT + 'Models/%s%s.psk' % (kind, name), Q, F2, UV2, mat2, [int(x['flags']) for x in m['mats']], W2, pivot)
        sizes.append(len(F2)); e = kind + name; L += ['MESH MODELIMPORT MESH=%s MODELFILE="../EnhancedLife/Models/%s.psk" EXTUV=1' % (e, e), 'MESH LODPARAMS MESH=%s STRENGTH=0' % e, 'MESH ORIGIN MESH=%s X=0 Y=0 Z=0' % e, 'MESHMAP SCALE MESHMAP=%s X=1 Y=1 Z=1' % e, 'MESH DEFAULTANIM MESH=%s ANIM=A%s' % (e, name)]
        for k, a in enumerate(m['mats']): L.append('MESHMAP SETTEXTURE MESHMAP=%s NUM=%d TEXTURE=%s.%s' % (e, k, 'EnhancedLife' if own(m['skins'][a['tex']]) else 'UnrealShare', worn(m, a) if own(m['skins'][a['tex']]) else m['skins'][a['tex']]))
    return name, sizes, ['#exec ' + y for y in L]
def flip(P, F): # do the faces' normals point outwards?
    return np.einsum('ij,ij->', P[F[:, 0]], np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])) > 0
if __name__ == '__main__':
    for d in (KEEP, OUT + 'Models', OUT + 'Classes', OUT + 'Textures'): os.makedirs(d, exist_ok=True)
    want = sys.argv[1:] or list(ALL); M = [P.mesh(n) for n in want]; S = sorted({worn(m, x) for m in M for x in m['mats'] if own(m['skins'][x['tex']])} | set(MORE)); X = ['#exec TEXTURE IMPORT NAME=%s FILE="../EnhancedLife/Textures/%s.dds" MIPS=ON LODSET=LODSET_Skin%s%s' % (n, n, ' FLAGS=2' if n.endswith('M') else '', rough(n)) for n in S]
    with ProcessPoolExecutor(4) as E:
        for n in E.map(paint, S): print('skin', n)
        for n, f, x in E.map(make, want): print(n, 'faces', *f); X += x
    open(OUT + 'Classes/EnhancedLife.uc', 'w').write('// Made by tools/life.py\nclass EnhancedLife extends Object abstract;\n' + '\n'.join(X) + '\n')

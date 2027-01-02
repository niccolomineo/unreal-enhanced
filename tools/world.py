"""world.py <game> <map> <file>: writes down a level of the game for the exporter (exporter/main.cpp reads it, in the same order)"""
import struct, sys, os, glob
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from level import Level
from upkg import Package

FLAGS = dict(bInvisible=1, bMasked=2, bTransparent=4, bNotSolid=8, bEnvironment=0x10, bSemisolid=0x20, bModulate=0x40, bFakeBackdrop=0x80, bTwoSided=0x100, bAutoUPan=0x200, bAutoVPan=0x400, bNoSmooth=0x800, bBigWavy=0x1000, bSmallWavy=0x2000,
    bWaterWavy=0x4000, bLowShadowDetail=0x8000, bNoMerge=0x10000, bCloudWavy=0x20000, bDirtyShadows=0x40000, bHighLedge=0x80000, bSpecialLit=0x100000, bGouraud=0x200000, bUnlit=0x400000, bHighShadowDetail=0x800000, bPortal=0x4000000, bMirrored=0x8000000)

class File(Package): # any package of the game: with the ways to read objects that Level has
    all, full, held, stack = Level.all, Level.full, Level.held, Level.stack
    def class_defaults(self, e): # they end the class. What stands before them is only as long as its script, so they are looked for
        end = e[3] + e[4]
        for at in range(e[3], end - 30):
            try:
                self.p = at + 42; n = self.index() # after masks, label, flags and id: the classes that it needs, the packages, where it lives and its settings file
                if not 0 < n < 1000: continue
                for _ in range(n):
                    i = self.index(); self.p += 8
                    if not (-len(self.imports) <= i <= len(self.exports)) or i == 0 or self.p > end: raise ValueError
                n = self.index()
                if not 0 <= n < 60: continue
                for _ in range(n): self.names[self.index()]
                self.index(); self.names[self.index()]; r = self.all()
                if self.p == end: return r
            except (IndexError, ValueError, struct.error, UnicodeError): pass
        raise Exception('no defaults in ' + e[0])

class Game:
    def __init__(self, folder):
        self.files = {os.path.splitext(os.path.basename(f))[0].lower(): f for d in ('Textures/*.utx', 'System/*.u') for f in glob.glob(os.path.join(folder, d))}; self.open = {}; self.known = {}
    def file(self, name):
        name = name.lower()
        if name not in self.open: self.open[name] = File(self.files[name])
        return self.open[name]
    def find(self, P, i, kind=''): # an object that P speaks of: the package that has it, and its entry there
        if i > 0: return P, P.exports[i-1]
        full = P.full(i).split('.') # engine 227 moved much of UnrealI to UnrealShare
        return next((Q, e) for Q in map(self.file, (full[0], 'UnrealShare')) for e in Q.exports if e[0].lower() == full[-1].lower() and (Q.called(e[1]) or 'Class').endswith(kind))
    def kind(self, P, i): # a class: the names of it and of those it comes from, and what its objects are set to unless they say otherwise
        P, e = self.find(P, i, 'Class'); at = P, e[0]
        if at not in self.known:
            names, r = self.kind(P, e[6]) if e[6] else ([], {})
            own = P.class_defaults(e) if e[6] else {}; self.known[at] = [e[0]] + names, {**r, **{k: (P, v) if k in ('Mesh', 'Skin', 'Texture') else v for k, v in own.items()}}
        return self.known[at]

def main(folder, path, out):
    G = Game(folder); L = Level(path); G.open[os.path.splitext(os.path.basename(path))[0].lower()] = L
    w = lambda f, *v: struct.pack('<' + f, *v); text = lambda s: w('i', len(s)) + s.encode('latin1'); many = lambda l: w('i', len(l)) + b''.join(l); raw = lambda a: w('i', len(a)) + a.tobytes()
    textures, meshes = {}, {} # by where they are: number, as written
    def texture(P, i):
        if not i: return -1
        Q, e = G.find(P, i, 'Texture'); at = id(Q), e[3]
        if at not in textures:
            Q.p = e[3]; s = {**G.kind(Q, e[1])[1], **Level.all(Q)}; w_, h, pixels, colors = s['USize'], s['VSize'], np.zeros(0, 'u1'), np.zeros((0, 3), 'f4')
            if Q.d[Q.p] and s.get('Format', 0) == 0 and s.get('Palette'): Q.p += 1; pixels = Q.lazy('u1'); w_, h = Q.un('<ii')
            if s.get('Palette'): R, c = G.find(Q, s['Palette'], 'Palette'); R.p = c[3]; R.props(); colors = (R.array('<u4').view('u1').reshape(-1, 4)[:, :3] / np.float32(255)).astype('f4')
            name = next(k for k, v in G.open.items() if v is Q); name = os.path.splitext(os.path.basename(G.files.get(name, path)))[0]
            textures[at] = len(textures), text(name) + text(e[0]) + w('iiIfi', w_, h, sum(f for k, f in FLAGS.items() if s.get(k)), s.get('DrawScale', 1.0), bool(s.get('AnimNext') or s.get('bRealtime'))) + raw(colors) + raw(pixels)
        return textures[at][0]
    def mesh(P, i):
        Q, e = G.find(P, i, 'Mesh'); at = id(Q), e[3]
        if at not in meshes:
            m = Package.mesh(Q, e[0]); looks = m['looks']; parts = []; last = None
            for f in m['faces']:
                flags, t = (int(x) for x in m['mats'][f['m']])
                if flags & 1: continue
                if last != (flags, t): parts.append((flags, t, [])); last = flags, t
                for k in f['w']:
                    v = int(m['wedges']['v'][k]) + m['sv']; v = Q.remap[v] if len(Q.remap) else v; parts[-1][2].append(w('5f', *m['verts'][0][v], *(m['wedges']['uv'][k] / np.float32(255))))
            meshes[at] = len(meshes), text(e[0]) + w('3f3f3i', *m['scale'], *m['origin'], *m['turn']) + many([w('Ii', f, texture(Q, looks[t]) if t < len(looks) else -1) + many(c) for f, t, c in parts])
        return meshes[at][0]
    # The actors, in the order that the level has them
    e = next(e for e in L.exports if L.called(e[1]) == 'Level'); L.p = e[3]; L.stack() if e[5] & 0x02000000 else 0; L.all(); n, _ = L.un('<ii'); order = [i for i in (L.index() for _ in range(n)) if i > 0]
    actors, where = [], {}; place = {L.full(i): i for i in range(-len(L.imports), len(L.exports) + 1) if i}
    for i in order:
        e = L.exports[i-1]; names, s = G.kind(L, e[1]); L.p = e[3]; L.stack() if e[5] & 0x02000000 else 0; own = L.all(); s = {**s, **own}; where[i] = len(actors)
        scale = struct.unpack_from('<3f', s['MainScale']) if 'MainScale' in s else (1.0,) * 3; m = -1; sides = []; box = (0.0,) * 6
        if s.get('DrawType') == 2 and s.get('Mesh') and s['Mesh'] != 0: m = mesh(*(s['Mesh'] if type(s['Mesh']) is tuple else (L, s['Mesh'])))
        if 'Mover' in names:
            at, pivot = np.array(s['Location']), np.array(s.get('PrePivot', (0, 0, 0))); L.p = L.exports[s['Brush'] - 1][3]; L.props(); b = np.array(L.un('<6f')).reshape(2, 3)
            p, y, r = (x % 65536 * np.pi / 32768 for x in s.get('Rotation', (0, 0, 0))); sp, cp, sy, cy, sr, cr = np.sin(p), np.cos(p), np.sin(y), np.cos(y), np.sin(r), np.cos(r)
            turn = np.array([[cp*cy, cp*sy, sp], [sr*sp*cy - cr*sy, sr*sp*sy + cr*cy, -sr*cp], [-(cr*sp*cy + sr*sy), sr*cy - cr*sp*sy, cr*cp]])
            c = np.array([((b[[x, yy, z], [0, 1, 2]] - pivot) * scale) @ turn + at for x in (0, 1) for yy in (0, 1) for z in (0, 1)]); box = (*c.min(0), *c.max(0))
            for t, flags, base, N, U, V, pan, corners in L.brush(s): sides.append(w('iI12fii', texture(L, place.get(t, 0)), flags, *base, *N, *U, *V, *pan) + many([w('3f', *p) for p in corners]))
        actors.append(text(e[0]) + many([text(k) for k in names]) + w('3f3f3f3if', *s.get('Location', (0, 0, 0)), *s.get('PrePivot', (0, 0, 0)), *scale, *s.get('Rotation', (0, 0, 0)), s.get('DrawScale', 1.0))
            + w('8i', *(s.get('Light' + k, 0) for k in ('Type', 'Effect', 'Brightness', 'Hue', 'Saturation', 'Radius', 'Cone', 'Phase'))) + w('6i', *(bool(s.get(k)) for k in ('bStatic', 'bHidden', 'bNoDelete', 'bCorona', 'bSpecialLit', 'bWaterZone'))) + w('i', m) + many(sides) + w('6f', *box))
    surfs = [w('iI7i', texture(L, s['tex']), s['flags'], s['base'], s['normal'], s['u'], s['v'], s['light'], *s['pan']) for s in L.surfs]
    zones = [where.get(z, -1) for z in L.zones]; zones += [-1] * (64 - len(zones))
    with open(out, 'wb') as f:
        for l in (textures, meshes): f.write(many([v[1] for v in l.values()]))
        f.write(many(actors)); f.write(raw(L.vectors.astype('<f4'))); f.write(raw(L.points.astype('<f4'))); f.write(many([w('i', v[0]) for v in L.verts]))
        f.write(many([w('4f10i', *n['plane'], n['pool'], n['surf'], n['back'], n['front'], n['same'], *n['zone'], n['count'], *n['leaf']) for n in L.nodes])); f.write(many(surfs)); f.write(many([w('4f2i', *l) for l in L.lights])); f.write(many([w('i', z) for z in zones]))
    print('Level:', len(textures), 'textures', len(meshes), 'meshes', len(actors), 'actors', len(L.nodes), 'nodes', len(L.lights), 'light maps')
if __name__ == '__main__': main(*sys.argv[1:4])

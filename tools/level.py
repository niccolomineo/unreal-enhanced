"""level.py <map.unr>: reads a level of the game: its surfaces, and its actors with what they are set to. By itself: tells what is in it"""
import struct, sys, os, math, collections
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from upkg import Package

class Level(Package):
    def __init__(self, path):
        super().__init__(path); self.actors = []
        for e in self.exports:
            if e[4] and not e[2] and self.called(e[1]) not in (None, 'Level', 'Model', 'Polys', 'Vectors', 'BspNodes', 'BspSurfs', 'Verts', 'TextBuffer', 'Package', 'Texture', 'Palette', 'Sound', 'Music', 'Mesh', 'LodMesh'):
                self.p = e[3]
                if e[5] & 0x02000000: self.stack()
                a = self.all(); a['name'], a['class'] = e[0], self.called(e[1]); self.actors.append(a)
        m = max((e for e in self.exports if self.called(e[1]) == 'Model'), key=lambda e: e[4]); self.p = m[3]; self.props(); self.p += 25 + (16 if self.ver > 61 else 12)
        if self.ver <= 61:
            at = [self.exports[self.index() - 1][3] for _ in range(5)]; after = self.p
            self.vectors, self.points = (self.table(o, lambda: self.un('<3f')) for o in at[:2])
            self.nodes = self.table(at[2], self.node); self.zones = [(self.index(), self.un('<QQ'))[0] for _ in range(self.index())]
            self.surfs = self.table(at[3], self.surf); self.verts = self.table(at[4], lambda: (self.index(), self.index())); self.p = after
        else:
            read = lambda one: [one() for _ in range(self.index())]
            self.vectors, self.points = read(lambda: self.un('<3f')), read(lambda: self.un('<3f'))
            self.nodes, self.surfs, self.verts = read(self.node), read(self.surf), read(lambda: (self.index(), self.index()))
            self.un('<i'); self.zones = [(self.index(), self.un('<QQ'))[0] for _ in range(self.un('<i')[0])]
        self.index(); self.lights = [self.lightmap() for _ in range(self.index())]
        self.vectors, self.points = np.array(self.vectors), np.array(self.points)
    def stack(self): # where the scripts of an object stand
        n = self.index()
        if n: self.index(); self.p += 12; self.index()
    def table(self, at, one): self.p = at; self.props(); n, _ = self.un('<ii'); return [one() for _ in range(n)]
    def node(self):
        n = dict(plane=self.un('<4f')); self.p += 9; n['pool'], n['surf'], n['back'], n['front'], n['same'], _, _, *n['zone'] = (self.index() for _ in range(9)); n['count'] = self.d[self.p]; self.p += 1; n['leaf'] = self.un('<ii'); return n
    def surf(self):
        s = dict(tex=self.index(), flags=self.un('<I')[0], base=self.index(), normal=self.index(), u=self.index(), v=self.index(), light=self.index(), poly=self.index()); s['pan'] = self.un('<hh'); s['brush'] = self.called(self.index()); return s
    def lightmap(self): # how the squares of light lie on a surface: pan, size of a square, how many
        _, x, y, _ = self.un('<i3f'); size = self.index(), self.index(); r = x, y, *self.un('<2f'), *size; self.un('<i'); return r
    def all(self): # every property of an object
        r = {}
        while True:
            n = self.names[self.index()]
            if n == 'None': return r
            i = self.d[self.p]; self.p += 1; k = i & 15; z = i >> 4 & 7; kind = self.names[self.index()] if k == 10 else ''
            size = (1, 2, 4, 12, 16)[z] if z < 5 else self.un(('<B', '<H', '<I')[z-5])[0]
            if k == 3: r[n] = i >> 7; continue
            at = 0
            if i & 128:
                at = self.d[self.p]; self.p += 1
                if at & 128: at = (at & 127) << 8 | self.d[self.p]; self.p += 1
            q = self.p
            if k == 1: v = self.d[q]
            elif k == 2: v = self.un('<i')[0]
            elif k == 4: v = self.un('<f')[0]
            elif k == 5: v = self.index()
            elif k == 6: v = self.names[self.index()]
            elif k == 11 or kind == 'Vector': v = np.array(self.un('<3f'))
            elif k == 12 or kind == 'Rotator': v = self.un('<3i')
            elif k in (7, 13): v = self.d[q+1:q+size-1].decode('latin1')
            else: v = self.d[q:q+size]
            self.p = q + size; r[n + '[%d]' % at if at else n] = v
    def full(self, i): # an object with all that holds it
        s = []
        while i:
            if i > 0: e = self.exports[i-1]; s.append(e[0]); i = e[2]
            else: n, i = self.held[-i-1]; s.append(n)
        return '.'.join(s[::-1])
    @property
    def held(self):
        if not hasattr(self, '_held'):
            keep = self.p; self.p = struct.unpack_from('<IHHIiiiiii', self.d, 0)[9]; self._held = []
            for _ in self.imports: self.index(); self.index(); o = self.un('<i')[0]; self._held.append((self.names[self.index()], o))
            self.p = keep
        return self._held
    def corners(self, n): return self.points[[self.verts[n['pool'] + k][0] for k in range(n['count'])]]
    def brush(self, a): # the faces of an actor that is made of them: texture, flags, a corner of the texture, its axes, pan, corners
        self.p = self.exports[a['Brush'] - 1][3]; self.props(); self.p += 25 + (16 if self.ver > 61 else 12)
        for _ in range(5): self.index()
        self.p = self.exports[self.index() - 1][3]; self.props(); n, _ = self.un('<ii'); r = []
        for _ in range(n):
            k = self.index(); base, N, U, V, *c = (np.array(self.un('<3f')) for _ in range(4 + k)); flags, = self.un('<I'); self.index(); t = self.index(); self.index(); self.index(); self.index(); r.append((self.full(t), flags, base, N, U, V, self.un('<hh'), np.array(c)))
        return r

def area(p): return 0.5 * np.linalg.norm(sum(np.cross(p[i] - p[0], p[i+1] - p[0]) for i in range(1, len(p) - 1)))
if __name__ == '__main__':
    L = Level(sys.argv[1]); t = collections.defaultdict(lambda: [0, 0, set()])
    for n in L.nodes:
        if n['count'] < 3: continue
        s = L.surfs[n['surf']]; k = t[L.full(s['tex']), s['flags'] & 0x0fffffff]; k[0] += area(L.corners(n)); k[1] += 1; k[2].add(n['surf'])
    print(len(L.nodes), 'nodes', len(L.surfs), 'surfaces', len(L.points), 'points', len(L.actors), 'actors', len(L.zones), 'zones')
    for (n, f), (a, c, s) in sorted(t.items(), key=lambda x: -x[1][0]): print('%9d %5d %4d %08x %s' % (a, c, len(s), f, n))

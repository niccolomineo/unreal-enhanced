"""upkg.py <package.u> [model]: reads the animated models (LodMesh) out of a package of the game. Without a model: lists them"""
import struct, sys
import numpy as np

class Package:
    def __init__(self, path):
        self.d = open(path, 'rb').read(); self.p = 0
        tag, self.ver, _, _, nn, no, en, eo, in_, io = self.un('<IHHIiiiiii'); assert tag == 0x9E2A83C1, 'not a package'
        self.p = no; self.names = []
        for _ in range(nn):
            if self.ver >= 64: n = self.index(); s = self.d[self.p:self.p+n-1]; self.p += n
            else: e = self.d.index(b'\0', self.p); s = self.d[self.p:e]; self.p = e + 1
            self.names.append(s.decode('latin1')); self.p += 4
        self.p = io; self.imports = []
        for _ in range(in_): self.index(); self.index(); self.un('<i'); self.imports.append(self.names[self.index()])
        self.p = eo; self.exports = []
        for _ in range(en):
            c, b, g, n, f = self.index(), self.index(), self.un('<i')[0], self.index(), self.un('<I')[0]; size = self.index()
            if f & 256: self.p += 4 # engine 227 keeps something more there
            off = self.index() if size else 0
            self.exports.append((self.names[n], c, g, off, size, f, b))
    def un(self, f): r = struct.unpack_from(f, self.d, self.p); self.p += struct.calcsize(f); return r
    def index(self):
        b = self.d[self.p]; self.p += 1; neg, r, more, s = b & 128, b & 63, b & 64, 6
        while more: b = self.d[self.p]; self.p += 1; r |= (b & 127) << s; s += 7; more = b & 128
        return -r if neg else r
    def called(self, i): return None if i == 0 else self.exports[i-1][0] if 0 < i <= len(self.exports) else self.imports[-i-1] if i < 0 else '?'
    def list(self, kind): return [e[0] for e in self.exports if self.called(e[1]) == kind]
    def array(self, t): n = self.index(); r = np.frombuffer(self.d, t, n, self.p); self.p += r.nbytes; return r
    def lazy(self, t): self.p += 4 if self.ver > 61 else 0; return self.array(t)
    def props(self): # the properties that an object may have before its data: objects and whole numbers
        r = {}
        while True:
            n = self.names[self.index()]
            if n == 'None': return r
            i = self.d[self.p]; self.p += 1; k = i & 15; z = i >> 4 & 7
            if k == 10: self.index()
            size = (1, 2, 4, 12, 16)[z] if z < 5 else self.un(('<B', '<H', '<I')[z-5])[0]
            if k == 3: continue
            if i & 128: self.p += 1
            q = self.p
            if k == 5: r[n] = self.index()
            elif k == 2: r[n] = self.un('<i')[0]
            elif k == 1: r[n] = self.d[q]
            self.p = q + size
    def find(self, name, kind=None): return next(e for e in self.exports if e[0].lower() == name.lower() and self.called(e[1]) == kind)
    def about(self, name): self.p = self.find(name, 'Texture')[3]; return self.props()
    def skin(self, name): # a texture with a palette: numbers, palette
        e = self.find(name, 'Texture'); self.p = e[3]; r = self.props(); self.index(); a = self.lazy('u1'); w, h = self.un('<ii')
        self.p = self.exports[r['Palette'] - 1][3]; self.props(); return a.reshape(h, w), self.array('<u4').view('u1').reshape(-1, 4)[:, :3]
    def mesh(self, name):
        e = self.find(name, 'LodMesh'); self.p = e[3]; self.props(); self.p += 25 + 16; m = {}
        v = self.lazy('<i4'); m['verts'] = np.stack([v << 21 >> 21, v << 10 >> 21, v >> 22], -1).astype(float)
        self.lazy('V20'); m['seqs'] = []
        for _ in range(self.index()):
            s = dict(name=self.names[self.index()], group=self.names[self.index()]); s['start'], s['count'] = self.un('<ii'); s['notes'] = [(self.un('<f')[0], self.names[self.index()]) for _ in range(self.index())]; s['rate'] = self.un('<f')[0]; m['seqs'].append(s)
        self.lazy('V8'); self.p += 25 + 16; self.lazy('<i4'); m['looks'] = [self.index() for _ in range(self.index())]; m['skins'] = [self.called(i) for i in m['looks']]
        self.array('V25'); self.array('V16'); m['fv'], m['frames'], _, _ = self.un('<iiII'); m['scale'] = self.un('<3f'); m['origin'] = self.un('<3f'); m['turn'] = self.un('<3i'); self.p += 8; self.array('<f4')
        self.array('<u2'); self.array('<u2'); m['faces'] = self.array('<u2').reshape(-1) if 0 else self.array([('w', '<u2', 3), ('m', '<u2')]); self.array('<u2')
        m['wedges'] = self.array([('v', '<u2'), ('uv', 'u1', 2)]); m['mats'] = self.array([('flags', '<u4'), ('tex', '<i4')]); m['special'] = self.array([('w', '<u2', 3), ('m', '<u2')])
        m['mv'], m['sv'] = self.un('<ii'); self.p += 24; self.remap = self.array('<u2'); m['old'], = self.un('<i'); m['left'] = e[3] + e[4] - self.p
        m['verts'] = m['verts'].reshape(m['frames'], m['fv'], 3)
        return m
if __name__ == '__main__':
    P = Package(sys.argv[1])
    for n in sys.argv[2:] or P.list('LodMesh'):
        if len(sys.argv) < 3: print(n); continue
        m = P.mesh(n); print(n, 'frames', m['frames'], 'points', m['fv'], '(special %d)' % m['sv'], 'faces', len(m['faces']), 'materials', [(hex(a['flags']), a['tex']) for a in m['mats']], m['skins'], 'scale', [round(x, 3) for x in m['scale']], m['origin'], m['turn'], 'left', m['left'], 'remap', len(P.remap), [s['name'] for s in m['seqs']][:6], sum(len(s['notes']) for s in m['seqs']))

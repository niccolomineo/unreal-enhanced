"""enlarge.py [<which> <of how many>]: the textures of both levels four times as large, in keep/tex (larger.py): those on the walls of the Vortex Rikers, and those that NyLeve's models use (out/pieces.txt). Each is made twice, once in a mirror: the network draws sharper on the left, so the left half comes from one and the right half from the other"""
import sys, os
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, HERE + '/tools'); os.chdir(HERE)
import larger
from level import Level, Package
GAME = 'home/Library/Application Support/Unreal/'; FROM = GAME + 'Textures/'; BACK = 64 # so many dots more on each side, as the wall goes on: with fewer the grain differs from one edge to the other
def twice(w, a):
    big = lambda a: larger.larger(w, np.pad(a, ((BACK, BACK), (BACK, BACK), (0, 0)), 'wrap') / 255)[BACK*4:-BACK*4, BACK*4:-BACK*4]
    n = a.shape[1] * 4; x = np.clip((np.arange(n) / n - .5) * 4 + .5, 0, 1); x = (x * x * (3 - 2 * x))[None, :, None]; return big(a) * (1 - x) + big(a[:, ::-1])[:, ::-1] * x
if __name__ == '__main__':
    me, of = (int(x) for x in (sys.argv[1:3] or (0, 1))); L = Level(GAME + 'Maps/Vortex2.unr'); packs = {}; w = larger.weights('keep/x4plus.pth'); os.makedirs('keep/tex', exist_ok=True)
    names = {L.full(s['tex']) for s in L.surfs if s['tex']}
    for l in open('out/pieces.txt') if os.path.exists('out/pieces.txt') else (): names |= {g.split(',')[0] for g in l.split()[1:] if '.' in g and (l[:4] == 'mix ' and g[:1].isalpha() or l[:4] == 'lod ' and 'M' not in g.split(',')[1])} # not those with holes
    names = {(n.split('.')[0].lower(), n.split('.')[-1].lower()): n for n in sorted(names)}.values() # without its group or with, it is the same
    for i, n in enumerate(names):
        p, t = n.split('.')[0], n.split('.')[-1]; out = 'keep/tex/%s.%s.png' % (p, t)
        if i % of != me or os.path.exists(out): continue
        if p not in packs: packs[p] = Package(next(d + x for d in (FROM, 'Unreal.app/Contents/Resources/System/') for x in os.listdir(d) if x.lower() in (p.lower() + '.utx', p.lower() + '.u')))
        try: a, c = packs[p].skin(t)
        except Exception as e: print('not a picture:', n, e); continue
        Image.fromarray((twice(w, c[a]) * 255 + .5).astype('u1')).save(out); print(n, a.shape, flush=True)

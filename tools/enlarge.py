"""enlarge.py [<which> <of how many>]: the textures of the Vortex Rikers four times as large, in keep/tex (larger.py). Each is made twice, once in a mirror: the network draws sharper on the left, so the left half comes from one and the right half from the other"""
import sys, os
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, HERE + '/tools'); os.chdir(HERE)
import larger
from level import Level, Package
GAME = 'home/Library/Application Support/Unreal/'; FROM = GAME + 'Textures/'; BACK = 24 # so many dots more on each side, as the wall goes on
def twice(w, a):
    big = lambda a: larger.larger(w, np.pad(a, ((BACK, BACK), (BACK, BACK), (0, 0)), 'wrap') / 255)[BACK*4:-BACK*4, BACK*4:-BACK*4]
    n = a.shape[1] * 4; x = np.clip((np.arange(n) / n - .5) * 4 + .5, 0, 1); x = (x * x * (3 - 2 * x))[None, :, None]; return big(a) * (1 - x) + big(a[:, ::-1])[:, ::-1] * x
if __name__ == '__main__':
    me, of = (int(x) for x in (sys.argv[1:3] or (0, 1))); L = Level(GAME + 'Maps/Vortex2.unr'); packs = {}; w = larger.weights('keep/x4plus.pth'); os.makedirs('keep/tex', exist_ok=True)
    for i, n in enumerate(sorted({L.full(s['tex']) for s in L.surfs if s['tex']})):
        p, t = n.split('.')[0], n.split('.')[-1]; out = 'keep/tex/%s.%s.png' % (p, t)
        if i % of != me or os.path.exists(out): continue
        if p not in packs: packs[p] = Package(FROM + next(x for x in os.listdir(FROM) if x.lower() == p.lower() + '.utx'))
        try: a, c = packs[p].skin(t)
        except Exception as e: print('not a picture:', n, e); continue
        Image.fromarray((twice(w, c[a]) * 255 + .5).astype('u1')).save(out); print(n, a.shape, flush=True)

"""leaves.py <out folder> <tints.txt>: the sprigs and fronds that the plants are made of, each in 32 colours (the light is in them), as Card0.dds ... Card5.dds
What they are: 0 ivy, 1 a hanging strand, 2 a twig of a bush, 3 a tuft of a tree, 4 the frond of a fern, 5 that of a palm. Roots are at the bottom"""
import sys, numpy as np
from PIL import Image, ImageDraw
import dxt
S = 4 # drawn so many times larger

def draw(w, h, leaves, stems):
    """leaves: (x, y, way, length, width, shape, bright, hue, bend), back to front; 0..1 along the height, x from the middle; way: 0 = up, clockwise"""
    W, H = w*S, h*S; rgb, a = np.zeros((H, W, 3), 'f4'), np.zeros((H, W), 'f4'); im = Image.new('L', (W, H)); pen = ImageDraw.Draw(im)
    def lay(points, colour, soft=None): # colour(x, y) for what it covers
        x, y = points[:, 0]*H + W/2, H - points[:, 1]*H; lo = np.maximum(np.floor([y.min(), x.min()]).astype(int) - 1, 0); hi = np.minimum(np.ceil([y.max(), x.max()]).astype(int) + 2, [H, W])
        if (hi <= lo).any(): return
        im.paste(0, (int(lo[1]), int(lo[0]), int(hi[1]), int(hi[0]))); pen.polygon(list(zip(x.tolist(), y.tolist())), fill=255)
        s = np.s_[lo[0]:hi[0], lo[1]:hi[1]]; m = np.asarray(im.crop((int(lo[1]), int(lo[0]), int(hi[1]), int(hi[0]))), 'f4')/255; Y, X = np.mgrid[s]; c = colour((X + .5 - W/2)/H, (H - Y - .5)/H)
        k = m*(soft or 1); rgb[s] = rgb[s]*(1 - k[..., None]) + c*k[..., None]
        if soft is None: a[s] = np.maximum(a[s], m)
    for path, thick, tone in stems:
        p = np.array(path, 'f4'); d = np.gradient(p, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True) + 1e-9; n = np.stack([-d[:, 1], d[:, 0]], 1); t = thick*np.linspace(1, .45, len(p))[:, None]
        lay(np.concatenate([p + n*t, (p - n*t)[::-1]]), lambda x, y: np.ones(x.shape + (1,))*np.array(tone))
    for x0, y0, way, long, wide, shape, bright, hue, bend in leaves:
        u = np.array([np.sin(way), np.cos(way)]); v = np.array([u[1], -u[0]]); t, half = shape # along it, and how wide there
        put = lambda t, q: np.array([x0, y0]) + np.outer(t*long, u) + np.outer(q*wide + bend*long*t*t, v)
        out = np.concatenate([put(t, half), put(t, -half)[::-1]]); o = np.array([x0, y0])
        def colour(x, y):
            p, q = ((x - o[0])*u[0] + (y - o[1])*u[1])/long, ((x - o[0])*v[0] + (y - o[1])*v[1]); q = (q - bend*long*p*p)/wide; e = np.maximum(np.interp(p, t, half), .03); r = np.clip(np.abs(q)/e, 0, 1.2)
            vein = np.exp(-(q*wide/long/.018)**2)*.38 + .13*np.maximum(0, np.cos((p - .55*np.abs(q)*wide/long)*2*np.pi*6.5))**6*(r < .9)
            b = bright*(1.07 - .16*(q > 0) - .22*r**4 + vein)*(.74 + .36*np.clip(p*1.6, 0, 1)); old = np.clip(p*1.3 - .75, 0, 1)*.25
            return b[..., None]*(np.array(hue) + old[..., None]*np.array([.5, .1, -.1]))
        lay(out + [.006, -.008], lambda x, y: np.full(x.shape + (3,), .10), .5); lay(out, colour) # its shadow on what is behind
    f = lambda z: z.reshape(h, S, w, S, -1).mean((1, 3)); cover = f(a)[..., 0]; rgb = f(rgb*a[..., None])/np.maximum(cover, 1e-3)[..., None]
    k = cover > .02; flat, m = rgb.copy(), cover.copy()
    for _ in range(4): # the colour goes on a little beyond the edge, or a dark line would show there. Then black: moving lamps add their light to all of it
        q = sum(np.roll(flat*(m > .02)[..., None], s, (0, 1)) for s in ((1, 0), (-1, 0), (0, 1), (0, -1))); c = sum(np.roll((m > .02).astype('f4'), s, (0, 1)) for s in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        new = (m <= .02) & (c > 0); flat[new] = q[new]/c[new][:, None]; m[new] = 1
    flat[m <= .02] = 0; return flat/rgb[k].mean(), cover

def outline(kind):
    t = np.linspace(0, 1, 40)
    if kind == 'ivy': # five lobes
        k = [(0, .0), (.03, .30), (.10, .52), (.17, .50), (.24, .40), (.36, .62), (.43, .66), (.50, .38), (.60, .27), (.78, .20), (.92, .09), (1, 0)]; t = np.linspace(0, 1, 60); return t, np.interp(t, *zip(*k))
    if kind == 'long': return t, np.sin(np.pi*t**.85)**.9*.5
    return t, np.sin(np.pi*t**.7)**.8*.5*(1 - .25*t) # round behind, pointed ahead

def tiles():
    R = np.random.default_rng(11); U = R.uniform
    hue = lambda: np.array([1.0, 1.0, .85])*[U(.82, 1.18), U(.95, 1.05), U(.7, 1.1)]
    wood = (.55, .40, .28); ivy, oval, long = outline('ivy'), outline('oval'), outline('long'); out = []
    # ivy: two stems that cross the card, leaves hanging to both sides
    L, stems = [], []
    for s in (-1, 1):
        p = [(s*.14 + .10*np.sin(k*1.1 + s), .04 + .92*k/9) for k in range(10)]; stems.append((p, .006, wood))
        for k in range(9):
            x, y = p[k]; d = s*(1 if k % 2 else -1); L.append((x + d*U(.03, .09), y + U(.03, .1), np.pi + d*-U(.3, 1.2), U(.17, .25), U(.15, .22), ivy, 0, hue(), U(-.1, .1)))
    L = [L[i] for i in R.permutation(len(L))]; L = [l for l in L if abs(l[0] + np.sin(l[2])*l[3]) < .47 and .02 < l[1] + np.cos(l[2])*l[3]]; out.append((256, 256, L, stems))
    # a strand
    L, p = [], [(.015*np.sin(k*.9), k/15) for k in range(16)]
    for k in range(26): d = 1 if k % 2 else -1; y = .05 + .93*k/26; L.append((.01*d, y, np.pi - d*U(.5, 1.25), U(.10, .155), U(.07, .10), oval, 0, hue(), U(-.15, .15)))
    L = [l for l in L if l[1] + np.cos(l[2])*l[3] > .005]; out.append((256, 512, [L[i] for i in R.permutation(len(L))], [(p, .004, wood)]))
    # a twig
    L, p = [], [(.04*np.sin(k*.5), .02 + .72*k/9) for k in range(10)]; stems = [(p, .009, wood)]
    for k in range(17): d = 1 if k % 2 else -1; j = min(int(k*9/17) + 1, 9); L.append((*p[j], d*(1.3 - .035*k) + U(-.12, .12), U(.27, .36)*(1 - .012*k), U(.13, .17), oval, 0, hue(), d*U(.02, .18)))
    L += [(*p[9], U(-.1, .1), .25, .14, oval, 0, hue(), 0)]; L = [l for l in L if abs(l[0] + np.sin(l[2])*l[3]) < .49]; out.append((256, 256, L, stems))
    # a tuft: small twigs from the middle
    L, stems = [], []
    for k in range(9):
        b = k*2*np.pi/9 + U(-.2, .2); end = np.array([np.sin(b), np.cos(b)])*U(.24, .32); c = np.array([0, .5]); stems.append(([c + end*q for q in np.linspace(0, 1, 5)], .006, wood))
        for q, d in ((.1, 1), (.35, 1), (.5, -1), (.7, 1), (.85, -1), (1, 0)): L.append((*(c + end*q), b + d*U(.6, 1.1), U(.17, .22), U(.085, .115), oval, 0, hue(), d*U(0, .15)))
    L = [L[i] for i in R.permutation(len(L))]; L = [l for l in L if abs(l[0] + np.sin(l[2])*l[3]) < .48 and .02 < l[1] + np.cos(l[2])*l[3] < .98]; out.append((256, 256, L, stems))
    # a fern: leaflets, each cut again
    L, p = [], [(.012*np.sin(k*.7), .01 + .96*k/11) for k in range(12)]
    for k in range(27):
        y = .10 + .86*(k/27)**.97; s = (y - .1)/.87; r = .235*(.35 + .65*np.sin(np.pi*min(.18 + .8*s, 1)))*(1 - s**5*.85); o = .012*np.sin((y - .01)/.96*11*.7)
        for d in (-1, 1):
            w0 = d*(1.28 - .5*s) + U(-.06, .06); h1 = hue()
            n = 7
            for j in range(n): # what it is cut in
                q = (j + .5)/n; x, yy = o + np.sin(w0)*r*q, y + np.cos(w0)*r*q
                for e in (-1, 1): L.append((x, yy, w0 + e*.95, .030*(1.15 - q*.9), .015*(1.1 - .5*q), long, .9 + .25*q, h1, 0))
            L.append((o, y, w0, r, .014, long, 1.0, h1, 0))
    out.append((256, 512, L, [(p, .007, (.62, .50, .28))]))
    # a palm: long narrow leaflets
    L, p = [], [(.0, .0 + .87*k/11) for k in range(12)]
    for k in range(44):
        y = .07 + .80*k/44; s = k/44; r = .25*(.45 + .55*np.sin(np.pi*min(.2 + .75*s, 1)))
        for d in (-1, 1): L.append((0, y + .008*(d > 0), d*(1.12 - .62*s) + U(-.09, .09), r*U(.88, 1.12), U(.013, .018), long, 0, hue()*(1, 1, 1) if U() > .1 else np.array([1.5, 1.05, .6]), d*U(.03, .16)))
    out.append((256, 512, L, [(p, .009, (.75, .66, .36))]))
    for w, h, L, stems in out:
        n = len(L); L = [l if l[6] else (*l[:6], .52 + .62*i/n + U(-.08, .08), *l[7:]) for i, l in enumerate(L)] # those in front get more light
        yield draw(w, h, L, stems)

def whole(tile, tints): # 8 across, 4 down
    rgb, a = tile; h, w = a.shape; im = np.zeros((h*4, w*8, 4), 'f4')
    for i in range(32):
        y, x = i//8*h, i%8*w; im[y:y+h, x:x+w, :3] = np.clip(rgb*np.array(tints[i % len(tints)]), 0, 1)*255; im[y:y+h, x:x+w, 3] = a*255
    return im.round().astype('u1')
if __name__ == '__main__':
    tints = {}
    for l in open(sys.argv[2]):
        f = l.split()
        if f and f[0] == 'tint': c = np.array(f[2:], float); tints.setdefault(int(f[1]), []).append(c*.8 + c @ [.3, .6, .1]*.2) # a little less green than they were worked out to be
    for k, t in enumerate(tiles()):
        if k in tints: dxt.dds('%s/Card%d.dds' % (sys.argv[1], k), whole(t, tints[k]), True); print('Card%d' % k, 'covers %.2f' % (t[1] > .5).mean(), len(tints[k]), 'colours')

#!/bin/zsh
# env.sh: what each lake mirrors: looks all around from its middle in the game, into art/Around*.png (the sky above as a disc, x and y as on the map)
cd ${0:A:h:h}; mkdir -p art; views=()
for at in 8240,-8000,-1260 -570,-15060,-6200 -3800,-8300,-6200; do for a in 0 1 2 3 4 5; do views+=$at,3600,$((a*10923)); done; for a in 0 1 2; do views+=$at,11200,$((a*21845)); done; done
export MODS=UnrealEnhanced.Enhanced,EnhancedTests.TestLab, URL="?All=1?Bare=1?Secs=0.3"
need=($@); [ ${#need} = 0 ] && need=({1..27}) # which to take again
for t in 1 2 3 4 5; do
	now=(${need[1,14]}); ask=(); for i in $now; do ask+=$views[i]; done; tools/ev.sh old/env0 $ask > env.txt; export NOMAKE=1; left=(); k=1
	for i in $now; do if grep -q "STALE $k\$" env.txt; then left+=$i; else mv old/env0-$k.png old/env-$i.png; fi; k=$((k+1)); done; need=($left ${need[15,-1]}); [ ${#need} = 0 ] && break; echo "still: $need" # with too much to draw, or the window covered, the game shows the picture before
done
exec venv/bin/python - <<'P'
import numpy as np
from PIL import Image
n = 1024; y, x = np.mgrid[0:n, 0:n]; u, v = (x+.5)/n*2 - 1, (y+.5)/n*2 - 1; r = np.minimum(np.hypot(u, v), .9999); D = np.stack([u, v, np.sqrt(1 - r*r)], -1)
D[..., :2] *= np.minimum(1, .9999/np.maximum(np.hypot(u, v), 1e-6))[..., None]
def look(k, fov=90):
    im = np.asarray(Image.open('old/env-%d.png' % (k+1)).convert('RGB'), float)/255; h, w = im.shape[:2]; i = k % 9; pitch, yaw = ((3600, i*10923) if i < 6 else (11200, (i-6)*21845)); p, a = pitch*np.pi/32768, yaw*np.pi/32768
    F = np.array([np.cos(p)*np.cos(a), np.cos(p)*np.sin(a), np.sin(p)]); R = np.array([-np.sin(a), np.cos(a), 0]); U = np.cross(F, R); U = U if U[2] > 0 else -U
    f = w/2/np.tan(np.radians(fov/2)); z = D @ F; X, Y = (D @ R)/np.maximum(z, 1e-3)*f + w/2, -(D @ U)/np.maximum(z, 1e-3)*f + h/2
    ok = (z > .05) & (X > 1) & (X < w-2) & (Y > 1) & (Y < h-2); edge = np.minimum(np.minimum(X, w-X)/w*2, np.minimum(Y, h-Y)/h*2)
    return im[np.clip(Y, 0, h-1).astype(int), np.clip(X, 0, w-1).astype(int)], np.where(ok, np.clip(edge, .002, 1)**2, 0)
def whole(which, fov):
    c, w = zip(*(look(which*9 + k, fov) for k in range(9))); c, w = np.array(c), np.array(w); s = w.sum(0); m = (c*w[..., None]).sum(0)/np.maximum(s, 1e-9)[..., None]; return m, (((c - m)**2).sum(-1)*w).sum()/w.sum(), (s > 0)[r < .99].mean()
best = min((whole(0, f)[1], f) for f in (70, 80, 85, 90, 95, 100, 106)); print('angle', best, [whole(0, f)[1].round(5) for f in (80, 90, 100)])
for which, name in enumerate((1320, 6270, 6271)):
    m, off, full = whole(which, best[1]); print(name, 'covered', full.round(3), 'off', off.round(4)); Image.fromarray((m*255).astype('uint8')).save('art/Around%d.png' % name)
P

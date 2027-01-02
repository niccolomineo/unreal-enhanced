"""film.py: the colour grade of each level, laid over the finished picture: how much of each colour stays (grey = all of it), a little less towards the corners, as through a lens"""
import numpy as np
from PIL import Image
y, x = np.mgrid[-1:1:256j, -1:1:256j]; r = np.hypot(x * .92, y * .8); lens = 1 - .24 * np.clip((r - .42) / .82, 0, 1) ** 2; rng = np.random.default_rng(7)
for name, tone in (('FilmNyLeve', (1.1, 1.05, 1.02)), ('FilmVortex', (1.04, 1.07, 1.05))): # dusk: the light a little warmer. The ship: colder
    a = 127.5 * np.array(tone) * lens[..., None]; Image.fromarray(np.clip(a + rng.uniform(0, 1, a.shape[:2])[..., None], 0, 255).astype('u1')).save('src/UnrealEnhanced/Textures/%s.png' % name)

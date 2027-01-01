# Crag: our own grit with its contrast set for the macro pass, which multiplies by (2 * grey - 0.1)
import sys, numpy as np
from PIL import Image
g = np.asarray(Image.open(sys.argv[1]).convert('L')).astype(float); print('grit mean %.0f dev %.0f' % (g.mean(), g.std()))
c = np.clip((g - g.mean()) / g.std(), -2.6, 2.6) * 0.115 + 0.55
Image.fromarray((np.clip(c, 0, 1) * 255).astype('uint8')).convert('RGB').save(sys.argv[2])

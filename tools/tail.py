"""tail.py <a.wav>...: how a recording of tools/hear.sh swells and fades: level in decibels every tenth of a second"""
import sys, warnings, numpy as np
warnings.simplefilter('ignore') # a recording that was cut off is fine
from scipy.io import wavfile
for f in sys.argv[1:]:
    r, a = wavfile.read(f); a = a.astype(float); a /= 32768 if abs(a).max() > 2 else 1; n = r // 10; a = a.reshape(len(a), -1); a = a[:len(a) // n * n].reshape(-1, n, a.shape[1]); print(f, r, 'Hz\n', ' '.join('%d' % x for x in 20 * np.log10(np.sqrt((a**2).mean((1, 2))) + 1e-6)))

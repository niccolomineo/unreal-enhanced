"""larger.py <weights> <in> <out>: a picture four times as large, by the network Real-ESRGAN (Wang and others 2021, BSD licence), only with numpy.
weights: https://github.com/xinntao/Real-ESRGAN/releases/download/v0.1.0/RealESRGAN_x4plus.pth"""
import io, pickle, sys, zipfile
import numpy as np

def weights(path): # numbers only: nothing else in the file may run
    z = zipfile.ZipFile(path); top = z.namelist()[0].split('/')[0]
    class Words(dict): pass
    class Un(pickle.Unpickler):
        def find_class(self, m, n):
            if n == '_rebuild_tensor_v2': return lambda s, o, shape, stride, *_: s[o:o + int(np.prod(shape))].reshape(shape)
            if n == 'OrderedDict': return Words
            if n.endswith('Storage'): return {'FloatStorage': '<f4', 'HalfStorage': '<f2'}[n]
            raise pickle.UnpicklingError(m + '.' + n)
        def persistent_load(self, i): return np.frombuffer(z.read('%s/data/%s' % (top, i[2])), i[1]).astype('f4')
    return next(iter(Un(io.BytesIO(z.read(top + '/data.pkl'))).load().values()))
def conv(w, name, x): # 3x3, edges repeated
    k, b = w[name + '.weight'], w[name + '.bias']; c, h, l = x.shape; p = np.pad(x, ((0, 0), (1, 1), (1, 1)), 'edge'); r = np.zeros((len(k), h * l), 'f4')
    for i in range(3):
        for j in range(3): r += k[:, :, i, j] @ p[:, i:i+h, j:j+l].reshape(c, -1)
    return r.reshape(-1, h, l) + b[:, None, None]
def soft(x): return np.where(x < 0, 0.2 * x, x)
def larger(w, a): # a: h, w, 3 of 0..1
    x = f = conv(w, 'conv_first', np.moveaxis(a.astype('f4'), -1, 0))
    for n in range(23):
        y = x
        for m in '123':
            g = [y]
            for k in '1234': g.append(soft(conv(w, 'body.%d.rdb%s.conv%s' % (n, m, k), np.concatenate(g))))
            y = y + 0.2 * conv(w, 'body.%d.rdb%s.conv5' % (n, m), np.concatenate(g))
        x = x + 0.2 * y
    x = f + conv(w, 'conv_body', x)
    for n in ('conv_up1', 'conv_up2'): x = soft(conv(w, n, x.repeat(2, 1).repeat(2, 2)))
    return np.clip(np.moveaxis(conv(w, 'conv_last', soft(conv(w, 'conv_hr', x))), 0, -1), 0, 1)
if __name__ == '__main__':
    from PIL import Image
    Image.fromarray((larger(weights(sys.argv[1]), np.asarray(Image.open(sys.argv[2]).convert('RGB')) / 255) * 255 + 0.5).astype('u1')).save(sys.argv[3])

"""Картинки из SourceAssets/gen: бесшовные поверхности (цвет, рельеф, arm, высота) в SourceAssets/tex и наклейки в SourceAssets/decals."""
import os, numpy as np
from PIL import Image, ImageFilter
D = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/SourceAssets/'; G = D + 'gen/'; os.makedirs(D + 'decals', exist_ok=True)
def load(n, s): return np.asarray(Image.open(G + n + '.png').convert('RGB').resize((s, s), Image.LANCZOS), float) / 255
def blur(a, r):
    s = a.shape[0]; f = np.fft.fftfreq(s); k = np.exp(-2 * (np.pi * r) ** 2 * (f[:, None] ** 2 + f[None] ** 2)); return np.real(np.fft.ifft2(np.fft.fft2(a, axes=(0, 1)) * (k[..., None] if a.ndim == 3 else k), axes=(0, 1)))
def seamless(a, w=.14):
    """Края закрываются серединой той же картинки, сдвинутой на половину; переход рваный, чтобы шва не было видно."""
    s = a.shape[0]
    for ax in (0, 1):
        b = np.roll(a, s // 2, ax); t = np.minimum(np.arange(s), s - 1 - np.arange(s)) / (s * w); t = t[:, None] if ax == 0 else t[None]
        l = a.mean(2); n = (blur(l, 6) - blur(l, 40)); m = np.clip((t - .5 + n * 3) * 2.2 + .5, 0, 1) * np.clip(t * 4, 0, 1); m = (m * m * (3 - 2 * m))[..., None]; a = a * m + b * (1 - m)
    return a
def even(a, k): m = a.mean((0, 1)); return np.clip(a - (blur(a, a.shape[0] / 7) - m) * k, 0, 1) # убрать крупные пятна, по ним виден повтор
def surface(n, size=2048, depth=2.2, rough=(.62, .95), flat=.6):
    a = np.clip(seamless(even(load(n, size), flat)), 0, 1); l = a @ [.3, .55, .15]; h = l - blur(l, 40); h = np.clip(.5 + h / (h.std() * 5), 0, 1); hs = blur(h, 1.1)
    gx, gy = np.roll(hs, -1, 1) - np.roll(hs, 1, 1), np.roll(hs, -1, 0) - np.roll(hs, 1, 0); nn = np.stack([-gx * depth, gy * depth, np.ones_like(hs)], 2); nn /= np.linalg.norm(nn, axis=2, keepdims=True)
    ao = np.clip(1 - np.clip(blur(h, 10) - h, 0, 1) * 1.2, .4, 1); r = rough[1] + (rough[0] - rough[1]) * np.clip((a.min(2) / (a.max(2) + .02) - .35) / .6, 0, 1); T = D + 'tex/hf_' + n
    im = lambda x: Image.fromarray((np.clip(x, 0, 1) * 255 + .5).astype('u1')); im(a).save(T + '_diff_2k.jpg', quality=93); im(nn * .5 + .5).save(T + '_nor_gl_2k.jpg', quality=95); im(np.stack([ao, r, 0 * r], 2)).save(T + '_arm_2k.jpg', quality=92); im(h).save(D + 'tex/h_hf_' + n + '.png')
    e = np.abs(a[0] - a[-1]).mean() / max(np.abs(a[size // 3] - a[size // 3 + 1]).mean(), 1e-4), np.abs(a[:, 0] - a[:, -1]).mean() / max(np.abs(a[:, size // 3] - a[:, size // 3 + 1]).mean(), 1e-4); lin = np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4)
    print(n, 'шов к обычному соседству %.2f %.2f' % e, 'линейная яркость %.3f' % (lin @ [.3, .5, .2]).mean(), 'цвет', lin.mean((0, 1)).round(3))
if __name__ == '__main__':
    surface('fabric', depth=3); surface('pipe', rough=(.5, .9)); surface('drum', rough=(.55, .94), depth=3); surface('card', rough=(.9, .97)); surface('concrete', rough=(.78, .96)); surface('carpaint', rough=(.5, .92)); surface('leather', rough=(.6, .9), depth=3)
    for n, w, dark in (('notice', 768, .72), ('graffiti', 1024, 1), ('posters', 1024, .62), ('leak', 1024, .8), ('blood', 1024, .42)):
        m = Image.open(G + n + '.png').convert('RGBA'); m = m.crop(m.getchannel('A').point(lambda v: 255 * (v > 12)).getbbox()); m = m.resize((w, round(w * m.height / m.width)), Image.LANCZOS); a = np.asarray(m, float); k = a[..., 3:] > 8; c = a[..., :3]
        for _ in range(12): b = np.asarray(Image.fromarray(np.where(k, c, 0).astype('u1')).filter(ImageFilter.BoxBlur(3)), float); q = np.asarray(Image.fromarray((k[..., 0] * 255).astype('u1')).filter(ImageFilter.BoxBlur(3)), float)[..., None] / 255; c = np.where(k, c, b / np.maximum(q, .004)); k = k | (q > .01) # цвет затекает под прозрачное, иначе по краю белая кайма
        c = np.clip(c * dark, 0, 255); s = 2048 if w > 1024 else 1024; Image.fromarray(np.concatenate([c, a[..., 3:]], 2).astype('u1')).resize((s, s), Image.LANCZOS).save(D + f'decals/{n}.png'); print(n, m.size, 'ширина к высоте %.3f' % (m.width / m.height))

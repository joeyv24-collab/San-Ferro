"""The save menu's pictures (assets/save.bin): a dark backdrop and a cover each for Neato and Nyx, made from the boot screen's city and name (assets/boot.bin).
usage: python3 tools/mksave.py [preview.png]"""
import struct, os, sys
import numpy as np
from PIL import Image, ImageFilter
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); d = open(R + '/assets/boot.bin', 'rb').read(); x0, y0, lx, ly = struct.unpack('<iiii', d[4:20]); p = 20; L = []
for k in range(3):
    w, h = struct.unpack('<HH', d[p:p + 4]); pal = np.frombuffer(d, 'u1', 1024, p + 4).reshape(256, 4); ix = np.frombuffer(d, 'u1', w * h, p + 1028); L.append(Image.fromarray(pal[ix].reshape(h, w, 4), 'RGBA')); p += 1028 + w * h
city, _, name = L
def grow(m, r): return m.filter(ImageFilter.MaxFilter(2 * r + 1))
def stand(im, who, x, y, s):   # one girl, inked, with a sunset edge
    g = Image.open(f'{R}/tools/art/boot/{who}.png'); g = g.resize((int(g.width * s), int(g.height * s)), Image.LANCZOS); lay = Image.new('RGBA', im.size, (0, 0, 0, 0)); lay.paste(g, (int(x - g.width / 2), int(y)), g); al = lay.getchannel('A')
    for r, c in ((9, (255, 98, 36, 255)), (5, (15, 10, 25, 255))): im.paste(Image.new('RGBA', im.size, c), (0, 0), grow(al, r).filter(ImageFilter.GaussianBlur(1)))
    im.alpha_composite(lay)
full = city.crop((330, 0, 960, 357)).resize((960, 544), Image.LANCZOS); stand(full, 'nyx', 500, 150, 1.9); stand(full, 'neato', 780, 20, 2.3)
# backdrop: the two of them, up close, with the lights off
b = full.resize((480, 272), Image.LANCZOS).convert('RGB'); a = np.array(b, float).mean(2); a = np.clip((a - 20) / 215, 0, 1) ** 0.9; xx = np.linspace(0, 1, 480)[None, :]; yy = np.linspace(0, 1, 272)[:, None]
v = (0.55 + 0.45 * xx) * (1 - 0.35 * np.abs(yy - 0.45) * 2); o = a * 108 * v; bg = Image.fromarray(np.clip(np.stack([o * 0.94 + 7, o * 0.96 + 7, o * 1.12 + 11], 2), 0, 255).astype('u1'))
def cover(who, cx, ox=0, oy=0):
    K = 2; W, H = 288 * K, 160 * K; im = city.convert('RGB').crop((cx, 90, cx + 540, 390)).resize((W, H), Image.LANCZOS).convert('RGBA'); stand(im, who, W - 150 + ox, 14 + oy, 1.62)
    n = name.crop((0, 0, 470, 276)).resize((300, 176), Image.LANCZOS); im.alpha_composite(n, (10, 128)); return im.convert('RGB').resize((288, 160), Image.LANCZOS)
C = [cover('neato', 60), cover('nyx', 300, -56)]
def pack(im): q = im.quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG); p = (q.getpalette() + [0] * 768)[:768]; return struct.pack('<HH', *im.size) + b''.join(bytes(p[i * 3:i * 3 + 3]) + b'\xff' for i in range(256)) + q.tobytes()
open(R + '/assets/save.bin', 'wb').write(b'SFV1' + b''.join(pack(i) for i in [bg] + C)); print(os.path.getsize(R + '/assets/save.bin'))
if len(sys.argv) > 1: s = Image.new('RGB', (960, 640)); s.paste(bg.resize((960, 544)).crop((0, 0, 960, 460)), (0, 0)); [s.paste(c, (10 + i * 310, 470)) for i, c in enumerate(C)]; s.save(sys.argv[1])

# Val's three pictures for the save menu (assets/slot/6..8.png and the end of assets/save.bin): the same bay behind her as behind the other two (tools/mksave.py), and her own portrait.
# The console only takes 160 x 90 with no more than 256 colours. Run from the top folder, then tools/squeeze.py
from PIL import Image, ImageFilter
import numpy as np, struct
src = open('tools/mksave.py').read(); ns = {'__file__': 'tools/mksave.py'}; exec(src[:src.index('def photo(')], ns); sky, grow, PW = ns['sky'], ns['grow'], ns['PW']
v = Image.open('tools/art/val.png').convert('RGBA').crop((31, 5, 127, 128)); pics = []
for k, tint in enumerate([(1, 1, 1), (1.03, 0.92, 0.90), (.70, .72, 1.0)]):
    im = sky(k).crop((0, 96, PW * 3, 96 + PW * 3 * 9 // 16)).resize((480, 270), Image.LANCZOS).convert('RGBA'); g = v.resize((v.width * 4, v.height * 4), Image.NEAREST); lay = Image.new('RGBA', im.size, (0, 0, 0, 0)); lay.paste(g, (102, 16), g); al = lay.getchannel('A')
    im.paste(Image.new('RGBA', im.size, (15, 10, 25, 255)), (0, 0), grow(al, 6).filter(ImageFilter.GaussianBlur(1))); lay = Image.merge('RGBA', [c.point(lambda q, t=t: min(255, int(q * t))) for c, t in zip(lay.split()[:3], tint)] + [al])
    im.alpha_composite(lay); q = im.convert('RGB').resize((160, 90), Image.LANCZOS).quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG); q.save(f'assets/slot/{6 + k}.png', optimize=True); pics.append(q)
one = 4 + 1024 + 160 * 90; d = open('assets/save.bin', 'rb').read()[:4 + 6 * one]; assert d[:4] == b'SFV3' and len(d) == 4 + 6 * one
def pack(q): p = (q.getpalette() + [0] * 768)[:768]; return struct.pack('<HH', *q.size) + b''.join(bytes(p[i * 3:i * 3 + 3]) + b'\xff' for i in range(256)) + q.tobytes()
open('assets/save.bin', 'wb').write(d + b''.join(pack(q) for q in pics))

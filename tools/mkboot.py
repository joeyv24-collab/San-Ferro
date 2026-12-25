"""The boot screen: what the Vita shows while the game starts (sce_sys/pic0.png), the same picture in layers for the loading and title screens
(assets/boot.bin), and the bubble's backdrop (sce_sys/livearea). The girls are the game's own models, posed and shot by the desktop build.
usage: python3 tools/mkboot.py <condensed bold font.ttf> [preview.png]"""
import sys, os, struct, math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
F = sys.argv[1]; H0 = os.path.dirname(os.path.abspath(__file__)); W, H, K = 960, 544, 2; INK = (15, 10, 25)
def lerp(a, b, t): return tuple(int(x + (y - x) * t) for x, y in zip(a, b))
def ramp(stops, h):
    o = np.zeros((h, 3)); ys = [s[0] * h for s in stops]
    for c in range(3): o[:, c] = np.interp(np.arange(h), ys, [s[1][c] for s in stops])
    return o
# ---------------------------------------------------------------- the city, a sunset and the fog coming in
def city():
    w, h = W * K, H * K; hz = int(h * 0.70); rnd = random.Random(7)
    sky = ramp([(0, (34, 16, 62)), (.22, (92, 28, 92)), (.42, (206, 58, 84)), (.58, (255, 118, 56)), (.70, (255, 196, 96)), (1, (255, 214, 130))], h); im = Image.fromarray(np.repeat(sky[:, None], w, 1).astype('u1')); d = ImageDraw.Draw(im)
    for _ in range(90): x, y = rnd.randrange(w), rnd.randrange(int(h * .26)); r = rnd.choice((1, 1, 2)); d.ellipse([x - r, y - r, x + r, y + r], fill=(255, 226, 214))
    sx, sy, sr = int(w * .665), int(h * .50), int(h * .36)
    glow = Image.new('L', (w // 8, h // 8), 0); ImageDraw.Draw(glow).ellipse([(sx - sr * 1.35) / 8, (sy - sr * 1.35) / 8, (sx + sr * 1.35) / 8, (sy + sr * 1.35) / 8], fill=150); glow = glow.filter(ImageFilter.GaussianBlur(16)).resize((w, h), Image.BICUBIC); im.paste(Image.new('RGB', (w, h), (255, 190, 110)), (0, 0), glow)
    sun = Image.fromarray(np.repeat(ramp([(0, (255, 244, 176)), (.55, (255, 206, 88)), (1, (255, 128, 58))], 2 * sr)[:, None], 2 * sr, 1).astype('u1')); m = Image.new('L', sun.size, 0); ImageDraw.Draw(m).ellipse([0, 0, 2 * sr - 1, 2 * sr - 1], fill=255); im.paste(sun, (sx - sr, sy - sr), m); d = ImageDraw.Draw(im)
    # printed dots, fading down from the top: this is a comic, not a holiday brochure
    dots = Image.new('L', (w, h), 0); dd = ImageDraw.Draw(dots); st = 18
    for j in range(0, int(h * .5) // st):
        for i in range(w // st + 1):
            r = 6.2 * (1 - j * st / (h * .5)); x, y = i * st + (j & 1) * st // 2, j * st; dd.ellipse([x - r, y - r, x + r, y + r], fill=70)
    im.paste(Image.new('RGB', (w, h), (22, 8, 48)), (0, 0), dots); d = ImageDraw.Draw(im)
    # hills across the water
    pts = [(0, hz)] + [(x, hz - 60 - 46 * math.sin(x / 210) - 26 * math.sin(x / 83 + 2)) for x in range(0, w + 40, 24)] + [(w, hz)]; d.polygon(pts, fill=(178, 60, 92))
    # the bridge
    c, c2 = (150, 30, 48), (112, 20, 46); dk = hz - 34; tw = (150, 610)
    def cable(x0, y0, x1, y1, sag):
        P = [(x0 + (x1 - x0) * t / 40, y0 + (y1 - y0) * t / 40 + sag * 4 * (t / 40) * (1 - t / 40)) for t in range(41)]; d.line(P, fill=c, width=7, joint='curve')
        for t in range(1, 40, 1): d.line([P[t], (P[t][0], dk)], fill=c, width=2)
    top = hz - 330; cable(-260, dk - 40, tw[0], top, 60); cable(tw[0], top, tw[1], top, 262); cable(tw[1], top, 900, dk, 40)
    for x in tw:
        for s in (-1, 1): d.polygon([(x + s * 21 - 9, hz + 30), (x + s * 21 + 9, hz + 30), (x + s * 17 + 7, top - 10), (x + s * 17 - 7, top - 10)], fill=c2 if s > 0 else c)
        for y in (top + 4, top + 74, top + 150, top + 232): d.rectangle([x - 26, y, x + 26, y + 15], fill=c)
    d.rectangle([-10, dk, 930, dk + 13], fill=c); d.rectangle([-10, dk + 13, 930, dk + 19], fill=c2)
    # downtown, two rows deep. Windows on: somebody's always awake
    def row(base, col, lo, hi, step, seed, glow):
        r = random.Random(seed); x = int(w * .30)
        while x < w + 40:
            bw = r.randrange(step, step * 2); bh = r.randrange(lo, hi) * (1.0 if x > w * .42 else .62); y = base - int(bh); d.rectangle([x, y, x + bw - 5, h], fill=col)
            if r.random() < .3: d.rectangle([x + bw // 2 - 3, y - 34, x + bw // 2 + 1, y], fill=col)
            for wy in range(y + 14, base + 60, 19):
                for wx in range(x + 9, x + bw - 16, 16):
                    if r.random() < glow: d.rectangle([wx, wy, wx + 7, wy + 9], fill=r.choice(((255, 206, 110), (255, 170, 80), (255, 236, 176))))
            x += bw
    row(hz + 10, (116, 34, 88), 110, 300, 62, 3, .22); px = int(w * .485); d.polygon([(px, hz - 440), (px + 52, hz + 40), (px - 52, hz + 40)], fill=(92, 26, 80)); d.polygon([(px, hz - 440), (px + 52, hz + 40), (px + 6, hz + 40)], fill=(74, 20, 70))   # the pointy one
    for y in range(hz - 330, hz, 22):
        q = (y - (hz - 440)) / 480 * 46
        for x in range(int(px - q) + 6, int(px + q) - 6, 15):
            if rnd.random() < .4: d.rectangle([x, y, x + 6, y + 8], fill=(255, 206, 110))
    tx = int(w * .345); d.rectangle([tx - 17, hz - 236, tx + 17, hz + 40], fill=(92, 26, 80)); d.rectangle([tx - 22, hz - 250, tx + 22, hz - 226], fill=(92, 26, 80)); [d.rectangle([tx - 14 + i * 10, hz - 222, tx - 9 + i * 10, hz - 190], fill=(255, 190, 96)) for i in range(3)]   # and the one on the hill
    row(hz + 70, (66, 20, 66), 70, 210, 84, 11, .30)
    # rooftops up front, and a street running down to all of it
    r = random.Random(5); x = -20; n = 0
    while x < w * .52:
        bw = r.randrange(118, 158); y = int(h * .80) + r.randrange(-22, 22); d.rectangle([x, y, x + bw - 6, h], fill=(42, 16, 52)); d.polygon([(x - 8, y + 2), (x + bw // 2 - 3, y - 74), (x + bw + 2, y + 2)], fill=(42, 16, 52)); d.polygon([(x + 12, y), (x + bw // 2 - 3, y - 54), (x + bw - 18, y)], fill=(60, 24, 66))
        d.ellipse([x + bw // 2 - 14, y - 36, x + bw // 2 + 8, y - 14], fill=(255, 196, 96)); [d.rounded_rectangle([x + 18 + i * (bw - 60), y + 26, x + 42 + i * (bw - 60), y + 74], 9, fill=(255, 176, 84) if r.random() < .7 else (90, 40, 80)) for i in (0, 1)]; x += bw; n += 1
    d.rectangle([0, int(h * .87), int(w * .56), h], fill=(42, 16, 52))
    # fog: it's August
    fog = Image.new('L', (w // 4, h // 4), 0); fd = ImageDraw.Draw(fog); r = random.Random(21)
    for band, yy, a in ((0, .655, 120), (1, .73, 150), (2, .93, 150)):
        for i in range(26): x = r.randrange(-60, w // 4 + 60); ry = r.randrange(5, 13) * (1.5 if band == 2 else 1); rx = r.randrange(40, 110); y = h // 4 * yy + r.randrange(-6, 7); fd.ellipse([x - rx, y - ry, x + rx, y + ry], fill=a)
    fog = fog.filter(ImageFilter.GaussianBlur(5)).resize((w, h), Image.BICUBIC); im.paste(Image.new('RGB', (w, h), (255, 206, 170)), (0, 0), fog.point(lambda v: int(v * .62)))
    v = np.linspace(0, 1, h)[:, None]; a = np.array(im, float); a *= (1 - .55 * np.clip((v - .80) / .2, 0, 1) ** 1.4)[..., None]; return Image.fromarray(a.astype('u1')).resize((W, H), Image.LANCZOS)
# ---------------------------------------------------------------- the girls
def grow(mask, r): return mask.filter(ImageFilter.MaxFilter(r * 2 + 1))
def girls():
    K2 = 2; layer = Image.new('RGBA', (W * K2, H * K2), (0, 0, 0, 0))
    for name, cx, foot, sc in (('nyx', 592, 790, 1.42), ('neato', 792, 856, 1.56)):   # back to front. The third sister's a stand-in, so she's not in the art
        g = Image.open(f'{H0}/art/boot/{name}.png'); g = g.resize((int(g.width * sc * K2), int(g.height * sc * K2)), Image.LANCZOS); pad = 40; c = Image.new('RGBA', (g.width + 2 * pad, g.height + 2 * pad), (0, 0, 0, 0)); c.alpha_composite(g, (pad, pad)); a = c.split()[3]
        m = a.point(lambda v: 255 if v > 100 else 0); ink = grow(m, 7).filter(ImageFilter.GaussianBlur(1.2)); rim = grow(m, 11).filter(ImageFilter.GaussianBlur(1.0)); x, y = int(cx * K2 - c.width / 2), int(foot * K2 - c.height)
        px = np.array(c.convert('RGB'), float); hh = np.linspace(0, 1, c.height)[:, None, None]; px = px * (1.04 - .10 * hh) + np.array([30, 9, 0]) * (1 - hh) * (px.mean(2, keepdims=True) / 255)   # evening light on them
        lit = ImageChops.subtract(m, ImageChops.offset(m, -9, 5)).filter(ImageFilter.GaussianBlur(1.5)); e = np.array(lit, float)[..., None] / 255 * .5; px = px * (1 - e) + np.array([255, 190, 96]) * e   # and the sun along one edge
        sh = Image.new('RGBA', c.size, (255, 98, 36, 255)); sh.putalpha(rim); o = Image.new('RGBA', layer.size, (0, 0, 0, 0)); o.paste(sh, (x + 12, y + 6), rim); layer.alpha_composite(o)
        k = Image.new('RGBA', c.size, INK + (255,)); o = Image.new('RGBA', layer.size, (0, 0, 0, 0)); o.paste(k, (x, y), ink); layer.alpha_composite(o)
        b = Image.fromarray(np.clip(px, 0, 255).astype('u1')).convert('RGBA'); b.putalpha(a); o = Image.new('RGBA', layer.size, (0, 0, 0, 0)); o.paste(b, (x, y), a); layer.alpha_composite(o)
    return layer.resize((W, H), Image.LANCZOS)
# ---------------------------------------------------------------- the name
def logo():
    S = 3; w, h = 470, 330; im = Image.new('RGBA', (w * S, h * S), (0, 0, 0, 0))
    def word(t, x, y, size, col, col2, ext):
        global F; f = ImageFont.truetype(F, size * S); m = Image.new('L', im.size, 0); ImageDraw.Draw(m).text((x * S, y * S), t, font=f, fill=255, anchor='ls'); sk = .20; m = m.transform(m.size, Image.AFFINE, (1, sk, -sk * y * S, 0, 1, 0), resample=Image.BICUBIC)
        solid = m.point(lambda v: 255 if v > 120 else 0); big = grow(solid.resize((im.width // 2, im.height // 2)), 7).resize(im.size, Image.BICUBIC); wide = grow(solid.resize((im.width // 2, im.height // 2)), 11).resize(im.size, Image.BICUBIC)
        for i in range(ext * S, 0, -1): o = Image.new('RGBA', im.size, INK + (255,)); im.paste(o, (0, 0), ImageChops.offset(wide if i < 4 else big, i, i))
        im.paste(Image.new('RGBA', im.size, INK + (255,)), (0, 0), wide); im.paste(Image.new('RGBA', im.size, (255, 98, 36, 255)), (0, 0), ImageChops.offset(grow(solid.resize((im.width // 2, im.height // 2)), 2).resize(im.size, Image.BICUBIC), 4 * S // 2, 4 * S // 2))
        g = Image.fromarray(np.repeat(ramp([(max(0, (y - size * .72) / h), col), (min(1, y / h), col2)], im.height)[:, None], im.width, 1).astype('u1')).convert('RGBA'); im.paste(g, (0, 0), m)
    word('SAN', 36, 128, 150, (255, 255, 255), (255, 236, 206), 6); word('FERRO', 18, 262, 176, (255, 244, 190), (255, 196, 64), 7)
    d = ImageDraw.Draw(im); f = ImageFont.truetype(F, 27 * S); t = 'STREETS OF THE CITY BY THE BAY'; tw = d.textlength(t, font=f); x0, y0 = 22 * S, 284 * S; d.polygon([(x0 + 12 * S, y0 - 3 * S), (x0 + tw + 34 * S, y0 - 3 * S), (x0 + tw + 25 * S, y0 + 34 * S), (x0 + 3 * S, y0 + 34 * S)], fill=INK); d.text((x0 + 18 * S, y0 + 27 * S), t, font=f, fill=(255, 214, 84), anchor='ls')
    im = im.resize((w, h), Image.LANCZOS); return im
def pal8(im, path): im.convert('RGB').quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG).save(path)
bg, gi, lo = city(), girls(), logo(); LX, LY = 22, 150; full = bg.convert('RGBA'); full.alpha_composite(gi); full.alpha_composite(lo, (LX, LY))
root = os.path.dirname(H0); pal8(full, root + '/sce_sys/pic0.png')
def pack(im):   # width, height, 256 colours with their own see-through, then a byte a pixel
    q = im.convert('RGBA').quantize(256, method=Image.FASTOCTREE, dither=Image.FLOYDSTEINBERG) if im.mode == 'RGBA' else im.quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG); p = q.getpalette('RGBA' if im.mode == 'RGBA' else 'RGB'); n = 4 if im.mode == 'RGBA' else 3; P = bytearray()
    for i in range(256): c = p[i * n:i * n + n] or [0] * n; P += bytes(c[:3]) + bytes([c[3] if n == 4 else 255])
    return struct.pack('<HH', *im.size) + bytes(P) + q.tobytes()
box = gi.getbbox(); x0 = box[0] & ~7; gw = (W - x0 + 7) & ~7; lo8 = Image.new('RGBA', (472, 336), (0, 0, 0, 0)); lo8.paste(lo, (0, 0))
open(root + '/assets/boot.bin', 'wb').write(b'SFB1' + struct.pack('<iiii', x0, 0, LX, LY) + pack(bg) + pack(gi.crop((x0, 0, x0 + gw, H))) + pack(lo8)); print('girls from', x0, 'size', os.path.getsize(root + '/assets/boot.bin'))
la = Image.new('RGB', (840, 500)); s = full.convert('RGB').resize((int(960 * 500 / 544), 500), Image.LANCZOS); la.paste(s.crop((21, 0, 861, 500)), (0, 0)); pal8(la, root + '/sce_sys/livearea/contents/bg.png')
st = bg.convert('RGBA').crop((300, 60, 960, 432)); st = st.resize((280, 158), Image.LANCZOS); l2 = lo.crop((0, 0, 470, 280)).resize((228, 136), Image.LANCZOS); st.alpha_composite(l2, (24, 10)); pal8(st, root + '/sce_sys/livearea/contents/startup.png')
if len(sys.argv) > 2: p = Image.new('RGB', (1500, 720), (60, 60, 60)); p.paste(full.convert('RGB'), (0, 0)); p.paste(la.resize((520, 310)), (970, 0)); p.paste(st.convert('RGB'), (970, 330)); p.save(sys.argv[2])

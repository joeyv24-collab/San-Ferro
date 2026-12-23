# Drawing kit for tools/mksigns.py: a cell is painted at 4x in atlas pixels, then aged and shrunk.
import math, random, glob
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
S = 4
GF = '/usr/share/fonts/truetype/google-fonts/'
def _f(p):
    m = glob.glob('/usr/share/**/' + glob.escape(p), recursive=True); return m[0]
FONTS = {'anton': _f('Anton-Regular.ttf'), 'arch': _f('ArchivoBlack-Regular.ttf'), 'pop': _f('Poppins-Bold.ttf'), 'popi': _f('Poppins-BoldItalic.ttf'),
         'inter': _f('InterDisplay-Black.otf'), 'interi': _f('InterDisplay-BlackItalic.otf'), 'comic': _f('ComicRelief-Bold.ttf'), 'fira': _f('FiraSans-Black.ttf'),
         'firai': _f('FiraSans-BlackItalic.ttf'), 'serif': _f('CrimsonText-Bold.ttf'), 'cardo': _f('Cardo-Bold.ttf'), 'mono': _f('DejaVuSansMono-Bold.ttf'),
         'cond': _f('DejaVuSansCondensed-Bold.ttf'), 'sbold': _f('DejaVuSerifCondensed-Bold.ttf'), 'sboldi': _f('DejaVuSerifCondensed-BoldItalic.ttf'), 'med': _f('Poppins-Medium.ttf')}
for k, p in (('chorus', 'texgyrechorus-mediumitalic.otf'), ('advent', 'texgyreadventor-bold.otf'), ('bonum', 'texgyrebonum-bolditalic.otf'), ('schola', 'texgyreschola-bold.otf')):
    try: FONTS[k] = _f(p)
    except IndexError: FONTS[k] = FONTS['serif']
INK = (22, 12, 30); WHITE = (250, 247, 236); CREAM = (247, 232, 200)
def rgb(h): return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
def mix(a, b, t): return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))
_fc = {}
def font(name, px):
    k = (name, px)
    if k not in _fc: _fc[k] = ImageFont.truetype(FONTS[name], px)
    return _fc[k]
class Cell:
    def __init__(s, w, h, bg=(255, 255, 255), name='', ink=1.6):
        s.w, s.h, s.name, s.bg, s.edge = w, h, name, bg, ink
        s.im = Image.new('RGB', (w * S, h * S), bg); s.d = ImageDraw.Draw(s.im)
        s.lit = 1.0
    # ---- shapes (all in atlas pixels)
    def P(s, pts): return [(x * S, y * S) for x, y in pts]
    def line(s, pts, col=INK, w=1.5):
        p = s.P(pts); s.d.line(p, fill=col, width=max(1, int(w * S)), joint='curve'); r = w * S / 2
        for x, y in (p[0], p[-1]): s.d.ellipse((x - r, y - r, x + r, y + r), fill=col)
    def poly(s, pts, fill, ink=1.3, inkc=INK):
        s.d.polygon(s.P(pts), fill=fill)
        if ink: s.line(list(pts) + [pts[0]], inkc, ink)
    def ell(s, cx, cy, rx, ry=None, fill=WHITE, ink=1.3, inkc=INK):
        ry = rx if ry is None else ry
        if ink: s.d.ellipse(((cx - rx - ink / 2) * S, (cy - ry - ink / 2) * S, (cx + rx + ink / 2) * S, (cy + ry + ink / 2) * S), fill=inkc); rx -= ink / 2; ry -= ink / 2
        s.d.ellipse(((cx - rx) * S, (cy - ry) * S, (cx + rx) * S, (cy + ry) * S), fill=fill)
    def rr(s, x0, y0, x1, y1, r, fill, ink=1.3, inkc=INK):
        if ink: s.d.rounded_rectangle((x0 * S, y0 * S, x1 * S, y1 * S), r * S, fill=inkc); x0 += ink; y0 += ink; x1 -= ink; y1 -= ink; r = max(0, r - ink)
        s.d.rounded_rectangle((x0 * S, y0 * S, x1 * S, y1 * S), r * S, fill=fill)
    def rect(s, x0, y0, x1, y1, fill): s.d.rectangle((x0 * S, y0 * S, x1 * S - 1, y1 * S - 1), fill=fill)
    def arc(s, cx, cy, r, a0, a1, col=INK, w=1.5, ry=None):
        ry = r if ry is None else ry
        s.line([(cx + math.cos(math.radians(a0 + (a1 - a0) * i / 24)) * r, cy + math.sin(math.radians(a0 + (a1 - a0) * i / 24)) * ry) for i in range(25)], col, w)
    def blob(s, cx, cy, r, n, amp, fill, ink=1.3, ph=0, sq=1.0):
        s.poly([(cx + math.cos(a) * r * (1 + amp * math.sin(n * a + ph)), cy + math.sin(a) * r * sq * (1 + amp * math.sin(n * a + ph))) for a in [i * math.pi / 60 for i in range(120)]], fill, ink)
    def star(s, cx, cy, r0, r1, n, fill, ink=1.3, ph=-90):
        s.poly([(cx + math.cos(math.radians(ph + i * 180 / n)) * (r0 if i % 2 == 0 else r1), cy + math.sin(math.radians(ph + i * 180 / n)) * (r0 if i % 2 == 0 else r1)) for i in range(2 * n)], fill, ink)
    def cloud(s, cx, cy, w, h, fill, ink=1.3):
        lob = [(-0.32, 0.12, 0.26), (0.0, -0.12, 0.36), (0.3, 0.06, 0.28), (-0.12, 0.2, 0.26), (0.14, 0.2, 0.26)]
        if ink:
            for x, y, r in lob: s.d.ellipse(((cx + x * w - r * h - ink) * S, (cy + y * h - r * h - ink) * S, (cx + x * w + r * h + ink) * S, (cy + y * h + r * h + ink) * S), fill=INK)
        for x, y, r in lob: s.d.ellipse(((cx + x * w - r * h) * S, (cy + y * h - r * h) * S, (cx + x * w + r * h) * S, (cy + y * h + r * h) * S), fill=fill)
        s.d.rectangle(((cx - 0.3 * w) * S, (cy + 0.1 * h) * S, (cx + 0.3 * w) * S, (cy + 0.3 * h) * S), fill=fill)
    def rays(s, cx, cy, col, n=16, ph=0):
        R = 3 * max(s.w, s.h)
        for i in range(n):
            a, b = math.radians(ph + i * 360 / n), math.radians(ph + (i + 0.5) * 360 / n)
            s.d.polygon(s.P([(cx, cy), (cx + math.cos(a) * R, cy + math.sin(a) * R), (cx + math.cos(b) * R, cy + math.sin(b) * R)]), fill=col)
    def dots(s, col, step=5, r0=2.2, side='r', x0=0, x1=None):   # halftone fading in from one side
        x1 = s.w if x1 is None else x1; j = 0; y = 0.0
        while y < s.h + step:
            x = x0 + (step / 2 if j & 1 else 0)
            while x < x1:
                t = (x - x0) / (x1 - x0) if side in 'rl' else y / s.h
                if side in 'lt': t = 1 - t
                r = r0 * max(0, t) ** 0.8
                if r > 0.35: s.d.ellipse(((x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S), fill=col)
                x += step
            y += step * 0.8; j += 1
    def grad(s, a, b, y0=0, y1=None, x0=0, x1=None):
        y1 = s.h if y1 is None else y1; x1 = s.w if x1 is None else x1
        for y in range(int(y0 * S), int(y1 * S)): s.d.line((x0 * S, y, x1 * S - 1, y), fill=mix(a, b, (y - y0 * S) / max(1, (y1 - y0) * S)))
    def stripes(s, col, step=10, w=5, slant=0.6, y0=0, y1=None, x0=0, x1=None):
        y1 = s.h if y1 is None else y1; x1 = s.w if x1 is None else x1; h = y1 - y0
        lay = Image.new('L', s.im.size, 0); d = ImageDraw.Draw(lay); x = x0 - h * abs(slant) - step
        while x < x1 + h: d.polygon(s.P([(x, y1), (x + w, y1), (x + w + h * slant, y0), (x + h * slant, y0)]), fill=255); x += step
        m = Image.new('L', s.im.size, 0); m.paste(lay.crop((int(x0 * S), int(y0 * S), int(x1 * S), int(y1 * S))), (int(x0 * S), int(y0 * S))); s.im.paste(col, (0, 0), m)
    # ---- lettering. h = cap height in atlas px; fill may be a (top, bottom) pair; returns the width used
    def text(s, x, y, t, f, h, fill=WHITE, ink=0, inkc=INK, sh=None, shc=INK, anchor='m', maxw=None, sx=1.0, shear=0, arc=0, track=0, bulge=0, rot=0):
        px = 200; ft = font(f, px); bb = ft.getbbox('H'); cap = bb[3] - bb[1]
        ft = font(f, int(px * h * S / cap)); b0 = ft.getbbox('H'); capt, capb = b0[1], b0[3]
        pad = int((ink + 3) * S + h * S * 0.7)
        w = sum(ft.getlength(c) for c in t) + track * S * (len(t) - 1) if track else ft.getlength(t)
        W, H = int(w + 2 * pad), int(capb + 2 * pad + h * S * 0.5)
        def mk(sw):
            m = Image.new('L', (W, H), 0); d = ImageDraw.Draw(m)
            if track:
                q = pad
                for c in t: d.text((q, pad), c, font=ft, fill=255, stroke_width=sw); q += ft.getlength(c) + track * S
            else: d.text((pad, pad), t, font=ft, fill=255, stroke_width=sw)
            return m
        a = mk(0); b = mk(int(ink * S)) if ink else None
        k = sx
        if maxw and w * k > maxw * S: k = maxw * S / w
        def warp(m):
            if k != 1: m = m.resize((max(1, int(W * k)), H), Image.LANCZOS)
            if arc or bulge:
                n = np.asarray(m).astype(np.float32); hh, ww = n.shape; out = np.zeros_like(n); mid = pad + (capt + capb) / 2
                ys = np.arange(hh)
                for cx in range(ww):
                    u = (cx - ww / 2) / (ww / 2); off = arc * S * (u * u); z = 1 + bulge * (1 - u * u)
                    out[:, cx] = np.interp((ys - off - mid) / z + mid, ys, n[:, cx], left=0, right=0)
                m = Image.fromarray(out.astype(np.uint8))
            if shear: m = m.transform((m.width + int(abs(shear) * H), H), Image.AFFINE, (1, shear, -shear * (pad + capb) if shear > 0 else 0, 0, 1, 0), Image.BICUBIC)
            return m
        a = warp(a); b = warp(b) if b else None
        tw = w * k; ox = pad * k
        X = x * S - ox - (tw / 2 if anchor == 'm' else tw if anchor == 'r' else 0); Y = y * S - pad - (capt + capb) / 2
        if rot:
            cxm = ox + tw / 2; cym = pad + (capt + capb) / 2
            a = a.rotate(rot, Image.BICUBIC, center=(cxm, cym)); b = b.rotate(rot, Image.BICUBIC, center=(cxm, cym)) if b else None
        X, Y = int(X), int(Y); outer = b or a
        if sh:
            n = max(1, int(max(abs(sh[0]), abs(sh[1])) * S))
            for i in range(n, 0, -1): s.im.paste(shc, (X + int(sh[0] * S * i / n), Y + int(sh[1] * S * i / n)), outer)
        if b: s.im.paste(inkc, (X, Y), b)
        if isinstance(fill[0], tuple):
            g = Image.new('RGB', a.size, fill[1]); gd = ImageDraw.Draw(g); y0, y1 = pad + capt, pad + capb
            for yy in range(0, a.height): gd.line((0, yy, a.width, yy), fill=mix(fill[0], fill[1], min(1, max(0, (yy - y0) / (y1 - y0)))))
            s.im.paste(g, (X, Y), a)
        else: s.im.paste(fill, (X, Y), a)
        return tw / S
    def shine(s, col=(255, 255, 255), a=0.14, x=0.3, w=0.12):   # a slanted gloss across the board
        lay = Image.new('L', s.im.size, 0); d = ImageDraw.Draw(lay); W, H = s.im.size
        d.polygon([(W * x, 0), (W * (x + w), 0), (W * (x + w) - H * 0.5, H), (W * x - H * 0.5, H)], fill=int(255 * a)); d.polygon([(W * (x + w * 1.3), 0), (W * (x + w * 1.6), 0), (W * (x + w * 1.6) - H * 0.5, H), (W * (x + w * 1.3) - H * 0.5, H)], fill=int(255 * a))
        s.im.paste(col, (0, 0), lay)
    # ---- weather it, frame it, shrink it
    def done(s, wear=1.0, frame=None):
        W, H = s.im.size; rs = np.random.RandomState(abs(hash(s.name)) % 100000 if False else sum(ord(c) * (i + 7) for i, c in enumerate(s.name)) % 100000)
        a = np.asarray(s.im).astype(np.float32)
        def noise(w, h, amp): return np.asarray(Image.fromarray((rs.rand(max(2, h), max(2, w)) * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC)).astype(np.float32) / 255 * amp
        blot = noise(W // 90, H // 90, 1); fine = noise(W // 6, H // 6, 1); streak = noise(W // 14, 3, 1)
        yy = np.linspace(0, 1, H)[:, None]; xx = np.linspace(0, 1, W)[None, :]
        k = 1 - wear * (0.10 * np.clip(blot - 0.55, 0, 1) / 0.45 + 0.16 * np.clip(streak - 0.62, 0, 1) / 0.38 * (1 - yy) + 0.05 * fine)
        ex = np.minimum(xx, 1 - xx) * W; ey = np.minimum(yy, 1 - yy) * H
        k = k * (1 - 0.16 * wear * np.exp(-np.minimum(ex, ey) / (3.2 * S)))
        a = a * k[..., None]
        fade = np.clip((blot - 0.62) / 0.38, 0, 1) * 0.10 * wear; a = a + (232 - a) * fade[..., None]
        chip = (noise(W // 9, H // 9, 1) * 0.62 + noise(W // 3, H // 3, 1) * 0.38); near = np.exp(-np.minimum(ex, ey) / (5.0 * S))
        m = (chip > 0.93 - 0.16 * near * wear) & (wear > 0); a[m] = a[m] * 0.35 + np.array([168, 150, 132]) * 0.65
        im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(im)
        for _ in range(int(7 * wear * W / 1024) + 1):   # scratches
            x, y, l, g = rs.randint(W), rs.randint(H), rs.randint(20, 110), rs.randint(-12, 13)
            c = im.getpixel((x, y)); d.line((x, y, x + l, y + g), fill=mix(c, (240, 235, 225), 0.35), width=1)
        e = int(s.edge * S)
        if frame:
            t = int(2.2 * S); d.rectangle((e, e, W - 1 - e, H - 1 - e), outline=frame, width=t); d.rectangle((e + t, e + t, W - 1 - e - t, H - 1 - e - t), outline=INK, width=max(2, S // 2))
        if e: d.rectangle((0, 0, W - 1, H - 1), outline=INK, width=e)
        im = im.resize((s.w, s.h), Image.LANCZOS)
        return im.filter(ImageFilter.UnsharpMask(0.8, 60, 0))

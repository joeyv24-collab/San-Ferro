#!/usr/bin/env python3
"""Paints assets/tex.bin: the worn, hand-inked surfaces of the city and the rooms. Everything is generated here (no photos, no
borrowed art) and tiles seamlessly. usage: mktex.py assets/tex.bin [preview dir]"""
import sys, struct
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
N = 256; rng = np.random.default_rng(1977)
def noise(per, seed, oct_=4, n=N):   # tileable fractal noise 0..1
    out = np.zeros((n, n)); amp = 1; tot = 0
    for o in range(oct_):
        r = np.random.default_rng(seed*131 + o); p = per * 2**o
        if p > n: break
        g = r.random((p, p)); x = np.arange(n) * p / n; i = x.astype(int); f = x - i; f = f*f*(3-2*f); j = (i+1) % p; i %= p
        a = g[np.ix_(i, i)]*(1-f)[None] + g[np.ix_(i, j)]*f[None]; b = g[np.ix_(j, i)]*(1-f)[None] + g[np.ix_(j, j)]*f[None]
        out += amp*(a*(1-f)[:, None] + b*f[:, None]); tot += amp; amp *= .55
    return out/tot
def poster(a, k): return np.floor(a*k)/(k-1) if k > 1 else a       # flat painted tones instead of smooth photo noise
def wrap_draw(fn, n=N, blur=0):      # draw on a 3x3 tile and keep the middle, so strokes wrap; returns 0..1 coverage
    S = 2; im = Image.new('L', (n*3*S, n*3*S), 0); d = ImageDraw.Draw(im); P = lambda x, y, ox, oy: ((x+n+ox)*S, (y+n+oy)*S)
    for ox in (-n, 0, n):
        for oy in (-n, 0, n): fn(d, lambda x, y: P(x, y, ox, oy), S)
    im = im.crop((n*S, n*S, 2*n*S, 2*n*S))
    if blur: big = Image.new('L', (n*3*S//1, n*3*S//1)); [big.paste(im, (i*n*S, j*n*S)) for i in range(3) for j in range(3)]; im = big.filter(ImageFilter.GaussianBlur(blur*S)).crop((n*S, n*S, 2*n*S, 2*n*S))
    return np.asarray(im.resize((n, n), Image.BOX), float)/255
def strokes(count, length, width, seed, angle=None, jit=.35, wob=.25):
    r = np.random.default_rng(seed); L = []
    for _ in range(count):
        x, y = r.random(2)*N; a = (angle if angle is not None else r.random()*6.28) + r.normal()*jit; pts = [(x, y)]
        for _ in range(5): a += r.normal()*wob; x += np.cos(a)*length/5; y += np.sin(a)*length/5; pts.append((x, y))
        L.append((pts, max(.5, width*(.5 + r.random()))))
    return lambda d, P, S: [d.line([P(*p) for p in pts], fill=255, width=max(1, int(w*S)), joint='curve') for pts, w in L]
def blots(count, rmin, rmax, seed, squash=.6):
    r = np.random.default_rng(seed); L = [(r.random(2)*N, rmin + r.random()**2*(rmax-rmin), r.random()*(1-squash)+squash) for _ in range(count)]
    return lambda d, P, S: [d.ellipse([P(x-q, y-q*k), P(x+q, y+q*k)], fill=255) for (x, y), q, k in L]
def cracks(count, seg, seed, w=1.1):
    r = np.random.default_rng(seed); L = []
    for _ in range(count):
        x, y = r.random(2)*N; a = r.random()*6.28; pts = [(x, y)]
        for _ in range(seg): a += r.normal()*.7; l = 6 + r.random()*13; x += np.cos(a)*l; y += np.sin(a)*l; pts.append((x, y)); 
        L.append(pts)
        for _ in range(2):
            k = r.integers(1, seg); x2, y2 = pts[k]; b = a + r.normal()*1.4; q = [(x2, y2)]
            for _ in range(2): b += r.normal()*.5; x2 += np.cos(b)*9; y2 += np.sin(b)*9; q.append((x2, y2))
            L.append(q)
    return lambda d, P, S: [d.line([P(*p) for p in pts], fill=255, width=max(1, int(w*S))) for pts in L]
def lay(v, cov, to, k=1): return v*(1-cov*k) + to*cov*k
def col(v, tint=(1, 1, 1)): return np.stack([v*tint[0], v*tint[1], v*tint[2]], 2)
def grime(v, seed, k=.16): return v*(1 - k*poster(np.clip(noise(4, seed)*1.7-.35, 0, 1), 5))
T = {}
# ---------------------------------------------------------------- the street
def asphalt():
    v = .86 + .10*(poster(noise(5, 11, 3), 6)-.5) + .05*(noise(64, 12, 2)-.5)
    v = lay(v, wrap_draw(strokes(60, 34, 2.4, 13, jit=9)), .93, .22); v = lay(v, wrap_draw(strokes(46, 40, 2.8, 14, jit=9)), .72, .20)     # dry brush
    v = lay(v, wrap_draw(blots(14, 6, 26, 15), blur=5), .66, .35); v = lay(v, wrap_draw(cracks(5, 7, 16, .9)), .42, .7); v -= .10*(rng.random((N, N)) > .988)
    return col(np.clip(v, 0, 1), (1, .99, .955))
def paving():     # big poured slabs, no two alike
    v = np.zeros((N, N)); edge = np.zeros((N, N)); r = np.random.default_rng(5); y = 0; rows = [64, 60, 68, 64]
    for i, h in enumerate(rows):
        x0 = [0, 34, 10, 50][i]; xs = []; x = x0
        while x < x0+N-20: w = min([72, 88, 60, 96][(len(xs)+i) % 4], x0+N-x); w = x0+N-x if x0+N-x-w < 34 else w; xs.append((x, w)); x += w
        for x, w in xs:
            t = .84 + r.random()*.13; ix = np.arange(x, x+w) % N; v[y:y+h][:, ix] = t; edge[y:y+h][:, [x % N, (x+1) % N]] = 1; edge[y:y+2, :][:, ix] = 1; v[y+2:y+4][:, ix] = 1.02; v[y:y+h][:, [(x+2) % N, (x+3) % N]] = 1.01
        y += h
    v *= 1 + .07*(poster(noise(6, 21, 3), 6)-.5); v = lay(v, wrap_draw(blots(16, 4, 22, 22), blur=3), .62, .30); v = lay(v, wrap_draw(strokes(30, 26, 2, 23, jit=9)), .74, .2)
    v = lay(v, wrap_draw(cracks(4, 6, 24, .8)), .38, .75); v = lay(v, wrap_draw(blots(34, .8, 2.0, 25)), .45, .6); v = np.where(edge > 0, v*.55, v); return col(np.clip(v, 0, 1), (1, .985, .94))
def grass():
    v = .74 + .26*poster(noise(5, 31, 3), 5); v = lay(v, wrap_draw(strokes(420, 9, 1.0, 32, angle=-1.4, jit=.5)), 1.05, .5); v = lay(v, wrap_draw(strokes(380, 9, 1.0, 33, angle=-1.6, jit=.5)), .55, .5)
    dry = np.clip(noise(4, 34)*2.4-1.25, 0, 1)[..., None]; c = col(v, (.98, 1.0, .9)); return np.clip(c*(1-dry*.6) + np.stack([v*1.25, v*1.05, v*.72], 2)*dry*.6, 0, 1)
def gravel():
    v = .82 + .14*(poster(noise(5, 41, 3), 5)-.5); v = lay(v, wrap_draw(blots(520, .8, 2.8, 42)), .62, .45); v = lay(v, wrap_draw(blots(420, .7, 2.2, 43)), 1.02, .5); v = lay(v, wrap_draw(blots(9, 12, 30, 44), blur=6), .6, .4); v = lay(v, wrap_draw(strokes(18, 60, 3, 45, jit=9)), .68, .25)
    return col(np.clip(v, 0, 1), (1, .97, .9))
def planks(w=32, seed=50, dark=.5):
    v = np.zeros((N, N)); r = np.random.default_rng(seed); g = noise(4, seed+1, 5); yy = np.arange(N)
    for i in range(N//w):
        t = .78 + r.random()*.2; s = r.integers(0, N); row = np.roll(g, s, 1)[i*w:(i+1)*w]; grain = np.interp(np.arange(N), np.arange(0, N, 1), r.random(N)); v[i*w:(i+1)*w] = t*(1 - .16*np.abs(np.sin((np.arange(w)[:, None]*.9 + row*22))))
        v[i*w:i*w+2] *= dark; c = r.integers(0, N); v[i*w:(i+1)*w, [c, (c+1) % N]] *= dark; 
        for q in (6, w-7): v[i*w+q:i*w+q+3, [(c+5) % N, (c+6) % N, (c-6) % N, (c-5) % N]] *= .45
    v = grime(v, seed+3, .22); v = lay(v, wrap_draw(strokes(70, 50, .8, seed+4, angle=0, jit=.03, wob=.03)), .5, .4); return col(np.clip(v, 0, 1), (1, .95, .86))
def sand():
    v = .9 + .1*np.sin(np.arange(N)[:, None]*2*np.pi*6/N + noise(4, 61)*9)*.35 + .05*(rng.random((N, N))-.5); return col(np.clip(grime(v, 62, .1), 0, 1), (1, .98, .92))
def roof():       # tar paper: rolls, seams, puddle stains
    v = .84 + .12*(poster(noise(4, 71, 3), 6)-.5); v[::64] *= .5; v[1::64] *= .6; v[2::64] = 1; r = np.random.default_rng(72)
    for i in range(4): c = r.integers(0, N); v[i*64:(i+1)*64, [c, (c+1) % N]] *= .55
    v = lay(v, wrap_draw(blots(10, 10, 34, 73), blur=2), .64, .4); v = lay(v, wrap_draw(blots(7, 8, 24, 74), blur=1), .98, .35); v = lay(v, wrap_draw(strokes(30, 40, 2, 75, jit=9)), .68, .25); v = lay(v, wrap_draw(cracks(4, 6, 76, .9)), .4, .7); return col(np.clip(v, 0, 1), (1, .985, .95))
# ---------------------------------------------------------------- walls
def brickv(bw, bh, seed, mortar=.62):
    v = np.zeros((N, N)); r = np.random.default_rng(seed)
    for j in range(N//bh):
        o = (j & 1)*bw//2
        for i in range(N//bw):
            t = .74 + r.random()*.26; t = t*.72 if r.random() < .07 else t; ix = (np.arange(i*bw, (i+1)*bw)+o) % N; v[j*bh:(j+1)*bh][:, ix] = t; v[j*bh+1:j*bh+2][:, ix] = min(1.05, t*1.1); v[j*bh:(j+1)*bh][:, [(i*bw+o) % N]] = mortar
        v[j*bh] = mortar
    return v
def brick(seed=81, bw=32, bh=16):
    v = brickv(bw, bh, seed); v[::bh] = .5; v = grime(v*(1+.1*(noise(48, seed+1, 2)-.5)), seed+2, .3); v = lay(v, wrap_draw(strokes(24, 46, 3, seed+3, angle=1.57, jit=.08), blur=1.5), .5, .4); v = lay(v, wrap_draw(cracks(2, 7, seed+4, .9)), .35, .7); return col(np.clip(v, 0, 1), (1, .97, .93))
def tile():       # cheap white tile, some of it gone
    v = np.zeros((N, N)); r = np.random.default_rng(91); q = 32
    for j in range(8):
        for i in range(8): t = .86 + r.random()*.12; v[j*q:(j+1)*q, i*q:(i+1)*q] = t; v[j*q+3:j*q+6, i*q+4:i*q+22] = min(1.05, t*1.1)
    for j, i in ((1, 5), (4, 2), (6, 6)): v[j*q:(j+1)*q, i*q:(i+1)*q] = .52 + .1*noise(16, 92+i)[j*q:(j+1)*q, i*q:(i+1)*q]
    v[::q] = .46; v[1::q] = .56; v[:, ::q] = .46; v[:, 1::q] = .56; v = grime(v, 93, .24); v = lay(v, wrap_draw(strokes(20, 70, 3.4, 94, angle=1.57, jit=.05), blur=2), .56, .42); c = col(np.clip(v, 0, 1), (.98, 1, .95)); rust = wrap_draw(strokes(7, 60, 3, 95, angle=1.57, jit=.05), blur=2)[..., None]*.4; return c*(1-rust) + np.array([.62, .42, .24])*rust
def plaster():    # painted render, peeling off the brick
    v = .88 + .1*(poster(noise(5, 101, 3), 6)-.5); hole = np.clip((noise(4, 102, 5)-.61)*14, 0, 1); b = brickv(32, 16, 103)*.7; rim = np.clip(np.roll(hole, (2, 1), (0, 1))-hole, 0, 1); v = v*(1-hole) + b*hole; v = v*(1-.6*rim); v = grime(v, 104, .26); v = lay(v, wrap_draw(strokes(26, 80, 3.5, 105, angle=1.57, jit=.05), blur=2), .56, .35); v = lay(v, wrap_draw(cracks(5, 7, 106, .8)), .4, .7)
    c = col(np.clip(v, 0, 1)); return c*(1-hole[..., None]*.6) + (c*np.array([1.05, .72, .58]))*hole[..., None]*.6
def concrete():
    v = .86 + .13*(poster(noise(4, 111, 4), 7)-.5); v[::128] = .55; v[1::128] = .7; v[:, ::128] = .55; v = lay(v, wrap_draw(blots(16, 6, 30, 112), blur=3), .58, .4); v = lay(v, wrap_draw(strokes(40, 40, 2, 113, jit=9)), .72, .25); v = lay(v, wrap_draw(cracks(5, 8, 114, .9)), .36, .75); v = lay(v, wrap_draw(blots(40, .7, 2, 115)), .45, .6); return col(np.clip(v, 0, 1), (1, .985, .94))
def metal():      # corrugated sheet with rust
    x = np.arange(N); v = np.tile(.78 + .2*np.sin(x*2*np.pi*16/N), (N, 1)); v[::128] *= .5; v[1::128] *= .7; v = grime(v, 121, .2); r = np.clip((noise(5, 122, 5)-.55)*6, 0, 1); r = np.clip(r + wrap_draw(strokes(18, 70, 3, 123, angle=1.57, jit=.04), blur=1.5)*.6, 0, 1)[..., None]*.75; c = col(np.clip(v, 0, 1)); return c*(1-r) + np.stack([v*.78, v*.46, v*.28], 2)*r
def cloth():
    v = .9 + .06*np.sin(np.arange(N)*2*np.pi*64/N)[None] + .05*np.sin(np.arange(N)*2*np.pi*64/N)[:, None]; return col(np.clip(grime(v, 131, .2), 0, 1), (1, .98, .93))
# ---------------------------------------------------------------- fronts: 2 x 2 windows on a wall that takes the building's colour
def front(kind):
    if kind == 1: base = brickv(16, 8, 141)
    elif kind == 0: base = .9 + .08*(poster(noise(5, 142, 3), 5)-.5)
    else: base = .88 + .1*(poster(noise(4, 143, 3), 5)-.5); base[::64] = .55; base[:, ::64] = .6
    base = grime(base, 144+kind, .2); im = Image.fromarray((np.clip(col(base, (1, .98, .94)), 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im); r = np.random.default_rng(145+kind); ink = (26, 20, 24)
    for cy in range(2):
        for cx in range(2):
            X, Y = cx*128, cy*128; W = {0: [(12, 116)], 1: [(24, 56), (72, 104)], 2: [(16, 112)]}[kind]; y0, y1 = {0: (24, 104), 1: (32, 96), 2: (16, 40)}[kind]
            for x0, x1 in W:
                x0 += X; x1 += X; a, b = Y+y0, Y+y1; d.rectangle([x0-5, a-6, x1+5, b+7], fill=(214, 204, 184), outline=ink, width=2); g = r.integers(0, 4); sky = [(92, 110, 118), (70, 84, 94), (108, 118, 112), (58, 68, 80)][g]
                d.rectangle([x0, a, x1, b], fill=sky); h = b-a; w = x1-x0
                if r.random() < .55 and kind != 2: bl = a + int(h*(.2+.5*r.random())); d.rectangle([x0, a, x1, bl], fill=[(188, 172, 138), (150, 120, 96), (170, 176, 170)][r.integers(0, 3)]); [d.line([x0, yy, x1, yy], fill=(112, 98, 80), width=1) for yy in range(a+5, bl, 6)]; d.line([x0, bl, x1, bl], fill=ink, width=1)
                else: d.polygon([(x0, a), (x0+w*.5, a), (x0, a+h*.7)], fill=tuple(min(255, int(c*1.35)) for c in sky)); d.polygon([(x0+w*.75, a), (x0+w*.9, a), (x0+w*.35, b), (x0+w*.2, b)], fill=tuple(min(255, int(c*1.2)) for c in sky))
                d.rectangle([x0, a, x1, b], outline=ink, width=2)
                if kind == 0: d.rectangle([x0+w//2-2, a, x0+w//2+2, b], fill=(206, 196, 176), outline=ink)
                elif kind == 1: d.rectangle([x0, a+h//2-2, x1, a+h//2+2], fill=(206, 196, 176), outline=ink)
                else: [d.line([x0+w*q//4, a, x0+w*q//4, b], fill=ink, width=2) for q in (1, 2, 3)]
                d.rectangle([x0-7, b+5, x1+7, b+11], fill=(186, 176, 158), outline=ink)
                for _ in range(3): sx = r.integers(x0-4, x1+4); sl = r.integers(8, 22); d.line([sx, b+12, sx, b+12+sl], fill=tuple(int(c*.72) for c in im.getpixel((int(sx) % N, min(N-1, int(b)+13)))), width=2)
            if kind == 1 and r.random() < .5: xx = X+26; yy = Y+76; d.rectangle([xx, yy, xx+28, yy+19], fill=(196, 192, 180), outline=ink, width=2); [d.line([xx+4, yy+4+q*4, xx+24, yy+4+q*4], fill=(110, 108, 104)) for q in range(3)]
        if kind != 2: d.rectangle([0, cy*128, N, cy*128+5], fill=(176, 168, 152)); d.line([0, cy*128+6, N, cy*128+6], fill=ink, width=2)
    return np.asarray(im, float)/255
# ---------------------------------------------------------------- printed things: four posters, and a neon sign
from PIL import ImageFont
def fnt(sz, w='ExtraBold'): return ImageFont.truetype(f'/usr/share/fonts/opentype/inter/InterDisplay-{w}.otf', sz)
def posters():
    S = 4; im = Image.new('RGB', (N*S, N*S)); d = ImageDraw.Draw(im); q = 128*S; ink = (28, 22, 24)
    def sheet(i, j, bg): d.rectangle([i*q, j*q, (i+1)*q, (j+1)*q], fill=bg); return i*q, j*q
    def txt(x, y, s, sz, c, w=q): f = fnt(sz*S); b = d.textlength(s, font=f); d.text((x+(w-b)/2, y), s, font=f, fill=c)
    x, y = sheet(0, 0, (232, 220, 188)); d.rectangle([x+16, y+16, x+q-16, y+q-16], outline=(60, 104, 62), width=10); txt(x, y+20*S, 'FERNS', 30, (52, 96, 56)); txt(x, y+88*S, 'ONLY', 24, (52, 96, 56))
    cx, cy = x+q/2, y+86*S
    for a in range(-4, 5): b = np.radians(a*19-90); d.line([cx, cy, cx+np.cos(b)*34*S, cy+np.sin(b)*32*S], fill=(74, 132, 66), width=14)
    x, y = sheet(1, 0, (236, 228, 206)); d.rectangle([x, y, x+q, y+34*S], fill=(196, 60, 36)); txt(x, y+7*S, 'SAFETY!', 20, (250, 240, 214)); txt(x, y+42*S, 'DAYS SINCE', 13, ink); txt(x, y+57*S, 'ACCIDENT', 13, ink); d.rectangle([x+38*S, y+76*S, x+90*S, y+118*S], fill=(40, 34, 34)); txt(x, y+76*S, '0', 36, (244, 196, 60))
    x, y = sheet(0, 1, (242, 198, 52)); d.polygon([(x+q/2, y+12*S), (x+16*S, y+88*S), (x+q-16*S, y+88*S)], fill=ink); d.polygon([(x+q/2, y+28*S), (x+30*S, y+80*S), (x+q-30*S, y+80*S)], fill=(242, 198, 52)); txt(x, y+36*S, '!', 42, ink); txt(x, y+96*S, 'NO SMELLING', 14, ink)
    x, y = sheet(1, 1, (206, 214, 200)); d.rectangle([x, y, x+q, y+70*S], fill=(70, 138, 158)); d.ellipse([x+20*S, y+10*S, x+108*S, y+98*S], fill=(236, 176, 70)); d.rectangle([x, y+70*S, x+q, y+q], fill=(232, 224, 204)); txt(x, y+74*S, 'DECEMBER', 13, (196, 60, 36)); [d.rectangle([x+(12+c*15)*S, y+(92+r*9)*S, x+(21+c*15)*S, y+(97+r*9)*S], fill=(150, 142, 128)) for r in range(3) for c in range(7)]
    a = np.asarray(im.resize((N, N), Image.LANCZOS), float)/255; return np.clip(a*(1 - .28*poster(np.clip(noise(6, 151)*1.7-.35, 0, 1), 5))[..., None], 0, 1)
def neon():       # the Pink Pelican's sign: a bird that has seen things
    S = 4; im = Image.new('L', (N*S, N*S)); d = ImageDraw.Draw(im); P = lambda *p: [(x*S, y*S) for x, y in p]; W = 5*S
    d.line(P((60, 78), (74, 52), (92, 44), (104, 54), (100, 72), (88, 92), (92, 112), (112, 124), (146, 122), (178, 104), (196, 108), (176, 128), (150, 146), (118, 150), (92, 142), (76, 122), (76, 100), (84, 80)), fill=255, width=W, joint='curve')
    d.line(P((104, 58), (150, 74), (188, 78), (150, 88), (118, 88), (101, 72)), fill=255, width=W, joint='curve'); d.ellipse([88*S, 54*S, 95*S, 61*S], fill=255); d.line(P((112, 150), (108, 172), (98, 174)), fill=255, width=W); d.line(P((132, 149), (132, 172), (122, 174)), fill=255, width=W)
    f = fnt(30*S, 'SemiBold'); w = d.textlength('PINK PELICAN', font=f); f = fnt(int(30*S*236*S/w), 'SemiBold'); w = d.textlength('PINK PELICAN', font=f); d.text(((N*S-w)/2, 190*S), 'PINK PELICAN', font=f, fill=255)
    c = im.resize((N, N), Image.LANCZOS); g = np.asarray(c.filter(ImageFilter.GaussianBlur(7)), float)/255; c = np.asarray(c, float)/255; return np.clip(np.stack([c*1. + g*1.3, c*.62 + g*.34, c*.72 + g*.46], 2), 0, 1)
for k, f in dict(asphalt=asphalt, paving=paving, grass=grass, gravel=gravel, planks=planks, sand=sand, roof=roof, front0=lambda: front(0), front1=lambda: front(1), front2=lambda: front(2), brick=brick, tile=tile, plaster=plaster, concrete=concrete, wood=lambda: planks(64, 55, .45), metal=metal, cloth=cloth, posters=posters, neon=neon).items(): T[k] = f()
with open(sys.argv[1], 'wb') as o:
    o.write(b'SFTX' + struct.pack('<I', len(T)))
    for k, a in T.items(): o.write(k.encode().ljust(12, b'\0') + struct.pack('<HH', N, N) + (np.clip(a, 0, 1)*255).astype(np.uint8).tobytes())
if len(sys.argv) > 2:
    S = Image.new('RGB', (6*N, 4*N)); [S.paste(Image.fromarray((np.clip(a, 0, 1)*255).astype(np.uint8)), ((i % 6)*N, i//6*N)) for i, a in enumerate(T.values())]; S.save(sys.argv[2] + '/tex.png')

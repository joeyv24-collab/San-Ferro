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
    v = .84 + .16*poster(noise(5, 31, 3), 5); v = lay(v, wrap_draw(strokes(420, 9, 1.0, 32, angle=-1.4, jit=.5)), 1.05, .5); v = lay(v, wrap_draw(strokes(380, 9, 1.0, 33, angle=-1.6, jit=.5)), .55, .5)
    dry = np.clip(noise(4, 34)*2.2-1.4, 0, 1)[..., None]; c = col(v, (.98, 1.0, .9)); return np.clip(c*(1-dry*.6) + np.stack([v*1.25, v*1.05, v*.72], 2)*dry*.6, 0, 1)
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
    v = .95 + .1*np.sin(np.arange(N)[:, None]*2*np.pi*6/N + noise(4, 61)*9)*.35 + .05*(rng.random((N, N))-.5); return col(np.clip(grime(v, 62, .1), 0, 1), (1, .98, .92))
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
# ---------------------------------------------------------------- the bay: swell in flat tones (the colour comes from how deep it is), and the wave crests that slide over it
def ripple(seed, amt, waves, S=2):   # a soft periodic push, so nothing in the water is straight
    n = N*S; r = np.random.default_rng(seed); g = np.arange(n)/n*2*np.pi; o = np.zeros((n, n))
    for kx, ky in waves: o += np.sin(g[None]*kx + g[:, None]*ky + r.random()*6.28)
    return o*amt*S/len(waves)
def cells(seed, cx, cy, S=2):        # distance to the edge between neighbouring blobs, wrapping: the net of light on a pool floor
    n = N*S; r = np.random.default_rng(seed); P = [((i+.15+.7*r.random())*n/cx, (j+.15+.7*r.random())*n/cy) for i in range(cx) for j in range(cy)]; i = np.arange(n, dtype=float)
    X = i[None] + ripple(seed+1, 9, [(1, 2), (2, -1), (3, 1)]); Y = i[:, None] + ripple(seed+2, 9, [(2, 1), (-1, 2), (1, 3)]); f1 = np.full((n, n), 1e9); f2 = f1.copy(); k = cy/cx
    for px, py in P:
        dx = np.abs(X-px) % n; dx = np.minimum(dx, n-dx); dy = np.abs(Y-py) % n; dy = np.minimum(dy, n-dy); q = np.hypot(dx, dy*k); f2 = np.minimum(f2, np.maximum(f1, q)); f1 = np.minimum(f1, q)
    return (f2-f1)/S
def half(a): return a.reshape(N, 2, N, 2).mean((1, 3))
def water():
    e = cells(203, 4, 6); w = 4.2 + ripple(209, 5.5, [(1, 1), (2, -1), (-1, 3)])/2; v = np.full(e.shape, .84); v[e < w*2+7] = .90; v[e < np.maximum(w, 0)] = 1.; return col(half(v), (.95, .985, 1))
def glint():
    r = np.random.default_rng(219); L = []
    for cx, cy, l in ((50, 40, 30), (178, 66, 20), (112, 122, 24), (226, 150, 28), (40, 190, 19), (146, 214, 31)):
        for q in range(1 + (l > 22) + (l > 29)): L.append((cx + (q % 2)*l*.7 + r.normal()*3, cy + q*10, l*(1-.22*q), 4.6-q*.8, r.normal()*.09))
    def fn(d, P, S):
        for x, y, l, w, tilt in L:      # a crest: fat in the middle, nothing at the tips, bowed like a gull
            up = []; dn = []
            for i in range(17): t = i/8-1; h = w*(1-t*t)**.8; yy = y - 9*(1-t*t)*(l/24) + tilt*t*l; up.append(P(x+t*l, yy-h*.5)); dn.append(P(x+t*l, yy+h*.5))
            d.polygon(up + dn[::-1], fill=255)
        rr = np.random.default_rng(223)
        for _ in range(26): x, y = rr.random(2)*N; q = .7 + rr.random()*1.1; d.polygon([P(x-q*2.4, y), P(x, y-q), P(x+q*2.4, y), P(x, y+q)], fill=150)
    return col(wrap_draw(fn))
# ---------------------------------------------------------------- fronts: 2 x 2 windows on a wall that takes the building's colour
# Four bays by four floors on a 512 tile, so sixteen different windows before anything repeats. Drawn twice from the same dice: by day,
# and (lit) only what glows after dark. Everything here gets multiplied by the building's paint, so walls stay near white.
INK = (30, 23, 30); GLASS = [(150, 190, 206), (120, 164, 190), (172, 206, 212), (98, 138, 170)]
WARM = [(255, 214, 128), (255, 196, 104), (255, 226, 160), (255, 170, 96), (128, 190, 255), (255, 130, 190)]
CURT = [(236, 92, 84), (250, 206, 104), (112, 188, 170), (244, 240, 226), (186, 140, 214), (238, 150, 170)]
def front(kind, lit=False):
    M = 512; S = 2; r = np.random.default_rng(700 + kind); wall = np.ones((M*S, M*S)); g = lambda a: np.kron(np.tile(a, (2, 2)), np.ones((S, S)))
    if kind == 1: b = brickv(32, 16, 141); wall = g(.80 + .20*np.clip((b-.5)/.45, 0, 1))
    elif kind in (0, 4): wall = g(.93 + .07*(noise(5, 142+kind, 3) > .5))
    elif kind == 2: wall = g(.91 + .08*(noise(4, 143, 3) > .52))
    im = Image.fromarray((np.clip(col(wall, (1, .985, .96)), 0, 1)*255).astype(np.uint8)); d = ImageDraw.Draw(im); L = Image.new('RGB', im.size); q = ImageDraw.Draw(L)
    def box(x0, y0, x1, y1, f, o=INK, w=2.2): d.rectangle([x0*S, y0*S, x1*S, y1*S], fill=f); o and d.rectangle([x0*S-w*S/2, y0*S-w*S/2, x1*S+w*S/2, y1*S+w*S/2], outline=o, width=int(w*S))
    def poly(p, f): d.polygon([(x*S, y*S) for x, y in p], fill=f)
    def line(p, f=INK, w=2.): d.line([(x*S, y*S) for x, y in p], fill=f, width=int(w*S))
    def glow(x0, y0, x1, y1, c): q.rectangle([x0*S, y0*S, x1*S, y1*S], fill=c)
    def pane(x0, y0, x1, y1, on, c, inside=True):     # glass: two flat tones cut on the diagonal, and a shadow under the lintel
        w, h = x1-x0, y1-y0; base = GLASS[r.integers(0, 4)]; box(x0, y0, x1, y1, base); hi = tuple(min(255, int(v*1.22)) for v in base); k = .15 + .4*r.random()
        poly([(x0+w*k, y0), (x0+w*min(1, k+.45), y0), (x0+w*max(0, k-.05), y1), (x0+w*max(0, k-.5), y1) if k > .5 else (x0, y1), (x0, y0+h*k*1.1)], hi)
        if on: glow(x0, y0, x1, y1, c)
        what = r.integers(0, 9) if inside else 99
        if what < 3:                                  # curtains, drawn back
            f = CURT[r.integers(0, 6)]; k = .16 + .2*r.random(); dk = tuple(int(v*.8) for v in f)
            for sx in (0, 1): X = lambda t: x0 + (t if not sx else 1-t)*w; poly([(X(0), y0), (X(k+.14), y0), (X(k*.7), y0+h*.6), (X(k), y1), (X(0), y1)], f); poly([(X(0), y0), (X(k*.45), y0), (X(k*.3), y1), (X(0), y1)], dk); on and q.polygon([(a*S, b*S) for a, b in [(X(0), y0), (X(k+.14), y0), (X(k*.7), y0+h*.6), (X(k), y1), (X(0), y1)]], fill=tuple(int(v*.42) for v in c))
        elif what < 6:                                # a blind, pulled part of the way
            bl = y0 + h*(.25 + .55*r.random()); f = [(240, 226, 190), (226, 206, 176), (206, 222, 220)][r.integers(0, 3)]; box(x0, y0, x1, bl, f, None); [line([(x0, yy), (x1, yy)], tuple(int(v*.78) for v in f), 1.4) for yy in np.arange(y0+6, bl, 6)]; line([(x0, bl), (x1, bl)], INK, 1.8); on and glow(x0, y0, x1, bl, tuple(int(v*.62) for v in c))
        elif what == 6 and h > 30: xx = x0 + w*(.3+.4*r.random()); [poly([(xx, y1-9), (xx+a, y1-26-abs(a)*-.6), (xx+a*.4, y1-9)], (78, 158, 92)) for a in (-13, -5, 6, 14)]; box(xx-7, y1-10, xx+7, y1-1, (226, 112, 70), INK, 1.6)     # a plant
        elif what == 7 and h > 30:                    # a cat, judging you
            xx = x0 + w*(.3+.4*r.random()); f = (42, 34, 44); d.ellipse([(xx-9)*S, (y1-19)*S, (xx+9)*S, (y1+4)*S], fill=f); d.ellipse([(xx-6.5)*S, (y1-29)*S, (xx+6.5)*S, (y1-16)*S], fill=f); poly([(xx-6, y1-24), (xx-5, y1-34), (xx, y1-27)], f); poly([(xx+6, y1-24), (xx+5, y1-34), (xx, y1-27)], f); [d.ellipse([(xx+a-1.6)*S, (y1-25)*S, (xx+a+1.6)*S, (y1-21)*S], fill=(250, 220, 80)) for a in (-3, 3)]
            on and (q.ellipse([(xx-9)*S, (y1-19)*S, (xx+9)*S, (y1+4)*S], fill=0), q.ellipse([(xx-6.5)*S, (y1-29)*S, (xx+6.5)*S, (y1-16)*S], fill=0))
        d.rectangle([x0*S, y0*S, x1*S, (y0+3.5)*S], fill=(74, 88, 110)); d.rectangle([x0*S-S, y0*S-S, x1*S+S, y1*S+S], outline=INK, width=int(2.2*S))
    def sill(x0, x1, y, h=7): box(x0-6, y, x1+6, y+h, (252, 248, 238), INK, 2); d.rectangle([(x0-3)*S, (y+h+2)*S, (x1+3)*S, (y+h+7)*S], fill=tuple(int(v*.74) for v in im.getpixel((int((x0-9) % M)*S, int((y+h+4) % M)*S))))
    def flowers(x0, x1, y):
        box(x0, y, x1, y+9, (196, 116, 74), INK, 1.8); f = [(250, 96, 120), (255, 212, 80), (250, 250, 244), (210, 130, 240)][r.integers(0, 4)]
        for xx in np.arange(x0+3, x1-1, 6.5): d.ellipse([(xx-5)*S, (y-8)*S, (xx+5)*S, (y+3)*S], fill=(80, 160, 88))
        for xx in np.arange(x0+4, x1-1, 8): yy = y - 5 + 3*r.random(); d.ellipse([(xx-2.6)*S, (yy-2.6)*S, (xx+2.6)*S, (yy+2.6)*S], fill=f)
    for cy in range(4):
        for cx in range(4):
            X, Y = cx*128, cy*128; on = r.random() < .5; c = WARM[r.choice(6, p=[.3, .22, .22, .12, .1, .04])]; ex = r.random()
            if kind == 0:                             # flats: a wide pair of sashes in a pale frame
                x0, x1, y0, y1 = X+16, X+112, Y+26, Y+94; box(x0-6, y0-7, x1+6, y1+4, (255, 252, 244)); m = X+64; pane(x0, y0, m-3, y1, on, c); pane(m+3, y0, x1, y1, on and r.random() < .8, c); line([(x0, y0+22), (m-3, y0+22)], (255, 252, 244), 3.4); line([(m+3, y0+22), (x1, y0+22)], (255, 252, 244), 3.4); sill(x0, x1, y1+4)
                if ex < .2: flowers(x0+4, x1-4, y1-3)
                elif ex < .36: box(m+8, y1-20, x1-4, y1+3, (232, 232, 228), INK, 2); [line([(m+12, yy), (x1-8, yy)], (150, 150, 156), 2) for yy in (y1-15, y1-10, y1-5)]
            elif kind == 1:                           # brick: two tall sashes with stone lintels
                for a in (18, 74):
                    x0, x1, y0, y1 = X+a, X+a+36, Y+28, Y+98; on2 = on if a < 50 else r.random() < .45; box(x0-6, y0-11, x1+6, y0-3, (255, 248, 230), INK, 2); box(x0-4, y0-3, x1+4, y1+3, (255, 252, 244)); pane(x0, y0, x1, y1, on2, c); box(x0-1, (y0+y1)/2-2.5, x1+1, (y0+y1)/2+2.5, (255, 252, 244), INK, 1.6); on2 and glow(x0-1, (y0+y1)/2-3.5, x1+1, (y0+y1)/2+3.5, 0); sill(x0, x1, y1+3)
                    if r.random() < .16: flowers(x0-1, x1+1, y1-5)
            elif kind == 2:                           # works: one steel window right across, sixteen little panes, some of them beyond help
                x0, x1, y0, y1 = X+12, X+116, Y+18, Y+78; box(x0-4, y0-4, x1+4, y1+4, (214, 214, 214)); 
                for i in range(6):
                    for k in range(3):
                        a, b, e, f = x0+i*(x1-x0)/6, y0+k*(y1-y0)/3, x0+(i+1)*(x1-x0)/6, y0+(k+1)*(y1-y0)/3; t = r.random(); g2 = GLASS[r.integers(0, 4)]; box(a, b, e, f, (52, 56, 70) if t < .08 else (196, 170, 128) if t < .13 else g2, INK, 1.8)
                        if .13 < t < .5: poly([(a, b), (a+(e-a)*.7, b), (a, b+(f-b)*.8)], tuple(min(255, int(v*1.2)) for v in g2))
                        if t < .08: line([(a+3, b+4), (e-4, f-5)], (120, 128, 146), 1.4)
                        if on and t > .13: glow(a+1, b+1, e-1, f-1, c)
                sill(x0, x1, y1+4, 6); line([(X, Y), (X, Y+128)], (150, 142, 140), 2.4); line([(X+3, Y), (X+3, Y+128)], (255, 255, 252), 1.6)
                if ex < .3: box(X+84, Y+98, X+110, Y+118, (206, 206, 206), INK, 2); [line([(X+87, yy), (X+107, yy)], (110, 108, 116), 2.2) for yy in (Y+103, Y+108, Y+113)]
            elif kind == 3:                           # glass and steel: panes edge to edge, the sky sliding across them
                for i in range(2):
                    for k in range(2):
                        a, b, e, f = X+i*64+3, Y+(0 if k == 0 else 58)+(18 if k == 0 else 0)+2, X+i*64+61, Y+(56 if k == 0 else 124); g2 = GLASS[(cx*2+i+cy*2+k+int(r.random() < .25)) % 4]; g2 = tuple(min(255, int(v*1.12)) for v in g2); box(a, b, e, f, g2, INK, 2); w = e-a; h = f-b; t = r.random()
                        poly([(a+w*.55, b), (a+w*.95, b), (a+w*.35, f), (a, f), (a, b+h*.9)], tuple(min(255, int(v*1.16)) for v in g2))
                        if t < .25: bl = b + h*(.3+.4*r.random()); box(a, b, e, bl, (240, 236, 224), None); line([(a, bl), (e, bl)], INK, 1.6)
                        if r.random() < .42: glow(a, b, e, f, c)
                box(X, Y, X+128, Y+16, (236, 236, 240), None); line([(X, Y+16), (X+128, Y+16)], INK, 2.4); line([(X, Y+1), (X+128, Y+1)], INK, 2.); line([(X, Y+6), (X+128, Y+6)], (255, 255, 255), 3)
            else:                                     # stucco: an arch, a pair of shutters, somewhere to keep a geranium
                x0, x1, y0, y1 = X+42, X+86, Y+34, Y+98; f = CURT[[2, 0, 4, 1][(cx+cy*3) % 4]]
                for sx in (0, 1):
                    a = x0-24 if not sx else x1+6; box(a, y0+2, a+18, y1, f); [line([(a+3, yy), (a+15, yy)], tuple(int(v*.68) for v in f), 2) for yy in np.arange(y0+8, y1-3, 7)]
                d.ellipse([(x0-6)*S, (y0-24)*S, (x1+6)*S, (y0+26)*S], fill=(255, 252, 244), outline=INK, width=int(2.4*S)); box(x0-4, y0, x1+4, y1+2, (255, 252, 244)); d.rectangle([(x0-3)*S, (y0-4)*S, (x1+3)*S, (y0+4)*S], fill=(255, 252, 244)); d.pieslice([x0*S, (y0-18)*S, x1*S, (y0+22)*S], 180, 360, fill=GLASS[2], outline=INK, width=int(2*S)); line([(X+64, y0-17), (X+64, y0)], INK, 2)
                if on: q.pieslice([x0*S, (y0-18)*S, x1*S, (y0+22)*S], 180, 360, fill=c)
                pane(x0, y0+3, x1, y1, on, c); line([(X+64, y0+3), (X+64, y1)], (255, 252, 244), 4); on and glow(X+62, y0+3, X+66, y1, 0); sill(x0, x1, y1+2)
                if ex < .5: flowers(x0-3, x1+3, y1-5)
        Y = cy*128
        if kind in (0, 1, 4): box(-4, Y+1, M+4, Y+7, (255, 250, 238), None); line([(0, Y+8), (M, Y+8)], INK, 2.4); line([(0, Y+.8), (M, Y+.8)], (150, 138, 130), 1.6)
        if kind == 4: [d.polygon([((xx+0)*S, (Y+14)*S), ((xx+5)*S, (Y+10)*S), ((xx+10)*S, (Y+14)*S), ((xx+5)*S, (Y+18)*S)], fill=CURT[2 if int(xx/16) % 2 else 0]) for xx in range(3, M, 16)]
        if kind == 2: line([(0, Y+1), (M, Y+1)], (120, 112, 112), 2.6); line([(0, Y+4), (M, Y+4)], (255, 255, 252), 2)
    if lit: return np.asarray(L.resize((N, N), Image.BOX), float)/255
    return np.asarray(im.resize((M, M), Image.BOX), float)/255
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
for k, f in dict(asphalt=asphalt, paving=paving, grass=grass, gravel=gravel, planks=planks, sand=sand, roof=roof, **{f'front{k}': (lambda k=k: front(k)) for k in range(5)}, **{f'glow{k}': (lambda k=k: front(k, True)) for k in range(5)}, brick=brick, tile=tile, plaster=plaster, concrete=concrete, wood=lambda: planks(64, 55, .45), metal=metal, cloth=cloth, posters=posters, neon=neon, water=water, glint=glint).items(): T[k] = f()
with open(sys.argv[1], 'wb') as o:
    o.write(b'SFTX' + struct.pack('<I', len(T)))
    for k, a in T.items(): o.write(k.encode().ljust(12, b'\0') + struct.pack('<HH', a.shape[1], a.shape[0]) + (np.clip(a, 0, 1)*255).astype(np.uint8).tobytes())
if len(sys.argv) > 2:
    for k, a in T.items(): Image.fromarray((np.clip(a, 0, 1)*255).astype(np.uint8)).save(f'{sys.argv[2]}/{k}.png')

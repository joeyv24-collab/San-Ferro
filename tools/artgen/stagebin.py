"""The Pink Pelican's stage, packed for the game: the room, the front row, the lamps and Val in four costumes (stagegirl.py makes her).
usage: python3 tools/artgen/stagebin.py -> assets/stage.bin       (then tools/squeeze.py)"""
import sys, os, struct, math, types
import numpy as np; from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = HERE + '/../..'; W, H = 320, 182
src = open(HERE + '/bg.py').read().replace('W,H=256,104', 'W,H=320,182'); src = src[:src.index('\ndef bar(')] if '\ndef bar(' in src else src; bg = types.ModuleType('bg'); exec(compile(src, 'bg', 'exec'), bg.__dict__)
C, P, BAY = bg.C, bg.P, bg.BAY; yy, xx = np.mgrid[0:H, 0:W]; b4 = np.tile(BAY, (H // 4 + 1, W // 4 + 1))[:H, :W]; POLE, FLOOR, LIP = 160, 117, 141
hx = bg.hx; VEL = hx('12060e 260a1a 4a1026 7c1a34 b02c40 dc5048 ff9468'); DRP = hx('1a060e 3a0c18 6c1424 a42430 d84034 f87848 ffc080'); WOOD = hx('140a10 2c1418 4e2420 78382a a8563a d88656 ffc48a')
def quant(ramp, l, d=.95): return ramp[np.clip(np.floor(l + b4 * d), 0, 6).astype(int)]
# ---- the room
def room():
    im = np.zeros((H, W, 3)); rs = np.random.RandomState(3)
    # back curtain: deep folds, lit from the top by the pink lamp and the white one, darker towards the wings and the floor
    fold = np.zeros(W); x = 0
    while x < W: w = rs.choice([7, 8, 9, 10, 11]); t = np.arange(min(w, W - x)) / w; fold[x:x + w] = np.sin(t * math.pi) ** .8 * 2.1 - 1.0 + .35 * (t > .55) * 0; fold[x + int(w * .28):x + int(w * .28) + 1] += .55; fold[x:x + 1] -= .9; x += w
    sway = 0 * yy; F = fold[np.clip(xx + sway, 0, W - 1)]; d1 = np.hypot((xx - 96) / 92., (yy - 52) / 62.); d2 = np.hypot((xx - 214) / 92., (yy - 52) / 62.); mid = np.hypot((xx - POLE) / 64., (yy - 96) / 76.)
    l = 1.7 + F * (1.0 + .25 * np.clip(1 - mid, 0, 1)) + 1.5 * np.clip(1 - d1, 0, 1) + 1.5 * np.clip(1 - d2, 0, 1) + 1.9 * np.clip(1 - mid, 0, 1) - 1.3 * np.clip((yy - 88) / 30., 0, 1) * (mid > .6) - .9 * np.clip((20 - yy) / 12., 0, 1); im[:] = quant(VEL, l); hem = (yy >= FLOOR - 4) & (yy < FLOOR - 2); im[hem] = quant(hx('2a1408 4a260c 7a4812 b4781e e0a830 ffd860 fff2b0'), l + .6)[hem]
    # boards: they run to a point behind the curtain, and hold the light where she stands
    fl = yy >= FLOOR; dy = np.maximum(yy - FLOOR + 13., 1.) / 13.; u = (xx - POLE) / dy; n = np.floor(u / 9.5); edge = (u / 9.5 - n) < (.10 / 1.0); grain = np.sin(n * 12.9 + np.floor((yy - FLOOR) / 3. + n * 1.7) * 7.1) * .22 + (np.sin(n * 78.2) * .35); pool = np.clip(1 - np.hypot((xx - POLE - 6) / 78., (yy - 130) / 15.), 0, 1); l = 2.1 + grain + 2.6 * pool ** .7 - 1.3 * (np.abs(xx - POLE) / 160.) ** 2 - .9 * np.clip((FLOOR + 4 - yy) / 4., 0, 1) * (pool < .2); l[edge] -= 1.2; joint = ((yy - FLOOR) % 11 == (n.astype(int) * 5) % 11) & (dy > 1.15); l[joint & ~edge] -= .7; im[fl] = quant(WOOD, l)[fl]
    sh = fl & (np.abs(xx - POLE) < 3) & (yy < 128); im[sh] = im[sh] * .45 + np.array((220, 210, 230)) * .38   # the pole in the varnish
    # the lip: gold, then the boards' end with its bulbs
    im[LIP:LIP + 1] = (255, 214, 96); im[LIP + 1:LIP + 2] = (176, 110, 34); k = (yy >= LIP + 2) & (yy < LIP + 12); im[k] = quant(hx('14060e 240a16 3c101e 5a1a28 7e2a32 a84038 d06a48'), 1.5 + .5 * np.sin(xx / 320. * 50) * 0 - (yy - LIP - 2) * .09)[k]; im[LIP + 12:LIP + 13] = (14, 8, 16)
    k = yy >= LIP + 13; glow = np.clip(1 - np.abs(yy - LIP - 13) / 20., 0, 1); im[k] = quant(hx('08060e 0e0a18 181024 261a34 3a2846 543a58 785070'), .55 + 1.1 * glow - .6 * (np.abs(xx - POLE) / 160.) ** 2)[k]
    # drapes in the wings, tied back
    for sg in (-1, 1):
        for y in range(0, FLOOR + 9):
            t = y / 78.; w = 52 - 27 * (1 - (1 - min(t, 1)) ** 1.9) if y < 78 else 25 + 17 * ((y - 78) / 48.) ** .7; n_ = 6; 
            for x in range(int(w)):
                q = x / w * n_; f = q - math.floor(q); lv = 2.3 + 1.7 * math.sin(f * math.pi) - (1.5 if f < .1 else 0) + .6 * (x / w) - 1.1 * max(0, 1 - y / 26.) - (1.1 if 74 < y < 84 else 0) - .8 * max(0, (y - 100) / 26.); X = x if sg < 0 else W - 1 - x; im[y, X] = DRP[int(np.clip(math.floor(lv + b4[y, X] * .9), 0, 6))]
            X = int(w) if sg < 0 else W - 1 - int(w); im[y, X] = (18, 6, 14)
        for x in range(28):
            X = x if sg < 0 else W - 1 - x; y0 = 76 + int(3 * math.sin(x / 27. * math.pi)); im[y0:y0 + 4, X] = np.array([(255, 236, 140), (240, 176, 50), (186, 112, 30), (96, 50, 20)])
        for i in range(6): X = (25 + i % 3) if sg < 0 else W - 26 - i % 3; im[80:92 - (i % 3) * 2, X] = (230, 166, 46) if i % 2 else (160, 94, 26)
    # the valance: swags with a gold fringe
    sw = 40
    for x in range(W):
        t = ((x + 20) % sw) / sw; drop = 11 + 9 * math.sin(t * math.pi) ** .7
        for y in range(int(drop) + 4):
            if y < drop: r = math.hypot((t - .5) * 1.9, (y - drop) / 20.); lv = 2.0 + 1.5 * math.sin(r * 15 + .8) + 1.2 * (1 - abs(t - .5) * 2) - .9 * (y < 3); im[y, x] = DRP[int(np.clip(math.floor(lv + b4[y, x] * .9), 0, 6))]
            else: im[y, x] = [(255, 232, 130), (236, 172, 46), (150, 86, 24), (150, 86, 24) if x % 2 else im[y, x]][min(3, y - int(math.ceil(drop)) if y >= math.ceil(drop) else 0)]
        im[int(drop) + 4, x] = im[int(drop) + 4, x] * .5
    for i in range(0, W + 1, sw): x = min(W - 3, max(2, i - 20 + sw)); im[2:13, x - 2:x + 3] = np.array([(255, 236, 140), (240, 176, 50), (200, 130, 36), (150, 86, 24), (120, 64, 20)]); im[13:15, x - 1:x + 2] = (200, 130, 36)
    im[0:2] = (60, 30, 18); im[2:3] = (230, 170, 60)
    # two stacks of speakers either side, and a fan, because it's hot up there
    for X in (58, W - 58 - 22):
        y0 = 78; im[y0:FLOOR + 4, X:X + 22] = (20, 16, 28); im[y0:y0 + 1, X:X + 22] = (70, 60, 84); im[y0:FLOOR + 4, X:X + 1] = (52, 44, 66); im[FLOOR + 3:FLOOR + 5, X - 1:X + 23] = (10, 6, 14)
        for cy, r in ((86, 4.5), (100, 7.5), (114, 4.5)): d = np.hypot(xx + .5 - X - 11, yy + .5 - cy); im[d < r + 1] = (8, 6, 14); im[(d < r)] = (38, 32, 50); im[(d < r) & (xx - X - 11 + yy - cy < -r * .6)] = (76, 66, 92); im[d < r * .42] = (12, 10, 18); im[(d < r * .25) & (yy < cy)] = (110, 100, 128)
        im[y0 + 2, X + 18] = (255, 60, 60)
    # the brass plate
    for rx_, ry_, c in ((15, 4.6, (40, 18, 14)), (14, 4, (150, 92, 30)), (12.5, 3.2, (236, 178, 60)), (9, 2.2, (255, 232, 150)), (4.5, 1.4, (90, 50, 26))): im[np.hypot((xx + .5 - POLE) / rx_, (yy + .5 - 128) / ry_) < 1] = c
    return np.clip(im, 0, 255).astype('u1')
def pole():
    im = np.zeros((130, 7, 4), 'u1'); c = [(40, 44, 70), (110, 122, 156), (196, 208, 230), (255, 255, 255), (170, 184, 214), (96, 106, 146), (36, 36, 62)]
    for x in range(7): im[:, x, :3] = c[x]; im[:, x, 3] = 255
    for y in range(130): im[y, 1:6, :3] = im[y, 1:6, :3] * (.82 + .18 * math.sin(y / 9.) ** 2); 
    for y in range(20, 130, 27): im[y:y + 1, 1:6, :3] = (255, 200, 226)
    return im
F5 = bg.F5
def neon():   # the sign, all lit; the glow is a second picture
    w, h = 96, 62; on = np.zeros((h, w), int); 
    def put(x, y, c):
        if 0 <= x < w and 0 <= y < h: on[int(y), int(x)] = c
    pts = bg.spline([(a * 1.25 + 4, b * 1.25 + 3) for a, b in bg.PEL + [bg.PEL[0]]], 14)
    for a, b in zip(pts, pts[1:]):
        for t in np.linspace(0, 1, 6): put(round(a[0] + (b[0] - a[0]) * t), round(a[1] + (b[1] - a[1]) * t), 1)
    return on
def text(a, t, x, y, c, sc=1):
    for ch in t:
        g = F5[ch].split()
        for j, r in enumerate(g):
            for i, q in enumerate(r):
                if q == '#': a[y + j * sc:y + j * sc + sc, x + i * sc:x + i * sc + sc] = c
        x += (len(g[0]) + 1) * sc
    return x
def sign():   # a flamingo's cousin and the name, in tubes: 2 tube, 1 rim
    w, h = 104, 66; a = np.zeros((h, w), int)
    S = [(64, 8), (69, 4), (75, 5), (78, 9), (77, 15), (72, 20), (70, 26), (74, 31), (83, 33), (92, 31), (98, 26)], [(98, 26), (97, 36), (88, 43), (77, 44), (68, 41), (62, 34), (62, 26), (66, 20), (67, 14), (64, 12)], [(64, 8), (54, 11), (43, 17), (44, 20), (52, 22), (60, 19), (65, 13)], [(78, 44), (77, 53), (72, 55)], [(86, 43), (86, 53), (81, 55)], [(74, 34), (82, 38), (91, 35)]
    from PIL import ImageDraw; im = Image.new('L', (w, h)); dr = ImageDraw.Draw(im)
    for s in S: dr.line([(x - 41 + 2, y) for x, y in s], fill=255, width=2)
    a[np.array(im) > 0] = 2; im2 = Image.new('L', (w, h)); ImageDraw.Draw(im2).ellipse((72 - 41 + 1, 8, 74 - 41 + 1, 10), fill=255); a[np.array(im2) > 0] = 3; return a
def name(t, sc=2): w = sum(len(F5[c].split()[0]) + 1 for c in t) * sc + 3; a = np.zeros((5 * sc + 4, w), int); text(a, t, 2, 2, 2, sc); return a
def tube(a, core, rim, glow):
    from scipy import ndimage as ND; g = 7; q = np.pad(a, g); o = np.zeros(q.shape + (4,), 'u1'); d = ND.distance_transform_edt(q == 0); bb = np.tile(BAY, (q.shape[0] // 4 + 1, q.shape[1] // 4 + 1))[:q.shape[0], :q.shape[1]]; al = np.clip(1 - d / g, 0, 1) ** 1.6 * 130; al = np.floor(al / 26 + bb) * 26; o[..., :3] = glow; o[..., 3] = al; e = (d > 0) & (d < 1.5); o[e, :3] = rim; o[e, 3] = 255; o[q > 0] = tuple(core) + (255,); o[q == 3] = (180, 255, 250, 255); return o
# ---- the front row, from behind: lit round the edges by the stage
SK = [hx('1a0c16 3a1a22 6a3430 a05a44 e09a70'), hx('1a0e18 44242c 7e4a44 b87c66 f4bc98'), hx('140a10 2c1618 4e2a22 7a4832 b87c52')]; HX = {'black': hx('08060e 14101e 241c34 3c3050 6e5a86'), 'grey': hx('1c1a2c 3e3c56 6e6c8c a4a4c0 e4e4f4'), 'white': hx('2c2a42 5c5a7c 9696b4 cacade ffffff'), 'green': hx('0c1614 1c3228 32543c 548056 94b878'), 'red': hx('200810 4c1018 8a1c22 cc3a2c ff8458'), 'navy': hx('0a0c1c 161c38 283458 44588a 7c98cc'), 'plum': hx('14081c 2c1238 4c205a 783888 b468bc'), 'brown': hx('140c10 30201e 563a2c 865e40 c49864'), 'mustard': hx('1c100c 44260e 7e4c14 bc8022 f4c44c'), 'teal': hx('061418 0c2c32 185058 2c8084 64c4b8')}
def person(kind, mood, t=0):   # 46 x 42, seen from behind; mood 0 watching, 1 delighted, 2 gone
    w, h = 46, 42; M = np.zeros((h, w, 3)); A_ = np.zeros((h, w), bool); Lv = np.full((h, w), -1.); R_ = np.zeros((h, w), int); rl = []; gy, gx = np.mgrid[0:h, 0:w]
    def blob(cx, cy, rx, ry, ramp, sq=2.0, k=0, cut=None):
        q = (np.abs(gx + .5 - cx) / rx) ** sq + (np.abs(gy + .5 - cy) / ry) ** sq; m = q < 1
        if cut is not None: m &= cut(gx, gy)
        nx, ny = (gx + .5 - cx) / rx, (gy + .5 - cy) / ry; l = .5 - ny * 1.5 + np.clip(q - .45, 0, 1) * 2.4 * (ny < .35) + k; rl.append(ramp); Lv[m] = l[m]; R_[m] = len(rl) - 1; A_[m] = True
    dy = 5 if mood == 2 else -2 if mood == 1 and t else 0; tilt = 3 if mood == 2 else 0; cx = 23
    def torso(ramp, wd=17): blob(cx, 44 + dy * .4, wd, 14, ramp, 2.6)
    def arms(ramp, sk):
        for s in (-1, 1): X = cx + s * (17 if not t else 16); blob(X, 27 + (1 if t else 0), 3.2, 13, ramp, 4); blob(X, 12 + (1 if t else 0), 3.6, 4, sk); blob(X - 2, 7 + (1 if t else 0), 1.1, 3.2, sk); blob(X + 1, 6 + (1 if t else 0), 1.1, 3.4, sk)
    hy = 20 + dy; hxx = cx + tilt
    if kind == 0:
        if mood == 1: arms(HX['navy'], SK[0])
        torso(HX['navy'], 18); blob(cx, 30 + dy * .7, 5, 5, SK[0]); blob(hxx, hy, 8.6, 9.6, SK[0]); blob(hxx - 8.5, hy + 1, 2, 3, SK[0]); blob(hxx + 8.5, hy + 1, 2, 3, SK[0]); blob(hxx, hy - 2.5, 9.3, 3.0, HX['red'], 5); blob(hxx + 9, hy + 1, 3.6, 1.8, HX['red']); blob(hxx + 11, hy + 4, 2.6, 3.0, HX['red'])
    if kind == 1:
        if mood == 1: arms(HX['green'], SK[1])
        torso(HX['green'], 18); [blob(cx + s * 13, 33, 5, 1.7, HX['mustard'], 3) for s in (-1, 1)]; blob(cx, 30 + dy * .7, 5, 5, SK[1]); blob(hxx, hy + 1, 8, 9, HX['white']); blob(hxx, hy + 7, 6, 4, SK[1]); blob(hxx, hy - 6, 12.5, 4.6, HX['green'], 2.4); blob(hxx, hy - 3, 9.2, 1.8, HX['mustard'], 6)
    if kind == 2:
        if mood == 1: arms(HX['plum'], SK[1])
        torso(HX['plum'], 15); blob(cx, 32 + dy * .5, 11, 3.2, HX['mustard'], 3); blob(hxx, hy + 1, 9.4, 9.2, HX['white']); blob(hxx, hy - 9.5, 4.8, 4.4, HX['white']); blob(hxx, hy - 5.5, 4, 1.2, HX['plum'], 4); blob(hxx - 9.4, hy + 5, 1.2, 1.6, HX['mustard']); blob(hxx + 9.4, hy + 5, 1.2, 1.6, HX['mustard'])
    if kind == 3:
        for s in (-1, 1):
            X = 23 + s * 11; d2 = dy if s > 0 or mood != 2 else 0; lean = (-s * 3 if mood == 2 else 0); r = HX['brown'] if s < 0 else HX['teal']
            if mood == 1: Y = 1 if t else 0; blob(X + s * 9, 26 + Y, 2.6, 12, r, 4); blob(X + s * 9, 12 + Y, 3, 3.6, SK[2])
            blob(X, 45, 11, 12, r, 2.6); blob(X, 32 + d2 * .5, 3.6, 4, SK[2]); blob(X + lean, 23 + d2, 6.8, 7.8, HX['black'] if s < 0 else HX['black']); blob(X + lean, 29 + d2, 5, 3, SK[2]); blob(X + lean, 20.4 + d2, 3.6, 3.2, SK[2])
    if kind == 4:
        if mood == 1: arms(HX['teal'], SK[1])
        torso(HX['teal'], 16); blob(cx, 30 + dy * .7, 4.6, 5, SK[1]); [blob(hxx + 8.5 * math.cos(a), hy - 1 + 8.5 * math.sin(a), 2.5, 2.9, HX['brown']) for a in np.linspace(2.9, 6.5, 10)]; blob(hxx, hy, 8.4, 9.2, HX['brown']); blob(hxx, hy + 7, 5.5, 3.5, SK[1])
    bb = np.tile(BAY, (11, 12))[:h, :w]; im = np.zeros((h, w, 4), 'u1'); I = np.clip(np.floor(Lv + bb * .7), 0, 4).astype(int)
    for i, r in enumerate(rl): q = A_ & (R_ == i); im[q, :3] = r[I[q]]; im[q, 3] = 255
    from scipy import ndimage as ND; e = ND.binary_dilation(A_) & ~A_; im[e] = (10, 6, 16, 255); rim = A_ & ~np.roll(A_ | e, 1, 0); return im
def small(rows, pal): h = len(rows); w = max(map(len, rows)); im = np.zeros((h, w, 4), 'u1'); [im.__setitem__((y, x), pal[c] + (255,)) for y, r in enumerate(rows) for x, c in enumerate(r) if c in pal]; return im
def cone(w0, w1, h, skew, c):   # a beam, in dots
    w = int(w1 + abs(skew) + w0) + 4; gy, gx = np.mgrid[0:h, 0:w]; t = gy / h; cx = (w0 / 2 + 2 if skew >= 0 else w - w0 / 2 - 2) + skew * t; hw = (w0 + (w1 - w0) * t) / 2; e = np.clip(1 - np.abs(gx + .5 - cx) / hw, 0, 1); al = np.clip(e * 2.4, 0, 1) * (1 - t * .72) * 96; bb = np.tile(BAY, (h // 4 + 1, w // 4 + 1))[:h, :w]; o = np.zeros((h, w, 4), 'u1'); o[..., :3] = c; o[..., 3] = np.clip(np.floor(al / 16 + bb) * 16, 0, 255); return o
def ballpic(k):   # the mirror ball, a sixth of a turn at a time
    n = 21; gy, gx = np.mgrid[0:n, 0:n]; u, v = (gx + .5 - n / 2) / (n / 2 - .5), (gy + .5 - n / 2) / (n / 2 - .5); r = np.hypot(u, v); im = np.zeros((n, n, 4), 'u1'); m = r < 1; z = np.sqrt(np.clip(1 - r * r, 0, 1)); la = np.floor((np.arcsin(np.clip(v, -1, 1)) + 1.6) / .36); lo = np.floor((np.arctan2(u, z + 1e-6) + k * .09 + 3) / (.36)); h = np.sin(la * 37.1 + lo * 91.7) * 43758.5; h -= np.floor(h); l = 1.2 + h * 3.1 - (u * .5 + v) * 1.1; P_ = hx('141428 2c3050 565c86 8e9ac4 d2def6 ffffff'); im[m, :3] = P_[np.clip(np.floor(l[m]), 0, 5).astype(int)]; im[m, 3] = 255; e = (r >= 1) & (r < 1.10); im[e] = (12, 8, 22, 255); return im
def main():
    R = room(); SP = {}
    SP['pole'] = pole(); SP['bird'] = tube(sign(), (255, 226, 240), (255, 96, 170), (255, 60, 150)); SP['pink'] = tube(name('PINK', 3), (255, 232, 244), (255, 96, 170), (255, 50, 140)); SP['pelican'] = tube(name('PELICAN', 2), (226, 255, 252), (80, 220, 220), (40, 190, 210)); SP['refunds'] = tube(name('NO REFUNDS', 1), (255, 240, 180), (236, 150, 50), (240, 130, 30))
    for k in range(5):
        for m, n in ((0, 'a'), (1, 'b'), (1, 'c'), (2, 'd')): SP['reg%d%s' % (k, n)] = person(k, m, n == 'c')
    for i in range(4): SP['ball%d' % i] = ballpic(i)
    SP['beamp'] = cone(8, 74, 114, 86, (255, 120, 200)); SP['beamw'] = cone(8, 74, 114, -86, (200, 236, 255)); SP['beamt'] = cone(14, 92, 112, 0, (255, 240, 210))
    SP['lamp'] = small(['..KKKKKKK..', '..KgggggK..', '.KKKKKKKKK.', '.KdddggggK.', '.KddddgggK.', 'KdddddddggK', 'KKKKKKKKKKK', 'KWWWWWWWWWK', '.KWWWWWWWK.', '..KKKKKKK..'], {'K': (12, 8, 20), 'g': (84, 76, 104), 'd': (40, 34, 56), 'W': (255, 246, 226)})
    g = {'K': (16, 44, 26), 'g': (66, 168, 84), 'l': (150, 226, 130), 'd': (34, 104, 56)}; SP['bill0'] = small(['KKKKKKKKK', 'KgglllggK', 'KglldllgK', 'KgglllggK', 'KKKKKKKKK'], g); SP['bill1'] = small(['.KKK...', 'KgggKKK', 'KgllgggK', '.KKglllK', '...KKKK.'], g); SP['bill2'] = small(['.KK.', 'KggK', 'KglK', 'KldK', 'KglK', 'KggK', '.KK.'], g); SP['bill3'] = small(['....KKK', '.KKKgggK', 'KggglggK', 'KllgKKK.', '.KKKK...'], g)
    y = {'K': (70, 30, 12), 'y': (255, 236, 150), 'o': (255, 170, 60), 'w': (255, 255, 240)}; SP['bulb1'] = small(['.ooo.', 'oywyo', 'owwwo', 'oywyo', '.ooo.'], y); SP['bulb0'] = small(['.KKK.', 'KbbbK', 'KbbbK', 'KbbbK', '.KKK.'], {'K': (50, 22, 20), 'b': (110, 62, 40)})
    SP['cand0'] = small(['..y..', '.ywy.', '.ywy.', '..o..', 'KcccK', 'KcwcK', 'KoooK', 'KoooK', 'KoooK', '.KKK.'], {'K': (40, 16, 20), 'y': (255, 220, 110), 'w': (255, 255, 230), 'o': (226, 104, 40), 'c': (255, 178, 90)}); SP['cand1'] = small(['.y...', '.yy..', '.ywy.', '..o..', 'KcccK', 'KcwcK', 'KoooK', 'KoooK', 'KoooK', '.KKK.'], {'K': (40, 16, 20), 'y': (255, 220, 110), 'w': (255, 255, 230), 'o': (226, 104, 40), 'c': (255, 178, 90)})
    SP['star'] = small(['...K...', '..KyK..', 'KKKyKKK', 'KyyyyyK', '.KyyyK.', '.KyKyK.', 'KKK.KKK'], {'K': (60, 30, 10), 'y': (255, 226, 90)}); SP['glint'] = small(['..w..', '..w..', 'wwWww', '..w..', '..w..'], {'w': (255, 210, 240), 'W': (255, 255, 255)})
    SP['broom0'] = small(['KK..........', 'KbK.........', '.KbK........', '..KbK.......', '...KbK......', '....KbK.....', '.....KbKKK..', '......KyyyK.', '.....KyyoyyK', '....KyyoyyoK', '...KyoyyoyK.', '...KKyoyyK..', '.....KKKK...'], {'K': (24, 12, 16), 'b': (170, 104, 50), 'y': (240, 190, 80), 'o': (180, 120, 40)})
    SP['shade'] = np.zeros((9, 52, 4), 'u1'); gy, gx = np.mgrid[0:9, 0:52]; r = np.hypot((gx + .5 - 26) / 26., (gy + .5 - 4.5) / 4.5); bb = np.tile(BAY, (3, 13))[:9, :52]; SP['shade'][..., :3] = (20, 4, 18); SP['shade'][..., 3] = np.floor(np.clip(1.25 - r, 0, 1) * 6 + bb) * 30 * (r < 1)
    # two sheets: the room with the bits, and one a costume
    def pack(items, w, h, pad=1):
        at = {}; x = y = row = 0
        for n, i in sorted(items.items(), key=lambda q: -q[1].shape[0]):
            ih, iw = i.shape[:2]
            if x + iw + pad > w: x = 0; y += row; row = 0
            assert y + ih <= h, (n, y, ih); at[n] = (x, y, iw, ih); x += iw + pad; row = max(row, ih + pad)
        im = np.zeros((h, w, 4), 'u1')
        for n, (x, y, iw, ih) in at.items(): im[y:y + ih, x:x + iw] = items[n]
        return at, im
    def pal(im):   # 255 colours and nothing
        q = im.reshape(-1, 4).astype(np.uint32); k = q[:, 0] | q[:, 1] << 8 | q[:, 2] << 16 | q[:, 3] << 24; k[q[:, 3] == 0] = 0; u, inv = np.unique(k, return_inverse=True)
        if len(u) > 256 or u[0] != 0:   # the solid ones are brought down to what's left after the see-through ones
            so = q[:, 3] == 255; thin = np.unique(k[~so]); thin = thin[thin != 0]; P_ = Image.fromarray(q[so][:, :3].astype('u1')[None]).quantize(254 - len(thin), dither=Image.NONE); c = np.array(P_.getpalette(), np.uint32).reshape(-1, 3); u = np.r_[np.zeros(1, np.uint32), thin, c[:, 0] | c[:, 1] << 8 | c[:, 2] << 16 | np.uint32(255) << 24].astype(np.uint32)[:256]
            inv = np.zeros(len(k), int); inv[so] = np.array(P_).ravel().astype(int) + 1 + len(thin); inv[~so] = np.searchsorted(thin, k[~so]) + 1; inv[k == 0] = 0
        return np.r_[u, np.zeros(256 - len(u), u.dtype)].astype('<u4'), inv.reshape(im.shape[:2]).astype('u1')
    out = b'STG1'; G = np.load(HERE + '/../art/stagegirl.npz'); rooma = np.dstack([R, np.full((H, W), 255, 'u1')])
    def soft(im): im = im.copy(); im[..., 3] = np.where(im[..., 3] == 255, 255, (im[..., 3].astype(int) + 16) // 32 * 32).clip(0, 255); return im
    at, sheet = pack({n: soft(i) for n, i in SP.items()}, 512, 512); pl, ix = pal(rooma); out += struct.pack('<HH', W, H) + pl.tobytes() + ix.tobytes(); Image.fromarray(R).resize((W * 3, H * 3), 0).save('/tmp/plots/stroom.png'); Image.fromarray(sheet).save('/tmp/plots/stbits.png')
    used = max(y + h for x, y, w, h in at.values()); used = 256 if used <= 256 else 512; pl, ix = pal(sheet[:used]); out += struct.pack('<HHH', 512, used, len(at)) + pl.tobytes() + ix.tobytes()
    for n, (x, y, w, h) in at.items(): out += n.encode().ljust(8, b'\0') + struct.pack('<HHHH', x, y, w, h)
    names, cnt, cx, fy = list(G['names']), list(G['count']), int(G['cx']), int(G['fy']); out += struct.pack('<BB', len(names), 4) + bytes(cnt)
    for s in range(4):
        fr = G['suit%d' % s]; items, ofs = {}, []
        for i, f in enumerate(fr): a = f[..., 3] > 0; ys, xs = np.where(a); y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1; items['%d' % i] = f[y0:y1, x0:x1]; ofs.append((x0 - cx, y0 - fy))
        at, sheet = pack(items, 1024, 512); pl, ix = pal(sheet); out += pl.tobytes() + ix.tobytes()
        for i in range(len(fr)): x, y, w, h = at['%d' % i]; out += struct.pack('<HHHHhh', x, y, w, h, *ofs[i])
        print('costume', s, 'down to row', max(q[1] + q[3] for q in at.values()))
    open(ROOT + '/assets/stage.bin', 'wb').write(out); print('stage.bin', len(out))
main()

"""The people of San Ferro: every body, outfit, hairdo and handbag, built as low-poly skinned pieces on one small skeleton.
python3 tools/cast.py assets/cast.bin        (tools/cast_clips.py adds how they move, tools/cast_blend.py puts them in Blender)

A person is a few pieces: bottoms (legs, shoes), a top (torso, arms, hands), a head (face, hair or hat) and extras. RECIPES says which go together.
Units are metres before the game scales people up. Y up, facing +Z, their left is +X.
"""
import math, struct, sys, os
import numpy as np
BONES = ['hips', 'chest', 'head', 'uaL', 'faL', 'haL', 'uaR', 'faR', 'haR', 'thL', 'shL', 'ftL', 'thR', 'shR', 'ftR']
PARENT = [-1, 0, 1, 1, 3, 4, 1, 6, 7, 0, 9, 10, 0, 12, 13]
UPPER = [0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0]
SK, HAIR, TOP, TOP2, BOT, SHOE, ACC, ACC2, WHITE, BLACK, PALE, LIP = range(12)
def heads(sx=0.178, sy=1.372, hip=0.092):
    L = dict(ua=(sx, sy, -0.008), fa=(sx + 0.062, sy - 0.252, -0.004), ha=(sx + 0.112, sy - 0.492, 0.030), th=(hip, 0.90, 0.0), sh=(hip + 0.008, 0.49, 0.012), ft=(hip + 0.012, 0.085, -0.030))
    H = {'hips': (0, 0.94, 0), 'chest': (0, 1.14, 0), 'head': (0, 1.455, 0.004)}
    for k, v in L.items(): H[k + 'L'] = v; H[k + 'R'] = (-v[0], v[1], v[2])
    return {k: np.array(v, float) for k, v in H.items()}
BODY = {'M': heads(0.182), 'F': heads(0.150, 1.352, 0.088), 'B': heads(0.215, 1.372, 0.108), 'G': heads(0.176, 1.352, 0.106)}   # man, woman, big man, big woman
BID = {'M': 0, 'F': 1, 'B': 2, 'G': 3}
B = {n: i for i, n in enumerate(BONES)}
def W(a, b=None, k=1.0): return (B[a], B[b if b else a], k)
def mirW(w):
    f = lambda i: B[BONES[i][:-1] + ('R' if BONES[i][-1] == 'L' else 'L')] if BONES[i][-1] in 'LR' and i > 2 else i
    return (f(w[0]), f(w[1]), w[2])
V = lambda *a: np.array(a, float)
def unit(v): return v / max(1e-9, np.linalg.norm(v))
def sgnpow(c, p): return math.copysign(abs(c) ** p, c)

class R:
    """one cross-section: centre, half-width, depth to the front and to the back, who carries it"""
    def __init__(s, c, hw, zf, zb=None, w=None, sh=1.0, t=None, e=None, slot=None):
        s.c = V(*c); s.hw = hw; s.zf = zf; s.zb = zf if zb is None else zb; s.w = w; s.sh = sh; s.t = t; s.e = e; s.slot = slot
class Piece:
    def __init__(s, name, body='M'):
        s.name = name; s.body = body; s.J = BODY[body]; s.v = []; s.t = []; s.hv = []; s.ht = []
    def vert(s, p, w): s.v.append((V(*p), w)); return len(s.v) - 1
    def tri(s, a, b, c, slot, sh=1.0, d=0): s.t.append((a, b, c, slot, sh, d))
    def quad(s, a, b, c, d, slot, sh=1.0, dt=0): s.tri(a, b, c, slot, sh, dt); s.tri(a, c, d, slot, sh, dt)
    def _pts(s, r, n, e, ph, T):
        f = unit(V(0, 0, 1) - T * T[2]) if abs(T[2]) < 0.95 else unit(V(0, 1, 0) - T * T[1]); sd = np.cross(T, f); out = []; ee = r.e or e
        for j in range(n):
            a = (j + ph) * 2 * math.pi / n; x = sgnpow(math.sin(a), 2 / ee); z = sgnpow(math.cos(a), 2 / ee)
            out.append((r.c + sd * (x * r.hw) + f * (z * (r.zf if z > 0 else r.zb)), unit(sd * (math.sin(a) / max(r.hw, .01)) + f * (math.cos(a) / max(r.zf if z > 0 else r.zb, .01)))))
        return out
    def loft(s, rings, n, slot, e=2.3, ph=0.0, cap=(False, True), hull=True, hn=None, paint=None, d=0, mod=None, grow=1.0):
        """rings bottom to top. paint(k, j) -> (slot, shade), or None to leave that face out"""
        T = []
        for i, r in enumerate(rings):
            a = rings[max(0, i - 1)].c; b = rings[min(len(rings) - 1, i + 1)].c; T.append(unit(r.t if r.t is not None else (b - a)))
        idx = []
        for k, r in enumerate(rings):
            row = []
            for j, (p, _) in enumerate(s._pts(r, n, e, ph, T[k])):
                if mod: p = mod(k, j, p)
                row.append(s.vert(p, r.w))
            idx.append(row)
        for k in range(len(rings) - 1):
            for j in range(n):
                c = (rings[k].slot if rings[k].slot is not None else slot, rings[k].sh)
                if paint:
                    q = paint(k, j)
                    if q is None: continue
                    if q is not True: c = (q[0] if q[0] is not None else c[0], q[1])
                a, b = idx[k], idx[k + 1]; s.quad(a[j], a[(j + 1) % n], b[(j + 1) % n], b[j], c[0], c[1], d)
        if cap[1]:
            top = idx[-1]; c = (rings[-1].slot if rings[-1].slot is not None else slot, rings[-1].sh)
            for j in range(1, n - 1): s.tri(top[0], top[j], top[j + 1], c[0], c[1], d)
        if cap[0]:
            lo = idx[0]
            for j in range(1, n - 1): s.tri(lo[0], lo[j + 1], lo[j], rings[0].slot if rings[0].slot is not None else slot, rings[0].sh * 0.8, d)
        if hull:
            m = hn or n; hi = []; keep = list(range(len(rings)))
            if mod is None:
                go = True
                while go and len(keep) > 2:   # an outline doesn't need every ring
                    go = False
                    for q in range(1, len(keep) - 1):
                        a, r, b = rings[keep[q - 1]], rings[keep[q]], rings[keep[q + 1]]; L = np.linalg.norm(b.c - a.c); u = np.linalg.norm(r.c - a.c) / max(1e-6, L)
                        if L > 1e-3 and max(abs(a.hw + (b.hw - a.hw) * u - r.hw), abs(a.zf + (b.zf - a.zf) * u - r.zf), abs(a.zb + (b.zb - a.zb) * u - r.zb)) < 0.013 and np.linalg.norm(a.c + (b.c - a.c) * u - r.c) < 0.020 and len({a.w[:2], r.w[:2], b.w[:2]}) < 3 and r.w[2] > 0.99: keep.pop(q); go = True; break
            for k in keep:
                r = rings[k]
                row = []
                ax = T[k] * (1.0 if k == len(rings) - 1 else -1.0 if k == 0 else 0.0)
                pts = s._pts(r, m, e, ph if m == n else 0, T[k]); g = 1.0 if m == n else 1 / math.cos(math.pi / m) * math.cos(math.pi / n)
                for j, (p, nn) in enumerate(pts):
                    if mod and m == n: p = mod(k, j, p)
                    p = r.c + (p - r.c) * g * grow; s.hv.append((p, unit(nn + ax * 0.8), r.w)); row.append(len(s.hv) - 1)
                hi.append(row)
            for k in range(len(hi) - 1):
                for j in range(m): a, b = hi[k], hi[k + 1]; s.ht += [(a[j], a[(j + 1) % m], b[(j + 1) % m]), (a[j], b[(j + 1) % m], b[j])]
            for j in range(1, m - 1): s.ht.append((hi[-1][0], hi[-1][j], hi[-1][j + 1]))
        return idx
    def mark(s): return len(s.v), len(s.t), len(s.hv), len(s.ht)
    def mirror(s, m):
        """copy everything built since m to the other side"""
        a, b, c, d = m; o = len(s.v) - a; ho = len(s.hv) - c; f = V(-1, 1, 1)
        for p, w in list(s.v[a:]): s.v.append((p * f, mirW(w)))
        for i, j, k, sl, sh, dt in list(s.t[b:]): s.t.append((i + o, k + o, j + o, sl, sh, dt))
        for p, n, w in list(s.hv[c:]): s.hv.append((p * f, n * f, mirW(w)))
        for i, j, k in list(s.ht[d:]): s.ht.append((i + ho, k + ho, j + ho))
    def patch(s, pts, w, slot, sh=1.0, d=1):
        """a loose polygon (counter-clockwise from outside)"""
        i = [s.vert(p, w) for p in pts]
        for k in range(1, len(i) - 1): s.tri(i[0], i[k], i[k + 1], slot, sh, d)
    def box(s, c, h, w, slot, sh=1.0, d=0, hull=True, rot=None, top=None):
        c = V(*c); X = [V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)] if rot is None else [rot[:, i] for i in range(3)]
        P = [c + X[0] * h[0] * sx + X[1] * h[1] * sy + X[2] * h[2] * sz for sy in (-1, 1) for sz in (1, -1) for sx in (-1, 1)]
        i = [s.vert(p, w) for p in P]   # 0 l f,1 r f,2 l b,3 r b, +4 top
        t = slot if top is None else top
        for q, sl, k in (((0, 1, 5, 4), slot, 1), ((3, 2, 6, 7), slot, 1), ((1, 3, 7, 5), slot, 1), ((2, 0, 4, 6), slot, 1), ((4, 5, 7, 6), t, 1.0), ((2, 3, 1, 0), slot, 0.8)): s.quad(*[i[x] for x in q], sl, sh * k, d)
        if hull:
            o = len(s.hv); s.hv += [(p, unit(p - c), w) for p in P]
            for q in ((0, 1, 5, 4), (3, 2, 6, 7), (1, 3, 7, 5), (2, 0, 4, 6), (4, 5, 7, 6)): s.ht += [(o + q[0], o + q[1], o + q[2]), (o + q[0], o + q[2], o + q[3])]
    def tube(s, pts, rad, w, slot, n=4, sh=1.0, d=0, hull=True):
        s.loft([R(p, r if np.isscalar(r) else r[0], r if np.isscalar(r) else r[1], w=q, sh=sh) for p, r, q in zip(pts, rad, w)], n, slot, e=2, ph=0.5, cap=(True, True), hull=hull, d=d)

# ------------------------------------------------------------------------------------------------------------------ limbs
def lerp(a, b, t): return a + (b - a) * t
def arm(p, sleeve, slot=TOP, fat=1.0, loose=0.0, cuff=None, stripe=None, glove=False, sh=1.0):
    """left arm and its mirror image. sleeve: 0 bare from the shoulder, 1 short sleeve, 2 to the wrist, 3 pushed up to the elbow"""
    J = p.J; m = p.mark(); ua, fa, ha = J['uaL'], J['faL'], J['haL']; f = fat
    at = lambda t: ua + (fa - ua) * t; af = lambda t: fa + (ha - fa) * t
    L = loose; n = 5
    def shoulder(r, sl, sh_):   # rings run up the arm so faces point out; the last one is buried in the torso
        g = 0.45 + 0.55 * f; return [R(ua + V(0.016, -0.034, 0), (0.062 + r * 0.8) * g, (0.068 + r * 0.8) * g, w=W('uaL', 'chest', 0.85), slot=sl, sh=sh_), R(ua + V(-0.024, 0.008, 0), (0.046 + r * 0.6) * g, (0.058 + r * 0.6) * g, w=W('chest', 'uaL', 0.7), slot=sl, sh=sh_, t=unit(V(-0.80, 0.60, 0)))]
    fore = lambda r, sl, sh_: [R(af(0.93), (0.034 + r * 1.2) * f, (0.038 + r * 1.2) * f, w=W('faL'), slot=sl, sh=sh_), R(fa + V(0.004, -0.02, 0), (0.046 + r) * f, (0.050 + r) * f, w=W('uaL', 'faL', 0.5), slot=sl, sh=sh_)]
    if sleeve == 2: rings = fore(L, slot, sh) + shoulder(L, slot, sh)
    elif sleeve == 3: rings = fore(0, SK, 1.0)[:1] + [R(af(0.14), (0.056 + L) * f, (0.060 + L) * f, w=W('faL'), slot=slot, sh=sh * 0.9)] + shoulder(L, slot, sh)
    elif sleeve == 1: rings = fore(0, SK, 1.0) + [R(at(0.57), 0.050 * f, 0.054 * f, w=W('uaL'), slot=SK, sh=0.80), R(at(0.56), (0.066 + L) * f, (0.071 + L) * f, w=W('uaL'), slot=slot, sh=sh)] + shoulder(L + 0.006, slot, sh)
    else: rings = fore(0, SK, 1.0) + shoulder(-0.004, SK, 1.0)
    def paint(k, j):
        r = rings[k]; sl, q = r.slot, r.sh
        if stripe is not None and sleeve == 2 and j in (1,) : return (stripe, 1.0)      # a stripe down the outside of the sleeve: reads from above
        if cuff is not None and k == 0 and sleeve == 2: pass
        return (sl, q * (0.90 if j in (3,) else 1.0))
    p.loft(rings, n, slot, e=2.1, ph=0.0, cap=(False, False), hn=5, paint=paint)
    if cuff is not None: p.loft([R(af(0.99), 0.043 * f + L, 0.047 * f + L, w=W('faL')), R(af(0.86), 0.045 * f + L, 0.049 * f + L, w=W('faL'))], 6, cuff, e=2.1, cap=(False, False), hull=False, d=1)
    dn = unit(ha - fa); g = 1.12 * (0.5 + 0.5 * f); sl = BLACK if glove else SK
    p.loft([R(ha + dn * 0.125 + V(0, 0, 0.018), 0.022 * g, 0.036 * g, w=W('haL')), R(ha + dn * 0.045 + V(0, 0, 0.008), 0.031 * g, 0.045 * g, w=W('haL')), R(ha - dn * 0.012, 0.028 * g, 0.034 * g, w=W('haL'))], 4, sl, e=2.6, ph=0.5, cap=(True, False), hn=4)
    p.mirror(m)
def leg(p, style='straight', slot=BOT, shoe='sneaker', fat=1.0, sh=1.0, cut=None, shin=False):
    """left leg, shoe, mirror. styles: slim straight baggy flare shorts bare"""
    J = p.J; m = p.mark(); th, kn, ft = J['thL'], J['shL'], J['ftL']; f = fat; n = 6
    up = lambda t: th + (kn - th) * t; lo = lambda t: kn + (ft - kn) * t
    k = {'slim': (0, 0, -0.006), 'straight': (0.004, 0.004, 0.012), 'baggy': (0.014, 0.020, 0.030), 'flare': (0, -0.002, 0.042), 'shorts': (0.012, 0.024, 0), 'bare': (0, 0, 0)}[style]
    skin = style == 'bare'; s1 = SK if skin else slot
    T = lambda q: [R(up(0.98), (0.060 + k[1]) * f, (0.066 + k[1]) * f, w=W('thL', 'shL', 0.5), slot=s1, sh=sh), R(up(0.45), (0.078 + k[0]) * f, (0.086 + k[0]) * f, w=W('thL'), slot=s1, sh=sh), R(up(0.03), (0.088 + k[0]) * f, (0.098 + k[0]) * f, w=W('thL', 'hips', 0.6), slot=s1, sh=sh * 0.92)]
    if style in ('bare', 'shorts'):
        low = [R(lo(0.93), 0.038, 0.043, w=W('shL'), slot=SK), R(lo(0.36) + V(0, 0, -0.012), 0.054 * f, 0.062 * f, w=W('shL'), slot=SK)]
        if style == 'bare': r = low + T(0)
        else: r = low + [R(up(0.90), 0.056 * f, 0.062 * f, w=W('thL', 'shL', 0.6), slot=SK, sh=0.84), R(up(0.86), (0.060 + k[1]) * f, (0.066 + k[1]) * f, w=W('thL', 'shL', 0.75), slot=slot, sh=sh)] + T(0)[1:]
    else: r = [R(lo(0.985), 0.050 * (0.6 + 0.4 * f) + k[2], 0.056 * (0.6 + 0.4 * f) + k[2], w=W('shL'), slot=slot, sh=sh * 0.94), R(lo(0.36) + V(0, 0, -0.010), (0.054 + k[1] * 0.7) * f, (0.062 + k[1] * 0.7) * f, w=W('shL'), slot=slot, sh=sh)] + T(0)
    if shin: r = r[:3]   # under a long skirt there's only a shin to see
    p.loft(r, n, slot, e=2.2, cap=(False, False), hn=5, paint=lambda k_, j: (r[k_].slot, r[k_].sh * (0.84 if j in (4,) else 1.0)))   # inside of the leg sits in shade
    foot(p, shoe); p.mirror(m)
def foot(p, kind='sneaker'):
    ft = p.J['ftL']; x = ft[0]; w = W('ftL'); g = 1.0
    if kind == 'bare': g, sl, so = 0.86, SK, SK
    else: sl, so = SHOE, PALE if kind in ('sneaker', 'chunky') else BLACK
    if kind == 'chunky': g = 1.12
    if kind == 'heel':
        p.loft([R((x, 0.004, 0.105), 0.034, 0.045, 0.040, w=w), R((x, 0.030, 0.090), 0.038, 0.052, 0.050, w=w), R((x, 0.095, 0.004), 0.034, 0.050, 0.036, w=w), R((x, 0.135, -0.028), 0.034, 0.036, 0.034, w=w)], 6, SHOE, cap=(False, True), hn=5)
        p.loft([R((x, 0.0, -0.052), 0.010, 0.012, w=w), R((x, 0.075, -0.044), 0.020, 0.024, w=w)], 4, SHOE, cap=(False, False), hull=False, d=1); return
    if kind == 'sandal':
        p.loft([R((x, 0.002, 0.030), 0.050, 0.124, 0.088, w=w), R((x, 0.030, 0.030), 0.050, 0.124, 0.088, w=w)], 6, SHOE, cap=(False, True), hn=5); g = 0.84; sl = WHITE; so = WHITE
    hi = {'boot': 0.27, 'combat': 0.21}.get(kind, 0.118)
    r = [R((x, 0.0 if kind != 'sandal' else 0.028, 0.032), 0.050 * g, 0.128 * g, 0.088 * g, w=w, slot=so), R((x, 0.040, 0.030), 0.050 * g, 0.122 * g, 0.086 * g, w=w, slot=sl, sh=1.04)]
    if hi > 0.2: r += [R((x, 0.120, -0.022), 0.050, 0.060, 0.056, w=W('ftL', 'shL', 0.6), slot=sl), R((x, hi, -0.022), 0.060, 0.068, 0.066, w=W('shL'), slot=sl)]
    else: r += [R((x, hi, -0.024), 0.040 * g, 0.046 * g, 0.044 * g, w=w, slot=sl)]
    p.loft(r, 6, sl, e=2.4, cap=(False, True), hn=5)
def hipsBlock(p, slot=BOT, hw=0.150, zf=0.100, zb=0.118, sh=1.0, low=0.795):
    p.loft([R((0, low, 0), hw * 0.62, zf * 0.72, zb * 0.75, w=W('hips'), sh=sh * 0.8), R((0, low + 0.06, -0.004), hw * 1.06, zf * 1.0, zb * 1.03, w=W('hips'), sh=sh), R((0, 0.965, 0), hw * 0.96, zf, zb * 0.92, w=W('hips', 'chest', 0.75), sh=sh)], 8, slot, e=2.5, cap=(True, False), hn=6)
def torso(p, rows, slot=TOP, n=8, e=2.6, paint=None, cap=True, hn=8, d=0):
    """rows: (y, half width, front, back[, slot, shade]). Carried by the hips at the bottom, by the chest from the ribs up"""
    r = []
    for q in rows:
        y, hw, zf, zb = q[:4]; k = min(1, max(0, (y - 0.93) / 0.20)); w = W('hips') if k <= 0 else W('chest') if k >= 1 else W('chest', 'hips', k)
        r.append(R((0, y, 0), hw, zf, zb, w=w, slot=q[4] if len(q) > 4 and q[4] is not None else slot, sh=q[5] if len(q) > 5 else 1.0, t=V(0, 1, 0)))
    return p.loft(r, n, slot, e=e, cap=(False, cap), hn=min(hn, 6), paint=paint, d=d)
def neck(p, slot=SK): p.loft([R((0, 1.375, -0.012), 0.054, 0.052, w=W('chest')), R((0, 1.505, 0.012), 0.047, 0.050, w=W('head'), sh=0.80)], 5, slot, e=2, cap=(False, False), hull=False)

# ------------------------------------------------------------------------------------------------------------------ bottoms
P = {}
KIND = ['']
def piece(name, body):
    def deco(f):
        for b in body: p = Piece(name, b); f(p, b); assert KIND[0] + name + '.' + b not in P, name; P[KIND[0] + name + '.' + b] = p
        return f
    return deco
KIND[0] = 'b_'
HW = {'M': 0.146, 'F': 0.150, 'B': 0.186, 'G': 0.196}; FAT = {'M': 1.0, 'F': 0.95, 'B': 1.22, 'G': 1.24}; ZF = {'M': 0.098, 'F': 0.094, 'B': 0.140, 'G': 0.118}; ZB = {'M': 0.112, 'F': 0.126, 'B': 0.135, 'G': 0.158}
def bottoms(name, body, style, shoe, slot=BOT, belt=None, sh=1.0):
    @piece(name, body)
    def f(p, b):
        hipsBlock(p, SK if style == 'bare' else slot, HW[b], ZF[b], ZB[b], sh); leg(p, style, slot, shoe, FAT[b], sh)
        if belt is not None: p.loft([R((0, 0.925, 0), HW[b] * 1.05, ZF[b] * 1.06, ZB[b] * 1.02, w=W('hips')), R((0, 0.968, 0), HW[b] * 1.03, ZF[b] * 1.06, ZB[b] * 0.98, w=W('hips', 'chest', 0.75))], 8, belt, e=2.5, cap=(False, False), hull=False, d=1)
bottoms('jeans', 'MFBG', 'straight', 'sneaker'); bottoms('slim', 'MFG', 'slim', 'chunky'); bottoms('baggy', 'MB', 'baggy', 'chunky'); bottoms('smart', 'MB', 'straight', 'shoe', belt=BLACK)
bottoms('flare', 'FG', 'flare', 'shoe'); bottoms('shorts', 'MFB', 'shorts', 'sneaker'); bottoms('sandals', 'MB', 'shorts', 'sandal'); bottoms('bare', 'MB', 'bare', 'chunky'); bottoms('cargo', 'M', 'baggy', 'combat', belt=BLACK); bottoms('boots', 'F', 'slim', 'boot')
bottoms('leggings', 'FG', 'slim', 'chunky')
def skirt(name, body, rows, shoe='shoe', legs='bare', n=8, wob=0.0, extra=None):
    @piece(name, body)
    def f(p, b):
        k = HW[b] / 0.150; hipsBlock(p, BOT, HW[b], ZF[b], ZB[b]); leg(p, legs, ACC2 if legs != 'bare' else BOT, shoe, FAT[b], shin=rows[0][0] < 0.3)
        r = []
        for y, hw, zf, zb, *q in rows:   # the hem swings with the knees, the waist with the hips
            t = min(1, max(0, (0.86 - y) / 0.36)); r.append(R((0, y, 0), hw * k, zf * k, zb * k, w=W('hips'), slot=q[0] if q else BOT, sh=q[1] if len(q) > 1 else 1.0, t=V(0, 1, 0)))
        idx = p.loft(r, n, BOT, e=2.2, cap=(False, False), hn=n)
        for rr, ys in ((idx, [q[0] for q in rows]),):   # hem follows whichever leg is nearest
            for row, y in zip(rr, ys):
                t = min(0.86, max(0, (0.86 - y) / 0.42))
                for i in row:
                    q, _ = p.v[i]
                    if t > 0.02 and abs(q[0]) > 0.02: p.v[i] = (q, W('thL' if q[0] > 0 else 'thR', 'hips', t))
        for i in range(len(p.hv)):
            q, nn, w = p.hv[i]; t = min(0.86, max(0, (0.86 - q[1]) / 0.42))
            if w == W('hips') and t > 0.02 and abs(q[0]) > 0.10 * k: p.hv[i] = (q, nn, W('thL' if q[0] > 0 else 'thR', 'hips', t))
        if extra: extra(p, k)
skirt('mini', 'FG', [(0.66, 0.190, 0.160, 0.172), (0.80, 0.180, 0.135, 0.158), (0.965, 0.146, 0.100, 0.112)], 'heel')
skirt('pencil', 'FG', [(0.50, 0.148, 0.122, 0.128), (0.70, 0.176, 0.128, 0.146), (0.86, 0.172, 0.118, 0.142), (0.965, 0.142, 0.100, 0.110)], 'heel')
skirt('pleat', 'FG', [(0.52, 0.262, 0.235, 0.245), (0.74, 0.205, 0.165, 0.178), (0.965, 0.142, 0.100, 0.110)], 'shoe', n=10)
skirt('gown', 'FG', [(0.05, 0.310, 0.290, 0.340), (0.40, 0.226, 0.205, 0.225), (0.80, 0.186, 0.140, 0.168), (0.965, 0.140, 0.100, 0.110)], 'heel')
skirt('long', 'FG', [(0.16, 0.262, 0.250, 0.250), (0.56, 0.222, 0.200, 0.200), (0.965, 0.148, 0.104, 0.116)], 'shoe')
skirt('tutu', 'F', [(0.735, 0.310, 0.285, 0.295, BOT, 0.92), (0.795, 0.300, 0.270, 0.282, BOT, 1.12), (0.905, 0.165, 0.120, 0.135), (0.965, 0.142, 0.100, 0.110)], 'combat', legs='slim', n=10)

# ------------------------------------------------------------------------------------------------------------------ tops
KIND[0] = 't_'
TM = [(0.875, 0.158, 0.106, 0.120), (1.06, 0.157, 0.114, 0.104), (1.27, 0.196, 0.132, 0.126), (1.372, 0.168, 0.100, 0.116), (1.430, 0.082, 0.060, 0.078)]
TF = [(0.900, 0.150, 0.100, 0.120), (1.045, 0.124, 0.092, 0.095), (1.235, 0.158, 0.148, 0.106), (1.335, 0.146, 0.098, 0.102), (1.408, 0.070, 0.052, 0.068)]
TB = [(0.850, 0.204, 0.158, 0.142), (1.01, 0.220, 0.224, 0.138), (1.24, 0.226, 0.166, 0.142), (1.365, 0.200, 0.112, 0.128), (1.432, 0.090, 0.064, 0.084)]
TG = [(0.880, 0.198, 0.128, 0.158), (1.035, 0.166, 0.130, 0.121), (1.235, 0.196, 0.194, 0.124), (1.335, 0.172, 0.118, 0.116), (1.408, 0.076, 0.056, 0.072)]
ROWS = {'M': TM, 'F': TF, 'B': TB, 'G': TG}; AF = {'M': 1.0, 'F': 0.86, 'B': 1.20, 'G': 1.10}
def grown(rows, g, drop=0.0, **kw): return [(y - (drop if i == 0 else 0), hw + g, zf + g, zb + g) + tuple(kw.get('more', {}).get(i, ())) for i, (y, hw, zf, zb) in enumerate(rows)]
def front(p, b, x0, x1, y0, y1, slot, sh=1.0, g=0.0, zadd=0.004, d=1, taper=1.0, back=False):
    """a flat shape laid on the chest: prints, ties, pockets, an open jacket"""
    rows = ROWS[b]; ys = [r[0] for r in rows]
    def z(x, y):
        y = min(max(y, ys[0]), ys[-1]); hw = np.interp(y, ys, [r[1] for r in rows]) + g; zf = np.interp(y, ys, [r[3 if back else 2] for r in rows]) + g
        a = math.pi / 4; X = hw * math.sin(a) ** (2 / 2.6); Z = zf * math.cos(a) ** (2 / 2.6); x = abs(x)
        return (zf + (Z - zf) * x / X if x < X else Z * max(0, (hw - x) / max(1e-6, hw - X))) + zadd
    def wt(y): k = min(1, max(0, (y - 0.93) / 0.20)); return W('hips') if k <= 0 else W('chest') if k >= 1 else W('chest', 'hips', k)
    s = -1 if back else 1; cuts = sorted(set([x0, x1] + ([0.0] if x0 < 0 < x1 else [])))
    lv = sorted(set([y0, y1] + [y for y in ys if y0 + 0.02 < y < y1 - 0.02]))
    for ya, yb in zip(lv, lv[1:]):
        ka = lerp(1, taper, (ya - y0) / (y1 - y0)); kb = lerp(1, taper, (yb - y0) / (y1 - y0))
        for a, c in zip(cuts, cuts[1:]):
            q = [(a * ka, ya), (c * ka, ya), (c * kb, yb), (a * kb, yb)]; pts = [(s * x, y, s * z(x, y)) for x, y in q]; i = [p.vert(v, wt(v[1])) for v in pts]; p.quad(*i, slot, sh, d)
def collar(p, b, slot, r=0.012, h=0.04, sh=1.1, d=1):
    y, hw, zf, zb = ROWS[b][-1]; p.loft([R((0, y - 0.030, 0), hw + r + 0.018, zf + r + 0.018, zb + r + 0.012, w=W('chest')), R((0, y + h * 0.5, -0.004), hw * 0.86 + r, zf * 0.9 + r, zb * 0.92 + r, w=W('chest'), sh=sh)], 8, slot, sh and 2.2, cap=(False, False), hull=False, d=d)
def top(name, body, build):
    @piece(name, body)
    def f(p, b): build(p, b); neck(p)
def tee(p, b, sleeve=1, slot=TOP, g=0.0, **k): torso(p, grown(ROWS[b], g), slot); arm(p, sleeve, slot, AF[b], k.get('loose', 0.0) + g * 0.5, k.get('cuff'), k.get('stripe'), k.get('glove', False)); front(p, b, -0.052, 0.052, ROWS[b][-1][0] - 0.052, ROWS[b][-1][0] + 0.002, SK, 0.94, g, 0.006, 1, 0.8)
def t_tee(p, b): tee(p, b); front(p, b, -0.075, 0.075, 1.155, 1.285, TOP2, 1.0, 0, 0.006)
def t_striped(p, b):
    r = ROWS[b]; q = []; ys = np.linspace(r[0][0], r[-2][0], 8)
    for i, y in enumerate(ys): q.append((y, *[np.interp(y, [a[0] for a in r], [a[c] for a in r]) for c in (1, 2, 3)], TOP2 if i % 2 else TOP, 1.0))
    torso(p, q + [r[-1] + (TOP, 1.0)], TOP); arm(p, 1, TOP, AF[b])
def t_long(p, b): tee(p, b, 2, loose=0.004)
def t_tank(p, b): torso(p, ROWS[b][:-2] + [(ROWS[b][-2][0], ROWS[b][-2][1] * 0.92, ROWS[b][-2][2], ROWS[b][-2][3], SK, 1.0), ROWS[b][-1] + (SK, 1.0)], TOP, paint=None); arm(p, 0, TOP, AF[b]); [front(p, b, a, c, 1.30 if b != 'F' else 1.27, 1.425 if b != 'F' else 1.40, TOP, 1, 0.004, 0.006, 0, 0.55, back=k) for a, c in ((-0.105, -0.055), (0.055, 0.105)) for k in (False, True)]
def t_hoodie(p, b):
    tee(p, b, 2, g=0.016, loose=0.010); y = ROWS[b][-1][0]
    p.loft([R((0, y - 0.085, -0.075), 0.105, 0.060, 0.075, w=W('chest'), sh=0.9), R((0, y + 0.010, -0.052), 0.118, 0.105, 0.088, w=W('chest'), sh=0.82), R((0, y + 0.034, -0.040), 0.082, 0.075, 0.058, w=W('chest'), sh=0.55)], 8, TOP, e=2.2, cap=(False, True), hn=6)
    front(p, b, -0.105, 0.105, 0.945, 1.045, TOP, 0.78, 0.016, 0.005); [front(p, b, x - 0.008, x + 0.008, 1.20, 1.36, WHITE, 1, 0.016, 0.008) for x in (-0.040, 0.040)]
def t_track(p, b):   # track top: a stripe down each sleeve and across the shoulders
    tee(p, b, 2, g=0.010, loose=0.006, stripe=TOP2); front(p, b, -0.010, 0.010, 0.89, 1.40, WHITE, 1, 0.010, 0.006); collar(p, b, TOP2)
    y, hw, zf, zb = ROWS[b][-3]; torso(p, [(y - 0.045, hw + 0.013, zf + 0.013, zb + 0.013), (y + 0.010, hw + 0.012, zf + 0.012, zb + 0.013)], TOP2, cap=False, hn=6, d=1)
def t_jacket(p, b, slot=TOP):   # open jacket over a tee
    torso(p, grown(ROWS[b], 0.016), slot, paint=None); arm(p, 2, slot, AF[b], 0.010); front(p, b, -0.056, 0.056, ROWS[b][0][0], 1.40, TOP2, 1.0, 0.016, 0.005, 0, 0.9); collar(p, b, slot, 0.018, 0.05, 1.12, 0)
def t_suit(p, b):
    torso(p, grown(ROWS[b], 0.012, 0.055), TOP); arm(p, 2, TOP, AF[b], 0.007, cuff=WHITE); y = ROWS[b][-1][0]
    front(p, b, -0.020, 0.020, 1.03, y - 0.005, WHITE, 1, 0.012, 0.006, 1, 3.4); front(p, b, -0.013, 0.013, 1.05, y - 0.02, ACC, 1, 0.012, 0.010, 1, 1.5)
    for s in (-1, 1): front(p, b, min(s * 0.026, s * 0.060), max(s * 0.026, s * 0.060), 1.05, y - 0.020, TOP, 1.22, 0.012, 0.012, 1, 1.35)
    collar(p, b, WHITE, 0.0, 0.05, 1.0)
def t_vest(p, b):   # the vest. Everybody south of Markup Street has one
    y = ROWS[b][-1][0]; r = grown(ROWS[b], 0.026); torso(p, r, TOP); arm(p, 2, TOP2, AF[b], 0.004); front(p, b, -0.030, 0.030, 0.90, y - 0.02, TOP2, 1, 0.026, 0.005, 1, 1.7); collar(p, b, TOP, 0.022, 0.07, 1.15, 0)
    for q in (1.03, 1.17): yy = [np.interp(q, [a[0] for a in r], [a[c] for a in r]) for c in (1, 2, 3)]; torso(p, [(q - 0.010, yy[0] + 0.003, yy[1] + 0.003, yy[2] + 0.003), (q + 0.010, yy[0] + 0.003, yy[1] + 0.003, yy[2] + 0.003)], TOP, cap=False, hn=6, d=1, paint=lambda k, j: (TOP, 0.70))
    front(p, b, 0.050, 0.095, 1.20, 1.245, WHITE, 1, 0.026, 0.008)
def t_puffer(p, b):   # a coat made of tyres
    r = grown(ROWS[b], 0.030); ys = np.linspace(r[0][0], r[-2][0], 6); q = []
    for i, y in enumerate(ys):
        v = [np.interp(y, [a[0] for a in r], [a[c] for a in r]) for c in (1, 2, 3)]
        q += [(y, v[0] - 0.012, v[1] - 0.012, v[2] - 0.012, TOP, 0.82), (min(y + 0.045, r[-2][0] + 0.02), v[0] + 0.010, v[1] + 0.012, v[2] + 0.012, TOP, 1.06)] if i < 5 else [(y, v[0], v[1], v[2], TOP, 1.0)]
    torso(p, q + [(r[-1][0], 0.092, 0.080, 0.094, TOP, 1.0)], TOP, hn=6); arm(p, 2, TOP, AF[b], 0.022); collar(p, b, TOP2, 0.030, 0.08, 1.0, 0)
def t_loud(p, b):   # a shirt with a holiday on it
    tee(p, b, 1, g=0.008, loose=0.010); rnd = np.random.RandomState(5); y = ROWS[b][-1][0]
    for bk in (False, True):
        for i in range(9):
            x = [-0.115, -0.055, 0.01, 0.075, 0.12, -0.09, 0.045, -0.02, 0.10][i]; yy = [0.95, 1.05, 0.98, 1.07, 0.97, 1.19, 1.16, 1.27, 1.27][i]; k = 0.024 + 0.008 * (i % 3); front(p, b, x - k, x + k, yy - k * 0.8, yy + k * 0.8, [ACC, WHITE, ACC2][i % 3], 1, 0.008, 0.005, 1, 0.55, bk)
    for s in (-1, 1): front(p, b, min(s * 0.014, s * 0.060), max(s * 0.014, s * 0.060), y - 0.085, y - 0.004, TOP, 1.2, 0.008, 0.012, 1, 1.0)
def t_flannel(p, b):
    r = grown(ROWS[b], 0.012); ys = np.linspace(r[0][0], r[-2][0], 7); q = [(y, *[np.interp(y, [a[0] for a in r], [a[c] for a in r]) for c in (1, 2, 3)]) for y in ys]
    torso(p, q + [r[-1]], TOP, paint=lambda k, j: (TOP, 1.12 if (k + j) & 1 else 0.70)); arm(p, 3, TOP, AF[b], 0.010); front(p, b, -0.040, 0.040, r[0][0], 1.40, TOP2, 1, 0.012, 0.006, 0, 0.9); collar(p, b, TOP, 0.014, 0.05, 1.15, 0)
def t_hiviz(p, b):
    r = grown(ROWS[b], 0.018); torso(p, r, TOP, paint=lambda k, j: (WHITE, 1.05) if k in (1,) else (TOP, 1.0)); arm(p, 1, TOP2, AF[b], 0.004)
    for bk in (False, True):
        for s in (-1, 1): front(p, b, min(s * 0.070, s * 0.108), max(s * 0.070, s * 0.108), 1.12, 1.40, WHITE, 1, 0.018, 0.006, 1, 0.85, bk)
    front(p, b, -0.030, 0.030, 1.16, 1.41, TOP2, 1, 0.018, 0.005, 1, 1.4)
def t_leather(p, b):   # a vest and not a lot else
    torso(p, [q + (SK, 1.0) for q in ROWS[b]], SK); arm(p, 0, TOP, AF[b] * 1.12); r = grown(ROWS[b], 0.014); idx = None
    torso(p, r[:-1] + [(r[-1][0] - 0.01, 0.112, 0.070, 0.094)], TOP, cap=False, paint=lambda k, j: None if j in (0, 7) else (TOP, 1.0)); front(p, b, -0.090, 0.090, 1.20, 1.225, TOP, 1.0, 0.002, 0.004); front(p, b, -0.022, 0.022, 1.19, 1.235, PALE, 1.1, 0.002, 0.008)
    front(p, b, -0.070, 0.070, 1.225, 1.33, SK, 0.80, 0.0, 0.004, 1, 0.6)   # chest hair, of course
def t_nude(p, b): torso(p, [q + (SK, 1.0) for q in ROWS[b]], SK); arm(p, 0, TOP, AF[b]); [front(p, b, x - 0.012, x + 0.012, 1.245, 1.265, SK, 0.72) for x in (-0.075, 0.075)]; front(p, b, -0.008, 0.008, 1.00, 1.016, SK, 0.7)
def t_robe(p, b):
    r = grown(ROWS[b], 0.020, 0.0); torso(p, r, TOP); arm(p, 2, TOP, AF[b], 0.022, cuff=TOP2); front(p, b, -0.012, 0.012, 1.05, 1.41, SK, 0.95, 0.020, 0.005, 1, 6.0)
    for s in (-1, 1): front(p, b, min(s * 0.012, s * 0.040), max(s * 0.012, s * 0.040), 1.05, 1.41, TOP2, 1, 0.020, 0.012, 1, 2.4)
    p.loft([R((0, 0.44, 0), 0.228, 0.190, 0.196, w=W('hips')), R((0, 0.72, 0), 0.204, 0.158, 0.166, w=W('hips')), R((0, 0.90, 0), 0.180, 0.130, 0.142, w=W('hips'))], 8, TOP, e=2.3, cap=(False, False), hn=6); hem(p)
    p.loft([R((0, 0.985, 0), 0.178, 0.134, 0.130, w=W('chest', 'hips', 0.3)), R((0, 1.025, 0), 0.178, 0.134, 0.130, w=W('chest', 'hips', 0.4))], 8, TOP2, e=2.6, cap=(False, False), hull=False, d=1)
def hem(p, y0=0.84):   # whatever hangs below the hips follows the nearest leg
    for i in range(len(p.v)):
        q, w = p.v[i]
        if w == W('hips') and q[1] < y0 and abs(q[0]) > 0.02: p.v[i] = (q, W('thL' if q[0] > 0 else 'thR', 'hips', min(0.80, (y0 - q[1]) / 0.42)))
    for i in range(len(p.hv)):
        q, n, w = p.hv[i]
        if w == W('hips') and q[1] < y0 and abs(q[0]) > 0.08: p.hv[i] = (q, n, W('thL' if q[0] > 0 else 'thR', 'hips', min(0.80, (y0 - q[1]) / 0.42)))
def t_coat(p, b, length=0.50):   # a long one, open at the bottom
    r = grown(ROWS[b], 0.020); torso(p, r, TOP); arm(p, 2, TOP, AF[b], 0.012, cuff=None); k = ROWS[b][0][1] / 0.150
    p.loft([R((0, length, -0.006), 0.232 * k, 0.190 * k, 0.206 * k, w=W('hips'), sh=0.92), R((0, 0.74, 0), 0.200 * k, 0.150 * k, 0.172 * k, w=W('hips')), R((0, 0.915, 0), 0.176 * k, 0.122 * k, 0.142 * k, w=W('hips'))], 8, TOP, e=2.3, cap=(False, False), hn=6); hem(p)
    front(p, b, -0.022, 0.022, 1.04, 1.40, TOP2, 1, 0.020, 0.005, 1, 2.6); collar(p, b, TOP, 0.026, 0.075, 1.18, 0); y, hw, zf, zb = [np.interp(1.02, [a[0] for a in r], [a[c] for a in r]) for c in range(4)]
    p.loft([R((0, 1.000, 0), hw + 0.006, zf + 0.006, zb + 0.006, w=W('chest', 'hips', 0.35)), R((0, 1.042, 0), hw + 0.006, zf + 0.006, zb + 0.006, w=W('chest', 'hips', 0.55))], 8, TOP, e=2.6, cap=(False, False), hull=False, d=1, paint=lambda k_, j: (TOP, 0.62))
def t_blouse(p, b): tee(p, b, 3, g=0.004, loose=0.010); front(p, b, -0.012, 0.012, 1.20, ROWS[b][-1][0] - 0.01, SK, 0.95, 0.004, 0.006, 1, 4.5)
def t_crop(p, b):
    r = ROWS[b]; torso(p, [r[0] + (SK, 1.0), r[1] + (SK, 1.0), (1.115, 0.134, 0.106, 0.097, SK, 1.0), (1.116, 0.142, 0.114, 0.104, TOP, 1.0), r[2] + (TOP, 1.0), (r[3][0], r[3][1] * 0.94, r[3][2], r[3][3], SK, 1.0), r[4] + (SK, 1.0)], TOP); arm(p, 0, TOP, AF[b]); [front(p, b, a, c, 1.25, 1.395, TOP, 1, 0.003, 0.006, 0, 0.6, back=k) for a, c in ((-0.090, -0.052), (0.052, 0.090)) for k in (False, True)]
def t_dress(p, b): torso(p, ROWS[b][:-2] + [(ROWS[b][-2][0] - 0.02, ROWS[b][-2][1] * 0.95, ROWS[b][-2][2], ROWS[b][-2][3], SK, 1.0), ROWS[b][-1] + (SK, 1.0)], TOP); arm(p, 0, TOP, AF[b]); [front(p, b, a, c, 1.27, 1.395, TOP, 1, 0.004, 0.006, 0, 0.6, back=k) for a, c in ((-0.085, -0.060), (0.060, 0.085)) for k in (False, True)]
def t_gown(p, b):
    r = ROWS[b]; torso(p, r[:2] + [r[2], (1.285, r[2][1] * 0.97, r[2][2] * 0.86, r[2][3], SK, 1.0), r[3] + (SK, 1.0), r[4] + (SK, 1.0)], TOP); arm(p, 0, TOP, AF[b]); m = p.mark(); fa, ha = p.J['faL'], p.J['haL']; f = AF[b]
    p.loft([R(ha + (ha - fa) * 0.05, 0.040 * f, 0.044 * f, w=W('faL')), R(fa + (fa - p.J['uaL']) * -0.12, 0.054 * f, 0.058 * f, w=W('uaL', 'faL', 0.6))], 6, ACC, e=2.1, cap=(False, False), hull=False, d=0); p.mirror(m)
def t_fur(p, b):
    rnd = np.random.RandomState(3); r = grown(ROWS[b], 0.034); ys = np.linspace(r[0][0] + 0.06, r[-2][0], 6); q = [(y, *[np.interp(y, [a[0] for a in r], [a[c] for a in r]) + (0.012 if i % 2 else -0.008) for c in (1, 2, 3)]) for i, y in enumerate(ys)]
    torso(p, q + [(r[-1][0] + 0.01, 0.110, 0.095, 0.108)], TOP, paint=lambda k, j: (TOP, [0.82, 1.0, 1.14][(k * 5 + j * 3) % 3]), hn=6); arm(p, 2, TOP, AF[b], 0.030); front(p, b, -0.040, 0.040, 1.02, 1.36, TOP2, 1, 0.034, 0.014, 0, 1.2)
def t_blazer(p, b): torso(p, grown(ROWS[b], 0.010, 0.03), TOP); arm(p, 2, TOP, AF[b], 0.004); front(p, b, -0.010, 0.010, 1.06, 1.40, TOP2, 1, 0.010, 0.005, 1, 6.0); [front(p, b, min(s * 0.012, s * 0.036), max(s * 0.012, s * 0.036), 1.06, 1.395, TOP, 1.22, 0.010, 0.012, 1, 2.2) for s in (-1, 1)]
def t_cardi(p, b): torso(p, grown(ROWS[b], 0.014, 0.05), TOP); arm(p, 2, TOP, AF[b], 0.008); front(p, b, -0.034, 0.034, ROWS[b][0][0] - 0.02, 1.39, TOP2, 1, 0.014, 0.005, 1, 0.9); [front(p, b, -0.046, -0.032, y, y + 0.016, WHITE, 1, 0.014, 0.010) for y in (0.95, 1.06, 1.17)]
def t_apron(p, b): tee(p, b, 1); front(p, b, -0.095, 0.095, ROWS[b][0][0], 1.24, TOP2, 1, 0, 0.008, 0, 0.75); [front(p, b, min(s * 0.040, s * 0.062), max(s * 0.040, s * 0.062), 1.22, 1.40, TOP2, 1, 0, 0.008, 1, 0.8) for s in (-1, 1)]; front(p, b, -0.030, 0.030, 1.12, 1.17, ACC, 1, 0, 0.012)
def t_cop(p, b):
    tee(p, b, 1, g=0.004, loose=0.004); y = ROWS[b][-1][0]; collar(p, b, TOP, 0.008, 0.04, 1.2, 0); front(p, b, -0.012, 0.012, 1.06, y - 0.03, TOP2, 1, 0.004, 0.008, 1, 1.0); front(p, b, 0.052, 0.096, 1.225, 1.280, ACC, 1.05, 0.004, 0.008); front(p, b, -0.110, -0.045, 1.215, 1.265, TOP, 0.75, 0.004, 0.007)
    torso(p, [(1.06, 0.166 if b == 'M' else 0.140, 0.124 if b == 'M' else 0.108, 0.114, None, 1), (1.24, 0.200 if b == 'M' else 0.166, 0.142 if b == 'M' else 0.152, 0.130 if b == 'M' else 0.112, None, 1), (1.325, 0.176 if b == 'M' else 0.150, 0.118 if b == 'M' else 0.108, 0.126 if b == 'M' else 0.110, None, 1)], TOP2, cap=False, hn=6)
    front(p, b, 0.052, 0.096, 1.225, 1.280, ACC, 1.05, 0.004, 0.018); front(p, b, -0.120, 0.120, 1.20, 1.265, WHITE, 1, 0.004, 0.018, 1, 1.0, True); s = p.J['uaL']; p.box((s[0] - 0.045, s[1] + 0.030, 0.062), (0.022, 0.034, 0.018), W('chest'), BLACK, 1, 1, False)
def t_swat(p, b):
    tee(p, b, 2, g=0.010, loose=0.010, glove=True); torso(p, [(0.95, 0.172, 0.140, 0.126), (1.10, 0.184, 0.158, 0.140), (1.27, 0.206, 0.160, 0.150), (1.375, 0.160, 0.122, 0.132)], TOP2, cap=False, hn=6)
    for x in (-0.085, 0.0, 0.085): p.box((x, 1.045, 0.156 - abs(x) * 0.2), (0.032, 0.050, 0.022), W('chest'), TOP2, 0.8, 1, False)
    front(p, b, -0.125, 0.125, 1.21, 1.28, WHITE, 1, 0.026, 0.010, 1, 1.0, True); m = p.mark(); s = p.J['uaL']; p.loft([R(s + V(0.045, -0.095, 0), 0.052, 0.072, w=W('uaL')), R(s + V(0.022, 0.018, 0), 0.066, 0.078, w=W('uaL', 'chest', 0.6)), R(s + V(-0.014, 0.052, 0), 0.050, 0.062, w=W('chest', 'uaL', 0.7))], 6, TOP2, cap=(False, True), hn=5); p.mirror(m)
def t_army(p, b): t_swat(p, b); p.box((0, 1.16, -0.215), (0.135, 0.165, 0.075), W('chest'), TOP, 0.85); p.box((0, 1.355, -0.205), (0.145, 0.040, 0.045), W('chest'), TOP2, 1.0)
for nm, bd, fn in (('tee', 'MFBG', t_tee), ('striped', 'MFB', t_striped), ('long', 'MF', t_long), ('tank', 'MFBG', t_tank), ('hoodie', 'MFB', t_hoodie), ('track', 'MFB', t_track), ('jacket', 'MF', t_jacket), ('suit', 'MB', t_suit), ('vest', 'M', t_vest), ('puffer', 'MF', t_puffer), ('loud', 'MB', t_loud),
                   ('flannel', 'M', t_flannel), ('hiviz', 'MFB', t_hiviz), ('leather', 'M', t_leather), ('nude', 'MB', t_nude), ('robe', 'M', t_robe), ('coat', 'MFG', t_coat), ('blouse', 'FG', t_blouse), ('crop', 'F', t_crop), ('dress', 'FG', t_dress), ('gown', 'FG', t_gown), ('fur', 'FG', t_fur),
                   ('blazer', 'FG', t_blazer), ('cardi', 'MFG', t_cardi), ('apron', 'MFB', t_apron), ('cop', 'MF', t_cop), ('swat', 'M', t_swat), ('army', 'M', t_army)): top(nm, bd, fn)

# ------------------------------------------------------------------------------------------------------------------ heads. One size up, the comic way
KIND[0] = 'h_'
HD = W('head'); KH = 1.25; HC = V(0, 1.468, 0.004)
SKULL = [(1.462, 0.040, 0.082, 0.010), (1.498, 0.066, 0.098, 0.050), (1.560, 0.082, 0.100, 0.082), (1.630, 0.086, 0.099, 0.099), (1.700, 0.077, 0.082, 0.096), (1.748, 0.044, 0.046, 0.060)]
def hp(x, y, z): return HC + (V(x, y, z) - HC) * KH
def hr(y, hw, zf, zb, **k): c = hp(0, y, 0.014); return R(c, hw * KH, zf * KH, zb * KH, w=k.pop('w', HD), t=V(0, 1, 0), **k)
def facez(x, y, jaw=1.0):
    ys = [r[0] for r in SKULL]; hw = np.interp(y, ys, [r[1] for r in SKULL]); zf = np.interp(y, ys, [r[2] for r in SKULL]); a = math.pi / 4; X = hw * math.sin(a) ** (2 / 2.3); Z = zf * math.cos(a) ** (2 / 2.3); x = abs(x)
    return 0.014 + (zf + (Z - zf) * x / X if x < X else Z * max(0, (hw - x) / max(1e-6, hw - X)))
def decal(p, x0, x1, y0, y1, slot, sh=1.0, off=0.0035, skew=0.0, d=1):
    q = [(x0, y0), (x1, y0 + skew), (x1, y1 + skew), (x0, y1)]; p.patch([hp(x, y, facez(x, y) + off) for x, y in q], HD, slot, sh, d)
def skull(p, fem=False, eyes=True, brow=HAIR, old=False, lips=None, mouth=True, shades=False, ears=True, wide=1.0, bare=False):
    rows = [(y, hw * (0.90 if fem and i < 2 else 1.0) * (wide if i < 3 else 1), zf, zb) for i, (y, hw, zf, zb) in enumerate(SKULL)]
    p.loft([hr(*r, sh=0.86 if i == 0 else 1.0) for i, r in enumerate(rows)], 8, SK, e=2.3, cap=(True, bare), hn=6, paint=None if bare else (lambda k, j: None if (k == 4 or (k >= 1 and j in (3, 4)) or (k >= 2 and j in (2, 5))) else True))
    c = hp(0, 1.556, 0.112); a, b_, t, bt = hp(-0.013, 1.545, facez(0.013, 1.545)), hp(0.013, 1.545, facez(0.013, 1.545)), hp(0, 1.594, facez(0, 1.594)), hp(0, 1.536, facez(0, 1.536))   # nose
    n = hp(0, 1.548, facez(0, 1.548) + 0.019); i = [p.vert(q, HD) for q in (a, b_, t, bt, n)]; p.tri(i[0], i[4], i[2], SK, 1.06, 1); p.tri(i[4], i[1], i[2], SK, 0.92, 1); p.tri(i[0], i[3], i[4], SK, 0.76, 1); p.tri(i[3], i[1], i[4], SK, 0.76, 1)
    if shades:
        for s in (-1, 1): decal(p, *sorted((s * 0.006, s * 0.066)), 1.576, 1.612, BLACK, 1, 0.009)
        decal(p, -0.066, 0.066, 1.606, 1.616, BLACK, 1.0, 0.010)
    elif eyes:
        for s in (-1, 1):
            decal(p, *sorted((s * 0.016, s * 0.054)), 1.580, 1.610, WHITE, 1.0, 0.003); decal(p, *sorted((s * 0.022, s * 0.045)), 1.578, 1.612, BLACK, 1.0, 0.005)
            if fem: decal(p, *sorted((s * 0.012, s * 0.062)), 1.608, 1.619, BLACK, 1.0, 0.006)
        if brow is not None:
            for s in (-1, 1): decal(p, *sorted((s * 0.013, s * 0.060)), 1.627, 1.640 if fem else 1.644, brow, 0.75 if brow == HAIR else 0.6, 0.005)
    if mouth: decal(p, -0.021, 0.021, 1.508, 1.519 if not fem else 1.522, LIP if fem else SK, 1.0 if fem else 0.55, 0.004)
    if ears:
        for s in (-1, 1): q = [hp(s * 0.080, 1.556, 0.018), hp(s * 0.104, 1.570, -0.014), hp(s * 0.104, 1.612, -0.014), hp(s * 0.080, 1.606, 0.018)]; p.patch(q if s > 0 else q[::-1], HD, SK, 0.90)
def cap_(p, rows, slot=HAIR, line=(3, 2, 1, 1, 1, 1, 2, 3), shine=None, mod=None, n=8, cap=True, sh=1.0, hull=True, e=2.25):
    """hair or a hat over the skull. line[j]: the lowest row that facet j starts at, so the face stays clear"""
    rings = [hr(*r[:4], sh=sh, e=e) for r in rows]
    def paint(k, j):
        if k < line[j]: return None
        if shine and (k, j) in shine: return (slot, 1.38)
        return (slot, sh * (0.90 if j in (3, 4) else 1.0))
    p.loft(rings, n, slot, cap=(False, cap), paint=paint, mod=mod, hn=6 if mod is None else n, hull=hull)
def head(name, body, build, **kw):
    fem = kw.pop('fem', False)
    @piece(name, body)
    def f(p, b): build(p, **kw)
SH = [(1.520, 0.080, 0.080, 0.094), (1.575, 0.093, 0.096, 0.104), (1.640, 0.098, 0.106, 0.112), (1.678, 0.098, 0.110, 0.112), (1.735, 0.086, 0.094, 0.104), (1.778, 0.046, 0.052, 0.062)]
SHINE = {(4, 0), (4, 1)}
def h_short(p): skull(p); cap_(p, SH, shine=SHINE)
def h_quiff(p):
    skull(p); cap_(p, SH, shine={(4, 1), (4, 2)}, mod=lambda k, j, q: q + (V(0, 0.040, 0.022) if j in (0, 1, 7) and k in (4, 5) else V(0, 0.012, 0) if k >= 4 else 0) * KH)
def h_buzz(p): skull(p); cap_(p, [(y, hw - 0.006, zf - 0.006, zb - 0.006) for y, hw, zf, zb in SH], shine=None)
def h_curly(p): skull(p); cap_(p, [(1.560, 0.094, 0.090, 0.108), (1.600, 0.106, 0.104, 0.120), (1.650, 0.112, 0.118, 0.126), (1.690, 0.114, 0.122, 0.128), (1.755, 0.100, 0.108, 0.114), (1.805, 0.054, 0.060, 0.066)], shine={(3, 1), (4, 0), (4, 2), (2, 2)}, mod=lambda k, j, q: q + (V(0, 0.012, 0) if (k + j) & 1 else V(0, -0.006, 0)))
def h_mullet(p): skull(p); cap_(p, SH, shine=SHINE); tail(p, [(1.300, 0.070, 0.022, 0.040), (1.420, 0.088, 0.034, 0.050), (1.560, 0.090, 0.040, 0.060)], z=-0.052)
def h_bald(p): skull(p, bare=True); decal(p, 0.004, 0.044, 1.690, 1.722, SK, 1.22, 0.004)
def beard(p, full=True): p.loft([hr(1.440 if full else 1.452, 0.036, 0.080, 0.0, sh=0.9), hr(1.488, 0.071, 0.104, 0.040, sh=1.0), hr(1.530, 0.083, 0.106, 0.044)], 8, HAIR, e=2.3, cap=(True, False), hull=True, paint=lambda k, j: None if j in (3, 4) else (HAIR, 0.95)); decal(p, -0.020, 0.020, 1.508, 1.518, SK, 0.6, 0.012)
def tache(p): decal(p, -0.036, 0.036, 1.524, 1.540, HAIR, 1.0, 0.012); [decal(p, *sorted((s * 0.026, s * 0.040)), 1.492, 1.530, HAIR, 1.0, 0.012) for s in (-1, 1)]
def h_baldbeard(p): h_bald(p); beard(p)
def h_dad(p): skull(p, bare=True); cap_(p, SH[:4] + [(1.690, 0.090, 0.050, 0.108)], line=(9, 2, 1, 1, 1, 1, 2, 9), cap=False)   # what's left
def h_hippie(p): skull(p); cap_(p, SH, shine=SHINE, line=(4, 1, 0, 0, 0, 0, 1, 4)); beard(p); tail(p, [(1.180, 0.100, 0.020, 0.040), (1.340, 0.118, 0.034, 0.056), (1.540, 0.104, 0.046, 0.066)], z=-0.044); p.loft([hr(1.662, 0.101, 0.112, 0.114), hr(1.682, 0.101, 0.114, 0.115)], 8, ACC, e=2.25, cap=(False, False), hull=False, d=1)
def bun(p, y, z, r, slot=HAIR): c = hp(0, y, z); p.loft([R(c + V(0, -r * 0.8, 0), r * 0.55, r * 0.55, w=HD), R(c, r, r, w=HD), R(c + V(0, r * 0.75, 0), r * 0.62, r * 0.62, w=HD, sh=1.15)], 6, slot, e=2, cap=(False, True), hn=6)
def h_manbun(p): skull(p); cap_(p, [(y, hw - 0.004, zf - 0.004, zb - 0.004) for y, hw, zf, zb in SH], shine=SHINE); beard(p); bun(p, 1.785, -0.055, 0.040)
def tail(p, rows, z=-0.045, w=None, slot=HAIR):
    n = len(rows); p.loft([R(hp(0, y, z), hw * KH, zf * KH, zb * KH, w=W('chest', 'head', 0.65 * (1 - i / (n - 1))) if i < n - 1 else HD, t=V(0, 1, 0), sh=0.90 + 0.06 * i) for i, (y, hw, zf, zb) in enumerate(rows)], 6, slot, e=2.3, cap=(True, False), hn=6)
def h_afro(p): skull(p); cap_(p, [(1.560, 0.108, 0.080, 0.116), (1.605, 0.134, 0.104, 0.140), (1.665, 0.146, 0.134, 0.152), (1.700, 0.148, 0.142, 0.154), (1.780, 0.128, 0.124, 0.134), (1.838, 0.066, 0.066, 0.072)], shine={(4, 0), (4, 1)}, mod=lambda k, j, q: q + (V(0, 0.007, 0) if (k * 3 + j) & 1 else V(0, -0.007, 0)))
FM = dict(fem=True)
def h_pony(p): skull(p, True); cap_(p, SH, shine=SHINE, line=(3, 2, 1, 1, 1, 1, 2, 3)); c = [hp(0, 1.700, -0.110), hp(0, 1.715, -0.160), hp(0, 1.600, -0.205), hp(0, 1.440, -0.185)]; p.loft([R(q, r * 1.1, r, w=w, sh=s) for q, r, w, s in ((c[3], 0.018, W('chest', 'head', 0.4), 0.9), (c[2], 0.046, W('head'), 1.0), (c[1], 0.046, HD, 1.2), (c[0], 0.026, HD, 1.0))], 6, HAIR, e=2, cap=(True, True), hn=5)
def h_bob(p): skull(p, True, ears=False); cap_(p, [(1.480, 0.100, 0.070, 0.104), (1.545, 0.112, 0.086, 0.116), (1.632, 0.110, 0.108, 0.116), (1.652, 0.108, 0.114, 0.116), (1.735, 0.092, 0.098, 0.108), (1.782, 0.048, 0.054, 0.062)], line=(3, 0, 0, 0, 0, 0, 0, 3), shine={(4, 0), (4, 1), (3, 2)})
def h_long(p): skull(p, True, ears=False); cap_(p, [(1.500, 0.096, 0.060, 0.104), (1.580, 0.100, 0.084, 0.110), (1.645, 0.102, 0.106, 0.114), (1.676, 0.102, 0.112, 0.114), (1.738, 0.090, 0.096, 0.106), (1.782, 0.048, 0.054, 0.062)], line=(4, 1, 0, 0, 0, 0, 1, 3), shine={(4, 1), (4, 2)}); tail(p, [(1.150, 0.088, 0.026, 0.034), (1.300, 0.116, 0.040, 0.056), (1.520, 0.104, 0.056, 0.066)], z=-0.048)
def h_wavy(p): skull(p, True, ears=False); cap_(p, [(1.500, 0.116, 0.074, 0.112), (1.580, 0.118, 0.092, 0.120), (1.645, 0.116, 0.112, 0.122), (1.680, 0.114, 0.118, 0.122), (1.748, 0.100, 0.104, 0.114), (1.795, 0.052, 0.058, 0.066)], line=(4, 1, 0, 0, 0, 0, 0, 3), shine={(4, 1), (4, 2), (1, 1)}); tail(p, [(1.120, 0.118, 0.030, 0.040), (1.230, 0.150, 0.044, 0.062), (1.360, 0.128, 0.046, 0.062), (1.520, 0.120, 0.060, 0.070)], z=-0.046)
def h_topknot(p): skull(p, True); cap_(p, [(y, hw - 0.003, zf - 0.003, zb - 0.003) for y, hw, zf, zb in SH], shine=SHINE); bun(p, 1.812, -0.012, 0.050)
def h_lowbun(p): skull(p, True); cap_(p, SH, shine=SHINE); bun(p, 1.590, -0.128, 0.046)
def h_spacebuns(p): skull(p, True); cap_(p, SH, shine=SHINE, line=(2, 1, 1, 1, 1, 1, 1, 2)); [p.loft([R(hp(s * 0.076, 1.745, -0.010), 0.030, 0.030, w=HD), R(hp(s * 0.094, 1.785, -0.012), 0.050, 0.050, w=HD), R(hp(s * 0.106, 1.822, -0.012), 0.026, 0.026, w=HD, sh=1.2)], 6, HAIR, e=2, cap=(False, True), hn=5) for s in (-1, 1)]
def h_pigtails(p): skull(p, True); cap_(p, SH, shine=SHINE, line=(2, 1, 1, 1, 1, 1, 1, 2)); m = p.mark(); p.loft([R(hp(0.142, 1.400, 0.004), 0.016, 0.016, w=W('head', 'chest', 0.7)), R(hp(0.150, 1.480, 0.0), 0.040, 0.040, w=HD), R(hp(0.128, 1.590, -0.010), 0.036, 0.036, w=HD), R(hp(0.092, 1.625, -0.010), 0.020, 0.020, w=HD, slot=ACC)], 5, HAIR, e=2, cap=(True, True), hn=4); p.mirror(m)
def h_bigcurls(p): skull(p, True, ears=False); cap_(p, [(1.430, 0.128, 0.070, 0.126), (1.520, 0.150, 0.092, 0.144), (1.625, 0.146, 0.118, 0.142), (1.665, 0.140, 0.128, 0.138), (1.760, 0.116, 0.116, 0.120), (1.818, 0.060, 0.062, 0.066)], line=(3, 0, 0, 0, 0, 0, 0, 3), shine={(4, 0), (4, 2), (2, 1), (1, 6)}, mod=lambda k, j, q: q + (V(0, 0.018, 0) if (k + j) & 1 else V(0, -0.012, 0)))
def h_pixie(p): skull(p, True); cap_(p, SH, shine={(4, 6), (4, 7)}, line=(3, 2, 1, 1, 1, 1, 1, 2), mod=lambda k, j, q: q + (V(0.020, 0.010, 0.010) if j in (0, 1) and k >= 3 else 0) * 1.0)
def h_mohawk(p): skull(p, True); cap_(p, [(y, hw - 0.008, zf - 0.008, zb - 0.008) for y, hw, zf, zb in SH], sh=0.55); p.loft([hr(1.700, 0.022, 0.120, 0.118, sh=1.0), hr(1.800, 0.020, 0.118, 0.140, sh=1.15), hr(1.872, 0.010, 0.080, 0.105, sh=1.3)], 6, ACC, e=1.8, cap=(False, True), hn=6)
def h_perm(p): skull(p, True, old=True, ears=False); cap_(p, [(1.530, 0.110, 0.080, 0.112), (1.590, 0.118, 0.098, 0.120), (1.650, 0.118, 0.116, 0.122), (1.690, 0.116, 0.120, 0.120), (1.755, 0.098, 0.104, 0.106), (1.800, 0.052, 0.056, 0.060)], line=(3, 1, 0, 0, 0, 0, 1, 3), shine={(4, 1), (3, 2), (4, 3), (3, 0)}, mod=lambda k, j, q: q + (V(0, 0.012, 0) if (k + j) & 1 else V(0, -0.008, 0)))
def h_diva(p):   # the wig enters the room first
    skull(p, True, ears=False); cap_(p, [(1.440, 0.130, 0.070, 0.130), (1.540, 0.142, 0.092, 0.144), (1.640, 0.132, 0.118, 0.144), (1.690, 0.136, 0.140, 0.146), (1.860, 0.132, 0.130, 0.136), (1.960, 0.070, 0.070, 0.076)], line=(3, 0, 0, 0, 0, 0, 0, 3), shine={(4, 0), (3, 1), (4, 1), (1, 1), (1, 6)}); tail(p, [(1.200, 0.130, 0.036, 0.050), (1.340, 0.158, 0.050, 0.074), (1.500, 0.140, 0.060, 0.080)], z=-0.050)
    for s in (-1, 1): decal(p, *sorted((s * 0.012, s * 0.066)), 1.612, 1.640, ACC, 1.1, 0.0045)
# hats
def dome(p, slot, rows, sh=1.0, hull=True, mod=None): cap_(p, rows, slot, line=(0,) * 8, sh=sh, hull=hull, mod=mod, shine={(len(rows) - 2, 0), (len(rows) - 2, 1)})
def bill(p, slot, back=False, y=1.672, ln=0.095, hw=0.066, sh=0.82):
    s = -1 if back else 1; pts = [(-hw, y, 0.075), (-hw * 0.72, y - 0.008, 0.112 + ln * 0.72), (0, y - 0.010, 0.112 + ln), (hw * 0.72, y - 0.008, 0.112 + ln * 0.72), (hw, y, 0.075)]
    q = [hp(s * a, b, s * c if not back else -c) for a, b, c in pts]; i = [p.vert(v, HD) for v in q]; [p.tri(i[0], i[k], i[k + 1], slot, sh, 0) for k in (1, 2, 3)]; j = [p.vert(v - V(0, 0.010, 0), HD) for v in q]; [p.tri(j[0], j[k + 1], j[k], slot, sh * 0.6, 0) for k in (1, 2, 3)]
    o = len(p.hv); c = hp(0, y, 0.06 * s); p.hv += [(v, unit((v - c) * V(1, 0, 1)), HD) for v in q]; p.ht += [(o, o + k, o + k + 1) for k in (1, 2, 3)]
CAPR = [(1.652, 0.102, 0.112, 0.116), (1.700, 0.102, 0.110, 0.114), (1.758, 0.084, 0.088, 0.094), (1.790, 0.040, 0.042, 0.046)]
def under(p, slot=HAIR, fem=False): cap_(p, SH[:4], slot, line=(9, 2, 1, 1, 1, 1, 2, 9), cap=False)   # the hair a hat doesn't cover
def h_cap(p): skull(p); under(p); dome(p, ACC, CAPR); bill(p, ACC); decal(p, -0.030, 0.030, 1.694, 1.735, WHITE, 1, 0.034)
def h_capback(p): skull(p); under(p); dome(p, ACC, CAPR); bill(p, ACC, True)
def h_capbeard(p): skull(p); under(p); dome(p, ACC, CAPR); bill(p, ACC); beard(p)
def h_beanie(p): skull(p); under(p); dome(p, ACC, [(1.645, 0.103, 0.112, 0.114), (1.700, 0.104, 0.112, 0.116), (1.775, 0.086, 0.092, 0.098), (1.822, 0.044, 0.048, 0.052)]); p.loft([hr(1.632, 0.108, 0.118, 0.120), hr(1.682, 0.109, 0.119, 0.121)], 8, ACC, e=2.25, cap=(False, True), paint=lambda k, j: (ACC, 0.74))
def h_beaniebeard(p): h_beanie(p); beard(p)
def h_bucket(p): skull(p); under(p); dome(p, ACC, [(1.625, 0.150, 0.166, 0.160), (1.690, 0.106, 0.116, 0.118), (1.755, 0.096, 0.104, 0.106), (1.785, 0.078, 0.084, 0.088)])
def brim(p, slot, y, hw, z, th=0.012, curl=0.0): p.loft([hr(y, hw, z, z * 0.98, sh=0.86), hr(y + th, hw * 0.98, z * 0.98, z * 0.96, sh=1.06)], 10, slot, e=2, cap=(True, True), hn=10, mod=(lambda k, j, q: q + V(0, curl * abs(math.sin(j * 2 * math.pi / 10)), 0)) if curl else None)
def h_fedora(p): skull(p); under(p); brim(p, ACC, 1.668, 0.158, 0.172, curl=0.02); dome(p, ACC, [(1.672, 0.104, 0.114, 0.116), (1.780, 0.088, 0.098, 0.102), (1.802, 0.052, 0.074, 0.076)]); p.loft([hr(1.682, 0.106, 0.116, 0.118), hr(1.712, 0.102, 0.113, 0.115)], 8, ACC2, e=2.25, cap=(False, False), hull=False, d=1)
def h_cowboy(p): skull(p); under(p); tache(p); brim(p, ACC, 1.668, 0.196, 0.176, curl=0.055); dome(p, ACC, [(1.672, 0.106, 0.118, 0.118), (1.790, 0.092, 0.104, 0.106), (1.815, 0.048, 0.078, 0.080)]); p.loft([hr(1.680, 0.109, 0.121, 0.121), hr(1.706, 0.106, 0.118, 0.118)], 8, ACC2, e=2.25, cap=(False, False), hull=False, d=1)
def h_hardhat(p): skull(p); under(p); dome(p, ACC, [(1.650, 0.116, 0.128, 0.128), (1.720, 0.112, 0.122, 0.124), (1.785, 0.086, 0.092, 0.096), (1.815, 0.040, 0.042, 0.046)]); bill(p, ACC, False, 1.654, 0.062, 0.100, 0.95); p.loft([hr(1.700, 0.018, 0.128, 0.130), hr(1.826, 0.016, 0.060, 0.066)], 4, ACC, e=2, ph=0.5, cap=(False, True), paint=lambda k, j: (ACC, 1.15), hull=False)
def h_flatcap(p): skull(p, old=True); under(p); dome(p, ACC, [(1.655, 0.106, 0.130, 0.116), (1.700, 0.116, 0.140, 0.120), (1.745, 0.096, 0.112, 0.104)]); bill(p, ACC, False, 1.662, 0.050, 0.070)
def h_leathercap(p): skull(p, shades=True); under(p); tache(p); p.loft([hr(1.655, 0.104, 0.114, 0.118), hr(1.700, 0.104, 0.114, 0.118), hr(1.738, 0.124, 0.140, 0.126), hr(1.772, 0.104, 0.112, 0.112)], 8, ACC, e=2.2, cap=(False, True), paint=lambda k, j: (ACC, [0.8, 1.0, 1.25][k])); bill(p, ACC, False, 1.664, 0.056, 0.072, 1.3); decal(p, -0.014, 0.014, 1.690, 1.716, PALE, 1.2, 0.040)
def copcap(p): p.loft([hr(1.652, 0.102, 0.112, 0.116), hr(1.700, 0.103, 0.113, 0.117), hr(1.742, 0.128, 0.142, 0.132), hr(1.776, 0.108, 0.116, 0.114)], 8, ACC2, e=2.2, cap=(False, True), paint=lambda k, j: (BLACK if k == 0 else ACC2, [1.0, 0.9, 1.15][k])); bill(p, BLACK, False, 1.660, 0.056, 0.074, 1.5); decal(p, -0.017, 0.017, 1.700, 1.738, ACC, 1.15, 0.046)
def h_cop(p): skull(p); under(p); copcap(p)
def h_copshades(p): skull(p, shades=True); under(p); copcap(p); tache(p)
def h_copf(p): skull(p, True); under(p); copcap(p); bun(p, 1.580, -0.128, 0.040)
def h_swat(p): skull(p, eyes=False); p.loft([hr(1.470, 0.072, 0.106, 0.060), hr(1.545, 0.092, 0.113, 0.096)], 8, BLACK, e=2.3, cap=(False, False), hull=False); dome(p, ACC, [(1.572, 0.116, 0.092, 0.124), (1.640, 0.120, 0.124, 0.128), (1.710, 0.116, 0.122, 0.126), (1.778, 0.092, 0.098, 0.102), (1.812, 0.046, 0.048, 0.052)], mod=lambda k, j, q: q + (V(0, 0.050, 0) if k == 0 and j in (0, 1, 7) else 0)); decal(p, -0.070, 0.070, 1.580, 1.630, BLACK, 1.0, 0.018); decal(p, -0.058, -0.018, 1.600, 1.622, PALE, 1.1, 0.022)
def h_army(p): skull(p); dome(p, ACC, [(1.590, 0.114, 0.100, 0.122), (1.645, 0.122, 0.130, 0.130), (1.715, 0.116, 0.122, 0.126), (1.780, 0.090, 0.096, 0.100), (1.812, 0.044, 0.046, 0.050)], mod=lambda k, j, q: q + (V(0, 0.045, 0) if k == 0 and j in (0, 1, 7) else 0)); [decal(p, *sorted((s * 0.020, s * 0.062)), 1.560, 1.572, BLACK, 1.3, 0.005) for s in (-1, 1)]
def h_fib(p): skull(p, shades=True); cap_(p, SH, shine=SHINE); p.box(hp(0.092, 1.560, 0.020), (0.008, 0.030, 0.010), HD, PALE, 1, 1, False)
def h_helmet(p): skull(p); dome(p, ACC, [(1.640, 0.112, 0.130, 0.132), (1.700, 0.114, 0.136, 0.144), (1.765, 0.092, 0.110, 0.124), (1.800, 0.046, 0.062, 0.076)]); [p.patch([hp(x - 0.010, 1.772 - abs(x) * 0.35, 0.075), hp(x + 0.010, 1.772 - abs(x) * 0.35, 0.075), hp(x + 0.010, 1.812 - abs(x) * 0.35, -0.030), hp(x - 0.010, 1.812 - abs(x) * 0.35, -0.030)], HD, BLACK) for x in (-0.050, 0.0, 0.050)]
def h_phones(p): h_short(p); phones(p)
def phones(p):
    p.loft([R(hp(s * 0.104, 1.590, 0.004), 0.014, 0.036, w=HD) if i in (0, 4) else R(hp(s * k, y, 0.0), 0.012, 0.014, w=HD) for i, (s, k, y) in enumerate(((-1, 0, 0), (-1, 0.108, 1.700), (0, 0, 1.808), (1, 0.108, 1.700), (1, 0, 0)))], 4, ACC, e=2, ph=0.5, cap=(True, True), hull=False)
    for s in (-1, 1): p.box(hp(s * 0.110, 1.585, 0.004), (0.016, 0.040, 0.034), HD, ACC, 1.0, 0)
def h_visor(p): skull(p, bare=True); cap_(p, SH[:4] + [(1.690, 0.090, 0.050, 0.108)], line=(9, 2, 1, 1, 1, 1, 2, 9), cap=False); p.loft([hr(1.655, 0.101, 0.112, 0.115), hr(1.690, 0.100, 0.111, 0.114)], 8, ACC, e=2.25, cap=(False, False), hull=False); bill(p, ACC, False, 1.668, 0.085, 0.080)
def h_sunhat(p): skull(p, True); under(p); brim(p, ACC, 1.668, 0.225, 0.232, 0.010, 0.0); dome(p, ACC, [(1.672, 0.104, 0.114, 0.116), (1.758, 0.092, 0.100, 0.102), (1.790, 0.056, 0.060, 0.064)]); p.loft([hr(1.680, 0.107, 0.117, 0.119), hr(1.708, 0.103, 0.114, 0.115)], 8, ACC2, e=2.25, cap=(False, False), hull=False, d=1); tail(p, [(1.230, 0.080, 0.022, 0.032), (1.360, 0.104, 0.036, 0.050), (1.540, 0.098, 0.050, 0.060)], z=-0.044)
def h_scarf(p): skull(p, True, old=True, ears=False); cap_(p, [(1.455, 0.078, 0.092, 0.080), (1.540, 0.102, 0.090, 0.112), (1.640, 0.104, 0.108, 0.116), (1.682, 0.103, 0.114, 0.116), (1.745, 0.090, 0.096, 0.104), (1.785, 0.048, 0.052, 0.058)], ACC, line=(3, 0, 0, 0, 0, 0, 0, 3), shine={(4, 1), (4, 0)}); tail(p, [(1.380, 0.020, 0.010, 0.016), (1.500, 0.070, 0.020, 0.040)], z=-0.080, slot=ACC)
def h_beret(p): skull(p, True); under(p); tail(p, [(1.420, 0.080, 0.030, 0.040), (1.540, 0.098, 0.046, 0.060)], z=-0.044); p.loft([hr(1.672, 0.104, 0.112, 0.116), hr(1.722, 0.142, 0.136, 0.150), hr(1.765, 0.110, 0.104, 0.116)], 8, ACC, e=2, cap=(False, True), hn=8, mod=lambda k, j, q: q + (V(0.030, 0.0, -0.01) if k else 0), paint=lambda k, j: (ACC, 0.85 if k == 0 else 1.1))
def h_cappony(p): skull(p, True); under(p); dome(p, ACC, CAPR); bill(p, ACC); c = [hp(0, 1.690, -0.110), hp(0, 1.690, -0.165), hp(0, 1.570, -0.195), hp(0, 1.430, -0.170)]; p.loft([R(q, r * 1.1, r, w=w, sh=s) for q, r, w, s in ((c[3], 0.016, W('chest', 'head', 0.4), 0.9), (c[2], 0.040, HD, 1.0), (c[1], 0.040, HD, 1.2), (c[0], 0.024, HD, 1.0))], 6, HAIR, e=2, cap=(True, True), hn=5)
def h_bandana(p): skull(p); cap_(p, [(1.640, 0.100, 0.110, 0.114), (1.690, 0.100, 0.110, 0.113), (1.742, 0.086, 0.094, 0.100), (1.776, 0.042, 0.046, 0.050)], ACC, line=(0,) * 8, shine={(2, 0)}); under(p); tail(p, [(1.500, 0.016, 0.010, 0.012), (1.640, 0.030, 0.020, 0.024)], z=-0.108, slot=ACC); p.loft([hr(1.470, 0.060, 0.106, 0.050), hr(1.545, 0.090, 0.113, 0.080)], 8, ACC, e=2.3, cap=(False, False), hull=False, paint=lambda k, j: None if j in (3, 4) else (ACC, 0.9))
def h_hoodup(p): skull(p); cap_(p, [(1.440, 0.096, 0.080, 0.100), (1.530, 0.118, 0.104, 0.126), (1.640, 0.120, 0.124, 0.134), (1.700, 0.116, 0.126, 0.132), (1.765, 0.098, 0.108, 0.114), (1.808, 0.052, 0.060, 0.066)], TOP, line=(4, 0, 0, 0, 0, 0, 0, 4), sh=1.0); cap_(p, SH[:4], HAIR, line=(3, 9, 9, 9, 9, 9, 9, 3), cap=False, hull=False)
for nm, bd, fn in [(k[2:], 'M', v) for k, v in list(globals().items()) if k.startswith('h_')]: head(nm, bd, fn)

# ------------------------------------------------------------------------------------------------------------------ extras
def extra(name, body):
    def deco(f): return piece(name, body)(lambda p, b: f(p, b))
    return deco
KIND[0] = 'x_'
BK = {'M': 0.126, 'F': 0.108, 'B': 0.142, 'G': 0.124}
@extra('backpack', 'MF')
def _(p, b):
    z = -BK[b] - 0.012; p.loft([R((0, 0.965, z - 0.060), 0.108, 0.072, 0.066, w=W('chest')), R((0, 1.03, z - 0.066), 0.128, 0.080, 0.084, w=W('chest')), R((0, 1.25, z - 0.056), 0.122, 0.070, 0.074, w=W('chest')), R((0, 1.345, z - 0.036), 0.078, 0.050, 0.046, w=W('chest'), sh=1.12)], 8, ACC, e=2.8, cap=(True, True), hn=6); p.box((0, 1.075, z - 0.146), (0.076, 0.058, 0.014), W('chest'), ACC, 0.78, 1, False)
    for s in (-1, 1): front(p, b, *sorted((s * 0.082, s * 0.112)), 1.08, 1.375, ACC, 0.7, 0.026, 0.004, 1, 0.92)
@extra('tote', 'MFG')
def _(p, b):
    s = p.J['uaL']; x = s[0] + 0.050; p.loft([R((x + 0.032, 0.72, -0.030), 0.034, 0.128, 0.128, w=W('chest', 'hips', 0.5)), R((x + 0.030, 0.98, -0.030), 0.030, 0.118, 0.118, w=W('chest', 'hips', 0.7))], 6, ACC, e=3, cap=(True, True), hn=5)
    for z in (-0.100, 0.045): p.tube([(x + 0.028, 0.97, z), (s[0] - 0.012, s[1] + 0.055, -0.020)], (0.010, 0.010), (W('chest'), W('chest')), ACC, 3, 0.75, 1, False)
@extra('sling', 'MF')
def _(p, b):   # bag across the body
    front(p, b, -0.135, -0.105, 1.00, 1.05, ACC, 0.7); J = p.J['uaL']; pts = [(-0.150, 0.94, 0.095), (-0.040, 1.15, 0.140), (0.075, 1.36, 0.075), (0.080, 1.40, -0.040), (-0.030, 1.18, -0.135), (-0.150, 0.95, -0.090)]
    for a, c in zip(pts, pts[1:]): p.tube([a, c], (0.013, 0.013), (W('chest'), W('chest')), ACC, 3, 0.65, 1, False)
    p.loft([R((-0.200, 0.78, 0.0), 0.040, 0.105, 0.105, w=W('hips')), R((-0.192, 0.95, 0.0), 0.034, 0.098, 0.098, w=W('hips'))], 6, ACC, e=3, cap=(True, True), hn=5)
def handheld(p, side='R'): return p.J['ha' + side] + unit(p.J['ha' + side] - p.J['fa' + side]) * 0.085, W('ha' + side)
@extra('briefcase', 'MB')
def _(p, b): h, w = handheld(p); p.box(h + V(0, -0.155, 0.010), (0.034, 0.115, 0.165), w, ACC); p.box(h + V(0, -0.026, 0.010), (0.012, 0.018, 0.045), w, BLACK, 1, 1, False)
@extra('shopping', 'MFG')
def _(p, b): h, w = handheld(p); p.box(h + V(0, -0.190, 0.0), (0.052, 0.150, 0.110), w, ACC, top=WHITE); h, w = handheld(p, 'L'); p.box(h + V(0, -0.165, 0.0), (0.048, 0.125, 0.095), w, ACC2, top=WHITE)
@extra('handbag', 'FG')
def _(p, b): h, w = handheld(p, 'L'); p.loft([R(h + V(0, -0.215, 0), 0.040, 0.095, w=w), R(h + V(0, -0.090, 0), 0.034, 0.078, w=w)], 6, ACC, e=3, cap=(True, True), hn=5); p.tube([h + V(0, -0.090, 0.060), h + V(0, -0.005, 0.0), h + V(0, -0.090, -0.060)], (0.008, 0.008, 0.008), (w, w, w), ACC, 3, 0.7, 1, False)
@extra('coffee', 'MFBG')
def _(p, b): h, w = handheld(p); q = h + V(0.0, 0.0, 0.052); p.loft([R(q + V(0, 0, -0.030), 0.028, 0.028, w=w, t=V(0, 0, 1)), R(q + V(0, 0, 0.075), 0.038, 0.038, w=w, t=V(0, 0, 1), slot=WHITE)], 6, WHITE, e=2, cap=(True, True), hn=5); p.loft([R(q + V(0, 0, 0.0), 0.034, 0.034, w=w, t=V(0, 0, 1)), R(q + V(0, 0, 0.046), 0.038, 0.038, w=w, t=V(0, 0, 1))], 6, ACC, e=2, cap=(False, False), hull=False, d=1)
@extra('phone', 'MFBG')
def _(p, b): h, w = handheld(p); p.box(h + V(0.020, 0.010, 0.020), (0.009, 0.066, 0.036), w, BLACK); p.box(h + V(0.031, 0.010, 0.020), (0.003, 0.054, 0.028), w, PALE, 1.15, 1, False)
def gun(p, ln, stock):   # points the way the forearm points; the back of the hand is its top
    J = p.J; dn = unit(J['haR'] - J['faR']); w = W('haR'); f = unit(V(0, 0, 1) - dn * dn[2]); c = J['haR'] + dn * 0.075 + f * 0.040; rot = np.stack([np.cross(dn, f), dn, f], 1)
    p.box(c + dn * (ln / 2 - 0.02 - stock / 2), (0.019, ln / 2 + stock / 2 + 0.02, 0.024), w, BLACK, 1.25, rot=rot); p.box(c - f * 0.050 + dn * 0.0, (0.016, 0.022, 0.036), w, BLACK, 0.9, 0, False, rot=rot)
    if stock: p.box(c - f * 0.060 + dn * 0.085, (0.013, 0.020, 0.050), w, BLACK, 0.9, 0, False, rot=rot)
@extra('pistol', 'M')
def _(p, b): gun(p, 0.17, 0.0)
@extra('smg', 'M')
def _(p, b): gun(p, 0.30, 0.10)
@extra('camera', 'MB')
def _(p, b): z = (0.140 if b == 'M' else 0.215); p.box((0, 1.14, z + 0.030), (0.052, 0.036, 0.026), W('chest'), BLACK, 1.2); p.loft([R((0, 1.14, z + 0.054), 0.028, 0.028, w=W('chest'), t=V(0, 0, 1)), R((0, 1.14, z + 0.100), 0.030, 0.030, w=W('chest'), t=V(0, 0, 1))], 6, BLACK, e=2, cap=(False, True), hull=False); [p.tube([(s * 0.048, 1.165, z + 0.010), (s * 0.062, 1.405, 0.050)], (0.008, 0.008), (W('chest'), W('chest')), ACC2, 3, 1, 1, False) for s in (-1, 1)]
@extra('fanny', 'MB')
def _(p, b): z = ZF[b] * (1.0 if b == 'M' else 1.5); p.loft([R((0, 0.905, z + 0.020), 0.088, 0.046, 0.030, w=W('hips')), R((0, 0.985, z + 0.016), 0.080, 0.036, 0.026, w=W('hips', 'chest', 0.7))], 6, ACC, e=2.6, cap=(True, True), hn=5); p.loft([R((0, 0.940, 0), HW[b] * 1.12, ZF[b] * 1.14, ZB[b] * 1.08, w=W('hips')), R((0, 0.965, 0), HW[b] * 1.12, ZF[b] * 1.14, ZB[b] * 1.08, w=W('hips', 'chest', 0.8))], 8, ACC, e=2.5, cap=(False, False), hull=False, d=1)
@extra('scarf', 'MF')
def _(p, b): y = ROWS[b][-1][0]; p.loft([R((0, y - 0.035, 0.0), 0.116, 0.108, 0.112, w=W('chest'), sh=0.9), R((0, y + 0.035, 0.006), 0.108, 0.106, 0.098, w=W('chest', 'head', 0.7), sh=1.08), R((0, y + 0.075, 0.010), 0.082, 0.086, 0.072, w=W('chest', 'head', 0.6), sh=0.8)], 8, ACC2, e=2.1, cap=(False, True), hn=6); front(p, b, 0.018, 0.070, 1.08, y - 0.02, ACC2, 1.0, 0.024, 0.014, 0)
@extra('board', 'M')
def _(p, b): h, w = handheld(p, 'L'); q = V(0.052, 0.130, 0.0); rot = np.stack([V(1, 0, 0), V(0, 0, 1), V(0, -1, 0)], 1); p.loft([R(h + q + V(0.0, 0.0, -0.400), 0.012, 0.070, w=w, t=V(0, 0, 1)), R(h + q + V(0, 0, -0.300), 0.012, 0.098, w=w, t=V(0, 0, 1)), R(h + q + V(0, 0, 0.300), 0.012, 0.098, w=w, t=V(0, 0, 1)), R(h + q + V(0, 0, 0.400), 0.012, 0.070, w=w, t=V(0, 0, 1))], 6, ACC2, e=2.4, cap=(True, True), hn=6); [p.box(h + q + V(0.034, y, z), (0.020, 0.024, 0.026), w, WHITE, 1, 1, False) for y in (-0.050, 0.050) for z in (-0.250, 0.250)]
@extra('mat', 'F')
def _(p, b): z = -BK[b] - 0.066; p.loft([R((-0.210, 1.05, z), 0.058, 0.058, w=W('chest'), t=V(0.85, 0.52, 0), sh=1.15), R((0.190, 1.30, z), 0.058, 0.058, w=W('chest'), t=V(0.85, 0.52, 0), sh=1.15)], 7, ACC2, e=2, cap=(True, True), hn=6)
@extra('guitar', 'M')
def _(p, b): z = -BK[b] - 0.060; p.loft([R((0.030, 0.72, z), 0.120, 0.050, w=W('chest', 'hips', 0.6)), R((0.040, 0.84, z), 0.160, 0.056, w=W('chest', 'hips', 0.8)), R((0.030, 0.98, z), 0.108, 0.052, w=W('chest')), R((0.022, 1.12, z), 0.122, 0.050, w=W('chest')), R((-0.010, 1.26, z), 0.050, 0.040, w=W('chest')), R((-0.060, 1.66, z - 0.010), 0.036, 0.030, w=W('chest')), R((-0.070, 1.74, z - 0.010), 0.046, 0.030, w=W('chest'))], 6, BLACK, e=2.4, cap=(True, True), hn=6)
@extra('censor', 'MB')
def _(p, b):   # broadcast standards
    for bk in (0, 1):
        z = (0.165 if b == 'M' else 0.225) if not bk else -(0.150 if b == 'M' else 0.180); s = -1 if bk else 1
        for i in range(4):
            for j in range(3): x = (-0.128 + i * 0.064) * s; y = 0.775 + j * 0.064; p.patch([(x, y, z), (x + 0.064 * s, y, z), (x + 0.064 * s, y + 0.064, z), (x, y + 0.064, z)], W('hips'), SK, [1.30, 0.50, 0.92, 0.66, 1.12][(i * 3 + j * 2 + bk) % 5], 0)
@extra('cane', 'M')
def _(p, b): h, w = handheld(p); p.tube([h + V(0.004, -0.74, 0.08), h + V(0, 0.0, 0.0)], (0.012, 0.014), (w, w), ACC2, 4, 1, 0, True); p.tube([h + V(0, 0.0, -0.04), h + V(0, 0.010, 0.05)], (0.014, 0.014), (w, w), ACC2, 4, 0.8, 0, False)
@extra('glasses', 'M')
def _(p, b): [decal(p, *sorted((s * 0.010, s * 0.060)), 1.574, 1.616, BLACK, 1, 0.007) for s in (-1, 1)]; [decal(p, *sorted((s * 0.016, s * 0.054)), 1.580, 1.610, PALE, 1.15, 0.010) for s in (-1, 1)]
@extra('sunnies', 'M')
def _(p, b): [decal(p, *sorted((s * 0.006, s * 0.066)), 1.574, 1.618, BLACK, 1, 0.012) for s in (-1, 1)]; decal(p, -0.060, -0.030, 1.598, 1.612, PALE, 1.2, 0.015)
@extra('chain', 'MBG')
def _(p, b): [front(p, b, x - 0.013, x + 0.013, y - 0.013, y + 0.013, ACC, 1.1, 0.016, 0.012) for x, y in ((-0.066, 1.365), (-0.050, 1.325), (-0.026, 1.295), (0.0, 1.285), (0.026, 1.295), (0.050, 1.325), (0.066, 1.365))]
@extra('bandneck', 'M')
def _(p, b): p.loft([R((0, 1.365, 0.012), 0.128, 0.128, 0.104, w=W('chest')), R((0, 1.470, 0.010), 0.078, 0.080, 0.070, w=W('chest', 'head', 0.7))], 8, ACC, e=2.1, cap=(False, False), hn=6)
@extra('laptop', 'M')
def _(p, b): h, w = handheld(p, 'L'); p.box(h + V(0.030, 0.100, 0.010), (0.012, 0.110, 0.155), w, PALE, 1.05)

# dogs. Bones borrowed: front legs are upper arms, back legs thighs, the tail is a left hand
def dog(name, LY, FZ, BZ, HY, HZ, bw, bh, neck, head, snout, ears, tailup, leg, fluff=0.0):
    @extra(name, 'M')
    def f(p, b):
        b_ = W('hips'); y = LY + 0.03
        p.loft([R((0, y + 0.02, BZ - 0.075), bw * 0.55, bh * 0.55, w=b_, t=V(0, 0, 1)), R((0, y + 0.01, BZ - 0.01), bw * 0.98, bh * 0.98, w=b_, t=V(0, 0, 1)), R((0, y + 0.015, (FZ + BZ) / 2 - 0.02), bw * 0.86 + fluff, bh * 0.86 + fluff, w=b_, t=V(0, 0, 1), slot=TOP), R((0, y, FZ - 0.01), bw * 1.05 + fluff, bh * 1.12 + fluff, w=b_, t=V(0, 0, 1), slot=TOP), R((0, y + 0.01, FZ + 0.075), bw * 0.62, bh * 0.70, w=b_, t=V(0, 0, 1))], 7, HAIR, e=2.1, cap=(True, True), hn=6)
        p.loft([R((0, y + 0.02, FZ + 0.01), bw * 0.72, bh * 0.60, w=b_), R((0, HY - 0.035, HZ - 0.02), neck, neck, w=HD)], 6, HAIR, e=2, cap=(False, False), hn=5); p.loft([R((0, HY - 0.075, HZ - 0.05), neck * 1.22, neck * 1.22, w=HD), R((0, HY - 0.045, HZ - 0.035), neck * 1.18, neck * 1.18, w=HD)], 6, ACC, e=2, cap=(False, False), hull=False, d=1)
        p.loft([R((0, HY, HZ - 0.075), head * 0.72, head * 0.70, w=HD, t=V(0, 0, 1)), R((0, HY + 0.012, HZ - 0.01), head * 1.02, head, w=HD, t=V(0, 0, 1)), R((0, HY, HZ + 0.055), head * 0.80, head * 0.74, w=HD, t=V(0, 0, 1)), R((0, HY - 0.020, HZ + 0.062), snout[0], snout[0] * 0.8, w=HD, t=V(0, 0, 1), slot=TOP2 if name == 'frenchie' else HAIR), R((0, HY - 0.026, HZ + 0.055 + snout[1]), snout[0] * 0.78, snout[0] * 0.62, w=HD, t=V(0, 0, 1), slot=TOP2 if name == 'frenchie' else HAIR)], 6, HAIR, e=2.1, cap=(True, True), hn=6)
        p.box((0, HY - 0.012, HZ + 0.060 + snout[1]), (0.017, 0.013, 0.012), HD, BLACK, 1, 0, False)
        for s in (-1, 1):
            p.patch([(s * head * 0.36 - 0.013, HY + 0.018, HZ + 0.066), (s * head * 0.36 + 0.013, HY + 0.018, HZ + 0.066), (s * head * 0.36 + 0.013, HY + 0.044, HZ + 0.058), (s * head * 0.36 - 0.013, HY + 0.044, HZ + 0.058)], HD, BLACK)
            q = [V(s * head * 0.55, HY + head * 0.75, HZ + 0.02), V(s * head * 0.98, HY + head * 0.45, HZ - 0.03), V(s * (head * 0.98 + ears[0]), HY + head * 0.6 + ears[1], HZ - 0.005)]; i = [p.vert(v, HD) for v in q]; p.tri(i[0], i[1], i[2], TOP2, 1.0); p.tri(i[0], i[2], i[1], TOP2, 0.85); o = len(p.hv); c = sum(q) / 3; p.hv += [(v, unit(v - c), HD) for v in q]; p.ht += [(o, o + 1, o + 2), (o, o + 2, o + 1)]
        for z, bn in ((FZ, 'ua'), (BZ, 'th')):
            m = p.mark(); x = bw * 0.62; w = W(bn + 'L'); p.loft([R((x, 0.0, z + 0.010), leg * 1.12, leg * 1.35, w=w, sh=0.95), R((x, LY * 0.35, z), leg * 0.86, leg * 0.92, w=w), R((x, LY + 0.03, z), leg * 1.35 + fluff, leg * 1.7 + fluff, w=W(bn + 'L', 'hips', 0.6))], 5, HAIR, e=2.1, cap=(False, False), hn=4); p.mirror(m)
        t = W('haL'); p.loft([R((0, LY + 0.05 + tailup, BZ - 0.16), 0.010 + fluff * 0.9, 0.010 + fluff * 0.9, w=t), R((0, LY + 0.05 + tailup * 0.5, BZ - 0.13), 0.018 + fluff, 0.018 + fluff, w=t), R((0, LY + 0.045, BZ - 0.055), 0.022, 0.022, w=W('haL', 'hips', 0.5))], 4, HAIR, e=2, cap=(True, False), hn=4)
dog('hound', 0.36, 0.17, -0.19, 0.52, 0.26, 0.082, 0.094, 0.050, 0.074, (0.042, 0.075), (0.020, -0.075), 0.16, 0.026)
dog('sausage', 0.17, 0.22, -0.24, 0.30, 0.32, 0.066, 0.066, 0.044, 0.062, (0.034, 0.080), (0.022, -0.080), 0.10, 0.026)
dog('fluff', 0.30, 0.15, -0.17, 0.44, 0.22, 0.078, 0.082, 0.052, 0.084, (0.042, 0.040), (0.004, 0.050), 0.20, 0.026, 0.026)
dog('frenchie', 0.26, 0.13, -0.14, 0.40, 0.20, 0.088, 0.086, 0.058, 0.086, (0.056, 0.022), (0.002, 0.070), 0.03, 0.032)

# ------------------------------------------------------------------------------------------------------------------ colours
def C(h): return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))
def pal(s): return [C(x) for x in s.split()]
SKINS = pal('F6CDA4 EDB98C D79A68 B97B4C 8E5B38 6A412A F2C2A6'); HAIRS = pal('2A211F 4A3024 7A4E2C A66A34 E2B95E C9502C 2A211F 33261F'); DYED = pal('F06CB0 4FA6E8 9A5FD8 58C89A F2F0EA'); GREY = pal('C9CCD6 E4E4E8 9A9CA8')
BRIGHT = pal('E8473A 2F7FD0 F7B82E 2FA36B F4F0E4 8A4FC0 F07A2C 2E3242 3FB4B8 EE6FA0'); MUTE = pal('6E7F92 A9744C 4E6B58 B24E42 D9C9A4 3C4356 8C6A8E C98B3A'); JEAN = pal('3C5A8C 2C3E66 6C8FBE 23293A 4A4E5E'); DARK = pal('262A38 3A3440 1F2430 4A3E3A'); TAN = pal('C9A56C B08A5A 8C7654 6C7A5C DCC8A0')
SHOES = pal('F4F2EC E8473A 2A2A34 F4F2EC 3B82D0 F2C23A'); FORMAL = pal('2A2024 4A2E22 1E1E26'); BAGS = pal('B5702E 2E3242 E8473A E9DCC0 3FA090 F2B832')
# name, how common, body, walk, stand, tops, bottoms, heads, extras (piece, odds in 100), colours by slot, (shortest, tallest), flags
OLD, JOGS, WET, NOBAG = 1, 2, 4, 8
def Rz(name, w, body, walk, idle, tops, bots, hds, ex=(), tall=(0.96, 1.05), flags=0, **col): return dict(name=name, w=w, body=body, walk=walk, idle=idle, tops=tops, bots=bots, heads=hds, ex=ex, tall=tall, flags=flags, col=col)
MH = 'short quiff buzz curly mullet cap capback beanie bald baldbeard phones afro manbun'; FH = 'pony bob long wavy topknot lowbun pixie bigcurls'
RECIPES = [
 Rz('guy', 13, 'M', 'WalkM', 'IdleM', 'tee striped long jacket flannel', 'jeans slim shorts', MH, (('backpack', 18), ('sunnies', 12), ('sling', 8)), top=BRIGHT, top2=BRIGHT[::-1] + MUTE, bot=JEAN + TAN[:2]),
 Rz('hoodie', 7, 'M', 'WalkS', 'IdleM', 'hoodie track', 'baggy jeans', 'hoodup capback beanie short afro phones buzz', (('board', 16), ('chain', 20)), top=BRIGHT + DARK, top2=pal('F4F0E4 F7B82E'), bot=JEAN + DARK),
 Rz('techbro', 8, 'M', 'WalkM', 'IdleM', 'vest', 'slim smart', 'manbun short quiff buzz baldbeard', (('backpack', 45), ('glasses', 40), ('laptop', 25)), top=pal('39465C 5A6472 2E3242 6B7F6A'), top2=pal('BFD4EA F4F0E4 E6B8B0 C9DCC8'), bot=TAN + JEAN[:2], shoe=pal('F4F2EC B8C4CC E9DCC0')),
 Rz('suit', 7, 'M', 'WalkM', 'IdleM', 'suit', 'smart', 'short buzz quiff bald dad', (('briefcase', 55), ('glasses', 20)), top=pal('2B3148 3E4A66 4A4048 6A5A4A 24262E'), match=1, shoe=FORMAL, acc=pal('E8473A F7B82E 2F7FD0 2FA36B 7A4428')),
 Rz('tourist', 5, 'B', 'WalkH', 'IdlePhoto', 'loud', 'sandals', 'bucket visor capbeard cap dad', (('camera', 90), ('fanny', 80), ('sunnies', 45)), top=pal('E8473A 2F9FC0 F0A030 3FA36B E86FA0'), acc=pal('F4F0E4 F7D860 F4F0E4'), acc2=pal('F7D860 58C8A0 F4A0C0'), bot=TAN, shoe=pal('7A5030')),
 Rz('biguy', 5, 'B', 'WalkH', 'IdleM', 'tee tank striped hoodie track', 'jeans shorts baggy', 'capbeard bald baldbeard beanie buzz cap dad mullet', (('chain', 12),), top=BRIGHT + MUTE, top2=BRIGHT, bot=JEAN + DARK),
 Rz('oldman', 5, 'M', 'WalkO', 'IdleO', 'cardi', 'smart', 'flatcap dad fedora bald', (('cane', 60), ('glasses', 45)), (0.92, 0.97), OLD, top=pal('7A5A44 5C6E5C 8C4A40 6A6A84'), top2=pal('E9DCC0 C9D4E0'), hair=GREY, bot=TAN[1:4] + DARK, shoe=FORMAL),
 Rz('builder', 4, 'M', 'WalkM', 'IdleM', 'hiviz', 'jeans', 'hardhat', (('coffee', 25),), top=pal('F58A1E D8E83A'), top2=pal('3C4356 B24E42 F4F0E4'), bot=JEAN, shoe=pal('B5702E'), acc=pal('F7C52E F4F0E4 F58A1E')),
 Rz('leather', 3, 'M', 'WalkS', 'IdleM', 'leather', 'slim', 'leathercap', (('chain', 40),), (1.0, 1.08), top=pal('24222A'), bot=pal('24222A'), shoe=pal('1E1C22'), acc=pal('2A2830'), hair=HAIRS[:4]),
 Rz('naked', 2, 'M', 'WalkS', 'IdleHip', 'nude', 'bare', 'visor hippie bald dad', (('censor', 100), ('sunnies', 70)), hair=GREY + HAIRS[:3], shoe=pal('F4F2EC F06CB0'), acc=pal('F4F0E4 58C89A F7B82E')),
 Rz('nakedbig', 1, 'B', 'WalkH', 'IdleHip', 'nude', 'bare', 'visor bald baldbeard', (('censor', 100),), hair=GREY + HAIRS[:3], shoe=pal('F4F2EC F7B82E'), acc=pal('F06CB0 F7B82E')),
 Rz('robe', 2, 'M', 'WalkO', 'IdleM', 'robe', 'bare', 'dad curly baldbeard', (('coffee', 100),), top=pal('5A8CC8 C85A6A 6AA880 B8A0D8'), top2=pal('F4F0E4 F7E0B0'), shoe=pal('F4B8C8 B5702E')),
 Rz('burner', 4, 'M', 'WalkS', 'IdleM', 'tank long loud', 'jeans sandals baggy', 'hippie cowboy manbun', (('guitar', 40), ('sling', 40), ('sunnies', 40)), top=pal('C98B3A 8A4FC0 3FB4B8 E8473A'), acc=pal('E8473A F7B82E 8C5A34'), acc2=pal('F7D860 F4F0E4'), bot=TAN + JEAN[2:4]),
 Rz('cyclist', 3, 'M', 'WalkM', 'IdleHip', 'track', 'leggings_m shorts', 'helmet', (('sling', 50), ('sunnies', 60)), top=pal('F7E02E 3FD0C0 F0508A E8473A'), top2=pal('2E3242 F4F0E4'), bot=pal('24222A'), acc=pal('F4F0E4 E8473A 2F7FD0')),
 Rz('jogger', 4, 'M', 'WalkM', 'IdleHip', 'tank tee', 'shorts', 'short buzz visor capback phones', (), (0.98, 1.05), JOGS, top=BRIGHT, bot=pal('2E3242 E8473A 2F7FD0')),
 Rz('girl', 12, 'F', 'WalkF', 'IdleF', 'tee striped blouse jacket hoodie long', 'jeans boots flare slim', FH + ' cappony beret', (('tote', 30), ('handbag', 22), ('sling', 14)), (0.92, 1.0), top=BRIGHT + pal('F6C6D4 BFE0E8'), top2=BRIGHT[::-1], bot=JEAN),
 Rz('skirt', 7, 'F', 'WalkF', 'IdleF', 'blouse jacket long tee', 'pleat mini', FH + ' beret spacebuns', (('handbag', 45), ('coffee', 14)), (0.92, 1.0), top=BRIGHT + pal('F6C6D4'), top2=pal('F4F0E4 2E3242 F7B82E'), bot=BRIGHT + DARK, shoe=FORMAL + pal('E8473A')),
 Rz('dress', 6, 'F', 'WalkF', 'IdleF', 'dress', 'pleat', 'sunhat long wavy lowbun bigcurls sunhat', (('handbag', 40), ('tote', 20)), (0.92, 1.0), top=pal('F7C52E E8473A 3FB4B8 F06CA0 F4F0E4 2F7FD0 9ACB5A'), match=1, acc=pal('F0D890 F4F0E4 E8B070'), acc2=pal('E8473A 2E3242 F06CA0'), shoe=pal('B5702E F4F0E4')),
 Rz('coat', 6, 'F', 'WalkF', 'IdleF', 'coat puffer', 'boots', 'long bob lowbun beret wavy', (('scarf', 55), ('handbag', 45), ('coffee', 15)), (0.93, 1.0), top=pal('C99A5C B23A3A 3A4A6A E9DCC0 5C6E5C 8C5A7A'), top2=pal('F4F0E4 2E3242'), acc2=BRIGHT, bot=DARK + JEAN[1:2], shoe=FORMAL),
 Rz('yoga', 6, 'F', 'WalkF', 'IdleHip', 'crop tank', 'leggings', 'topknot pony topknot cappony', (('mat', 70), ('coffee', 30)), (0.93, 1.0), top=pal('F06CA0 3FB4B8 2E3242 F7B82E 9A5FD8'), bot=pal('2E3242 5A4A7A 2F6E7A 8C3A5A 3A3A44'), acc2=pal('9A5FD8 58C89A F06CA0 F58A1E')),
 Rz('boss', 5, 'F', 'WalkF', 'IdleF', 'blazer', 'pencil smart_f', 'lowbun bob long pixie', (('coffee', 40), ('handbag', 40), ('glasses', 30)), (0.94, 1.01), top=pal('2B3148 B23A4A F4F0E4 3E6A70 6A4A6A'), match=1, top2=pal('F4F0E4 F7D8C0'), shoe=FORMAL + pal('E8473A')),
 Rz('goth', 4, 'F', 'WalkS', 'IdleF', 'tank jacket hoodie', 'tutu boots', 'mohawk spacebuns pigtails pixie', (), (0.92, 1.0), top=pal('2A2430 8A2A4A 4A2A6A'), top2=pal('F4F0E4 E8473A'), bot=pal('2A2430 8A2A4A E8509A 5A3A8A'), acc=pal('F0409A 58E08A 4FC6F0 F7E02E'), acc2=pal('3A3040'), hair=DYED + HAIRS[:1], shoe=pal('1E1C22')),
 Rz('curvy', 7, 'G', 'WalkD', 'IdleHip', 'blouse tee dress jacket_g', 'flare jeans pencil leggings pleat', 'afro bigcurls wavy bob topknot long', (('handbag', 40), ('tote', 20), ('coffee', 14)), (0.93, 1.0), top=pal('E8473A F7B82E 3FB4B8 F06CA0 8A4FC0 2FA36B F58A1E'), bot=JEAN + pal('2E3242 5A2A4A')),
 Rz('clubber', 4, 'F', 'WalkF', 'IdleF', 'fur', 'mini', 'wavy long diva bob', (('handbag', 60),), (0.94, 1.02), top=pal('F4F0E4 F06CA0 C9A06C 9A5FD8 E8473A'), top2=pal('2A2430 F7C52E E8473A'), bot=pal('E8473A F7C52E 2A2430 C0C8D8'), shoe=pal('E8473A F7C52E 1E1C22')),
 Rz('queen', 2, 'G', 'WalkD', 'IdleHip', 'gown', 'gown', 'diva', (('handbag', 40),), (1.06, 1.12), top=pal('F0409A 8A4FC0 F7C52E 2FC0A0 E8303A'), match=1, acc=pal('F4F0E4 F7C52E 4FC6F0'), hair=pal('F2D060 F06CB0 E8482E F2F0EA 9A5FD8'), shoe=pal('F7C52E C0C8D8')),
 Rz('oldlady', 5, 'F', 'WalkO', 'IdleO', 'cardi coat', 'long', 'perm scarf perm', (('handbag', 60), ('shopping', 35), ('glasses', 45)), (0.86, 0.91), OLD, top=pal('B86A8A 6A8AA8 8C7A5A 9A5A4A 7A6A9A'), top2=pal('F4F0E4 E9DCC0'), bot=pal('5A5068 6A5A4A 4A5A6A 7A4A5A'), hair=GREY, acc=pal('C84A5A 5A8CC8 E9DCC0 8A5AA0'), shoe=FORMAL),
 Rz('joggerf', 3, 'F', 'WalkF', 'IdleHip', 'crop tank', 'leggings shorts', 'pony cappony', (), (0.93, 1.0), JOGS, top=pal('F0508A 58E0B0 F7E02E 4FA6E8'), bot=pal('2E3242 3A3A5A')),
 Rz('shopper', 4, 'F', 'WalkF', 'IdleF', 'blouse coat jacket', 'jeans boots', FH, (('shopping', 100), ('sunnies', 40)), (0.93, 1.0), top=BRIGHT + MUTE, acc=pal('F06CA0 F7C52E 2E3242 58C89A'), acc2=pal('E8473A F4F0E4 4FA6E8'), top2=pal('F4F0E4 2E3242'), bot=JEAN),
 # not for the street: who the game asks for by name
 Rz('cop', 0, 'M', 'WalkM', 'IdleM', 'cop', 'cargo', 'cop copshades', (), (1.0, 1.06), top=pal('3C62B4'), top2=pal('232C4C'), bot=pal('27304E'), shoe=pal('1C1C24'), acc=pal('F7CE4A'), acc2=pal('2C4076'), hair=HAIRS[:4]),
 Rz('copf', 0, 'F', 'WalkM', 'IdleM', 'cop', 'boots', 'copf', (), (0.95, 1.0), top=pal('3C62B4'), top2=pal('232C4C'), bot=pal('27304E'), shoe=pal('1C1C24'), acc=pal('F7CE4A'), acc2=pal('2C4076')),
 Rz('noose', 0, 'M', 'WalkM', 'IdleM', 'swat', 'cargo', 'swat', (), (1.02, 1.08), top=pal('2C303A'), top2=pal('4A505E'), bot=pal('2C303A'), shoe=pal('1A1A20'), acc=pal('3A3E4A')),
 Rz('fib', 0, 'M', 'WalkM', 'IdleM', 'suit', 'smart', 'fib', (), (1.0, 1.06), top=pal('262A36'), bot=pal('262A36'), shoe=pal('1A1A20'), acc=pal('1A1A22'), hair=HAIRS[:3]),
 Rz('army', 0, 'M', 'WalkM', 'IdleM', 'army', 'cargo', 'army', (), (1.0, 1.06), top=pal('707E4C'), top2=pal('4E5836'), bot=pal('626E44'), shoe=pal('3A2E22'), acc=pal('5E6A40')),
 Rz('gang', 0, 'M', 'WalkS', 'IdleM', 'hoodie track tank jacket', 'baggy jeans', 'bandana capback beanie hoodup buzz', (('chain', 45), ('bandneck', 25)), (0.98, 1.06), bot=DARK + JEAN[1:2], top2=pal('F4F0E4 2E3242')),
 Rz('gangbig', 0, 'B', 'WalkH', 'IdleM', 'tank track hoodie', 'baggy jeans', 'bandana bald beaniebeard', (('chain', 60),), (1.0, 1.06), bot=DARK, top2=pal('F4F0E4 2E3242')),
 Rz('clerk', 0, 'M', 'WalkM', 'IdleM', 'apron', 'jeans', 'cap short curly bald buzz', (), top=pal('F4F0E4 2FA36B E8473A'), top2=pal('E8473A 2FA36B 2F7FD0'), acc=pal('F7C52E E8473A'), bot=JEAN + DARK),
 Rz('clerkf', 0, 'F', 'WalkF', 'IdleF', 'apron', 'jeans', 'pony bob lowbun pixie', (), (0.93, 1.0), top=pal('F4F0E4 2FA36B E8473A'), top2=pal('E8473A 2FA36B 2F7FD0'), acc=pal('F7C52E E8473A'), bot=JEAN + DARK),
 Rz('banker', 0, 'M', 'WalkM', 'IdleM', 'suit', 'smart', 'short dad quiff bald', (('glasses', 40),), top=pal('2B3148 3E4A66 4A4048'), match=1, shoe=FORMAL, acc=pal('F7B82E 2FA36B E8473A')),
 Rz('bankerf', 0, 'F', 'WalkF', 'IdleF', 'blazer', 'pencil', 'lowbun bob long', (('glasses', 40),), (0.94, 1.0), top=pal('2B3148 B23A4A 3E6A70'), match=1, top2=pal('F4F0E4'), shoe=FORMAL),
 Rz('medic', 0, 'M', 'WalkM', 'IdleHip', 'hiviz', 'cargo', 'cap short curly', (), (0.98, 1.05), top=pal('EE4632'), top2=pal('F8F6EE'), bot=pal('2C4250'), shoe=pal('1E2228'), acc=pal('F8F6EE'), acc2=pal('EE4632'), hair=HAIRS[:5]),
 Rz('medicf', 0, 'F', 'WalkM', 'IdleHip', 'hiviz', 'boots', 'cappony lowbun pony', (), (0.93, 1.0), top=pal('EE4632'), top2=pal('F8F6EE'), bot=pal('2C4250'), shoe=pal('1E2228'), acc=pal('F8F6EE'), acc2=pal('EE4632')),
]
ALIAS = {'leggings_m': 'slim', 'smart_f': 'slim', 'jacket_g': 'blouse'}   # same idea, whatever this body has
SLOTNAME = {'skin': SK, 'hair': HAIR, 'top': TOP, 'top2': TOP2, 'bot': BOT, 'shoe': SHOE, 'acc': ACC, 'acc2': ACC2, 'white': WHITE, 'black': BLACK, 'pale': PALE, 'lip': LIP}
DEF = {SK: SKINS, HAIR: HAIRS, TOP: BRIGHT, TOP2: BRIGHT, BOT: JEAN, SHOE: SHOES, ACC: BAGS + BRIGHT[:4], ACC2: BRIGHT, WHITE: pal('F8F4EA'), BLACK: pal('201C28'), PALE: pal('D8DCE4'), LIP: pal('C8445A A83A4A D85A6A 8A2A4A')}

USE = dict(briefcase=1, shopping=3, handbag=2, coffee=9, phone=1, board=2, laptop=2, cane=17, glasses=4, sunnies=4, pistol=1, smg=1, tote=0)   # 1 right hand, 2 left hand, 4 face, 8 held out in front, 16 a stick
def pack():
    names = list(P); out = bytearray(b'CST1'); u = lambda f, *a: out.extend(struct.pack('<' + f, *a))
    u('I', len(BONES))
    for i, n in enumerate(BONES): out.extend(n.encode().ljust(8, b'\0')); u('bB', PARENT[i], UPPER[i])
    u('I', len(BODY))
    for b in BODY: [u('3f', *BODY[b][n]) for n in BONES]
    u('I', len(names)); stat = {}
    q = lambda x: int(round(max(-3.99, min(3.99, x)) * 8192))
    for nm in names:
        p = P[nm]; T = [t for t in p.t if not t[5]]; nn = 0; T += [t for t in p.t if t[5]]; pos = [v for v, _ in p.v]; wk = lambda w: (w[0], w[1] if w[2] < 0.999 else w[0], int(round(w[2] * 255)))
        pk = [(q(v[0]), q(v[1]), q(v[2])) for v in pos]; T = [t for t in T if len({pk[t[0]], pk[t[1]], pk[t[2]]}) == 3]; nn = sum(1 for t in T if not t[5])
        fn = [np.cross(pos[t[1]] - pos[t[0]], pos[t[2]] - pos[t[0]]) for t in T]; at = {}
        for k, t in enumerate(T):
            for i in t[:3]: at.setdefault(pk[i], []).append(k)
        key = {}; vv = []; tri = []
        for k, t in enumerate(T):   # a corner's normal: the faces round it that lean roughly the same way
            u0 = unit(fn[k]); c = []; sh = int(max(0, min(255, round(t[4] * 128 / 4) * 4)))
            for i in t[:3]:
                g = [m for m in at[pk[i]] if (unit(fn[m]) @ u0) > 0.06 and T[m][5] == t[5]]; n = unit(sum((fn[m] for m in g), np.zeros(3))); nq = tuple(int(round(x * 12)) * 10 for x in n)
                q_ = [T[m][4] for m in g if T[m][3] == t[3]]; mean = sum(q_) / len(q_); sh = int(max(0, min(255, round((t[4] if abs(t[4] - mean) > 0.16 or max(q_) - min(q_) > 0.24 else mean) * 128 / 6) * 6)))   # soft shade blends round a corner, a painted highlight stays crisp
                kk = (*pk[i], *wk(p.v[i][1]), t[3], sh, nq)
                if kk not in key: key[kk] = len(vv); vv.append(kk)
                c.append(key[kk])
            tri.append(c)
        out.extend(nm.encode().ljust(16, b'\0')); nvn = 1 + max([i for c in tri[:nn] for i in c], default=-1)
        hk = {}; hv = []; hm = []
        for ps, n, w in p.hv: hm.append(len(hv)); hv.append((ps, n, w))
        u('BBHHHHHH', BID[p.body], USE.get(p.name, 0) if nm.startswith('x_') else 0, len(vv), nvn, len(tri), nn, len(hv), len(p.ht))
        for k in vv: u('3h3bBBBBB', *k[:3], *[max(-127, min(127, x)) for x in k[8]], *k[3:8])
        for c in tri: u('3H', *c)
        for ps, n, w in hv: u('3h3bBBB', q(ps[0]), q(ps[1]), q(ps[2]), *[int(round(x * 127)) for x in n], *wk(w))
        for t in p.ht: u('3H', *t)
        stat[nm] = (len(vv), len(tri), nn, len(hv), len(p.ht))
    ix = {n: i for i, n in enumerate(names)}
    def pick(lst, b, kd):
        r = []
        for n in lst.split():
            for m in (n, ALIAS.get(n, n)):
                if kd + m + '.' + b in ix: r.append(ix[kd + m + '.' + b]); break
            else: raise SystemExit(f'no {n} for body {b}')
        return r
    u('I', len(RECIPES)); clips = []
    for r in RECIPES:
        b = r['body']; out.extend(r['name'].encode().ljust(12, b'\0')); out.extend(r['walk'].encode().ljust(12, b'\0')); out.extend(r['idle'].encode().ljust(12, b'\0'))
        u('BBBBff', r['w'], BID[b], r['flags'], r['col'].get('match', 0), *r['tall'])
        for l in (pick(r['bots'], b, 'b_'), pick(r['tops'], b, 't_'), pick(r['heads'], 'M', 'h_')): u('B', len(l)); [u('H', i) for i in l]
        ex = [(ix['x_' + n + '.' + (b if 'x_' + n + '.' + b in ix else 'M')], o) for n, o in r['ex']]; u('B', len(ex)); [u('HB', *e) for e in ex]
        for s in range(12):
            l = DEF[s]
            for k, v in r['col'].items():
                if k in SLOTNAME and SLOTNAME[k] == s: l = v
            u('B', len(l)); [u('3B', *c) for c in l]
    return out, stat
if __name__ == '__main__':
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import cast_clips
    out, st = pack(); out += cast_clips.pack(BONES, PARENT, BODY, P); open(sys.argv[1], 'wb').write(out)
    def tot(b, t, h, e=()): k = [st[x] for x in ('b_' + b, 't_' + t, 'h_' + h, *e)]; return tuple(sum(z[i] for z in k) for i in range(5))
    print(len(out), 'bytes', len(P), 'pieces', len(RECIPES), 'recipes'); print('a guy: verts tris near hullv hullt', tot('jeans.M', 'tee.M', 'short.M')); print('a queen:', tot('gown.G', 'gown.G', 'diva.M')); print('cop', tot('cargo.M', 'cop.M', 'cop.M')); print('swat', tot('cargo.M', 'swat.M', 'swat.M'))

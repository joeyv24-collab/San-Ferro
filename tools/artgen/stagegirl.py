"""Val on her stage, in pixels: her own body (assets/val.mdl), posed here move by move, lit, and brought down to a few dozen dots with an ink line round it.
Four costumes, all of them over the dress. usage: python3 tools/artgen/stagegirl.py -> tools/art/stagegirl.npz (stagebin.py packs it)"""
import sys, os, math, struct, ctypes, subprocess
import numpy as np; from PIL import Image; from scipy import ndimage as ND
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = HERE + '/../..'; sys.path.insert(0, ROOT + '/tools')
import clips; from clips import V, rx, ry, rz, ypr, m2q, unit, ORDER, PARENT
SO = '/tmp/stg/ras.so'; os.makedirs('/tmp/stg', exist_ok=True); subprocess.check_call(['gcc', '-O2', '-shared', '-fPIC', '-o', SO, HERE + '/ras.c', '-lm']); R = ctypes.CDLL(SO)
# ---- her
d = open(ROOT + '/assets/val.mdl', 'rb').read(); p = 4
def rd(f):
    global p; v = struct.unpack_from('<' + f, d, p); p += struct.calcsize('<' + f); return v if len(v) > 1 else v[0]
rd('I'); tw, th = rd('HH'); TEX = np.frombuffer(d, 'u1', tw * th * 4, p).reshape(th, tw, 4)[..., :3].astype(float) / 255; p += tw * th * 4; rd('I'); _, nc = rd('iI'); UV = np.frombuffer(d, '<f4', nc * 2, p).reshape(-1, 2).copy(); p += nc * 8; IX = np.frombuffer(d, '<u2', nc, p).astype(int); p += nc * 2
nv = rd('I'); VP = np.frombuffer(d, '<f4', nv * 3, p).reshape(-1, 3).astype(float); p += nv * 12; VB = np.frombuffer(d, 'u1', nv * 4, p).reshape(-1, 4).astype(int); p += nv * 4; VW = np.frombuffer(d, 'u1', nv * 4, p).reshape(-1, 4) / 255.; p += nv * 4; NM, HD = [], {}
for _ in range(rd('I')): n = d[p:p + 16].split(b'\0')[0].decode(); p += 16; rd('if'); HD[n] = np.array(rd('3f')); NM.append(n)
full = {n[:15]: n for n in ORDER}; NM = [full[n] for n in NM]; HD = {full[n]: h for n, h in HD.items()}
for n in ORDER:
    if n not in HD: HD[n] = HD[PARENT[n]]
main = np.array([NM[b] for b in VB[:, 0]]); soles = {}
for k in 'LR': m = np.isin(main, ['foot.' + k, 'toe.' + k]); q = VP[m]; soles[k] = q[q[:, 1] < q[:, 1].min() + .05] - HD['foot.' + k]
SK = clips.Skel(HD, soles); TAG = np.asarray(Image.open(ROOT + '/tools/val_wear.png')); LUM = TEX @ np.array([.30, .59, .11]); WARM = TEX[..., 0] - TEX[..., 2]
vtag = np.zeros(nv, int); tx = np.clip((UV[:, 0] * tw).astype(int), 0, tw - 1); ty = np.clip((UV[:, 1] * th).astype(int), 0, th - 1); votes = np.zeros((nv, 4)); np.add.at(votes, (IX, TAG[ty, tx]), 1); vtag = votes.argmax(1)
HAIRV = (main == 'spine.006') & (vtag == 3); HC = HD['spine.006'] + V(0, .07, .02); CHINY = HD['spine.006'][1] - .02; A, Lg = SK.A, SK.L
EYE = [V(s * .047, 1.592, .075) for s in (1, -1)]; MOUTH = V(.002, 1.525, .085)
# ---- a pose: metres, the pole up the middle (x = z = 0), she faces the room (+z); her right hand is on the left of the picture
#  at: hips   pel ch hd: turns (yaw, pitch, roll)   gL gR: where a hand goes   fL fR: where an ankle goes   kL kR: which way the knee points   eL eR: which way the elbow points   tL tR: turn of the foot
def solve(k):
    c = {}; pel = ypr(*k.get('pel', (0, 0, 0))); ch = pel @ ypr(*k.get('ch', (0, 0, 0))); hd = ypr(*k['hd']) if 'hd' in k else ch @ ypr(*k.get('hr', (0, 0, 0))); root = np.array(k['at'], float) - HD['spine']
    c['root'] = root; c['pel'], c['ch'], c['hd'] = m2q(pel), m2q(ch), m2q(hd); P_ = clips.torso(SK, root, pel, ch, hd)[1]
    for s in 'LR':
        sg = 1 if s == 'L' else -1; c['ank' + s] = np.array(k['f' + s], float); c['kp' + s] = unit(np.array(k.get('k' + s, pel @ V(sg * .1, 0, 1)), float)); c['foot' + s] = m2q(ypr(*k.get('t' + s, (sg * 12, 0, 0)))); c['toe' + s] = np.array([float(k.get('toe', 0))]); sh = P_['upper_arm.' + s]
        h = np.array(k['g' + s], float) if 'g' + s in k else sh + ch @ (V(sg * k['h' + s][0], k['h' + s][1], k['h' + s][2]) * A); c['hand' + s] = ch.T @ (h - sh); e = k.get('e' + s, (.5, -.5, -.6)); c['ep' + s] = ch.T @ unit(ch @ V(sg * e[0], e[1], e[2]))
    return clips.solve(SK, c)
def skin(k, verts=None):
    S = solve(k); M = np.stack([np.c_[S[n][0], S[n][1] - S[n][0] @ HD[n]] for n in NM]); P1 = np.c_[VP if verts is None else verts, np.ones(nv)]; o = sum(np.einsum('nij,nj->ni', M[VB[:, j]], P1) * VW[:, j:j + 1] for j in range(4)); return S, o
def hang(S, k, cos, sq=None):   # her hair does what hair does: the further from her scalp, the more it minds which way is down
    Rh, Ph = S['spine.006']; c0 = Ph + Rh @ (HC - HD['spine.006']); rel = VP[HAIRV] - HC; rel = rel if sq is None else sq(rel); dn = np.clip((HC[1] - .06 - VP[HAIRV][:, 1]) / .22, 0, 1); dn = dn * dn * (3 - 2 * dn); f = Rh @ V(0, 0, 1); yaw = math.degrees(math.atan2(f[0], f[2])) if np.hypot(f[0], f[2]) > .2 else 0
    sw = k.get('sw', (0, 0)); Rw = rz(sw[0]) @ rx(sw[1]) @ ry(yaw); q0, q1 = m2q(Rh), m2q(Rw); q1 = q1 if q0 @ q1 > 0 else -q1; out = np.zeros_like(rel)
    for i, (v, t) in enumerate(zip(rel, dn)): q = q0 + (q1 - q0) * t; n = np.linalg.norm(q); out[i] = (clips.q2m(q / n) if n > .05 else Rw) @ v
    return c0 + out
# ---- the moves
def cyc(n, f): return [f(i / n) for i in range(n)]
s_, c_ = lambda t: math.sin(2 * math.pi * t), lambda t: math.cos(2 * math.pi * t); HIP = HD['spine'][1]; AY = HD['foot.L'][1] + .005
def idle(t, rise=0): b = .012 * s_(t); return dict(at=(.34 + .025 * s_(t), HIP - .02 + b * .5, .02), pel=(-12, 0, 5 * s_(t) - 3), ch=(4, 2, -6 * s_(t)), hd=(-6 + 8 * s_(t), -2, 6 * s_(t + .1)), gR=(.09, 1.43 + b, .03), eR=(.7, -.4, -.3), gL=(.60 + .03 * s_(t), HIP + .10, .02), eL=(1, 0, -.3), fL=(.47, AY, .06), fR=(.27, AY, .02), tL=(24, 0, 0), tR=(-10, 0, 0), sw=(3 * s_(t - .2), 0))
def hold(t): b = .010 * s_(t); return dict(at=(.19, HIP + b, .03), pel=(-62, 4, -8), ch=(20, 0, 0), hd=(-10, -2, -6), gR=(.08, 1.62, .03), eR=(.6, -.5, .2), gL=(.08, 1.27, .03), eL=(.4, -.8, .2), fL=(.05, .33 + b, .04), kL=(.5, 0, .8), tL=(-60, 40, 0), fR=(.10, .18 + b, -.05), kR=(-.1, 0, 1), tR=(-70, 40, 0), sw=(4 * s_(t), 0))
def spin(t):   # once round. a: where she's got to
    a = 2 * math.pi * t; r = .33; x, z = r * math.cos(a), r * math.sin(a); ya = math.degrees(math.atan2(-math.cos(a), -math.sin(a))); tan = V(math.sin(a), 0, -math.cos(a)); out = V(math.cos(a), 0, math.sin(a)); f = ry(ya)
    hip = V(x, HIP + .02, z) + tan * .10; return dict(at=hip, pel=(ya + 18, 16, -14), ch=(-6, -8, 4), hd=(ya + 46, -14, -8), gR=out * .09 + V(0, 1.64, 0), gL=out * .09 + V(0, 1.30, 0), eR=(.5, -.6, .1), eL=(.5, -.6, .1), fR=out * .06 + V(0, .62, 0) + tan * .10, kR=-tan * .5 + out * 1.0 + V(0, .3, 0), tR=(ya, 50, 0), fL=hip + tan * .62 + out * .18 + V(0, -.50, 0), kL=out * .7 - V(0, .5, 0) - tan * .1, tL=(ya + 30, 70, 0), sw=(0, 0), swv=tan * .5 + out * .5)
def climb(t): s = s_(t); return dict(at=(.20, HIP + .02 + .03 * abs(s), 0), pel=(-78, 10, 0), ch=(0, -6, 0), hd=(-58, -22, 0), gR=(.08, 1.60 + .13 * s, -.02), gL=(.08, 1.60 - .13 * s, .03), eR=(.4, -.8, .1), eL=(.4, -.8, .1), fL=(.03, .40 - .09 * s, .05), fR=(.03, .40 + .09 * s, -.05), kL=(-.3, .1, .9), kR=(-.3, .1, -.9), tL=(-80, 30, 0), tR=(-80, 30, 0), sw=(5 * s, 0))
def hangs(t): s = s_(t); return dict(at=(.10 + .01 * s, 1.02, .10), pel=(0, 0, 180 + 5 * s), ch=(0, 0, 5 * s), hd=(14 * s, -6, 180 + 12 * s), gL=(-.34 + .07 * s, .30, .16), gR=(.50 + .07 * s, .30, .14), eL=(.9, 0, -.2), eR=(.9, 0, -.2), fL=(-.03, 1.68, .02), kL=(.3, .3, .9), fR=(.10, 1.38, -.10), kR=(.9, .5, .6), tL=(0, 120, 0), tR=(60, 90, 0), sw=(10 * s, 0))
def floorw(t): s, c = s_(t), c_(t); return dict(at=(.46, .15, .05), pel=(76, 82, 0), ch=(0, -34, 0), hd=(34 + 6 * s, -2, 5 * s), gL=(.98, .30, .05), gR=(.92, .30, .22), eL=(.3, -1, .2), eR=(.3, -1, .2), fL=(.10, .30 + .13 * s, .0), fR=(.10, .30 + .13 * c, .12), kL=(0, -1, .1), kR=(0, -1, .1), tL=(76, 170, 0), tR=(76, 170, 0), sw=(4 * s, 0))
def listen(t): s = s_(t); return dict(at=(.34, HIP - .05, .08), pel=(-4, 12, 0), ch=(-4, 24, 6), hd=(-10, 8 + 4 * s, 13), hR=(.42, .46, .30), eR=(1, .1, 0), gR=None, gL=(.54, HIP - .03, .10), eL=(1, .2, -.2), fL=(.47, AY, .0), fR=(.25, AY, .10), tL=(20, 0, 0), tR=(-14, 0, 0), sw=(3 * s, -14))
def bow(t): k = math.sin(math.pi * t); return dict(at=(.32, HIP - .05 - .16 * k, .0), pel=(0, 20 * k, 0), ch=(0, 32 * k, 0), hd=(0, 36 * k, 0), gR=(.02 - .22 * k, 1.20 + .12 * k, .10 - .1 * k), gL=(.64 + .26 * k, 1.05 + .25 * k, .05 - .05 * k), eL=(.6, -.4, -.4), eR=(.6, -.4, -.4), fL=(.43, AY, .14), fR=(.24, AY + .03 * k, -.06 - .14 * k), tL=(14, 0, 0), tR=(-14, 24 * k, 0), sw=(0, -18 * k))
def fall(t): s = s_(t * 2); return dict(at=(.42 + .2 * t, .80 - .25 * t, .06), pel=(20, 0, -24 - 50 * t), ch=(0, -10, -10), hd=(10, -18, -10), gL=(.75 + .2 * t, 1.5 - .3 * t + .1 * s, .1), gR=(.25 + .3 * t, 1.62 - .2 * t - .1 * s, .1), eL=(.8, .3, 0), eR=(.8, .3, 0), fL=(.30, .22 + .25 * t + .06 * s, .12), fR=(.10, .30 + .2 * t - .06 * s, -.02), kL=(.3, 0, 1), kR=(-.3, 0, 1), sw=(-60, 0))
def splat(t): return dict(at=(.46, .17, .05), pel=(70, 88, 0), ch=(0, 2, 0), hd=(80, 62, 10), gL=(1.28, .05, -.05), gR=(1.22, .05, .30), eL=(1, .1, 0), eR=(1, .1, 0), fL=(-.06, .52 + .05 * s_(t), -.02), fR=(-.02, .16, .16), kL=(0, -1, 0), kR=(0, -1, 0), tL=(76, 200, 0), tR=(76, 110, 0), sw=(-50, 0))
def sit(t): s = s_(t); return dict(at=(.44, .16, .0), pel=(58, -4, 0), ch=(-30, 10, 6 * s), hd=(8, 6, 12 * s), gL=(.52, .06, .34), gR=(.40, 1.04 + .01 * s, .20), eR=(1, .1, .1), eL=(.6, .2, -.6), fL=(1.02, .10, -.06), fR=(.96, .10, .10), kL=(.5, 1, .5), kR=(.5, 1, .7), tL=(76, 30, 0), tR=(76, 30, 0), sw=(8 * s, 0))
def walk(t): s, c = s_(t), c_(t); return dict(at=(.34, HIP - .03 + .012 * abs(s), .02), pel=(70, 2, 2 * s), ch=(-8 * c, 0, 0), hd=(36, -2, 2 * s), hR=(.18, -.90, .30 * c), gR=None, gL=None, hL=(.60, .52 + .05 * s, .35), eL=(1, -.3, 0), fL=(.34 + .20 * c, AY + max(0, -s) * .08, -.05), fR=(.34 - .20 * c, AY + max(0, s) * .08, .08), tL=(76, 16 * max(0, -s), 0), tR=(76, 16 * max(0, s), 0), kL=(1, 0, .1), kR=(1, 0, .1), sw=(-7, 0))
MOVES = [('idle', cyc(6, idle)), ('hold', cyc(4, hold)), ('spin', cyc(12, spin)), ('climb', cyc(6, climb)), ('hang', cyc(6, hangs)), ('floor', cyc(6, floorw)), ('listen', cyc(4, listen)), ('bow', [bow(x) for x in (.12, .28, .5)]), ('fall', [fall(x) for x in (.1, .5, .9)]), ('splat', cyc(2, splat)), ('sit', cyc(4, sit)), ('walk', cyc(6, walk))]
# ---- paint. five tones each, dark to light, under pink and white light
hx = lambda s: np.array([[int(q[i:i + 2], 16) for i in (0, 2, 4)] for q in s.split()], np.uint8)
MAT = {'skin': hx('7c4566 c98590 f2bfae ffe2cf fff6e8'), 'hair': hx('0a0814 19122a 2e2250 54408e a58cea'), 'dress': hx('23113f 47268a 7443c0 a071ea d6b6ff'), 'glove': hx('0f0a1a 221838 3c2b5c 644a92 9c80cc'), 'white': hx('4a4468 8580a4 bcbcd2 e6e8f2 ffffff'), 'orange': hx('5a1c14 a83a18 ec6a20 ff9c48 ffd08c'), 'grey': hx('1c1c2a 343648 545a70 7c849a aeb8c8'), 'pin': hx('262838 42465a 666c84 8e96ac c0c8d6'), 'tie': hx('3c0a1a 7a1226 c0242e ee4a40 ff8e70'),
       'red': hx('3a0812 7c1020 c82626 f4502e ff9a60'), 'redd': hx('240610 4c0a18 861420 b82a26 e05a3c'), 'cream': hx('6a3a3a b87658 eeb884 ffe0ae fff6d8'), 'gold': hx('4a2410 9a5618 e0982a ffd050 fff2a8'), 'steel': hx('20243a 485068 7e8aa4 b8c6da f2faff'), 'black': hx('08070e 14121e 221e30 383248 5a5270'), 'brown': hx('1e0e0c 40201a 6c3a26 9a5a36 cc8a54')}
KEYS = list(MAT); MI = {k: i for i, k in enumerate(KEYS)}; INK = (14, 8, 24)
def ball(c, r, mat, bone, n=10, sq=(1, 1, 1), turn=None):
    a = np.linspace(0, math.pi, n); b = np.linspace(0, 2 * math.pi, n * 2, endpoint=False); G = np.array([[V(math.sin(i) * math.cos(j), math.cos(i), math.sin(i) * math.sin(j)) for j in b] for i in a]); T = []
    for i in range(n - 1):
        for j in range(2 * n): j2 = (j + 1) % (2 * n); T += [G[i, j], G[i, j2], G[i + 1, j], G[i, j2], G[i + 1, j2], G[i + 1, j]]
    T = np.array(T); N = T / np.array(sq); N /= np.maximum(1e-9, np.linalg.norm(N, axis=1, keepdims=True)); Q = np.eye(3) if turn is None else ypr(*turn); return ((T * np.array(sq) * r) @ Q.T + np.array(c), N @ Q.T, mat, bone)
def rod(pts, r, mat, bone): return [ball(np.array(a) * (1 - t) + np.array(b) * t, r * (1 - .5 * (i + t) / len(pts)), mat, bone, 5) for i, (a, b) in enumerate(zip(pts, pts[1:])) for t in np.linspace(0, 1, 7)]
def box(c, h, mat, bone, turn=None):
    T, N = [], []
    for ax in range(3):
        for sg in (1, -1):
            u, w = (ax + 1) % 3, (ax + 2) % 3; q = []
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)): v = np.zeros(3); v[ax] = sg; v[u] = a; v[w] = b; q.append(v * np.array(h))
            n = np.zeros(3); n[ax] = sg; T += [q[0], q[1], q[2], q[0], q[2], q[3]]; N += [n] * 6
    Q = np.eye(3) if turn is None else ypr(*turn); return (np.array(T) @ Q.T + np.array(c), np.array(N) @ Q.T, mat, bone)
H_ = HD['spine.006']; CH = HD['spine.003']; PE = HD['spine']
def tight(r):   # hair squashed inside something round
    def f(rel): l = np.linalg.norm(rel, axis=1, keepdims=True); return rel * np.minimum(1, r / np.maximum(l, 1e-6))
    return f
def up(rel): q = rel.copy(); low = q[:, 1] < -.05; q[low, 1] = -.05 + (q[low, 1] + .05) * .12; q[low, 0] *= .85; q[low, 2] = np.minimum(q[low, 2], -.02) * .9; return q
LOB = [ball(HD['hand.' + s] + V(sg * .13, 0, 0), .105, 'red', 'hand.' + s, 8, (1.25, .72, .95)) for s, sg in (('L', 1), ('R', -1))] + [ball(HD['hand.' + s] + V(sg * .27, .0, .055), .062, 'red', 'hand.' + s, 7, (1.9, .7, .6), (sg * -12, 0, 0)) for s, sg in (('L', 1), ('R', -1))] + [ball(HD['hand.' + s] + V(sg * .25, .0, -.055), .046, 'redd', 'hand.' + s, 7, (1.8, .7, .6), (sg * 14, 0, 0)) for s, sg in (('L', 1), ('R', -1))]
for sg in (1, -1): LOB += rod([H_ + V(sg * .04, .20, .05), H_ + V(sg * .10, .36, .09), H_ + V(sg * .24, .44, .02), H_ + V(sg * .38, .38, -.10)], .021, 'red', 'spine.006') + [ball(H_ + V(sg * .065, .245, .06), .036, 'white', 'spine.006', 6), ball(H_ + V(sg * .068, .248, .092), .017, 'black', 'spine.006', 5)]
LOB += [ball(PE + V(0, .02 - i * .02, -.13 - i * .085), .115 - i * .012, 'red' if i % 2 == 0 else 'redd', 'spine', 7, (1.15, .7, .8)) for i in range(4)] + [ball(PE + V(x, -.06, -.50), .07, 'red', 'spine', 6, (.7, .25, 1.2), (x * 200, 0, 0)) for x in (-.09, 0, .09)] + [ball(CH + V(sg * (.13 + .012 * i), -.06 - .075 * i, .07), .024, 'redd', 'spine.002', 5, (2.6, .7, .7), (0, 0, sg * -24)) for sg in (1, -1) for i in range(3)]
AST = [box(CH + V(0, -.02, -.19), (.15, .19, .075), 'white', 'spine.003'), box(CH + V(0, -.07, .165), (.072, .045, .02), 'grey', 'spine.003')] + [ball(HD['foot.' + s] + V(0, -.02, .05), .095, 'white', 'foot.' + s, 7, (.8, .75, 1.3)) for s in 'LR'] + [ball(HD['hand.' + s] + V(sg * .05, 0, 0), .062, 'orange', 'hand.' + s, 6, (1.2, .9, 1)) for s, sg in (('L', 1), ('R', -1))] + [ball(CH + V(x, -.07, .185), .014, m, 'spine.003', 5) for x, m in ((-.04, 'tie'), (0, 'gold'), (.04, 'steel'))] + [ball(H_ + V(0, -.05, .0), .125, 'grey', 'spine.005', 8, (1, .35, 1))]
TAX = [ball(H_ + V(0, .235, -.03), .066, 'hair', 'spine.006', 7), box(HD['hand.L'] + V(.10, -.02, .03), (.012, .13, .095), 'brown', 'hand.L'), box(HD['hand.L'] + V(.115, -.02, .03), (.008, .11, .075), 'white', 'hand.L')]
SUITS = [dict(extra=[]), dict(extra=AST, puff=.030, hair=tight(.135)), dict(extra=TAX, hair=up), dict(extra=LOB, hair=tight(.125))]
def dressup(suit, tag, lum, warm, bv):   # which stuff a dot is made of, and how much lighter or darker than the rest of it
    off = np.zeros(tag.shape); m = np.full(tag.shape, MI['skin']); y, x, z = bv[..., 1], bv[..., 0], bv[..., 2]; ax = np.abs(x); head = y > 1.455
    if suit == 0: m[tag == 3] = MI['hair']; m[tag == 2] = MI['glove']; m[tag == 1] = MI['dress']; off[tag == 1] = np.clip((lum[tag == 1] - .41) * 7.5, -1.3, .9) - .7 * np.clip((.95 - y[tag == 1]) / .7, 0, 1) - .15; off[tag == 3] = np.clip((lum[tag == 3] - .17) * 6, -1.1, 1.0); ch = (tag != 3) & (y > 1.43) & (y < 1.475) & (ax < .09); m[ch] = MI['glove']; gem = ch & (ax < .022) & (z > .0); m[gem] = MI['gold']; return m, off
    body = ~head | (ax > .17)
    if suit == 1: m[tag == 3] = MI['hair']; m[body & (tag != 3)] = MI['white']; b = body & (((ax > .36) & (ax < .40)) | ((ax > .17) & (ax < .20)) | ((y > .93) & (y < .985) & (ax < .2)) | ((y > .26) & (y < .30))); m[b] = MI['orange']; return m, off
    if suit == 2:
        m[tag == 3] = MI['hair']; cl = body & (tag != 3); m[cl] = MI['grey']; st = cl & (np.floor((x + .3 * z + 5) / .030) % 2 == 0) & (ax < .2); off[st] = .5; v = cl & (y > 1.19) & (ax < .062 * np.clip((y - 1.19) / .2, 0, 1) + .012) & (z > 0); m[v] = MI['white']; t = v & (ax < .017); m[t] = MI['tie']; off[v | t] = 0; hand = cl & (ax > .55); m[hand] = MI['skin']; cf = cl & (ax > .53) & (ax <= .55); m[cf] = MI['white']; sh = (y < .09); m[sh & (tag == 2)] = MI['black']; lg = (y < .5) & (tag == 0); m[lg] = MI['skin']; return m, off
    m[:] = MI['red']; m[(tag == 0) & head & (ax < .1)] = MI['skin']; b = body & (np.floor((y + 5) / .085) % 2 == 0) & (ax < .2) & (y > .2); m[b] = MI['redd']; belly = body & (ax < .07) & (z > 0.02) & (y > .2) & (y < 1.32); m[belly] = MI['cream']; off[belly & (np.floor((y + 5) / .085) % 2 == 0)] = -1; return m, off
S_, CW, CHT, CX, FY, SS = 52.0, 176, 150, 72.5, 128, 6; PIT = math.radians(7)
def raster(tris, nrm, uv, sid, W_, H_i):
    n = len(tris) // 3; x = CX * SS + tris[:, 0] * S_ * SS; y = FY * SS - (tris[:, 1] * math.cos(PIT) - tris[:, 2] * math.sin(PIT)) * S_ * SS; z = -(tris[:, 2] * math.cos(PIT) + tris[:, 1] * math.sin(PIT)); v = np.ascontiguousarray(np.c_[x, y, z, nrm, uv].astype(np.float32).reshape(-1, 24)); rgb = np.zeros((H_i, W_, 3), 'u1'); zb = np.full((H_i, W_), 1e9, np.float32); nb = np.zeros((H_i, W_, 3), np.float32); ib = np.full((H_i, W_), -1, np.int32); ub = np.zeros((H_i, W_, 2), np.float32); q = lambda a: a.ctypes.data_as(ctypes.c_void_p); tid = np.full(n, -1, np.int32); one = np.ones(1, np.int32); tp = (ctypes.c_void_p * 1)(None); sid = np.ascontiguousarray(sid.astype(np.int32))
    R.ras(q(v), q(tid), q(sid), n, tp, q(one), q(one), W_, H_i, q(rgb), q(zb), q(nb), q(ib), q(ub)); return zb, nb, ib, ub
def normals(Vt): a = Vt[IX].reshape(-1, 3, 3); fn = np.cross(a[:, 1] - a[:, 0], a[:, 2] - a[:, 0]); N = np.zeros((nv, 3)); np.add.at(N, IX, np.repeat(fn, 3, 0)); return N / np.maximum(1e-9, np.linalg.norm(N, axis=1, keepdims=True))
N0 = normals(VP); BARY = {}
def frame(k, suit, mood):
    k = {a: b for a, b in k.items() if b is not None}; su = SUITS[suit]; verts = VP
    if su.get('puff'): f = np.where((vtag == 3) | (VP[:, 1] > 1.47), 0, su['puff'])[:, None]; verts = VP + N0 * f
    S, O = skin(k, verts); O[:, 1] = np.maximum(O[:, 1], .004 + .02 * np.tanh(np.minimum(O[:, 1], 0) * 4) * 0); O[HAIRV] = hang(S, k, suit, su.get('hair')); N = normals(O); tr, nr, sd = [O[IX]], [N[IX]], [np.zeros(len(IX) // 3)]; uv = [UV]; extra = []
    for i, (pt, pn, mat, bone) in enumerate(su['extra']): Rb, Pb = S[bone]; tr.append((pt - HD[bone]) @ Rb.T + Pb); nr.append(pn @ Rb.T); sd.append(np.full(len(pt) // 3, 10 + i)); uv.append(np.zeros((len(pt), 2))); extra.append(mat)
    pole = ball((0, 0, 0), 1, 'steel', '', 5); a = np.linspace(0, 2 * math.pi, 13); P0 = []
    for i in range(12): u, w = V(.046 * math.cos(a[i]), -1, .046 * math.sin(a[i])), V(.046 * math.cos(a[i + 1]), -1, .046 * math.sin(a[i + 1])); t = V(0, 5, 0); P0 += [u, w, u + t, w, w + t, u + t]
    P0 = np.array(P0); tr.append(P0); nr.append(np.zeros((len(P0), 3)) + V(0, 0, 1)); sd.append(np.full(len(P0) // 3, 9)); uv.append(np.zeros((len(P0), 2)))
    W_, Hh = CW * SS, CHT * SS; zb, nb, ib, ub = raster(np.concatenate(tr), np.concatenate(nr), np.concatenate(uv), np.concatenate(sd), W_, Hh); her = ib >= 0; on = her & (ib != 9); body = ib == 0
    ux = np.clip((ub[..., 0] * tw).astype(int), 0, tw - 1); uy = np.clip((ub[..., 1] * th).astype(int), 0, th - 1); mat = np.zeros(ib.shape, int); off = np.zeros(ib.shape); bv = BV[uy, ux]; m, o = dressup(suit, TAG[uy[body], ux[body]], LUM[uy[body], ux[body]], WARM[uy[body], ux[body]], bv[body]); mat[body] = m; off[body] = o
    for i, q in enumerate(extra): mat[ib == 10 + i] = MI[q]
    nl = np.linalg.norm(nb, axis=-1, keepdims=True); nn = nb / np.maximum(nl, 1e-6); L1 = unit(V(.45, .70, .62)); lam = nn @ L1; lev = np.select([lam > .80, lam > .38, lam > -.12], [3.25, 2.55, 1.6], .7) + off
    B = lambda a_: a_.reshape(CHT, SS, CW, SS, *a_.shape[2:]).swapaxes(1, 2).reshape(CHT, CW, SS * SS, *a_.shape[2:]); bo, bm, bl, bz, bp = B(on), B(mat), B(lev), B(zb), B(ib == 9); cov = bo.mean(-1); pol = bp.mean(-1) > .45; M = np.full((CHT, CW), -1); idx = np.zeros((CHT, CW), int); Z = np.full((CHT, CW), 9.)
    for y, x in zip(*np.where((cov >= .42) & ~pol)): q = bo[y, x]; mm = np.bincount(bm[y, x][q], minlength=len(KEYS)).argmax(); q = q & (bm[y, x] == mm); M[y, x] = mm; idx[y, x] = int(np.clip(round(float(np.median(bl[y, x][q]))), 0, 4)); Z[y, x] = np.median(bz[y, x][q])
    # stray dots take after their neighbours
    for _ in range(2):
        key = np.where(M >= 0, M * 8 + idx, -1)
        for y, x in zip(*np.where(M >= 0)):
            if y in (0, CHT - 1) or x in (0, CW - 1): continue
            nb4 = [key[y - 1, x], key[y + 1, x], key[y, x - 1], key[y, x + 1]]
            if key[y, x] not in nb4: g = [q for q in nb4 if q >= 0]; \
                (lambda b: (M.__setitem__((y, x), b // 8), idx.__setitem__((y, x), b % 8)))(max(set(g), key=g.count)) if g else None
    im = np.zeros((CHT, CW, 4), 'u1'); sol = M >= 0
    for i, n in enumerate(KEYS): q = M == i; im[q, :3] = MAT[n][idx[q]]; im[q, 3] = 255
    for dx, c, w in ((1, (255, 110, 190), .62), (-1, (120, 210, 255), .45)):   # the coloured lamps catch her edges
        e = sol & ~np.roll(sol, -dx, 1) & ~np.roll(pol, -dx, 1); im[e, :3] = (im[e, :3] * (1 - w) + np.array(c) * w * .95).astype('u1')
    deep = np.zeros_like(sol)
    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)): s2 = np.roll(sol, (-dy, -dx), (0, 1)); z2 = np.roll(Z, (-dy, -dx), (0, 1)); deep |= sol & s2 & (Z - z2 > .055)
    im[deep, :3] = (im[deep, :3] * .30 + np.array(INK) * .70).astype('u1')
    face(im, S, mood, suit, k, Z, M == MI['skin'])
    sol = im[..., 3] > 0; e = ND.binary_dilation(sol) & ~sol & ~pol; im[e, :3] = INK; im[e, 3] = 255; return im
def to2(p): return CX + p[0] * S_, FY - (p[1] * math.cos(PIT) - p[2] * math.sin(PIT)) * S_, -(p[2] * math.cos(PIT) + p[1] * math.sin(PIT))
def face(im, S, mood, suit, k, Z, bare):
    Rh, Ph = S['spine.006']; at = lambda q: to2(Ph + Rh @ (q - H_)); f = Rh @ V(0, 0, 1); u3 = Rh @ V(0, 1, 0); front = f[2] * math.cos(PIT) + f[1] * math.sin(PIT); ua = np.array([u3[0], -(u3[1] * math.cos(PIT) - u3[2] * math.sin(PIT))]); un = np.linalg.norm(ua)
    if suit == 1: helmet(im, at(HC + V(0, .0, .0)))
    if front < .12 or un < .25: return
    ua /= un; ra = np.array([-ua[1], ua[0]])
    def dot(cx, cy, x, y, c, a=1.0):
        q = np.array([cx, cy]) + ra * x + ua * y; X, Y = int(math.floor(q[0])), int(math.floor(q[1]))
        if 0 <= X < CW and 0 <= Y < CHT and im[Y, X, 3] and bare[Y, X]: im[Y, X, :3] = (im[Y, X, :3] * (1 - a) + np.array(c) * a).astype('u1')
    ink, wh, ir, sh = (26, 14, 34), (255, 250, 246), (74, 128, 214), (214, 120, 130)
    for s, q in zip((1, -1), EYE):
        x, y, z = at(q); vis = (Rh @ V(s * .55, 0, .84))[2]
        if vis < .05: continue
        wide = vis > .45; out = s   # which side of the eye is away from the nose
        if mood == 'shut':
            for i in (-1, 0, 1): dot(x, y, i, 0 if i else 0, ink)
        elif mood == 'x':
            for i, j in ((-1, -1), (1, 1), (0, 0), (-1, 1), (1, -1)): dot(x, y, i, j, ink)
        elif mood == 'wide':
            for i, j, c in ((-1, 1, wh), (0, 1, wh), (1, 1, wh), (-1, 0, wh), (0, 0, ink), (1, 0, wh), (-1, -1, wh), (0, -1, wh), (1, -1, wh)): dot(x, y, i, j, c)
        else:
            for i in ((-1, 0, 1) if wide else (0, 1) if s > 0 else (-1, 0)): dot(x, y, i, 1, ink)
            dot(x, y, 2 * out, 1, ink); dot(x, y, 0, 0, ir); dot(x, y, 0, -1, ir); dot(x, y, -out, 0, ink); dot(x, y, -out, -1, ir)
            if wide: dot(x, y, out, 0, wh); dot(x, y, out, -1, wh)
        if suit == 2 and mood != 'x':
            for i, j in ((-2, 1), (-2, 0), (-2, -1), (2, 1), (2, 0), (2, -1), (-1, 2), (0, 2), (1, 2), (-1, -2), (0, -2), (1, -2)): dot(x, y, i, j, (250, 214, 90))
        dot(x, y, out, -2, (255, 150, 150), .55)
    x, y, z = at(MOUTH)
    if mood in ('wide', 'x'):
        for i, j, c in ((0, 0, (120, 20, 40)), (1, 0, (120, 20, 40)), (0, -1, (190, 50, 60)), (1, -1, (190, 50, 60))): dot(x, y, i - .5, j, c)
    elif mood == 'grin':
        for i in (-1, 0, 1): dot(x, y, i, 0, (255, 255, 255)); dot(x, y, i, -1, (170, 40, 60))
    else: dot(x, y, 0, 0, (190, 60, 76)); dot(x, y, 1, 0, (190, 60, 76)); dot(x, y, -1, .9, (190, 60, 76), .6)
def helmet(im, c):
    cx, cy, _ = c; r = .215 * S_; yy, xx = np.mgrid[0:CHT, 0:CW]; d = np.hypot(xx + .5 - cx, yy + .5 - cy); ins = d < r - 1; q = ins & (im[..., 3] > 0); im[q, :3] = (im[q, :3] * .82 + np.array((120, 190, 255)) * .18).astype('u1'); e = ins & (im[..., 3] == 0); im[e] = (70, 92, 150, 255); ring = (d >= r - 1) & (d < r + .6); im[ring] = (230, 234, 246, 255); g = (d > r - 4.2) & (d < r - 2.6) & (xx + .5 < cx - r * .25) & (yy + .5 < cy - r * .1); im[g] = (236, 248, 255, 255)
# where on her body each dot of the picture is, so the costumes can be cut by the body and not by the dress
BV = np.zeros((th, tw, 3))
for t in range(len(IX) // 3):
    u = UV[t * 3:t * 3 + 3] * [tw, th]; x0, x1, y0, y1 = max(0, int(u[:, 0].min()) - 1), min(tw, int(u[:, 0].max()) + 2), max(0, int(u[:, 1].min()) - 1), min(th, int(u[:, 1].max()) + 2); gx, gy = np.meshgrid(np.arange(x0, x1), np.arange(y0, y1)); D = (u[1, 1] - u[2, 1]) * (u[0, 0] - u[2, 0]) + (u[2, 0] - u[1, 0]) * (u[0, 1] - u[2, 1])
    if abs(D) < 1e-9: continue
    l0 = ((u[1, 1] - u[2, 1]) * (gx + .5 - u[2, 0]) + (u[2, 0] - u[1, 0]) * (gy + .5 - u[2, 1])) / D; l1 = ((u[2, 1] - u[0, 1]) * (gx + .5 - u[2, 0]) + (u[0, 0] - u[2, 0]) * (gy + .5 - u[2, 1])) / D; l2 = 1 - l0 - l1; m = (l0 > -.3) & (l1 > -.3) & (l2 > -.3); BV[gy[m], gx[m]] = np.stack([l0[m], l1[m], l2[m]], 1) @ VP[IX[t * 3:t * 3 + 3]]
MOOD = dict(idle='easy', hold='easy', spin='grin', climb='easy', hang='grin', floor='grin', listen='easy', bow='shut', fall='wide', splat='x', sit='x', walk='grin')
if __name__ == '__main__':
    want = [int(a) for a in sys.argv[1:]] or [0, 1, 2, 3]; out = {}
    for su in want:
        fr = [frame(k, su, MOOD[n]) for n, ks in MOVES for k in ks]; out['suit%d' % su] = np.stack(fr); im = np.stack(fr); c = 12; rows = (len(fr) + c - 1) // c; sh = Image.new('RGB', (c * CW, rows * CHT), (92, 40, 66))
        for i, f in enumerate(fr): q = Image.fromarray(f); px = Image.new('RGBA', (CW, CHT)); ImageDraw = __import__('PIL.ImageDraw').ImageDraw; ImageDraw.Draw(px).rectangle((70, 0, 74, FY), fill=(170, 180, 210, 255)); sh.paste(px, ((i % c) * CW, i // c * CHT), px); sh.paste(q, ((i % c) * CW, i // c * CHT), q)
        sh.save('/tmp/plots/sg%d.png' % su); print('suit', su, len(fr), 'pictures')
    if len(want) == 4: np.savez_compressed(HERE + '/../art/stagegirl.npz', names=[n for n, ks in MOVES], count=[len(ks) for n, ks in MOVES], cx=CX, fy=FY, **out)

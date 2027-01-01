"""Gameplay clips for the three sisters, authored as code.

Every clip is a list of key poses (or a function of the stride phase). A small solver turns each pose into bone rotations
for a given skeleton: two-bone IK for arms and legs, soles kept on the ground, so the same clip fits short Nyx and tall Nexa.

Space: model units, Y up, facing +Z, her left is +X. Angles in degrees: yaw + turns left, pitch + leans forward, roll + drops the right side.
Lengths are in leg lengths (legs, body) or arm lengths (hands).
"""
import math
import numpy as np

SPINE = ['spine', 'spine.001', 'spine.002', 'spine.003', 'spine.004', 'spine.005', 'spine.006']
PARENT = {'spine': None, 'pelvis.L': 'spine', 'pelvis.R': 'spine', 'eye.l': 'spine.006', 'eye.r': 'spine.006'}
for _a, _b in zip(SPINE[1:], SPINE): PARENT[_a] = _b
for _s in 'LR':
    _c = 'spine.003'
    for _n in ('shoulder.', 'upper_arm.', 'upper_arm.%s.001', 'forearm.', 'forearm.%s.001', 'hand.'):
        _n = _n % _s if '%' in _n else _n + _s
        PARENT[_n] = _c; _c = _n
    _c = 'spine'
    for _n in ('thigh.', 'thigh.%s.001', 'shin.', 'shin.%s.001', 'foot.', 'toe.'):
        _n = _n % _s if '%' in _n else _n + _s
        PARENT[_n] = _c; _c = _n
ORDER = []
def _add(n):
    ORDER.append(n)
    for k, p in PARENT.items():
        if p == n: _add(k)
_add('spine')
def upper_mask(n):   # how much of a bone an upper-body layer (aiming, firing) owns
    if n.startswith(('thigh', 'shin', 'foot', 'toe', 'pelvis')) or n == 'spine': return 0.0
    return {'spine.001': 0.35, 'spine.002': 0.8}.get(n, 1.0)

V = lambda *a: np.array(a, float)
def unit(v): return v / max(1e-9, np.linalg.norm(v))
def rx(d): a = math.radians(d); c, s = math.cos(a), math.sin(a); return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
def ry(d): a = math.radians(d); c, s = math.cos(a), math.sin(a); return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
def rz(d): a = math.radians(d); c, s = math.cos(a), math.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
def ypr(y=0, p=0, r=0): return ry(y) @ rx(p) @ rz(r)
def m2q(m):
    K = np.array([[m[0,0]-m[1,1]-m[2,2], 0, 0, 0], [m[0,1]+m[1,0], m[1,1]-m[0,0]-m[2,2], 0, 0],
                  [m[0,2]+m[2,0], m[1,2]+m[2,1], m[2,2]-m[0,0]-m[1,1], 0], [m[2,1]-m[1,2], m[0,2]-m[2,0], m[1,0]-m[0,1], m[0,0]+m[1,1]+m[2,2]]]) / 3
    w, v = np.linalg.eigh(K); q = v[:, -1]
    return q if q[3] >= 0 else -q      # x y z w
def q2m(q):
    x, y, z, w = q / np.linalg.norm(q)
    return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
def frame(d, pole):
    d = unit(d); p = pole - d * (pole @ d)
    if np.linalg.norm(p) < 1e-4: p = np.cross(d, V(1, 0, 0))
    p = unit(p); return np.stack([d, p, np.cross(d, p)], 1)

class Skel:
    """bind joint positions (normalised units) + sole vertices of each foot"""
    def __init__(s, heads, soles):
        s.h = heads; s.soles = soles; s.leg = {}; s.arm = {}
        for k in 'LR':
            s.leg[k] = (np.linalg.norm(heads['shin.'+k] - heads['thigh.'+k]), np.linalg.norm(heads['foot.'+k] - heads['shin.'+k]))
            s.arm[k] = (np.linalg.norm(heads['forearm.'+k] - heads['upper_arm.'+k]), np.linalg.norm(heads['hand.'+k] - heads['forearm.'+k]))
        s.L = sum(s.leg['L']); s.A = sum(s.arm['R'])
        s.hipY = (heads['thigh.L'][1] + heads['thigh.R'][1]) / 2
        s.out = {'L': 1.0, 'R': -1.0}

def ik(a, target, l1, l2, pole):
    d = target - a; D = np.linalg.norm(d); D = min(max(D, abs(l1 - l2) + 1e-3), (l1 + l2) * 0.999); u = unit(d)
    x = (l1*l1 - l2*l2 + D*D) / (2*D); y = math.sqrt(max(0, l1*l1 - x*x))
    p = pole - u * (pole @ u); p = unit(p) if np.linalg.norm(p) > 1e-5 else unit(np.cross(u, V(1, 0, 0)))
    return a + u*x + p*y, a + u*D

# ---------------------------------------------------------------------------------------------------------- pose -> solved controls
# key pose fields (all optional):
#  root=(x,y,z) in legs   pel=(yaw,pitch,roll)   ch=(yaw,pitch,roll) chest relative to the pelvis   hd=(yaw,pitch,roll) absolute, or hr=... relative to the chest
#  fL/fR=(out, clearance, fwd, pitch, yaw_out) foot on or above the ground     lL/lR=(hip_flex, spread, knee, foot) leg by angles from the pelvis
#  aL/aR=(swing_fwd, spread, elbow[, twist_in]) arm by angles from the chest
#  hL/hR=(out, up, fwd) hand from its shoulder in chest axes   wL/wR= same in world axes   eL/eR = elbow direction (out, up, fwd)
#  l2r=(x,y,z) left hand placed relative to the right one, world axes      ry = yaw everything about the root
def controls(sk, k):
    R0 = ry(k.get('ry', 0)); c = {}
    root = R0 @ (V(*k.get('root', (0, 0, 0))) * sk.L)
    pel = R0 @ ypr(*k.get('pel', (0, 0, 0))); ch = pel @ ypr(*k.get('ch', (0, 0, 0)))
    hd = ch @ ypr(*k['hr']) if 'hr' in k else R0 @ ypr(*k.get('hd', (0, 0, 0)))
    c['root'] = root; c['pel'] = m2q(pel); c['ch'] = m2q(ch); c['hd'] = m2q(hd)
    P = torso(sk, root, pel, ch, hd)[1]
    for s in 'LR':
        o = sk.out[s]
        if 'l'+s in k:
            hip, spread, knee, foot = k['l'+s]
            T = pel @ rz(o*spread) @ rx(-hip); S = T @ rx(knee); F = S @ rx(foot)
            a = P['thigh.'+s] + T @ V(0, -sk.leg[s][0], 0) + S @ V(0, -sk.leg[s][1], 0)
            c['ank'+s] = a; c['foot'+s] = m2q(F); c['kp'+s] = unit(T @ V(0, 0, 1)); c['toe'+s] = np.array([0.0])
        else:
            x, cl, z, pit, yaw = (list(k.get('f'+s, (0.0, 0, 0, 0, 4))) + [4])[:5]
            F = R0 @ ry(o*yaw) @ rx(pit)
            base = R0 @ V(sk.h['thigh.'+s][0] + o*x*sk.L, 0, sk.h['foot.'+s][2] + z*sk.L)
            low = (sk.soles[s] @ F.T)[:, 1].min()
            c['ank'+s] = V(base[0], cl*sk.L - low, base[2]); c['foot'+s] = m2q(F)
            c['kp'+s] = unit(R0 @ ry(o*yaw*0.6 + k.get('pel', (0, 0, 0))[0]*0.5) @ V(o*k.get('kn', 0.06), 0, 1)); c['toe'+s] = np.array([float(k.get('toe'+s, 0))])
    ex = lambda s, v: V(sk.out[s]*v[0], v[1], v[2])
    for s in 'RL':
        sh = P['upper_arm.'+s]; o = sk.out[s]
        if 'a'+s in k:
            sw, sp, el, *tw = k['a'+s]; tw = tw[0] if tw else 0
            U = ch @ rz(o*sp) @ rx(-sw) @ ry(-o*tw); F = U @ rx(-el)
            h = sh + U @ V(0, -sk.arm[s][0], 0) + F @ V(0, -sk.arm[s][1], 0); pole = U @ V(0, 0, -1)
        else:
            if s == 'L' and 'l2r' in k: h = c['_hR'] + R0 @ (V(*k['l2r']) * sk.A)
            elif 'w'+s in k: h = sh + R0 @ (ex(s, k['w'+s]) * sk.A)
            else: h = sh + ch @ (ex(s, k.get('h'+s, (0.18, -0.93, 0.08))) * sk.A)
            e = ex(s, k.get('e'+s, (0.35, -0.6, -0.7))); pole = unit((R0 if ('w'+s in k or 'l2r' in k) else ch) @ e)
        c['_h'+s] = h
        c['hand'+s] = ch.T @ (h - sh); c['ep'+s] = ch.T @ pole
    del c['_hR'], c['_hL']
    return c

def torso(sk, root, pel, ch, hd):
    h = sk.h; Q = {'spine': pel}; P = {'spine': h['spine'] + root}
    qp, qc, qh = m2q(pel), m2q(ch), m2q(hd)
    Q['spine.001'] = q2m(nlerp(qp, qc, 0.33)); Q['spine.002'] = q2m(nlerp(qp, qc, 0.7)); Q['spine.003'] = ch
    Q['spine.004'] = q2m(nlerp(qc, qh, 0.4)); Q['spine.005'] = q2m(nlerp(qc, qh, 0.7)); Q['spine.006'] = hd
    for n in ORDER:
        if n in P: continue
        if n not in Q: Q[n] = Q[PARENT[n]]
        P[n] = P[PARENT[n]] + Q[PARENT[n]] @ (h[n] - h[PARENT[n]])
    return Q, P

def nlerp(a, b, t):
    if a @ b < 0: b = -b
    q = a + (b - a) * t; return q / np.linalg.norm(q)

def solve(sk, c):
    """controls -> {bone: (rotation 3x3, head position)}"""
    pel, ch, hd = q2m(c['pel']), q2m(c['ch']), q2m(c['hd']); h = sk.h
    Q, P = torso(sk, c['root'], pel, ch, hd)
    for s in 'LR':
        # leg
        a = P['thigh.'+s]; k, f = ik(a, c['ank'+s], *sk.leg[s], c['kp'+s])
        T = frame(k - a, c['kp'+s]) @ frame(h['shin.'+s] - h['thigh.'+s], V(0, 0, 1)).T
        S = frame(f - k, c['kp'+s]) @ frame(h['foot.'+s] - h['shin.'+s], V(0, 0, 1)).T
        F = q2m(c['foot'+s])
        for n, q in (('thigh.'+s, T), ('thigh.%s.001' % s, T), ('shin.'+s, S), ('shin.%s.001' % s, S), ('foot.'+s, F), ('toe.'+s, F @ rx(-float(c['toe'+s][0])))): Q[n] = q
        # arm: the collarbone follows a raised arm a little
        sh = P['upper_arm.'+s]; tgt = sh + ch @ c['hand'+s]
        up = max(0.0, unit(tgt - sh) @ (ch @ V(0, 1, 0)) + 0.15)
        Q['shoulder.'+s] = ch @ rz(sk.out[s] * 16 * up)
        a = P['upper_arm.'+s] = P['shoulder.'+s] + Q['shoulder.'+s] @ (h['upper_arm.'+s] - h['shoulder.'+s])
        pole = ch @ c['ep'+s]; e, w = ik(a, tgt, *sk.arm[s], pole)
        U = frame(e - a, pole) @ frame(h['forearm.'+s] - h['upper_arm.'+s], V(0, 0, -1)).T
        W = frame(w - e, pole) @ frame(h['hand.'+s] - h['forearm.'+s], V(0, 0, -1)).T
        for n, q in (('upper_arm.'+s, U), ('upper_arm.%s.001' % s, U), ('forearm.'+s, W), ('forearm.%s.001' % s, W), ('hand.'+s, W)): Q[n] = q
    for n in ORDER:
        if PARENT[n]: P[n] = P[PARENT[n]] + Q[PARENT[n]] @ (h[n] - h[PARENT[n]])
    return {n: (Q[n], P[n]) for n in ORDER}

# ---------------------------------------------------------------------------------------------------------- interpolation
QK = ('pel', 'ch', 'hd', 'footL', 'footR')
def between(cs, ts, t):
    """cubic through the key controls (rests at the ends, flows through the middle)"""
    if t <= ts[0]: return cs[0]
    if t >= ts[-1]: return cs[-1]
    i = max(j for j in range(len(ts)) if ts[j] <= t); u = (t - ts[i]) / (ts[i+1] - ts[i])
    def tan(j, f):
        if j == 0 or j == len(ts) - 1: return 0
        return (f(cs[j+1]) - f(cs[j-1])) / (ts[j+1] - ts[j-1])
    dt = ts[i+1] - ts[i]; h00, h10, h01, h11 = 2*u**3 - 3*u*u + 1, u**3 - 2*u*u + u, -2*u**3 + 3*u*u, u**3 - u*u
    out = {}
    for k in cs[0]:
        ref = cs[i][k]
        f = (lambda c, k=k, ref=ref: c[k] if c[k] @ ref >= 0 else -c[k]) if k in QK else (lambda c, k=k: c[k])
        v = h00*f(cs[i]) + h10*dt*tan(i, f) + h01*f(cs[i+1]) + h11*dt*tan(i+1, f)
        out[k] = v / np.linalg.norm(v) if k in QK else v
    return out

def mirror(k):
    m = {}
    for n, v in k.items():
        if n in ('pel', 'ch', 'hd', 'hr'): v = (-v[0], v[1], -v[2])
        elif n == 'root': v = (-v[0], v[1], v[2])
        elif n == 'ry': v = -v
        elif n[-1] in 'LR' and n != 'l2r': n = n[:-1] + ('R' if n[-1] == 'L' else 'L')
        m[n] = v
    return m
def up(base, **kw):
    """a pose with some of it changed. Naming a hand's place one way throws out any other way the base had of placing it"""
    d = dict(base)
    for s in 'LR':
        ways = ['a'+s, 'w'+s, 'h'+s] + (['l2r'] if s == 'L' else [])
        if any(w in kw for w in ways):
            for w in ways: d.pop(w, None)
    d.update(kw); return d

# ---------------------------------------------------------------------------------------------------------- locomotion
def ss(x): x = min(1, max(0, x)); return x*x*(3 - 2*x)
def gait(phase, stride, duty, lift, heading=0, lean=10, bounce=0.03, crouch=0.05, arm=42, elbow=95, spread=10, twist=8, drop=0.0, turn=0, width=-0.05, kick=62):
    """one instant of a running stride. phase 0 = left foot lands. heading: which way the ground goes by, relative to where she faces"""
    k = {}; hs, hc = math.sin(math.radians(heading)), math.cos(math.radians(heading)); back = hc < -0.3
    for s, p in (('L', phase % 1), ('R', (phase + 0.5) % 1)):
        reach = stride * duty / 2
        if p < duty:
            u = p / duty; d = reach * (1 - 2*u); c = 0; pit = -6*(1 - ss(u*4)) + 42*ss((u - 0.55)/0.45)
            c = 0
        else:
            u = (p - duty) / (1 - duty); d = -reach + 2*reach*(ss(u)*0.75 + u*0.25); c = lift * math.sin(math.pi * u**0.8)
            pit = 42 + (kick - 42)*math.sin(math.pi*min(1, u*2)*0.5) if u < 0.4 else kick*(1 - ss((u - 0.4)/0.5)) - 6*ss((u - 0.6)/0.4)
        if back: pit = -pit*0.25 + 12*ss((p - duty)/0.2 if p > duty else 0)
        if abs(hs) > 0.5: pit *= 0.55
        o = 1 if s == 'L' else -1
        fx = o*(d*hs); fz = d*hc
        if abs(hs) > 0.5: fz += (0.10 if o*hs > 0 else -0.10)     # sideways: one foot tracks in front of the other so the legs never pass through
        k['f'+s] = (width + fx, c, fz + 0.02, pit, 4 + o*turn*0.85); k['toe'+s] = max(0, pit)*0.75 if p < duty else 0
    w = 2*math.pi*phase; land = math.cos(2*(w - 2*math.pi*duty/2))     # + at mid stance
    k['root'] = (0, -crouch - bounce*land, 0); sw = math.cos(w)        # + when the left leg is forward
    k['pel'] = (turn - twist*sw*(1 if hc > -0.3 else -1), lean*0.7, 3.5*math.sin(w)); k['ch'] = (-turn + twist*2.1*sw*(1 if hc > -0.3 else -1), lean*0.45, -3*math.sin(w))
    k['hd'] = (0, lean*0.25 + 1.5*land, 0)
    for s, a in (('L', -sw), ('R', sw)): k['a'+s] = (arm*a + 4, spread, elbow + 14*a, 8)
    return k

RELAX = dict(root=(0, -0.012, 0), fL=(0, 0, 0.02, 0, 7), fR=(0, 0, -0.02, 0, 9), aL=(2, 9, 14), aR=(4, 9, 16))
READY = dict(root=(0, -0.07, 0), pel=(0, 4, 0), ch=(0, 3, 0), hd=(0, 2, 0), fL=(0.03, 0, 0.17, 0, 6), fR=(0.05, 0, -0.2, 6, 22))    # feet planted, left foot leading

# ---- guns (the right hand holds it; she faces what she shoots)
PISTOL = up(READY, ch=(10, 1, 0), pel=(12, 3, 0), hd=(0, 2, 0), wR=(-0.10, 0.02, 0.93), eR=(0.55, -0.8, 0), aL=(10, 24, 62, 20))
SMG = up(READY, ch=(18, 5, 0), pel=(12, 4, 0), hd=(0, 5, -3), wR=(-0.18, -0.15, 0.60), eR=(0.75, -0.65, 0), l2r=(0.05, -0.02, 0.32), eL=(0.45, -0.85, 0))
SHOTGUN = up(READY, ch=(26, 6, 0), pel=(16, 5, 0), hd=(0, 7, -6), wR=(-0.16, -0.13, 0.50), eR=(0.9, -0.4, 0), l2r=(0.07, 0.0, 0.50), eL=(0.4, -0.9, 0))

def one(*keys): return dict(keys=keys)

def loop(*keys): return dict(keys=keys, loop=True)
def punched():
    """Taking a punch. Each one opens on the instant it lands - head already round, arms already thrown - because that's the picture the game holds still on
    (peds.cpp and animator.h drop them straight into it); everything after is getting over it, or not."""
    C = {}; G = up(READY, root=(0, -0.09, 0), pel=(-18, 5, 0), ch=(-10, 8, 0), hd=(0, 6, 0), hL=(-0.10, -0.12, 0.44), hR=(-0.14, -0.14, 0.36), eL=(0.5, -0.9, 0), eR=(0.5, -0.9, 0))
    # a jab, straight on the nose: chin up, chest open, weight on the heels, half a step back, a hand up to check it's still there
    C['HitL'] = one((0, dict(root=(0, -0.05, -0.13), pel=(8, -17, 0), ch=(12, -20, 4), hd=(24, -46, 8), fL=(0.03, 0, 0.20, -22, 6), fR=(0.06, 0, -0.20, 4, 18), aL=(48, 58, 50), aR=(34, 64, 46))),
                    (0.05, dict(root=(0, -0.06, -0.17), pel=(8, -21, 0), ch=(12, -23, 4), hd=(28, -52, 9), fL=(0.03, 0.03, 0.22, -26, 6), fR=(0.06, 0, -0.22, 6, 18), aL=(58, 66, 42), aR=(44, 72, 38))),
                    (0.17, dict(root=(0, -0.10, -0.17), pel=(4, -6, 0), ch=(6, -2, 2), hd=(14, -16, 5), fL=(0.04, 0.10, -0.06, 4, 8), fR=(0.06, 0, -0.16, 2, 18), aL=(30, 48, 40), aR=(20, 50, 44))),
                    (0.30, dict(root=(0, -0.15, -0.09), pel=(-6, 12, 0), ch=(-8, 16, 0), hd=(-10, 20, -4), fL=(0.05, 0, -0.10, 0, 10), fR=(0.06, 0, -0.24, 12, 20), hR=(-0.24, -0.02, 0.26), eR=(1, -0.5, 0), aL=(18, 26, 50))),
                    (0.42, up(G, root=(0, -0.13, -0.04), ch=(-6, 12, 0), hd=(20, 10, 6), hR=(-0.22, -0.02, 0.28), eR=(1, -0.5, 0))), (0.50, up(G, hd=(-14, 8, -4))), (0.60, G))
    # a right hand with the shoulder behind it: the head goes first, the rest of them gets pulled round after it, one foot over the other
    C['HitR'] = one((0, dict(root=(0.04, -0.06, -0.12), pel=(-18, -6, -8), ch=(-30, -8, -14), hd=(-78, -12, -22), fL=(0.04, 0, 0.16, 0, 4), fR=(0.07, 0, -0.20, 8, 26), aL=(84, 62, 30), aR=(-34, 66, 36))),
                    (0.06, dict(root=(0.06, -0.08, -0.16), pel=(-28, -4, -10), ch=(-38, -4, -16), hd=(-98, -8, -26), fL=(0.02, 0.04, 0.16, 6, 0), fR=(0.08, 0, -0.22, 8, 30), aL=(96, 72, 20), aR=(-46, 76, 26))),
                    (0.18, dict(root=(0.09, -0.19, -0.16), pel=(-46, 12, -10), ch=(-34, 22, -12), hd=(-96, 24, -18), fL=(-0.16, 0, 0.14, 0, -14), fR=(0.13, 0, -0.26, 12, 40), aL=(56, 44, 40), aR=(-30, 62, 30))),
                    (0.32, dict(root=(0.06, -0.24, -0.09), pel=(-36, 24, -4), ch=(-18, 30, -4), hd=(-54, 36, -8), fL=(-0.06, 0.05, 0.20, 0, 0), fR=(0.12, 0, -0.24, 10, 34), hL=(-0.26, -0.04, 0.26), eL=(1, -0.5, 0), aR=(14, 40, 34))),
                    (0.46, dict(root=(0.02, -0.16, -0.02), pel=(-24, 14, 0), ch=(-12, 16, 0), hd=(-16, 18, 6), fL=(0.03, 0, 0.18, 0, 6), fR=(0.08, 0, -0.22, 6, 26), hL=(-0.24, -0.04, 0.28), eL=(1, -0.5, 0), hR=(-0.08, -0.30, 0.34), eR=(0.6, -0.8, -0.2))), (0.60, G))
    # under the ribs: folds round it, feet leave the ground a moment, and a while spent looking at the pavement
    C['HitGut'] = one((0, dict(root=(0, -0.05, -0.20), pel=(0, 26, 0), ch=(0, 42, 0), hd=(0, -4, 0), fL=(0.05, 0.05, 0.02, 14, 8), fR=(0.06, 0.04, -0.10, 18, 14), aL=(78, 26, 12), aR=(82, 30, 14))),
                      (0.05, dict(root=(0, -0.03, -0.25), pel=(0, 32, 0), ch=(0, 50, 0), hd=(0, 4, 0), fL=(0.05, 0.08, -0.02, 20, 8), fR=(0.06, 0.07, -0.14, 24, 14), aL=(90, 30, 8), aR=(94, 34, 10))),
                      (0.17, dict(root=(0, -0.24, -0.20), pel=(0, 38, 0), ch=(0, 46, 0), hd=(0, 48, 0), fL=(0.07, 0, 0.06, 0, 12), fR=(0.08, 0, -0.18, 4, 18), hL=(-0.26, -0.66, 0.20), hR=(-0.26, -0.60, 0.20), eL=(1, 0.1, -0.2), eR=(1, 0.1, -0.2))),
                      (0.34, dict(root=(0, -0.22, -0.14), pel=(4, 34, 0), ch=(4, 38, 4), hd=(10, 40, 6), fL=(0.07, 0, 0.08, 0, 12), fR=(0.08, 0, -0.18, 4, 18), hL=(-0.26, -0.62, 0.22), hR=(-0.24, -0.56, 0.22), eL=(1, 0.1, -0.2), eR=(1, 0.1, -0.2))),
                      (0.48, dict(root=(0, -0.15, -0.05), pel=(-10, 18, 0), ch=(-4, 20, 0), hd=(0, 12, 0), fL=(0.04, 0, 0.14, 0, 8), fR=(0.08, 0, -0.20, 4, 22), hL=(-0.22, -0.50, 0.28), hR=(-0.14, -0.22, 0.34), eL=(0.9, -0.3, -0.3), eR=(0.6, -0.8, -0.1))), (0.60, G))
    # round the back of the head: arms left behind, then two big steps to stay under it
    C['HitBk'] = one((0, dict(root=(0, -0.05, 0.14), pel=(0, 12, 0), ch=(0, -30, 0), hd=(0, -38, 0), fL=(0.03, 0, 0.22, 0, 6), fR=(0.04, 0.02, -0.14, 30, 12), aL=(-48, 58, 30), aR=(-54, 54, 28))),
                     (0.05, dict(root=(0, -0.06, 0.20), pel=(0, 20, 0), ch=(0, -24, 0), hd=(0, -26, 0), fL=(0.03, 0, 0.16, 8, 6), fR=(0.04, 0.08, -0.04, 30, 10), aL=(-60, 66, 20), aR=(-64, 62, 20))),
                     (0.16, dict(root=(0, -0.18, 0.20), pel=(0, 34, 0), ch=(0, 20, 0), hd=(0, 22, 0), fL=(0.03, 0, -0.06, 30, 6), fR=(0.04, 0, 0.40, 0, 8), aL=(70, 50, 24), aR=(20, 60, 30))),
                     (0.30, dict(root=(0, -0.16, 0.14), pel=(0, 24, 0), ch=(0, 18, 0), hd=(0, 10, 0), fL=(0.04, 0, 0.38, 0, 8), fR=(0.04, 0, 0.02, 20, 10), aL=(16, 46, 34), aR=(64, 46, 30))),
                     (0.44, dict(root=(0, -0.13, 0.05), pel=(-8, 12, 0), ch=(-4, 12, 0), hd=(0, 10, 0), fL=(0.03, 0, 0.24, 0, 6), fR=(0.05, 0, -0.12, 6, 18), hR=(-0.16, 0.10, -0.06), eR=(1, 0.1, 0.5), aL=(24, 26, 50))), (0.60, G))
    # one more and they're gone: guard round their knees, going round in small circles
    w = up(G, root=(0.03, -0.13, 0.0), pel=(-8, 10, 5), ch=(-4, 14, 6), hd=(14, 24, 14), fL=(0.06, 0, 0.14, 0, 12), fR=(0.10, 0, -0.18, 0, 26), hL=(0.0, -0.50, 0.42), hR=(0.06, -0.58, 0.32), eL=(0.7, -0.5, -0.5), eR=(0.7, -0.5, -0.5))
    C['Woozy'] = loop((0, w), (0.32, up(w, root=(0.01, -0.17, 0.05), pel=(-8, 18, -1), ch=(-4, 18, 0), hd=(-4, 34, 0))), (0.64, up(w, root=(-0.04, -0.13, 0.0), pel=(-8, 8, -6), ch=(-4, 12, -6), hd=(-20, 18, -14), hL=(0.04, -0.58, 0.36))), (0.96, up(w, root=(0, -0.10, -0.06), pel=(-8, -2, 0), ch=(-4, 4, 0), hd=(0, 2, 0))), (1.28, w))
    # ---- and not getting over it
    BACK = dict(floor=1, root=(0, -0.86, -0.18), pel=(0, -88, 0), ch=(0, -2, 0), hr=(18, 6, 0), lL=(26, 8, 48, 30), lR=(4, 12, 10, 30), aL=(20, 62, 40), aR=(-4, 40, 24))
    FRONT = dict(floor=1, root=(0, -0.88, 0.28), pel=(0, 88, 0), ch=(4, -4, 0), hr=(42, -8, 0), lL=(4, 10, 14, 52), lR=(30, 26, 62, 40), aL=(150, 30, 70), aR=(20, 34, 30))
    # off their feet: up on the toes, flat out in the air, shoulders first and the legs a beat behind
    C['FallK'] = one((0, dict(root=(0, 0.03, -0.10), pel=(6, -18, 0), ch=(6, -22, 0), hd=(8, -60, 4), fL=(0.03, 0.02, 0.12, 34, 6), fR=(0.05, 0, -0.12, 42, 14), aL=(30, 50, 26), aR=(20, 56, 26))),
                     (0.06, dict(root=(0, 0.08, -0.15), pel=(6, -28, 2), ch=(6, -24, 0), hd=(8, -74, 4), fL=(0.03, 0.10, 0.20, 24, 6), fR=(0.05, 0.05, -0.02, 40, 14), aL=(48, 66, 18), aR=(36, 72, 18))),
                     (0.18, dict(root=(0, 0.02, -0.18), pel=(6, -58, 4), ch=(4, -6, 0), hr=(6, -12, 4), lL=(56, 12, 36, 10), lR=(30, 16, 54, 10), aL=(78, 78, 14), aR=(66, 86, 12))),
                     (0.32, dict(root=(0, -0.38, -0.20), pel=(4, -84, 2), ch=(0, 8, 0), hr=(0, 28, 0), lL=(78, 14, 26, 0), lR=(58, 18, 44, 6), aL=(70, 92, 10), aR=(56, 98, 10))),
                     (0.40, up(BACK, root=(0, -0.87, -0.22), hr=(0, 32, 0), lL=(92, 16, 30, -4), lR=(72, 20, 40, 0), aL=(24, 96, 8), aR=(14, 100, 8))),
                     (0.54, up(BACK, root=(0, -0.79, -0.20), hr=(4, -8, 0), lL=(38, 14, 30, 12), lR=(18, 18, 18, 16), aL=(30, 84, 20), aR=(16, 86, 20))),
                     (0.66, up(BACK, root=(0, -0.87, -0.18), hr=(12, 10, 0), lL=(20, 10, 34, 24), lR=(2, 13, 6, 28), aL=(16, 70, 30), aR=(-4, 56, 20))), (0.82, BACK))
    # a hook: it takes the head, the head takes the rest. Half a turn and down on their face, pointing the other way (peds.cpp turns them round once they're lying there)
    C['FallSpin'] = one((0, dict(root=(0.03, -0.04, -0.10), pel=(-24, -6, -10), ch=(-36, -8, -16), hd=(-90, -14, -24), fL=(0.03, 0, 0.16, 6, 0), fR=(0.07, 0, -0.18, 12, 28), aL=(92, 66, 22), aR=(-44, 76, 26))),
                        (0.07, dict(ry=-34, root=(-0.02, 0.0, -0.13), pel=(-16, 0, -14), ch=(-36, -2, -14), hr=(-46, -6, -12), fL=(0.0, 0.08, 0.10, 20, 0), fR=(0.05, 0, -0.06, 36, 20), aL=(96, 84, 14), aR=(-50, 88, 18))),
                        (0.20, dict(ry=-104, root=(-0.17, -0.06, 0.04), pel=(-10, 26, -16), ch=(-30, 10, -8), hr=(-34, 8, -6), lL=(8, 14, 54, 26), lR=(-12, 14, 66, 34), aL=(86, 88, 18), aR=(-30, 90, 22))),
                        (0.32, dict(ry=-160, root=(-0.08, -0.44, 0.24), pel=(-4, 62, -6), ch=(-8, 4, 0), hr=(-6, -26, 0), lL=(2, 12, 30, 44), lR=(22, 20, 54, 40), aL=(118, 48, 50), aR=(96, 60, 40))),
                        (0.42, up(FRONT, ry=-180, root=(0, -0.87, 0.28), hr=(10, -24, 0), lL=(-6, 12, 40, 50), lR=(20, 26, 84, 40), aL=(140, 44, 74), aR=(70, 60, 50))),
                        (0.53, up(FRONT, ry=-180, root=(0, -0.81, 0.28), hr=(30, -6, 0), lL=(6, 10, 10, 52), lR=(30, 26, 44, 40))), (0.64, up(FRONT, ry=-180)), (0.74, up(FRONT, ry=-180)))
    # nobody home. Stands there, has a think about it, and goes over backwards like something that's been chopped
    def plank(d, **kw): a = math.radians(d); return up(dict(root=(0, math.cos(a) - 1, -math.sin(a)), pel=(0, -d, 0), ch=(0, -1, 0), hr=(0, -4, 0), lL=(0, 5, 2, 6), lR=(0, 6, 2, 6), aL=(4, 9, 6), aR=(4, 9, 6)), **kw)
    C['Timber'] = one((0, dict(root=(0, -0.04, -0.10), pel=(6, -12, 0), ch=(8, -16, 2), hd=(20, -46, 8), fL=(0.03, 0, 0.14, -14, 6), fR=(0.05, 0, -0.16, 2, 16), aL=(30, 44, 30), aR=(20, 48, 28))),
                      (0.05, dict(root=(0, -0.05, -0.13), pel=(6, -15, 0), ch=(8, -18, 2), hd=(24, -52, 9), fL=(0.03, 0.02, 0.15, -18, 6), fR=(0.05, 0, -0.16, 4, 16), aL=(40, 52, 24), aR=(28, 56, 24))),
                      (0.26, dict(root=(0, -0.012, 0.0), pel=(0, 2, 0), ch=(0, 3, 0), hd=(6, 14, 8), fL=(0.02, 0, 0.03, 0, 8), fR=(0.03, 0, -0.03, 0, 10), aL=(0, 7, 5), aR=(0, 7, 5))),
                      (0.48, dict(root=(0.05, -0.02, 0.04), pel=(5, 5, 6), ch=(2, 4, 4), hd=(-8, 16, 14), fL=(0.02, 0, 0.03, 0, 8), fR=(0.03, 0, -0.03, 0, 10), aL=(10, 10, 5), aR=(8, 3, 5))),
                      (0.72, dict(root=(-0.03, -0.015, -0.04), pel=(-3, -3, -4), ch=(0, -4, -4), hd=(4, -10, -10), fL=(0.02, 0, 0.03, 0, 8), fR=(0.03, 0, -0.03, 0, 10), aL=(-4, 4, 5), aR=(-2, 11, 5))),
                      (0.88, plank(13)), (1.02, plank(42)), (1.12, up(BACK, root=(0, -0.87, -1.0), hr=(0, 4, 0), lL=(6, 6, 2, 14), lR=(4, 7, 2, 14), aL=(6, 16, 6), aR=(4, 16, 6))),
                      (1.20, up(BACK, root=(0, -0.81, -1.0), hr=(0, 26, 0), lL=(20, 8, 14, 14), lR=(14, 9, 10, 14), aL=(16, 50, 14), aR=(10, 52, 14))), (1.32, up(BACK, root=(0, -0.87, -1.0), hr=(10, 8, 0), lL=(18, 8, 30, 26), lR=(4, 11, 8, 28), aL=(16, 58, 30), aR=(-2, 44, 20))), (1.46, up(BACK, root=(0, -0.86, -1.0))))
    return C
def clip_list():
    C = {}
    # ---- running
    C['Jog'] = dict(cycle=lambda p: gait(p, 1.50, 0.40, 0.20, lean=9, arm=40, elbow=86, bounce=0.028, crouch=0.045, kick=52, spread=19, twist=11), stride=1.50, n=20)
    C['Run'] = dict(cycle=lambda p: gait(p, 2.05, 0.30, 0.34, lean=21, arm=66, elbow=96, bounce=0.036, crouch=0.06, twist=15, kick=78, spread=24), stride=2.05, n=20)
    C['AimF'] = dict(cycle=lambda p: gait(p, 1.40, 0.44, 0.15, lean=5, arm=0, elbow=80, bounce=0.016, crouch=0.09, twist=5, kick=40), stride=1.40, n=20)
    C['AimB'] = dict(cycle=lambda p: gait(p, 1.15, 0.48, 0.13, heading=180, lean=2, arm=0, elbow=80, bounce=0.015, crouch=0.09, twist=4, kick=30), stride=1.15, n=20)
    C['AimL'] = dict(cycle=lambda p: gait(p, 1.05, 0.46, 0.13, heading=90, lean=4, arm=0, elbow=80, bounce=0.016, crouch=0.10, twist=3, turn=38, width=0.0, kick=30), stride=1.05, n=20)
    C['AimR'] = dict(cycle=lambda p: gait(p, 1.05, 0.46, 0.13, heading=-90, lean=4, arm=0, elbow=80, bounce=0.016, crouch=0.10, twist=3, turn=-38, width=0.0, kick=30), stride=1.05, n=20)
    C['RunStart'] = one((0, RELAX), (0.08, dict(root=(0, -0.13, -0.02), pel=(0, 16, 0), ch=(-8, 12, 0), hd=(0, 4, 0), fL=(0, 0, 0.10, 0, 4), fR=(0, 0, -0.14, 18, 6), aL=(-28, 12, 70), aR=(24, 10, 60))),
                        (0.22, up(gait(0.02, 2.05, 0.30, 0.34, lean=24, arm=55, elbow=100))))
    skid = dict(root=(0, -0.20, -0.16), pel=(-14, -15, 0), ch=(10, 2, 0), hd=(0, 6, 0), fL=(0.03, 0, 0.42, -16, 8), fR=(0.05, 0, 0.02, 22, 24), aL=(48, 46, 40), aR=(-22, 52, 48))
    C['RunStop'] = one((0, gait(0.0, 2.05, 0.30, 0.34, lean=10, arm=50)), (0.10, skid), (0.22, up(skid, root=(0, -0.17, -0.10), pel=(-10, -8, 0))),
                       (0.36, up(RELAX, root=(0, -0.05, 0.02), pel=(-2, 7, 0), ch=(2, 5, 0), fL=(0, 0, 0.12, 0, 7), aL=(16, 20, 34), aR=(6, 18, 30))), (0.5, RELAX))
    # ---- guns: held, fired, drawn, put away (upper-body layers; the legs come from the running clips or the stance here)
    def breathe(p, a=0.006): return (dict(p), up(p, root=(0, p['root'][1] - a, 0), ch=(p['ch'][0], p['ch'][1] + 1.2, 0)), dict(p))
    for n, p in (('Pistol', PISTOL), ('Smg', SMG), ('Shotgun', SHOTGUN)):
        a, b, _ = breathe(p); C[n] = dict(keys=((0, a), (0.8, b), (1.6, a)), loop=True)
    C['PistolFire'] = one((0, PISTOL), (0.045, up(PISTOL, wR=(-0.06, 0.17, 0.82), eR=(0.7, -0.6, 0), ch=(4, -4, 0), hd=(0, -1, 0), aL=(4, 30, 66, 20))), (0.13, up(PISTOL, wR=(-0.09, 0.05, 0.90))), (0.24, PISTOL))
    C['SmgFire'] = one((0, SMG), (0.03, up(SMG, wR=(-0.17, -0.11, 0.53), ch=(15, 2, 0), hd=(0, 4, -3))), (0.09, SMG))
    kick = up(SHOTGUN, wR=(-0.10, 0.00, 0.36), ch=(16, -9, 0), pel=(12, -2, 0), root=(0, -0.09, -0.05), hd=(0, -3, -4), l2r=(0.06, 0.10, 0.50))
    C['ShotgunFire'] = one((0, SHOTGUN), (0.06, kick), (0.22, up(SHOTGUN, wR=(-0.16, -0.17, 0.47))), (0.34, up(SHOTGUN, wR=(-0.16, -0.20, 0.47), l2r=(0.07, -0.01, 0.30), ch=(30, 7, 0))),
                           (0.46, up(SHOTGUN, wR=(-0.16, -0.19, 0.47), l2r=(0.07, 0.0, 0.52))), (0.60, SHOTGUN))
    hip = up(RELAX, root=(0, -0.05, 0), ch=(-10, 6, 0), hd=(0, 4, 0), hR=(0.20, -0.72, -0.10), eR=(0.5, 0.1, -1), aL=(12, 22, 40), fL=(0.02, 0, 0.10, 0, 6), fR=(0.03, 0, -0.10, 0, 14))
    C['Draw'] = one((0, RELAX), (0.09, hip), (0.17, up(PISTOL, wR=(0.02, -0.32, 0.55), eR=(0.6, -0.6, -0.4))), (0.28, PISTOL))
    C['Holster'] = one((0, PISTOL), (0.14, up(PISTOL, wR=(0.06, -0.50, 0.42), eR=(0.6, -0.4, -0.7), ch=(0, 5, 0))), (0.28, hip), (0.45, RELAX))
    # ---- fists. Jab (left), cross (right), then a spinning hook with everything behind it
    GUARD = up(READY, root=(0, -0.09, 0), pel=(-18, 5, 0), ch=(-10, 8, 0), hd=(0, 6, 0), hL=(-0.10, -0.12, 0.44), hR=(-0.14, -0.14, 0.36), eL=(0.5, -0.9, 0), eR=(0.5, -0.9, 0))
    C['PunchL'] = one((0, GUARD), (0.07, up(GUARD, pel=(-26, 5, 0), ch=(-18, 6, 0), hL=(0.02, -0.18, 0.28), root=(0, -0.10, -0.04))),
                      (0.15, up(GUARD, pel=(-34, 9, 0), ch=(-30, 6, 0), root=(0, -0.11, 0.10), wL=(-0.10, 0.03, 0.98), eL=(0.8, -0.5, 0), fL=(0.03, 0, 0.32, 0, 4), hR=(-0.16, -0.06, 0.34))),
                      (0.21, up(GUARD, pel=(-33, 9, 0), ch=(-29, 6, 0), root=(0, -0.11, 0.10), wL=(-0.12, 0.02, 0.96), eL=(0.8, -0.5, 0), fL=(0.03, 0, 0.32, 0, 4), hR=(-0.16, -0.06, 0.34))), (0.34, GUARD))
    C['PunchR'] = one((0, GUARD), (0.08, up(GUARD, pel=(-34, 3, 0), ch=(-26, 4, 0), hR=(0.12, -0.20, 0.10), root=(0, -0.11, -0.06))),
                      (0.17, up(GUARD, pel=(26, 12, 0), ch=(34, 8, 0), root=(0, -0.13, 0.16), wR=(-0.16, 0.04, 0.99), eR=(0.9, -0.3, 0), hL=(-0.06, -0.10, 0.28), fL=(0.03, 0, 0.34, 0, 4), fR=(0.03, 0, -0.18, 34, 6), toeR=26)),
                      (0.24, up(GUARD, pel=(28, 12, 0), ch=(36, 8, 0), root=(0, -0.13, 0.16), wR=(-0.20, 0.02, 0.96), eR=(0.9, -0.3, 0), hL=(-0.06, -0.10, 0.28), fL=(0.03, 0, 0.34, 0, 4), fR=(0.03, 0, -0.18, 34, 6), toeR=26)), (0.40, GUARD))
    C['PunchX'] = one((0, GUARD), (0.12, up(GUARD, pel=(-46, 8, 0), ch=(-40, 12, 0), hd=(-6, 8, 0), root=(0, -0.20, -0.08), hR=(0.35, -0.55, -0.12), eR=(0.6, -0.3, -0.8), hL=(-0.05, -0.02, 0.42))),
                      (0.22, up(GUARD, pel=(20, 4, 0), ch=(34, -4, 0), root=(0, -0.05, 0.20), wR=(-0.05, 0.28, 0.80), eR=(1, -0.3, 0.2), hL=(0.10, -0.30, 0.20), fL=(0.03, 0, 0.36, 0, 4), fR=(0.03, 0, -0.10, 40, 4), toeR=30)),
                      (0.31, up(GUARD, pel=(48, -4, 0), ch=(48, -10, 0), hd=(14, -4, 0), root=(0, 0.0, 0.22), wR=(-0.75, 0.62, 0.35), eR=(0.6, 0.1, 0.8), hL=(0.24, -0.42, 0.02), fL=(0.03, 0, 0.36, 4, 8), fR=(0.02, 0, 0.0, 44, 0), toeR=32)),
                      (0.46, up(GUARD, pel=(14, 6, 0), ch=(12, 4, 0), root=(0, -0.10, 0.12), fL=(0.03, 0, 0.30, 0, 6), fR=(0.05, 0, -0.10, 14, 18))), (0.62, GUARD))
    C['Guard'] = dict(keys=((0, GUARD), (0.35, up(GUARD, root=(0, -0.075, 0.01), hL=(-0.10, -0.10, 0.45))), (0.7, GUARD)), loop=True)
    # ---- getting hurt
    C['HitF'] = one((0, RELAX), (0.06, dict(root=(0, -0.08, -0.10), pel=(8, -9, 0), ch=(16, -20, 4), hd=(6, 12, 6), fL=(0.02, 0, 0.10, -8, 6), fR=(0.04, 0, -0.20, 8, 18), aL=(34, 34, 58), aR=(18, 44, 50))),
                    (0.18, dict(root=(0, -0.12, -0.10), pel=(5, 4, 0), ch=(8, 12, 2), hd=(4, 14, 2), fL=(0.02, 0, 0.06, 0, 6), fR=(0.04, 0, -0.24, 8, 18), hR=(-0.34, -0.42, 0.30), aL=(20, 24, 40))), (0.38, RELAX))
    C['HitB'] = one((0, RELAX), (0.06, dict(root=(0, -0.07, 0.10), pel=(-6, 10, 0), ch=(-10, -22, 0), hd=(0, -20, 0), fL=(0.02, 0, 0.20, 0, 6), fR=(0.03, 0, -0.06, 20, 14), aL=(-38, 40, 40), aR=(-46, 36, 36))),
                    (0.18, dict(root=(0, -0.13, 0.12), pel=(-3, 14, 0), ch=(-4, 14, 0), hd=(0, 10, 0), fL=(0.02, 0, 0.24, 0, 6), fR=(0.03, 0, -0.08, 18, 14), aL=(26, 24, 30), aR=(20, 24, 34))), (0.38, RELAX))
    # lying on her back / on her front. The body rests on the floor: see settle()
    BACK = dict(floor=1, root=(0, -0.86, -0.10), pel=(0, -88, 0), ch=(0, -2, 0), hr=(18, 6, 0), lL=(26, 8, 48, 30), lR=(4, 12, 10, 30), aL=(20, 62, 40), aR=(-4, 40, 24))
    FRONT = dict(floor=1, root=(0, -0.88, 0.10), pel=(0, 88, 0), ch=(4, -4, 0), hr=(42, -8, 0), lL=(4, 10, 14, 52), lR=(30, 26, 62, 40), aL=(150, 30, 70), aR=(20, 34, 30))
    C['FallB'] = one((0, RELAX), (0.10, dict(root=(0, -0.10, -0.14), pel=(6, -26, 0), ch=(4, -10, 0), hr=(0, 22, 0), fL=(0.02, 0.12, 0.26, -20, 6), fR=(0.04, 0, -0.04, -4, 14), aL=(64, 48, 30), aR=(52, 56, 34))),
                     (0.28, dict(root=(0, -0.52, -0.30), pel=(4, -58, 0), ch=(0, 6, 0), hr=(0, 30, 0), lL=(78, 8, 62, 6), lR=(62, 12, 40, 6), aL=(20, 72, 30), aR=(10, 76, 24))),
                     (0.42, up(BACK, root=(0, -0.86, -0.22), ch=(0, 4, 0), hr=(6, 16, 0), lL=(58, 10, 46, 20), lR=(44, 14, 24, 20))),
                     (0.54, up(BACK, root=(0, -0.83, -0.18), lL=(36, 9, 50, 30))), (0.70, up(BACK, root=(0, -0.86, -0.18))))
    C['FallF'] = one((0, RELAX), (0.10, dict(root=(0, -0.12, 0.12), pel=(-4, 30, 0), ch=(0, 12, 0), hr=(0, -22, 0), fL=(0.02, 0, 0.16, 0, 6), fR=(0.03, 0.04, -0.22, 34, 8), aL=(66, 26, 34), aR=(58, 30, 40))),
                     (0.26, dict(root=(0, -0.50, 0.30), pel=(0, 62, 0), ch=(0, 4, 0), hr=(0, -30, 0), fL=(0.02, 0, -0.30, 52, 4), fR=(0.04, 0, -0.42, 60, 6), aL=(100, 26, 40), aR=(96, 28, 44))),
                     (0.40, up(FRONT, root=(0, -0.85, 0.30), hr=(16, -20, 0), aL=(140, 34, 80), aR=(120, 40, 70))), (0.52, up(FRONT, root=(0, -0.83, 0.28))), (0.68, up(FRONT, root=(0, -0.88, 0.28))))
    # getting up: sit, plant a hand, one knee, stand
    C['GetUpB'] = one((0, up(BACK, root=(0, -0.86, -0.18))), (0.16, up(BACK, root=(0, -0.86, -0.16), hr=(0, 26, 0), lL=(62, 12, 96, 0), lR=(20, 12, 30, 20), aL=(-10, 40, 60), aR=(-14, 40, 60))),
                      (0.38, dict(root=(0, -0.80, -0.14), pel=(8, -34, 0), ch=(6, 34, 0), hd=(0, 8, 0), fL=(0.06, 0, 0.44, 0, 8), fR=(0.10, 0, 0.62, -4, 14), wR=(0.34, -0.66, -0.44), eR=(0.6, 0, -0.6), aL=(56, 20, 40))),
                      (0.62, dict(root=(0, -0.50, 0.08), pel=(6, 26, 0), ch=(4, 18, 0), hd=(0, 8, 0), fL=(0.04, 0, 0.34, 0, 6), fR=(0.02, 0, -0.30, 50, 6), toeR=36, hL=(-0.10, -0.62, 0.52), aR=(12, 26, 30))),
                      (0.82, dict(root=(0, -0.17, 0.06), pel=(2, 18, 0), ch=(0, 12, 0), hd=(0, 8, 0), fL=(0.02, 0, 0.16, 0, 6), fR=(0.03, 0, -0.10, 10, 8), aL=(14, 18, 34), aR=(12, 20, 30))), (1.0, RELAX))
    C['GetUpF'] = one((0, up(FRONT, root=(0, -0.88, 0.28))), (0.18, up(FRONT, root=(0, -0.84, 0.24), hr=(4, -26, 0), lR=(20, 14, 40, 40), aL=(62, 30, 100), aR=(62, 30, 100))),
                      (0.36, dict(root=(0, -0.62, 0.04), pel=(0, 66, 0), ch=(0, 4, 0), hr=(0, -30, 0), fL=(0.02, 0, -0.30, 62, 4), fR=(0.04, 0, -0.36, 62, 6), toeL=40, toeR=40, wL=(0.10, -0.84, 0.36), wR=(0.10, -0.84, 0.36))),
                      (0.58, dict(root=(0, -0.50, 0.06), pel=(4, 34, 0), ch=(4, 14, 0), hd=(0, 6, 0), fL=(0.04, 0, 0.34, 0, 6), fR=(0.02, 0, -0.32, 54, 6), toeR=38, hL=(-0.10, -0.62, 0.52), aR=(20, 22, 26))),
                      (0.80, dict(root=(0, -0.17, 0.06), pel=(2, 18, 0), ch=(0, 12, 0), hd=(0, 8, 0), fL=(0.02, 0, 0.16, 0, 6), fR=(0.03, 0, -0.10, 10, 8), aL=(14, 18, 34), aR=(12, 20, 30))), (0.98, RELAX))
    # wasted: hit, stagger, knees, down
    C['Death'] = one((0, RELAX), (0.08, dict(root=(0, -0.08, -0.08), pel=(10, -8, 0), ch=(20, -18, 6), hd=(8, -16, 8), fL=(0.02, 0, 0.12, -6, 6), fR=(0.04, 0, -0.18, 8, 18), aL=(30, 50, 40), aR=(20, 56, 36))),
                     (0.34, dict(root=(0.02, -0.18, -0.04), pel=(6, 10, 3), ch=(6, 22, 4), hd=(6, 34, 6), fL=(0.04, 0, 0.10, 0, 8), fR=(0.04, 0, -0.24, 16, 18), hR=(-0.34, -0.44, 0.28), hL=(-0.26, -0.50, 0.28))),
                     (0.62, dict(root=(0.02, -0.56, 0.02), pel=(4, 8, 2), ch=(4, 20, 6), hd=(4, 44, 8), fL=(0.06, 0, -0.42, 70, 4), fR=(0.06, 0, -0.46, 70, 4), toeL=50, toeR=50, hR=(-0.30, -0.50, 0.28), aL=(8, 14, 20))),
                     (0.86, dict(root=(0.02, -0.66, 0.16), pel=(0, 48, 0), ch=(0, 12, 0), hr=(20, 14, 0), fL=(0.06, 0, -0.52, 78, 4), fR=(0.06, 0, -0.56, 78, 4), aL=(28, 20, 20), aR=(14, 24, 24))),
                     (1.04, up(FRONT, root=(0, -0.88, 0.34), aL=(120, 36, 50), aR=(-10, 30, 16))), (1.14, up(FRONT, root=(0, -0.855, 0.34), aL=(128, 34, 60), aR=(-6, 34, 20))), (1.30, up(FRONT, root=(0, -0.88, 0.34), aL=(128, 34, 60), aR=(-6, 34, 20))))
    # ---- cars. She stands at the door facing the way the car points; the seat is to her right (-X). Passenger side = the mirror image
    door = dict(root=(0, -0.10, 0), pel=(-26, 8, 0), ch=(-14, 8, 0), hd=(-30, 10, 0), fL=(0.02, 0, 0.10, 0, 4), fR=(0.03, 0, -0.04, 0, 20), wR=(0.40, -0.40, 0.42), eR=(0.6, -0.6, -0.4), aL=(6, 14, 24))
    pull = up(door, root=(0.10, -0.14, -0.10), pel=(-20, 0, 0), ch=(-6, -4, 0), wR=(0.24, -0.42, 0.20), fL=(0.12, 0, 0.04, 0, 6), aL=(-10, 34, 40))
    duck = dict(root=(-0.34, -0.34, 0.02), pel=(-14, 18, 10), ch=(-10, 22, 10), hd=(-16, 16, 6), fL=(-0.02, 0, 0.02, 14, 6), fR=(0.56, 0.16, 0.26, 0, 8), wR=(0.40, -0.30, 0.52), wL=(0.10, 0.10, 0.55), eL=(0.7, -0.4, -0.3))
    seat = dict(root=(-0.92, -0.44, -0.06), pel=(-2, -14, 0), ch=(0, 6, 0), hd=(0, 4, 0), lL=(84, 6, 74, 6), lR=(82, 8, 66, 6), wR=(-0.02, -0.18, 0.66), wL=(-0.02, -0.18, 0.66), eL=(0.6, -0.8, 0), eR=(0.6, -0.8, 0))
    into = up(seat, root=(-0.66, -0.42, -0.02), pel=(-6, -6, 6), lL=(40, 2, 62, 10), lR=(80, 8, 66, 6), wL=(0.22, 0.02, 0.50))
    shut = up(seat, pel=(6, -8, -4), ch=(10, 10, -6), hd=(20, 6, 0), wL=(0.52, -0.06, 0.62), eL=(0.8, -0.5, 0.2)); yank = up(seat, pel=(0, -12, 2), ch=(-4, 6, 2), hd=(6, 5, 0), wL=(0.10, -0.12, 0.40), eL=(0.9, -0.5, -0.2))
    C['CarIn'] = one((0, RELAX), (0.11, door), (0.23, pull), (0.40, duck), (0.53, into), (0.63, shut), (0.74, yank), (0.84, seat))
    C['CarOut'] = one((0, seat), (0.09, up(shut, wL=(0.44, -0.04, 0.60))), (0.19, up(into, pel=(18, 2, 0), hd=(30, 8, 0), lL=(66, 26, 60, 6), wL=(0.50, -0.02, 0.50))), (0.32, up(duck, wR=(0.30, -0.4, 0.3), pel=(10, 26, 4), hd=(14, 4, 0))), (0.46, up(door, root=(0.0, -0.10, 0.10), pel=(-10, 8, 0), ch=(-12, 6, 0), hd=(6, 4, 0), wR=(0.50, -0.26, 0.24), fL=(0.02, 0, 0.18, 0, 4))),
                      (0.56, up(door, root=(0.0, -0.09, 0.08), pel=(-24, 6, 0), ch=(-22, 6, 0), hd=(-6, 6, 0), wR=(0.62, -0.34, 0.02), eR=(0.5, -0.5, -0.6), fL=(0.02, 0, 0.18, 0, 4))), (0.76, RELAX))
    # carjack: rip the door open, grab a collar with both hands, haul them out past her, climb in
    grab = dict(root=(-0.16, -0.22, 0.04), pel=(-48, 18, 0), ch=(-20, 16, 0), hd=(-66, 14, 0), fL=(0.0, 0, 0.18, 0, -20), fR=(0.06, 0, -0.16, 0, 50), wR=(0.80, -0.16, 0.30), wL=(-0.66, -0.20, 0.42), eR=(0.2, -1, 0), eL=(0.3, -1, 0))
    haul = dict(root=(0.16, -0.20, -0.16), pel=(30, -4, 0), ch=(34, 2, 0), hd=(26, 10, 0), fL=(0.22, 0, 0.12, 0, 30), fR=(0.02, 0, -0.14, 12, 10), wR=(-0.50, -0.40, 0.30), wL=(0.62, -0.40, -0.04), eR=(0.4, -0.8, 0.2), eL=(0.4, -0.6, -0.6))
    C['CarJack'] = one((0, RELAX), (0.10, door), (0.20, pull), (0.34, grab), (0.42, up(grab, root=(-0.14, -0.26, 0.0))), (0.60, haul), (0.72, up(haul, root=(0.12, -0.16, -0.12), aL=(-20, 60, 20))), (0.90, up(door, wR=(0.42, -0.2, 0.40))), (1.04, duck), (1.18, into), (1.30, seat))
    # dodge roll: dive, tuck, over the shoulders, up on one foot and straight into a run
    tuck = lambda p, **kw: up(dict(floor=1, root=(0, -0.62, 0), pel=(0, p, 0), ch=(0, 44, 0), hr=(0, 42, 0), lL=(122, 6, 128, 24), lR=(112, 10, 122, 24), aL=(64, 14, 118), aR=(60, 14, 118)), **kw)
    C['Roll'] = one((0, RELAX), (0.07, dict(root=(0, -0.30, 0.14), pel=(0, 46, 0), ch=(0, 22, 0), hr=(0, 10, 0), fL=(0.02, 0, 0.16, 0, 6), fR=(0.03, 0, -0.26, 40, 6), toeR=30, wL=(-0.04, -0.62, 0.62), wR=(-0.04, -0.62, 0.62))),
                    (0.14, tuck(100, root=(0, -0.60, 0.10))), (0.21, tuck(168)), (0.28, tuck(236)), (0.35, tuck(300)),
                    (0.43, dict(floor=0.4, root=(0, -0.52, 0.02), pel=(0, 374, 0), ch=(0, 26, 0), hr=(0, 0, 0), fL=(0.02, 0, 0.26, 0, 6), fR=(0.03, 0, -0.24, 44, 6), toeR=34, aL=(40, 18, 60), aR=(-10, 22, 60))),
                    (0.55, dict(root=(0, -0.13, 0.05), pel=(-6, 20, 0), ch=(4, 8, 0), hd=(0, 6, 0), fL=(0.0, 0.10, 0.30, -6, 4), fR=(0.02, 0, -0.30, 34, 6), aL=(-26, 14, 70), aR=(34, 12, 80))))
    # ---- sneaking about: low, weight over the front foot, hands ready; and the same thing on the move
    LOW = dict(root=(0, -0.40, -0.04), pel=(-10, 30, 0), ch=(-4, 18, 0), hd=(4, -4, 0), fL=(0.05, 0, 0.26, 0, 8), fR=(0.07, 0, -0.26, 34, 20), toeR=26, hL=(0.02, -0.58, 0.46), hR=(0.10, -0.66, 0.34), eL=(0.7, -0.5, -0.5), eR=(0.7, -0.5, -0.5))
    C['Crouch'] = dict(keys=((0, LOW), (0.9, up(LOW, root=(0, -0.415, -0.04), ch=(-4, 20, 0), hd=(14, -4, 0), hL=(0.02, -0.57, 0.47))), (1.8, LOW), (2.7, up(LOW, root=(0, -0.41, -0.04), hd=(-10, -3, 0))), (3.4, LOW)), loop=True)
    def sneak(p):
        k = gait(p, 1.02, 0.60, 0.13, lean=30, arm=16, elbow=72, bounce=0.014, crouch=0.33, twist=6, kick=44, spread=14); k['hd'] = (0, -6, 0); return k
    C['Sneak'] = dict(cycle=sneak, stride=1.02, n=20)
    # both hands at a lock, low down: the trigger hand jumps, the other one keeps the pressure on
    LOCK = up(LOW, root=(0, -0.36, 0.0), pel=(-6, 22, 0), ch=(2, 14, 0), hd=(2, 14, 0), wR=(-0.12, -0.16, 0.66), wL=(-0.20, -0.22, 0.62), eR=(0.8, -0.5, 0), eL=(0.7, -0.6, 0))
    C['Pick'] = dict(keys=((0, LOCK), (0.10, up(LOCK, wR=(-0.12, -0.12, 0.60))), (0.20, LOCK), (0.7, up(LOCK, hd=(-8, 12, 6), wL=(-0.20, -0.24, 0.62))), (1.1, LOCK)), loop=True)
    # fishing for the rod down inside a car door
    JIM = dict(root=(0, -0.07, 0.02), pel=(6, 10, 0), ch=(4, 12, 0), hd=(0, 24, 0), fL=(0.03, 0, 0.14, 0, 6), fR=(0.05, 0, -0.18, 6, 20), wR=(-0.14, -0.26, 0.60), wL=(-0.16, -0.40, 0.56), eR=(0.8, -0.3, 0), eL=(0.7, -0.6, 0))
    C['Jim'] = dict(keys=((0, JIM), (0.35, up(JIM, wR=(-0.10, -0.12, 0.60), wL=(-0.14, -0.30, 0.56), ch=(8, 9, 0))), (0.7, up(JIM, wR=(-0.18, -0.30, 0.60), hd=(4, 26, 5))), (1.0, JIM)), loop=True)
    # an elbow through the glass
    C['Smash'] = one((0, RELAX), (0.12, up(JIM, pel=(-34, 6, 0), ch=(-30, 6, 0), hd=(20, 6, 0), root=(0, -0.10, -0.08), aR=(-30, 40, 110), aL=(20, 20, 60))),
                     (0.21, up(JIM, pel=(34, 14, 0), ch=(44, 10, 0), hd=(-34, 14, 10), root=(0, -0.12, 0.16), wR=(0.10, 0.06, 0.40), eR=(0.2, 0.1, 1.0), aL=(-14, 26, 50), fL=(0.03, 0, 0.30, 0, 4))),
                     (0.32, up(JIM, pel=(28, 12, 0), ch=(38, 8, 0), hd=(-30, 14, 8), root=(0, -0.11, 0.12), wR=(0.14, 0.02, 0.36), eR=(0.2, 0.1, 1.0), aL=(-10, 24, 46), fL=(0.03, 0, 0.30, 0, 4))), (0.55, RELAX))
    # an arm round the neck from behind, held until they go quiet, then set down
    HOLD = dict(root=(0, -0.08, -0.06), pel=(-10, 2, 0), ch=(-6, -4, 0), hd=(6, 14, 8), fL=(0.05, 0, 0.18, 0, 8), fR=(0.07, 0, -0.24, 10, 22), wR=(-0.50, 0.10, 0.44), eR=(0.5, -0.4, 0.8), wL=(-0.10, 0.12, 0.30), eL=(0.9, -0.4, 0))
    C['Choke'] = one((0, LOW), (0.14, up(HOLD, root=(0, -0.10, 0.06), wR=(-0.10, 0.20, 0.80), wL=(-0.06, 0.06, 0.60))), (0.26, HOLD), (0.62, up(HOLD, root=(0, -0.12, -0.12), pel=(-14, -6, 0), hd=(2, 10, 4))), (0.95, up(HOLD, root=(0, -0.14, -0.10))),
                     (1.25, dict(root=(0, -0.46, -0.04), pel=(-6, 40, 0), ch=(0, 20, 0), hd=(0, 24, 0), fL=(0.05, 0, 0.24, 0, 8), fR=(0.07, 0, -0.26, 34, 18), toeR=26, wR=(-0.10, -0.74, 0.40), wL=(-0.10, -0.74, 0.40))), (1.5, LOW))
    # ---- the bits in between
    # pulling up out of a jog: one long step to catch herself, a dip, and the weight comes back
    C['JogStop'] = one((0, gait(0.0, 1.5, 0.40, 0.20, lean=6, arm=30, elbow=80)), (0.09, dict(root=(0, -0.11, -0.05), pel=(-10, -5, 0), ch=(9, 4, 0), hd=(0, 5, 0), fL=(0.02, 0, 0.32, -8, 8), fR=(0.02, 0.02, -0.16, 34, 8), toeR=20, aL=(-12, 18, 62), aR=(34, 16, 70))),
                       (0.21, dict(root=(0, -0.09, 0.05), pel=(-3, 10, 0), ch=(2, 9, 0), hd=(0, 4, 0), fL=(0.01, 0, 0.14, 0, 8), fR=(0.02, 0.05, -0.02, 14, 10), aL=(20, 17, 38), aR=(-4, 18, 40))), (0.33, up(RELAX, root=(0.012, -0.03, 0.0), pel=(0, -2, 0), ch=(0, 2, 0), aL=(-3, 10, 20), aR=(8, 11, 24))), (0.46, RELAX))
    # doubling back at a run: the old speed carries her backwards onto one leg, down she goes, and off the other way
    low = dict(root=(0, -0.24, -0.10), pel=(18, 26, -6), ch=(16, 16, -4), hd=(0, 2, 0), fL=(0.02, 0.06, 0.16, 10, 6), fR=(0.10, 0, -0.52, 24, 38), toeR=20, aL=(-30, 34, 58), aR=(44, 40, 46))
    C['Pivot'] = one((0, up(low, root=(0, -0.15, -0.04), pel=(34, 8, -10), ch=(28, 8, -6))), (0.07, low), (0.15, up(low, root=(0, -0.25, 0.0), pel=(8, 34, -2), ch=(4, 18, 0), fL=(0.02, 0.05, 0.30, 0, 4), fR=(0.08, 0, -0.50, 44, 24), toeR=36, aL=(40, 20, 80), aR=(-46, 24, 70))), (0.27, up(gait(0.05, 2.05, 0.30, 0.34, lean=24, arm=55, elbow=100))))
    # turning round on the spot: little steps, not a turntable
    C['StepTurn'] = dict(cycle=lambda p: gait(p, 0.10, 0.56, 0.085, lean=3, arm=5, elbow=24, bounce=0.010, crouch=0.035, twist=3, kick=16, spread=11), stride=0.10, n=20)
    # out of puff: hands on her knees, back going up and down
    PUFF = dict(root=(0, -0.13, -0.13), pel=(0, 44, 0), ch=(0, 14, 0), hd=(0, 26, 0), fL=(0.09, 0, 0.03, 0, 12), fR=(0.09, 0, 0.03, 0, 12), wL=(-0.05, -0.76, 0.30), wR=(-0.05, -0.76, 0.30), eL=(0.9, 0.1, 0.1), eR=(0.9, 0.1, 0.1))
    C['Winded'] = dict(keys=((0, PUFF), (0.34, up(PUFF, root=(0, -0.105, -0.12), ch=(0, 6, 0), hd=(0, 16, 0))), (0.80, PUFF), (1.14, up(PUFF, root=(0, -0.105, -0.12), ch=(0, 5, 0), hd=(8, 8, 0))), (1.6, PUFF)), loop=True)
    # ---- somebody grabbed from behind. Spring, arm across the throat, pull them in close
    SHIELD = up(HOLD, root=(0, -0.07, -0.08), pel=(-14, -4, 0), ch=(-10, -5, 0), hd=(16, 4, 7), wL=(-0.36, 0.14, 0.72), eL=(1.0, -0.1, 0.2), wR=(0.12, -0.26, 0.62), eR=(1.0, -0.1, -0.2), fL=(0.05, 0, 0.16, 0, 8), fR=(0.08, 0, -0.24, 10, 24))
    C['Grab'] = one((0, LOW), (0.08, up(LOW, root=(0, -0.44, -0.10), pel=(-4, 24, 0), aL=(-24, 26, 70), aR=(-18, 28, 70))), (0.18, dict(root=(0, -0.10, 0.18), pel=(-6, 16, 0), ch=(-4, 8, 0), hd=(0, -6, 0), fL=(0.03, 0, 0.36, 0, 6), fR=(0.05, 0, -0.30, 46, 8), toeR=34, wL=(0.06, 0.22, 0.86), wR=(0.04, 0.02, 0.84), eL=(0.8, -0.3, 0.2), eR=(0.8, -0.3, 0))),
                    (0.27, up(SHIELD, root=(0, -0.08, 0.08), wL=(-0.30, 0.16, 0.80), wR=(0.02, -0.08, 0.76))), (0.36, up(SHIELD, root=(0, -0.10, -0.12), pel=(-14, -7, 0), ch=(-8, -6, 0))), (0.46, SHIELD))
    C['Hold'] = dict(keys=((0, SHIELD), (0.55, up(SHIELD, root=(0.01, -0.08, -0.045), ch=(-6, -2, 0), hd=(24, 3, 5))), (1.1, up(SHIELD, root=(0, -0.075, -0.035), hd=(-6, 4, 7))), (1.6, SHIELD)), loop=True)
    ARMED = up(SHIELD, pel=(-6, 2, 0), ch=(4, 0, 0), hd=(2, 2, -4), wR=(0.10, 0.04, 0.92), eR=(0.7, -0.7, 0))
    C['HoldGun'] = dict(keys=((0, ARMED), (0.7, up(ARMED, ch=(5, 1, 0), root=(0, -0.076, -0.04))), (1.4, ARMED)), loop=True)
    # squeeze until they stop arguing, step back as the weight comes on, and set them down like shopping
    C['Sleeper'] = one((0, SHIELD), (0.16, up(SHIELD, root=(0, -0.09, -0.08), pel=(-14, -6, 0), wR=(-0.20, 0.26, 0.60), eR=(1, -0.1, 0.1), wL=(-0.42, 0.12, 0.66))), (0.44, up(SHIELD, root=(0.01, -0.11, -0.10), pel=(-10, -8, 0), hd=(20, 8, 9), wR=(-0.20, 0.25, 0.56), eR=(1, -0.1, 0.1), wL=(-0.42, 0.11, 0.62))), (0.78, up(SHIELD, root=(0, -0.12, -0.10), pel=(-12, -4, 0), hd=(6, 14, 6), wR=(-0.18, 0.18, 0.60), eR=(1, -0.1, 0.1), wL=(-0.40, 0.06, 0.66))),
                       (1.12, dict(root=(0, -0.34, -0.14), pel=(-6, 34, 0), ch=(0, 16, 0), hd=(0, 24, 0), fL=(0.10, 0, 0.12, 0, 10), fR=(0.08, 0, -0.34, 26, 20), toeR=22, wL=(-0.04, -0.56, 0.50), wR=(-0.04, -0.56, 0.50), eL=(0.9, -0.3, -0.2), eR=(0.9, -0.3, -0.2))), (1.38, dict(root=(0, -0.46, -0.10), pel=(-6, 42, 0), ch=(0, 22, 0), hd=(0, 28, 0), fL=(0.10, 0, 0.16, 0, 10), fR=(0.08, 0, -0.32, 34, 20), toeR=26, wL=(-0.02, -0.78, 0.46), wR=(-0.02, -0.78, 0.46), eL=(0.9, -0.3, -0.2), eR=(0.9, -0.3, -0.2))), (1.62, LOW))
    # both hands in the back
    C['Shove'] = one((0, SHIELD), (0.10, up(SHIELD, root=(0, -0.13, -0.16), pel=(-4, -6, 0), ch=(0, -2, 0), wL=(-0.04, -0.06, 0.40), wR=(-0.04, -0.06, 0.40), eL=(0.9, -0.4, -0.3), eR=(0.9, -0.4, -0.3))),
                     (0.20, dict(root=(0, -0.13, 0.18), pel=(0, 20, 0), ch=(0, 10, 0), hd=(0, 0, 0), fL=(0.03, 0, 0.36, 0, 6), fR=(0.05, 0, -0.26, 40, 10), toeR=30, wL=(0.0, 0.04, 0.96), wR=(0.0, 0.04, 0.96), eL=(0.9, -0.3, 0), eR=(0.9, -0.3, 0))), (0.30, dict(root=(0, -0.12, 0.17), pel=(0, 18, 0), ch=(0, 8, 0), hd=(0, 2, 0), fL=(0.03, 0, 0.36, 0, 6), fR=(0.05, 0, -0.26, 38, 10), toeR=28, wL=(0.02, 0.0, 0.92), wR=(0.02, 0.0, 0.92), eL=(0.9, -0.3, 0), eR=(0.9, -0.3, 0))), (0.52, RELAX))
    # one arm keeps hold, the other goes through their pockets
    C['Frisk'] = one((0, SHIELD), (0.14, up(SHIELD, wR=(-0.10, -0.62, 0.42), ch=(-4, 8, 6), hd=(-14, 22, 0))), (0.26, up(SHIELD, wR=(-0.18, -0.70, 0.46), ch=(-4, 10, 7), hd=(-14, 24, 0))), (0.36, up(SHIELD, wR=(-0.06, -0.60, 0.40), ch=(-4, 8, 6), hd=(-14, 22, 0))), (0.50, up(SHIELD, wR=(0.18, -0.34, 0.34), hd=(-20, 16, 0))), (0.68, SHIELD))
    # ---- flat out: a shoulder into whoever's in the way, over a bonnet, out of a moving car
    C['Barge'] = one((0, RELAX), (0.06, up(RELAX, pel=(-10, 14, 0), ch=(-34, 18, -10), hd=(16, 4, 0), aR=(34, 16, 104), aL=(-24, 22, 80))), (0.15, up(RELAX, pel=(10, 10, 0), ch=(26, 14, 8), hd=(-8, 4, 0), aR=(48, 34, 112), aL=(-34, 26, 60))), (0.34, RELAX))
    hood = dict(floor=0, root=(0.0, -0.34, 0.0), pel=(-28, -34, 14), ch=(10, 26, -8), hd=(6, 6, 0), lL=(70, 14, 10, 20), lR=(46, 10, 40, 24), wR=(0.40, -0.62, -0.42), eR=(0.5, 0.2, -0.9), aL=(66, 44, 30))
    C['Slide'] = one((0, gait(0.05, 2.05, 0.30, 0.34, lean=18, arm=55, elbow=100)), (0.08, dict(root=(0, -0.20, 0.0), pel=(-6, 22, 0), ch=(-6, 10, 0), hd=(0, -4, 0), fL=(0, 0, 0.22, 0, 6), fR=(0.02, 0.10, -0.20, 40, 6), aL=(46, 20, 60), aR=(60, 20, 40))),
                     (0.18, up(hood, root=(0, -0.24, 0.0), lR=(70, 10, 70, 24))), (0.30, hood), (0.42, up(hood, root=(0, -0.32, 0.04), pel=(-14, -16, 6), lL=(48, 8, 20, 6), lR=(56, 10, 60, 10))), (0.54, dict(root=(0, -0.20, 0.06), pel=(0, 26, 0), ch=(0, 12, 0), hd=(0, 2, 0), fL=(0.02, 0, 0.18, 0, 6), fR=(0.03, 0, -0.26, 36, 8), toeR=24, aL=(-20, 26, 60), aR=(34, 26, 60))), (0.64, gait(0.05, 2.05, 0.30, 0.34, lean=18, arm=55, elbow=100)))
    # small things: scooping something up without breaking step, two fingers for a whistle, an arm out for a cab
    # telling the others: over there / on me (from the waist up, on the move)
    THERE = up(RELAX, pel=(10, 4, 0), ch=(22, 4, 0), hd=(0, 2, 0), wR=(-0.12, 0.10, 0.92), eR=(0.6, -0.7, 0), aL=(-8, 12, 26))
    C['Send'] = one((0, RELAX), (0.10, up(RELAX, ch=(-14, 2, 0), hd=(0, 2, 0), wR=(-0.24, 0.02, 0.30), eR=(0.8, -0.5, -0.4))), (0.20, THERE), (0.26, up(THERE, wR=(-0.12, 0.13, 0.96))), (0.52, THERE), (0.80, RELAX))
    CALL = up(RELAX, ch=(12, -4, 4), hd=(-6, -4, 4), wR=(0.30, 0.70, 0.10), eR=(1, 0.1, -0.2))
    C['Beckon'] = one((0, RELAX), (0.16, CALL), (0.28, up(CALL, wR=(0.12, 0.56, 0.44))), (0.40, up(CALL, wR=(0.16, 0.42, 0.20))), (0.54, up(CALL, wR=(0.34, 0.72, 0.10))), (0.66, up(CALL, wR=(0.12, 0.56, 0.44))), (0.78, up(CALL, wR=(0.16, 0.42, 0.20))), (1.05, RELAX))
    # down on one knee, a shake, and up you get
    HELP = up(LOW, root=(0, -0.42, 0.04), pel=(-4, 26, 0), ch=(0, 26, 0), hd=(0, 22, 0), wR=(-0.12, -0.56, 0.54), wL=(-0.16, -0.60, 0.50), eR=(0.8, -0.2, -0.3), eL=(0.8, -0.2, -0.3))
    C['HelpUp'] = one((0, RELAX), (0.26, HELP), (0.44, up(HELP, wR=(-0.12, -0.46, 0.54), wL=(-0.16, -0.50, 0.50), ch=(0, 20, 0))), (0.60, HELP), (0.78, up(HELP, wR=(-0.12, -0.45, 0.54), wL=(-0.16, -0.49, 0.50), ch=(0, 19, 0), hd=(-14, 18, 0))), (0.94, HELP), (1.35, up(HELP, wR=(-0.10, -0.60, 0.56), hd=(10, 24, 0))), (1.62, up(HELP, root=(0, -0.44, 0.02), ch=(0, 30, 0))),
                      (1.95, up(LOW, root=(0, -0.16, -0.04), pel=(0, 4, 0), ch=(0, 2, 0), hd=(0, 14, 0), wR=(-0.12, -0.16, 0.60), wL=(-0.16, -0.18, 0.58), eR=(0.8, -0.5, 0), eL=(0.8, -0.5, 0))), (2.35, RELAX))
    C['Pickup'] = one((0, RELAX), (0.12, up(RELAX, root=(0, -0.10, 0), pel=(-6, 12, 0), ch=(-16, 34, 4), hd=(0, 26, 0), wR=(-0.02, -0.90, 0.40), eR=(0.7, -0.2, -0.6), aL=(-26, 22, 30))), (0.19, up(RELAX, root=(0, -0.10, 0), pel=(-4, 12, 0), ch=(-12, 34, 4), hd=(0, 24, 0), wR=(-0.06, -0.88, 0.44), eR=(0.7, -0.2, -0.6), aL=(-26, 22, 30))), (0.32, up(RELAX, ch=(-4, 10, 0), hd=(0, 14, 0), hR=(-0.04, -0.52, 0.40), eR=(0.7, -0.5, -0.5))), (0.46, RELAX))
    C['MaskOn'] = one((0, RELAX), (0.13, up(RELAX, wL=(0.02, 0.62, 0.34), wR=(0.02, 0.62, 0.34), eL=(1, -0.2, 0.2), eR=(1, -0.2, 0.2), hd=(0, 10, 0), ch=(0, 3, 0))), (0.24, up(RELAX, wL=(0.0, 0.66, 0.16), wR=(0.0, 0.66, 0.16), eL=(1, 0, 0.2), eR=(1, 0, 0.2), hd=(0, 16, 0), ch=(0, 5, 0))), (0.40, up(RELAX, wL=(-0.05, 0.22, 0.22), wR=(-0.05, 0.22, 0.22), eL=(1, -0.3, 0.1), eR=(1, -0.3, 0.1), hd=(0, -6, 0), ch=(0, -3, 0))), (0.50, up(RELAX, wL=(-0.05, 0.22, 0.22), wR=(-0.05, 0.22, 0.22), eL=(1, -0.3, 0.1), eR=(1, -0.3, 0.1), hd=(9, 0, 0))), (0.72, RELAX))
    # taking it off again: thumb under the chin, up and over, and shake the hair out
    C['MaskOff'] = one((0, RELAX), (0.13, up(RELAX, wR=(-0.06, 0.18, 0.24), eR=(1, -0.4, 0.1), hd=(0, 9, 0), ch=(0, 4, 0))), (0.25, up(RELAX, wR=(0.0, 0.58, 0.36), eR=(1, -0.1, 0.2), hd=(0, -14, 0), ch=(0, -4, 0))), (0.38, up(RELAX, wR=(0.20, 0.04, 0.50), eR=(0.9, -0.6, 0), hd=(16, 4, 8), ch=(3, 1, 0))),
                       (0.48, up(RELAX, wR=(0.20, -0.30, 0.44), hd=(-15, 3, -7), ch=(-3, 1, 0))), (0.58, up(RELAX, wR=(0.18, -0.62, 0.26), hd=(9, 1, 4))), (0.76, RELAX))
    # ---- changing the magazine. The times match weapons.cpp: what drops, what clicks and when it's ready to fire. Legs come from whatever she's running from
    IN = up(READY, ch=(8, 10, 0), pel=(12, 3, 0), hd=(0, 22, -3), wR=(-0.14, -0.14, 0.50), eR=(0.85, -0.5, 0), aL=(10, 24, 62, 20))
    HIP = dict(hL=(0.34, -0.70, -0.06), eL=(0.8, 0.2, -1)); ARC = dict(wL=(0.46, -0.28, 0.36), eL=(1, -0.5, -0.4))   # out wide on purpose: from up there an arm that stays in front of her is an arm nobody sees
    C['ReloadP'] = one((0, PISTOL), (0.10, up(IN, l2r=(0.10, -0.08, -0.02))), (0.20, up(IN, wR=(-0.10, -0.06, 0.48), l2r=(0.16, -0.22, -0.06), hd=(0, 18, -3))), (0.36, up(IN, ch=(2, 11, 0), hd=(4, 26, -2), **HIP)), (0.49, up(IN, ch=(0, 9, 0), hd=(6, 20, -2), **ARC)), (0.57, up(IN, l2r=(0.14, -0.26, 0.0), eL=(0.8, -0.7, -0.2))),
                       (0.62, up(IN, wR=(-0.14, -0.07, 0.50), l2r=(0.01, -0.09, 0.01), eL=(0.6, -0.8, 0), ch=(9, 7, 0))), (0.72, up(IN, l2r=(0.04, 0.10, 0.10), eL=(0.9, 0.1, 0.2), hd=(0, 16, -2))), (0.84, up(IN, wR=(-0.14, -0.10, 0.56), l2r=(0.05, 0.09, -0.14), eL=(1, 0.2, -0.2), hd=(0, 12, 0), ch=(4, 6, 0))),
                       (0.90, up(PISTOL, wR=(-0.12, -0.04, 0.74), l2r=(0.14, 0.02, -0.18), eL=(1, -0.2, -0.3))), (1.0, PISTOL))
    INM = up(IN, ch=(18, 9, 0), wR=(-0.10, -0.18, 0.44), hd=(4, 22, -5))
    C['ReloadM'] = one((0, SMG), (0.12, up(INM, l2r=(0.04, -0.06, 0.20))), (0.24, up(INM, wR=(-0.06, -0.10, 0.42), l2r=(0.10, -0.24, 0.16), ch=(20, 7, 0))), (0.44, up(INM, ch=(8, 12, 0), hd=(8, 26, -3), **HIP)), (0.60, up(INM, ch=(6, 10, 0), hd=(8, 20, -3), **ARC)), (0.70, up(INM, l2r=(0.12, -0.26, 0.14), eL=(0.8, -0.7, -0.2))),
                       (0.76, up(INM, wR=(-0.10, -0.10, 0.44), l2r=(0.02, -0.10, 0.17), eL=(0.6, -0.8, 0), ch=(19, 6, 0))), (0.90, up(INM, l2r=(0.10, 0.07, 0.10), eL=(1, 0, 0.2), hd=(2, 18, -4))), (1.06, up(INM, wR=(-0.12, -0.15, 0.50), l2r=(0.12, 0.06, -0.12), eL=(1, 0.1, -0.3), ch=(12, 6, 0))),
                       (1.13, up(SMG, l2r=(0.12, 0.02, 0.0), wR=(-0.16, -0.15, 0.56))), (1.26, SMG))
    INS = up(IN, ch=(22, 11, 0), pel=(14, 4, 0), wR=(-0.04, -0.34, 0.34), eR=(0.8, -0.2, -0.5), hd=(8, 26, -6)); BELT = up(INS, ch=(16, 12, 0), hL=(0.30, -0.62, 0.10), eL=(1, 0.1, -0.6))
    C['ReloadS'] = one((0, SHOTGUN), (0.20, BELT), (0.32, up(INS, l2r=(0.05, -0.10, 0.10), eL=(0.8, -0.6, 0))), (0.40, up(INS, wR=(-0.04, -0.30, 0.35), l2r=(0.03, -0.05, 0.22), eL=(0.8, -0.6, 0), ch=(23, 9, 0))), (0.54, BELT),
                       (0.64, up(SHOTGUN, wR=(-0.12, -0.22, 0.44), l2r=(0.07, 0.0, 0.50), hd=(0, 12, -5))), (0.70, up(SHOTGUN, wR=(-0.14, -0.18, 0.46), l2r=(0.07, -0.01, 0.28), ch=(30, 7, 0))), (0.80, up(SHOTGUN, wR=(-0.16, -0.15, 0.48), l2r=(0.07, 0.0, 0.52))), (0.94, SHOTGUN))
    # you just chose it: out it comes, work the slide, happy, away again
    C['GunOut'] = one((0, RELAX), (0.10, hip), (0.24, up(IN, l2r=(0.12, -0.02, 0.0))), (0.33, up(IN, l2r=(0.04, 0.10, 0.10), eL=(0.9, 0.1, 0.2), hd=(0, 18, -2))), (0.43, up(IN, wR=(-0.14, -0.11, 0.55), l2r=(0.05, 0.09, -0.14), eL=(1, 0.2, -0.2))), (0.50, up(IN, wR=(-0.10, -0.08, 0.60), l2r=(0.14, 0.02, -0.14), hd=(0, 10, 0))),
                      (0.66, up(IN, wR=(0.02, -0.10, 0.62), aL=(6, 18, 40), hd=(0, 6, 0), ch=(0, 4, 0))), (0.82, up(hip, hd=(0, 2, 0))), (1.0, RELAX))
    # EVERYBODY DOWN: up on the toes for the breath, then the arm says where
    C['Shout'] = one((0, RELAX), (0.10, up(RELAX, ch=(12, -7, 0), hd=(0, -12, 0), wL=(0.22, 0.26, 0.24), eL=(0.9, -0.2, -0.4))), (0.21, up(RELAX, pel=(-6, 7, 0), ch=(-16, 13, 0), hd=(0, 4, 0), wL=(-0.04, 0.02, 0.96), eL=(0.7, -0.6, 0))), (0.31, up(RELAX, pel=(-6, 7, 0), ch=(-14, 15, 0), hd=(0, 8, 0), wL=(-0.02, -0.38, 0.84), eL=(0.7, -0.6, 0))),
                     (0.43, up(RELAX, pel=(-6, 6, 0), ch=(-15, 11, 0), hd=(8, 2, 0), wL=(0.02, -0.06, 0.92), eL=(0.7, -0.6, 0))), (0.54, up(RELAX, pel=(-6, 7, 0), ch=(-14, 15, 0), hd=(8, 8, 0), wL=(0.02, -0.40, 0.82), eL=(0.7, -0.6, 0))), (0.68, up(RELAX, ch=(-6, 6, 0), wL=(0.12, -0.60, 0.40))), (0.86, RELAX))
    # the lock bites back: both hands off it, shake the sore one
    C['Jam'] = one((0, LOCK), (0.06, up(LOCK, wR=(0.08, 0.02, 0.44), wL=(0.10, -0.10, 0.44), ch=(4, 4, 0), hd=(0, -6, 0))), (0.18, up(LOCK, wR=(0.26, -0.18, 0.34), wL=(-0.02, -0.26, 0.50), hd=(-14, 18, 0), ch=(-4, 10, 0))), (0.25, up(LOCK, wR=(0.12, -0.30, 0.40), wL=(-0.02, -0.28, 0.50), hd=(-14, 20, 0))),
                   (0.32, up(LOCK, wR=(0.28, -0.18, 0.34), wL=(-0.02, -0.28, 0.50), hd=(-14, 20, 0))), (0.39, up(LOCK, wR=(0.12, -0.30, 0.40), wL=(-0.04, -0.28, 0.52), hd=(-12, 18, 0))), (0.56, up(LOCK, wR=(-0.04, -0.20, 0.56), hd=(2, 10, 0))), (0.75, LOCK))
    # out of the hospital doors: roll the neck, one shoulder, the other, alright then
    C['ShakeOff'] = one((0, RELAX), (0.22, up(RELAX, hd=(-22, 12, -16), ch=(-4, 2, -4), aR=(8, 14, 26))), (0.46, up(RELAX, hd=(0, 26, 0), ch=(0, 6, 0), aL=(4, 14, 24), aR=(4, 14, 24))), (0.70, up(RELAX, hd=(24, 10, 16), ch=(5, 2, 5), aL=(10, 14, 28))), (0.92, up(RELAX, hd=(0, -6, 0), ch=(12, -5, 4), aL=(-26, 26, 50), aR=(10, 16, 40))),
                        (1.14, up(RELAX, hd=(0, -4, 0), ch=(-12, -5, -4), aR=(-26, 26, 50), aL=(10, 16, 40))), (1.34, up(RELAX, ch=(0, 3, 0), aL=(8, 16, 34), aR=(8, 16, 34))), (1.55, RELAX))
    # strap over the head, swing it off, let go
    C['DropBag'] = one((0, RELAX), (0.12, up(RELAX, hL=(-0.34, 0.02, 0.22), eL=(0.8, -0.5, 0.3), ch=(-12, 6, -8), hd=(-12, 14, 0))), (0.26, up(RELAX, wL=(0.16, 0.30, 0.34), eL=(1, -0.2, 0), ch=(6, 4, 4), hd=(6, 10, 6))), (0.38, up(RELAX, wL=(0.36, -0.52, 0.36), eL=(0.8, -0.4, -0.4), pel=(6, 8, 0), ch=(10, 14, 6), hd=(16, 20, 0))), (0.56, RELAX))
    C['Whistle'] = one((0, RELAX), (0.14, up(RELAX, wR=(-0.30, 0.34, 0.26), eR=(0.9, -0.6, 0.2), hd=(0, -2, 0))), (0.26, up(RELAX, wR=(-0.32, 0.36, 0.26), eR=(0.9, -0.6, 0.2), hd=(0, -10, 0), ch=(0, -6, 0))), (0.52, up(RELAX, wR=(-0.32, 0.35, 0.27), eR=(0.9, -0.6, 0.2), hd=(0, 4, 0), ch=(0, 5, 0))), (0.74, RELAX))
    C['Hail'] = one((0, RELAX), (0.18, up(RELAX, aL=(150, 26, 24), hd=(16, -8, 0), pel=(0, -2, 4), ch=(0, -4, -6))), (0.34, up(RELAX, aL=(158, 14, 34), hd=(18, -8, 0), pel=(0, -2, 4), ch=(0, -4, -6))), (0.50, up(RELAX, aL=(150, 28, 22), hd=(16, -8, 0), pel=(0, -2, 4), ch=(0, -4, -6))), (0.66, up(RELAX, aL=(156, 16, 32), hd=(14, -6, 0), pel=(0, -2, 3), ch=(0, -3, -5))), (0.92, RELAX))
    # ---------------------------------------------------------------------------------------------- blades, bats and big guns
    # Both hands on one grip: the line from the left hand to the right IS the weapon (main.cpp draws it along there), so a swing is written as
    # where the right hand is and which way the steel points. g(): the left hand's place behind it.
    def g(x, y, z, w=0.21): d = unit(V(x, y, z)); return tuple(float(q) for q in -w * d)
    WIDE = up(READY, root=(0, -0.13, 0), fL=(0.09, 0, 0.24, 0, 10), fR=(0.12, 0, -0.26, 8, 34))
    KAT = up(WIDE, pel=(-24, 5, 0), ch=(-8, 5, 0), hd=(0, 4, 0), wR=(-0.10, -0.40, 0.46), eR=(0.9, -0.5, -0.3), l2r=g(0.12, 0.50, 0.85), eL=(0.8, -0.7, 0.1))
    C['KatHold'] = dict(keys=((0, KAT), (0.7, up(KAT, root=(0, -0.145, 0), wR=(-0.10, -0.42, 0.45), ch=(-8, 7, 0))), (1.4, KAT)), loop=True)
    # one: from her right hip clean across. two: back the way it came. three: she goes all the way round with it
    kwA = up(WIDE, root=(0, -0.17, -0.06), pel=(-40, 6, 0), ch=(-34, 7, -4), hd=(8, 6, 0), wR=(0.34, -0.10, 0.06), eR=(0.8, -0.2, -0.8), l2r=g(-0.62, 0.42, -0.66), eL=(0.4, -0.9, 0.3))
    khA = up(WIDE, root=(0, -0.20, 0.10), pel=(4, 12, 0), ch=(10, 11, 2), hd=(0, 8, 0), wR=(-0.12, -0.26, 0.90), eR=(0.9, -0.4, 0), l2r=g(-0.42, 0.04, 0.90), eL=(0.7, -0.7, 0), fL=(0.09, 0, 0.42, 0, 6), fR=(0.12, 0, -0.26, 26, 20), toeR=18)
    kfA = up(khA, root=(0, -0.20, 0.12), pel=(30, 12, 0), ch=(38, 9, 5), hd=(-4, 7, 0), wR=(-0.62, -0.24, 0.58), eR=(0.7, -0.4, 0.5), l2r=g(0.94, -0.02, 0.10), eL=(0.9, -0.5, -0.6))
    keA = up(kfA, pel=(34, 11, 0), ch=(44, 8, 5), wR=(-0.72, -0.18, 0.40), l2r=g(0.80, 0.14, -0.62), eL=(0.8, -0.3, -0.8))
    C['KatA'] = one((0, KAT), (0.06, kwA), (0.115, khA), (0.16, kfA), (0.24, keA), (0.34, keA), (0.52, KAT))
    kwB = up(WIDE, root=(0, -0.17, 0.06), pel=(34, 8, 0), ch=(42, 7, 6), hd=(-6, 6, 0), wR=(-0.72, -0.06, 0.28), eR=(0.6, -0.2, 0.7), l2r=g(0.66, 0.44, -0.62), eL=(0.9, -0.3, -0.7), fL=(0.09, 0, 0.42, 0, 6))
    khB = up(khA, pel=(4, 12, 0), ch=(4, 11, -2), wR=(-0.18, -0.22, 0.90), l2r=g(0.36, 0.05, 0.92))
    kfB = up(WIDE, root=(0, -0.18, 0.12), pel=(-24, 9, 0), ch=(-34, 8, -5), hd=(4, 6, 0), wR=(0.34, -0.12, 0.72), eR=(0.9, -0.5, -0.1), l2r=g(-0.94, 0.02, 0.16), eL=(0.3, -0.9, 0.5), fL=(0.09, 0, 0.42, 0, 6))
    keB = up(kfB, pel=(-32, 8, 0), ch=(-40, 7, -5), wR=(0.52, -0.06, 0.40), l2r=g(-0.78, 0.20, -0.58))
    C['KatB'] = one((0, keA), (0.05, kwB), (0.105, khB), (0.15, kfB), (0.23, keB), (0.33, keB), (0.52, KAT))
    def spin(r, y): return dict(up(WIDE, root=(0, y, 0.10), pel=(-6, 8, 0), ch=(-20, 6, -8), hd=(24, 4, 0), wR=(0.40, -0.16, 0.76), eR=(0.9, -0.5, 0), l2r=g(-0.86, 0.04, 0.50), eL=(0.4, -0.9, 0.4), fL=(0.10, 0, 0.18, 0, 16), fR=(0.12, 0, -0.22, 14, 24)), ry=r)
    C['KatC'] = one((0, keB), (0.09, dict(up(kwA, root=(0, -0.26, 0)), ry=-34)), (0.16, spin(50, -0.22)), (0.22, spin(150, -0.18)), (0.28, spin(250, -0.18)), (0.34, spin(330, -0.22)), (0.42, dict(up(kfA, root=(0, -0.24, 0.10)), ry=352)), (0.54, dict(up(keA, root=(0, -0.20, 0.08)), ry=360)), (0.76, dict(KAT, ry=360)))
    # carried: one hand, out from the hip and trailing. Only the arm is used; the rest of her is running
    CARRY = up(RELAX, aR=(-26, 30, 22), aL=(2, 9, 14)); C['KatCarry'] = dict(keys=((0, CARRY), (0.6, up(CARRY, aR=(-23, 32, 26))), (1.2, CARRY)), loop=True)
    BCARRY = up(RELAX, wR=(0.10, 0.02, 0.24), eR=(0.7, -0.8, 0.1)); C['BatCarry'] = dict(keys=((0, BCARRY), (0.6, up(BCARRY, wR=(0.11, -0.01, 0.25))), (1.2, BCARRY)), loop=True)
    # drawn from over the shoulder
    C['KatDraw'] = one((0, RELAX), (0.12, up(RELAX, wR=(-0.10, 0.52, -0.14), eR=(0.9, 0.5, 0.3), ch=(-14, 2, -6), hd=(10, 0, 0))), (0.20, up(RELAX, wR=(0.04, 0.80, 0.24), eR=(0.9, 0.1, 0), ch=(-4, 0, -4))), (0.30, up(WIDE, wR=(0.40, 0.02, 0.72), eR=(0.9, -0.4, 0), ch=(10, 6, 0))), (0.46, up(RELAX, wR=(0.46, -0.52, 0.30))), (0.66, CARRY))
    # a bat: slower back, all hips, and it goes a long way past
    BAT = up(WIDE, pel=(-34, 5, 0), ch=(-22, 5, 0), hd=(6, 4, 0), wR=(0.06, -0.06, 0.20), eR=(0.9, -0.4, -0.5), l2r=g(-0.30, 0.86, -0.42), eL=(0.4, -0.9, 0.2))
    C['BatHold'] = dict(keys=((0, BAT), (0.35, up(BAT, l2r=g(-0.18, 0.90, -0.34), root=(0, -0.145, 0))), (0.7, BAT)), loop=True)
    bw = up(BAT, root=(0, -0.17, -0.12), pel=(-54, 4, 0), ch=(-46, 4, -6), hd=(24, 5, 0), wR=(0.30, 0.10, -0.12), l2r=g(-0.42, 0.52, -0.74), fL=(0.09, 0.08, 0.30, -8, 8))
    bh = up(WIDE, root=(0, -0.20, 0.12), pel=(18, 9, 0), ch=(14, 9, 4), hd=(0, 7, 0), wR=(-0.14, -0.22, 0.92), eR=(0.9, -0.4, 0), l2r=g(-0.50, 0.02, 0.86), eL=(0.8, -0.6, 0), fL=(0.09, 0, 0.42, 0, 6), fR=(0.12, 0, -0.26, 40, 6), toeR=30)
    bf = up(bh, pel=(48, 6, 0), ch=(52, 2, 6), hd=(-6, 4, 0), wR=(-0.66, 0.06, 0.44), eR=(0.5, -0.2, 0.9), l2r=g(0.86, 0.32, -0.30), eL=(0.9, -0.2, -0.7))
    be = up(bf, wR=(-0.62, 0.22, 0.20), l2r=g(0.46, 0.34, -0.80), ch=(56, -2, 6))
    C['BatA'] = one((0, BAT), (0.12, bw), (0.19, bh), (0.25, bf), (0.34, be), (0.44, be), (0.62, BAT))
    bwB = up(WIDE, root=(0, -0.17, 0.02), pel=(44, 6, 0), ch=(50, 3, 6), hd=(-14, 5, 0), wR=(-0.66, 0.10, 0.14), eR=(0.5, -0.2, 0.9), l2r=g(0.52, 0.48, -0.70), eL=(0.9, -0.2, -0.7), fL=(0.09, 0, 0.36, 0, 6))
    bfB = up(bh, pel=(-26, 6, 0), ch=(-40, 4, -6), wR=(0.40, 0.02, 0.62), l2r=g(-0.90, 0.26, 0.10), eL=(0.3, -0.9, 0.5))
    C['BatB'] = one((0, be), (0.09, bwB), (0.16, up(bh, ch=(4, 9, -4), l2r=g(0.46, 0.02, 0.88))), (0.22, bfB), (0.32, up(bfB, wR=(0.46, 0.12, 0.34), l2r=g(-0.62, 0.50, -0.60))), (0.42, up(bfB, wR=(0.46, 0.12, 0.34), l2r=g(-0.62, 0.50, -0.60))), (0.60, BAT))
    # over the fence: knees, then up from the ground
    C['BatC'] = one((0, BAT), (0.16, up(bw, root=(0, -0.30, -0.14), pel=(-60, 14, 0), ch=(-50, 12, -8), wR=(0.40, -0.40, -0.10), l2r=g(-0.62, -0.34, -0.70))), (0.25, up(bh, root=(0, -0.20, 0.14), wR=(-0.10, -0.36, 0.88), l2r=g(-0.30, -0.40, 0.86))),
                    (0.32, up(bh, root=(0, -0.02, 0.18), pel=(40, -4, 0), ch=(40, -12, 8), hd=(0, -12, 0), wR=(-0.44, 0.50, 0.62), eR=(0.7, -0.4, 0.5), l2r=g(0.52, 0.80, 0.30))), (0.42, up(bf, root=(0, -0.02, 0.16), ch=(58, -12, 8), hd=(-4, -16, 0), wR=(-0.56, 0.52, 0.24), l2r=g(0.62, 0.34, -0.70))),
                    (0.58, up(bf, root=(0, -0.05, 0.14), ch=(56, -8, 8), hd=(-4, -14, 0), wR=(-0.56, 0.48, 0.20), l2r=g(0.56, 0.30, -0.76))), (0.80, BAT))
    # one-handed: down across, and back up. For anything short, sharp or stale
    ca = up(WIDE, root=(0, -0.14, -0.04), pel=(-30, 4, 0), ch=(-30, 2, -6), hd=(6, 4, 0), wR=(0.30, 0.52, 0.02), eR=(0.9, 0.2, -0.4), hL=(-0.02, -0.24, 0.52), eL=(0.8, -0.7, 0))
    ch_ = up(WIDE, root=(0, -0.20, 0.12), pel=(12, 13, 0), ch=(18, 13, 4), hd=(0, 9, 0), wR=(-0.06, -0.10, 0.96), eR=(0.9, -0.3, 0), aL=(-24, 30, 50), fL=(0.09, 0, 0.42, 0, 6), fR=(0.12, 0, -0.26, 30, 16), toeR=22)
    cf = up(ch_, pel=(30, 14, 0), ch=(36, 16, 8), wR=(-0.54, -0.58, 0.54), eR=(0.8, -0.2, 0.3))
    C['ChopA'] = one((0, WIDE), (0.07, ca), (0.12, ch_), (0.17, cf), (0.26, cf), (0.42, WIDE))
    C['ChopB'] = one((0, cf), (0.05, up(cf, wR=(-0.62, -0.30, 0.36), ch=(42, 10, 6))), (0.11, up(ch_, wR=(-0.10, -0.06, 0.96))), (0.16, up(ch_, pel=(-20, 7, 0), ch=(-34, 3, -8), wR=(0.56, 0.24, 0.66), aL=(20, 24, 60))), (0.25, up(ch_, pel=(-26, 6, 0), ch=(-40, 0, -8), wR=(0.62, 0.34, 0.44), aL=(24, 24, 60))), (0.42, WIDE))
    # the 9-iron: address, all the way back, all the way through, hold the pose and watch it go
    adr = up(WIDE, pel=(-10, 18, 0), ch=(-4, 20, 0), hd=(0, 20, 0), root=(0, -0.12, -0.08), wR=(-0.30, -0.66, 0.46), eR=(0.8, -0.3, -0.4), l2r=g(0.02, -0.80, 0.58), eL=(0.8, -0.4, -0.2))
    C['Golf'] = one((0, adr), (0.16, up(adr, pel=(-46, 10, 0), ch=(-56, 6, -8), hd=(22, 18, 0), wR=(0.36, 0.44, -0.10), eR=(0.9, 0.1, -0.5), l2r=g(-0.10, 0.62, -0.76), eL=(0.3, -0.9, 0.4))), (0.24, up(adr, ch=(-14, 20, 0), wR=(0.06, -0.50, 0.40), l2r=g(-0.86, -0.42, 0.20))), (0.29, up(adr, pel=(10, 16, 0), ch=(8, 18, 0), root=(0, -0.10, 0.02), wR=(-0.26, -0.60, 0.66), l2r=g(0.10, -0.62, 0.78))),
                    (0.36, up(adr, pel=(40, 2, 0), ch=(44, -4, 8), hd=(-4, 0, 0), root=(0, -0.03, 0.08), wR=(-0.40, 0.44, 0.60), eR=(0.7, -0.4, 0.5), l2r=g(0.66, 0.66, 0.36), fR=(0.10, 0, -0.18, 46, 4), toeR=36)), (0.46, up(adr, pel=(48, -4, 0), ch=(54, -10, 8), hd=(-10, -10, 0), root=(0, -0.01, 0.10), wR=(-0.52, 0.56, 0.20), eR=(0.6, -0.3, 0.7), l2r=g(0.30, 0.30, -0.90), fR=(0.08, 0, -0.14, 58, 2), toeR=46)),
                    (0.80, up(adr, pel=(48, -4, 0), ch=(54, -10, 8), hd=(-10, -12, 0), root=(0, -0.01, 0.10), wR=(-0.52, 0.55, 0.18), eR=(0.6, -0.3, 0.7), l2r=g(0.30, 0.26, -0.92), fR=(0.08, 0, -0.14, 58, 2), toeR=46)), (1.02, WIDE))
    # the chainsaw: rear hand low on the hip, front hand over the top. Shakes when it's working
    SAW = up(WIDE, pel=(14, 7, 0), ch=(20, 10, 0), hd=(0, 8, 0), wR=(-0.02, -0.62, 0.24), eR=(0.7, -0.2, -0.8), l2r=(0.26, 0.10, 0.36), eL=(0.9, -0.5, 0))
    C['SawHold'] = dict(keys=((0, SAW), (0.09, up(SAW, wR=(-0.02, -0.605, 0.245))), (0.18, SAW)), loop=True)
    go = up(SAW, root=(0, -0.17, 0.10), pel=(16, 14, 0), ch=(20, 16, 0), wR=(-0.10, -0.44, 0.54), l2r=(0.22, 0.08, 0.40), fL=(0.09, 0, 0.36, 0, 8), fR=(0.12, 0, -0.26, 22, 24), toeR=14)
    C['SawGo'] = dict(keys=((0, go), (0.04, up(go, wR=(-0.12, -0.41, 0.56), ch=(24, 15, 2))), (0.08, up(go, wR=(-0.08, -0.46, 0.53), ch=(17, 17, -2))), (0.12, up(go, wR=(-0.11, -0.42, 0.55), ch=(22, 15, 1))), (0.16, go)), loop=True)
    # ---- the rest of the guns
    RIF = up(READY, ch=(28, 6, 0), pel=(16, 5, 0), hd=(0, 8, -9), wR=(-0.20, -0.06, 0.46), eR=(1.0, -0.25, 0), l2r=(0.08, -0.01, 0.52), eL=(0.3, -0.95, 0))
    MAG = up(READY, ch=(4, 0, 0), pel=(4, 3, 0), hd=(0, 4, 0), wR=(-0.30, 0.03, 0.90), eR=(0.7, -0.7, 0), l2r=(0.04, -0.05, -0.05), eL=(0.7, -0.7, 0), fL=(0.10, 0, 0.12, 0, 10), fR=(0.12, 0, -0.14, 0, 20))
    MINI = up(WIDE, ch=(24, 2, 0), pel=(12, 0, 0), hd=(0, 7, 0), root=(0, -0.15, -0.04), wR=(0.04, -0.62, 0.20), eR=(0.7, 0.0, -0.9), l2r=(0.28, 0.22, 0.42), eL=(1.0, -0.2, -0.2))
    RKT = up(READY, ch=(14, 2, 0), pel=(10, 3, 0), hd=(0, 5, 10), wR=(-0.02, 0.02, 0.34), eR=(0.7, -0.8, 0), l2r=(0.10, -0.02, 0.34), eL=(0.5, -0.9, 0), fL=(0.06, 0, 0.22, 0, 6), fR=(0.10, 0, -0.26, 8, 26))
    for n, p in (('Rifle', RIF), ('Magnum', MAG), ('Mini', MINI), ('Rocket', RKT)):
        a, b, _ = breathe(p); C[n] = dict(keys=((0, a), (0.8, b), (1.6, a)), loop=True)
    C['RifleFire'] = one((0, RIF), (0.03, up(RIF, wR=(-0.20, -0.04, 0.40), ch=(25, 3, 0), hd=(0, 6, -9))), (0.10, RIF))
    C['MagnumFire'] = one((0, MAG), (0.05, up(MAG, wR=(-0.26, 0.40, 0.66), eR=(0.9, -0.5, 0), ch=(4, -12, 0), pel=(4, -4, 0), hd=(0, -6, 0), root=(0, -0.08, -0.07))), (0.12, up(MAG, wR=(-0.27, 0.44, 0.62), eR=(0.9, -0.5, 0), ch=(4, -10, 0), hd=(0, -4, 0), root=(0, -0.08, -0.06))), (0.30, up(MAG, wR=(-0.30, 0.10, 0.86), ch=(4, -2, 0))), (0.46, MAG))
    C['MiniFire'] = one((0, MINI), (0.025, up(MINI, wR=(0.05, -0.60, 0.16), ch=(22, 0, 0), root=(0, -0.15, -0.06))), (0.06, up(MINI, wR=(0.03, -0.63, 0.19), ch=(25, 1, 0))), (0.10, MINI))
    C['RocketFire'] = one((0, RKT), (0.05, up(RKT, ch=(8, -14, 0), pel=(8, -8, 0), root=(0, -0.12, -0.14), hd=(0, -8, 6))), (0.18, up(RKT, ch=(12, 8, 0), root=(0, -0.12, -0.02))), (0.42, RKT))
    # six out, six in, a flick of the wrist
    C['ReloadV'] = one((0, MAG), (0.12, up(IN, wR=(-0.20, -0.04, 0.52), l2r=(0.08, -0.02, 0.02))), (0.24, up(IN, wR=(-0.22, 0.22, 0.48), l2r=(0.07, 0.02, 0.02), hd=(2, 2, -6), ch=(4, 2, 0))), (0.40, up(IN, wR=(-0.20, -0.20, 0.46), ch=(6, 13, 0), hd=(6, 26, -3), **HIP)), (0.56, up(IN, wR=(-0.20, -0.20, 0.46), **ARC)), (0.66, up(IN, wR=(-0.20, -0.18, 0.46), l2r=(0.06, 0.05, -0.04), eL=(0.9, -0.3, 0), hd=(4, 24, -3))),
                       (0.78, up(IN, wR=(-0.20, -0.20, 0.46), l2r=(0.06, 0.03, -0.02), eL=(0.9, -0.3, 0), hd=(4, 24, -3))), (0.88, up(MAG, wR=(0.10, -0.02, 0.62), aL=(14, 24, 60), ch=(10, 2, 0))), (0.98, up(MAG, wR=(-0.16, 0.0, 0.80), aL=(10, 24, 50))), (1.12, MAG))
    C['ReloadX'] = one((0, RKT), (0.20, up(RKT, wR=(0.0, -0.20, 0.34), hd=(12, 16, 0), ch=(20, 8, 0), hL=(0.30, -0.66, -0.10), eL=(0.8, 0.1, -1))), (0.44, up(RKT, wR=(-0.04, -0.24, 0.36), ch=(8, 8, 0), hd=(10, 14, 0), wL=(0.50, -0.10, 0.62), eL=(1, -0.5, 0))), (0.70, up(RKT, wR=(-0.04, -0.20, 0.34), l2r=(0.10, 0.06, 0.78), eL=(0.7, -0.7, 0), hd=(6, 10, 0))),
                       (0.86, up(RKT, wR=(-0.04, -0.18, 0.34), l2r=(0.10, 0.06, 0.52), eL=(0.7, -0.7, 0))), (1.05, up(RKT, wR=(-0.03, -0.06, 0.34))), (1.25, RKT))
    # overarm: wound up and pointing at where it's going, then let go
    THR = up(READY, pel=(-34, -4, 0), ch=(-30, -8, 6), hd=(16, 0, 0), root=(0, -0.09, -0.08), wR=(0.34, 0.36, -0.30), eR=(0.9, 0.2, -0.4), wL=(-0.02, 0.16, 0.90), eL=(0.7, -0.7, 0), fL=(0.04, 0, 0.26, -4, 4), fR=(0.07, 0, -0.26, 4, 40))
    C['ThrowHold'] = dict(keys=((0, THR), (0.5, up(THR, root=(0, -0.10, -0.09), wR=(0.34, 0.34, -0.33))), (1.0, THR)), loop=True)
    C['Throw'] = one((0, up(THR, ch=(-26, -4, 4))), (0.08, up(THR, pel=(-40, -6, 0), ch=(-36, -10, 6), wR=(0.36, 0.30, -0.42))), (0.17, up(READY, pel=(14, 10, 0), ch=(18, 10, -2), root=(0, -0.10, 0.12), wR=(-0.02, 0.42, 0.78), eR=(0.9, 0.1, 0.1), aL=(-30, 26, 60), fL=(0.04, 0, 0.36, 0, 4), fR=(0.05, 0, -0.20, 34, 8), toeR=26)),
                     (0.26, up(READY, pel=(30, 18, 0), ch=(38, 20, 4), hd=(0, 8, 0), root=(0, -0.13, 0.16), wR=(-0.50, -0.50, 0.62), eR=(0.8, -0.2, 0.2), aL=(-36, 24, 50), fL=(0.04, 0, 0.36, 0, 4), fR=(0.05, 0.06, -0.10, 50, 6), toeR=30)), (0.36, up(READY, pel=(28, 16, 0), ch=(34, 18, 4), root=(0, -0.12, 0.14), wR=(-0.44, -0.60, 0.46), aL=(-24, 22, 40), fL=(0.04, 0, 0.36, 0, 4))), (0.56, READY))
    # ---- at home, for whoever you're not being. Seats are 0.355 of a leg below standing; the game lifts the short ones (home.cpp)
    SEAT = dict(root=(0, -0.355, 0), pel=(0, -12, 0), ch=(0, 16, 0), hd=(0, 8, 0), fL=(0.06, 0, 0.50, 0, 10), fR=(0.06, 0, 0.46, 0, 10), kn=0.10)
    ph = up(SEAT, ch=(0, 22, 0), hd=(6, 28, 3), wR=(-0.02, -0.36, 0.52), eR=(0.6, -0.8, 0), wL=(0.10, -0.62, 0.42), eL=(0.7, -0.6, 0), lL=(82, 4, 20, 10), fR=(0.02, 0, 0.46, 0, 6)); ph.pop('fL', None)
    C['SitPhone'] = dict(keys=((0, ph), (0.9, up(ph, wR=(-0.03, -0.34, 0.52), hd=(6, 30, 3), lL=(84, 4, 34, 20))), (1.5, up(ph, wR=(-0.02, -0.37, 0.51), lL=(82, 4, 14, 0))), (2.4, up(ph, hd=(2, 24, -4), ch=(0, 19, 2), wR=(0.00, -0.35, 0.53), lL=(84, 4, 36, 18))), (3.2, up(ph, lL=(82, 4, 16, 4))), (4.0, ph)), loop=True, fps=14)
    gm = up(SEAT, root=(0, -0.355, 0.05), pel=(0, 4, 0), ch=(0, 24, 0), hd=(0, 2, 0), wR=(-0.10, -0.52, 0.55), wL=(-0.10, -0.52, 0.55), eR=(0.8, -0.6, -0.2), eL=(0.8, -0.6, -0.2), fL=(0.12, 0, 0.40, 0, 14), fR=(0.12, 0, 0.44, 0, 14))
    C['SitGame'] = dict(keys=((0, gm), (0.4, up(gm, wR=(-0.10, -0.50, 0.55), hd=(0, 0, 0))), (0.8, up(gm, ch=(-8, 26, -9), pel=(-4, 4, -5), hd=(-6, 2, -10), wR=(-0.06, -0.42, 0.56), wL=(-0.14, -0.48, 0.54))), (1.3, up(gm, ch=(10, 26, 12), pel=(4, 4, 6), hd=(8, 2, 12), wR=(-0.14, -0.48, 0.54), wL=(-0.06, -0.40, 0.56))),
                                (1.7, gm), (2.3, up(gm, root=(0, -0.345, 0.09), ch=(0, 32, 0), hd=(0, -8, 0), wR=(-0.10, -0.44, 0.62), wL=(-0.10, -0.44, 0.62))), (2.6, up(gm, root=(0, -0.33, 0.10), ch=(0, 30, 0), hd=(0, -10, 0), wR=(-0.10, -0.36, 0.62), wL=(-0.10, -0.36, 0.62))), (3.0, up(gm, wR=(-0.10, -0.50, 0.55))), (3.6, gm)), loop=True, fps=15)
    nap = dict(floor=1, root=(0, -0.86, -0.10), pel=(6, -86, 4), ch=(4, 4, 0), hr=(26, 8, 4), lL=(12, 6, 26, 24), lR=(44, 10, 78, 20), aL=(30, 34, 104), aR=(154, 26, 118))
    C['Sleep'] = dict(keys=((0, nap), (1.7, up(nap, ch=(4, 8, 0), aL=(33, 34, 102), hr=(27, 10, 4))), (3.4, nap)), loop=True, fps=10)
    arc = dict(root=(0, -0.06, 0), pel=(0, 6, 0), ch=(0, 16, 0), hd=(0, 14, 0), fL=(0.05, 0, 0.14, 0, 8), fR=(0.07, 0, -0.16, 0, 16), wR=(-0.02, -0.60, 0.62), wL=(-0.02, -0.60, 0.62), eR=(0.7, -0.7, 0), eL=(0.7, -0.7, 0))
    C['Arcade'] = dict(keys=((0, arc), (0.16, up(arc, wR=(-0.02, -0.54, 0.60))), (0.30, arc), (0.46, up(arc, wR=(-0.02, -0.54, 0.60), wL=(-0.10, -0.60, 0.62))), (0.62, arc), (1.0, up(arc, ch=(0, 18, -10), pel=(0, 6, -5), root=(-0.04, -0.07, 0), hd=(0, 14, -8), wL=(0.08, -0.60, 0.62))), (1.35, up(arc, ch=(0, 18, 10), pel=(0, 6, 5), root=(0.04, -0.07, 0), hd=(0, 14, 8), wL=(-0.12, -0.60, 0.62), wR=(-0.02, -0.54, 0.60))),
                               (1.7, arc), (1.95, up(arc, root=(0, -0.03, 0.02), ch=(0, 22, 0), hd=(0, 8, 0), wR=(-0.02, -0.50, 0.60), fL=(0.05, 0.05, 0.14, 0, 8))), (2.15, arc), (2.5, up(arc, wR=(-0.02, -0.54, 0.60))), (2.7, arc)), loop=True, fps=18)
    dn = dict(root=(0, -0.07, 0), pel=(0, 2, 0), ch=(0, 4, 0), hd=(0, 0, 0), fL=(0.07, 0, 0.02, 0, 14), fR=(0.07, 0, -0.02, 0, 14), hL=(0.30, -0.24, 0.34), hR=(0.30, -0.24, 0.34), eL=(0.8, -0.7, -0.2), eR=(0.8, -0.7, -0.2))
    side = up(dn, root=(0.10, -0.11, 0), pel=(8, 2, 9), ch=(-14, 4, -12), hd=(6, -2, 9), hL=(0.34, 0.10, 0.30), hR=(0.22, -0.46, 0.36), fR=(0.02, 0, -0.02, 26, 14), toeR=18)
    C['DanceA'] = dict(keys=((0, side), (0.25, up(dn, root=(0, -0.03, 0))), (0.5, mirror(side)), (0.75, up(dn, root=(0, -0.03, 0))), (1.0, side), (1.25, up(dn, root=(0, -0.02, 0), hL=(0.16, 0.62, 0.20), hR=(0.16, 0.62, 0.20), hd=(0, -8, 0))), (1.5, up(mirror(side), hL=(0.12, 0.70, 0.14), hR=(0.14, 0.70, 0.12))), (1.75, up(dn, root=(0, -0.02, 0), hL=(0.10, 0.74, 0.10), hR=(0.10, 0.74, 0.10))), (2.0, side)), loop=True, fps=20)
    sw = up(dn, root=(0.07, -0.09, 0), pel=(-10, 4, 7), ch=(12, 4, -9), hd=(-4, 2, 8), hL=(0.40, -0.40, 0.10), hR=(-0.10, 0.10, 0.44), fL=(0.05, 0, 0.10, 0, 10), fR=(0.05, 0, -0.08, 22, 12), toeR=16)
    C['DanceB'] = dict(keys=((0, sw), (0.4, up(dn, root=(0, -0.05, 0), ry=20, hL=(0.30, 0.10, 0.30), hR=(0.10, -0.20, 0.44))), (0.8, up(mirror(sw), ry=40)), (1.2, up(dn, root=(0, -0.05, 0), ry=20, hL=(0.10, -0.20, 0.44), hR=(0.30, 0.10, 0.30))), (1.6, sw), (2.0, up(dn, root=(0, -0.12, 0.02), pel=(0, 12, 0), ch=(0, 10, 0), hL=(0.26, -0.50, 0.40), hR=(0.26, -0.50, 0.40), ry=-20)), (2.4, up(mirror(sw), ry=-40)), (2.8, up(dn, root=(0, -0.04, 0), hL=(0.34, 0.30, 0.10), hR=(0.34, 0.30, 0.10), hd=(0, -8, 0), ry=-20)), (3.2, sw)), loop=True, fps=18)
    mug = up(RELAX, pel=(0, 0, 4), ch=(0, 2, -4), hd=(6, 4, 2), fL=(0, 0, 0.06, 0, 8), fR=(0.02, 0, -0.03, 0, 18), wR=(0.04, -0.46, 0.46), eR=(0.6, -0.8, -0.1), hL=(0.28, -0.52, 0.00), eL=(1, 0.0, -0.6))
    C['Drink'] = dict(keys=((0, mug), (0.9, mug), (1.4, up(mug, wR=(-0.20, 0.00, 0.36), eR=(0.8, -0.5, 0.1), hd=(0, -10, 0), ch=(0, -3, -2))), (2.1, up(mug, wR=(-0.20, 0.03, 0.35), eR=(0.8, -0.4, 0.1), hd=(0, -16, 0), ch=(0, -5, -2))), (2.7, up(mug, hd=(-8, 4, 0))), (3.8, up(mug, pel=(0, 0, -4), ch=(0, 2, 4), hd=(-10, 2, -2))), (4.8, mug)), loop=True, fps=12)
    pet = up(RELAX, root=(0, -0.03, 0.02), pel=(0, 6, 0), ch=(-6, 8, 0), hd=(0, 6, 8), wR=(-0.16, -0.10, 0.72), eR=(0.7, -0.7, 0), wL=(0.06, -0.62, 0.40), eL=(0.6, -0.7, -0.2), fL=(0.02, 0, 0.10, 0, 8), fR=(0.03, 0, -0.08, 14, 12), toeR=10)
    C['Pet'] = dict(keys=((0, pet), (0.45, up(pet, wR=(0.10, -0.12, 0.68), hd=(0, 8, 12))), (0.9, up(pet, wR=(-0.18, -0.04, 0.72))), (1.35, up(pet, wR=(0.08, -0.12, 0.68), hd=(4, 8, 14))), (1.8, pet), (2.3, up(pet, wR=(-0.05, -0.22, 0.66), hd=(-4, 10, 4), root=(0, -0.05, 0.04))), (2.8, pet)), loop=True, fps=12)
    wr = up(RELAX, pel=(0, 0, 0), ch=(-8, 2, 0), hd=(-4, -8, 0), fL=(0.02, 0, 0.04, 0, 8), fR=(0.03, 0, -0.06, 0, 16), wR=(-0.04, 0.30, 0.66), eR=(0.9, -0.2, -0.2), hL=(0.26, -0.50, 0.06), eL=(1, 0, -0.6))
    TH = up(wr, ch=(4, 0, 0), hd=(6, -4, 9), pel=(0, 0, -5), wR=(-0.24, -0.06, 0.32), eR=(0.4, -0.9, 0.2))
    C['Write'] = dict(keys=((0, wr), (0.2, up(wr, wR=(-0.10, 0.36, 0.66))), (0.4, up(wr, wR=(-0.02, 0.28, 0.67))), (0.6, up(wr, wR=(0.04, 0.36, 0.65))), (0.8, up(wr, wR=(0.08, 0.26, 0.66))), (1.1, up(wr, wR=(0.10, 0.16, 0.62))), (1.7, TH), (2.8, up(TH, hd=(-4, -4, 7))), (3.5, TH), (4.0, wr)), loop=True, fps=14)
    tree = dict(root=(-0.075, -0.01, 0), pel=(0, 0, 0), ch=(0, 0, 0), hd=(0, -4, 0), fR=(-0.10, 0, 0, 0, 4), fL=(-0.10, 0.52, 0.02, 30, 78), kn=0.9, wL=(-0.12, 0.92, 0.04), wR=(-0.20, 0.92, 0.04), eL=(1, 0.2, 0), eR=(1, 0.2, 0))
    war = dict(root=(0.02, -0.26, 0), pel=(0, 0, 0), ch=(0, 0, 0), hd=(70, 0, 0), fL=(0.62, 0, 0, 0, 70), fR=(0.52, 0, 0, 0, 14), kn=0.5, wL=(0.96, 0.02, 0), wR=(0.96, 0.02, 0), eL=(0.1, -1, 0), eR=(0.1, -1, 0))
    dog = dict(root=(0, -0.30, -0.10), pel=(0, 98, 0), ch=(0, 6, 0), hd=(0, 120, 0), fL=(0.05, 0, -0.42, 22, 6), fR=(0.05, 0, -0.42, 22, 6), wL=(0.12, -0.72, 0.66), wR=(0.12, -0.72, 0.66), eL=(0.6, 0, -0.7), eR=(0.6, 0, -0.7))
    C['Yoga'] = dict(keys=((0, tree), (1.6, up(tree, root=(-0.085, -0.012, 0), ch=(0, 0, -3), wL=(-0.10, 0.93, 0.04))), (3.0, tree), (4.0, up(war, root=(0, -0.12, 0), fL=(0.40, 0, 0, 0, 40), fR=(0.40, 0, 0, 0, 10))), (4.8, war), (6.4, up(war, root=(0.03, -0.28, 0))), (7.4, up(war, root=(0, -0.10, 0), fL=(0.24, 0, 0, 0, 20), fR=(0.24, 0, 0, 0, 10), hd=(20, 0, 0), wL=(0.60, -0.40, 0.10), wR=(0.60, -0.40, 0.10))), (8.4, tree)), loop=True, fps=10)
    pr = up(RELAX, pel=(14, 0, 7), ch=(-8, -2, -7), hd=(-10, 0, 6), fL=(0.02, 0, 0.10, 0, 14), fR=(0.02, 0, -0.04, 0, 14), hR=(0.28, -0.50, 0.02), eR=(1, 0, -0.6), wL=(-0.02, 0.22, 0.10), eL=(1, 0.1, 0))
    C['Primp'] = dict(keys=((0, pr), (0.6, up(pr, wL=(-0.06, 0.30, 0.02), hd=(-14, -2, 9))), (1.1, up(pr, wL=(0.04, 0.16, 0.14))), (1.8, up(mirror(pr))), (2.4, up(mirror(pr), wR=(-0.06, 0.30, 0.02), hd=(14, -2, -9))), (3.0, up(mirror(pr), wR=(0.04, 0.16, 0.14))), (3.7, up(RELAX, hR=(0.28, -0.50, 0.02), eR=(1, 0, -0.6), hL=(0.28, -0.50, 0.02), eL=(1, 0, -0.6), hd=(0, -6, 0), ch=(0, -5, 0))), (4.4, up(RELAX, hR=(0.28, -0.50, 0.02), eR=(1, 0, -0.6), hL=(0.28, -0.50, 0.02), eL=(1, 0, -0.6), hd=(0, 2, 0), ch=(24, 0, 0), pel=(20, 0, 0))), (5.2, pr)), loop=True, fps=14)
    flr = dict(floor=1, root=(0, -0.86, 0), pel=(0, -6, 0), ch=(0, 18, 0), hd=(0, 10, 0), lL=(84, 34, 128, 10), lR=(84, 34, 122, 10), wL=(0.10, -0.62, 0.34), eL=(0.7, -0.5, -0.3), wR=(-0.02, -0.40, 0.44), eR=(0.7, -0.7, 0))
    C['FloorEat'] = dict(keys=((0, flr), (0.5, up(flr, wR=(-0.22, 0.02, 0.36), eR=(0.8, -0.5, 0.1), hd=(0, 2, 0))), (0.9, up(flr, wR=(-0.22, 0.03, 0.34), eR=(0.8, -0.5, 0.1), hd=(0, 8, 0), ch=(0, 22, 0))), (1.4, up(flr, wR=(-0.04, -0.36, 0.46), hd=(0, 6, 0))), (2.0, up(flr, hd=(14, 6, 4))), (2.7, up(flr, hd=(-12, 4, -4), wR=(0.04, -0.40, 0.44))), (3.6, flr)), loop=True, fps=12)
    tx = up(RELAX, pel=(0, 0, 6), ch=(0, 8, -6), hd=(4, 24, 0), fL=(0.02, 0, 0.12, 0, 10), fR=(0.02, 0, -0.02, 0, 12), wR=(-0.04, -0.30, 0.50), eR=(0.6, -0.8, 0), hL=(0.02, -0.46, 0.26), eL=(0.8, -0.5, -0.2))
    C['Text'] = dict(keys=((0, tx), (0.8, up(tx, wR=(-0.05, -0.28, 0.50))), (1.8, up(tx, pel=(0, 0, -5), ch=(0, 8, 5), hd=(-2, 22, 0))), (2.6, up(tx, pel=(0, 0, -5), ch=(0, 4, 5), hd=(-24, -2, 0), wR=(0.02, -0.38, 0.48))), (3.4, up(tx, pel=(0, 0, -5), ch=(0, 8, 5), hd=(0, 24, 0))), (4.4, tx)), loop=True, fps=12)
    # hanging off a cable car: right hand round a pole in front of her, leaning out, the other one enjoying itself
    rd = dict(root=(0.10, -0.05, 0), pel=(6, 2, -9), ch=(8, 0, -5), hd=(6, -6, 4), fL=(0.02, 0, -0.10, 0, 20), fR=(0.02, 0, 0.12, 0, 0), wR=(0.34, 0.16, 0.52), eR=(0.4, -0.9, -0.2), hL=(0.46, -0.24, 0.02), eL=(0.6, -0.4, -0.7))
    C['Ride'] = dict(keys=((0, rd), (0.9, up(rd, root=(0.13, -0.06, 0), pel=(8, 2, -12), hL=(0.52, -0.10, -0.04), hd=(12, -8, 5))), (1.8, up(rd, hL=(0.50, -0.02, 0.06), hd=(20, -6, 3))), (2.6, up(rd, root=(0.08, -0.05, 0), pel=(4, 2, -7), hL=(0.44, -0.30, 0.04), hd=(-4, -4, 4))), (3.6, rd)), loop=True, fps=14)
    C['RideR'] = dict(keys=tuple((t, mirror(k)) for t, k in C['Ride']['keys']), loop=True, fps=14)
    for n in ('CarIn', 'CarOut', 'CarJack'): C[n + 'R'] = one(*[(t, mirror(k)) for t, k in C[n]['keys']])
    t = punched(); C.update({n: t[n] for n in ('HitL', 'HitR', 'HitGut', 'HitBk', 'FallK')})
    return C

def settle(sk, pose, body):
    """a lying pose rests on the floor: drop or lift the whole body so its lowest part (not hair or hems) touches"""
    lo = min((q @ (v - sk.h[n]) + p)[1] for n, pts in body.items() for q, p in (pose[n],) for v in pts)
    return {n: (q, p - V(0, lo, 0)) for n, (q, p) in pose.items()}

def build(sk, body, fps=30.0):
    """-> [(name, loop, fps, stride in model units, [ {bone: (R, p)} per frame ])]"""
    out = []
    for name, c in clip_list().items():
        if 'cycle' in c:
            n = c['n']; fr = [solve(sk, controls(sk, c['cycle'](i / n))) for i in range(n)]
            out.append((name, True, fps, c['stride'] * sk.L, fr)); continue
        ts = [t for t, _ in c['keys']]; cs = [controls(sk, k) for _, k in c['keys']]
        fl = [k.get('floor', 0) for _, k in c['keys']]
        rate = c.get('fps', fps); n = int(round(ts[-1] * rate)); loop = c.get('loop', False); fr = []
        for i in range(n if loop else n + 1):
            t = ts[-1] * i / n; p = solve(sk, between(cs, ts, t)); g = float(np.interp(t, ts, fl))
            q = settle(sk, p, body); lift = q['spine'][1][1] - p['spine'][1][1]
            if lift > 0 and g <= 0 and not name.startswith('Car'): g = min(1.0, max(fl)) if max(fl) else 0   # never sink through the floor on the way
            fr.append({b: (r, x + V(0, lift * g, 0)) for b, (r, x) in p.items()})
        out.append((name, loop, float(rate), 0.0, fr))
    return out

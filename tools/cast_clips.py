"""How the people of San Ferro move. Uses the solver in clips.py (two-bone arms and legs, soles kept on the ground) on the crowd's own small skeleton."""
import math, struct
import numpy as np
import clips
from clips import V, ss, up, mirror, gait, one, m2q, Skel, ORDER, RELAX, READY
FULL = {'hips': 'spine', 'chest': 'spine.003', 'head': 'spine.006', 'uaL': 'upper_arm.L', 'faL': 'forearm.L', 'haL': 'hand.L', 'uaR': 'upper_arm.R', 'faR': 'forearm.R', 'haR': 'hand.R', 'thL': 'thigh.L', 'shL': 'shin.L', 'ftL': 'foot.L', 'thR': 'thigh.R', 'shR': 'shin.R', 'ftR': 'foot.R'}

def walk(p, stride=1.34, duty=0.62, lift=0.075, arm=24, elbow=18, roll=3.5, shift=0.016, twist=6, bounce=0.016, crouch=0.012, lean=2, spread=9, width=0.0, dip=0.0, heel=-16, push=40, head=0, armL=None, armR=None, turnout=5):
    k = {}
    for s, q in (('L', p % 1), ('R', (p + 0.5) % 1)):
        reach = stride * duty / 2
        if q < duty: u = q / duty; d = reach * (1 - 2*u); c = 0; pit = heel*(1 - ss(u*5)) + push*ss((u - 0.60)/0.40)
        else: u = (q - duty) / (1 - duty); d = -reach + 2*reach*(ss(u)*0.7 + u*0.3); c = lift*math.sin(math.pi*u**0.9); pit = push + 14*math.sin(math.pi*min(1, u*2.4)) if u < 0.3 else (push + 8)*(1 - ss((u - 0.3)/0.45)) + heel*ss((u - 0.6)/0.4)
        k['f'+s] = (width, c, d + 0.01, pit, turnout); k['toe'+s] = max(0, pit)*0.7 if q < duty else 0
    w = 2*math.pi*p; mid = math.cos(2*(w - math.pi*duty)); sw = math.cos(w); side = math.sin(w)
    k['root'] = (shift*side/0.82, -crouch + bounce*mid, 0); k['pel'] = (-twist*sw, lean*0.6, -roll*side); k['ch'] = (twist*2.0*sw, lean*0.5, roll*0.9*side + dip*side); k['hd'] = (0, head + lean*0.2 - mid, 0)
    for s, a, o in (('L', -sw, armL), ('R', sw, armR)): k['a'+s] = o if o else (arm*a + 3, spread, elbow + 12*max(0, a) + 4*a, 6)
    return k
def cyc(f, st, n=24): return dict(cycle=f, stride=st, n=n)
def loop(*k): return dict(keys=k, loop=True)
def panic(p):   # both arms in the air like they just don't care, except they do
    k = gait(p, 1.95, 0.31, 0.30, lean=10, arm=0, elbow=60, bounce=0.036, crouch=0.05, twist=8, kick=74); w = 2*math.pi*p
    k['aL'] = (158 + 16*math.sin(w), 24 + 10*math.cos(w), 34 + 22*math.sin(w + 1)); k['aR'] = (158 + 16*math.sin(w + 2.4), 24 + 10*math.cos(w + 2), 34 + 22*math.sin(w + 3.4)); return k
def clip_list():
    H = clips.clip_list(); C = {}
    for n in ('Jog', 'Run', 'Pistol', 'Guard', 'PunchL', 'PunchR', 'HitF', 'HitB', 'FallB', 'FallF', 'GetUpB', 'GetUpF', 'Death', 'Crouch', 'StepTurn', 'JogStop', 'CarIn', 'CarOut', 'CarInR', 'CarOutR', 'BatHold', 'BatA', 'Throw'): C[n] = H[n]
    C['WalkM'] = cyc(lambda p: walk(p), 1.34)
    C['WalkF'] = cyc(lambda p: walk(p, stride=1.24, roll=6.5, shift=0.022, twist=8, arm=21, elbow=24, spread=12, width=-0.042, bounce=0.015, turnout=2), 1.24)
    C['WalkS'] = cyc(lambda p: walk(p, stride=1.26, roll=4, shift=0.028, twist=9, arm=25, elbow=34, spread=19, lean=-3, bounce=0.026, dip=6, width=0.018, turnout=12, head=2), 1.26)
    C['WalkH'] = cyc(lambda p: walk(p, stride=1.04, duty=0.65, lift=0.05, roll=5, shift=0.045, twist=7, arm=19, elbow=20, spread=24, lean=-3, bounce=0.014, width=0.040, turnout=13, dip=2), 1.04)
    C['WalkO'] = cyc(lambda p: walk(p, stride=0.74, duty=0.69, lift=0.035, roll=2, shift=0.018, twist=3, arm=10, elbow=42, spread=9, lean=17, bounce=0.008, crouch=0.055, heel=-6, push=22, head=-2), 0.74)
    C['WalkD'] = cyc(lambda p: walk(p, stride=1.22, roll=10, shift=0.036, twist=11, arm=22, elbow=30, spread=20, lean=-3, bounce=0.018, width=-0.055, turnout=0, dip=3, head=-3), 1.22)
    C['Panic'] = cyc(panic, 1.95, 20)
    # standing about
    a = up(RELAX, root=(0.022, -0.016, 0), pel=(3, 1, 2.5), ch=(-2, 1, -3), hd=(8, 2, 0), fL=(0.0, 0, 0.0, 0, 7), fR=(0.05, 0, 0.07, 0, 16), aL=(1, 9, 14), aR=(6, 10, 20)); b = up(mirror(a), hd=(-14, 1, 0))
    C['IdleM'] = loop((0, a), (1.3, up(a, ch=(-2, 2.4, -3), hd=(16, 3, 0))), (2.6, a), (3.3, b), (4.6, up(b, ch=(2, 2.4, 3), hd=(-20, 4, 0))), (5.9, b), (6.6, a))
    f = up(RELAX, root=(-0.040, -0.020, 0), pel=(-6, 1, -7), ch=(6, 0, 8), hd=(10, 2, 3), fL=(0.05, 0, 0.12, 0, 12), fR=(-0.02, 0, -0.02, 0, 5), hR=(0.10, -0.52, -0.02), eR=(1, -0.1, -0.35), aL=(4, 12, 22))
    C['IdleF'] = loop((0, f), (1.6, up(f, ch=(6, 2, 8), hd=(-10, 3, -2))), (3.0, up(f, hd=(-18, 2, -2), aL=(8, 14, 34))), (4.6, up(f, ch=(8, 1, 7), hd=(6, 8, 4))), (6.0, f))
    o = dict(root=(0, -0.055, -0.02), pel=(0, 10, 0), ch=(0, 13, 0), hd=(0, 4, 0), fL=(0.0, 0, 0.04, 0, 8), fR=(0.0, 0, -0.05, 0, 10), hR=(-0.10, -0.80, 0.42), hL=(-0.10, -0.74, 0.42), eR=(0.8, -0.4, -0.4), eL=(0.8, -0.4, -0.4))
    C['IdleO'] = loop((0, o), (1.8, up(o, ch=(0, 15, 0), hd=(22, 2, 3))), (3.6, up(o, hd=(-16, 6, 0))), (5.2, o))
    h = dict(root=(0, -0.014, 0), pel=(0, -3, 0), ch=(0, -5, 0), hd=(0, -2, 0), fL=(0.07, 0, 0.0, 0, 14), fR=(0.07, 0, 0.0, 0, 14), hR=(0.09, -0.50, -0.02), hL=(0.09, -0.50, -0.02), eR=(1, 0, -0.25), eL=(1, 0, -0.25))
    C['IdleHip'] = loop((0, h), (1.4, up(h, ch=(8, -7, 0), hd=(26, -4, 0))), (3.0, up(h, ch=(-6, -5, 0), hd=(-20, 0, 0), pel=(0, -3, 3))), (4.4, h))
    ph = up(RELAX, root=(0, -0.05, -0.03), pel=(0, 7, 0), ch=(0, 4, 0), hd=(0, -4, 0), fL=(0.05, 0, 0.13, 0, 10), fR=(0.06, 0, -0.10, 0, 14), hR=(-0.10, 0.24, 0.42), hL=(-0.10, 0.24, 0.42), eR=(0.9, -0.5, 0), eL=(0.9, -0.5, 0))
    C['IdlePhoto'] = loop((0, a), (1.6, up(a, hd=(20, -12, 0))), (2.1, ph), (3.2, up(ph, ch=(4, 2, 0))), (3.4, up(ph, root=(0, -0.055, -0.03))), (4.0, ph), (4.5, a), (5.5, b), (6.2, a))
    # upper body only, over whatever the legs are doing
    C['Phone'] = loop((0, up(RELAX, wR=(-0.18, 0.44, 0.10), eR=(1, -0.5, 0.1), hd=(-4, 5, 9), aL=(8, 10, 26))), (1.2, up(RELAX, wR=(-0.18, 0.44, 0.10), eR=(1, -0.5, 0.1), hd=(6, 7, 8), aL=(34, 20, 70), ch=(3, 1, 0))), (2.0, up(RELAX, wR=(-0.18, 0.44, 0.10), eR=(1, -0.5, 0.1), hd=(0, 4, 9), aL=(20, 24, 58))), (3.0, up(RELAX, wR=(-0.18, 0.44, 0.10), eR=(1, -0.5, 0.1), hd=(-4, 5, 9), aL=(8, 10, 26))))
    tx = up(RELAX, ch=(0, 7, 0), hd=(0, 30, 0), hR=(-0.20, -0.30, 0.52), eR=(0.7, -0.8, -0.2), aL=(6, 9, 18))
    C['Text'] = loop((0, tx), (0.5, up(tx, hR=(-0.20, -0.28, 0.52))), (1.6, up(tx, hd=(3, 32, 0))), (2.4, tx))
    t = up(RELAX, hd=(0, 2, 0), aL=(14, 14, 40), aR=(20, 16, 60))
    C['TalkA'] = loop((0, t), (0.35, up(t, hR=(0.14, -0.20, 0.55), eR=(0.6, -0.8, -0.2), hd=(4, -3, 0), ch=(5, 0, 0))), (0.7, up(t, hR=(0.30, -0.28, 0.45), eR=(0.6, -0.8, -0.2), hd=(-4, 4, 3), ch=(-3, 2, 0))), (1.1, up(t, hR=(0.10, -0.14, 0.56), eR=(0.6, -0.8, -0.2), hL=(0.12, -0.24, 0.52), eL=(0.6, -0.8, -0.2), hd=(3, 0, 0))), (1.6, up(t, hR=(0.36, -0.22, 0.40), eR=(0.6, -0.8, -0.2), hL=(0.36, -0.22, 0.40), eL=(0.6, -0.8, -0.2), hd=(0, -6, -4), ch=(0, -3, 0))), (2.3, t), (3.0, t))
    C['TalkB'] = loop((0, t), (0.4, up(t, aR=(108, 22, 60), hd=(8, -4, 0), ch=(8, -2, 0))), (0.75, up(t, aR=(96, 30, 84), hd=(-6, 2, 0))), (1.1, up(t, aR=(112, 20, 54), aL=(40, 30, 70))), (1.7, up(t, ch=(-6, 6, 0), hd=(-6, 10, 0))), (2.6, t))
    ls = up(RELAX, ch=(0, -2, 0), hR=(-0.30, -0.34, 0.33), hL=(-0.34, -0.42, 0.29), eR=(0.9, -0.6, 0.1), eL=(0.9, -0.6, 0.1), hd=(0, 1, 0))
    C['Listen'] = loop((0, ls), (0.6, up(ls, hd=(0, 9, 0))), (1.0, up(ls, hd=(0, 0, 0))), (1.4, up(ls, hd=(0, 8, 0))), (2.4, up(ls, hd=(4, 0, 6))), (3.6, ls))
    C['Laugh'] = loop((0, t), (0.25, up(t, ch=(0, -14, 0), hd=(0, -26, 0), aL=(16, 20, 70), aR=(20, 20, 74))), (0.6, up(t, ch=(0, 26, 0), hd=(0, 24, 0), hR=(-0.24, -0.62, 0.32), eR=(0.9, -0.3, -0.3))), (0.8, up(t, ch=(0, 20, 0), hd=(0, 14, 0), hR=(-0.24, -0.60, 0.32), eR=(0.9, -0.3, -0.3))), (1.0, up(t, ch=(0, 27, 0), hd=(0, 24, 0), hR=(-0.24, -0.62, 0.32), eR=(0.9, -0.3, -0.3))), (1.7, t), (3.2, t))
    C['Brolly'] = loop((0, up(RELAX, hR=(-0.08, -0.12, 0.46), eR=(0.6, -0.9, -0.2))), (1.0, up(RELAX, hR=(-0.08, -0.11, 0.46), eR=(0.6, -0.9, -0.2))), (2.0, up(RELAX, hR=(-0.08, -0.12, 0.46), eR=(0.6, -0.9, -0.2))))
    C['Carry'] = loop((0, up(RELAX, aL=(2, 13, 6), aR=(2, 13, 6))), (1.0, up(RELAX, aL=(3, 13, 6), aR=(1, 13, 6))), (2.0, up(RELAX, aL=(2, 13, 6), aR=(2, 13, 6))))
    C['Hold'] = loop((0, up(RELAX, hR=(-0.02, -0.38, 0.52), eR=(0.6, -0.8, -0.4))), (1.2, up(RELAX, hR=(-0.02, -0.37, 0.52), eR=(0.6, -0.8, -0.4))), (2.4, up(RELAX, hR=(-0.02, -0.38, 0.52), eR=(0.6, -0.8, -0.4))))      # a cup, a phone, a lead
    C['Tuck'] = loop((0, up(RELAX, aL=(-6, 10, 20))), (1.0, up(RELAX, aL=(-6, 11, 20))), (2.0, up(RELAX, aL=(-6, 10, 20))))
    # trouble
    cw = dict(root=(0, -0.42, -0.10), pel=(0, 34, 0), ch=(0, 26, 0), hr=(0, 22, 0), fL=(0.03, 0, 0.18, 10, 6), fR=(0.05, 0, -0.10, 34, 10), toeR=24, hR=(-0.14, 0.34, 0.22), hL=(-0.14, 0.34, 0.22), eR=(0.7, 0.1, 0.9), eL=(0.7, 0.1, 0.9))
    C['Cower'] = loop((0, cw), (0.09, up(cw, root=(0.008, -0.425, -0.10))), (0.18, up(cw, root=(-0.006, -0.42, -0.10), hr=(3, 24, 0))), (0.30, cw))
    hu = up(READY, root=(0, -0.02, 0), fL=(0.04, 0, 0.04, 0, 8), fR=(0.04, 0, -0.04, 0, 10), pel=(0, -2, 0), ch=(0, -5, 0), hd=(0, 2, 0), aL=(168, 34, 26), aR=(168, 34, 26))
    C['HandsUp'] = loop((0, hu), (0.5, up(hu, aL=(172, 31, 22), hd=(10, 3, 0))), (1.0, up(hu, aR=(172, 31, 22), hd=(-8, 2, 0))), (1.5, hu))
    dk = dict(root=(0, -0.44, -0.02), pel=(-8, 24, 0), ch=(-6, 12, 0), hd=(0, 2, 0), fL=(0.05, 0, 0.30, 0, 8), fR=(0.06, 0, -0.24, 44, 14), toeR=30, hR=(0.02, 0.08, 0.36), eR=(0.5, -1, 0.1), hL=(-0.12, 0.0, 0.36), eL=(0.6, -1, 0.1))
    C['Duck'] = loop((0, dk), (0.8, up(dk, hd=(16, 0, 0))), (1.6, dk))
    dn = lambda s: dict(root=(0.05*s, -0.05, 0), pel=(14*s, 2, 7*s), ch=(-10*s, -2, -9*s), hd=(8*s, -4, 6*s), fL=(0.03, 0, 0.02, 0, 12), fR=(0.03, 0, 0.02, 0, 12), aL=(70 + 40*s, 40, 80), aR=(70 - 40*s, 40, 80))
    C['Dance'] = loop((0, dn(1)), (0.24, up(dn(1), root=(0.01, -0.10, 0), aL=(80, 44, 70), aR=(80, 44, 70))), (0.48, dn(-1)), (0.72, up(dn(-1), root=(-0.01, -0.10, 0), aL=(80, 44, 70), aR=(80, 44, 70))), (0.96, dn(1)))
    C['Wave'] = loop((0, up(RELAX, aR=(160, 24, 20), hd=(0, -6, 0))), (0.22, up(RELAX, aR=(158, 6, 40), hd=(0, -6, 0))), (0.44, up(RELAX, aR=(160, 24, 20), hd=(0, -6, 0))))
    st = dict(root=(0, -0.50, -0.02), pel=(0, -4, 0), ch=(0, 8, 0), hd=(0, 2, 0), lL=(82, 7, 80, -2), lR=(84, 9, 84, -2), hR=(-0.02, -0.62, 0.46), hL=(-0.02, -0.62, 0.46), eR=(0.8, -0.3, -0.6), eL=(0.8, -0.3, -0.6))
    C['Sit'] = loop((0, st), (1.6, up(st, ch=(0, 10, 0), hd=(16, 6, 0))), (3.4, up(st, hd=(-14, 0, 0))), (4.8, st))
    # somebody's arm is round their throat: bent back on their heels, both hands pulling at it
    hd = dict(root=(0, -0.06, 0.04), pel=(0, -9, 0), ch=(0, -13, 0), hd=(8, -16, 5), fL=(0.10, 0, 0.36, -10, 16), fR=(0.10, 0, 0.12, -4, 18), hR=(-0.20, 0.06, 0.30), hL=(-0.26, 0.10, 0.28), eR=(1.2, 0.15, 0.0), eL=(1.2, 0.15, 0.0))
    C['Held'] = loop((0, hd), (0.22, up(hd, ch=(5, -11, 3), hd=(-6, -18, -4), root=(0.012, -0.07, 0.04), fL=(0.12, 0.10, 0.48, -18, 16))), (0.46, up(hd, root=(0, -0.075, 0.05), ch=(-3, -14, -2), hd=(10, -14, 6))), (0.72, up(hd, ch=(-6, -11, -3), hd=(2, -19, 0), root=(-0.012, -0.065, 0.04), fR=(0.12, 0.10, 0.34, -16, 18))), (1.0, hd))
    C['Grabbed'] = one((0, RELAX), (0.07, up(RELAX, root=(0, -0.05, -0.05), pel=(0, -10, 0), ch=(0, -20, 0), hd=(0, -20, 0), aL=(96, 62, 24), aR=(104, 58, 20), fL=(0.06, 0.14, 0.34, -20, 10))), (0.18, up(hd, root=(0, -0.05, -0.02), aL=(80, 40, 90), hR=(-0.10, 0.10, 0.40), eR=(0.9, -0.5, 0.2), ch=(0, -18, 0))), (0.34, hd))
    # out like a light: the hands slip, the knees go, and they're let down onto their back
    lay = dict(floor=1, root=(0, -0.86, -0.34), pel=(0, -88, 0), ch=(0, -2, 0), hr=(34, 8, 0), lL=(30, 10, 54, 30), lR=(6, 14, 12, 30), aL=(14, 58, 34), aR=(-4, 34, 20))
    C['Limp'] = one((0, hd), (0.30, up(hd, ch=(4, -12, 3), hd=(-6, -18, -5), fL=(0.03, 0.06, 0.22, -10, 10))), (0.55, up(hd, hR=(-0.16, -0.10, 0.34), hL=(-0.20, -0.04, 0.32), hd=(6, -8, 8), root=(0, -0.10, 0.02))), (0.82, up(hd, root=(0, -0.18, -0.04), pel=(0, -6, 0), ch=(0, 2, 5), hd=(12, 22, 14), aL=(10, 16, 22), aR=(8, 14, 18), fL=(0.03, 0, 0.30, 0, 10), fR=(0.04, 0, 0.22, 0, 12))),
                    (1.10, dict(root=(0, -0.62, -0.26), pel=(0, -34, 0), ch=(0, 14, 5), hr=(14, 30, 14), lL=(78, 12, 74, 10), lR=(66, 16, 58, 10), aL=(12, 30, 20), aR=(8, 30, 20))), (1.32, up(lay, root=(0, -0.80, -0.32), pel=(0, -66, 0), ch=(0, 8, 0), hr=(26, 22, 6))), (1.55, lay), (1.62, lay))
    # shouldered out of the way: one foot over the other, arms going
    C['Stagger'] = one((0, RELAX), (0.08, up(RELAX, root=(0.06, -0.06, 0), pel=(16, 4, 14), ch=(22, 0, 20), hd=(-20, -4, 4), fL=(0.10, 0.06, 0.06, 0, 8), fR=(0.02, 0, 0, 10, 10), aL=(40, 76, 40), aR=(-20, 50, 50))), (0.24, up(RELAX, root=(0.05, -0.10, 0.03), pel=(10, 10, -6), ch=(6, 10, -10), hd=(-24, 0, -4), fL=(0.16, 0, 0.08, 0, 14), fR=(-0.10, 0.05, 0.04, 20, 6), aL=(10, 60, 44), aR=(46, 60, 40))), (0.42, up(RELAX, root=(0.02, -0.05, 0), pel=(2, 4, 2), ch=(-6, 4, 3), hd=(-30, 0, 0), aL=(20, 26, 40), aR=(6, 26, 36))), (0.62, RELAX))
    # behind the shield: left arm up and out in front, pistol poking round the side; and what it's like to be hit with one
    sh = up(READY, root=(0, -0.15, 0), pel=(-24, 8, 0), ch=(-10, 10, 0), hd=(14, 6, 0), fL=(0.06, 0, 0.26, 0, 8), fR=(0.09, 0, -0.26, 10, 30), wL=(-0.16, -0.18, 0.62), eL=(1.0, -0.4, 0.1), wR=(0.16, -0.02, 0.74), eR=(0.8, -0.6, 0))
    C['Shield'] = loop((0, sh), (0.5, up(sh, root=(0, -0.165, 0), ch=(-10, 11, 0))), (1.0, sh))
    C['Bash'] = one((0, sh), (0.22, up(sh, root=(0, -0.22, -0.16), pel=(-40, 4, 0), ch=(-22, 6, 0), wL=(-0.06, -0.24, 0.34), wR=(0.24, -0.40, 0.20))), (0.34, up(sh, root=(0, -0.16, 0.24), pel=(16, 16, 0), ch=(14, 12, 0), wL=(-0.22, -0.02, 0.96), fL=(0.06, 0, 0.46, 0, 6), fR=(0.08, 0, -0.18, 40, 12), toeR=30, wR=(0.22, -0.50, 0.10))), (0.46, up(sh, root=(0, -0.17, 0.22), pel=(14, 18, 0), ch=(12, 14, 0), wL=(-0.30, -0.20, 0.80), fL=(0.06, 0, 0.46, 0, 6))), (0.80, sh))
    # ---- people at work: kneeling over somebody, writing things down, drinking coffee on the city's time (beat.cpp)
    kn = dict(floor=1, root=(0, -0.46, 0), pel=(0, 14, 0), ch=(0, 32, 0), hd=(0, 26, 0), lL=(12, 9, 104, 40), lR=(12, 9, 104, 40), hL=(-0.04, -0.52, 0.42), hR=(-0.04, -0.52, 0.42), eL=(0.9, -0.3, -0.4), eR=(0.9, -0.3, -0.4))
    C['Kneel'] = loop((0, kn), (0.5, up(kn, hR=(0.06, -0.50, 0.46), ch=(6, 33, 0))), (1.0, up(kn, hR=(-0.10, -0.46, 0.40), hL=(0.05, -0.52, 0.44), ch=(-5, 30, 0), hd=(8, 24, 0))), (1.7, up(kn, hL=(-0.12, -0.50, 0.40), hd=(-14, 14, 0))), (2.3, kn))
    cp = up(kn, ch=(0, 44, 0), hd=(0, 26, 0), hL=(-0.150, -0.44, 0.42), hR=(-0.150, -0.44, 0.42), eL=(1, 0, 0), eR=(1, 0, 0))
    C['Cpr'] = loop((0, cp), (0.16, up(cp, ch=(0, 58, 0), pel=(0, 22, 0), hd=(0, 30, 0))), (0.40, cp))
    zp = up(kn, hL=(0.02, -0.26, 0.40), hR=(0.02, -0.26, 0.40))
    C['Zap'] = one((0, kn), (0.20, up(zp, hL=(-0.10, -0.22, 0.42), hR=(-0.10, -0.26, 0.42))), (0.34, up(zp, hL=(-0.10, -0.28, 0.42), hR=(-0.10, -0.20, 0.42))), (0.48, up(zp, hL=(-0.10, -0.20, 0.42), hR=(-0.10, -0.28, 0.42))), (0.66, up(zp, ch=(0, 6, 0), hd=(0, 4, 0), hL=(0.10, 0.06, 0.34), hR=(0.10, 0.06, 0.34))), (0.82, up(cp, ch=(0, 54, 0), hL=(-0.02, -0.46, 0.42), hR=(-0.02, -0.46, 0.42))), (1.00, up(cp, ch=(0, 52, 0), hL=(-0.02, -0.46, 0.42), hR=(-0.02, -0.46, 0.42))), (1.16, up(zp, ch=(0, -8, 0), hd=(0, -6, 0), hL=(0.22, -0.10, 0.34), hR=(0.22, -0.10, 0.34))), (1.5, kn))
    ly = dict(floor=1, root=(0, -0.84, -0.34), pel=(0, -89, 0), ch=(0, -2, 0), hr=(10, 6, 0), lL=(4, 8, 6, 34), lR=(3, 10, 5, 34), aL=(-2, 24, 12), aR=(-2, 26, 14))
    C['Lie'] = loop((0, ly), (1.1, up(ly, ch=(0, -5, 0), hr=(4, 6, 0))), (2.4, ly))
    C['Jolt'] = one((0, ly), (0.07, up(ly, ch=(0, -34, 0), hr=(0, -20, 0), aL=(30, 60, 30), aR=(30, 60, 30), lL=(20, 14, 34, 10), lR=(26, 14, 40, 10))), (0.20, up(ly, ch=(0, -20, 0), aL=(14, 70, 20), aR=(14, 70, 20))), (0.36, up(ly, ch=(0, 6, 0), hr=(8, 16, 0), aL=(-2, 40, 14), aR=(-2, 44, 14))), (0.6, ly))
    th = up(ly, aR=(92, 8, 8), hr=(16, 24, 0))
    C['LieThumb'] = loop((0, th), (0.4, up(th, aR=(98, 14, 6))), (0.8, up(th, aR=(88, 4, 10))), (1.2, th))
    su = dict(floor=1, root=(0, -0.80, -0.04), pel=(0, -12, 0), ch=(0, 14, 0), hd=(0, 12, 0), lL=(84, 12, 22, 4), lR=(100, 16, 74, 10), wR=(-0.10, 0.44, 0.14), eR=(1, -0.3, 0.2), hL=(0.18, -0.50, -0.20), eL=(0.9, 0.2, -0.6))
    C['Daze'] = loop((0, su), (0.7, up(su, hd=(14, 6, 8), ch=(4, 12, 4))), (1.5, up(su, hd=(-4, -8, -4))), (2.3, up(su, hd=(-16, 8, -8), ch=(-4, 14, -4))), (3.1, su))
    wr = up(RELAX, ch=(0, 5, 0), hd=(0, 27, 0), hL=(-0.18, -0.28, 0.42), eL=(0.8, -0.7, -0.2), hR=(-0.20, -0.20, 0.42), eR=(0.9, -0.5, -0.1))
    C['Write'] = loop((0, wr), (0.14, up(wr, hR=(-0.15, -0.21, 0.42))), (0.28, up(wr, hR=(-0.19, -0.22, 0.42))), (0.42, up(wr, hR=(-0.13, -0.23, 0.42))), (0.58, up(wr, hR=(-0.20, -0.23, 0.42), hd=(3, 28, 0))), (0.74, up(wr, hR=(-0.14, -0.24, 0.41))), (0.95, up(wr, hR=(-0.10, -0.12, 0.48), hd=(-4, 4, 0))), (1.6, up(wr, hR=(-0.10, -0.13, 0.48), hd=(6, 2, 0))), (1.85, wr))
    sp = up(RELAX, hR=(-0.02, -0.34, 0.44), eR=(0.6, -0.8, -0.4)); dr = up(RELAX, hR=(-0.15, 0.13, 0.27), eR=(0.9, -0.5, 0.1), hd=(0, -12, 0), ch=(0, -4, 0))
    C['Sip'] = loop((0, sp), (0.8, up(sp, hd=(14, 2, 0))), (1.4, up(sp, hd=(4, 0, 0))), (1.85, dr), (2.45, up(dr, hd=(0, -18, 0))), (2.9, sp), (3.8, up(sp, hd=(-16, 0, 0))), (4.8, sp))
    cf = up(RELAX, ch=(0, 9, 0), hd=(0, 20, 0), hL=(-0.13, -0.44, -0.20), hR=(-0.13, -0.42, -0.20), eL=(1, 0.1, -0.5), eR=(1, 0.1, -0.5))
    C['Cuffed'] = loop((0, cf), (0.6, up(cf, hd=(10, 14, 0), ch=(3, 8, 0))), (1.2, up(cf, hd=(-10, 22, 0), ch=(-3, 9, 0))), (1.8, cf))
    hf = dict(root=(0, -0.13, -0.05), pel=(0, 36, 0), ch=(0, 44, 0), hd=(0, 26, 0), fL=(0.08, 0, 0.06, 0, 16), fR=(0.08, 0, 0.0, 0, 16), hL=(0.03, -0.54, 0.20), hR=(0.03, -0.54, 0.20), eL=(1, 0, -0.2), eR=(1, 0, -0.2))
    C['Huff'] = loop((0, hf), (0.26, up(hf, ch=(0, 38, 0), hd=(0, 14, 0), root=(0, -0.12, -0.05))), (0.54, hf), (0.80, up(hf, ch=(0, 38, 0), hd=(6, 10, 0), root=(0, -0.12, -0.05))), (1.08, hf))
    C['Push'] = loop((0, up(RELAX, ch=(0, 9, 0), hd=(0, -2, 0), hL=(0.0, -0.40, 0.46), hR=(0.0, -0.40, 0.46), eL=(0.8, -0.7, -0.3), eR=(0.8, -0.7, -0.3))), (0.9, up(RELAX, ch=(0, 10, 0), hd=(4, -2, 0), hL=(0.0, -0.39, 0.46), hR=(0.0, -0.40, 0.46), eL=(0.8, -0.7, -0.3), eR=(0.8, -0.7, -0.3))), (1.8, up(RELAX, ch=(0, 9, 0), hd=(0, -2, 0), hL=(0.0, -0.40, 0.46), hR=(0.0, -0.40, 0.46), eL=(0.8, -0.7, -0.3), eR=(0.8, -0.7, -0.3))))
    ln = dict(root=(0, -0.055, -0.10), pel=(0, -9, 0), ch=(0, -5, 0), hd=(0, 6, 0), fL=(0.01, 0, 0.20, 0, 8), fR=(-0.10, 0.01, 0.30, 14, 0), hR=(-0.30, -0.34, 0.33), hL=(-0.34, -0.42, 0.29), eR=(0.9, -0.6, 0.1), eL=(0.9, -0.6, 0.1))
    C['Lean'] = loop((0, ln), (1.4, up(ln, hd=(22, 4, 0))), (2.8, up(ln, hd=(18, 7, 0), ch=(0, -3, 0))), (4.0, up(ln, hd=(-20, 4, 0))), (5.4, ln))
    C['Kick'] = one((0, RELAX), (0.14, up(RELAX, root=(-0.05, -0.04, 0), pel=(0, -6, 0), fR=(0.02, 0.22, -0.34, 40, 6), aL=(40, 30, 50), aR=(-30, 40, 50))), (0.28, up(RELAX, root=(-0.05, -0.03, 0.06), pel=(0, -12, 0), ch=(0, 10, 0), fR=(-0.02, 0.24, 0.62, -20, 0), aL=(-30, 50, 40), aR=(50, 50, 50))), (0.40, up(RELAX, root=(-0.05, -0.03, 0.04), pel=(0, -12, 0), ch=(0, 14, 0), fR=(-0.02, 0.24, 0.58, -20, 0), aL=(-10, 60, 60), aR=(40, 60, 60))), (0.66, up(RELAX, root=(-0.03, -0.05, 0), fR=(0.02, 0.24, 0.10, 6, 0), ch=(0, 24, 0), hd=(0, 24, 0), hR=(-0.10, -0.54, 0.40), hL=(-0.16, -0.54, 0.40))), (1.0, up(RELAX, root=(-0.03, -0.02, 0), fR=(0.02, 0.26, 0.12, 6, 0), ch=(0, 24, 0), hd=(0, 10, 0), hR=(-0.10, -0.54, 0.40), hL=(-0.16, -0.54, 0.40))), (1.3, RELAX))
    fx = up(RELAX, pel=(10, -3, 0), ch=(-8, -8, 0), hd=(14, -6, 0), fL=(0.08, 0, 0.10, 0, 20), fR=(0.08, 0, -0.04, 0, 16), hR=(0.20, 0.24, 0.08), hL=(0.20, 0.24, 0.08), eR=(1, 0.05, 0), eL=(1, 0.05, 0))
    C['Flex'] = loop((0, fx), (0.5, up(fx, hR=(0.17, 0.27, 0.06), hL=(0.17, 0.27, 0.06), ch=(-8, -11, 0))), (1.0, fx), (1.5, up(fx, pel=(-14, -3, 0), ch=(16, -8, 0), hd=(-18, -6, 0), hL=(0.22, 0.10, 0.20))), (2.3, up(fx, pel=(-14, -3, 0), ch=(16, -11, 0), hd=(-18, -8, 0), hL=(0.22, 0.10, 0.20))), (2.9, fx))
    bl = up(RELAX, hd=(0, 14, 0), hL=(0.55, 0.02, 0.05), hR=(0.55, 0.02, 0.05), eL=(0.2, -1, 0), eR=(0.2, -1, 0))
    C['Balance'] = loop((0, bl), (0.35, up(bl, ch=(4, 4, 13), hL=(0.52, 0.24, 0.05), hR=(0.52, -0.20, 0.05))), (0.8, up(bl, ch=(-3, 0, -10), hL=(0.52, -0.20, 0.05), hR=(0.50, 0.26, 0.05))), (1.1, up(bl, ch=(0, 12, 6))), (1.5, bl))
    sa = up(RELAX, hd=(0, 4, 0), ch=(0, -3, 0), hR=(-0.02, 0.27, 0.20), eR=(1, -0.1, 0.1))
    C['Salute'] = one((0, RELAX), (0.20, sa), (0.75, sa), (1.0, RELAX))
    C.update(clips.punched())
    return C

def skeleton(J):
    h = {'spine': J['hips'], 'spine.003': J['chest'], 'spine.006': J['head']}; a, c, d = J['hips'], J['chest'], J['head']
    h['spine.001'] = a + (c - a)*0.35; h['spine.002'] = a + (c - a)*0.70; h['spine.004'] = c + (d - c)*0.5; h['spine.005'] = c + (d - c)*0.82; h['pelvis.L'] = h['pelvis.R'] = a; h['eye.l'] = h['eye.r'] = d
    for s, o in (('L', 1), ('R', -1)):
        u, f, w = J['ua'+s], J['fa'+s], J['ha'+s]; t, k, n = J['th'+s], J['sh'+s], J['ft'+s]
        h['shoulder.'+s] = V(o*0.03, u[1] - 0.01, 0.0); h['upper_arm.'+s] = u; h['upper_arm.%s.001' % s] = (u + f)/2; h['forearm.'+s] = f; h['forearm.%s.001' % s] = (f + w)/2; h['hand.'+s] = w
        h['thigh.'+s] = t; h['thigh.%s.001' % s] = (t + k)/2; h['shin.'+s] = k; h['shin.%s.001' % s] = (k + n)/2; h['foot.'+s] = n; h['toe.'+s] = V(n[0], 0.02, 0.075)
    return h
def pack(BONES, PARENT, BODY, P):
    J = BODY['M']; h = skeleton(J); soles = {}
    for s in 'LR': f = J['ft'+s]; soles[s] = np.array([(f[0] + x, 0, 0.032 + z) for x in (-0.04, 0.04) for z in (-0.085, 0.0, 0.105, 0.126)]) - f
    body = {}
    for nm in ('t_tee.M', 'b_jeans.M', 'h_short.M'):
        for p, w in P[nm].v[::3]: body.setdefault(FULL[BONES[w[0]]], []).append(p)
    out = bytearray(); u = lambda f, *a: out.extend(struct.pack('<' + f, *a)); old = clips.clip_list; lst = clip_list(); clips.clip_list = lambda: lst
    try: built = clips.build(Skel(h, soles), body)
    finally: clips.clip_list = old
    u('I', len(built)); L = float(np.linalg.norm(J['shL'] - J['thL']) + np.linalg.norm(J['ftL'] - J['shL']))
    for name, lp, fps, stride, frames in built:
        out.extend(name.encode()[:11].ljust(12, b'\0')); u('HHff', len(frames), int(lp), fps, stride)
        for fr in frames:
            for i, b in enumerate(BONES):
                q, x = fr[FULL[b]]; pa = PARENT[i]
                ofs = x - J[b] if pa < 0 else fr[FULL[BONES[pa]]][0].T @ (x - fr[FULL[BONES[pa]]][1]) - (J[b] - J[BONES[pa]])
                out.extend(np.round(m2q(q)*32767).astype('<i2').tobytes()); out.extend(np.clip(np.round(ofs*8192), -32767, 32767).astype('<i2').tobytes())
    print(len(built), 'clips', len(out), 'bytes, leg', round(L, 3)); return out

#!/usr/bin/env python3
# Paints San Ferro's shop signs, billboards, posters and petrol station boards -> assets/signs.bin + src/signdata.h
# Every brand here is made up for the game. Drawn at 4x with signkit.py, aged, shrunk, packed into two 1024 pages.
import math, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from signkit import *
STRIPS, BLADES, POSTERS, BOARDS, MISC = [], [], [], [], []
def strip(name, bg, lit=1.0, ink=1.6):
    def deco(fn):
        def go():
            c = Cell(256, 64, bg, name, ink); c.lit = lit; r = fn(c) or {}; return c, c.done(**r)
        STRIPS.append((name, bg, lit, go)); return fn
    return deco
def reg(L, w, h):
    def outer(name, bg, lit=1.0, ink=1.6):
        def deco(fn):
            def go():
                c = Cell(w, h, bg, name, ink); r = fn(c) or {}; return c, c.done(**r)
            L.append((name, bg, lit, go)); return fn
        return deco
    return outer
blade, poster, board = reg(BLADES, 64, 192), reg(POSTERS, 112, 128), reg(BOARDS, 341, 170)
OR, GO, RED, GRN, BLU, PNK, TEA, PUR, NAV = rgb('f2602a'), rgb('ffc531'), rgb('d8302a'), rgb('2f9e55'), rgb('2a63c8'), rgb('f58bb4'), rgb('1fa8a0'), rgb('7a3fa8'), rgb('1b2350')
GOLD2 = (rgb('ffe68a'), rgb('e59a1c'))
# ------------------------------------------------------------- little drawings
def nozzle(c, x, y, k, col=WHITE):   # a petrol nozzle with a worried face: bent spout, trigger guard, hose
    p = lambda *q: [(x + a * k, y + b * k) for a, b in q]
    for w, h in ((4.6, INK), (2.4, rgb('4a4a58'))): c.line(p((11, 11), (13, 19), (4, 21)), h, w * k)
    for w, h in ((5.4, INK), (3, rgb('cfd3dc'))): c.line(p((-8, -9), (-16, -9), (-20, -1)), h, w * k)
    for w, h in ((3.6, INK), (1.6, rgb('cfd3dc'))): c.line(p((-4, -2), (-4, 7), (5, 9)), h, w * k)
    c.line(p((0, -2), (-0.5, 4)), INK, 2 * k)
    c.poly(p((-11, -14), (6, -14), (13, -9), (16, 10), (8, 13), (4, -1), (-11, -3)), col, 1.4 * max(1, k * 0.7))
    for s in (0, 1): c.ell(x + (-5 + s * 7) * k, y - 8.6 * k, 3 * k, 3.3 * k, WHITE, 0.9 * max(1, k * 0.7)); c.ell(x + (-5.6 + s * 7) * k, y - 8 * k, 1.3 * k, 1.5 * k, INK, 0)
def bean(c, x, y, r, col=rgb('7a4322'), a=0.5):
    pts = [(math.cos(t) * r, math.sin(t) * r * 0.68) for t in [i * math.pi / 24 for i in range(48)]]; ca, sa = math.cos(a), math.sin(a)
    c.poly([(x + px * ca - py * sa, y + px * sa + py * ca) for px, py in pts], col)
    s = [(-0.9 + i * 0.15, 0.22 * math.sin((-0.9 + i * 0.15) * 3.4)) for i in range(13)]; c.line([(x + (px * ca - py * sa) * r, y + (px * sa + py * ca) * r) for px, py in s], INK, r * 0.12)
def eyes(c, x, y, d, r, look=(0.3, 0.2), lid=0):
    for s in (-1, 1):
        c.ell(x + s * d, y, r, r * 1.15, WHITE, 0.9); c.ell(x + s * d + look[0] * r, y + look[1] * r, r * 0.5, r * 0.55, INK, 0)
        if lid: c.d.pieslice(((x + s * d - r) * S, (y - r * 1.2) * S, (x + s * d + r) * S, (y + r * 1.1) * S), 180, 360, fill=lid); c.line([(x + s * d - r, y - r * 0.05), (x + s * d + r, y - r * 0.05)], INK, 0.8)
def burrito(c, x, y, k, halo=True):
    p = lambda *q: [(x + a * k, y + b * k) for a, b in q]
    if halo: c.ell(x, y - 24 * k, 11 * k, 3.4 * k, GO, 1.1); c.ell(x, y - 24 * k, 7.6 * k, 1.5 * k, c.bg, 0.8)
    for a, b, r, col in ((-7, -14, 5, rgb('6fbf4a')), (0, -16, 5.5, RED), (7, -14, 5, rgb('6fbf4a')), (-3, -12, 4, rgb('7a4322')), (4, -12, 4, rgb('f4d35a'))): c.ell(x + a * k, y + b * k, r * k, r * k, col, 0.9)
    c.poly(p((-13, -12), (-6, -9), (4, -10), (13, -13), (13, 14), (8, 21), (-8, 21), (-13, 14)), rgb('f1d6a0')); c.poly(p((-13.5, 2), (-4, 6), (5, 3), (13.5, 7), (13.5, 14), (8, 21.5), (-8, 21.5), (-13.5, 14)), rgb('cfd3dc'))
    c.line(p((-8, 9), (-5, 19)), rgb('8d93a3'), 0.8); c.line(p((3, 7), (1, 20)), rgb('8d93a3'), 0.8); c.line(p((9, 9), (7, 18)), rgb('8d93a3'), 0.8)
    for a, b, q in ((-7, -5, 1.1), (5, -4, 1.4), (0, -1, 1)): c.ell(x + a * k, y + b * k, q * k, q * k, rgb('cf9b55'), 0)
def smoke(c, x, y, k, col=WHITE):
    for a, b, r in ((0, 0, 4), (4, -6, 5), (-1, -13, 6), (7, -19, 7)): c.ell(x + a * k, y + b * k, r * k, r * k, col, 0.9)
def lotus(c, x, y, k, col=rgb('f7a7c4')):
    for a, l in ((-68, 17), (68, 17), (-38, 20), (38, 20), (0, 22)):
        t = math.radians(a); dx, dy = math.sin(t), -math.cos(t); nx, ny = -dy, dx
        c.poly([(x, y)] + [(x + (dx * l * u + nx * w) * k, y + (dy * l * u + ny * w) * k) for u, w in ((0.3, 4.4), (0.62, 5), (1, 0), (0.62, -5), (0.3, -4.4))], mix(col, WHITE, 0.25 if a == 0 else 0), 1.0)
def leaf(c, x, y, k, col=rgb('57b847')):
    for a, l in ((-100, 10), (100, 10), (-62, 16), (62, 16), (-30, 20), (30, 20), (0, 23)):
        t = math.radians(a); dx, dy = math.sin(t), -math.cos(t); nx, ny = -dy, dx
        c.poly([(x, y)] + [(x + (dx * l * u + nx * w) * k, y + (dy * l * u + ny * w) * k) for u, w in ((0.25, 1.6), (0.55, 3.2), (1, 0), (0.55, -3.2), (0.25, -1.6))], col, 0.9)
    c.line([(x, y), (x + 1.5 * k, y + 8 * k)], INK, 1.4 * k)
def scooter(c, x, y, k, col=rgb('c7ff3d')):
    p = lambda *q: [(x + a * k, y + b * k) for a, b in q]
    c.line(p((-14, 12), (6, 12), (13, -16), (8, -17)), INK, 5 * k); c.line(p((-14, 12), (6, 12), (13, -16), (8, -17)), col, 2.7 * k)
    for a in (-14, 15): c.ell(x + a * k, y + 15 * k, 5.4 * k, 5.4 * k, rgb('3a3a48')); c.ell(x + a * k, y + 15 * k, 2 * k, 2 * k, WHITE, 0.6)
def car(c, x, y, k, col=WHITE, dome=TEA):
    p = lambda *q: [(x + a * k, y + b * k) for a, b in q]
    c.rr(x - 4 * k, y - 17 * k, x + 4 * k, y - 11 * k, 2 * k, dome, 1); c.poly(p((-24, 2), (-22, -3), (-13, -4), (-8, -12), (9, -12), (15, -4), (23, -2), (24, 7), (-24, 7)), col)
    c.poly(p((-10, -4), (-6.5, -10), (-0.5, -10), (-0.5, -4)), rgb('26354f'), 0.8); c.poly(p((1.5, -4), (1.5, -10), (8, -10), (12, -4)), rgb('26354f'), 0.8)
    for a in (-14, 14): c.ell(x + a * k, y + 8 * k, 5 * k, 5 * k, rgb('33303f')); c.ell(x + a * k, y + 8 * k, 2 * k, 2 * k, rgb('cfd3dc'), 0.5)
def crab(c, x, y, k, col=RED):
    for s in (-1, 1):
        for i, (a, b) in enumerate(((17, 12), (19, 6), (18, 0))): c.line([(x + s * 8 * k, y + (4 - i * 2) * k), (x + s * 14 * k, y + (b - 5) * k), (x + s * a * k, y + b * k)], INK, 2.6 * k); c.line([(x + s * 8 * k, y + (4 - i * 2) * k), (x + s * 14 * k, y + (b - 5) * k), (x + s * a * k, y + b * k)], col, 1.2 * k)
        c.line([(x + s * 9 * k, y - 3 * k), (x + s * 16 * k, y - 10 * k)], INK, 3.2 * k); c.ell(x + s * 17 * k, y - 14 * k, 5.4 * k, 5.4 * k, col); c.poly([(x + s * 17 * k, y - 14 * k), (x + s * 14 * k, y - 21 * k), (x + s * 19 * k, y - 21 * k)], c.bg, 0.9)
        c.line([(x + s * 4 * k, y - 5 * k), (x + s * 5 * k, y - 11 * k)], INK, 1.6 * k)
    c.ell(x, y, 12.5 * k, 8.5 * k, col); eyes(c, x, y - 11 * k, 5 * k, 2.8 * k, (0.2, 0.3)); c.arc(x, y, 5.5 * k, 20, 160, INK, 1.2 * k, 3.6 * k)
def cup(c, x, y, k, tea=rgb('d9a26a'), straw=PNK):
    p = lambda *q: [(x + a * k, y + b * k) for a, b in q]
    c.line(p((3, -8), (8, -27)), INK, 4.6 * k); c.line(p((3, -8), (8, -27)), straw, 2.8 * k)
    c.poly(p((-12, -12), (12, -12), (8.5, 19), (-8.5, 19)), tea); c.poly(p((-12, -12), (12, -12), (11.4, -6), (-11.4, -6)), CREAM, 0)
    for a, b in ((-5, 15), (0, 15.5), (5, 15), (-2.6, 11), (2.6, 11), (-5.6, 8), (6, 8.5), (0, 6.5)): c.ell(x + a * k, y + b * k, 2.3 * k, 2.3 * k, rgb('2b1612'), 0.4)
    c.poly(p((-14, -15), (14, -15), (12.5, -10.5), (-12.5, -10.5)), WHITE); eyes(c, x, y - 1 * k, 4 * k, 2.4 * k, (0, -0.3))
def tooth(c, x, y, k):
    c.poly([(x + a * k, y + b * k) for a, b in ((-12, -13), (-6, -16), (0, -13), (6, -16), (12, -13), (13, -3), (9, 6), (8, 16), (4, 16), (1, 5), (-1, 5), (-4, 16), (-8, 16), (-9, 6), (-13, -3))], WHITE)
    c.poly([(x + a * k, y + b * k) for a, b in ((2, -14), (6, -16), (12, -13), (13, -3), (10, 2), (4, -2))], GO, 0.9); c.star(x + 8 * k, y - 8 * k, 3.4 * k, 1 * k, 4, WHITE, 0); eyes(c, x - 2 * k, y - 3 * k, 3.6 * k, 2.2 * k, (0.4, 0))
def bread(c, x, y, k):
    c.poly([(x + a * k, y + b * k) for a, b in ((-20, 12), (-22, 0), (-17, -10), (-6, -15), (8, -15), (18, -9), (22, 1), (20, 12), (0, 15))], rgb('d98f3e'))
    for a in (-9, 0, 9): c.line([(x + (a - 4) * k, y - 11 * k), (x + (a + 3) * k, y - 5 * k)], rgb('fbe3b0'), 2.6 * k)
    eyes(c, x, y + 1 * k, 5.5 * k, 3 * k, (0, 0.4)); c.arc(x, y + 13 * k, 5 * k, 205, 335, INK, 1.4 * k, 4.5 * k); c.ell(x + 10.5 * k, y + 7 * k, 1.8 * k, 2.8 * k, rgb('8fd6ff'), 0.7)
def martini(c, x, y, k):
    c.line([(x, y), (x, y + 17 * k)], INK, 3 * k); c.line([(x - 8 * k, y + 18 * k), (x + 8 * k, y + 18 * k)], INK, 3 * k); c.poly([(x - 16 * k, y - 14 * k), (x + 16 * k, y - 14 * k), (x, y + 3 * k)], rgb('b9ecff')); c.poly([(x - 11 * k, y - 9 * k), (x + 11 * k, y - 9 * k), (x, y + 2 * k)], rgb('8ce36a'), 0)
    c.ell(x + 5 * k, y - 14 * k, 5.4 * k, 5.4 * k, GO, 1); c.text(x + 5 * k, y - 14 * k, '$', 'arch', 6 * k, INK)
def dumpling(c, x, y, k, col=WHITE):
    c.poly([(x + a * k, y + b * k) for a, b in ((-19, 10), (-18, 0), (-11, -8), (-7, -13), (-3, -9), (0, -15), (3, -9), (7, -13), (11, -8), (18, 0), (19, 10), (10, 14), (-10, 14))], col); eyes(c, x, y + 1 * k, 5.5 * k, 2.8 * k, (0, 0.2), rgb('e8d8c0')); c.ell(x, y + 8 * k, 1.8 * k, 1.4 * k, INK, 0)
    for s in (-1, 1): c.ell(x + s * 11 * k, y + 6 * k, 2.4 * k, 1.5 * k, rgb('f8b0a0'), 0)
def cookie(c, x, y, k):
    c.poly([(x + 6 * k, y + 2 * k), (x + 24 * k, y - 2 * k), (x + 25 * k, y + 4 * k), (x + 7 * k, y + 8 * k)], WHITE, 1); c.line([(x + 11 * k, y + 4.2 * k), (x + 21 * k, y + 2 * k)], RED, 1.2 * k)
    c.poly([(x + a * k, y + b * k) for a, b in ((-18, 9), (-15, -4), (-6, -12), (6, -12), (15, -4), (18, 9), (10, 11), (3, 1), (-3, 1), (-10, 11))], rgb('e9a950')); c.line([(x - 8 * k, y - 6 * k), (x - 2 * k, y - 9 * k)], rgb('ffd98c'), 1.8 * k)
def noodles(c, x, y, k):
    for w, col in ((2.8, INK), (1.6, rgb('ffe08a'))):
        for i in range(5): c.line([(x + (-8 + i * 3.6) * k, y - 1 * k), (x + (-7 + i * 3.6) * k, y - 9 * k), (x + (-3 + i * 2.2) * k, y - 19 * k)], col, w * k)
    c.line([(x - 14 * k, y - 21 * k), (x + 18 * k, y - 17 * k)], INK, 2.2 * k); c.line([(x - 14 * k, y - 17 * k), (x + 18 * k, y - 16 * k)], INK, 2.2 * k)
    c.d.pieslice(((x - 18 * k) * S, (y - 18 * k) * S, (x + 18 * k) * S, (y + 18 * k) * S), 0, 180, fill=INK); c.d.pieslice(((x - 16.4 * k) * S, (y - 14.6 * k) * S, (x + 16.4 * k) * S, (y + 16.4 * k) * S), 0, 180, fill=RED); c.rr(x - 19 * k, y - 2 * k, x + 19 * k, y + 2.4 * k, 2 * k, WHITE, 1)
def dog(c, x, y, k, col=rgb('c98b4e')):
    for s in (-1, 1): c.poly([(x + s * 9 * k, y - 9 * k), (x + s * 17 * k, y - 4 * k), (x + s * 14 * k, y + 8 * k), (x + s * 8 * k, y + 1 * k)], mix(col, INK, 0.35))
    c.ell(x, y, 12 * k, 12.5 * k, col); c.ell(x, y + 5.5 * k, 7 * k, 5.5 * k, CREAM, 1); eyes(c, x, y - 3 * k, 4.6 * k, 2.8 * k, (0.1, 0)); c.ell(x, y + 3 * k, 2.8 * k, 2 * k, INK, 0); c.poly([(x - 2 * k, y + 8 * k), (x + 2 * k, y + 8 * k), (x + 1.6 * k, y + 13 * k), (x - 1.6 * k, y + 13 * k)], rgb('f58b8b'), 0.8)
def phone(c, x, y, k):
    c.rr(x - 9 * k, y - 17 * k, x + 9 * k, y + 17 * k, 3 * k, rgb('2e2a3c')); c.rect(x - 7 * k, y - 13 * k, x + 7 * k, y + 12 * k, rgb('63d0ff'))
    for q in (((-7, -6), (-1, -2), (1, 4), (7, 6)), ((-1, -2), (3, -7), (4, -13)), ((1, 4), (-4, 8), (-5, 12)), ((3, -7), (7, -6))): c.line([(x + a * k, y + b * k) for a, b in q], WHITE, 1.1 * k)
def cuffs(c, x, y, k):
    for s in (-1, 1): c.arc(x + s * 11 * k, y + 4 * k, 8 * k, 0, 360, INK, 5 * k); c.arc(x + s * 11 * k, y + 4 * k, 8 * k, 0, 360, rgb('cfd6e2'), 2.8 * k)
    c.line([(x - 3 * k, y + 2 * k), (x + 3 * k, y + 2 * k)], INK, 3.4 * k); c.line([(x - 2.4 * k, y + 2 * k), (x + 2.4 * k, y + 2 * k)], GO, 1.8 * k); c.ell(x, y - 15 * k, 12 * k, 3.4 * k, GO, 1.1); c.ell(x, y - 15 * k, 8.4 * k, 1.5 * k, c.bg, 0.8)
def steak(c, x, y, k):
    c.blob(x, y, 15 * k, 3, 0.16, rgb('fbe6da'), 1.3, 0.4, 0.86); c.blob(x, y, 11.5 * k, 3, 0.16, rgb('d9434a'), 0, 0.4, 0.86); c.ell(x - 3 * k, y + 1 * k, 3.6 * k, 3 * k, WHITE, 0.9); c.arc(x + 4 * k, y - 1 * k, 5 * k, -70, 60, rgb('f7a09a'), 1.3 * k)
def bald(c, x, y, k):
    c.ell(x, y, 12 * k, 14 * k, rgb('f0b98c'))
    for s in (-1, 1): c.ell(x + s * 12 * k, y + 1 * k, 2.6 * k, 4 * k, rgb('f0b98c'), 1); c.poly([(x + s * 12 * k, y - 5 * k), (x + s * 9 * k, y - 2 * k), (x + s * 10 * k, y + 5 * k), (x + s * 13 * k, y + 2 * k)], rgb('5b3a28'), 0.8)
    c.star(x + 4 * k, y - 9 * k, 4.6 * k, 1.2 * k, 4, WHITE, 0); c.line([(x - 7 * k, y - 1 * k), (x - 2 * k, y - 1 * k)], INK, 1.6 * k); c.line([(x + 2 * k, y - 1 * k), (x + 7 * k, y - 1 * k)], INK, 1.6 * k); c.poly([(x - 8 * k, y + 6 * k), (x, y + 3.6 * k), (x + 8 * k, y + 6 * k), (x + 4 * k, y + 8 * k), (x - 4 * k, y + 8 * k)], rgb('5b3a28'), 0.8)
def washer(c, x, y, k):
    c.rr(x - 15 * k, y - 18 * k, x + 15 * k, y + 18 * k, 2.4 * k, WHITE); c.line([(x - 14 * k, y - 10 * k), (x + 14 * k, y - 10 * k)], INK, 1); c.ell(x + 9 * k, y - 14 * k, 2 * k, 2 * k, RED, 0.7); c.ell(x, y + 4 * k, 11 * k, 11 * k, rgb('8fd6ff')); c.ell(x, y + 4 * k, 8.4 * k, 8.4 * k, rgb('4a9bd8'), 0.8)
    c.poly([(x - 7 * k, y + 2 * k), (x + 6 * k, y - 2 * k), (x + 7.5 * k, y + 5 * k), (x - 5.4 * k, y + 9 * k)], rgb('7ecb74'), 0.9); c.text(x + 0.4 * k, y + 3.6 * k, '$', 'arch', 5.4 * k, INK)
def hanger(c, x, y, k, col=WHITE):
    c.arc(x, y - 13 * k, 4 * k, -200, 60, INK, 3 * k); c.arc(x, y - 13 * k, 4 * k, -200, 60, col, 1.3 * k); c.line([(x, y - 9 * k), (x, y - 5 * k)], INK, 3 * k); c.line([(x, y - 9 * k), (x, y - 5 * k)], col, 1.3 * k)
    c.poly([(x, y - 6 * k), (x + 19 * k, y + 6 * k), (x + 18 * k, y + 10 * k), (x - 18 * k, y + 10 * k), (x - 19 * k, y + 6 * k)], col); c.poly([(x, y - 1.4 * k), (x + 11 * k, y + 6 * k), (x - 11 * k, y + 6 * k)], c.bg, 0.9)
def lips(c, x, y, k, col=rgb('e8214f')):
    c.poly([(x + a * k, y + b * k) for a, b in ((-16, 0), (-9, -6), (-4, -8), (0, -5.5), (4, -8), (9, -6), (16, 0), (9, 7), (0, 9.4), (-9, 7))], col); c.poly([(x + a * k, y + b * k) for a, b in ((-11, 0), (-4, -2.2), (0, -1), (4, -2.2), (11, 0), (4, 2.6), (-4, 2.6))], INK, 0); c.line([(x - 7 * k, y - 4 * k), (x - 4 * k, y - 5.4 * k)], WHITE, 1.4 * k)
def pants(c, x, y, k):   # boxers round the ankles
    p = lambda *q: [(x + a * k, y + b * k) for a, b in q]
    for s in (-1, 1): c.poly(p((s * 3, -26), (s * 9, -26), (s * 9.5, 8), (s * 3.5, 8)), rgb('eab48a')); c.line(p((s * 5, -16), (s * 8, -15)), rgb('8a5a3a'), 0.9 * k); c.line(p((s * 5, -9), (s * 8, -8)), rgb('8a5a3a'), 0.9 * k)
    c.poly(p((-15, 2), (15, 2), (17, 15), (3, 15), (0, 9), (-3, 15), (-17, 15)), WHITE)
    for a, b in ((-10, 7), (-5, 11.5), (5, 11), (10, 7)): c.ell(x + (a - 1.1) * k, y + b * k, 1.4 * k, 1.4 * k, RED, 0); c.ell(x + (a + 1.1) * k, y + b * k, 1.4 * k, 1.4 * k, RED, 0); c.poly(p((a - 2.4, b + 0.5), (a + 2.4, b + 0.5), (a, b + 3.4)), RED, 0)
    for s in (-1, 1): c.poly(p((s * 2, 15), (s * 15, 15), (s * 18, 20), (s * 2, 20)), rgb('33303f'))
def bridge(c, x0, x1, y, h, col=OR, w=2.4):   # the big orange bridge, side on
    a, b = x0 + (x1 - x0) * 0.24, x0 + (x1 - x0) * 0.76
    for t in (a, b): c.rr(t - w * 1.1, y - h, t + w * 1.1, y + h * 0.42, 0.6, col, 1.1); [c.line([(t - w, y - h * q), (t + w, y - h * q)], INK, 0.9) for q in (0.3, 0.55, 0.8)]
    def cab(u0, u1, v0, v1, sag): return [(u0 + (u1 - u0) * i / 20, v0 + (v1 - v0) * i / 20 + sag * 4 * (i / 20) * (1 - i / 20)) for i in range(21)]
    for q in (cab(x0, a, y - 2, y - h, h * 0.16), cab(a, b, y - h, y - h, h * 0.86), cab(b, x1, y - h, y - 2, h * 0.16)):
        c.line(q, INK, w * 0.9); c.line(q, col, w * 0.45)
        for i in range(2, 20, 2): c.line([q[i], (q[i][0], y)], col, 0.6)
    c.rect(x0, y - w * 0.8, x1, y + w * 0.8, INK); c.rect(x0, y - w * 0.4, x1, y + w * 0.4, col)
def graph(c, pts, col, w=3): c.line(pts, INK, w + 1.8); c.line(pts, col, w)
def arrow(c, x, y, a, k, col):
    ca, sa = math.cos(a), math.sin(a); c.poly([(x + (px * ca - py * sa) * k, y + (px * sa + py * ca) * k) for px, py in ((6, 0), (-3, -5), (-3, 5))], col, 1)
# ------------------------------------------------------------- shop signs 256 x 64
@strip('GASP', rgb('0f6b4f'))
def _(c):
    c.grad(rgb('17936a'), rgb('0a5240')); c.poly([(0, 44), (256, 30), (256, 64), (0, 64)], GO, 1); c.poly([(0, 50), (256, 36), (256, 64), (0, 64)], OR, 1)
    c.ell(37, 31, 25, 25, WHITE, 2); c.ell(37, 31, 21.5, 21.5, OR, 0); nozzle(c, 38, 30, 0.98)
    c.text(152, 26, 'GASP', 'interi', 31, WHITE, 3.2, sh=(2.5, 2.5), sx=1.12, maxw=168); c.text(162, 55, 'BREATHE IT IN.', 'popi', 7.4, INK, maxw=150)
@strip('PUMP & DUMP', rgb('17132b'))
def _(c):
    c.grad(rgb('2a2250'), rgb('120d22'))
    for i, (h0, h1, up) in enumerate(((44, 36, 1), (38, 27, 1), (30, 16, 1), (20, 9, 1), (12, 40, 0), (38, 54, 0))):
        x = 9 + i * 9.6; c.line([(x, h0 - 6 if up == 0 else h1 - 5), (x, max(h0, h1) + 4)], WHITE, 1); c.rr(x - 3.4, min(h0, h1), x + 3.4, max(h0, h1), 0.5, GRN if up else RED, 1)
    c.text(162, 24, 'PUMP & DUMP', 'arch', 21.5, GOLD2, 2.4, sh=(2, 2), maxw=176, bulge=0.18); c.rect(74, 42, 250, 43.4, GO); c.text(162, 52, 'FILL UP. CASH OUT.', 'pop', 7.6, WHITE, maxw=170)
@strip('25/8', rgb('e8412c'))
def _(c):
    c.grad(rgb('f7603a'), rgb('d02f24')); c.rect(0, 47, 256, 64, NAV); c.rect(0, 45, 256, 47.6, WHITE)
    c.ell(34, 26, 21, 21, WHITE, 2); c.ell(34, 26, 18, 18, NAV, 0)
    for i in range(13): a = math.radians(-90 + i * 360 / 13); c.line([(34 + math.cos(a) * 14, 26 + math.sin(a) * 14), (34 + math.cos(a) * 16.6, 26 + math.sin(a) * 16.6)], WHITE, 1.2)
    c.line([(34, 26), (34, 14)], GO, 2.4); c.line([(34, 26), (42, 31)], GO, 2.4); c.ell(34, 26, 2.4, 2.4, WHITE, 0)
    c.text(122, 25, '25/8', 'interi', 30, WHITE, 3, NAV, sh=(2.5, 2.5), shc=NAV, sx=1.1); c.star(212, 25, 27, 21, 14, GO, 1.6); c.text(212, 20, 'BEER', 'arch', 8.4, NAV); c.text(212, 31, 'SOCKS', 'arch', 8, RED, maxw=36); c.text(128, 55.6, 'OPEN AN EXTRA DAY.', 'pop', 8, WHITE, maxw=230, track=1)
@strip('HOCK & AWE', rgb('d9a520'))
def _(c):
    c.grad(rgb('ffd34a'), rgb('d8931c')); c.star(36, 32, 36, 26, 16, RED, 1.8)
    c.line([(16, 15), (56, 15)], INK, 3)
    for x, y in ((25, 27), (47, 27), (36, 42)): c.line([(x, 15), (x, y - 6)], INK, 1.6); c.ell(x, y, 9, 9, rgb('ffe08a'), 1.8); c.ell(x - 2.6, y - 3, 2.6, 2, WHITE, 0)
    c.text(165, 24, 'HOCK & AWE', 'arch', 21, INK, 0, maxw=166, bulge=0.2); c.rr(78, 43, 250, 58, 2, INK, 0); c.text(164, 50.6, "CASH FOR GRANDMA'S STUFF", 'cond', 7.4, rgb('ffd34a'), maxw=164)
@strip('CARAT & STICK', rgb('3a1250'))
def _(c):
    c.grad(rgb('5c2280'), rgb('2a0c3c'))
    c.poly([(16, 22), (24, 12), (46, 12), (54, 22), (35, 48)], rgb('bdf3ff'), 1.8); c.line([(16, 22), (54, 22)], INK, 1.2); c.line([(26, 22), (35, 47), (44, 22), (40, 12), (35, 22), (30, 12), (26, 22)], INK, 1); c.star(55, 12, 9, 2, 4, WHITE, 0); c.star(14, 40, 6, 1.4, 4, WHITE, 0)
    c.text(160, 26, 'Carat & Stick', 'sboldi', 23, GOLD2, 1.8, sh=(1.5, 2), maxw=180); c.text(160, 51, "SHE'LL KNOW IT'S FAKE.", 'advent', 7, rgb('f3d7ff'), track=1.2, maxw=176); return dict(frame=rgb('d8a63c'))
@strip('FIRST FAULT', rgb('24407a'))
def _(c):
    c.grad(rgb('34589c'), rgb('1b3164')); c.poly([(10, 24), (34, 8), (58, 24)], CREAM); c.rect(12, 24, 56, 27, INK); c.rect(12, 48, 56, 52, CREAM); c.line([(10, 52.5), (58, 52.5)], INK, 1.2)
    for x in (18, 29, 40, 51): c.rr(x - 3, 27, x + 3, 48, 0.4, CREAM, 1)
    z = [(38, 4), (30, 15), (37, 23), (28, 33), (37, 42), (30, 56)]; c.line(z, INK, 4.2); c.line(z, OR, 2)
    c.text(162, 24, 'FIRST FAULT', 'schola', 21, CREAM, 1.8, sh=(1.6, 1.6), maxw=178); c.line([(78, 40), (120, 40), (126, 37), (134, 43), (142, 36), (148, 40), (246, 40)], OR, 1.6); c.text(162, 51, 'BANK & TRUST ISSUES. TOO SHAKY TO FAIL.', 'cond', 7.2, CREAM, maxw=176); return dict(wear=0.7)
@strip('BEAN COUNTERS', rgb('3b2418'))
def _(c):
    c.grad(rgb('553421'), rgb('2c1910')); c.ell(33, 32, 25, 25, CREAM, 2); bean(c, 33, 33, 15, rgb('8a4d27'), -0.7); c.rr(22, 19, 34, 27, 0.6, WHITE, 0.9); c.text(28, 23, '$14', 'arch', 5, RED)
    c.text(160, 25, 'BEAN COUNTERS', 'anton', 27, CREAM, 0, sh=(1.6, 1.6), shc=rgb('140a06'), maxw=180, sx=1.25); c.text(160, 52, '$14 drip. Tip screen starts at 40%.', 'med', 7.6, rgb('e6b273'), maxw=184)
@strip('HOLY FRIJOLE', rgb('1c9a8c'))
def _(c):
    c.rays(34, 34, rgb('28b5a4'), 18); burrito(c, 34, 36, 1.0); c.text(158, 26, 'HOLY FRIJOLE', 'comic', 25, GO, 2.8, sh=(2.2, 2.4), maxw=186, arc=3); c.text(160, 53, 'SIZE OF A TODDLER.', 'pop', 7.8, WHITE, 1.2, maxw=170)
    for i in range(16): c.poly([(i * 16, 0), (i * 16 + 16, 0), (i * 16 + 8, 7)], (RED, GO, PNK, rgb('6fbf4a'))[i % 4], 0.8)
@strip('SOUR LOSER', rgb('f3e2bd'))
def _(c):
    c.grad(rgb('fbf0d2'), rgb('ecd3a0')); bread(c, 34, 32, 1.12); c.text(160, 24, 'SOUR LOSER', 'bonum', 23, rgb('b3261e'), 0, sh=(1.3, 1.3), shc=rgb('5a1a12'), maxw=176); c.rect(76, 43, 246, 44.2, rgb('b3261e')); c.text(160, 53, "SOURDOUGH. SINCE SHE LEFT.", 'sbold', 7.4, rgb('5a2a18'), maxw=172); return dict(frame=rgb('b3261e'))
@strip('DIM & DIMMER', rgb('b3161f'))
def _(c):
    c.grad(rgb('d2252b'), rgb('8f0f1a')); c.rr(5, 6, 66, 58, 4, rgb('f2b52c'), 1.8); dumpling(c, 35, 34, 1.1); c.text(162, 25, 'DIM & DIMMER', 'arch', 20, GOLD2, 2.4, sh=(2, 2), maxw=178); c.text(162, 51, "DIM SUM. WE CAN'T SEE EITHER.", 'cond', 7.4, WHITE, maxw=176); return dict(frame=rgb('f2b52c'))
@strip('MISFORTUNE', rgb('f6c733'))
def _(c):
    c.rays(34, 32, rgb('ffd95c'), 14); cookie(c, 32, 33, 1.12); c.text(164, 23, 'MISFORTUNE', 'arch', 20, RED, 2.2, sh=(1.8, 1.8), maxw=172); c.text(164, 42, 'COOKIE CO.', 'arch', 8, INK, track=1.5); c.text(164, 54, '"You will be audited."', 'popi', 7, rgb('8f0f1a'), maxw=170)
@strip('WET NOODLE', rgb('12395c'))
def _(c):
    c.grad(rgb('1c5585'), rgb('0d2a46')); noodles(c, 36, 38, 1.05); c.text(162, 25, 'WET NOODLE', 'fira', 24, WHITE, 2.4, rgb('d8302a'), sh=(2, 2), maxw=176, shear=0.12); c.text(162, 52, 'IT HAPPENS TO EVERYONE.', 'pop', 7.4, rgb('ffe08a'), maxw=170)
@strip('HAPPY ENDINGS', rgb('6b1f3a'))
def _(c):
    c.grad(rgb('8c2c4e'), rgb('521529')); c.poly([(9, 18), (34, 24), (59, 18), (59, 48), (34, 54), (9, 48)], rgb('2d5f8a')); c.poly([(12, 15), (34, 21), (34, 50), (12, 45)], CREAM); c.poly([(56, 15), (34, 21), (34, 50), (56, 45)], WHITE)
    c.ell(22, 28, 2.4, 3, INK, 0); c.line([(42, 28), (49, 26)], INK, 1.8); c.arc(34, 34, 9, 25, 155, INK, 1.7, 7)
    c.text(160, 21, 'Happy Endings', 'chorus', 25, rgb('ffd6e4'), 1.6, sh=(1.4, 1.6), maxw=178); c.text(160, 53, "IT'S A BOOKSTORE. STOP ASKING.", 'cond', 7.2, CREAM, maxw=178); return dict(frame=rgb('d8a63c'))
@strip('GOT CRABS?', rgb('1d7fb8'))
def _(c):
    c.grad(rgb('49b6e6'), rgb('145f96'))
    for j in range(2): c.line([(x, 54 + j * 6 + 2 * math.sin(x / 7 + j)) for x in range(0, 257, 3)], rgb('8fdcf6'), 1.5)
    crab(c, 36, 37, 1.12); c.text(160, 24, 'GOT CRABS?', 'comic', 26, WHITE, 3, RED, sh=(2.4, 2.4), maxw=178, rot=1.5); c.rr(82, 43, 240, 57, 6, GO, 1.4); c.text(161, 50, 'SEAFOOD SHACK. JUST SEAFOOD.', 'cond', 7, INK, maxw=148)
@strip('DISRUPTLY', rgb('5b2be0'))
def _(c):
    c.grad(rgb('7b46ff'), rgb('3e18b8')); c.dots(rgb('ff5fa8'), 6, 2.6, 'r', 150); c.blob(33, 32, 19, 5, 0.18, rgb('38e1c6'), 1.6, 0.6); c.blob(33, 32, 9, 3, 0.3, WHITE, 1.2, 1.2); c.text(152, 25, 'disruptly', 'pop', 27, WHITE, 0, maxw=176); c.ell(244, 33, 3.4, 3.4, rgb('38e1c6'), 0); c.text(66, 52, "we don't know either", 'med', 8, rgb('e6dcff'), anchor='l', maxw=170); return dict(wear=0.5)
@strip('SYNERGR', rgb('f4f4f6'))
def _(c):
    c.poly([(0, 64), (0, 50), (256, 58), (256, 64)], rgb('1d5cff'), 0)
    for i, col in enumerate((rgb('1d5cff'), rgb('ff5a36'), rgb('ffbe1a'))): a = math.radians(-90 + i * 120); c.ell(33 + math.cos(a) * 9, 31 + math.sin(a) * 9, 12, 12, col, 1.4)
    c.ell(33, 31, 5, 5, WHITE, 1); c.text(156, 25, 'SYNERGR', 'inter', 24, rgb('151a30'), 0, maxw=172, sx=1.1); c.text(156, 47, 'meetings about meetings.', 'med', 7.8, rgb('4a5170'), maxw=172); return dict(wear=0.7)
@strip('SCRAM', rgb('c7ff3d'))
def _(c):
    c.stripes(rgb('b2ec22'), 14, 7); scooter(c, 36, 31, 1.12, OR); c.text(158, 25, 'SCRAM', 'interi', 30, INK, 0, sx=1.15, maxw=170)
    for i in range(4): c.line([(66 + i * 2, 14 + i * 7), (84 - i * 2, 14 + i * 7)], INK, 1.8)
    c.rect(72, 45, 256, 64, INK); c.text(162, 54, 'LEAVE IT ANYWHERE.', 'pop', 7.8, rgb('c7ff3d'), maxw=170)
@strip('CLOSET & CO', rgb('d9c9a8'))
def _(c):
    c.grad(rgb('efe3c8'), rgb('cbb688')); c.bg = rgb('ddd0b0'); hanger(c, 36, 33, 1.12, rgb('20242e')); c.text(160, 24, 'CLOSET & CO', 'advent', 20, rgb('20242e'), 0, maxw=174, track=0.6); c.rr(80, 42, 240, 57, 2, rgb('b3261e'), 1.2); c.text(160, 49.6, 'STUDIO CLOSETS FROM $4,900', 'cond', 7.2, WHITE, maxw=150)
@strip('HIGH STREET', rgb('17522f'))
def _(c):
    c.grad(rgb('237a45'), rgb('0f3a20')); c.ell(34, 32, 24, 24, rgb('f4e7c2'), 1.8); leaf(c, 34, 39, 1.0); c.text(162, 25, 'HIGH STREET', 'bonum', 21, rgb('d9ff8a'), 2, sh=(1.8, 1.8), maxw=176); c.text(162, 51, 'WHAT WERE WE SAYING?', 'pop', 7.4, WHITE, maxw=172)
@strip('NAMASTAY RICH', rgb('f3d6de'))
def _(c):
    c.grad(rgb('fdeef0'), rgb('ecbccb')); lotus(c, 34, 44, 1.15); c.ell(34, 42, 7.5, 7.5, GO, 1.2); c.text(34, 42, '$', 'arch', 8, INK); c.text(158, 22, 'Namastay Rich', 'chorus', 26, rgb('7a2a52'), 0, maxw=176); c.text(158, 53, 'INHALE. EXHALE. INVOICE.', 'advent', 7, rgb('a04a72'), maxw=176, track=0.8); return dict(wear=0.6)
@strip('FOGGEDABOUTIT', rgb('53687f'))
def _(c):
    c.grad(rgb('8399ad'), rgb('42566c')); bridge(c, 2, 66, 44, 32, OR, 2); c.cloud(20, 46, 40, 20, WHITE, 1); c.cloud(50, 50, 40, 18, rgb('e4ebf2'), 1)
    c.text(160, 24, 'FOGGEDABOUTIT', 'fira', 22, WHITE, 2.4, sh=(1.8, 1.8), maxw=172); c.cloud(238, 58, 46, 20, rgb('e4ebf2'), 0); c.text(158, 51, 'FOG INSURANCE. SINCE THIS MORNING.', 'cond', 7, rgb('ffe08a'), maxw=172)
@strip('KALE ME NOW', rgb('a9d64b'))
def _(c):
    c.grad(rgb('c4ec62'), rgb('8cc02f')); c.d.pieslice((12 * S, 14 * S, 58 * S, 58 * S), 0, 180, fill=INK); c.d.pieslice((13.6 * S, 16 * S, 56.4 * S, 56.4 * S), 0, 180, fill=WHITE)
    for a, b, r, col in ((20, 32, 8, GRN), (31, 27, 10, rgb('3fae4a')), (44, 28, 9, GRN), (52, 33, 6, rgb('3fae4a'))): c.blob(a, b, r, 7, 0.14, col, 1.2)
    c.rr(11, 33, 59, 38, 2, WHITE, 1.2); c.arc(35, 50, 6, 200, 340, INK, 1.4, 4); eyes(c, 35, 26, 5, 2.6, (0, 0.5)); c.text(162, 25, 'KALE ME NOW', 'comic', 23, rgb('1d4a1e'), 0, maxw=178); c.text(162, 51, '$22 SALADS. STILL HUNGRY.', 'pop', 7.4, rgb('2b5a1a'), maxw=172)
@strip('SECOND HAND', rgb('e0713a'))
def _(c):
    c.grad(rgb('f29352'), rgb('c4562a'))
    for i, col in enumerate((rgb('7a2f1a'), rgb('d9a441'), rgb('2e7f7a'))): c.arc(34, 66, 46 - i * 8, 180, 360, col, 7)
    c.rr(26, 36, 60, 42, 1, WHITE, 1.2); c.rr(54, 36, 62, 42, 1, OR, 1.2); smoke(c, 58, 28, 0.62); c.text(160, 24, 'Second Hand Smoke', 'bonum', 19, CREAM, 2, sh=(1.6, 1.6), maxw=178); c.text(162, 51, 'VINTAGE & VAPES. SMELLS LIKE BOTH.', 'cond', 7, INK, maxw=178)
@strip('BALD SPOT', rgb('e9e6da'))
def _(c):
    c.stripes(RED, 36, 12, 0.8, 0, 7); c.stripes(BLU, 36, 12, 0.8, 0, 7, 18); c.stripes(RED, 36, 12, 0.8, 57, 64); c.rect(0, 7, 256, 8, INK); c.rect(0, 56, 256, 57, INK); bald(c, 34, 32, 1.25); c.text(158, 27, 'THE BALD SPOT', 'anton', 23, NAV, 0, maxw=174, sx=1.25); c.text(158, 49, "BARBERS. IT'LL GROW BACK.", 'cond', 7, RED, maxw=172)
@strip('DIRTY MONEY', rgb('38b6d8'))
def _(c):
    c.grad(rgb('6fd8f0'), rgb('2394ba'))
    for x, y, r in ((62, 12, 4), (70, 24, 3), (8, 12, 3), (244, 12, 5), (234, 24, 3), (248, 40, 3)): c.ell(x, y, r, r, rgb('d8f6ff'), 0.9)
    washer(c, 34, 33, 1.2); c.text(158, 20, 'DIRTY MONEY', 'arch', 18, WHITE, 2.6, NAV, sh=(2, 2), shc=NAV, maxw=166); c.text(158, 41, 'LAUNDROMAT', 'arch', 8, NAV, track=4); c.text(158, 54, "WE DON'T ASK.", 'popi', 7.6, WHITE, 1.2, NAV)
@strip('WOOF OVER HEADS', rgb('4d86c6'))
def _(c):
    c.grad(rgb('78b0e6'), rgb('3a6cab')); c.poly([(4, 30), (35, 4), (66, 30)], RED, 1.8); c.rect(10, 30, 60, 60, CREAM); dog(c, 35, 38, 1.15); c.text(160, 24, 'WOOF OVER HEADS', 'comic', 20, WHITE, 2.4, sh=(1.8, 1.8), maxw=180); c.text(162, 50, 'DOG HOTEL. $600 A NIGHT. NO KIDS.', 'cond', 7.2, rgb('ffe9a8'), maxw=178)
@strip('LIQUID ASSET', rgb('102b24'))
def _(c):
    c.grad(rgb('1c4a3d'), rgb('0a1d18')); martini(c, 35, 31, 1.2); c.text(162, 25, 'LIQUID ASSET', 'anton', 26, (rgb('d7ffe9'), rgb('4fe0a0')), 2, sh=(1.6, 1.6), maxw=174, sx=1.25); c.text(162, 52, 'HAPPY HOUR 9 TO 5', 'pop', 7.4, GO, track=1); return dict(frame=rgb('4fe0a0'))
@strip('BARE MARKET', rgb('2a0c22'))
def _(c):
    c.grad(rgb('5a1846'), rgb('220818')); c.dots(rgb('ff3f8e'), 6, 2.4, 'l', 0, 110); graph(c, [(6, 12), (18, 24), (27, 18), (42, 38), (50, 32), (62, 52)], rgb('ff3f8e'), 3); arrow(c, 62, 52, 0.95, 1.4, rgb('ff3f8e')); lips(c, 44, 17, 0.95)
    c.text(161, 25, 'BARE MARKET', 'interi', 23, (rgb('ffd6ea'), rgb('ff3f8e')), 2.4, sh=(2, 2), maxw=174); c.text(164, 51, 'GENTS CLUB. EVERYTHING MUST GO.', 'cond', 7, GO, maxw=176); return dict(frame=rgb('ff3f8e'))
@strip('BUZZ WORD', rgb('f03a84'))
def _(c):
    c.grad(rgb('ff69a6'), rgb('d31f68')); c.poly([(38, 5), (18, 36), (32, 36), (24, 60), (54, 26), (38, 26), (50, 5)], GO, 2)
    for s in (-1, 1): [c.arc(36, 32, 24 + i * 5, 150 if s < 0 else -30, 210 if s < 0 else 30, WHITE, 1.8) for i in range(2)]
    c.text(162, 24, 'THE BUZZ WORD', 'fira', 21, WHITE, 2.4, rgb('6a0c3a'), sh=(2, 2), shc=rgb('6a0c3a'), maxw=172); c.text(162, 51, 'BATTERIES SOLD SEPARATELY.', 'cond', 7.4, rgb('ffe9a8'), 1, rgb('6a0c3a'), maxw=172)
@strip('PLAQUE MARKET', rgb('1b8f86'))
def _(c):
    c.grad(rgb('3fc4b8'), rgb('12716a')); tooth(c, 34, 32, 1.4); c.text(160, 25, 'PLAQUE MARKET', 'arch', 20, WHITE, 2.4, sh=(1.8, 1.8), maxw=178); c.text(160, 51, 'CASH DENTIST. NO QUESTIONS.', 'pop', 7, rgb('ffe08a'), maxw=176)
@strip('CRACK HOUSE', rgb('20242e'))
def _(c):
    c.grad(rgb('39404f'), rgb('171a22')); phone(c, 34, 32, 1.45); c.text(160, 24, 'CRACK HOUSE', 'anton', 26, rgb('63d0ff'), 0, sh=(1.6, 1.6), shc=rgb('0b3a52'), maxw=174, sx=1.25)
    for q in (((100, 10), (108, 20), (104, 28), (114, 40)), ((206, 8), (200, 22), (210, 30), (204, 40))): c.line(q, rgb('20242e'), 1.6)
    c.text(160, 51, 'PHONE SCREENS FIXED WHILE U WAIT', 'cond', 7, WHITE, maxw=176)
@strip('BALLS DEEP BOBA', rgb('b58ae6'))
def _(c):
    c.grad(rgb('d3b4fa'), rgb('9565cf')); cup(c, 34, 36, 1.05)
    for x, y, r in ((70, 12, 4), (248, 44, 5), (240, 10, 3), (78, 54, 3)): c.ell(x, y, r, r, rgb('2b1612'), 0.6); c.ell(x - r * .3, y - r * .3, r * .3, r * .3, WHITE, 0)
    c.text(160, 25, 'BALLS DEEP BOBA', 'comic', 22, WHITE, 2.8, rgb('4a1f7a'), sh=(2, 2), shc=rgb('4a1f7a'), maxw=168); c.text(158, 51, 'SUCK HARDER.', 'pop', 8, rgb('4a1f7a'), track=0.6)
@strip('BAIL MARY', rgb('f2b321'))
def _(c):
    c.grad(rgb('ffcf4a'), rgb('e69a16')); c.rays(36, 30, rgb('ffe08a'), 16); c.bg = rgb('ffd866'); cuffs(c, 36, 34, 1.25); c.text(162, 24, 'BAIL MARY', 'arch', 24, NAV, 0, sh=(1.6, 1.6), shc=WHITE, maxw=172); c.text(162, 51, 'BAIL BONDS. START PRAYING.', 'pop', 7.4, RED, maxw=172)
@strip('TENDER LOINS', rgb('f7ece4'))
def _(c):
    for i in range(22): c.rect(i * 12, 0, i * 12 + 6, 8, RED)
    c.rect(0, 8, 256, 9.2, INK); steak(c, 34, 36, 1.35); c.text(160, 29, 'TENDER LOINS', 'arch', 20, rgb('b3161f'), 0, maxw=176, sh=(1.3, 1.3), shc=rgb('f3a79a')); c.text(160, 52, 'BUTCHER. MOSTLY.', 'sboldi', 8.4, INK, maxw=172)
@strip('TOURIST TRAP', rgb('f08a24'))
def _(c):
    c.grad(rgb('ffab3f'), rgb('dd6c17')); c.ell(34, 28, 21, 21, rgb('bfeaff'), 2); bridge(c, 17, 51, 34, 17, RED, 1.5); c.ell(26, 18, 4, 2.6, WHITE, 0); c.rr(14, 45, 54, 57, 2, rgb('4a2a1a'), 1.4); c.text(34, 51, '$45', 'arch', 6, GO)
    c.text(162, 24, 'TOURIST TRAP', 'fira', 23, WHITE, 2.6, rgb('5a1a12'), sh=(2, 2), shc=rgb('5a1a12'), maxw=174); c.text(162, 51, "IT'S 52 DEGREES. BUY THE HOODIE.", 'cond', 7.2, INK, maxw=178)
@strip('LUSTY LADLE', rgb('8a1626'))
def _(c):
    c.grad(rgb('b8223a'), rgb('5e0c1a')); c.line([(12, 8), (30, 38)], INK, 5); c.line([(12, 8), (30, 38)], rgb('cfd6e2'), 2.8); c.d.pieslice((20 * S, 20 * S, 62 * S, 62 * S), 0, 180, fill=INK); c.d.pieslice((22 * S, 22 * S, 60 * S, 60 * S), 0, 180, fill=rgb('cfd6e2')); c.rr(19, 37, 63, 43, 2.5, rgb('f0a040'), 1.2); lips(c, 42, 28, 0.7); c.arc(50, 14, 4, 80, 260, WHITE, 1.4); c.arc(58, 16, 4, 80, 260, WHITE, 1.4)
    c.text(158, 23, 'The Lusty Ladle', 'chorus', 25, GOLD2, 1.8, sh=(1.6, 1.8), maxw=178); c.text(160, 54, 'SOUP. JUST SOUP. HONEST.', 'cond', 7.4, WHITE, maxw=172); return dict(frame=GO)
# ------------------------------------------------------------- blade signs 64 x 192: stacked neon letters on dark boxes
def tubes(c, word, col, y0, y1, sub=None, subcol=WHITE, f='fira'):
    n = len(word); st = (y1 - y0) / n; h = min(st * 0.74, 30)
    for i, ch in enumerate(word):
        y = y0 + st * (i + 0.5); c.text(32, y, ch, f, h, mix(col, INK, 0.62), 2.6, mix(col, INK, 0.62), maxw=44, sx=1.25); c.text(32, y, ch, f, h, mix(col, WHITE, 0.55), 0.9, col, maxw=42, sx=1.25)
    if sub: c.text(32, 181, sub, 'cond', 7, subcol, maxw=54)
def bulbs(c, col, step=9, m=6):
    for x in range(m, 64 - m + 1, step):
        for y in (m, 192 - m): c.ell(x, y, 1.9, 1.9, col, 0.6)
    for y in range(m + step, 192 - m, step):
        for x in (m, 64 - m): c.ell(x, y, 1.9, 1.9, col, 0.6)
@blade('NOODLES', rgb('8f0f1a'))
def _(c): c.grad(rgb('b3161f'), rgb('5c0a12')); noodles(c, 32, 34, 1.15); tubes(c, 'NOODLE', rgb('ffc531'), 54, 172, 'TILL LATE'); return dict(frame=GO)
@blade('BAR', rgb('12203a'))
def _(c): c.grad(rgb('1c3260'), rgb('0b1426')); martini(c, 32, 34, 1.25); tubes(c, 'BAR', rgb('3fe0ff'), 62, 168, 'NO THERAPY', PNK); bulbs(c, GO)
@blade('HOTEL', rgb('3a1430'))
def _(c): c.grad(rgb('5a2048'), rgb('240a1e')); tubes(c, 'HOTEL', rgb('ff5a4a'), 10, 148); c.rr(8, 150, 56, 172, 2, INK, 1); c.text(32, 156.5, 'BY THE HOUR', 'cond', 5.6, GO, maxw=42); c.text(32, 165.5, '(SORRY)', 'cond', 5.6, WHITE, maxw=40); c.text(32, 181, 'VACANCY', 'cond', 7, rgb('6dff8a'), maxw=50); return dict(frame=rgb('ff5a4a'))
@blade('TACOS', rgb('0f5f58'))
def _(c):
    c.grad(rgb('178a7e'), rgb('093f3a'))
    c.d.pieslice((9 * S, 14 * S, 55 * S, 60 * S), 180, 360, fill=INK); [c.blob(16 + i * 8, 20 + abs(2 - i) * 2.6, 5.4, 5, 0.12, (GRN, RED, GRN, GO, GRN)[i], 1) for i in range(5)]; c.d.pieslice((11 * S, 19 * S, 53 * S, 61 * S), 180, 360, fill=rgb('f3bb4c')); c.line([(10, 39.5), (54, 39.5)], INK, 1.6); eyes(c, 32, 32, 5.5, 3, (0, 0)); tubes(c, 'TACO', rgb('ffe14a'), 50, 172, 'HOT. SORRY.'); return dict(frame=rgb('ffe14a'))
@blade('XXX', rgb('2a0c22'))
def _(c): c.grad(rgb('5a1846'), rgb('1a0614')); lips(c, 32, 24, 1.35); tubes(c, 'XXX', rgb('ff3f8e'), 42, 146); c.text(32, 156, 'LIVE NUDE', 'cond', 7, WHITE, maxw=48); c.text(32, 168, 'SEA LIONS', 'cond', 7, GO, maxw=48); bulbs(c, rgb('ffd6ea'))
@blade('PSYCHIC', rgb('2c1a5e'))
def _(c):
    c.grad(rgb('4a2f96'), rgb('180d38')); c.ell(32, 32, 17, 17, rgb('b9a4ff'), 2); c.ell(26, 25, 5, 4, WHITE, 0); eyes(c, 32, 34, 5.6, 3.4, (0.3, 0.2)); c.poly([(18, 48), (46, 48), (50, 56), (14, 56)], GO, 1.6); tubes(c, 'PSYCHIC', rgb('c48bff'), 60, 170, 'YOU KNEW THAT', GO, 'fira'); return dict(frame=GO)
@blade('LIQUOR', rgb('123d22'))
def _(c):
    c.grad(rgb('1f6a3a'), rgb('0a2413')); c.poly([(27, 10), (37, 10), (37, 22), (43, 30), (43, 52), (21, 52), (21, 30), (27, 22)], rgb('7a4322'), 1.8); c.rr(22, 32, 42, 46, 0.5, CREAM, 1); c.text(32, 39, 'XX', 'arch', 7, RED); tubes(c, 'LIQUOR', rgb('6dff8a'), 56, 172, 'FOR "GUESTS"', CREAM)
@blade('TATTOO', rgb('16161c'))
def _(c): c.grad(rgb('33333f'), rgb('0c0c10')); c.poly([(32, 50), (12, 30), (12, 18), (22, 11), (32, 20), (42, 11), (52, 18), (52, 30)], RED, 2); c.poly([(6, 25), (58, 25), (58, 37), (6, 37)], CREAM, 1.4); c.text(32, 31, 'HER NAME', 'cond', 6.4, INK, maxw=46); tubes(c, 'TATTOO', rgb('ff8a3a'), 54, 172, 'NO REFUNDS', CREAM); return dict(frame=rgb('ff8a3a'))
@blade('MASSAGE', rgb('0d3a4e'))
def _(c):
    c.grad(rgb('156384'), rgb('082430')); c.ell(24, 26, 11, 15, rgb('f0b98c'), 1.6); c.ell(41, 26, 11, 15, rgb('f0b98c'), 1.6); [c.ell(17 + i * 5 + (0 if i < 3 else 6), 11 + abs(i % 3 - 1) * 1.5, 2.8, 3.2, rgb('f0b98c'), 1) for i in range(6)]; tubes(c, 'MASSAGE', rgb('ffb0d0'), 46, 170, 'JUST BACKS', GO); return dict(frame=rgb('ffb0d0'))
@blade('DONUTS', rgb('7a2a52'))
def _(c):
    c.grad(rgb('ff9cc4'), rgb('d8588e')); c.ell(32, 32, 19, 19, rgb('c98b4e'), 2); c.blob(32, 31, 16.5, 9, 0.06, rgb('6b3420'), 1); c.ell(32, 32, 6, 6, c.bg, 1.6)
    for i in range(12): a = i * 0.55; c.line([(32 + math.cos(a) * 11.5, 31 + math.sin(a) * 11.5), (32 + math.cos(a) * 11.5 + 2 * math.cos(i * 2.1), 31 + math.sin(a) * 11.5 + 2 * math.sin(i * 2.1))], (GO, WHITE, rgb('63d0ff'))[i % 3], 1.5)
    for i, ch in enumerate('DONUT'): c.text(32, 66 + i * 22, ch, 'comic', 17, WHITE, 2.6, rgb('6b1f3a'), sh=(1.4, 1.4), shc=rgb('6b1f3a'))
    c.text(32, 180, "COPS' CHOICE", 'cond', 7, rgb('6b1f3a'), maxw=54)
@blade('LOANS', rgb('1d4a2a'))
def _(c): c.grad(rgb('2f7a44'), rgb('0c2414')); [c.rr(12 + i * 3, 12 + i * 7, 46 + i * 3, 30 + i * 7, 1, rgb('8fd67e'), 1.4) for i in range(3)]; c.ell(35, 35, 6.5, 6.5, GO, 1.2); c.text(35, 35, '$', 'arch', 7, INK); tubes(c, 'LOANS', rgb('ffe14a'), 52, 160); c.text(32, 168, '900% APR', 'cond', 7, WHITE, maxw=52); c.text(32, 180, "WE'RE NICE", 'cond', 7, GO, maxw=52); return dict(frame=GO)
# ------------------------------------------------------------- posters 112 x 128
@poster('ALCATRASH', rgb('f0842c'))
def _(c):
    c.grad(rgb('ffd36a'), rgb('ee6a3a'), 0, 78); c.ell(82, 40, 14, 14, rgb('fff0b8'), 0); c.rect(0, 74, 112, 128, rgb('1c4a78')); [c.line([(x, 82 + j * 8 + 1.6 * math.sin(x / 6 + j * 2)) for x in range(0, 113, 3)], rgb('4a8ac0'), 1.3) for j in range(2)]
    c.poly([(8, 78), (16, 62), (30, 58), (34, 50), (76, 50), (82, 60), (98, 66), (106, 78)], rgb('4a3a58'), 1.6); c.rr(38, 38, 72, 56, 0.5, rgb('c9b9a0'), 1.4); [c.rect(42 + i * 6, 43, 45 + i * 6, 49, INK) for i in range(5)]; c.rr(24, 34, 30, 58, 0.5, rgb('e8dcc4'), 1.2); c.ell(27, 32, 4, 4, GO, 1)
    c.text(56, 16, 'ALCATRASH', 'anton', 17, WHITE, 2.4, sh=(1.8, 1.8), maxw=102, sx=1.2); c.text(56, 105, 'EVERYONE LEAVES', 'arch', 8, GO, maxw=100); c.text(56, 117, 'EVENTUALLY.', 'arch', 8, GO, maxw=100)
@poster('MAYOR', rgb('f4ecd8'))
def _(c):
    c.rays(56, 60, rgb('ffd9c9'), 20); c.rect(0, 92, 112, 128, NAV); c.rect(0, 89, 112, 92, RED); c.poly([(22, 90), (30, 72), (82, 72), (90, 90)], rgb('2b3a66'), 1.6); c.poly([(48, 72), (64, 72), (56, 88)], WHITE, 1); c.poly([(53, 74), (59, 74), (60, 88), (52, 88)], RED, 0.8)
    c.ell(56, 52, 18, 22, rgb('f0b98c'), 1.8); c.poly([(37, 48), (38, 32), (52, 26), (70, 28), (76, 40), (74, 50), (70, 40), (50, 38), (41, 42)], rgb('8a5a2a'), 1.6); eyes(c, 56, 50, 7, 3.4, (0.4, 0)); c.poly([(45, 60), (67, 60), (63, 68), (49, 68)], WHITE, 1.4); c.line([(56, 60), (56, 68)], INK, 0.7); c.star(66, 62, 5, 1.2, 4, WHITE, 0)
    c.text(56, 13, 'CHAD BIGGS', 'arch', 11, RED, 0, maxw=100); c.text(56, 104, 'ALREADY', 'arch', 10, WHITE, maxw=96); c.text(56, 118, 'BOUGHT.', 'arch', 10, GO, maxw=96)
@poster('SCRATCH', rgb('2a63c8'))
def _(c):
    c.rays(56, 70, rgb('3a7ae8'), 18); c.text(56, 16, 'SCRATCH IT', 'comic', 14, GO, 2.6, sh=(1.8, 1.8), maxw=100); c.text(56, 34, "TILL IT BLEEDS", 'arch', 7.4, WHITE, 1.4, maxw=96)
    c.poly([(20, 52), (88, 44), (94, 98), (26, 106)], rgb('6fd08a'), 1.8); [c.poly([(30 + i * 19, 66 - i * 2.2), (44 + i * 19, 64.4 - i * 2.2), (46 + i * 19, 80 - i * 2.2), (32 + i * 19, 81.6 - i * 2.2)], rgb('cfd3dc'), 1.2) for i in range(3)]; c.text(39, 72, '$2', 'arch', 6, INK, rot=6); c.text(77, 68, '$2', 'arch', 6, INK, rot=6); c.text(60, 94, 'YOU LOSE', 'arch', 6, INK, rot=6)
    c.rect(0, 110, 112, 128, RED); c.text(56, 119, 'ONLY AT 25/8', 'arch', 8, WHITE, maxw=100)
@poster('MISSING', rgb('f6f1e2'))
def _(c):
    c.text(56, 14, 'MISSING', 'arch', 15, RED, 0, maxw=98); c.rr(18, 27, 94, 84, 0.5, rgb('b9d9ee'), 1.4); c.rect(20, 70, 92, 82, rgb('8a93a0')); c.poly([(28, 74), (30, 60), (40, 58), (46, 46), (72, 46), (80, 58), (88, 62), (88, 74)], rgb('c9ccd6'), 1.4); c.ell(40, 74, 6, 6, INK, 0); c.ell(76, 74, 6, 6, INK, 0); c.star(62, 53, 9, 4, 7, rgb('3a3a48'), 1)
    c.text(56, 95, 'MY CAR WINDOW', 'arch', 8, INK, maxw=100); c.text(56, 107, 'LAST SEEN: 4 MINUTES AGO', 'cond', 6, INK, maxw=100); c.text(56, 119, 'REWARD: PARKING SPOT', 'cond', 6, RED, maxw=100); return dict(wear=1.3)
@poster('BAND', rgb('ffd23a'))
def _(c):
    c.stripes(rgb('ff7a2a'), 22, 11, 1.0); c.star(56, 62, 46, 30, 12, rgb('16161c'), 0); c.text(56, 18, 'LIVE!', 'comic', 13, RED, 2.4, WHITE, sh=(1.6, 1.6)); c.text(56, 50, 'FOG', 'anton', 17, rgb('38e1c6'), 0, sx=1.3); c.text(56, 72, 'HORNY', 'anton', 17, rgb('ff5fa8'), 0, sx=1.3); c.text(56, 92, 'ALL NIGHT LONG', 'cond', 5.6, WHITE, maxw=48); c.rect(0, 108, 112, 128, INK); c.text(56, 118, 'NO COVER. NO REFUNDS.', 'cond', 6.4, GO, maxw=102)
@poster('YOGA', rgb('f7c8d6'))
def _(c):
    c.grad(rgb('fdeef0'), rgb('f2a9c0')); c.ell(56, 60, 34, 34, rgb('ffd36a'), 0); lotus(c, 56, 94, 1.9); c.poly([(44, 82), (48, 62), (64, 62), (68, 82)], rgb('7a3fa8'), 1.6); c.ell(56, 50, 8, 9, rgb('f0b98c'), 1.4); c.line([(48, 66), (34, 80), (40, 86)], INK, 5); c.line([(48, 66), (34, 80), (40, 86)], rgb('f0b98c'), 2.8); c.line([(64, 66), (78, 80), (72, 86)], INK, 5); c.line([(64, 66), (78, 80), (72, 86)], rgb('f0b98c'), 2.8); [c.line([(56 + a, 33), (56 + a, 42)], INK, 2.2) for a in (-7, -4, 4, 7)]; c.ell(56, 32, 11, 5.5, WHITE, 1.4); c.ell(68, 27, 5, 5.6, WHITE, 1.4); c.line([(66, 22), (63, 17)], INK, 1.8); c.line([(69, 22), (69, 17)], INK, 1.8); c.ell(69, 26, 1.1, 1.3, INK, 0); c.line([(70, 32), (70, 36)], rgb('8a8a90'), 1.6)
    c.text(56, 10, 'GOAT YOGA', 'arch', 9.6, rgb('7a2a52'), maxw=100); c.text(56, 110, '$85.', 'arch', 9, rgb('7a2a52')); c.text(56, 121, 'THE GOAT WINS.', 'cond', 6.6, rgb('7a2a52'), maxw=96)
@poster('PILLS', rgb('16244a'))
def _(c):
    c.grad(rgb('2a4a96'), rgb('101a3a')); c.text(56, 16, 'SAD?', 'arch', 17, WHITE, maxw=96); c.rr(22, 46, 90, 76, 15, WHITE, 2); c.d.pieslice((24 * S, 48 * S, 52 * S, 74 * S), 90, 270, fill=OR); c.rect(38, 48, 56, 74, OR); c.line([(56, 47), (56, 75)], INK, 1.4); eyes(c, 74, 58, 5, 3, (0, 0)); c.arc(74, 63, 5, 20, 160, INK, 1.4, 4); c.text(56, 92, "DON'T BE.", 'arch', 11, GO, maxw=98); c.text(56, 107, 'CALMIFY(R)', 'cond', 7.4, WHITE); c.text(56, 119, 'SIDE EFFECTS: MARIN', 'cond', 6.4, rgb('b9d9ff'), maxw=100)
@poster('CLUB', rgb('1a0a2e'))
def _(c):
    c.grad(rgb('5a1aa0'), rgb('ff3f8e')); c.star(56, 58, 60, 20, 8, rgb('ffd23a'), 0); c.ell(56, 58, 24, 24, rgb('cfd6e2'), 1.8); [c.arc(56, 58, 23.5, 0, 360, rgb('8d93a3'), 0.8, r) for r in (5, 13, 19)]; [c.arc(56, 58, r, 0, 360, rgb('8d93a3'), 0.8, 23.5) for r in (5, 13, 19)]; c.star(48, 48, 6, 1.4, 4, WHITE, 0); c.line([(56, 0), (56, 34)], INK, 1.2)
    c.text(56, 98, 'CLUB SOGGY', 'arch', 12, WHITE, 2.4, sh=(1.6, 1.6), maxw=102); c.text(56, 117, 'SHIRTS OPTIONAL. BATH REQUIRED.', 'cond', 6.4, WHITE, 1, maxw=106)
# ------------------------------------------------------------- billboards 341 x 170
@board('BRIDGE', rgb('6ec4ee'))
def _(c):
    c.grad(rgb('5ab8ea'), rgb('ffe1a8'), 0, 118); c.poly([(0, 118), (0, 92), (50, 78), (90, 100), (120, 118)], rgb('6a8a4a'), 0); c.poly([(260, 118), (300, 84), (341, 74), (341, 118)], rgb('55783e'), 0); c.rect(0, 116, 341, 170, rgb('2a6a9e')); bridge(c, -6, 347, 108, 74, OR, 5); c.cloud(300, 104, 80, 26, WHITE, 0); c.cloud(30, 112, 90, 24, WHITE, 0)
    c.text(170, 28, 'GOLDEN BRIDGE', 'arch', 26, WHITE, 3.6, sh=(3, 3), maxw=316); c.poly([(84, 60), (258, 52), (262, 98), (88, 106)], GO, 2.2); c.text(173, 79, 'FOR SALE', 'arch', 27, RED, 0, maxw=160, rot=2.6)
    c.rect(0, 130, 341, 170, INK); c.text(170, 144, 'BY OWNER. SOME RUST.', 'pop', 11, WHITE, maxw=310); c.text(170, 160, 'NO LOWBALLS. I KNOW WHAT I GOT.', 'pop', 7.6, GO, maxw=300)
@board('AFFORD', rgb('f7f2e4'))
def _(c):
    c.grad(rgb('fffaf0'), rgb('f1dcc0'))
    for i, (x, w, h, col) in enumerate(((0, 26, 60, 'e88a9a'), (26, 24, 74, '8ac4d8'), (50, 26, 58, 'f2c46a'), (268, 24, 66, '9ad08a'), (292, 24, 80, 'c79ae0'), (316, 25, 62, 'f09a6a'))): c.rect(x, 170 - h, x + w, 170, rgb(col)); c.line([(x, 170), (x, 170 - h), (x + w, 170 - h), (x + w, 170)], INK, 1.4); c.poly([(x, 170 - h), (x + w / 2, 156 - h), (x + w, 170 - h)], mix(rgb(col), INK, 0.35), 1.4); c.rr(x + 7, 180 - h, x + w - 7, 194 - h, 0.5, WHITE, 1)
    c.text(170, 25, 'SAN FERRO: NOW', 'arch', 15, INK, maxw=300, track=1); c.text(170, 78, '3%', 'interi', 64, OR, 4, sh=(4, 4), sx=1.15); c.text(170, 130, 'AFFORDABLE!', 'arch', 21, NAV, 0, maxw=176); c.text(170, 154, '(for Kevin. Hi Kevin.)', 'popi', 9, RED, maxw=190)
@board('FIRED', rgb('5b2be0'))
def _(c):
    c.grad(rgb('7b46ff'), rgb('3e18b8')); c.dots(rgb('ff5fa8'), 9, 4.2, 'r', 170); c.text(16, 42, 'WE FIRED', 'pop', 32, WHITE, anchor='l', maxw=220); c.text(16, 88, 'EVERYONE.', 'pop', 32, WHITE, anchor='l', maxw=230); graph(c, [(196, 142), (222, 128), (242, 134), (268, 96), (288, 104), (322, 36)], rgb('38e1c6'), 7); arrow(c, 324, 32, -1.1, 3, rgb('38e1c6'))
    c.text(17, 122, 'Our best quarter yet!', 'med', 10, rgb('e6dcff'), anchor='l', maxw=170); c.blob(26, 149, 11, 5, 0.18, rgb('38e1c6'), 1.4, 0.6); c.text(42, 149, 'disruptly', 'pop', 12, WHITE, anchor='l'); return dict(wear=0.7)
@board('WAYNO', rgb('dff3f0'))
def _(c):
    c.grad(rgb('9fe6da'), rgb('f2fbf6')); c.rect(0, 132, 341, 170, rgb('4a4a58')); [c.rect(20 + i * 56, 148, 48 + i * 56, 152, GO) for i in range(6)]; car(c, 250, 122, 3.0); c.ell(196, 143, 4, 4, WHITE, 0); [c.arc(250, 78, 20 + i * 11, 215, 325, TEA, 2.6) for i in range(3)]
    c.poly([(168, 156), (190, 150), (198, 160), (176, 168)], RED, 1.4); c.text(16, 34, 'LOOK MA,', 'fira', 25, INK, anchor='l', maxw=180); c.text(16, 68, 'NO DRIVER', 'fira', 25, INK, anchor='l', maxw=190); c.text(17, 95, 'It saw you. Probably.', 'med', 9.4, rgb('2a5a58'), anchor='l'); c.text(16, 119, 'WAYNO', 'interi', 17, TEA, 2, WHITE, anchor='l'); c.text(112, 121, 'robotaxis', 'pop', 8.6, INK, anchor='l', maxw=54)
@board('BABY', rgb('1c9a8c'))
def _(c):
    c.rays(258, 90, rgb('28b5a4'), 24); c.bg = rgb('25ac9c')
    c.poly([(204, 112), (232, 146), (286, 146), (314, 110), (300, 60), (216, 60)], rgb('f7d3dc'), 2); burrito(c, 259, 92, 2.7); eyes(c, 259, 88, 11, 6, (0, -0.2)); c.ell(259, 104, 6, 4.4, rgb('ff9a4a'), 1.4); c.ell(259, 104, 3, 3, GO, 1)
    c.text(110, 36, "IT'S A BOY!", 'comic', 26, GO, 3.6, sh=(3, 3), maxw=200, rot=2); c.text(110, 76, '9 LBS', 'comic', 34, WHITE, 3.6, sh=(3, 3), maxw=190); c.text(110, 108, 'extra guac', 'comic', 14, WHITE, 2, maxw=170); c.rr(14, 124, 196, 156, 5, RED, 2); c.text(105, 140, 'HOLY FRIJOLE', 'comic', 16, GO, 2, maxw=166)
@board('BARE', rgb('2a0c22'))
def _(c):
    c.grad(rgb('7a1f5c'), rgb('220818')); c.dots(rgb('ff3f8e'), 10, 4.6, 'l', 0, 200); graph(c, [(236, 112), (254, 90), (270, 98), (318, 22)], rgb('6dff8a'), 7); arrow(c, 320, 19, -1.0, 3, rgb('6dff8a')); pants(c, 288, 128, 1.55)
    c.text(14, 38, 'STOCKS UP.', 'interi', 28, WHITE, 3, sh=(3, 3), anchor='l', maxw=230); c.text(14, 82, 'PANTS DOWN.', 'interi', 28, rgb('ff7ab4'), 3, sh=(3, 3), anchor='l', maxw=230); lips(c, 34, 134, 1.4); c.text(64, 126, 'BARE MARKET', 'arch', 13, GO, 1.6, anchor='l', maxw=150); c.text(64, 146, 'GENTLEMEN\'S CLUB. 2-DRINK MINIMUM.', 'cond', 7, WHITE, anchor='l', maxw=170); return dict(frame=rgb('ff3f8e'))
@board('FOG', rgb('8fa3b5'))
def _(c):
    c.grad(rgb('8aa0b4'), rgb('dfe6ec')); c.text(170, 40, "CAN'T READ THIS?", 'fira', 31, NAV, 0, maxw=310); c.text(170, 92, 'YOU NEED US.', 'fira', 31, NAV, 0, maxw=270)
    for x, y, w, h in ((40, 98, 150, 46), (150, 112, 190, 50), (280, 90, 160, 56), (330, 44, 90, 34)): c.cloud(x, y, w, h, rgb('eef3f7'), 0)
    a = c.im.copy(); c.rect(0, 128, 341, 170, NAV); c.rect(0, 126, 341, 128.6, GO); c.text(20, 149, 'FOGGEDABOUTIT', 'fira', 17, WHITE, anchor='l', maxw=190); c.text(324, 149, 'Fog insurance.', 'popi', 10, GO, anchor='r')
@board('BUTT', rgb('ff9a5a'))
def _(c):
    c.grad(rgb('ffc27a'), rgb('ff7a5a')); c.d.pieslice((186 * S, 34 * S, 278 * S, 210 * S), 180, 360, fill=INK); c.d.pieslice((250 * S, 34 * S, 342 * S, 210 * S), 180, 360, fill=INK); pk = rgb('ff9f86')
    c.d.pieslice((189 * S, 37 * S, 275 * S, 207 * S), 180, 360, fill=pk); c.d.pieslice((253 * S, 37 * S, 339 * S, 207 * S), 180, 360, fill=pk); c.rect(186, 121, 342, 170, INK); c.rect(189, 121, 339, 170, pk); c.line([(264, 170), (264, 88), (268, 74)], INK, 3); c.ell(212, 76, 7, 13, rgb('ffc9b4'), 0); c.ell(280, 74, 7, 13, rgb('ffc9b4'), 0)
    c.poly([(266, 48), (276, 26), (296, 22), (284, 42)], GRN, 2); [c.rr(206 + i * 14, 118 - (i % 2) * 5, 217 + i * 14, 140, 0.5, (WHITE, rgb('8ac4d8'), rgb('f2c46a'))[i], 1.2) for i in range(3)]; [c.rr(284 + i * 14, 116 + (i % 2) * 5, 295 + i * 14, 140, 0.5, (rgb('9ad08a'), WHITE, rgb('c79ae0'))[i], 1.2) for i in range(3)]
    c.text(14, 32, '43 HILLS.', 'arch', 23, WHITE, 3, rgb('7a1f2a'), sh=(2.4, 2.4), shc=rgb('7a1f2a'), anchor='l', maxw=180); c.text(14, 70, 'GET 2', 'arch', 26, GO, 3, rgb('7a1f2a'), sh=(2.4, 2.4), shc=rgb('7a1f2a'), anchor='l', maxw=170); c.text(14, 104, 'MORE.', 'arch', 26, GO, 3, rgb('7a1f2a'), sh=(2.4, 2.4), shc=rgb('7a1f2a'), anchor='l', maxw=170); c.rr(10, 126, 182, 160, 4, rgb('7a1f2a'), 1.8); c.text(96, 137, 'BAY AREA BUTT CO.', 'arch', 8.6, WHITE, maxw=156); c.text(96, 150.6, 'Implants. Mostly ours.', 'popi', 6.8, GO, maxw=150)
@board('PILL', rgb('123a8a'))
def _(c):
    c.grad(rgb('2a6ae0'), rgb('0c2460')); [c.rect(200 + i * 20, 170 - h, 217 + i * 20, 170, rgb('0a1c4a')) for i, h in enumerate((40, 62, 48, 30, 52, 70, 44))]; c.rr(258, 16, 292, 178, 17, WHITE, 2.4); c.d.pieslice((260.4 * S, 18.4 * S, 289.6 * S, 48 * S), 180, 360, fill=rgb('63d0ff')); c.rect(260.4, 33, 289.6, 88, rgb('63d0ff')); c.line([(258, 88), (292, 88)], INK, 2); c.rect(265, 34, 269, 82, WHITE); [c.rect(266 + (j % 3) * 7, 98 + (j // 3) * 12, 270 + (j % 3) * 7, 104 + (j // 3) * 12, GO) for j in range(18)]; c.star(306, 24, 13, 3, 4, WHITE, 0); c.star(244, 40, 9, 2, 4, WHITE, 0)
    c.text(14, 34, 'GOES UP.', 'arch', 24, WHITE, anchor='l', maxw=220); c.text(14, 68, 'STAYS UP.', 'arch', 24, WHITE, anchor='l', maxw=220); c.text(14, 102, 'LIKE RENT.', 'arch', 24, GO, anchor='l', maxw=220); c.text(14, 134, 'ERECTIFY', 'interi', 16, rgb('63d0ff'), anchor='l'); c.text(15, 154, 'Over 4 hours? Tell everyone.', 'med', 7.4, WHITE, anchor='l', maxw=176)
@board('BISON', rgb('8cc06a'))
def _(c):
    c.grad(rgb('a8d8e8'), rgb('d8f0c0'), 0, 90); c.rect(0, 96, 341, 170, rgb('5a9a4a')); [c.blob(x, 100 + (i % 2) * 5, 26, 9, 0.09, rgb('3f7f3c'), 1.6) for i, x in enumerate((14, 56, 100, 316))]
    c.poly([(196, 146), (188, 92), (204, 62), (234, 50), (262, 60), (300, 84), (322, 96), (322, 146), (306, 148), (300, 124), (240, 126), (234, 148), (214, 148)], rgb('6b4226'), 2.4); c.blob(218, 100, 36, 11, 0.07, rgb('4a2c18'), 2.2)
    for s in (-1, 1): c.poly([(218 + s * 24, 80), (218 + s * 38, 74), (218 + s * 38, 58), (218 + s * 31, 68), (218 + s * 20, 72)], CREAM, 1.6)
    eyes(c, 218, 94, 11, 9, (-0.25, 0.1)); c.ell(218, 116, 13, 8.5, rgb('8a5a3a'), 1.6); c.ell(213, 115, 2.2, 2.8, INK, 0); c.ell(223, 115, 2.2, 2.8, INK, 0)
    c.text(14, 26, 'THE BISON', 'arch', 24, WHITE, 3.2, sh=(2.6, 2.6), anchor='l', maxw=200); c.text(14, 60, 'CAN SEE YOU.', 'arch', 21, GO, 3.2, sh=(2.6, 2.6), anchor='l', maxw=176); [(c.ell(x, 98, 5, 5.6, WHITE, 1.2), c.ell(x + 1.6, 98.5, 2.2, 2.6, INK, 0)) for x in (42, 54, 88, 100)]; c.rect(0, 142, 341, 170, rgb('2b4a22')); c.text(170, 156, 'GET A ROOM.   - PARKS DEPT.', 'pop', 9.6, WHITE, maxw=310)
@board('SEALION', rgb('2a9ad0'))
def _(c):
    c.grad(rgb('7ad0f0'), rgb('2a86c0')); c.rect(178, 122, 341, 134, rgb('a87a4a')); c.line([(178, 122), (341, 122)], INK, 2); c.line([(178, 134), (341, 134)], INK, 2); [c.line([(x, 122), (x, 134)], INK, 1.2) for x in range(196, 341, 22)]
    for x, k, f in ((226, 1.0, 1), (294, 1.18, -1)):
        p = lambda *q: [(x + f * a * k, 122 + b * k) for a, b in q]
        c.poly(p((-34, 0), (-30, -14), (-12, -24), (-4, -44), (2, -62), (14, -70), (26, -64), (30, -56), (20, -52), (18, -30), (20, -8), (30, 0)), rgb('6b5648'), 2.2); c.ell(*p((13, -60))[0], 3.2 * k, 3.4 * k, WHITE, 1); c.ell(*p((14, -60))[0], 1.5 * k, 1.6 * k, INK, 0); c.ell(*p((29, -60))[0], 2.4 * k, 2 * k, INK, 0); [c.line(p((22, -55), (32, -50 + i * 3)), WHITE, 0.7) for i in range(2)]; c.poly(p((4, -26), (-10, 0), (0, 0), (12, -20)), rgb('54423a'), 1.4)
    c.rr(214, 92, 246, 104, 0.5, INK, 0); c.text(230, 98, 'CENSORED', 'arch', 4.4, WHITE, maxw=29); c.rr(278, 88, 316, 102, 0.5, INK, 0); c.text(297, 95, 'CENSORED', 'arch', 5, WHITE, maxw=35)
    c.text(14, 28, 'LOUD.', 'arch', 25, WHITE, 3.2, sh=(2.6, 2.6), anchor='l'); c.text(14, 64, 'WET.', 'arch', 25, WHITE, 3.2, sh=(2.6, 2.6), anchor='l'); c.text(14, 100, 'NAKED.', 'arch', 25, GO, 3.2, sh=(2.6, 2.6), anchor='l', maxw=166); c.rect(0, 136, 341, 170, NAV); c.text(170, 153, 'SEA LIONS. PIER ROW. FREE SHOW.', 'pop', 9.6, WHITE, maxw=310)
@board('SLIP', rgb('ffd23a'))
def _(c):
    c.stripes(rgb('f2b81e'), 40, 20); c.ell(268, 144, 50, 9, rgb('8fd6ff'), 1.4)
    p = lambda *q: [(262 + a, 92 + b) for a, b in q]
    for q, w in ((p((0, 4), (26, -16), (46, -34)), 12), (p((0, 4), (30, 8), (54, -6)), 12), (p((-20, -4), (-40, -26)), 9), (p((-16, 0), (-44, 14)), 9), (p((2, 4), (-24, -4)), 16)): c.line(q, INK, w + 3.4); c.line(q, NAV if w > 9 else WHITE, w)
    c.ell(230, 80, 14, 15, rgb('f0b98c'), 2); eyes(c, 230, 77, 5.4, 4, (0, 0)); c.ell(230, 88, 4, 4.4, INK, 0); c.poly(p((-34, 44), (-26, 20), (-18, 44)), rgb('fff0a0'), 2); [c.star(236 + i * 30, 26 + (i % 2) * 8, 9, 4, 5, RED, 1.2) for i in range(3)]; [c.poly([(x, y), (x + 15, y - 4), (x + 17, y + 4), (x + 2, y + 8)], rgb('7ecb74'), 1.2) for x, y in ((206, 38), (296, 112), (312, 74), (186, 112))]
    c.text(12, 34, 'HURT?', 'arch', 32, RED, 0, anchor='l', maxw=180, sh=(2.4, 2.4)); c.text(12, 78, 'GREAT!', 'arch', 32, INK, 0, anchor='l', maxw=172); c.rect(0, 116, 186, 170, INK); c.text(12, 132, 'SLIP, FALL & PARTNERS', 'arch', 9.4, WHITE, anchor='l', maxw=164); c.text(12, 152, '1-800-MY-NECK', 'arch', 12, GO, anchor='l', maxw=164)
@board('CUTE', rgb('f4f4f6'))
def _(c):
    c.grad(rgb('ffffff'), rgb('dfe4f2')); c.rr(222, 40, 312, 112, 14, rgb('cfd6e2'), 2.6); c.rr(231, 49, 303, 96, 9, INK, 0); c.line([(267, 40), (267, 24)], INK, 3); c.ell(267, 21, 6, 6, rgb('ff5a36'), 1.8)
    for s in (-1, 1): c.arc(267 + s * 17, 74, 8, 200, 340, rgb('38e1ff'), 4.4)
    c.arc(267, 78, 10, 20, 160, rgb('38e1ff'), 3, 7); c.poly([(238, 112), (296, 112), (304, 172), (230, 172)], rgb('1d5cff'), 2.4); c.rr(196, 118, 230, 150, 3, rgb('c98b4e'), 2); c.text(212, 132, 'YOUR', 'arch', 5, WHITE); c.text(212, 141, 'STUFF', 'arch', 5, WHITE); c.line([(240, 126), (232, 148)], INK, 8); c.line([(240, 126), (232, 148)], rgb('1d5cff'), 5)
    c.text(14, 36, 'STILL', 'inter', 27, rgb('151a30'), anchor='l'); c.text(14, 74, 'EMPLOYED?', 'inter', 27, rgb('151a30'), anchor='l', maxw=196); c.text(14, 108, 'CUTE.', 'inter', 27, rgb('1d5cff'), anchor='l'); c.text(15, 142, 'SYNERGR A.I.', 'inter', 11, rgb('151a30'), anchor='l'); c.text(15, 157, "It's coming for your chair.", 'med', 7.2, rgb('4a5170'), anchor='l', maxw=170); return dict(wear=0.7)
@board('SHOEBOX', rgb('e9dcc0'))
def _(c):
    c.grad(rgb('fbf2de'), rgb('dcc79c')); c.bg = rgb('e9dcc0'); c.rr(210, 16, 322, 160, 2, rgb('8a5a34'), 2.6); c.rr(218, 24, 314, 160, 0.5, rgb('3a2a24'), 1.6); c.line([(218, 40), (314, 40)], WHITE, 2.4)
    for x, col in ((228, RED), (242, BLU), (292, GRN), (304, GO)): c.poly([(x, 41), (x + 7, 48), (x + 6, 88), (x - 6, 88), (x - 7, 48)], col, 1.4)
    c.ell(268, 72, 13, 14, rgb('f0b98c'), 2); eyes(c, 268, 70, 5, 3.4, (0, 0.2), rgb('d89a6c')); c.line([(262, 80), (274, 80)], INK, 1.6); c.poly([(252, 90), (284, 90), (288, 128), (248, 128)], rgb('63a0d0'), 2); c.poly([(236, 128), (300, 128), (304, 146), (232, 146)], rgb('e8d8c0'), 2); c.rr(290, 106, 306, 118, 1, WHITE, 1.2); c.text(298, 112, 'WI-FI', 'arch', 2.8, INK)
    c.text(14, 30, 'STUDIO', 'advent', 25, rgb('20242e'), anchor='l', maxw=184); c.text(14, 66, 'CLOSETS', 'advent', 25, rgb('20242e'), anchor='l', maxw=184); c.rr(12, 86, 196, 126, 3, rgb('b3261e'), 2); c.text(104, 106, '$4,900/mo', 'arch', 17, WHITE, maxw=168); c.text(14, 141, 'Door sold separately.', 'popi', 9, rgb('5a2a18'), anchor='l', maxw=180); c.text(14, 158, 'CLOSET & CO', 'advent', 9, rgb('20242e'), anchor='l')
@board('BOBA', rgb('b58ae6'))
def _(c):
    c.grad(rgb('e0c8ff'), rgb('9565cf')); c.dots(rgb('ff8ac0'), 10, 4, 'r', 160); [c.ell(x, y, r, r, rgb('2b1612'), 1) or c.ell(x - r * .3, y - r * .35, r * .3, r * .25, WHITE, 0) for x, y, r in ((206, 30, 9), (318, 122, 12), (200, 128, 7), (322, 40, 6))]; cup(c, 262, 98, 3.0)
    c.text(12, 40, 'SUCK', 'comic', 34, WHITE, 4, rgb('4a1f7a'), sh=(3.4, 3.4), shc=rgb('4a1f7a'), anchor='l', maxw=186); c.text(12, 86, 'HARDER.', 'comic', 34, GO, 4, rgb('4a1f7a'), sh=(3.4, 3.4), shc=rgb('4a1f7a'), anchor='l', maxw=186); c.rr(10, 118, 194, 158, 6, rgb('4a1f7a'), 2); c.text(102, 131, 'BALLS DEEP BOBA', 'comic', 11, WHITE, maxw=166); c.text(102, 147, 'Wide straws. No judgment.', 'med', 7, rgb('e0c8ff'), maxw=164)
@board('R_SOUR', rgb('c0402e'))
def _(c): c.stripes(rgb('ab3426'), 26, 13, 0); c.ell(58, 85, 48, 48, CREAM, 3); bread(c, 58, 86, 2.0); c.text(222, 58, 'SOUR', 'bonum', 40, CREAM, 0, sh=(3, 3), maxw=200, sx=1.1); c.text(222, 116, 'LOSER', 'bonum', 40, CREAM, 0, sh=(3, 3), maxw=200, sx=1.1); c.text(222, 152, 'EAT YOUR FEELINGS', 'pop', 9, GO, maxw=190); return dict(wear=2.2)
@board('R_258', rgb('e8412c'))
def _(c): c.poly([(0, 120), (341, 88), (341, 170), (0, 170)], NAV, 0); c.text(170, 70, '25/8', 'interi', 78, WHITE, 5, NAV, sh=(5, 5), shc=NAV, maxw=300, sx=1.1); c.text(170, 142, 'OPEN AN EXTRA DAY', 'arch', 14, GO, maxw=300); return dict(wear=2.2)
@board('R_JUMP', rgb('2f6f8a'))
def _(c): c.stripes(rgb('286079'), 30, 15, 0.5); c.text(170, 48, "DON'T LOOK UP.", 'anton', 34, WHITE, 0, maxw=300, sx=1.3, sh=(3, 3)); c.text(170, 100, 'RENT IS UP HERE.', 'anton', 30, GO, 0, maxw=300, sx=1.3, sh=(3, 3)); c.text(170, 146, 'THIS ROOF: $3,200 / MO. NO PETS.', 'pop', 9.6, WHITE, maxw=300); return dict(wear=2.2)
# ------------------------------------------------------------- petrol stations
def misc(name, w, h, bg):
    def deco(fn):
        def go(): c = Cell(w, h, bg, name, 0); r = fn(c) or {}; return c, c.done(**r)
        MISC.append((name, bg, 1.0, go)); return fn
    return deco
@misc('CAN_GASP', 288, 192, rgb('17936a'))   # the canopy roof, seen from the air
def _(c):
    c.grad(rgb('1fa87a'), rgb('128060')); c.poly([(0, 132), (288, 92), (288, 192), (0, 192)], GO, 2.4); c.poly([(0, 152), (288, 112), (288, 192), (0, 192)], OR, 2.4); c.ell(66, 78, 50, 50, INK, 0); c.ell(66, 78, 47, 47, WHITE, 0); c.ell(66, 78, 41, 41, OR, 0); nozzle(c, 67, 77, 1.95)
    c.text(196, 70, 'GASP', 'interi', 50, WHITE, 5, sh=(4.4, 4.4), sx=1.1, maxw=156); c.text(180, 154, 'BREATHE IT IN.', 'popi', 16, WHITE, 2, maxw=200); c.rr(3, 3, 285, 189, 3, None or c.im.getpixel((0, 0)), 0) if False else None; return dict(wear=1.4)
@misc('CAN_PUMP', 288, 192, rgb('1d1838'))
def _(c):
    c.grad(rgb('342a66'), rgb('171230')); [c.line([(0, y), (288, y)], rgb('41377a'), 0.8) for y in range(16, 192, 22)]; pts = [(8, 150), (40, 128), (62, 136), (100, 92), (124, 104), (166, 44), (178, 40)]; graph(c, pts, GRN, 7); graph(c, [(178, 40), (206, 96), (224, 88), (262, 168)], RED, 7); arrow(c, 264, 172, 1.15, 3, RED)
    c.text(144, 70, 'PUMP &', 'arch', 38, GOLD2, 4.4, sh=(4, 4), maxw=230); c.text(144, 122, 'DUMP', 'arch', 38, GOLD2, 4.4, sh=(4, 4), maxw=210); c.text(118, 172, 'FILL UP. CASH OUT.', 'pop', 12, WHITE, 2, maxw=210); return dict(wear=1.4)
def price(c, top, name, f, col, rows):
    c.rect(0, 0, 96, 52, top); c.text(48, 26, name[0], f, 24 if len(name) == 1 else 13, col, 2.4, maxw=84) if len(name) == 1 else [c.text(48, 16 + i * 20, n, f, 13, col, 2, maxw=84) for i, n in enumerate(name)]
    for i, (a, b, bc) in enumerate(rows): y = 55 + i * 34; c.rr(4, y, 92, y + 31, 2, INK, 0); c.text(9, y + 8, a, 'cond', 6.2, WHITE, anchor='l', maxw=80); c.text(48, y + 21, b, 'mono', 11.5, bc, maxw=80)
@misc('PR_GASP', 96, 192, rgb('e8e4d8'))
def _(c): price(c, rgb('17936a'), ('GASP',), 'interi', WHITE, (('REGULAR', '$9.87', rgb('ff5a4a')), ('PREMIUM', '$LOL', rgb('ff5a4a')), ('DIESEL', 'WHY', rgb('ffc531')), ('AIR', '$4.20', rgb('6dff8a'))))
@misc('PR_PUMP', 96, 192, rgb('2a2250'))
def _(c): price(c, rgb('2a2250'), ('PUMP', '& DUMP'), 'arch', GO, (('BUY', '$8.99', rgb('6dff8a')), ('SELL', '$0.04', rgb('ff5a4a')), ('HODL', '$69.00', rgb('ffc531')), ('AIR', 'IPO SOON', rgb('63d0ff'))))
def pump(c, col, col2, scr, tx):
    c.rect(0, 0, 64, 96, col); c.rect(0, 70, 64, 96, col2); c.rr(6, 6, 58, 34, 3, INK, 0); c.rr(8, 8, 56, 32, 2, rgb('bfe8c8'), 0); c.text(32, 15, scr[0], 'mono', 6.4, INK, maxw=44); c.text(32, 25.5, scr[1], 'mono', 6.4, RED, maxw=44)
    [c.rr(8 + i * 17, 40, 22 + i * 17, 52, 2, q, 1.2) for i, q in enumerate((GRN, GO, RED))]; c.text(32, 62, tx, 'cond', 6.4, WHITE, 1, maxw=56); c.rr(20, 74, 44, 92, 2, INK, 0); c.line([(32, 77), (32, 86)], rgb('cfd3dc'), 3)
@misc('P_GASP', 64, 96, rgb('17936a'))
def _(c): pump(c, rgb('17936a'), OR, ('$143.07', '2 GAL'), 'PRAY HERE')
@misc('P_PUMP', 64, 96, rgb('342a66'))
def _(c): pump(c, rgb('4a3c96'), rgb('17132b'), ('SELL!', '-98.6%'), 'MARGIN ONLY')
@misc('LEASE', 128, 96, rgb('f6f1e2'))
def _(c): c.rect(0, 0, 128, 96, WHITE); c.rect(0, 0, 128, 40, RED); c.text(64, 20, 'FOR LEASE', 'arch', 15, WHITE, maxw=116); c.text(64, 54, '$40K / MONTH', 'arch', 10.5, INK, maxw=114); c.text(64, 70, 'WAS A BOOKSTORE.', 'cond', 7.6, INK, maxw=112); c.text(64, 84, 'BRING YOUR OWN RATS.', 'cond', 7.6, RED, maxw=114); c.edge = 1.6; return dict(wear=1.3)
@misc('WAYNO_S', 256, 64, rgb('f2fbf6'))
def _(c): c.grad(rgb('ffffff'), rgb('c8efe6')); car(c, 42, 38, 1.3); c.text(160, 25, 'WAYNO', 'interi', 28, TEA, 0, maxw=170, sx=1.1); c.text(160, 51, "NOBODY'S DRIVING.", 'pop', 8, INK, maxw=170); c.edge = 1.6; return {}
GLYPHS = {}
@misc('GLYPHS', 320, 64, rgb('12704e'))   # capitals for the green street name boards: 20 tall, three rows
def _(c):
    x, r = 2.0, 0; f = font('cond', 100); cap = f.getbbox('H'); k = 13.5 / (cap[3] - cap[1])
    for ch in "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'-.& ":
        w = round(f.getlength(ch) * k * 0.9 + 0.8, 1) if ch != ' ' else 5.0
        if x + w > 318: x = 2.0; r += 1
        c.text(x + w / 2, r * 21 + 10.5, ch, 'cond', 13.5, WHITE, sx=0.9) if ch not in " '-." else c.text(x + w / 2, r * 21 + 10.5 , ch, 'cond', 13.5, WHITE, sx=0.9)
        GLYPHS[ch] = (x, r * 21, w); x += w + 1.4
    return dict(wear=0)
if __name__ == '__main__' and len(sys.argv) > 1 and sys.argv[1] == 'preview':
    L = globals()[sys.argv[2]]; ims = [go()[1] for *_, go in L]; w, h = max(i.width for i in ims), max(i.height for i in ims); n = int(sys.argv[3]); k = float(sys.argv[4]) if len(sys.argv) > 4 else 2
    W = Image.new('RGB', (n * (w + 4), ((len(ims) + n - 1) // n) * (h + 4)), (90, 90, 96))
    for i, im in enumerate(ims): W.paste(im, ((i % n) * (w + 4), (i // n) * (h + 4)))
    W.resize((int(W.width * k), int(W.height * k)), Image.LANCZOS).save('/tmp/prev.png')

def cid(n): return 'SG_' + ''.join(ch if ch.isalnum() else '_' for ch in n.upper().replace('?', '').replace('&', 'N').replace('/', '')).strip('_').replace('___', '_').replace('__', '_')
def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); pages = [Image.new('RGB', (1024, 1024), INK) for _ in range(2)]; cells = []
    def put(e, page, x, y):
        name, bg, lit, go = e; c, im = go(); pages[page].paste(im, (x, y)); cells.append((cid(name), page, x, y, im, bg))
    for i, e in enumerate(STRIPS): put(e, 0, (i % 4) * 256, (i // 4) * 64)
    for i, e in enumerate(BLADES): put(e, 0, i * 64 if i < 10 else 960, 576)
    M = {e[0]: e for e in MISC}
    for n, x, y in (('PR_GASP', 640, 576), ('PR_PUMP', 736, 576), ('P_GASP', 832, 576), ('P_PUMP', 896, 576), ('LEASE', 832, 672), ('CAN_GASP', 0, 768), ('CAN_PUMP', 288, 768), ('WAYNO_S', 0, 960), ('GLYPHS', 256, 960)): put(M[n], 0, x, y)
    for i, e in enumerate(POSTERS): put(e, 0, 576 + (i % 4) * 112, 768 + (i // 4) * 128)
    for i, e in enumerate(BOARDS): put(e, 1, (i % 3) * 341, (i // 3) * 170)
    with open(os.path.join(root, 'assets/signs.bin'), 'wb') as f:   # "SFSG", cell count, then per cell: page x y w h, 256 colours, one byte a pixel
        f.write(b'SFSG' + struct.pack('<I', len(cells)))
        for _, page, x, y, im, _ in cells:
            q = im.quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG); pal = (q.getpalette() + [0] * 768)[:768]; f.write(struct.pack('<5H', page, x, y, im.width, im.height) + bytes(pal) + q.tobytes())
    with open(os.path.join(root, 'src/signdata.h'), 'w') as f:
        f.write('#pragma once\n// Written by tools/mksigns.py: where every sign sits in assets/signs.bin, and its board colour.\nstruct SignArt { short page, x, y, w, h; RGB bg; };\nenum SignId : short {\n')
        for i, (n, *_r) in enumerate(cells): f.write('    %s,%s' % (n, '\n' if i % 6 == 5 else ''))
        f.write('\n    SG_COUNT\n};\nstatic const SignArt SIGNS[SG_COUNT] = {\n')
        for n, page, x, y, im, bg in cells: f.write('    {%d, %d, %d, %d, %d, {%d, %d, %d}},   // %s\n' % (page, x, y, im.width, im.height, *bg, n))
        f.write('};\n// the street name letters: left edge, top and width of each printable character, in atlas pixels\nstruct SignGlyph { float x, y, w; };\nstatic const SignGlyph GLYPH[64] = {   // from space\n')
        for i in range(64): g = GLYPHS.get(chr(32 + i)); f.write('{%.1ff, %.1ff, %.1ff},%s' % ((256 + g[0], 960 + g[1], g[2]) if g else (0, 0, 0)) + (('\n',) if i % 6 == 5 else ('',))) if False else f.write('{%.1ff, %.1ff, %.1ff},' % ((256 + g[0], 960 + g[1], g[2]) if g else (0, 0, 0)) + ('\n' if i % 6 == 5 else ' '))
        f.write('};\n')
    if len(sys.argv) > 1: pages[0].save('/tmp/signs0.png'); pages[1].save('/tmp/signs1.png')
    print(len(cells), 'signs')
if __name__ == '__main__' and not (len(sys.argv) > 1 and sys.argv[1] == 'preview'): main()

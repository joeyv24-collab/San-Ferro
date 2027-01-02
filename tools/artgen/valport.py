"""Val's face for the scenes: her own model at four times the size of the stage one, with hand-set eyes and mouth like the other two.
usage: python3 tools/artgen/valport.py -> tools/art/val.png, val_b.png, val_c.png, valshoe.png   (then tools/mkpix.py, tools/squeeze.py)"""
import sys, os, math; sys.argv = sys.argv[:1]; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import numpy as np; from PIL import Image; from scipy import ndimage as ND
import stagegirl as G, face2 as F; from clips import V, unit, ypr
G.S_, G.CW, G.CHT, G.CX, G.FY, G.SS, G.PIT = 206.0, 170, 128, 85, int(206 * 1.785), 6, 0.0
F.IR[2] = ([".DDDDDD.", "DPPPPPPD", "DPHHPPDD", "DPHHPPID", "DIPPPIID", "DIIIIIhD", ".DIIhhD.", "..DDDD.."], dict(P=(18, 22, 50), D=(34, 52, 110), I=(74, 128, 214), h=(168, 214, 255)))
RAMP = {'skin': G.hx('8a5878 c495a6 eecfcc fdeee6 ffffff'), 'hair': G.hx('0c0a16 17122a 2a2048 574494 ac92ee'), 'dress': G.hx('1e1038 42267e 7040ba 9c6ce6 d2b2ff'), 'glove': G.hx('0e0a18 1e1634 36284e 5c4486 9478c4'), 'gold': G.hx('4a2410 9a5618 e0982a ffd050 fff2a8')}
def paint(k, eye, brow, mth, gaze=(0, 0), black=False, eyeat=(0, 0), mat_=(0, 0)):
    k = {a: b for a, b in k.items() if b is not None}; S, O = G.skin(k); O[G.HAIRV] = G.hang(S, k, 0); N = G.normals(O); W_, Hh = G.CW * G.SS, G.CHT * G.SS; zb, nb, ib, ub = G.raster(O[G.IX], N[G.IX], G.UV, np.zeros(len(G.IX) // 3), W_, Hh); on = ib >= 0
    ux, uy = np.clip((ub[..., 0] * G.tw).astype(int), 0, G.tw - 1), np.clip((ub[..., 1] * G.th).astype(int), 0, G.th - 1); mat = np.zeros(ib.shape, int); off = np.zeros(ib.shape); mat[on], off[on] = G.dressup(0, G.TAG[uy[on], ux[on]], G.LUM[uy[on], ux[on]], G.WARM[uy[on], ux[on]], G.BV[uy[on], ux[on]])
    L1 = unit(V(-.50, .62, .72)); nn = nb / np.maximum(1e-6, np.linalg.norm(nb, axis=-1, keepdims=True)); lam = nn @ L1; lev = np.select([lam > .86, lam > .30, lam > -.10], [3.3, 2.6, 1.7], .8) + off; sk = mat == G.MI['skin']; lev[sk] = np.select([lam[sk] > .34, lam[sk] > .02], [3.0, 2.0], 1.0); hr = mat == G.MI['hair']; hb = unit(L1 + V(0, 0, 1)); sp = nn @ hb; lev[hr] = np.select([(sp[hr] > .945) & (sp[hr] < .985), lam[hr] > .55, lam[hr] > -.05], [3.4, 2.3, 1.4], .6) + off[hr] * .5
    # the chin and the fringe keep the light off what's under them
    sh = ND.shift(np.where(on, zb, 9), (G.SS * 9, G.SS * 4), order=0, cval=9); cast = on & sk & (zb - sh > .05); lev[cast] = np.minimum(lev[cast], 2.0)
    B = lambda a: a.reshape(G.CHT, G.SS, G.CW, G.SS, *a.shape[2:]).swapaxes(1, 2).reshape(G.CHT, G.CW, G.SS ** 2, *a.shape[2:]); bo, bm, bl, bz = B(on), B(mat), B(lev), B(zb); M = np.full((G.CHT, G.CW), -1); ix = np.zeros_like(M); Z = np.full(M.shape, 9.)
    for y, x in zip(*np.where(bo.mean(-1) >= .45)): q = bo[y, x]; m = np.bincount(bm[y, x][q]).argmax(); q = q & (bm[y, x] == m); M[y, x] = m; ix[y, x] = int(np.clip(round(float(np.median(bl[y, x][q]))), 0, 4)); Z[y, x] = np.median(bz[y, x][q])
    key = np.where(M >= 0, M * 8 + ix, -1)
    for _ in range(3):   # specks go
        for v in np.unique(key[key >= 0]):
            lb, n = ND.label(key == v); sz = ND.sum(key == v, lb, range(1, n + 1)) if n else []
            for c in np.where(np.array(sz) < 5)[0] + 1: q = lb == c; ring = ND.binary_dilation(q) & ~q & (key >= 0); key[q] = np.bincount(key[ring]).argmax() if ring.any() else key[q]
    M, ix = np.where(key >= 0, key // 8, -1), np.where(key >= 0, key % 8, 0); im = np.zeros((G.CHT, G.CW, 4), 'u1')
    for n, r in RAMP.items(): q = M == G.MI[n]; im[q, :3] = r[ix[q]]; im[q, 3] = 255
    sol = M >= 0; im[sol & (im[..., 3] == 0)] = (60, 40, 90, 255); dark = np.zeros_like(sol)
    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)): s2 = np.roll(sol, (-dy, -dx), (0, 1)); z2 = np.roll(Z, (-dy, -dx), (0, 1)); dark |= sol & s2 & (Z - z2 > .035)
    im[dark, :3] = F.INK
    for d in (1, 2): e = sol & ~np.roll(sol, -d, 1) & ~dark; e[-3:] = False; im[e, :3] = np.clip(im[e, :3] * .35 + np.array((255, 120, 60)) * .65, 0, 255).astype('u1')
    e = ND.binary_dilation(sol) & ~sol; im[e] = (*F.INK, 255)
    if black: im[sol, :3] = (22, 12, 32); return im
    Rh, Ph = S['spine.006']; at = lambda q: G.to2(Ph + Rh @ (q - G.H_)); eL, eR, mo = at(G.EYE[0]), at(G.EYE[1]), at(G.MOUTH); ln = (eL[1] + eR[1]) / 2; eL, eR = (eL[0] + eyeat[0], ln + eyeat[1], eL[2]), (eR[0] + eyeat[0], ln + eyeat[1], eR[2]); cx = (eL[0] + eR[0]) / 2; nearR = eR[2] < eL[2]; near = eR if nearR else eL; face = M == G.MI['skin']; face = face | (ND.binary_dilation(face, iterations=2) & sol)
    A = dict(eL=eL[:2], eR=eR[:2], m=(mo[0] + mat_[0], mo[1] + mat_[1]), cx=cx, nearR=nearR, right=near[0] < cx, front=abs(eL[2] - eR[2]) < .012); q = face & (np.arange(G.CHT)[:, None] < mo[1] + 6) & (np.arange(G.CHT)[:, None] > ln - 16); im[q & sol & (M == G.MI['skin']) & dark, :3] = RAMP['skin'][2]
    F.eyes(im, 2, A, eye, brow, face, gaze); F.mouth(im, A, mth, face); s = 1 if A['right'] else -1; nx, ny = int(round(cx + s * 3)), int(round(ln + 10)); im[ny, nx:nx + 2, :3] = RAMP['skin'][1]; im[ny - 1, nx + (1 if s > 0 else 0), :3] = RAMP['skin'][2]; return im
pose = lambda yaw, hd, **k: dict(dict(at=(0, G.HIP, 0), pel=(yaw, 0, 0), ch=(0, 0, 0), hd=hd, hL=(.55, -.55, .30), hR=(.55, -.55, .30), eL=(1, -.3, -.3), eR=(1, -.3, -.3), fL=(.1, G.AY, 0), fR=(-.1, G.AY, 0), sw=(0, 0)), **k)
if __name__ == '__main__':
    fold = dict(hL=(-.10, -.42, .62), hR=(-.16, -.50, .55), eL=(.9, -.6, .1), eR=(.9, -.6, .1)); out = {}
    out['val'] = paint(pose(-22, (-26, -2, 4), **fold), 'open', 'one', 'smirk'); out['val_b'] = paint(pose(-22, (-26, 3, 0), **fold), 'half', 'calm', 'flat'); out['val_c'] = paint(pose(-20, (-26, -4, 3), hR=(.30, .12, .62), eR=(.9, -.7, .1), hL=(-.10, -.42, .62), eL=(.9, -.6, .1)), 'open', 'up', 't2'); out['valshoe'] = paint(pose(-20, (-26, -4, 3), hR=(.30, .06, .62), eR=(.9, -.7, .1), hL=(-.10, -.42, .62), eL=(.9, -.6, .1)), 'half', 'one', 'flat')
    SHOE = ["..............KKK..", ".KKK........KKddK..", "KdgdKKK...KKdgdK...", "KdddggdKKKddgdK....", ".KKddddddddddK.....", "...KKKKKKKKKKK.....", "..........K..rK....", "...........K.KrK...", ".............KrK...", "..............K...."]; h = out['valshoe']; a = h[..., 3] > 0; ys, xs = np.where(a[:, :60]); i = np.lexsort((ys, xs))[:40]; cx, cy = int(xs[i].max()) + 2, int(ys[ys < 100][np.lexsort((xs[ys < 100], ys[ys < 100]))[0]]) + 8; C = {'K': (20, 10, 28), 'd': (176, 34, 58), 'g': (255, 120, 120), 'r': (110, 18, 40)}   # the one she broke
    for j, r in enumerate(SHOE):
        for q, c in enumerate(r):
            X, Y = 12 + q, 52 + j
            if c != '.' and 0 <= X < 170 and 0 <= Y < 128: h[Y, X, :3] = C[c]; h[Y, X, 3] = 255
    W = Image.new('RGB', (170 * 4 * 2, 128 * 4 * 2), (92, 58, 72))
    for i, (n, im) in enumerate(out.items()): q = Image.fromarray(im); q.save(HERE + '/../art/%s.png' % n); W.paste(q.resize((680, 512), 0), (i % 2 * 680, i // 2 * 512), q.resize((680, 512), 0))
    W.save('/tmp/plots/vp.png')

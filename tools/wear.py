"""Which bit of each girl is top, legs and hair (assets/wear.bin), so the shops can dye one without touching the rest. Worked out from the models themselves:
every triangle goes down on its texture under the garment it belongs to, and inside that only the dyeable colour counts. Black hair stays black, skin stays
skin, trims stay trims. Run it again if a model changes.   usage: python3 tools/wear.py [preview folder]"""
import struct, sys, os
import numpy as np
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/assets/'
TOP, LEGS, HAIR = 1, 2, 3
def load(n):
    d = open(R + n + '.mdl', 'rb').read(); nt = struct.unpack('<I', d[4:8])[0]; p = 8; T = []; S = []
    for _ in range(nt): w, h = struct.unpack('<HH', d[p:p + 4]); T.append(np.frombuffer(d, 'u1', w * h * 4, p + 4).reshape(h, w, 4)); p += 4 + w * h * 4
    ns = struct.unpack('<I', d[p:p + 4])[0]; p += 4
    for _ in range(ns): t, k = struct.unpack('<iI', d[p:p + 8]); p += 8; uv = np.frombuffer(d, '<f4', k * 2, p).reshape(-1, 2); p += k * 8; ix = np.frombuffer(d, '<u2', k, p); p += k * 2; S.append((t, uv, ix))
    nv = struct.unpack('<I', d[p:p + 4])[0]; p += 4; V = np.frombuffer(d, '<f4', nv * 3, p).reshape(-1, 3); p += nv * 12; B = np.frombuffer(d, 'u1', nv * 4, p).reshape(-1, 4); p += nv * 8; nb = struct.unpack('<I', d[p:p + 4])[0]; p += 4; N = []
    for _ in range(nb): N.append(d[p:p + 16].split(b'\0')[0].decode()); p += 36
    return T, S, V, B, N
def hsv(T):
    c = T[..., :3].astype(float) / 255; mx = c.max(-1); mn = c.min(-1); d = mx - mn; r, g, b = c[..., 0], c[..., 1], c[..., 2]; dd = np.where(d < 1e-6, 1, d)
    h = np.where(mx == r, ((g - b) / dd) % 6, np.where(mx == g, (b - r) / dd + 2, (r - g) / dd + 4)) * 60; return np.where(d < 1e-6, 0, h), np.where(mx > 0, d / np.where(mx > 0, mx, 1), 0), mx
def cover(shape, uv, keep):   # every texel the triangles touch, and one more all round
    H, W = shape; m = np.zeros((H, W), bool)
    for a in range(0, len(uv), 3):
        if not keep(a): continue
        x = uv[a:a + 3, 0] * W; y = uv[a:a + 3, 1] * H; x0, x1, y0, y1 = int(np.floor(x.min())) - 1, int(np.ceil(x.max())) + 1, int(np.floor(y.min())) - 1, int(np.ceil(y.max())) + 1; gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + .5, np.arange(y0, y1 + 1) + .5)
        d = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2]); ok = np.ones(gx.shape, bool) if abs(d) < 1e-6 else None
        if ok is None:
            s = 1.5 / np.sqrt(abs(d) + 1); l0 = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / d; l1 = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / d; ok = (l0 > -s) & (l1 > -s) & (1 - l0 - l1 > -s)
        m[gy[ok].astype(int) % H, gx[ok].astype(int) % W] = True
    return m
yellow = lambda h, s, v: (h >= 18) & (h <= 72) & (s > .38) & (v > .22)
crimson = lambda h, s, v: ((h >= 312) | (h <= 16)) & (s > .38) & (v > .12)
navy = lambda h, s, v: ((h >= 195) & (h <= 268) & (s > .04) & (s < .6) & (v < .46)) | crimson(h, s, v)   # and the red that bled in from next door
plum = lambda h, s, v: (h >= 252) & (h <= 300) & (s > .33) & (v > .16)
lilac = lambda h, s, v: (h >= 235) & (h <= 300) & (s > .16) & (v > .42)
RULES = {'neato': [(8, TOP, yellow, None), (0, TOP, yellow, None), (5, LEGS, navy, ('foot', 'toe')), (3, HAIR, crimson, None), (4, HAIR, crimson, None)],
         'nyx': [(2, TOP, yellow, None), (2, LEGS, plum, (0.27, 0.765)), (5, HAIR, yellow, None), (6, HAIR, yellow, None), (7, HAIR, yellow, None)],
         'val': 'val_wear.png'}   # hers was sorted out when she was put together (tools/val.py): dress, gloves and heels, hair
out = b'SFW1' + bytes([len(RULES)])
for name, rules in RULES.items():
    T, S, V, B, N = load(name); lab = {}; full = {}
    if isinstance(rules, str):
        from PIL import Image
        lab[0] = np.asarray(Image.open(os.path.dirname(os.path.abspath(__file__)) + '/' + rules)).astype('u1'); rules = []
    for sub, what, col, notbones in rules:
        t, uv, ix = S[sub]; keep = lambda a, ix=ix, nb=notbones: not nb or ((all(nb[0] < V[i][1] < nb[1] for i in ix[a:a + 3]) and max(V[i][1] for i in ix[a:a + 3]) > 0.40) if isinstance(nb[0], float) else not all(N[B[i][0]].startswith(nb) for i in ix[a:a + 3])); m = cover(T[t].shape[:2], uv, keep) & col(*hsv(T[t])) & (T[t][..., 3] > 127); L = lab.setdefault(t, np.zeros(T[t].shape[:2], 'u1')); L[m & (L == 0)] = what
    # how bright the main colour of each is: that's the tone the dye lands on, and everything else is a shade of it
    ref = []
    for w in (TOP, LEGS, HAIR):
        l = np.concatenate([np.zeros(0)] + [(T[t][..., :3][L == w] @ np.array([.30, .59, .11])) for t, L in lab.items()]); ref.append(int(np.clip(np.percentile(l, 72), 1, 255)) if len(l) else 255); print(name, ('top', 'legs', 'hair')[w - 1], len(l), 'texels, main tone', ref[-1])
    out += bytes(ref) + bytes([len(lab)])
    for t, L in lab.items():
        f = L.ravel(); cut = np.flatnonzero(np.diff(f)) + 1; st = np.concatenate([[0], cut]); en = np.concatenate([cut, [len(f)]]); runs = []
        for a, b in zip(st, en):
            while a < b: k = min(65535, b - a); runs.append(struct.pack('<BH', f[a], k)); a += k
        out += struct.pack('<BHHI', t, L.shape[1], L.shape[0], len(runs)) + b''.join(runs)
    if len(sys.argv) > 1:
        from PIL import Image
        C = np.array([[60, 60, 60], [255, 220, 0], [0, 120, 255], [255, 0, 120]], 'u1')
        for t, L in lab.items(): Image.fromarray(np.hstack([T[t][..., :3] * (T[t][..., 3:] > 127), C[L]])).save(f'{sys.argv[1]}/wear_{name}_{t}.png')
open(R + 'wear.bin', 'wb').write(out); print('wear.bin', len(out))

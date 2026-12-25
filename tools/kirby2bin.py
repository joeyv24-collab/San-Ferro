# kirby2bin.py <kirby_mesh.json> <kirby256.png> <FX_Kirby_eyes.png> <out.bin> : the cat, ready to load. Everything in (her left, forward, up)
import json, struct, sys, numpy as np
from PIL import Image
B = ['root','hips','spine','chest','neck','head','bell','earL','earR','tail1','tail2','tail3','tail4','tail5','tail6','fuL','flL','fpL','htL','hsL','hmL','hpL','fuR','flR','fpR','htR','hsR','hmR','hpR']
D = json.load(open(sys.argv[1])); P = []; W = []; C = []; cid = {}; tri = {'base': [], 'eyes': [], 'ink': []}
for part, d in D.items():
    o = len(P); P += d['v']; W += d['w']
    for f, uv in zip(d['f'], d['uv']):
        c = []
        for i, q in zip(f, uv):
            k = (o + i, round(q[0], 5), round(1 - q[1], 5)); c.append(cid.setdefault(k, len(cid)))
        for k in range(1, len(f) - 1):
            (tri['eyes'] if part == 'eyes' else tri['base']).append((c[0], c[k], c[k + 1]))
            if part not in ('eyes', 'whiskers'): tri['ink'].append((o + f[0], o + f[k], o + f[k + 1]))
C = sorted(cid, key=cid.get); P = np.array(P); N = np.zeros_like(P); weld = {}
G = lambda v: np.array((v[0], v[2], v[1]))   # the way round the game has it, so outside is outside
for t in tri['ink']:
    a, b, c = (G(P[i]) for i in t); n = np.cross(b - a, c - a); n = n / (np.linalg.norm(n) + 1e-9)
    for i in t: weld.setdefault(tuple(np.round(P[i], 4)), []).append(n)
for i in range(len(P)):   # one push per point, seams included, so the outline doesn't come apart
    u = []
    for n in weld.get(tuple(np.round(P[i], 4)), []):
        if all(n @ m < .97 for m in u): u.append(n)
    if u: s = sum(u); l = np.linalg.norm(s); N[i] = G(s / l) if l > .15 else G(u[0])
out = b'KIR1' + struct.pack('<6H', len(P), len(C), len(tri['base']), len(tri['eyes']), len(tri['ink']), 0)
for p, n, w in zip(P, N, W):
    t = sum(w.values()); w = sorted(((v / t, B.index(k)) for k, v in w.items()), reverse=True)[:2]; w += [(0, 0)] * (2 - len(w)); a = round(w[0][0] * 255)
    out += struct.pack('<6f4B', *p, *n, w[0][1], w[1][1], a, 255 - a)
for i, u, v in C: out += struct.pack('<Hff', i, u, v)
for k in ('base', 'eyes', 'ink'):
    for t in tri[k]: out += struct.pack('<3H', *t)
for f in sys.argv[2:4]: im = Image.open(f).convert('RGBA'); out += struct.pack('<2H', *im.size) + im.tobytes()
open(sys.argv[4], 'wb').write(out); print('kirby', len(P), 'points', len(C), 'corners', {k: len(v) for k, v in tri.items()}, len(out), 'bytes')

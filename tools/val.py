"""Val: takes a finished, rigged FBX that came as dozens of little pieces with a picture each (the Tripo kind, Mixamo bones) and makes one light body with one
picture out of it, on the same bones as the other two. The movements that are written as code are solved for her; the rest she borrows when the game loads.
usage: python3 tools/val.py folder_with_fbx_and_pictures assets/val.mdl [triangles] [debug folder]"""
import sys, os, math, glob, heapq, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np; from PIL import Image; from scipy.spatial import cKDTree
import fbxread, clips
from clips import ORDER, PARENT, m2q
SRC, OUT = sys.argv[1], sys.argv[2]; WANT = int(sys.argv[3]) if len(sys.argv) > 3 else 3300; DBG = sys.argv[4] if len(sys.argv) > 4 else None; HEIGHT = 1.75; AW, AH = 1024, 512
HAIR, FACE, EYES = {0, 1, 2, 23, 27, 48, 58, 61}, {5, 33, 34, 55, 56}, {41, 42}; LEG = {3, 4}; SKIRT = {12, 15, 18, 31, 32, 35, 38, 39, 43, 45, 46}; GLOVE = {7, 11, 13, 16, 17, 20, 21, 24, 36, 37, 40, 44, 49, 51, 52, 53, 54, 57, 60}
smooth = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
# ---- read it
def read():
    R = fbxread.read(glob.glob(SRC + '/*.fbx')[0]); R = R[0] if isinstance(R, tuple) else R; O = R.find('Objects'); ids = {o.props[0]: o for o in O.children}; down = {}; parts = []; heads = {}
    for c in R.find('Connections').children: down.setdefault(c.props[2], []).append(c.props[1])
    kid = lambda i, n: [ids[k] for k in down.get(i, []) if k in ids and ids[k].name == n]
    for m in O.findall('Model'):
        if m.props[2] != 'Mesh': continue
        g = kid(m.props[0], 'Geometry')[0]; V = np.array(g.find('Vertices').props[0]).reshape(-1, 3); q = {p.props[0]: np.array(p.props[4:7], float) for p in m.find('Properties70').children if p.props[0].startswith('Lcl')}
        a = math.radians(q.get('Lcl Rotation', np.zeros(3))[0]); c, s = math.cos(a), math.sin(a); V = V * q.get('Lcl Scaling', np.ones(3)); V = np.stack([V[:, 0], V[:, 1] * c - V[:, 2] * s, V[:, 1] * s + V[:, 2] * c], 1) + q.get('Lcl Translation', np.zeros(3))
        L = g.find('LayerElementUV'); uv = np.array(L.find('UV').props[0]).reshape(-1, 2); ui = L.find('UVIndex').props[0]; T, U, poly = [], [], []
        for k, i in enumerate(g.find('PolygonVertexIndex').props[0]):
            poly.append((i if i >= 0 else ~i, ui[k]))
            if i < 0:
                for z in range(1, len(poly) - 1): T.append([poly[0][0], poly[z][0], poly[z + 1][0]]); U.append([poly[0][1], poly[z][1], poly[z + 1][1]])
                poly = []
        tex = os.path.basename(str(kid(kid(m.props[0], 'Material')[0].props[0], 'Texture')[0].find('RelativeFilename').props[0]).replace('\\', '/')); skin = {}
        for d in kid(g.props[0], 'Deformer'):
            for cl in kid(d.props[0], 'Deformer'):
                b = kid(cl.props[0], 'Model')
                if not b: continue
                n = b[0].props[1].split('\x00')[0].split(':')[-1]; heads[n] = np.array(cl.find('TransformLink').props[0]).reshape(4, 4).T[:3, 3]
                if cl.find('Indexes'): w = np.zeros(len(V)); w[np.array(cl.find('Indexes').props[0])] = np.array(cl.find('Weights').props[0]); skin[n] = w
        parts.append(dict(n=int(tex.split('_part_')[1].split('_')[0]), im=np.asarray(Image.open(SRC + '/' + tex).convert('RGB')).astype(np.float32), V=V, T=np.array(T), U=uv[np.array(U)], skin=skin))
    return sorted(parts, key=lambda p: p['n']), heads
P, H = read(); SIDE = {'L': 'Left', 'R': 'Right'}; to = {'Hips': 'spine', 'Spine': 'spine.001', 'Spine1': 'spine.002', 'Spine2': 'spine.003', 'Neck': 'spine.004', 'Head': 'spine.006', 'HeadTop_End': 'spine.006'}
for s, S in SIDE.items(): to.update({S + 'Shoulder': 'shoulder.' + s, S + 'Arm': 'upper_arm.' + s, S + 'ForeArm': 'forearm.' + s, S + 'Hand': 'hand.' + s, S + 'UpLeg': 'thigh.' + s, S + 'Leg': 'shin.' + s, S + 'Foot': 'foot.' + s, S + 'ToeBase': 'toe.' + s, S + 'Toe_End': 'toe.' + s})
to.update({n: 'hand.' + ('L' if n.startswith('Left') else 'R') for n in H if 'Hand' in n})
NAMES = [n for n in ORDER if n not in ('eye.l', 'eye.r', 'pelvis.L', 'pelvis.R')]; IX = {n: i for i, n in enumerate(NAMES)}
# ---- one body: corners in the same place are the same corner
allV = np.concatenate([p['V'] for p in P]); _, first, inv = np.unique(np.round(allV * 2e4).astype(int), axis=0, return_index=True, return_inverse=True); inv = inv.ravel(); V = allV[first].copy(); nv = len(V)
fing = sorted(n for n in H if 'Hand' in n and n[-1].isdigit()); W = np.zeros((nv, len(NAMES))); FW = {n: np.zeros(nv) for n in fing}; cnt = np.zeros(nv); T, TP, TU = [], [], []; off = 0
for p in P:
    ix = inv[off:off + len(p['V'])]; off += len(p['V']); np.add.at(cnt, ix, 1)
    for n, w in p['skin'].items():
        if n in to: np.add.at(W, (ix, IX[to[n]]), w)
        if n in FW: np.add.at(FW[n], ix, w)
    T.append(ix[p['T']]); TP += [p['n']] * len(p['T']); TU.append(p['U'])
W /= cnt[:, None]; FW = {n: w / cnt for n, w in FW.items()}; T = np.concatenate(T); TP = np.array(TP); TU = np.concatenate(TU); ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); T, TP, TU = T[ok], TP[ok], TU[ok]
# ---- what nobody can ever see goes (the inside of the dress, the back of the face under the hair)
def raster(V, T, yaw, pitch, S=640):
    cy, sy, cp, sp = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch); x = V[:, 0] * cy + V[:, 2] * sy; z = -V[:, 0] * sy + V[:, 2] * cy; y = V[:, 1] - 0.5; yy = y * cp - z * sp; zz = y * sp + z * cp; X = (x + 0.56) * S / 1.12; Y = (0.56 - yy) * S / 1.12; zb = np.full((S, S), -9.0); idb = np.full((S, S), -1)
    for t, (a, b, c) in enumerate(T):
        xs, ys, zs = X[[a, b, c]], Y[[a, b, c]], zz[[a, b, c]]; D = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2])
        if abs(D) < 1e-9: continue
        x0, x1, y0, y1 = int(max(0, xs.min())), int(min(S - 1, xs.max() + 1)), int(max(0, ys.min())), int(min(S - 1, ys.max() + 1)); gx, gy = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1)); l0 = ((ys[1] - ys[2]) * (gx - xs[2]) + (xs[2] - xs[1]) * (gy - ys[2])) / D; l1 = ((ys[2] - ys[0]) * (gx - xs[2]) + (xs[0] - xs[2]) * (gy - ys[2])) / D; l2 = 1 - l0 - l1
        m = (l0 >= 0) & (l1 >= 0) & (l2 >= 0); d = l0 * zs[0] + l1 * zs[1] + l2 * zs[2]; s = zb[y0:y1 + 1, x0:x1 + 1]; m &= d > s; s[m] = d[m]; idb[y0:y1 + 1, x0:x1 + 1][m] = t
    return idb
cache = '/tmp/val/seen.npy'
if os.path.exists(cache) and len(np.load(cache)) == len(T): seen = np.load(cache)
else:
    seen = np.zeros(len(T), int)
    for pitch in (-1.2, -0.6, 0, 0.6, 1.3):
        for k in range(10): i = raster(V, T, k * math.pi / 5 + pitch, pitch); u, c = np.unique(i[i >= 0], return_counts=True); seen[u] += c
    os.makedirs('/tmp/val', exist_ok=True); np.save(cache, seen)
keep = (seen > 2) | np.isin(TP, list(LEG | EYES | FACE)); print('seen', keep.sum(), 'of', len(T)); T, TP, TU = T[keep], TP[keep], TU[keep]
# ---- colour samples off the original, to paint the light one with
S3, SC, SL = [], [], []; part = {p['n']: p for p in P}; rng = np.random.default_rng(4)
LABEL = lambda n: 1 if n in HAIR else 2 if n in EYES | FACE else 3 if n in LEG else 4 if n in GLOVE else 0
TL = np.array([LABEL(n) for n in TP])
for t in range(len(T)):
    a, b, c = V[T[t]]; ar = np.linalg.norm(np.cross(b - a, c - a)) / 2; n = max(6, int(ar / (0.00075 if TL[t] != 2 else 0.00040) ** 2)); u = rng.random((n, 2)); f = u.sum(1) > 1; u[f] = 1 - u[f]; l = np.c_[1 - u.sum(1), u]; S3.append(l @ np.array([a, b, c])); uv = l @ TU[t]; im = part[TP[t]]['im']; h, w = im.shape[:2]
    x = np.clip(uv[:, 0] * w - .5, 0, w - 1.001); y = np.clip((1 - uv[:, 1]) * h - .5, 0, h - 1.001); xi, yi = x.astype(int), y.astype(int); fx, fy = (x - xi)[:, None], (y - yi)[:, None]; SC.append((im[yi, xi] * (1 - fx) + im[yi, np.minimum(xi + 1, w - 1)] * fx) * (1 - fy) + (im[np.minimum(yi + 1, h - 1), xi] * (1 - fx) + im[np.minimum(yi + 1, h - 1), np.minimum(xi + 1, w - 1)] * fx) * fy); SL.append(np.full(n, TL[t]))
S3, SC, SL = np.concatenate(S3), np.concatenate(SC), np.concatenate(SL); print('samples', len(S3))
# ---- lighter: fold away the edges that matter least (quadric error), keeping the face, the outline of each part and the open edges
def lighten(V, T, L, W, want):
    V = V.copy(); T = T.copy(); n = len(V); Q = np.zeros((n, 4, 4)); N = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); A = np.linalg.norm(N, axis=1); N = N / np.maximum(A, 1e-12)[:, None]; care = np.where(L == 2, 14.0, np.where(L == 1, 1.3, np.where(L == 4, 0.9, 1.0)))
    for t in range(len(T)): p = np.r_[N[t], -N[t] @ V[T[t, 0]]]; K = np.outer(p, p) * (A[t] * care[t] + 1e-9); Q[T[t]] += K
    ed = {}
    for t, tr in enumerate(T):
        for i in range(3): ed.setdefault(tuple(sorted((tr[i], tr[(i + 1) % 3]))), []).append(t)
    for (a, b), ts in ed.items():
        if len(ts) == 1 or len(set(L[ts])) > 1:
            for t in ts[:2]: e = V[b] - V[a]; m = np.cross(e, N[t]); l = np.linalg.norm(m)
            if l > 1e-12: m /= l; p = np.r_[m, -m @ V[a]]; K = np.outer(p, p) * (e @ e) * (3.0 if len(ts) == 1 else 6.0); Q[a] += K; Q[b] += K
    at = [set() for _ in range(n)]; alive = np.ones(len(T), bool); ver = np.zeros(n, int); dead = np.zeros(n, bool)
    for t, tr in enumerate(T):
        for v in tr: at[v].add(t)
    def cost(a, b):
        M = Q[a] + Q[b]; best = None; c = [V[a], V[b], (V[a] + V[b]) / 2]
        try: x = np.linalg.solve(M[:3, :3] + np.eye(3) * 1e-9, -M[:3, 3] + 1e-9 * c[2]); c += [x] if np.linalg.norm(x - c[2]) < 1.2 * np.linalg.norm(V[a] - V[b]) else []
        except np.linalg.LinAlgError: pass
        for x in c:
            h = np.r_[x, 1]; e = h @ M @ h
            if best is None or e < best[0]: best = (e, x)
        return best[0] + 2e-8 * np.sum((V[a] - V[b]) ** 2) , best[1]
    heap = []
    for a, b in ed: e, x = cost(a, b); heapq.heappush(heap, (e, a, b, 0, 0, tuple(x)))
    left = len(T)
    while left > want and heap:
        e, a, b, va, vb, x = heapq.heappop(heap)
        if dead[a] or dead[b] or ver[a] != va or ver[b] != vb: continue
        x = np.array(x); both = at[a] & at[b]; na = {v for t in at[a] for v in T[t]} - {a, b}; nb = {v for t in at[b] for v in T[t]} - {a, b}
        if len(na & nb) > len(both) or not both: continue
        bad = False
        for v in (a, b):
            for t in at[v] - both:
                p = V[T[t]]; q = np.where((T[t] == v)[:, None], x, p); n0 = np.cross(p[1] - p[0], p[2] - p[0]); n1 = np.cross(q[1] - q[0], q[2] - q[0]); l0, l1 = np.linalg.norm(n0), np.linalg.norm(n1)
                if l1 < 1e-9 or n0 @ n1 < 0.35 * l0 * l1: bad = True; break
            if bad: break
        if bad: continue
        f = np.clip((x - V[a]) @ (V[b] - V[a]) / max(1e-12, np.sum((V[b] - V[a]) ** 2)), 0, 1); W[a] = W[a] * (1 - f) + W[b] * f; V[a] = x; Q[a] += Q[b]; dead[b] = True; ver[a] += 1
        for t in both:
            alive[t] = False; left -= 1
            for v in T[t]: at[v].discard(t)
        for t in list(at[b]): T[t][T[t] == b] = a; at[a].add(t)
        for v in {v for t in at[a] for v in T[t]} - {a}: e, y = cost(a, v); heapq.heappush(heap, (e, a, v, ver[a], ver[v], tuple(y)))
    used = np.unique(T[alive]); new = np.full(n, -1); new[used] = np.arange(len(used)); return V[used], new[T[alive]], L[alive], W[used]
ALLW = np.c_[W, np.stack([FW[n] for n in fing], 1)]; V, T, TL, ALLW = lighten(V, T, TL, ALLW, WANT); W, FW = ALLW[:, :len(NAMES)].copy(), {n: ALLW[:, len(NAMES) + i] for i, n in enumerate(fing)}; print('light', len(T), 'triangles', len(V), 'points'); nv = len(V)
V0 = V.copy()   # where the paint is looked up
# ---- hands: a loose curl instead of a flat board, so they close round things
def rotz(d): a = math.radians(d); return np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1]])
for s, S in SIDE.items():
    sg = -1 if s == 'L' else 1
    for f in ('Index', 'Middle', 'Ring', 'Pinky'):
        js = [f'{S}Hand{f}{i}' for i in (1, 2, 3, 4) if f'{S}Hand{f}{i}' in H]; M = np.eye(4); G = {}
        for i, j in enumerate(js): R = np.eye(4); R[:3, :3] = rotz(sg * (38, 46, 30, 0)[i]); A = np.eye(4); A[:3, 3] = H[j]; B = np.eye(4); B[:3, 3] = -H[j]; M = M @ A @ R @ B; G[j] = M
        tot = sum(FW[j] for j in js if j in FW); acc = np.zeros((nv, 3)); Vh = np.c_[V, np.ones(nv)]
        for j in js:
            if j in FW: acc += (Vh @ G[j].T)[:, :3] * FW[j][:, None]
        V = acc + V * (1 - tot)[:, None]
# ---- weights: the joints as they came, but the skirt hangs between both legs, the hair belongs to the head and the big joints roll over two bones
K = lambda n: IX[n]; head = np.zeros(nv, bool); skirt = np.zeros(nv, bool); leg = np.zeros(nv, bool); lab = np.zeros((nv, 5), int)
for t in range(len(T)):
    for v in T[t]: lab[v, TL[t]] += 1
own = lab.argmax(1); hair = (own == 1); x, y, z = V[:, 0], V[:, 1], V[:, 2]
skirt = (own == 0) & (y < 0.62) & (np.abs(x) < 0.16); k = smooth(-0.055, 0.055, x - 0.002); hip = smooth(0.50, 0.615, y); kn = (1 - smooth(0.27, 0.40, y)) * 0.86; Z = np.zeros_like(W)
for s, m in (('L', k), ('R', 1 - k)): Z[:, K('thigh.' + s)] = m * (1 - hip) * (1 - kn); Z[:, K('shin.' + s)] = m * (1 - hip) * kn
Z[:, K('spine')] = hip * (1 - smooth(0.585, 0.65, y)); Z[:, K('spine.001')] = hip * smooth(0.585, 0.65, y); W[skirt] = Z[skirt]; top = (own == 0) & ~skirt & (y < 0.66) & (np.abs(x) < 0.16); q = smooth(0.62, 0.66, y)[:, None]; W[top] = (W * q + Z * (1 - q))[top]
W[hair] = 0; W[hair, K('spine.006')] = 1; face = own == 2; W[face] = W[face] * 0.0; W[face, K('spine.006')] = 1
W /= np.maximum(W.sum(1, keepdims=True), 1e-9); heads = {}
ctr = np.array([(V[:, 0].min() + V[:, 0].max()) / 2, V[:, 1].min(), (V[:, 2].min() + V[:, 2].max()) / 2]); ctr[0] = H['Hips'][0]; ctr[2] = (H['LeftFoot'][2] + H['LeftToeBase'][2]) / 2 * 0.5; sc = HEIGHT / (V[:, 1].max() - V[:, 1].min()); norm = lambda p: (p - ctr) * sc
for n, b in to.items():
    if n in H and n not in ('HeadTop_End', 'LeftToe_End', 'RightToe_End') and (b.startswith('hand') is False or n.endswith('Hand')): heads[b] = norm(H[n])
heads['spine.005'] = (heads['spine.004'] + heads['spine.006']) / 2
# long limbs are two bones each, like the others': the far half turns with the next joint
for s in 'LR':
    for a, b in (('upper_arm.', 'forearm.'), ('forearm.', 'hand.'), ('thigh.', 'shin.'), ('shin.', 'foot.')):
        m = a + s + '.001'; heads[m] = (heads[a + s] + heads[b + s]) / 2; d = heads[b + s] - heads[a + s]; f = smooth(0.35, 0.65, ((norm(V) - heads[a + s]) @ d) / (d @ d)); w = W[:, K(a + s)].copy(); W[:, K(m)] += w * f; W[:, K(a + s)] = w * (1 - f)
V = norm(V); V0n = norm(V0)
# ---- charts: patches that lie nearly flat, each laid down at its own size
N = np.cross(V0n[T[:, 1]] - V0n[T[:, 0]], V0n[T[:, 2]] - V0n[T[:, 0]]); A = np.linalg.norm(N, axis=1) / 2; N /= np.maximum(2 * A, 1e-12)[:, None]; E = {}
for t, tr in enumerate(T):
    for i in range(3): E.setdefault(tuple(sorted((tr[i], tr[(i + 1) % 3]))), []).append(t)
nb = [[] for _ in T]
for ts in E.values():
    if len(ts) == 2 and TL[ts[0]] == TL[ts[1]]: nb[ts[0]].append(ts[1]); nb[ts[1]].append(ts[0])
chart = np.full(len(T), -1); charts = []
def overlap(tris):   # laid flat, does it run over itself?
    return False
for seed in np.argsort(-A):
    if chart[seed] >= 0: continue
    c = len(charts); mem = [seed]; chart[seed] = c; mean = N[seed] * A[seed]; i = 0; hp = [(0.0, seed)]
    while hp:
        _, t = heapq.heappop(hp)
        for u in nb[t]:
            if chart[u] < 0 and N[u] @ mean > (0.62 if TL[u] != 2 else 0.30) * np.linalg.norm(mean) and N[u] @ N[seed] > (0.45 if TL[u] != 2 else 0.1): chart[u] = c; mem.append(u); mean = mean + N[u] * A[u]; heapq.heappush(hp, (-(N[u] @ N[seed]), u))
    charts.append((mem, mean / np.linalg.norm(mean)))
print('charts', len(charts)); DENS = {0: 1.0, 1: 0.95, 2: 2.5, 3: 0.95, 4: 0.72}
def lay(k):
    out = []
    for mem, n in charts:
        mem = np.array(mem); up = np.array([0, 1.0, 0]) if abs(n[1]) < 0.9 else np.array([0, 0, 1.0]); r = np.cross(up, n); r /= np.linalg.norm(r); u = np.cross(n, r); vs = np.unique(T[mem]); p = np.c_[V0n[vs] @ r, -(V0n[vs] @ u)]; best = None
        for a in np.arange(0, 90, 7.5):
            c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); q = p @ np.array([[c, s], [-s, c]]); e = np.ptp(q, axis=0)
            if best is None or e[0] * e[1] < best[0] - 1e-12: best = (e[0] * e[1], q)
        q = best[1] - best[1].min(0); d = k * DENS[TL[mem[0]]]; q = q * d; q = q if q[:, 0].max() >= q[:, 1].max() else q[:, ::-1]; out.append((vs, q))
    return out
def pack(L, pad=3):   # skyline
    sky = [(0, 0, AW)]; pos = [None] * len(L)
    for i in sorted(range(len(L)), key=lambda i: -L[i][1][:, 1].max() * 1000 - L[i][1][:, 0].max()):
        w, h = int(np.ceil(L[i][1][:, 0].max())) + pad * 2, int(np.ceil(L[i][1][:, 1].max())) + pad * 2; best = None
        for turn in (0, 1):
            ww, hh = (h, w) if turn else (w, h)
            for j, (sx, sy, sw) in enumerate(sky):
                if sx + ww > AW: continue
                yy = 0; rem = ww; jj = j
                while rem > 0: yy = max(yy, sky[jj][1]); rem -= sky[jj][2]; jj += 1
                if yy + hh <= AH and (best is None or yy + hh < best[0]): best = (yy + hh, sx, yy, ww, hh, turn)
        if best is None: return None
        _, sx, yy, ww, hh, turn = best; pos[i] = (sx + pad, yy + pad, turn); new = []
        for a, b, c in sky:
            if a + c <= sx or a >= sx + ww: new.append((a, b, c)); continue
            if a < sx: new.append((a, b, sx - a))
            if a + c > sx + ww: new.append((sx + ww, b, a + c - sx - ww))
        new.append((sx, yy + hh, ww)); new.sort(); sky = []
        for s in new:
            if sky and sky[-1][1] == s[1]: sky[-1] = (sky[-1][0], s[1], sky[-1][2] + s[2])
            else: sky.append(s)
    return pos
lo, hi = 50, 900
for _ in range(13):
    mid = (lo + hi) / 2; L = lay(mid)
    if pack(L): lo = mid
    else: hi = mid
L = lay(lo); pos = pack(L); print('texels per metre %.0f' % lo); UV = np.zeros((len(T), 3, 2))
for c, ((mem, n), (vs, q), (px, py, turn)) in enumerate(zip(charts, L, pos)):
    q = (q[:, ::-1] if turn else q) + [px, py]; at = {v: i for i, v in enumerate(vs)}
    for t in mem: UV[t] = q[[at[v] for v in T[t]]]
# ---- paint: every texel looks up what was there on the original
img = np.zeros((AH, AW, 3)); where = np.zeros((AH, AW, 3)); got = np.zeros((AH, AW), bool); tid = np.full((AH, AW), -1); tag = np.zeros((AH, AW), int); S3n = norm(S3); trees = {l: (cKDTree(S3n[SL == l]), SC[SL == l]) for l in range(5)}; px = {l: ([], [], [], []) for l in range(5)}
for grow in (0.0, 0.9):
    for t in range(len(T)):
        u = UV[t]; x0, x1, y0, y1 = int(u[:, 0].min()) - 2, int(u[:, 0].max()) + 3, int(u[:, 1].min()) - 2, int(u[:, 1].max()) + 3; x0, y0 = max(0, x0), max(0, y0); gx, gy = np.meshgrid(np.arange(x0, min(AW, x1)), np.arange(y0, min(AH, y1))); X, Y = gx + .5, gy + .5; D = (u[1, 1] - u[2, 1]) * (u[0, 0] - u[2, 0]) + (u[2, 0] - u[1, 0]) * (u[0, 1] - u[2, 1])
        if abs(D) < 1e-9: continue
        l0 = ((u[1, 1] - u[2, 1]) * (X - u[2, 0]) + (u[2, 0] - u[1, 0]) * (Y - u[2, 1])) / D; l1 = ((u[2, 1] - u[0, 1]) * (X - u[2, 0]) + (u[0, 0] - u[2, 0]) * (Y - u[2, 1])) / D; l2 = 1 - l0 - l1; h = [abs(D) / max(1e-9, np.linalg.norm(u[(i + 1) % 3] - u[(i + 2) % 3])) for i in range(3)]; m = (l0 * h[0] >= -grow) & (l1 * h[1] >= -grow) & (l2 * h[2] >= -grow) & ~got[gy, gx]
        if not m.any(): continue
        b = np.clip(np.stack([l0[m], l1[m], l2[m]], 1), 0, 1); b /= b.sum(1, keepdims=True); got[gy[m], gx[m]] = True; tag[gy[m], gx[m]] = TL[t] + 1; q = px[TL[t]]; q[0].append(gy[m]); q[1].append(gx[m]); q[2].append(b @ V0n[T[t]])
for l, q in px.items():
    if not q[0]: continue
    yy, xx, pp = np.concatenate(q[0]), np.concatenate(q[1]), np.concatenate(q[2]); tr, col = trees[l]; d, i = tr.query(pp, k=4); w = 1 / (d + 2e-4) ** 2; where[yy, xx] = pp; img[yy, xx] = (col[i] * w[..., None]).sum(1) / w.sum(1)[:, None]
# ---- her colours: near-black vanishes on a night street, so what's black on her leans to violet and comes up a little. Skin, eyes and lips as they came
c = img / 255; lum = c @ np.array([.30, .59, .11]); sat = (c.max(-1) - c.min(-1)); cloth = (c[..., 0] - c[..., 2] < 0.05) & (lum < 0.55) & ~((tag == 3) & (c[..., 2] - c[..., 0] > 0.12)); cl = np.clip((0.05 - (c[..., 0] - c[..., 2])) / 0.05, 0, 1) * np.clip((0.55 - lum) / 0.12, 0, 1); dark = np.clip(lum / 0.17, 0, 1)
def ramp(l, stops): xs = [s[0] for s in stops]; return np.stack([np.interp(l, xs, [s[1][i] / 255 for s in stops]) for i in range(3)], -1)
dress = ramp(lum, [(0, (14, 8, 26)), (.05, (44, 26, 76)), (.10, (88, 52, 146)), (.15, (122, 76, 192)), (.21, (152, 104, 220)), (.32, (186, 146, 240)), (.55, (222, 198, 250))]); hairc = ramp(lum, [(0, (7, 6, 12)), (.07, (17, 14, 26)), (.135, (31, 25, 46)), (.18, (70, 54, 108)), (.25, (142, 112, 208)), (.45, (204, 180, 246))]); glove = ramp(lum, [(0, (8, 6, 14)), (.07, (22, 16, 34)), (.13, (42, 31, 64)), (.22, (84, 64, 126)), (.5, (160, 134, 210))])
tips = (tag == 1) & (where[..., 1] > 0.787 * HEIGHT) & (np.abs(where[..., 0]) < 0.075 * HEIGHT); tag[tips & (cl > .2)] = 2   # the ends of her fringe are painted on her front
skin = (tag == 1) & (cl < 0.05) & (lum > 0.62) & (where[..., 1] < 0.822 * HEIGHT); flat = np.median(c[skin], 0); c[skin] = ((c * 0.07 + flat * 0.93 * np.clip(lum / (flat @ np.array([.30, .59, .11])), 0.95, 1.0)[..., None]))[skin]   # her shoulders, evenly lit: the painted-in shine only looked like smudges
for l, r in ((1, dress), (2, hairc), (4, glove), (5, glove)): m = (tag == l); img[m] = (255 * (c * (1 - cl[..., None]) + r * cl[..., None]))[m]
for _ in range(4):   # bleed the edges outwards
    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)): s = np.roll(got, (dy, dx), (0, 1)); m = s & ~got; img[m] = np.roll(img, (dy, dx), (0, 1))[m]; got |= m
img[~got] = (40, 30, 62); tex = Image.fromarray(np.clip(img, 0, 255).astype('u1')).convert('RGBA')
# ---- who wears what, for the shops (wear.py reads it)
TAG = Image.fromarray(np.where((cl > 0.35) & (tag > 0), np.array([0, 1, 3, 0, 2, 2])[tag], 0).astype('u1'), 'P'); TAG.putpalette([60, 60, 60, 255, 220, 0, 0, 120, 255, 255, 0, 120]); TAG.save(os.path.dirname(os.path.abspath(__file__)) + '/val_wear.png')   # 1 dress, 2 gloves and heels, 3 hair
# ---- write it
order = np.argsort(-W, 1)[:, :4]; w4 = np.take_along_axis(W, order, 1); w4[w4 < 0.02] = 0; w4 /= w4.sum(1, keepdims=True); q = np.floor(w4 * 255).astype(int); q[:, 0] += 255 - q.sum(1); VB = np.where(q > 0, order, 0); VW = q; main = np.array([NAMES[b] for b in VB[:, 0]]); soles, body = {}, {}
for s in 'LR': m = np.isin(main, ['foot.' + s, 'toe.' + s]); p = V[m]; soles[s] = p[p[:, 1] < p[:, 1].min() + 0.035 * HEIGHT] - heads['foot.' + s]
for n in NAMES:
    if n.startswith(('spine', 'thigh', 'shin', 'foot', 'hand', 'forearm')):
        p = V[(main == n) & (VW[:, 0] > 110)]
        if n == 'spine.006': p = p[np.linalg.norm(p - (heads[n] + np.array([0, 0.09, 0.02])), axis=1) < 0.13]
        elif len(p): p = p[np.linalg.norm(p[:, [0, 2]] - heads[n][[0, 2]], axis=1) < 0.17]
        if len(p): body[n] = p[::max(1, len(p) // 24)]
for n in ORDER: heads.setdefault(n, None)
for n in ORDER:
    if heads[n] is None: heads[n] = heads[PARENT[n]]
sk = clips.Skel(heads, soles); print('leg %.3f arm %.3f hip %.3f' % (sk.L, sk.A, sk.hipY)); made = clips.build(sk, body); uv = UV.reshape(-1, 2) / [AW, AH]
with open(OUT, 'wb') as o:
    o.write(b'SFM4' + struct.pack('<I', 1)); o.write(struct.pack('<HH', *tex.size)); o.write(tex.tobytes()); o.write(struct.pack('<I', 1)); o.write(struct.pack('<iI', 0, len(T) * 3)); o.write(uv.astype('<f4').tobytes()); o.write(T.reshape(-1).astype('<u2').tobytes())
    o.write(struct.pack('<I', len(V))); o.write(V.astype('<f4').tobytes()); o.write(VB.astype('u1').tobytes()); o.write(VW.astype('u1').tobytes()); o.write(struct.pack('<I', len(NAMES)))
    for n in NAMES: pa = PARENT[n]; o.write(n.encode()[:15].ljust(16, b'\0')); o.write(struct.pack('<if3f', IX[pa] if pa else -1, clips.upper_mask(n), *heads[n]))
    o.write(struct.pack('<I', len(made)))
    for name, loop, fps, stride, frames in made:
        o.write(name.encode()[:15].ljust(16, b'\0')); o.write(struct.pack('<HHff', len(frames), int(loop), fps, stride))
        for fr in frames:
            for n in NAMES: r, p = fr[n]; pa = PARENT[n]; of = p - heads[n] if not pa else fr[pa][0].T @ (p - fr[pa][1]) - (heads[n] - heads[pa]); o.write(np.round(m2q(r) * 32767).astype('<i2').tobytes()); o.write(np.clip(np.round(of * 8192), -32767, 32767).astype('<i2').tobytes())
    o.write(b'FACE' + struct.pack('<I', 0))
print('wrote', OUT, os.path.getsize(OUT), len(V), 'points', len(made), 'movements')
if DBG: tex.save(DBG + '/val_tex.png')

#!/usr/bin/env python3
"""Convert a rigged binary FBX (Blender export) into San Ferro's .mdl format.

Bakes chosen animations into per-frame vertex positions (vertex animation),
so the Vita only has to blend between frames - no skinning at runtime.

usage: fbx2mdl.py model.fbx texture_dir out.mdl --height 1.75 \
         --anim Idle=Neato_Idle:8 --anim Walk=Neato_Walk:15
"""
import sys, struct, os, math, argparse
import numpy as np
from PIL import Image
import fbxread

TICKS = 46186158000.0

def euler(deg):
    x, y, z = [math.radians(a) for a in deg]
    cx, sx, cy, sy, cz, sz = math.cos(x), math.sin(x), math.cos(y), math.sin(y), math.cos(z), math.sin(z)
    Rx = np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]])
    Ry = np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])
    Rz = np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])
    return Rz @ Ry @ Rx

def trs(t, r, s):
    M = np.eye(4)
    M[:3,:3] = euler(r) @ np.diag(s)
    M[:3,3] = t
    return M

def clean(n): return n.split('\x00')[0]

def props70(node):
    out = {}
    p = node.find('Properties70')
    if p:
        for c in p.children: out[c.props[0]] = c.props[4:]
    return out

def write_skel(a, texs, subs, models, stacks, stack_curves, glob, cache, pose):
    import clips
    from clips import ORDER, PARENT, m2q
    ref = np.concatenate(pose(None, 0.0)); lo, hi = ref.min(0), ref.max(0); sc = a.height / (hi[1] - lo[1])   # same framing as the baked format
    ctr = np.array([(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2]); norm = lambda p: (p - ctr) * sc
    bid = {}; TLs = {}
    for m, o in models.items():
        n = clean(o.props[1])
        if n.startswith('DEF-') and n[4:] in PARENT: bid[m] = n[4:]
    for s in subs:
        for bn, off, ix, w in s['skin']:
            if bn in bid and bid[bn] not in TLs: TLs[bid[bn]] = s['TL'][bn]
    missing = [n for n in ORDER if n not in TLs]; print('bones without a bind:', missing)
    heads = {n: norm(M[:3, 3]) for n, M in TLs.items()}
    for n in missing: heads[n] = heads[PARENT[n]]
    names = [n for n in ORDER if n in TLs or n in SPINE_KEEP]; idx = {n: i for i, n in enumerate(names)}
    # ---- unique vertices with up to four weights, at the bind pose
    VP, VB, VW, tri = [], [], [], []; seen = {}
    for s in subs:
        if id(s['V']) not in seen:
            nv = len(s['V']); Vh = np.c_[s['V'], np.ones(nv)]; W = np.zeros((nv, len(names)))
            B = None
            for bn, off, ix, w in s['skin']:
                if bn not in bid: continue
                W[ix, idx[bid[bn]]] += w
                if B is None: B = norm((Vh @ (s['TL'][bn] @ off).T)[:, :3])
            W[W.sum(1) < 1e-4, idx['spine']] = 1
            top = np.argsort(-W, 1)[:, :4]; w4 = np.take_along_axis(W, top, 1); w4 /= w4.sum(1, keepdims=True)
            q = np.floor(w4 * 255).astype(int); q[:, 0] += 255 - q.sum(1)
            seen[id(s['V'])] = len(VP) and sum(map(len, VP)); VP.append(B); VB.append(np.where(q > 0, top, 0)); VW.append(q)
        tri.append(s['tv'] + seen[id(s['V'])])
    VP, VB, VW = np.concatenate(VP), np.concatenate(VB), np.concatenate(VW); assert len(VP) < 65536
    # ---- skeleton for the clip solver
    main = np.array([names[b] for b in VB[:, 0]]); soles = {}
    for k in 'LR':
        m = np.isin(main, ['foot.' + k, 'toe.' + k]) | (np.isin(main, ['shin.%s.001' % k]) & (VP[:, 1] < heads['foot.' + k][1] * 1.2))
        pts = VP[m]; soles[k] = pts[pts[:, 1] < pts[:, 1].min() + 0.05 * a.height] - heads['foot.' + k]
    body = {}   # solid parts that rest on the floor when she lies down
    for n in names:
        if n.startswith(('spine', 'thigh', 'shin', 'foot', 'hand', 'forearm', 'pelvis')):
            p = VP[(main == n) & (VW[:, 0] > 150)]
            if n in ('spine.006',): p = p[np.linalg.norm(p - (heads[n] + np.array([0, 0.09, 0.02])), axis=1) < 0.13]   # skull, not hair
            elif len(p): p = p[np.linalg.norm(p[:, [0, 2]] - heads[n][[0, 2]], axis=1) < 0.17]
            if len(p): body[n] = p[::max(1, len(p) // 24)]
    sk = clips.Skel(heads, soles)
    print('leg %.3f arm %.3f hip %.3f sole L %.3f..%.3f' % (sk.L, sk.A, sk.hipY, soles['L'][:, 2].min(), soles['L'][:, 2].max()))
    out = []; worst = 0
    loops = set(a.loop.split(','))
    for spec in a.anim:
        name, rest = spec.split('='); sname, fps = rest.split(':'); fps = float(fps); st = stacks[sname]; p = props70(st)
        t0 = p.get('LocalStart', [0])[0] / TICKS; t1 = p.get('LocalStop', [0])[0] / TICKS; n = max(1, int(round((t1 - t0) * fps))); cv = stack_curves(st)
        b2m = {n2: m for m, n2 in bid.items()}; frames = []
        for i in range(n):
            cache.clear(); fr = {}
            for bn in names:
                if bn not in TLs: continue
                G = glob(b2m[bn], cv, t0 + i / fps); D = G[:3, :3] @ np.linalg.inv(TLs[bn][:3, :3]); u, _, vt = np.linalg.svd(D); fr[bn] = (u @ vt, norm(G[:3, 3]))
            frames.append(fr)
        if name == 'Walk':   # start the stride where the left foot is furthest forward, like the running clips
            k = int(np.argmax([f['foot.L'][1][2] - f['foot.R'][1][2] for f in frames])); frames = frames[k:] + frames[:k]
        stride = 0.0
        if name == 'Walk': z = [f['foot.L'][1][2] - f['spine'][1][2] for f in frames]; stride = 2.0 * (max(z) - min(z)); print('walk stride %.2f' % stride)
        def skin(fr):
            M = np.stack([np.c_[fr[n2][0], fr[n2][1] - fr[n2][0] @ heads[n2]] for n2 in names]); P = np.c_[VP, np.ones(len(VP))]
            return sum(np.einsum('nij,nj->ni', M[VB[:, j]], P) * (VW[:, j:j + 1] / 255.0) for j in range(4))
        ex = np.concatenate([(p - ctr) * sc for p in pose(cv, t0)]); mine = skin(frames[0 if name != 'Walk' else (-k) % n])[np.concatenate(tri)]
        e = np.linalg.norm(ex - mine, axis=1); worst = max(worst, np.percentile(e, 99)); print('  %-10s err mean %.4f p99 %.4f max %.4f' % (name, e.mean(), np.percentile(e, 99), e.max()))
        if name == 'Down':
            for fr in frames:
                dy = np.percentile(skin(fr)[:, 1], 4)
                for b in fr: fr[b] = (fr[b][0], fr[b][1] - np.array([0, dy, 0]))
        out.append((name, name in loops, fps, stride, frames))
    out += clips.build(sk, body)
    with open(a.out, 'wb') as o:
        o.write(b'SFM4' + struct.pack('<I', len(texs)))
        for im in texs: o.write(struct.pack('<HH', *im.size)); o.write(im.tobytes())
        o.write(struct.pack('<I', len(subs)))
        for s, t in zip(subs, tri): o.write(struct.pack('<iI', s['tex'], len(t))); o.write(s['uv'].astype('<f4').tobytes()); o.write(t.astype('<u2').tobytes())
        o.write(struct.pack('<I', len(VP))); o.write(VP.astype('<f4').tobytes()); o.write(VB.astype('u1').tobytes()); o.write(VW.astype('u1').tobytes())
        o.write(struct.pack('<I', len(names)))
        for n in names: o.write(n.encode()[:15].ljust(16, b'\0')); o.write(struct.pack('<if3f', idx[PARENT[n]] if PARENT[n] else -1, clips.upper_mask(n), *heads[n]))
        o.write(struct.pack('<I', len(out)))
        for name, loop, fps, stride, frames in out:
            o.write(name.encode()[:15].ljust(16, b'\0')); o.write(struct.pack('<HHff', len(frames), int(loop), fps, stride))
            for fr in frames:
                for n in names:
                    q, p = fr[n]; pa = PARENT[n]
                    ofs = p - heads[n] if not pa else fr[pa][0].T @ (p - fr[pa][1]) - (heads[n] - heads[pa])
                    o.write(np.round(m2q(q) * 32767).astype('<i2').tobytes()); o.write(np.clip(np.round(ofs * 8192), -32767, 32767).astype('<i2').tobytes())
    with open(a.out, 'ab') as o:   # faces: which sub-mesh shows which strip, the resting cell, and all the cells
        F = [(i, *a.strips[s['tex']]) for i, s in enumerate(subs) if s['tex'] in a.strips]
        o.write(b'FACE' + struct.pack('<I', len(F)))
        for i, part, c, cells in F:
            o.write(struct.pack('<iiii', i, ['eyes', 'pupils', 'mouths', 'brows'].index(part), c, len(cells)))
            for im in cells: o.write(struct.pack('<HH', *im.size)); o.write(im.tobytes())
    print('wrote', a.out, os.path.getsize(a.out), 'bytes,', len(VP), 'verts', len(names), 'bones', len(out), 'clips', sum(len(x[4]) for x in out), 'frames, p99 error %.4f' % worst)

SPINE_KEEP = ()
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('fbx'); ap.add_argument('texdir'); ap.add_argument('out')
    ap.add_argument('--height', type=float, default=1.75)
    ap.add_argument('--maxtex', type=int, default=256)
    ap.add_argument('--anim', action='append', default=[])
    ap.add_argument('--preview', default=None)
    ap.add_argument('--face', default='', help='expression cells, e.g. eyes:0,pupils:0,mouths:1,brows:0 (pupils:off hides them)')
    ap.add_argument('--skel', action='store_true', help='SFM4: bones + skin weights, plus the gameplay clips from clips.py')
    ap.add_argument('--loop', default='Idle,Walk,Talk,Cross', help='with --skel: clips that loop')
    ap.add_argument('--q16', action='store_true', help='store positions as int16 (1/8192 units): half the file size')
    a = ap.parse_args()

    root, ver = fbxread.read(a.fbx)
    objs = root.find('Objects')
    ids = {o.props[0]: o for o in objs.children}
    cons = [c.props for c in root.find('Connections').children]

    parent = {}
    kids = {}
    for c in cons:
        if c[0] == 'OO' and c[1] in ids and c[2] in ids:
            kids.setdefault(c[2], []).append(c[1])
            if ids[c[1]].name == 'Model' and ids[c[2]].name == 'Model':
                parent[c[1]] = c[2]
    models = {o.props[0]: o for o in objs.findall('Model')}
    base = {mid: props70(m) for mid, m in models.items()}

    # ---- animation curve lookup: stack -> {(model, prop): {axis: (times, values)}}
    def stack_curves(stack):
        out = {}
        for layer in [ids[k] for k in kids.get(stack.props[0], []) if ids[k].name == 'AnimationLayer']:
            for cn_id in kids.get(layer.props[0], []):
                cn = ids[cn_id]
                if cn.name != 'AnimationCurveNode': continue
                tgt = [c for c in cons if c[0] == 'OP' and c[1] == cn_id and c[2] in models]
                if not tgt: continue
                key = (tgt[0][2], tgt[0][3])
                defaults = props70(cn)
                chans = {}
                for ax_i, ax in enumerate('XYZ'):
                    d = defaults.get('d|' + ax, [0.0])[0]
                    chans[ax_i] = (None, d)
                for c in cons:
                    if c[0] == 'OP' and c[2] == cn_id and c[1] in ids and ids[c[1]].name == 'AnimationCurve':
                        cv = ids[c[1]]
                        ax_i = 'XYZ'.index(c[3][-1])
                        t = np.array(cv.find('KeyTime').props[0], dtype=np.float64) / TICKS
                        v = np.array(cv.find('KeyValueFloat').props[0], dtype=np.float64)
                        chans[ax_i] = ((t, v), None)
                out[key] = chans
        return out

    def eval_prop(curves, mid, prop, t):
        base_v = list(base[mid].get(prop, [0, 0, 0] if prop != 'Lcl Scaling' else [1, 1, 1]))
        ch = curves.get((mid, prop)) if curves else None
        if not ch: return base_v
        out = []
        for i in range(3):
            kv, d = ch[i]
            if kv is None: out.append(d if d is not None else base_v[i])
            else: out.append(float(np.interp(t, kv[0], kv[1])))
        return out

    cache = {}
    def glob(mid, curves, t):
        k = (mid, t)
        if k in cache: return cache[k]
        L = trs(eval_prop(curves, mid, 'Lcl Translation', t),
                eval_prop(curves, mid, 'Lcl Rotation', t),
                eval_prop(curves, mid, 'Lcl Scaling', t))
        G = glob(parent[mid], curves, t) @ L if mid in parent else L
        cache[k] = G
        return G

    # ---- textures
    texs, texidx = [], {}
    def tex_for(fname):
        if fname in texidx: return texidx[fname]
        path = os.path.join(a.texdir, os.path.basename(fname))
        if not os.path.exists(path): return -1
        im = Image.open(path).convert('RGBA')
        w, h = im.size
        sc = min(1.0, a.maxtex / max(w, h))
        w2, h2 = max(1, int(w * sc)), max(1, int(h * sc))
        pot = lambda n: 1 << (n - 1).bit_length()   # Vita GPU: power-of-two textures
        w2, h2 = min(pot(w2), a.maxtex), min(pot(h2), a.maxtex)
        if (w2, h2) != (w, h): im = im.resize((w2, h2), Image.LANCZOS)
        texidx[fname] = len(texs); texs.append(im)
        return texidx[fname]

    # Face sprites (eyes 8 cells, pupils 4, mouths 14, brows 6) are strips; the rig's node group picks one cell and
    # mirrors the right half (u > 1). Do the same here: one 32x32 cell per texture, UVs folded into it.
    FACE = {'eyes': 8, 'pupils': 4, 'mouths': 14, 'brows': 6}
    pick = dict(kv.split(':') for kv in a.face.split(',')) if a.face else {}
    strips = {}; a.strips = strips
    def face_part(tex_name):
        b = os.path.basename(tex_name.replace('\\', '/'))
        return next((k for k in FACE if b.startswith('FX_') and k in b), None)
    def face_tex(fname, part):
        key = 'face:' + part
        if key in texidx: return texidx[key]
        im = Image.open(os.path.join(a.texdir, os.path.basename(fname.replace('\\', '/')))).convert('RGBA')
        w = im.width // FACE[part]; c = int(pick.get(part, 0)) if pick.get(part) != 'off' else 0
        texidx[key] = len(texs); texs.append(im.crop((c * w, 0, (c + 1) * w, im.height)))
        strips[texidx[key]] = (part, c, [im.crop((k * w, 0, (k + 1) * w, im.height)) for k in range(FACE[part])])
        return texidx[key]

    # ---- meshes
    subs = []  # dict(tex, uv(Nx2), bindpos(Nx3 mesh-local), skin list, meshid)
    for mid, m in models.items():
        if m.props[2] != 'Mesh': continue
        geo = [ids[k] for k in kids.get(mid, []) if ids[k].name == 'Geometry']
        if not geo: continue
        g = geo[0]
        V = np.array(g.find('Vertices').props[0]).reshape(-1, 3)
        PVI = g.find('PolygonVertexIndex').props[0]
        uvl = g.find('LayerElementUV')
        UV = np.array(uvl.find('UV').props[0]).reshape(-1, 2)
        UVI = uvl.find('UVIndex').props[0] if uvl.find('UVIndex') else list(range(len(PVI)))
        mats = [ids[k] for k in kids.get(mid, []) if ids[k].name == 'Material']
        tex = -1
        if mats:
            lm = g.find('LayerElementMaterial')
        def tex_of(mat):
            for c in cons:
                if c[0] == 'OP' and c[2] == mat.props[0] and c[3] == 'DiffuseColor' and ids.get(c[1]) is not None:
                    tn = ids[c[1]]; rf = tn.find('RelativeFilename') or tn.find('FileName'); part = face_part(rf.props[0])
                    return face_tex(rf.props[0], part) if part else tex_for(rf.props[0])
            return -1
        pmat = list(lm.find('Materials').props[0]) if mats and lm else [0]
        tri_m = []; pi_ = 0
        # triangulate (fan)
        tri_v, tri_uv = [], []
        poly = []
        for i, vi in enumerate(PVI):
            end = vi < 0
            if end: vi = ~vi
            poly.append((vi, UVI[i]))
            if end:
                for k in range(1, len(poly) - 1):
                    for p in (poly[0], poly[k], poly[k + 1]):
                        tri_v.append(p[0]); tri_uv.append(p[1]); tri_m.append(pmat[pi_] if len(pmat) > 1 else pmat[0])
                poly = []; pi_ += 1
        # skin
        skin = []; TLm = {}
        for dk in kids.get(g.props[0], []):
            d = ids[dk]
            if d.name != 'Deformer' or d.props[2] != 'Skin': continue
            for ck in kids.get(dk, []):
                cl = ids[ck]
                if cl.name != 'Deformer' or not cl.find('Indexes'): continue
                bone = [x for x in kids.get(ck, []) if x in models]
                if not bone: continue
                T = np.array(cl.find('Transform').props[0]).reshape(4, 4).T
                TL = np.array(cl.find('TransformLink').props[0]).reshape(4, 4).T
                idx = np.array(cl.find('Indexes').props[0])
                w = np.array(cl.find('Weights').props[0])
                # Blender's exporter stores Transform = inv(bone bind) @ mesh world,
                # so the bone offset is Transform itself. Fall back to the FBX-SDK
                # convention if that does not reproduce the bind pose.
                off = T
                M0 = glob(mid, None, 0.0)
                if np.abs(TL @ T - M0).max() > 1e-3 * max(1.0, np.abs(M0).max()):
                    off = np.linalg.inv(TL) @ T
                skin.append((bone[0], off, idx, w)); TLm[bone[0]] = TL
        uvs = UV[tri_uv].copy(); uvs[:, 1] = 1.0 - uvs[:, 1]
        tm = np.array(tri_m)
        for mi2 in sorted(set(tri_m)):
            k = tm == mi2; tx_i = tex_of(mats[mi2]) if mats and mi2 < len(mats) else tex
            part = next((q for q in FACE if texidx.get('face:' + q, -2) == tx_i), None)
            uk = uvs[k].copy()
            if part:
                if part == 'pupils' and pick.get('pupils') == 'off': continue
                tri_right = uk[:, 0].reshape(-1, 3).mean(1).repeat(3) > 1.0
                uk[tri_right, 0] = 2.0 - uk[tri_right, 0]; uk = np.clip(uk, 0.02, 0.98)
            subs.append(dict(name=clean(m.props[1]), mid=mid, tex=tx_i, V=V, tv=np.array(tri_v)[k], uv=uk, skin=skin, TL=TLm))
        print('mesh', clean(m.props[1]), 'tris', len(tri_v) // 3, 'tex', tex, 'skinned' if skin else 'rigid')

    def pose(curves, t):
        cache.clear()
        out = []
        for s in subs:
            V = s['V']; Vh = np.c_[V, np.ones(len(V))]
            acc = np.zeros((len(V), 3)); wsum = np.zeros(len(V))
            for bone, off, idx, w in s['skin']:
                M = glob(bone, curves, t) @ off
                P = (Vh[idx] @ M.T)[:, :3]
                acc[idx] += P * w[:, None]; wsum[idx] += w
            rest = (Vh @ glob(s['mid'], curves, t).T)[:, :3]
            ok = wsum > 1e-4   # weights needn't sum to 1: normalise like Blender does; unweighted vertices stay rigid
            acc[ok] /= wsum[ok, None]; acc[~ok] = rest[~ok]
            out.append(acc[s['tv']])
        return out

    stacks = {clean(s.props[1]).split('|')[-1]: s for s in objs.findall('AnimationStack')}
    if a.skel: return write_skel(a, texs, subs, models, stacks, stack_curves, glob, cache, pose)
    anims = []
    for spec in a.anim:
        name, rest = spec.split('=')
        sname, fps = rest.split(':'); fps = float(fps)
        st = stacks[sname]
        p = props70(st)
        t0 = p.get('LocalStart', [0])[0] / TICKS; t1 = p.get('LocalStop', [0])[0] / TICKS
        n = max(1, int(round((t1 - t0) * fps)))
        curves = stack_curves(st)
        frames = [pose(curves, t0 + i / fps) for i in range(n)]
        anims.append((name, fps, frames))
        print('anim', name, sname, '%.2fs' % (t1 - t0), n, 'frames')
    bind = pose(None, 0.0)
    if os.environ.get("DBG"):
        for s, p in zip(subs, bind): print(" bind", s["name"], p.min(0).round(1), p.max(0).round(1))
    if not anims: anims.append(('Bind', 1.0, [bind]))

    # normalise: Y up already; feet at 0, height, centred
    allp = np.concatenate(bind)
    lo, hi = allp.min(0), allp.max(0)
    sc = a.height / (hi[1] - lo[1])
    ctr = np.array([(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2])
    def norm(frame):
        return [((p - ctr) * sc).astype(np.float32) for p in frame]
    for i, (n, f, frames) in enumerate(anims):
        anims[i] = (n, f, [norm(fr) for fr in frames])
        if n == 'Down':   # lying down: rest the body on the ground instead of half in it (hair and hems may dip)
            for fr in anims[i][2]:
                dy = np.percentile(np.concatenate(fr)[:, 1], 4)
                for q in fr: q[:, 1] -= dy

    with open(a.out, 'wb') as o:
        o.write(b'SFM3' if a.q16 else b'SFM2'); o.write(struct.pack('<I', len(texs)))
        for im in texs:
            o.write(struct.pack('<HH', *im.size)); o.write(im.tobytes())
        o.write(struct.pack('<I', len(subs)))
        for s in subs:
            o.write(struct.pack('<iI', s['tex'], len(s['uv'])))
            o.write(s['uv'].astype(np.float32).tobytes())
        o.write(struct.pack('<I', len(anims)))
        for n, f, frames in anims:
            o.write(n.encode()[:15].ljust(16, b'\0')); o.write(struct.pack('<Hf', len(frames), f))
            for fr in frames:
                for p in fr: o.write(np.clip(np.round(p * 8192), -32767, 32767).astype('<i2').tobytes() if a.q16 else p.tobytes())
    print('wrote', a.out, os.path.getsize(a.out), 'bytes; height scale', sc)

    if a.preview:  # quick front/side silhouettes of first/mid frame of each anim
        W = 160; tiles = []
        for n, f, frames in anims:
            for fr in (frames[0], frames[len(frames) // 2]):
                for view in (0, 2):
                    im = Image.new('RGB', (W, W), (40, 40, 60))
                    from PIL import ImageDraw
                    d = ImageDraw.Draw(im)
                    for s, p in zip(subs, fr):
                        for k in range(0, len(p), 3):
                            pts = [(W / 2 + q[view] * W / 2.2, W - 8 - q[1] * W / 2.2) for q in p[k:k + 3]]
                            d.polygon(pts, fill=(200, 160, 220) if s['tex'] >= 0 else (255, 200, 0), outline=(30, 20, 40))
                    tiles.append(im)
        sheet = Image.new('RGB', (W * 4, W * len(anims)))
        for i, t in enumerate(tiles): sheet.paste(t, ((i % 4) * W, (i // 4) * W))
        sheet.save(a.preview)

main()

"""Add clips from clips.py to a finished .mdl without going back to the FBX (the file already holds the skeleton and the skin).
python3 tools/addclips.py assets/neato.mdl Crouch Sneak ...    replaces clips of the same name, appends the rest"""
import sys, struct, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, clips
from clips import ORDER, PARENT, m2q
path, want = sys.argv[1], sys.argv[2:]
d = open(path, 'rb').read(); assert d[:4] == b'SFM4'; p = 4
def rd(f):
    global p; v = struct.unpack_from('<' + f, d, p); p += struct.calcsize('<' + f); return v if len(v) > 1 else v[0]
for _ in range(rd('I')): w, h = rd('HH'); p += w * h * 4
for _ in range(rd('I')): t, n = rd('iI'); p += n * 10
nv = rd('I'); VP = np.frombuffer(d, '<f4', nv * 3, p).reshape(-1, 3).astype(float); p += nv * 12
VB = np.frombuffer(d, 'u1', nv * 4, p).reshape(-1, 4); p += nv * 4; VW = np.frombuffer(d, 'u1', nv * 4, p).reshape(-1, 4); p += nv * 4
names, heads = [], {}
for _ in range(rd('I')): n = d[p:p+16].split(b'\0')[0].decode(); p += 16; rd('if'); heads[n] = np.array(rd('3f')); names.append(n)
# the file keeps 15 letters of a name: put the full ones back
full = {n[:15]: n for n in ORDER}; heads = {full[n]: h for n, h in heads.items()}; names = [full[n] for n in names]
for n in ORDER:
    if n not in heads: heads[n] = heads[PARENT[n]]
clipsAt = p; na = rd('I'); old = []
for _ in range(na): a = p; n = d[p:p+16].split(b'\0')[0].decode(); p += 16; fr, loop, fps, st = rd('HHff'); p += fr * len(names) * 14; old.append((n, d[a:p]))
tail = d[p:]
height = VP[:, 1].max() - VP[:, 1].min(); main = np.array([names[b] for b in VB[:, 0]]); soles = {}; body = {}
for k in 'LR':
    m = np.isin(main, ['foot.' + k, 'toe.' + k]) | (np.isin(main, ['shin.%s.001' % k]) & (VP[:, 1] < heads['foot.' + k][1] * 1.2)); pts = VP[m]; soles[k] = pts[pts[:, 1] < pts[:, 1].min() + 0.05 * height] - heads['foot.' + k]
for n in names:
    if n.startswith(('spine', 'thigh', 'shin', 'foot', 'hand', 'forearm', 'pelvis')):
        q = VP[(main == n) & (VW[:, 0] > 150)]
        if n == 'spine.006': q = q[np.linalg.norm(q - (heads[n] + np.array([0, 0.09, 0.02])), axis=1) < 0.13]
        elif len(q): q = q[np.linalg.norm(q[:, [0, 2]] - heads[n][[0, 2]], axis=1) < 0.17]
        if len(q): body[n] = q[::max(1, len(q) // 24)]
sk = clips.Skel(heads, soles); every = clips.clip_list(); clips.clip_list = lambda: {n: every[n] for n in want}
new = []
for name, loop, fps, stride, frames in clips.build(sk, body):
    b = name.encode()[:15].ljust(16, b'\0') + struct.pack('<HHff', len(frames), int(loop), fps, stride)
    for fr in frames:
        for n in names:
            q, x = fr[n]; pa = PARENT[n]; ofs = x - heads[n] if not pa else fr[pa][0].T @ (x - fr[pa][1]) - (heads[n] - heads[pa])
            b += np.round(m2q(q) * 32767).astype('<i2').tobytes() + np.clip(np.round(ofs * 8192), -32767, 32767).astype('<i2').tobytes()
    new.append((name, b))
keep = [c for c in old if c[0] not in want] + new
open(path, 'wb').write(d[:clipsAt] + struct.pack('<I', len(keep)) + b''.join(b for _, b in keep) + tail); print(path, len(d), '->', os.path.getsize(path), 'bytes', len(keep), 'clips')

# The whole cast of San Ferro as a Blender file: every kind of person dressed, coloured and rigged, with all their moves as actions.
#   blender -b --factory-startup --python cast_blend.py -- cast.bin "San Ferro People.blend" lineup.png
# Reads the same cast.bin the game does (tools/cast.py makes it), so what's in the file is what's on the street.
import sys, struct, math, bpy
from mathutils import Matrix, Vector, Quaternion
A = sys.argv[sys.argv.index('--') + 1:]; SRC, OUT = A[0], A[1]; SHOT = A[2] if len(A) > 2 else None
D = open(SRC, 'rb').read(); pos = 4; assert D[:4] == b'CST1'
def u(f):
    global pos; r = struct.unpack_from('<' + f, D, pos); pos += struct.calcsize('<' + f); return r if len(r) > 1 else r[0]
def raw(n):
    global pos; r = D[pos:pos + n]; pos += n; return r
def name(n): return raw(n).split(b'\0')[0].decode()
NB = u('I'); BN = []; PAR = []
for i in range(NB): BN.append(name(8)); PAR.append(u('b')); u('B')
J = [[Vector(u('3f')) for _ in range(NB)] for _ in range(u('I'))]
PIECES = []
for _ in range(u('I')):
    p = dict(name=name(16)); p['body'], p['use'] = u('2B'); nv, _, nt, _, nh, nht = u('6H')
    p['v'] = [u('3h3bBBBBB') for _ in range(nv)]; p['t'] = [u('3H') for _ in range(nt)]; p['h'] = [u('3h3bBBB') for _ in range(nh)]; p['ht'] = [u('3H') for _ in range(nht)]; PIECES.append(p)
REC = []
for _ in range(u('I')):
    r = dict(name=name(12), walk=name(12), idle=name(12)); r['w'], r['body'], r['flags'], r['match'] = u('4B'); r['t0'], r['t1'] = u('2f')
    for k in ('bots', 'tops', 'heads'): r[k] = [u('H') for _ in range(u('B'))]
    r['ex'] = [u('HB') for _ in range(u('B'))]; r['pal'] = [[u('3B') for _ in range(u('B'))] for _ in range(12)]; REC.append(r)
CLIPS = {}
for _ in range(u('I')):
    n = name(12); fr, loop = u('2H'); fps, stride = u('2f'); CLIPS[n] = (fr, loop, fps, [struct.unpack_from('<7h', D, pos + k * 14) for k in range(fr * NB)]); pos += fr * NB * 14
FULL = {'cop': 'Cop', 'copf': 'Cop 2', 'noose': 'SWOT Team', 'fib': 'FYI Agent', 'army': 'Army', 'gang': 'Gang', 'gangbig': 'Gang Big', 'clerk': 'Clerk', 'clerkf': 'Clerk 2', 'banker': 'Banker', 'bankerf': 'Banker 2', 'guy': 'Regular Guy', 'hoodie': 'Hoodie', 'techbro': 'Tech Bro', 'suit': 'Suit', 'tourist': 'Tourist', 'biguy': 'Big Guy', 'oldman': 'Old Man', 'builder': 'Builder', 'leather': 'Leather Daddy', 'naked': 'Naked Guy', 'nakedbig': 'Naked Big Guy', 'robe': 'Bathrobe', 'burner': 'Burner', 'cyclist': 'Cyclist', 'jogger': 'Jogger', 'girl': 'Regular Girl', 'skirt': 'Skirt', 'dress': 'Sundress', 'coat': 'Beret', 'yoga': 'Yoga', 'boss': 'Boss', 'goth': 'Goth', 'curvy': 'Curvy', 'clubber': 'Clubber', 'queen': 'Drag Queen', 'oldlady': 'Old Lady', 'joggerf': 'Jogger 2', 'shopper': 'Shopper'}
# ---- the game's own dressing dice, so look N here is look N there
M32 = 0xFFFFFFFF
def hash32(x): x &= M32; x ^= x >> 16; x = x * 0x7feb352d & M32; x ^= x >> 15; x = x * 0x846ca68b & M32; return x ^ x >> 16
class Dice:
    def __init__(s, v): s.s = v
    def next(s): s.s = hash32(s.s + 0x9e3779b9); return s.s
    def of(s, n): return s.next() % n if n > 0 else 0
    def f(s): return (s.next() & 0xFFFF) / 65535
GANG = [(220, 40, 40), (70, 110, 230), (250, 160, 40), (50, 170, 80), (150, 150, 160), (170, 90, 220)]
def dress(ri, look):
    r = REC[ri]; d = Dice(hash32(look ^ 0x5bd1e995)); w = [r['bots'][d.of(len(r['bots']))], r['tops'][d.of(len(r['tops']))], r['heads'][d.of(len(r['heads']))]]; used = 0
    for i, odds in r['ex']:
        yes = d.of(100) < odds; us = PIECES[i]['use']
        if not yes or us & 7 & used or len(w) >= 8: continue
        used |= us & 7; w.append(i)
    tall = r['t0'] + (r['t1'] - r['t0']) * d.f(); wide = (0.95 + 0.11 * d.f()) * (1 + (tall - 1) * 0.6); col = [r['pal'][s][d.of(len(r['pal'][s]))] if r['pal'][s] else (200, 200, 200) for s in range(12)]
    if r['match']: col[4] = col[2]
    if sum(abs(a - b) for a, b in zip(col[3], col[2])) < 60: col[3] = r['pal'][3][(d.of(len(r['pal'][3])) + 1) % len(r['pal'][3])]
    if r['name'].startswith('gang'): c = GANG[look % 6]; col[2] = c; col[6] = tuple(int(x * 0.86) for x in c); col[7] = (247, 206, 74)
    return w, col, tall, wide
# ---- Blender is z-up: (x, y, z) in the game is (x, -z, y) here
C = Matrix(((1, 0, 0), (0, 0, -1), (0, 1, 0))); S = 1 / 8192
def bl(v): return Vector((v[0], -v[2], v[1]))
def lin(c): c /= 255; return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; sc.name = 'San Ferro'
def coll(n): c = bpy.data.collections.new(n); sc.collection.children.link(c); return c
def node(t, k, **kw):
    n = t.nodes.new(k)
    for a, b in kw.items(): setattr(n, a, b)
    return n
# the comic shading: two clear tones with a soft edge, warm in the sun and cool out of it. No lights needed.
def people_material():
    m = bpy.data.materials.new('SF People'); m.use_nodes = True; t = m.node_tree; t.nodes.clear(); L = t.links.new
    geo = node(t, 'ShaderNodeNewGeometry'); dot = node(t, 'ShaderNodeVectorMath', operation='DOT_PRODUCT'); dot.inputs[1].default_value = (0.502, -0.422, 0.753); L(geo.outputs['Normal'], dot.inputs[0])
    rng = node(t, 'ShaderNodeMapRange', interpolation_type='SMOOTHSTEP'); rng.inputs[1].default_value = -0.30; rng.inputs[2].default_value = 0.32; L(dot.outputs['Value'], rng.inputs[0])
    col = node(t, 'ShaderNodeVertexColor', layer_name='Colour'); tone = node(t, 'ShaderNodeMix', data_type='RGBA'); tone.inputs[6].default_value = (0.32, 0.27, 0.45, 1); tone.inputs[7].default_value = (1.05, 1.01, 0.96, 1); L(rng.outputs[0], tone.inputs[0])
    mul = node(t, 'ShaderNodeMix', data_type='RGBA', blend_type='MULTIPLY'); mul.inputs[0].default_value = 1; L(col.outputs[0], mul.inputs[6]); L(tone.outputs[2], mul.inputs[7])
    em = node(t, 'ShaderNodeEmission'); L(mul.outputs[2], em.inputs[0]); out = node(t, 'ShaderNodeOutputMaterial'); L(em.outputs[0], out.inputs[0])
    for i, n in enumerate((geo, dot, rng, tone, col, mul, em, out)): n.location = (i * 190 - 700, 0 if n is not col else -260)
    return m
def flat(n, c, cull=False):
    m = bpy.data.materials.new(n); m.use_nodes = True; t = m.node_tree; t.nodes.clear(); e = node(t, 'ShaderNodeEmission'); e.inputs[0].default_value = (*[lin(x) for x in c], 1); o = node(t, 'ShaderNodeOutputMaterial'); t.links.new(e.outputs[0], o.inputs[0]); m.use_backface_culling = cull; m.diffuse_color = (*[lin(x) for x in c], 1); return m
SKIN, INK = people_material(), flat('SF Ink', (14, 8, 24), True)
# ---- skeletons: one per build. The bones point the same way in all four, so every action fits everybody
DIRS = {'hips': (0, 0, .16), 'chest': (0, 0, .24), 'head': (0, 0, .30), 'ua': (0, 0, -.25), 'fa': (0, 0, -.24), 'ha': (0, 0, -.10), 'th': (0, 0, -.41), 'sh': (0, 0, -.40), 'ft': (0, -.16, 0)}
def dirof(n): return Vector(DIRS[n] if n in DIRS else DIRS[n[:-1]])
def rigdata(b):
    ad = bpy.data.armatures.new('SF Bones ' + 'MFBG'[b]); ob = bpy.data.objects.new('tmp', ad); sc.collection.objects.link(ob); bpy.context.view_layer.objects.active = ob; bpy.ops.object.mode_set(mode='EDIT')
    for i, n in enumerate(BN):
        e = ad.edit_bones.new(n); e.head = bl(J[b][i]); e.tail = e.head + dirof(n); e.roll = 0
        if PAR[i] >= 0: e.parent = ad.edit_bones[PAR[i]]
    bpy.ops.object.mode_set(mode='OBJECT'); sc.collection.objects.unlink(ob); bpy.data.objects.remove(ob); ad.display_type = 'STICK'; return ad
RIGS = [rigdata(b) for b in range(4)]
# ---- the moves
ACT = {}
def bake():
    ob = bpy.data.objects.new('Baker', RIGS[0]); sc.collection.objects.link(ob); bpy.context.view_layer.update(); ob.animation_data_create(); rest = [RIGS[0].bones[n].matrix_local.to_3x3() for n in BN]
    for pb in ob.pose.bones: pb.rotation_mode = 'QUATERNION'
    for cn, (fr, loop, fps, keys) in CLIPS.items():
        ac = bpy.data.actions.new('SF ' + cn); ac.use_fake_user = True; ob.animation_data.action = ac; prev = {}; step = 24 / fps
        for f in range(fr + (1 if loop else 0)):
            W = []   # the game stores each bone's turn as it stands in the world; Blender wants it relative to the parent
            for b in range(NB): k = keys[(f % fr) * NB + b]; q = Quaternion((k[3], k[0], k[1], k[2])); q.normalize(); W.append(C @ q.to_matrix() @ C.transposed())
            for b in range(NB):
                k = keys[(f % fr) * NB + b]; R = W[b] if PAR[b] < 0 else W[PAR[b]].transposed() @ W[b]; B = rest[b]; qb = (B.transposed() @ R @ B).to_quaternion(); pb = ob.pose.bones[BN[b]]
                if b in prev and prev[b].dot(qb) < 0: qb.negate()
                prev[b] = qb; pb.rotation_quaternion = qb; pb.keyframe_insert('rotation_quaternion', frame=1 + f * step, group=BN[b])
                if any(keys[g * NB + b][c] for g in range(fr) for c in (4, 5, 6)): pb.location = B.transposed() @ (C @ (Vector(k[4:7]) * S)); pb.keyframe_insert('location', frame=1 + f * step, group=BN[b])
        try: ac.use_frame_range = True; ac.frame_start = 1; ac.frame_end = 1 + (fr if loop else fr - 1) * step; ac.use_cyclic = bool(loop)
        except Exception as e: print('range', e)
        ACT[cn] = ac
    ob.animation_data.action = None; bpy.data.objects.remove(ob)
bake()
# ---- bodies
def person(title, pieces, col, tall, wide, body, where, co, act, phase):
    vs, fs, cs, wt, at = [], [], [], [], {}
    for pi in pieces:
        p = PIECES[pi]; at.clear(); idx = []
        for v in p['v']:
            k = (v[0], v[1], v[2], v[6], v[7], v[8])
            if k not in at: at[k] = len(vs); vs.append(bl((v[0] * S, v[1] * S, v[2] * S))); wt.append((v[6], v[7], v[8] / 255))
            idx.append(at[k])
        for t in p['t']:
            a = [idx[i] for i in t]
            if len(set(a)) < 3: continue
            fs.append(a); cs.append([[min(1.0, lin(c) * (p['v'][i][10] / 128)) for c in col[p['v'][i][9]]] for i in t])
    me = bpy.data.meshes.new(title); me.from_pydata(vs, [], fs); me.materials.append(SKIN); me.materials.append(INK); me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    if len(me.polygons) == len(cs):
        ca = me.color_attributes.new('Colour', 'FLOAT_COLOR', 'CORNER'); flat_ = []
        for poly, c, f in zip(me.polygons, cs, fs):
            for li in poly.loop_indices: j = f.index(me.loops[li].vertex_index); flat_ += [*c[j], 1.0]
        ca.data.foreach_set('color', flat_)
    ob = bpy.data.objects.new(title, me); co.objects.link(ob); rig = bpy.data.objects.new(title + ' Rig', RIGS[body]); co.objects.link(rig); rig.location = where; rig.scale = (wide, wide, tall); ob.parent = rig
    for i, n in enumerate(BN):
        g = None
        for vi, (a, b, k) in enumerate(wt):
            w = (k if a == i else 0) + (1 - k if b == i else 0)
            if w > 0.001: g = g or ob.vertex_groups.new(name=n); g.add([vi], min(1, w), 'REPLACE')
    ar = ob.modifiers.new('Bones', 'ARMATURE'); ar.object = rig; so = ob.modifiers.new('Ink outline', 'SOLIDIFY'); so.thickness = -0.017; so.offset = -1; so.use_flip_normals = True; so.use_rim = False; so.material_offset = 1; so.use_quality_normals = False
    bpy.context.view_layer.update()
    if act in ACT:
        rig.animation_data_create(); nt = rig.animation_data.nla_tracks.new(); nt.name = act; a = ACT[act]; st = nt.strips.new(act, 1, a); st.repeat = 40; st.frame_start_ui = 1 - phase if hasattr(st, 'frame_start_ui') else 1
    for pb in rig.pose.bones: pb.rotation_mode = 'QUATERNION'
    return rig
TXT = flat('SF Label', (52, 40, 56))
def label(s, x, y, size, co, m=TXT):
    c = bpy.data.curves.new(s, 'FONT'); c.body = s; c.size = size; c.align_x = 'CENTER'; o = bpy.data.objects.new('Label ' + s, c); o.location = (x, y, 0.004); c.materials.append(m); co.objects.link(o)
cast_, uni, names = coll('Street People'), coll('Uniforms and Gangs'), coll('Names')
civ = [i for i, r in enumerate(REC) if r['w'] > 0]; job = [i for i, r in enumerate(REC) if r['w'] == 0]; y = 0.0; DY = 2.7   # rows run from the back of the pavement to the front
for title, group, co, cols in (('THE PEOPLE OF SAN FERRO', civ, cast_, 10), ('ON THE CLOCK', job, uni, 11)):
    label(title, 0, y, 0.55, names); y -= 2.3
    for i, ri in enumerate(group):
        n = min(cols, len(group) - i // cols * cols); x = (i % cols - (n - 1) / 2) * 1.6; yy = y - i // cols * DY; w, c, tall, wide = dress(ri, ri * 13 + 1); r = REC[ri]; nm = FULL.get(r['name'], r['name'])
        walk = (i + i // cols) % 2 == 1; person(nm, w, c, tall, wide, r['body'], (x, yy, 0), co, r['walk'] if walk else r['idle'], (i * 7) % 24); label(nm.upper(), x, yy - 0.72, 0.17, names)
    y -= ((len(group) - 1) // cols) * DY + 1.9
dogs = coll('Dogs'); label('GOOD BOYS', 0, y, 0.55, names); y -= 1.5
for i, (n, fur) in enumerate((('hound', (70, 60, 66)), ('sausage', (170, 96, 48)), ('fluff', (246, 236, 220)), ('frenchie', (222, 184, 130)))):
    ix = next(k for k, p in enumerate(PIECES) if p['name'] == f'x_{n}.M'); dk = tuple(int(c * 0.5) for c in fur); col = [(248, 244, 234), fur, fur if i % 2 else dk, dk, fur, fur, (230, 40, 50), fur, (250, 250, 250), (32, 28, 40), fur, fur]
    x = (i - 1.5) * 1.6; g_ = person(n.title(), [ix], col, 1.2, 1.2, 0, (x, y, 0), dogs, '', 0); g_.rotation_euler[2] = 0.7 * (1 if i % 2 else -1); label(n.upper(), x, y - 0.72, 0.17, names)
END = y - 1.4
# ---- the street they're standing on, the sun, and the game's camera
st_ = coll('Set'); me = bpy.data.meshes.new('Pavement'); me.from_pydata([(-30, END - 14, 0), (30, END - 14, 0), (30, 24, 0), (-30, 24, 0)], [], [(0, 1, 2, 3)]); g = bpy.data.objects.new('Pavement', me); st_.objects.link(g)
gm = bpy.data.materials.new('SF Pavement'); gm.use_nodes = True; b = gm.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (0.46, 0.36, 0.24, 1); b.inputs['Roughness'].default_value = 1
try: b.inputs['Specular IOR Level'].default_value = 0
except Exception: pass
me.materials.append(gm)
sun = bpy.data.objects.new('Sun', bpy.data.lights.new('Sun', 'SUN')); sun.data.energy = 3.2; sun.data.angle = 0.0; sun.rotation_euler = Vector((0.502, -0.422, 0.753)).to_track_quat('Z', 'Y').to_euler(); st_.objects.link(sun)
wd = bpy.data.worlds.new('Sky'); sc.world = wd; wd.use_nodes = True; wd.node_tree.nodes['Background'].inputs[0].default_value = (0.36, 0.42, 0.62, 1); wd.node_tree.nodes['Background'].inputs[1].default_value = 0.7
cam = bpy.data.objects.new('Game Camera', bpy.data.cameras.new('Game Camera')); st_.objects.link(cam); sc.camera = cam; mid = Vector((0, END / 2 - 0.55, 0.4)); eye = mid + Vector((0, -15, 30)) * 1.2; cam.location = eye; cam.rotation_euler = (mid - eye).to_track_quat('-Z', 'Y').to_euler(); cam.data.lens = 71; cam.data.clip_end = 200
sc.render.resolution_x, sc.render.resolution_y = 1920, 1640; sc.view_settings.view_transform = 'Standard'; sc.frame_start, sc.frame_end = 1, 240; sc.render.fps = 24; sc.frame_set(9)
for e in ('BLENDER_EEVEE', 'BLENDER_EEVEE_NEXT'):
    try: sc.render.engine = e; break
    except Exception: pass
tx = bpy.data.texts.new('READ ME'); tx.write('Everybody who walks around San Ferro, straight out of the game.\n\nPress SPACE to see them move. Every move is an action whose name starts with SF, and every action fits every person:\npick a Rig, open the Action Editor, choose one.\n\nEach person is one mesh with painted vertex colours (the "Colour" attribute), 15 bones and an ink outline made by a Solidify modifier.\nThis is a copy: changing it does not change the game by itself.\n')
bpy.ops.wm.save_as_mainfile(filepath=OUT, compress=True); print('SAVED', OUT, len(bpy.data.actions), 'actions', len(bpy.data.meshes), 'meshes')
if SHOT: sc.render.filepath = SHOT; sc.render.image_settings.file_format = 'PNG'; bpy.ops.render.render(write_still=True); print('SHOT', SHOT)

# puts new sounds into a finished snd.bin without the originals of everything else. Same name: replaced. usage: addsnd.py assets/snd.bin folder-with-manifest
import sys, json, wave, struct, ctypes, os, subprocess, numpy as np
dst, src = sys.argv[1:3]; here = os.path.dirname(os.path.abspath(__file__)); so = '/tmp/sf_adpcm.so'
subprocess.check_call(['gcc', '-O2', '-shared', '-fPIC', '-o', so, here + '/adpcm.c']); C = ctypes.CDLL(so)
def enc(x, p=0, i=0):
    x = np.ascontiguousarray(x, dtype='<i2'); o = (ctypes.c_uint8 * ((len(x) + 1) // 2))(); a, b = ctypes.c_int(p), ctypes.c_int(i); C.enc(x.ctypes.data_as(ctypes.POINTER(ctypes.c_int16)), len(x), o, ctypes.byref(a), ctypes.byref(b)); return bytes(o), a.value, b.value
d = open(dst, 'rb').read(); assert d[:4] == b'SFS1'; n = struct.unpack_from('<I', d, 4)[0]; ents = []
for k in range(n):
    e = struct.unpack_from('<24sIII4BhhhhI', d, 8 + k * 52); name, off, ln, rate, fmt, ch, loop = e[0].split(b'\0')[0].decode(), *e[1:7]; size = ch * (ln // 2 if fmt else ln * 2); ents.append([name, ln, rate, fmt, ch, loop, e[8:12], d[off:off + size]])
man = json.load(open(src + '/manifest.json')); new = {m['name'] for m in man}; ents = [e for e in ents if e[0] not in new]
for m in man:
    w = wave.open(src + '/' + m['file']); assert w.getframerate() == 32000 and w.getnchannels() == 1; x = np.frombuffer(w.readframes(w.getnframes()), '<i2')
    if m['name'].startswith('eng_'): ents.append([m['name'], len(x), 32000, 0, 1, 1, (0, 0, 0, 0), x.tobytes()])   # engines are read straight out of the file
    elif m['loop']: x = x[:len(x) & ~3]; _, p, i = enc(x); q, _, _ = enc(x, p, i); ents.append([m['name'], len(x), 32000, 1, 1, 1, (p, i, 0, 0), q])
    else: ents.append([m['name'], len(x), 32000, 0, 1, 0, (0, 0, 0, 0), x.tobytes()])
base = 8 + len(ents) * 52; hd = struct.pack('<4sI', b'SFS1', len(ents)); data = b''
for name, ln, rate, fmt, ch, loop, st, b in ents: data += b'\0' * (-(base + len(data)) % 4); hd += struct.pack('<24sIII4BhhhhI', name.encode(), base + len(data), ln, rate, fmt, ch, loop, 0, *st, 0); data += b
open(dst, 'wb').write(hd + data); print('snd.bin', len(d), '->', len(hd + data), 'sounds', len(ents))

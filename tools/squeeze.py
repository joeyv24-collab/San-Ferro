"""The files the game reads, squeezed (LZ4) so the memory card has less to hand over. Run it after changing anything in assets/:
   python3 tools/squeeze.py           assets/* -> packed/*      (needs the system's liblz4)
   python3 tools/squeeze.py --check   are they still the same files? (needs nothing: GitHub runs this one)"""
import sys, os, struct
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); A = ROOT + '/assets/'; P = ROOT + '/packed/'
FILES = ['boot.bin', 'font.bin', 'wear.bin', 'cast.bin', 'neato.mdl', 'nyx.mdl', 'val.mdl', 'pix.bin', 'kirby.bin', 'save.bin', 'stage.bin', 'plan.bin']   # and tex.bin, a sheet at a time
def squeeze(d):
    import ctypes; z = ctypes.CDLL('liblz4.so.1'); n = z.LZ4_compressBound(len(d)); o = ctypes.create_string_buffer(n); k = z.LZ4_compress_HC(d, o, len(d), n, 12); assert k > 0; return o.raw[:k]
def blow(s, raw):
    o = bytearray(); i = 0; n = len(s)
    while i < n:
        t = s[i]; i += 1; l = t >> 4
        if l == 15:
            while True:
                b = s[i]; i += 1; l += b
                if b != 255: break
        o += s[i:i + l]; i += l
        if i >= n: break
        d = s[i] | s[i + 1] << 8; i += 2; m = (t & 15) + 4
        if m == 19:
            while True:
                b = s[i]; i += 1; m += b
                if b != 255: break
        f = len(o) - d
        if d >= m: o += o[f:f + m]
        else: q = bytes(o[f:]); o += (q * (m // d + 1))[:m]
    assert len(o) == raw; return bytes(o)
def sheets(d):   # tex.bin: SFTX, how many, then name[12] w h and three bytes a dot
    n = struct.unpack('<I', d[4:8])[0]; at = 8; r = []
    for _ in range(n): w, h = struct.unpack('<HH', d[at + 12:at + 16]); r.append((d[at:at + 16], d[at + 16:at + 16 + w * h * 3])); at += 16 + w * h * 3
    assert at == len(d); return r
def main():
    check = '--check' in sys.argv; os.makedirs(P, exist_ok=True); bad = 0; a = b = 0
    for f in FILES + ['tex.bin']:
        if not os.path.exists(A + f): continue
        d = open(A + f, 'rb').read()
        if check:
            z = open(P + f, 'rb').read()
            if f == 'tex.bin':
                at = 8; same = z[:4] == b'SFTZ'; r = sheets(d); same &= struct.unpack('<I', z[4:8])[0] == len(r)
                for head, px in r: k = struct.unpack('<I', z[at + 16:at + 20])[0]; same &= z[at:at + 16] == head and blow(z[at + 20:at + 20 + k], len(px)) == px; at += 20 + k
            else: same = z[:4] == b'SFZ1' and blow(z[8:], struct.unpack('<I', z[4:8])[0]) == d
            if not same: bad += 1; print('OUT OF DATE', f, '- run python3 tools/squeeze.py')
            continue
        if f == 'tex.bin': r = sheets(d); z = b'SFTZ' + struct.pack('<I', len(r)) + b''.join(h + struct.pack('<I', len(q)) + q for h, q in ((h, squeeze(p)) for h, p in r))
        else: z = b'SFZ1' + struct.pack('<I', len(d)) + squeeze(d)
        open(P + f, 'wb').write(z); a += len(d); b += len(z); print(f'{f:10s} {len(d):9d} -> {len(z):8d}  {100 * len(z) // len(d)}%')
    print('CHECKED, %d out of date' % bad if check else f'all: {a / 1e6:.1f} MB -> {b / 1e6:.1f} MB'); sys.exit(bad > 0)
main()

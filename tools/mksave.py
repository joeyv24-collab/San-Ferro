"""The save menu's pictures (assets/save.bin): the front of the fridge at home, and six photographs to stick on it (Neato and Nyx, by day, at sunset, at night).
The skyline and the girls come from the boot screen (assets/boot.bin, tools/art/boot). Needs rsvg-convert for the fridge.
usage: python3 tools/mksave.py [preview.png]"""
import struct, os, sys, subprocess, tempfile, math, random
import numpy as np
from PIL import Image, ImageFilter, ImageEnhance
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); d = open(R + '/assets/boot.bin', 'rb').read(); p = 20; L = []
for k in range(3):
    w, h = struct.unpack('<HH', d[p:p + 4]); pal = np.frombuffer(d, 'u1', 1024, p + 4).reshape(256, 4); ix = np.frombuffer(d, 'u1', w * h, p + 1028); L.append(Image.fromarray(pal[ix].reshape(h, w, 4), 'RGBA')); p += 1028 + w * h
city = L[0]
def grow(m, r): return m.filter(ImageFilter.MaxFilter(2 * r + 1))
# ---- the photographs. Same view, three times of day, whoever was home
PW, PH = 144, 126
def sky(kind):
    im = city.convert('RGB').crop((150, 60, 150 + 480, 60 + 420 if city.height >= 480 else city.height)).resize((PW * 3, PH * 3), Image.LANCZOS); a = np.asarray(im, float) / 255
    if kind == 1: return im
    lum = a.mean(2, keepdims=True); y = np.linspace(0, 1, a.shape[0])[:, None, None]
    if kind == 0:   # midday: blue up top, haze at the bottom, the buildings pale
        top, bot = np.array([.36, .68, .92]), np.array([.93, .95, .90]); s = top + (bot - top) * np.clip(y * 1.25, 0, 1); dark = np.clip((0.42 - lum) / 0.30, 0, 1); b = np.array([.42, .52, .66]) * (0.75 + 0.9 * lum); o = s * (1 - dark) + b * dark
    else: o = np.concatenate([lum ** 1.25 * .52 + .05, lum ** 1.2 * .58 + .07, lum * .92 + .17], 2)
    return Image.fromarray((np.clip(o, 0, 1) * 255).astype('u1'))
def photo(who, kind):
    im = sky(kind).convert('RGBA'); g = Image.open(f'{R}/tools/art/boot/{who}.png'); s = 2.15 if who == 'neato' else 1.95; g = g.resize((int(g.width * s), int(g.height * s)), Image.LANCZOS); lay = Image.new('RGBA', im.size, (0, 0, 0, 0)); lay.paste(g, (int(im.width * (0.54 if who == 'neato' else 0.50) - g.width / 2), 34), g); al = lay.getchannel('A')
    im.paste(Image.new('RGBA', im.size, (15, 10, 25, 255)), (0, 0), grow(al, 5).filter(ImageFilter.GaussianBlur(1)))
    if kind == 2: n = Image.merge('RGBA', [c.point(lambda v, q=q: int(v * q)) for c, q in zip(lay.split()[:3], (.74, .76, 1.0))] + [al]); lay = n
    im.alpha_composite(lay); im = im.convert('RGB').resize((PW, PH), Image.LANCZOS); a = np.asarray(im, float); yy, xx = np.mgrid[0:PH, 0:PW]; v = 1 - 0.34 * np.clip(np.hypot((xx / PW - .5) * 1.25, (yy / PH - .5) * 1.25) - .35, 0, 1) * 1.6; a = a * v[..., None] * [1.02, 1.0, .95] + [5, 4, 2]   # it's that sort of camera
    return Image.fromarray(np.clip(a, 0, 255).astype('u1'))
# ---- the same six for the console's own save menu (assets/slot/0..5.png): 160 x 90 and no more than 256 colours is what it takes. Closer in, so you can tell who it is at that size
def wide(who, kind):
    im = sky(kind).crop((0, 96, PW * 3, 96 + PW * 3 * 9 // 16)).resize((480, 270), Image.LANCZOS).convert('RGBA'); g = Image.open(f'{R}/tools/art/boot/{who}.png'); s = 1.72 if who == "neato" else 1.8; g = g.resize((int(g.width * s), int(g.height * s)), Image.LANCZOS); lay = Image.new('RGBA', im.size, (0, 0, 0, 0)); lay.paste(g, (int(480 * (0.60 if who == 'neato' else 0.56) - g.width / 2), 10), g); al = lay.getchannel('A')
    im.paste(Image.new('RGBA', im.size, (15, 10, 25, 255)), (0, 0), grow(al, 6).filter(ImageFilter.GaussianBlur(1)))
    if kind == 2: lay = Image.merge('RGBA', [c.point(lambda v, q=q: int(v * q)) for c, q in zip(lay.split()[:3], (.74, .76, 1.0))] + [al])
    im.alpha_composite(lay); return im.convert('RGB').resize((160, 90), Image.LANCZOS)
os.makedirs(R + '/assets/slot', exist_ok=True)
for i, (who, k) in enumerate((w, k) for w in ('neato', 'nyx') for k in range(3)): wide(who, k).quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG).save(f'{R}/assets/slot/{i}.png', optimize=True)
if 'slots' in sys.argv: sys.exit()
# ---- the fridge
random.seed(7); INK = '#0e0a1a'
def txt(x, y, s, size, fill, font='Poppins', extra='', anchor='start', stroke=0, rot=0): return f'<text x="{x}" y="{y}" font-family="{font}" font-size="{size}" fill="{fill}" text-anchor="{anchor}" transform="rotate({rot} {x} {y})" {f"""stroke="{INK}" stroke-width="{stroke}" stroke-linejoin="round" paint-order="stroke" """ if stroke else ""}{extra}>{s}</text>'
o = [f'''<svg xmlns="http://www.w3.org/2000/svg" width="960" height="544"><defs>
<linearGradient id="e" x1="0" y1="0" x2="1" y2="0.35"><stop offset="0" stop-color="#e98154"/><stop offset=".22" stop-color="#dc6d43"/><stop offset=".75" stop-color="#cc5a35"/><stop offset="1" stop-color="#b54a2b"/></linearGradient>
<linearGradient id="ch" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#8d93a3"/><stop offset=".3" stop-color="#f6f8fb"/><stop offset=".55" stop-color="#c3c9d6"/><stop offset="1" stop-color="#737a8c"/></linearGradient>
<linearGradient id="cv" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffffff"/><stop offset=".5" stop-color="#c9ced9"/><stop offset=".56" stop-color="#8a90a1"/><stop offset="1" stop-color="#eef1f6"/></linearGradient></defs>
<rect width="960" height="544" fill="#2a1f2b"/>''']
for i in range(12): o.append(f'<rect x="{i*84-10}" y="0" width="80" height="544" fill="#31242f"/>')   # the kitchen wall, what you can see of it
def door(x, y, w, h, r): return f'<rect x="{x-5}" y="{y-5}" width="{w+10}" height="{h+10}" rx="{r+5}" fill="{INK}"/><rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="url(#e)"/><path d="M{x+r} {y+5}H{x+w-r}" stroke="#ffb38a" stroke-width="4" stroke-linecap="round" opacity=".75"/><path d="M{x+6} {y+r}V{y+h-r}" stroke="#f79c70" stroke-width="5" stroke-linecap="round" opacity=".6"/><path d="M{x+w-5} {y+r}V{y+h-r}" stroke="#8f3820" stroke-width="6" stroke-linecap="round" opacity=".6"/>'
o.append(door(22, -40, 916, 100, 26)); o.append(door(22, 72, 916, 540, 26))
for _ in range(150): x, y = random.uniform(34, 926), random.uniform(80, 540); o.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="{random.uniform(.7,1.6):.1f}" fill="{"#ffb08a" if random.random()<.5 else "#a8462a"}" opacity=".35"/>')
o.append('<path d="M560 72L820 612M610 72L870 612" stroke="#ffd1b5" stroke-width="16" opacity=".10"/>')   # the light off the window
# the handle
o.append(f'<rect x="29" y="196" width="26" height="220" rx="12" fill="{INK}"/><rect x="33" y="200" width="18" height="212" rx="9" fill="url(#ch)"/><rect x="31" y="214" width="22" height="16" rx="4" fill="{INK}"/><rect x="33" y="216" width="18" height="12" rx="3" fill="#aeb4c2"/><rect x="31" y="382" width="22" height="16" rx="4" fill="{INK}"/><rect x="33" y="384" width="18" height="12" rx="3" fill="#aeb4c2"/>')
# whoever makes it
o.append(txt(908, 42, 'Cold Shoulder', 27, 'url(#cv)', 'Poppins', 'font-weight="700" font-style="italic" letter-spacing="-1"', 'end', 7)); o.append(f'<path d="M708 50H908" stroke="{INK}" stroke-width="6" stroke-linecap="round"/><path d="M708 50H908" stroke="#dfe3ea" stroke-width="2.4" stroke-linecap="round"/>')
# plastic letters. There was a second set once
C = ['#e5463a', '#f7c53b', '#3fa65a', '#3f86dc', '#f2f0e6', '#e5463a', '#3f86dc', '#f7c53b']; X = [(236, 440, -8), (282, 446, 6), (330, 438, -5), (252, 512, 7), (298, 508, -6), (344, 514, 5), (390, 507, -9), (436, 513, 8)]
for ch, c, (x, y, r) in zip('SANFERRO', C, X):
    a = f'font-family="Poppins" font-weight="700" font-size="60" text-anchor="middle"'; o.append(f'<g transform="rotate({r} {x} {y})"><text x="{x+3}" y="{y+4}" {a} fill="#000" stroke="#000" stroke-width="11" stroke-linejoin="round" opacity=".28">{ch}</text><text x="{x}" y="{y}" {a} fill="{INK}" stroke="{INK}" stroke-width="11" stroke-linejoin="round">{ch}</text><text x="{x}" y="{y}" {a} fill="{c}" stroke="{c}" stroke-width="3.4" stroke-linejoin="round">{ch}</text><text x="{x-1.6}" y="{y-2}" {a} fill="#fff" opacity=".26">{ch}</text></g>')
# a bridge magnet and half a loaf, to hold up nothing
o.append(f'<g transform="translate(396 398) rotate(6)"><rect x="-5" y="-6" width="104" height="56" rx="7" fill="#000" opacity=".25"/><rect x="-10" y="-10" width="104" height="56" rx="7" fill="{INK}"/><rect x="-7" y="-7" width="98" height="50" rx="5" fill="#6fc0d8"/><path d="M-7 32H91V38a5 5 0 0 1-5 5H-2a5 5 0 0 1-5-5Z" fill="#2f78a8"/><path d="M14 38V-2M20 38V-2M64 38V-2M70 38V-2" stroke="#c23a24" stroke-width="4"/><path d="M-7 14Q8 14 17 0Q42 34 67 0Q76 14 91 14" fill="none" stroke="#c23a24" stroke-width="2.6"/><path d="M-7 27H91" stroke="#c23a24" stroke-width="4"/></g>')
# the pad: whoever takes the last of something writes it down. Nobody has ever written anything down
o.append('<g transform="rotate(1.2 790 260)"><rect x="668" y="88" width="256" height="362" rx="6" fill="#000" opacity=".28"/>' + f'<rect x="658" y="78" width="260" height="364" rx="6" fill="{INK}"/><rect x="662" y="82" width="252" height="356" rx="4" fill="#e9dfc6"/><rect x="662" y="82" width="252" height="350" rx="4" fill="#fbf4e0"/><rect x="662" y="82" width="252" height="34" rx="4" fill="#f0c53f"/><path d="M662 116H914" stroke="{INK}" stroke-width="3"/>' + ''.join(f'<path d="M674 {154+i*28}H902" stroke="#a9c4dc" stroke-width="1.6"/>' for i in range(10)) + '<path d="M700 118V432" stroke="#e88a80" stroke-width="1.6" opacity=".8"/></g>')
o.append(f'<g transform="translate(790 80)"><ellipse cx="3" cy="7" rx="25" ry="20" fill="#000" opacity=".25"/><path d="M-26 2L-24 -30L-9 -18H9L24 -30L26 2A26 21 0 0 1 -26 2Z" fill="{INK}" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/><path d="M-24 2L-22 -26L-8 -16H8L22 -26L24 2A24 19 0 0 1 -24 2Z" fill="#8f8574"/><path d="M-4 -16L-2 -8M4 -16L2 -8M0 -16V-6M-23 -2L-14 0M23 -2L14 0" stroke="#4a4138" stroke-width="3" stroke-linecap="round"/><ellipse cx="0" cy="9" rx="11" ry="8" fill="#e9dfcd"/><path d="M-15 0Q-10 -6 -5 0Q-10 4 -15 0ZM5 0Q10 -6 15 0Q10 4 5 0Z" fill="#c8cf5a" stroke="{INK}" stroke-width="1.6"/><path d="M-10 -3V2M10 -3V2" stroke="{INK}" stroke-width="2.2"/><path d="M-3 5H3L0 8Z" fill="#d9867e"/><path d="M0 8V11M0 11Q-3 14 -6 12M0 11Q3 14 6 12" stroke="{INK}" stroke-width="1.6" fill="none" stroke-linecap="round"/></g>')
o.append('</svg>')
t = tempfile.mkdtemp(); open(t + '/f.svg', 'w').write('\n'.join(o)); subprocess.check_call(['rsvg-convert', '-o', t + '/f.png', t + '/f.svg']); fr = Image.open(t + '/f.png').convert('RGB')
C = [photo(who, k) for who in ('neato', 'nyx') for k in range(3)]
def pack(im): q = im.quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG if im.width < 400 else Image.NONE); p = (q.getpalette() + [0] * 768)[:768]; return struct.pack('<HH', *im.size) + b''.join(bytes(p[i * 3:i * 3 + 3]) + b'\xff' for i in range(256)) + q.tobytes()
open(R + '/assets/save.bin', 'wb').write(b'SFV2' + b''.join(pack(i) for i in [fr] + C)); print(os.path.getsize(R + '/assets/save.bin'))
if len(sys.argv) > 1: s = Image.new('RGB', (960, 680)); s.paste(fr, (0, 0)); [s.paste(c, (4 + i * 160, 550)) for i, c in enumerate(C)]; s.save(sys.argv[1])

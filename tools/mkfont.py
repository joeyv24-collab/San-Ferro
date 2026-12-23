#!/usr/bin/env python3
"""Bakes assets/font.bin: capitals, digits and punctuation from Inter (SIL Open Font License), condensed, at two sizes, as two
coverage planes (letter, letter + ink outline). usage: mkfont.py InterDisplay-ExtraBold.otf assets/font.bin [preview.png]"""
import sys, struct
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
CH = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:!?'-+$/()%#&<>=\"*;_[]"
SQ = 0.86; W = 1024; SS = 4
planes = []; info = []; y = 0; rowh = 0; x = 0; G = np.zeros((1024, W), np.uint8); O = np.zeros((1024, W), np.uint8)
def disc(a, r):   # dilate by a round pen
    n = int(np.ceil(r)); out = a.copy(); 
    for dy in range(-n, n+1):
        for dx in range(-n, n+1):
            if dx*dx + dy*dy <= r*r + .5: out = np.maximum(out, np.roll(np.roll(a, dy, 0), dx, 1))
    return out
for unit in (2.25, 5.5):     # pixels per font unit: a capital is 7 units tall
    f = ImageFont.truetype(sys.argv[1], int(round(unit*7/.727*SS))); cap = f.getbbox('H'); pad = int(np.ceil(unit*1.0)) + 1; g = []
    H = int(np.ceil(unit*7)) + 2*pad + int(np.ceil(unit*1.6))
    for c in CH:
        adv = f.getlength(c)*SQ/SS; bb = f.getbbox(c); w = int(np.ceil(max(adv, bb[2]*SQ/SS))) + 2*pad + 2
        im = Image.new('L', (int(w*SS/SQ), H*SS), 0); ImageDraw.Draw(im).text((pad*SS/SQ, pad*SS - cap[1]), c, fill=255, font=f); im = im.resize((w*SS, H*SS), Image.BICUBIC)
        a = np.asarray(im); o = disc(a, unit*.80*SS); lo = lambda q: np.asarray(Image.fromarray(q).resize((w, H), Image.BOX)); g.append((lo(a), lo(o), w, adv))
    if x: y += rowh; x = 0
    rowh = H + 1
    for a, o, w, adv in g:
        if x + w + 1 > W: x = 0; y += rowh
        G[y:y+H, x:x+w] = a; O[y:y+H, x:x+w] = o; info.append((x, y, w, H, pad, adv/unit, unit)); x += w + 1
    y += rowh; x = 0
assert y <= 250, y
assert y <= 250, y
print('rows', y, 'avg advance', np.mean([i[5] for i in info[:26]]))
with open(sys.argv[2], 'wb') as o:
    o.write(b'SFNT' + struct.pack('<III', W, y, len(CH)) + CH.encode().ljust(72, b'\0'))
    for i in info: o.write(struct.pack('<HHHHfff', *i))
    o.write(G[:y].tobytes()); o.write(O[:y].tobytes())
if len(sys.argv) > 3: Image.fromarray(np.stack([G[:y], O[:y], O[:y]], 2)).save(sys.argv[3])

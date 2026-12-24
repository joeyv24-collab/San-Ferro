#!/usr/bin/env python3
"""Builds the LiveArea art (8-bit indexed PNGs, as the Vita requires) from a
gameplay screenshot.  usage: make_livearea.py screenshot.(ppm|png) font.ttf"""
import sys
from PIL import Image, ImageDraw, ImageFont
shot_path, F = sys.argv[1], sys.argv[2]
def title(img, x, y, size, sub=True):
    W, H = img.size
    layer = Image.new('RGBA', (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(layer)
    f = ImageFont.truetype(F, size)
    d.text((x, y), 'SAN FERRO', font=f, fill=(255, 255, 255), stroke_width=max(3, size // 12), stroke_fill=(15, 10, 25))
    if sub:
        f2 = ImageFont.truetype(F, int(size * 0.34))
        d.text((x + size * 0.06, y + size * 1.12), 'STREETS OF THE CITY BY THE BAY', font=f2, fill=(255, 210, 60),
               stroke_width=max(2, size // 30), stroke_fill=(15, 10, 25))
    layer = layer.transform(layer.size, Image.AFFINE, (1, 0.22, -0.22 * y * 1.2, 0, 1, 0), resample=Image.BICUBIC)
    img.alpha_composite(layer)
def save8(img, path): img.convert('RGB').convert('P', palette=Image.ADAPTIVE, colors=256).save(path)
shot = Image.open(shot_path).convert('RGBA')
bg = shot.resize((int(960 * 500 / 544) + 1, 500)).crop((0, 0, 840, 500))
ov = Image.new('RGBA', bg.size, (0, 0, 0, 0)); d = ImageDraw.Draw(ov)
for i in range(500): d.line([(0, i), (840, i)], fill=(20, 10, 40, int(150 * max(0, 1 - i / 260))))
bg.alpha_composite(ov); title(bg, 40, 40, 96)
save8(bg, 'sce_sys/livearea/contents/bg.png')
st = shot.resize((280, 159)).crop((0, 0, 280, 158))
st.alpha_composite(Image.new('RGBA', st.size, (20, 10, 40, 120))); title(st, 22, 40, 52, False)
save8(st, 'sce_sys/livearea/contents/startup.png')
# the icon: the Vita cuts it to a circle, so everything is centred on what is really drawn and kept well inside the rim. Drawn big, then shrunk
def icon(F, path):
    K = 8; N = 128 * K; ink = (15, 10, 25)
    ic = Image.new('RGBA', (N, N), (200, 40, 40, 255)); d = ImageDraw.Draw(ic)
    d.polygon([(0, 88 * K), (N, 42 * K), (N, N), (0, N)], fill=(245, 190, 40)); d.polygon([(0, 110 * K), (N, 70 * K), (N, N), (0, N)], fill=(30, 20, 50))
    def centred(text, size, stroke, cy, lean):
        layer = Image.new('RGBA', (N, N), (0, 0, 0, 0)); ImageDraw.Draw(layer).text((N // 2, cy * K), text, font=ImageFont.truetype(F, size * K), anchor='mm', fill=(255, 255, 255), stroke_width=int(stroke * K), stroke_fill=ink)
        if lean: layer = layer.transform((N, N), Image.AFFINE, (1, lean, -lean * cy * K, 0, 1, 0), resample=Image.BICUBIC)
        x0, y0, x1, y1 = layer.getbbox(); ic.alpha_composite(layer.crop((x0, y0, x1, y1)), (int(N / 2 - (x1 - x0) / 2), int(cy * K - (y1 - y0) / 2)))
    centred('SF', 72, 5, 52, 0.2); centred('SAN FERRO', 17, 2.2, 102, 0)
    save8(ic.resize((128, 128), Image.LANCZOS), path)
if __name__ == '__main__': icon(F, 'sce_sys/icon0.png')

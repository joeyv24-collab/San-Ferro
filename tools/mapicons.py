"""The little pictures on the maps. Drawn big, shrunk to 32 x 32, kept as sixteen greys in src/mapicons.inc.
python3 tools/mapicons.py src/mapicons.inc [preview.png]      the order here is the order of enum in src/mapicons.h"""
import sys, math
from PIL import Image, ImageDraw
S = 8   # 32 x 32 units, eight pixels each
class Pen:
    def __init__(s): s.im = Image.new('L', (32*S, 32*S), 0); s.d = ImageDraw.Draw(s.im)
    def poly(s, *p, on=1): s.d.polygon([(x*S, y*S) for x, y in p], fill=255 if on else 0)
    def box(s, x, y, w, h, r=0, on=1): s.d.rounded_rectangle([x*S, y*S, (x+w)*S-1, (y+h)*S-1], r*S, fill=255 if on else 0)
    def oval(s, x, y, rx, ry=None, on=1): ry = ry or rx; s.d.ellipse([(x-rx)*S, (y-ry)*S, (x+rx)*S, (y+ry)*S], fill=255 if on else 0)
    def line(s, w, *p, on=1):
        s.d.line([(x*S, y*S) for x, y in p], fill=255 if on else 0, width=int(w*S), joint='curve')
        for x, y in p: s.oval(x, y, w/2, on=on)
    def arc(s, x, y, r, a, b, w, on=1): s.d.arc([(x-r)*S, (y-r)*S, (x+r)*S, (y+r)*S], a, b, fill=255 if on else 0, width=int(w*S))
I = {}
def icon(f): p = Pen(); f(p); I[f.__name__] = p.im.resize((32, 32), Image.LANCZOS); return f
@icon
def gas(p):      # a pump with its hose
    p.box(5, 4, 15, 25, 2); p.box(8, 8, 9, 6, 1, on=0); p.box(3, 26, 19, 4, 1); p.line(3, (20, 9), (26, 12), (26, 23)); p.arc(23.5, 23, 4, 0, 180, 3); p.line(3, (21, 23), (21, 18))
@icon
def basket(p):   # corner shop
    p.line(3.2, (9, 13), (14, 4)); p.line(3.2, (23, 13), (18, 4)); p.box(2, 12, 28, 5, 2); p.poly((4, 18), (28, 18), (25, 29), (7, 29)); [p.box(x, 20, 2.2, 6, 1, on=0) for x in (10, 15, 20)]
@icon
def pawn(p):     # three balls
    p.box(14.2, 2, 3.6, 7); p.box(5, 8, 22, 3.6, 1); p.oval(7.5, 16, 5.3); p.oval(24.5, 16, 5.3); p.oval(16, 24, 6)
@icon
def gem(p):
    p.poly((8, 5), (24, 5), (31, 13), (16, 30), (1, 13)); p.line(1.8, (3, 13), (29, 13), on=0); p.line(1.8, (10.5, 13), (16, 27), (21.5, 13), (16, 6), (10.5, 13), on=0)
@icon
def bank(p):
    p.poly((16, 2), (30, 11), (2, 11)); p.box(3, 12, 26, 3); [p.box(x, 16, 4, 9) for x in (5, 14, 23)]; p.box(2, 26, 28, 4)
@icon
def fence(p):    # a price tag: buys anything
    p.poly((3, 4), (16, 3), (30, 17), (17, 30), (3, 16)); p.oval(9, 9.5, 2.8, on=0); p.line(2.2, (14, 19), (19, 14), on=0); p.line(2.2, (18, 23), (23, 18), on=0)
@icon
def pill(p):     # a dealer
    p.line(12, (9.5, 22.5), (22.5, 9.5)); p.line(2.2, (10.5, 10.5), (21.5, 21.5), on=0); p.line(2, (19, 7.6), (23, 6.6), on=0)
@icon
def spray(p):    # a can, spraying
    p.box(9, 11, 13, 19, 2.5); p.box(12, 5, 7, 5, 1); p.box(9, 15, 13, 2, on=0); [p.oval(x, y, 1.9) for x, y in ((5, 6), (1.9, 2.6), (1.9, 9.4), (7, 1.9))]
@icon
def key(p):      # car lot
    p.oval(10, 11, 8.5); p.oval(8.5, 9.5, 3, on=0); p.line(5, (15, 16), (27, 28)); p.line(4, (22, 23), (26, 19)); p.line(4, (26.5, 27.5), (29.5, 24.5))
@icon
def house(p):
    p.poly((16, 2), (31, 16), (1, 16)); p.box(5, 14, 22, 15, 1); p.box(13, 19, 6, 11, on=0); p.box(22, 4, 4, 7)
def carbody(p, dy=0):
    p.poly((8, 14+dy), (11, 7+dy), (21, 7+dy), (25, 14+dy)); p.box(2, 13+dy, 28, 9, 3); p.oval(8.5, 22+dy, 4.4); p.oval(23.5, 22+dy, 4.4); p.oval(8.5, 22+dy, 1.7, on=0); p.oval(23.5, 22+dy, 1.7, on=0); p.poly((11.4, 13+dy), (13, 9.4+dy), (19.4, 9.4+dy), (21.6, 13+dy), on=0)
@icon
def car(p): carbody(p, 1)
@icon
def cross(p): p.box(11, 3, 10, 26, 1.5); p.box(3, 11, 26, 10, 1.5)
@icon
def badge(p):    # police
    p.poly((16, 1), (28, 6), (28, 16), (16, 31), (4, 16), (4, 6)); pts = []
    for i in range(10): a = -math.pi/2 + i*math.pi/5; r = 8.4 if i % 2 == 0 else 3.6; pts.append((16+r*math.cos(a), 14+r*math.sin(a)))
    p.poly(*pts, on=0)
@icon
def flame(p):
    p.oval(16, 20.5, 10.5, 10); p.poly((6, 18), (9, 8), (12.5, 12), (17, 0), (23, 10), (26.3, 18)); p.oval(16, 25, 4.6, 5); p.oval(16.5, 24.5, 4.6, 5, on=0); p.poly((12.2, 23), (17, 14.5), (21, 23), on=0)
@icon
def taxi(p): carbody(p, 4); p.box(11, 4, 10, 5.4, 1)
@icon
def bowl(p):     # noodles
    p.poly((2, 15), (30, 15), (25, 27), (7, 27)); p.box(9, 27, 14, 3, 1); p.line(2.4, (17, 14), (27, 1.5)); p.line(2.4, (12, 14), (22, 1.5)); p.line(2.2, (6, 13), (6, 8), (9, 5))
@icon
def gun(p): p.box(2, 7, 27, 8, 1); p.poly((3, 13), (13, 13), (10.5, 28), (2.5, 28)); p.line(2.4, (13, 15), (17.5, 19), (17.5, 15)); p.box(24, 5, 3, 3)
@icon
def skull(p):    # a gang's place
    p.oval(16, 13, 12.5, 11.5); p.box(9, 19, 14, 10, 2); p.oval(11, 14, 3.6, on=0); p.oval(21, 14, 3.6, on=0); p.poly((16, 17), (18.4, 21), (13.6, 21), on=0); p.box(12.6, 24.5, 1.9, 5, on=0); p.box(17.5, 24.5, 1.9, 5, on=0)
@icon
def van(p): p.box(1, 7, 19, 16, 2); p.poly((19, 10), (25, 10), (31, 17), (31, 23), (19, 23)); p.poly((21.5, 12.4), (24.4, 12.4), (28, 17), (21.5, 17), on=0); p.oval(8, 23.5, 4.2); p.oval(24, 23.5, 4.2); p.oval(8, 23.5, 1.6, on=0); p.oval(24, 23.5, 1.6, on=0)
@icon
def cash(p): p.box(1, 8, 30, 17, 2); p.oval(16, 16.5, 5.6, on=0); p.oval(16, 16.5, 2.6); p.box(4, 11, 3, 3, on=0); p.box(25, 19, 3, 3, on=0)
@icon
def card(p): p.box(1, 6, 30, 21, 3); p.box(1, 11, 30, 4, on=0); p.box(5, 20, 9, 3, 1, on=0)
@icon
def bag(p): p.box(2, 12, 28, 15, 5); p.arc(16, 13, 8, 180, 360, 3); p.box(2, 17.6, 28, 2.2, on=0); p.box(13.4, 15.4, 5.2, 6.4, 1)
@icon
def needle(p):   # tattoos
    p.line(9, (19, 13), (25, 7)); p.line(5, (11, 21), (19, 13)); p.line(2.4, (4, 28), (11, 21)); p.line(3, (22, 3.4), (28.6, 10)); p.oval(5, 11, 3.2); p.poly((2.4, 9.4), (5, 3), (7.6, 9.4))
@icon
def flag(p):     # a race
    p.box(4, 2, 3.4, 29, 1); p.box(7, 4, 23, 16)
    for i in range(4):
        for j in range(3):
            if (i + j) % 2: p.box(7.6+i*5.6, 4.6+j*5, 5.4, 4.8, on=0)
@icon
def boom(p):     # a rampage
    p.poly(*[(16+(15.5 if i % 2 == 0 else 8.5)*math.cos(i*math.pi/8+.2), 16+(15.5 if i % 2 == 0 else 8.5)*math.sin(i*math.pi/8+.2)) for i in range(16)]); p.oval(16, 16, 3.6, on=0)
@icon
def store(p):    # a business
    p.box(4, 14, 24, 16, 1); p.poly((4, 3), (28, 3), (31, 13), (1, 13)); [p.oval(4.2+i*5.9, 13.4, 2.95) for i in range(5)]; p.box(7.5, 20, 8, 10, on=0); p.box(18.5, 20, 6.5, 5.5, on=0)
@icon
def shirt(p): p.poly((10, 3), (22, 3), (31, 10), (26.5, 16.5), (23.5, 14.5), (23.5, 29), (8.5, 29), (8.5, 14.5), (5.5, 16.5), (1, 10)); p.oval(16, 3, 4.4, 3.6, on=0)
@icon
def scissors(p):
    p.line(3.6, (22, 2.5), (12, 21)); p.line(3.6, (10, 2.5), (20, 21)); p.oval(8.4, 24.6, 5.6); p.oval(8.4, 24.6, 2.4, on=0); p.oval(23.6, 24.6, 5.6); p.oval(23.6, 24.6, 2.4, on=0)
@icon
def anchor(p): p.oval(16, 6, 4.6); p.oval(16, 6, 1.8, on=0); p.box(14.2, 9, 3.6, 20); p.box(8.5, 12, 15, 3.6, 1); p.arc(16, 17, 12.6, 12, 168, 4); p.poly((1, 20), (3.4, 13), (9, 19)); p.poly((31, 20), (28.6, 13), (23, 19))
@icon
def tram(p): p.box(4, 3, 24, 4, 1.5); p.box(6, 7, 20, 18, 2); p.box(9, 10, 6, 7, on=0); p.box(17, 10, 6, 7, on=0); p.oval(16, 21, 2, on=0); p.box(8, 25, 5, 5, 1); p.box(19, 25, 5, 5, 1)
@icon
def leaf(p):     # a farm
    for a, l in ((0, 15), (38, 13), (-38, 13), (76, 10.5), (-76, 10.5)):
        t = math.radians(a); ux, uy = math.sin(t), -math.cos(t); vx, vy = -uy, ux; bx, by = 16, 20; w = 3.3
        p.poly((bx, by), (bx+ux*l*.55+vx*w, by+uy*l*.55+vy*w), (bx+ux*l*1.25, by+uy*l*1.25), (bx+ux*l*.55-vx*w, by+uy*l*.55-vy*w))
    p.line(2.6, (16, 18), (16, 30))
@icon
def flask(p): p.box(10, 2, 12, 4, 1); p.box(12.4, 4, 7.2, 9); p.poly((12.4, 11), (19.6, 11), (29, 27), (3, 27)); p.box(3, 25, 26, 5, 2.5); p.oval(13, 23, 2.3, on=0); p.oval(19, 20, 1.8, on=0)
@icon
def drop(p): p.poly((16, 22), (4, 11), (11, 11), (11, 2), (21, 2), (21, 11), (28, 11)); p.box(3, 25, 26, 4.4, 1)
@icon
def pin(p): p.box(6, 2, 3.6, 29, 1); p.poly((9, 3), (28, 9.5), (9, 17))
@icon
def phone(p): p.poly((3, 6), (9, 2), (14, 9), (10, 13), (19, 22), (23, 18), (30, 23), (26, 29), (20, 30), (2, 12))
@icon
def heli(p): p.box(1, 3, 28, 3.4, 1.5); p.box(13.4, 5, 3.2, 5); p.oval(14, 16.5, 11, 8); p.poly((20, 11), (31, 11), (31, 16), (22, 20)); p.poly((4.8, 16), (7, 11.4), (13, 10.6), (13, 16), on=0); p.line(2.6, (5, 28), (24, 28))
@icon
def sight(p):    # a landmark: a star
    p.poly(*[(16+(15.5 if i % 2 == 0 else 6.6)*math.sin(i*math.pi/5), 17-(15.5 if i % 2 == 0 else 6.6)*math.cos(i*math.pi/5)) for i in range(10)])
@icon
def alert(p): p.poly((11.5, 2), (20.5, 2), (18.6, 20), (13.4, 20)); p.oval(16, 26.4, 4)
@icon
def stage(p):    # a shoe you can't walk home in
    p.poly((4, 6), (9, 5), (13, 14), (21, 21), (30, 23), (30, 27.5), (17, 27.5), (9, 19), (7.6, 28), (5, 28)); p.oval(6.6, 6.6, 2.6)
@icon
def paw(p):      # the cat
    p.oval(16, 21.5, 8, 7); p.oval(6, 14, 3.4, 4.4); p.oval(12, 7, 3.4, 4.8); p.oval(20, 7, 3.4, 4.8); p.oval(26, 14, 3.4, 4.4)
N = list(I)
if __name__ == '__main__':
    h = ''.join('0123456789abcdef'[min(15, (v*15+127)//255)] for n in N for v in I[n].tobytes())
    open(sys.argv[1], 'w').write('// made by tools/mapicons.py: ' + ' '.join(N) + '\nstatic const int NICON = %d;\nstatic const char *const ICON32 =\n' % len(N) + '\n'.join('"' + h[i:i+1024] + '"' for i in range(0, len(h), 1024)) + ';\n')
    print(len(N), 'enum { ' + ', '.join('MI_' + n.upper() for n in N) + ' };')
    if len(sys.argv) > 2:
        COL = [(60,200,90),(240,120,40),(200,160,60),(240,200,60),(90,140,255),(255,255,255),(110,255,120),(40,170,170)]; s = Image.new('RGB', (10*130, ((len(N)+9)//10)*130), (198,188,174)); d = ImageDraw.Draw(s)
        for i, n in enumerate(N):
            x, y = i % 10*130, i//10*130; big = I[n].resize((72, 72), Image.LANCZOS); s.paste((30, 24, 20), (x+4, y+4), big); d.ellipse([x+84, y+20, x+103, y+39], fill=(26,21,18)); d.ellipse([x+86, y+22, x+101, y+37], fill=COL[i % 8]); sm = I[n].resize((13, 13), Image.LANCZOS); s.paste((26,21,18), (x+87, y+23), sm); d.text((x+4, y+80), n, fill=(0,0,0))
        s.save(sys.argv[2])

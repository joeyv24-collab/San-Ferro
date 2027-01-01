# rooms and close-ups for the sisters' story, and the boss's. python3 bg6.py draws them on one sheet; export6.py puts them in the game
from bg4 import *; import bg4
F5.update({':':'. # . # .'})
def dollar(s,x,y,m,l,sc=2): text(s,'S',x,y,m,l,True,sc); s.r(x+sc,y-sc+sc//2,sc,sc,m,l,True); s.r(x+sc,y+5*sc-sc//2,sc,sc,m,l,True); return x+4*sc
def skyl(s,r,y0,hmin,hmax,mat='plum',lv=1.2,win=38,x0=0,x1=W):
    x=x0
    while x<x1:
        w=r.randint(10,24); h=r.randint(hmin,hmax); s.r(x,y0-h,w,h,mat,lv); s.r(x,y0-h,w,1,mat,lv+1.4)
        for _ in range(h*w//win): s.px(x+2+r.randint(max(1,w-3)),y0-h+3+r.randint(max(1,h-5)),'yellow',5,True)
        x+=w
def roof():   # over the Lucky Bowl. There's no railing
    s=C('night',2); yy,xx=np.mgrid[0:H,0:W]; r=np.random.RandomState(211); s.l=1.1+np.clip(yy/70,0,1)*2.3
    for _ in range(70): s.px(r.randint(0,W),r.randint(0,44),'cream',r.choice([3,4,5]))
    s.el(212,18,10,10,'cream',5,True); s.el(209,16,8.4,8.4,'cream',6,True); s.px(207,13,'cream',4,True); s.px(214,20,'cream',4,True); s.light(212,18,60,50,1.1)
    # the bridge, a long way off
    for x in(34,74): s.r(x,34,2,30,'red',3.2); s.px(x,32,'red',5,True)
    for x in range(8,100): 
        y=36+((x-54)/20)**2*5 if 34<=x<=75 else 36+abs(x-(34 if x<34 else 75))*.9; 
        if y<58: s.px(x,y,'red',2.8)
    s.r(0,58,110,1,'red',3.4); [s.px(x,57,'yellow',5,True) for x in range(3,110,9)]
    skyl(s,r,70,12,40,'plum',1.0,30,104,W); skyl(s,r,76,5,15,'night',1.0,26)
    # tar paper, a parapet and things that live up here
    s.r(0,74,W,30,'asph',2.7); s.r(0,70,W,5,'brick',3.2); s.r(0,69,W,2,'concrete',4.8); [s.r(x,71,1,4,'brick',1.8) for x in range(5,W,9)]
    for y in(83,92,100): s.r(0,y,W,1,'asph',1.8)
    for _ in range(90): s.px(r.randint(W),r.randint(77,104),'asph',r.choice([2.2,3.8]))
    # a water tank
    s.r(150,24,34,30,'wood',2.8); [s.r(x,24,1,30,'wood',1.7) for x in range(154,184,5)]; s.r(150,30,34,1,'steel',3.6); s.r(150,44,34,1,'steel',3.6); s.poly([(147,24),(167,11),(187,24)],'red',2.6); s.r(147,24,40,1,'red',4); s.light(184,34,14,40,1.1)
    for x in(153,179): s.r(x,54,3,22,'steel',2.4)
    s.ln(154,56,180,74,'steel',2); s.ln(180,56,154,74,'steel',2)
    # an aerial, a vent, somebody's washing and somebody's tomatoes
    s.r(232,36,2,38,'steel',3); [s.r(232-k,38+k*3,2+k*2,1,'steel',3.8) for k in range(1,7,2)]
    s.r(12,64,14,14,'steel',3.2); s.r(10,62,18,3,'steel',4.6); s.r(14,68,10,1,'steel',1.6); s.r(14,71,10,1,'steel',1.6); [s.el(18+k*3,56-k*6,4+k,3+k*.8,'plum',3.4-.3*k) for k in range(3)]
    s.ln(40,40,146,44,'cream',3)
    for x,m,w,h in((48,'yellow',12,15),(64,'dark',10,10),(78,'cream',13,17),(122,'pink',8,7),(133,'teal',9,13)): y=40+int((x-40)*4/106); s.r(x,y+1,w,h,m,4 if m!='dark' else 2.6); s.r(x,y+1,w,1,m,5.4 if m!='dark' else 3.4); s.r(x+w-2,y+2,2,h-1,m,2.8 if m!='dark' else 1.6); s.px(x+1,y,'wood',5); s.px(x+w-2,y,'wood',5)
    s.r(198,80,34,9,'wood',3); s.r(198,80,34,1,'wood',4.8); [s.ln(203+k*7,80,201+k*7+k%2*4,68,'green',4) for k in range(5)]; [s.el(203+k*7,73,3.6,3.4,'green',3.4+.4*(k%2)) for k in range(5)]; [s.el(a,b,1.8,1.8,'red',4.6) for a,b in((204,75),(211,72),(224,76))]
    bulbs(s,0,16,150,22,9,9,('yellow','orange','pink')); lantern(s,112,66,'red'); s.light(112,68,70,46,1.4); s.colour(112,68,90,56,(255,130,70),.34); s.colour(230,20,90,70,(150,170,255),.16); return s.out(0)
def slip():   # one way. One seat
    s=page(); s.poly([(34,18),(222,12),(226,82),(38,90)],'dark',0.6); s.poly([(32,14),(220,8),(224,78),(36,86)],'cream',5.4); s.poly([(32,14),(220,8),(221,22),(33,28)],'teal',3.2,True)
    [s.el(33+k*.06,17+k*8.2,1.6,1.6,'dark',1,True) for k in range(9)]; [s.el(222+k*.3,12+k*8,1.6,1.6,'dark',1,True) for k in range(9)]
    def tx(t,x,y,m,l,sc=1): text(s,t,x,y-int((x-32)*6/188),m,l,True,sc)
    tx('GOODBYE LINES',42,18,'cream',6); tx('ADMIT ONE',176,18,'cream',6)
    tx('FROM',46,34,'concrete',2); tx('SAN FERRO',46,42,'dark',0,2); tx('TO',46,58,'concrete',2); tx('ANYWHERE',46,66,'dark',0,2)
    for y in range(32,84,3): s.px(150,y-4,'concrete',3,True)
    tx('ONE WAY',158,34,'red',3,2); tx('1 SEAT',160,52,'dark',0,2); tx('TUESDAY',164,70,'concrete',2)
    return s.out(0)
def slipb():   # the other side of it, which nobody had turned over
    s=page(); s.poly([(34,12),(222,6),(226,76),(38,84)],'dark',0.6); s.poly([(32,8),(220,2),(224,72),(36,80)],'cream',6)
    def tx(t,x,y,m,l,sc=1): text(s,t,x,y-int((x-32)*6/188),m,l,True,sc)
    rows=(('1 SEAT','40.00'),('CHANGED HER MIND','-29.00')); tx('GOODBYE LINES. CUSTOMER COPY',44,17,'concrete',2)
    for i,(a,b) in enumerate(rows): tx(a,46,27+i*9,'dark',1); tx(b,200-twidth(b),27+i*9,'dark',1)
    [tx('.',x,42,'concrete',2) for x in range(46,202,5)] if '.' in F5 else None
    tx('REFUND',46,50,'dark',0,2); (lambda x0: text(s,'11.00',dollar(s,x0,50-int((x0-32)*6/188),'red',3),50-int((x0-32)*6/188),'red',3,True,2))(202-twidth('S11.00',2)); tx('TUESDAY 4:15 P.M. SEAT NOT USED',46,66,'concrete',2)
    return s.out(0)
def coupon():   # two for one. Everything that matters stays clear of the caption
    s=page()
    for k in range(0,196,6): s.r(30+k,2,3,1,'concrete',4,True); s.r(30+k,84,3,1,'concrete',4,True)
    for k in range(0,82,6): s.r(28,3+k,1,3,'concrete',4,True); s.r(227,3+k,1,3,'concrete',4,True)
    s.poly([(34,5),(222,5),(222,81),(34,81)],'yellow',5.6,True); s.r(34,5,188,13,'pink',3,True); mid(s,'DR. SCOPE. WE GO THERE',128,9,'cream',6)
    mid(s,'2 FOR 1',128,22,'red',3,True,3); mid(s,'COLONOSCOPY',128,40,'dark',0,True,2)
    s.r(50,53,156,1,'concrete',3,True); text(s,'NAMES',50,59,'concrete',2,True); text(s,'NEATO & NYX',84,56,'night',3,True,2); mid(s,'ONE EACH. BRING A SISTER',128,71,'concrete',2)
    for x,y in((40,22),(206,24),(44,44),(208,44)): star(s,x+3,y+3,'orange',4,.8)
    return s.out(0)
def hatcard():   # Big Teddy's
    s=C('red',1.6); r=np.random.RandomState(231); yy,xx=np.mgrid[0:H,0:W]; [s.r(x,0,8,78,'red',2.2) for x in range(0,W,16)]
    s.r(0,76,W,28,'wood',3.4); s.r(0,76,W,2,'wood',5.2); [s.r(0,y,W,1,'wood',2.2) for y in(86,95)]
    s.cone(128,0,104,18,110,2.2)
    s.el(128,78,74,11,'dark',.8); s.el(128,74,72,11,'plum',3.4); s.el(128,72,72,10,'plum',4.6); s.el(128,73,46,6,'plum',2)
    s.poly([(88,72),(92,40),(102,26),(118,30),(128,35),(140,29),(156,25),(165,40),(168,72)],'plum',3.8); s.poly([(92,70),(96,42),(104,30),(112,32),(104,70)],'plum',5.2); s.poly([(118,30),(128,35),(140,29),(134,44),(124,46)],'plum',2.4); s.el(128,72,40,5,'plum',3.6)
    s.poly([(89,60),(167,59),(168,72),(88,73)],'yellow',4.6)
    for _ in range(40): x,y=89+r.randint(76),60+r.randint(11); s.el(x,y,2.2,1.6,'wood',1); s.px(x,y,'orange',4)
    for k in range(26): t=k/25; x=160+t*44; y=58-t*44+12*t*t; w=9*np.sin(np.pi*min(1,t*1.05+.08)); s.ln(x-w*.5,y+w*.7,x+w*.5,y-w*.7,'pink' if k%7 else 'orange',5 if k%3 else 4)
    s.ln(160,58,203,24,'cream',5); s.el(160,62,3,3,'yellow',6,True)
    for k,(x,y) in enumerate(((36,84),(44,80),(52,85))): s.poly([(x,y),(x+15,y-4),(x+19,y+12),(x+4,y+16)],'cream',5.4-k*.4); s.px(x+5,y+3,'red' if k%2 else 'dark',3)
    for k in range(4): s.el(214,90-k*3,10,3,'yellow' if k%2 else 'red',4.6); s.el(214,89-k*3,10,3,'yellow' if k%2 else 'red',5.4)
    s.colour(128,40,120,80,(255,190,120),.2); return s.out(0)
def valdoor():   # from the inside
    s=C('wood',2); r=np.random.RandomState(241); s.r(0,0,W,78,'plum',2.6); [s.r(x,0,6,78,'plum',3.0) for x in range(0,W,12)]; [s.px(x+2+6*(y//10%2),y,'pink',4) for x in range(0,W,12) for y in range(5,76,10)]
    s.r(0,78,W,26,'wood',3); [s.r(0,y,W,1,'wood',2) for y in(85,93,101)]; s.r(0,75,W,3,'cream',3.4)
    s.r(92,2,66,78,'cream',3.6); s.r(97,6,56,74,'teal',2.8); s.r(97,6,56,1,'teal',4.6); s.r(97,6,1,74,'teal',4.2)
    for y,h in((12,26),(44,30)): s.r(103,y,44,h,'teal',2.2); s.r(103,y,44,1,'teal',1.2); s.r(103,y+h-1,44,1,'teal',4.2)
    s.el(146,46,3.4,3.4,'yellow',5); s.px(145,45,'cream',6); s.r(138,30,15,8,'yellow',4.6); s.r(138,30,15,1,'yellow',6); s.r(150,31,9,5,'steel',5); s.r(141,32,4,4,'dark',1); s.light(146,34,26,22,.9)
    s.poly([(107,15),(139,13),(140,24),(108,26)],'cream',5.6); mid(s,"VAL'S",124,17,'pink',3,True,1)   # Nyx made the sign
    # a bed, a proper one; a heater that's on; one shoe on a shelf
    s.r(170,52,86,26,'pink',3.2); s.r(170,52,86,4,'pink',5); s.r(222,44,34,12,'cream',5); s.r(222,44,34,2,'cream',6); s.r(170,78,86,4,'wood',2); [s.el(180+k*13,66,5,3,'yellow',3.4) for k in range(4)]
    s.r(8,50,44,28,'steel',3); [s.r(11+k*6,53,3,22,'orange',5,True) for k in range(7)]; s.light(30,62,60,44,1.5); s.colour(30,64,74,54,(255,130,50),.5); s.el(40,45,8,4,'orange',4); s.el(36,42,3.4,3,'dark',1.4); s.el(44,45,6,3,'dark',1.6)   # and somebody's found it
    s.r(184,20,54,3,'wood',5); s.poly([(192,20),(193,11),(198,9),(206,16),(212,18),(212,20)],'pink',5,True); s.r(192,12,2,8,'pink',4,True); s.r(222,10,8,10,'green',3.4); [s.ln(226,10,221+k*3,2+k%2*3,'green',4.4) for k in range(4)]
    s.light(124,30,120,70,.5); return s.out(0)
def deed():   # three names and a paw, on the one line
    s=page(); s.poly([(40,1),(216,-1),(218,102),(38,103)],'cream',6,True); s.r(44,3,168,1,'yellow',3,True); s.r(44,98,168,1,'yellow',3,True); s.r(44,3,1,95,'yellow',3,True); s.r(211,3,1,95,'yellow',3,True)
    mid(s,'BILL OF SALE',128,7,'dark',0,True,2); text(s,'THE WHOLE STREET',52,21,'concrete',2,True)
    for i,(a,b) in enumerate((('LUCKY BOWL','YES'),('THE PINK PELICAN','YES'),('ONE LAMP POST','YES'))): text(s,a,52,28+i*7,'dark',1,True); text(s,b,204-twidth(b),28+i*7,'dark',1,True)
    s.r(50,50,156,13,'orange',4,True); text(s,'PRICE',55,54,'cream',6,True); text(s,'11',dollar(s,96,52,'cream',6),52,'cream',6,True,2)
    text(s,'SOLD TO',52,67,'concrete',2,True); text(s,'NEATO',54,75,'red',2,True); text(s,'NYX!!',84,74,'orange',3,True); text(s,'VAL',112,75,'plum',4,True); s.r(52,82,102,1,'dark',2,True)
    s.el(141,79,3.2,2.6,'dark',0,True); [s.el(137+k*2.7,75-(k in(1,2)),1.1,1.3,'dark',0,True) for k in range(4)]   # she was asked nicely
    s.el(187,66,17,15,'red',4,True); s.el(187,66,15,13,'cream',6,True); s.el(187,66,13,11,'red',4,True); s.el(187,66,12,10,'cream',6,True); mid(s,'SOLD',187,64,'red',4); return s.out(0)
R6=dict(roof=roof,slip=slip,slipb=slipb,coupon=coupon,hatcard=hatcard,valdoor=valdoor,deed=deed)
if __name__=='__main__':
    from PIL import Image
    im=Image.new('RGB',(W*4+6,(H*2+6)*4)); 
    for i,(n,f) in enumerate(R6.items()): im.paste(Image.fromarray(f()[:104]).resize((W*2,H*2),0),((i%2)*(W*2+6),(i//2)*(H*2+6)))
    im.save('/tmp/plots/bg6.png')

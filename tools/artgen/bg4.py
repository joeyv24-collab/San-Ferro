# rooms for chapters two and three. python3 bg4.py draws them all on one sheet; export5.py puts them in the game
from bg3 import *; import bg, bg2, bg3
from bg2 import lantern
F5.update({'&':'.#. #.# .#. #.# .##','"':'#.# #.# ... ... ...','+':'... .#. ### .#. ...','(':'.# #. #. #. .#',')':'#. .# .# .# #.','*':'#.# .#. #.# ... ...','#':'#.# ### #.# ### #.#'})
def mid(s,t,cx,y,m,l,g=True,sc=1): text(s,t,int(cx-twidth(t,sc)//2),y,m,l,g,sc)
def bulbs(s,x0,y0,x1,y1,n,sag,ms=('yellow',)):
    for i in range(41): t=i/40; x=x0+(x1-x0)*t; y=y0+(y1-y0)*t+sag*4*t*(1-t); s.px(x,y,'dark',1)
    for i in range(n): t=(i+.5)/n; x=x0+(x1-x0)*t; y=y0+(y1-y0)*t+sag*4*t*(1-t); s.el(x,y+2,2,2.4,ms[i%len(ms)],5,True); s.light(x,y+4,16,18,.7)
def gunshop():   # Pew & Sons. The other three sons are on the wall
    s=C('wood',2); r=np.random.RandomState(101); s.r(0,0,W,76,'wood',2.3)
    for x in range(0,W,15): s.r(x,0,1,76,'wood',1.4); s.r(x+1,0,1,76,'wood',2.9)
    def rifle(x,y,w,m='wood'):
        s.r(x,y,w,2,'steel',3.6); s.r(x+w*0.55,y-1,w*.24,4,'steel',2.6); s.poly([(x+w*.72,y),(x+w,y+1),(x+w,y+7),(x+w*.78,y+3)],m,3.6); s.r(x+w*.35,y+1,w*.25,2,m,3.8); s.r(x+w*.58,y-3,w*.13,2,'dark',1)
    s.r(4,8,112,46,'green',1.5); s.r(4,8,112,1,'wood',4); s.r(4,53,112,2,'wood',4)
    for k,(y,w) in enumerate(((14,92),(25,70),(36,96),(46,64))): rifle(12+k%2*10,y,w); s.px(18+k%2*10,y+2,'yellow',5); s.px(70,y+2,'yellow',5)
    # four portraits. Three of them have got a black ribbon on
    s.r(124,6,62,1,'yellow',3)
    for k in range(4):
        x=126+k*15; s.r(x,12,13,17,'yellow',2.8); s.r(x+1,13,11,15,'teal',2.6); s.el(x+6.5,19,3,3.6,'cream',4.6); s.r(x+3,23,7,5,'orange',3.4); s.r(x+3,15,7,2,'orange',4.6)
        if k<3: s.ln(x+8,13,x+12,17,'dark',0); s.ln(x+7,13,x+12,18,'dark',0); s.ln(x+6,13,x+12,19,'dark',0)
    mid(s,'PEW & SONS',156,33,'yellow',5); s.r(138,41,36,9,'cream',5); mid(s,'SON',156,43,'red',3)
    s.r(192,8,58,30,'red',3.4); s.r(192,8,58,1,'red',5); mid(s,'CLOSING DOWN',221,12,'cream',6); mid(s,'SALE',221,20,'yellow',5,True,2)
    s.r(196,42,50,11,'cream',5); mid(s,'2ND YEAR',221,45,'dark',1)
    # shelves of shells
    s.r(122,60,130,2,'wood',4.4)
    for i in range(14): x=124+i*9; s.r(x,54,7,6,['red','teal','yellow','orange'][r.randint(4)],3.6); s.r(x,54,7,1,'cream',5)
    s.r(0,76,W,4,'wood',5.2); s.r(0,80,W,24,'wood',2); s.r(10,84,110,16,'glass',2,True)
    for i in range(7): x=16+i*15; s.r(x,91,9,2,'steel',4,True); s.r(x+6,92,3,4,'steel',3,True); s.r(x-1,97,11,1,'red',3,True)
    s.r(10,84,110,1,'glass',5,True); s.ln(22,99,36,84,'glass',4,True); s.light(70,30,90,50,1.0); s.light(210,40,70,50,.7); s.colour(128,40,150,70,(255,200,120),.2); return s.out(-.1)
def block():   # Deacon's. Those are the Mark Threes
    s=C('night',1); r=np.random.RandomState(111); yy,xx=np.mgrid[0:H,0:W]; s.l=1.0+yy/H*2.4
    for _ in range(30): s.px(r.randint(0,W),r.randint(0,24),'cream',r.choice([3,4,5]))
    cols=['plum','teal','brick','steel','plum','brick']
    for i,(x,t,w) in enumerate(((0,26,40),(40,18,44),(84,30,40),(124,22,46),(170,14,42),(212,26,44))):
        s.r(x,t,w,H,cols[i],2.0); s.r(x,t,w,2,'cream',2.6); s.poly([(x,t),(x+w//2,t-9),(x+w,t)],cols[i],1.5); s.r(x+w-1,t,1,H,cols[i],.6)
        for a in range(2):
            for b_ in range(2): on=r.rand()<.45; s.r(x+6+a*(w//2),t+7+b_*16,w//4,10,'yellow' if on else 'night',4.4 if on else 1.6,on); s.r(x+6+a*(w//2),t+18+b_*16,w//4,1,'cream',3)
    for x0,y0,x1,y1 in((0,14,128,20),(128,20,W,10)): bulbs(s,x0,y0,x1,y1,8,10,('yellow','pink','teal'))
    # bunting on a mural wall, then the stacks
    s.r(0,74,W,30,'asph',2.4); s.r(0,74,W,2,'concrete',4)
    for x in(6,196):
        for k in range(2):
            y=30+k*26; s.r(x,y,54,25,'dark',1.6); s.r(x,y,54,1,'dark',3.6); s.r(x,y,1,25,'dark',3)
            for cx in(x+14,x+40): s.el(cx,y+13,10,10,'steel',2.2); s.el(cx,y+13,8,8,'dark',1); s.el(cx,y+13,4,4,'orange',4.4); s.el(cx-1,y+12,1.4,1.4,'cream',5)
        s.r(x+18,24,18,6,'dark',1.4); [s.r(x+20+j*4,25,3,4,'orange',4.6,True) for j in range(4)]; s.light(x+27,50,40,50,.8)
    s.r(82,64,92,5,'steel',3.4); s.r(82,69,92,18,'dark',1.4); mid(s,'SAINTS',128,74,'yellow',5)
    for cx in(102,154): s.el(cx,62,15,4.4,'dark',1); s.el(cx,61.4,12,3.2,'dark',2.4); s.el(cx,61.4,4,1.4,'orange',5,True)
    s.r(121,58,14,6,'steel',2.4); [s.r(123+k*3,59+k%2,1,3,'teal',5,True) for k in range(4)]
    s.colour(128,64,130,60,(190,110,255),.26); s.colour(30,60,60,60,(255,120,40),.25); s.colour(226,60,60,60,(255,120,40),.25); return s.out(0)
def page(): s=C('plum',1.6); yy,xx=np.mgrid[0:H,0:W]; s.l+=1.2*np.clip(1-np.sqrt(((xx-128)/150)**2+((yy-52)/80)**2),0,1); return s
def star(s,x,y,m,l,k=1): s.poly([(x+q[0]*k,y+q[1]*k) for q in((0,-6),(2,-2),(6,-2),(3,1),(4,6),(0,3),(-4,6),(-3,1),(-6,-2),(-2,-2))],m,l,True)
def onestar():   # the review
    s=page(); x=40; w=176; s.r(x-4,-4,w+8,H+8,'dark',1,True); s.r(x,0,w,H,'dark',3,True); s.r(x,0,w,14,'pink',3,True); text(s,'SOUNDPILE',x+6,5,'cream',6,True); text(s,'11 PLAYS',x+w-6-twidth('11 PLAYS'),5,'cream',6,True)
    s.r(x+8,20,44,44,'orange',3,True); s.el(x+30,42,18,18,'dark',0,True); s.el(x+30,42,7,7,'orange',5,True); s.el(x+30,42,1.6,1.6,'dark',0,True)
    text(s,'MOTHER',x+60,21,'cream',6,True,2); text(s,'DEACON',x+60,35,'pink',5,True); text(s,'1 TRACK. 74 MINUTES',x+60,45,'steel',5,True)
    for i in range(34): h=2+int(7*abs(np.sin(i*.9)*np.cos(i*.37))); s.r(x+60+i*3,61-h,2,h,'pink' if i<4 else 'steel',4 if i<4 else 3,True)
    s.r(x+6,68,w-12,32,'cream',6,True)
    for k in range(5): star(s,x+17+k*14,77,'orange' if k==0 else 'concrete',4 if k==0 else 5)
    text(s,'"TOO LOUD."',x+12,88,'dark',0,True); text(s,'9 MINUTES AGO',x+w-12-twidth('9 MINUTES AGO'),88,'concrete',3,True); return s.out(0)
def squad():   # Ortiz's corner. Everything on that spike's been paid
    s=C('concrete',2.6); r=np.random.RandomState(121); s.r(0,0,W,72,'concrete',3.1); s.r(0,40,W,32,'teal',2.2); s.r(0,39,W,2,'concrete',4.6)
    for k in range(5): s.r(4,4+k*6,66,5,'glass',1.6+.2*k); 
    s.r(2,2,70,36,'night',2) ; [s.r(4,5+k*4,66,2,'cream',3.6) for k in range(8)]; s.r(70,2,2,36,'steel',4); s.colour(36,24,60,40,(120,160,255),.22)
    # the board
    s.r(82,6,82,42,'wood',4); s.r(84,8,78,38,'orange',2.6)
    for x,y,w,h,m in((88,11,14,16,'cream'),(106,13,18,12,'yellow'),(130,10,14,17,'cream'),(148,15,11,13,'pink'),(92,31,20,11,'cream'),(118,29,14,14,'teal'),(138,31,19,12,'cream')): s.r(x,y,w,h,m,4.8); s.px(x+w//2,y,'red',4); s.r(x+2,y+3,w-4,1,'dark',3); s.r(x+2,y+6,w-6,1,'dark',3)
    for a,b in(((95,12),(137,11)),((137,11),(125,30)),((125,30),(100,32))): s.ln(a[0],a[1],b[0],b[1],'red',4)
    s.r(176,5,70,25,'cream',4.8); s.r(176,5,70,8,'red',3.2); mid(s,'RETIREMENT IN',211,7,'cream',6); mid(s,'3 WEEKS',211,17,'dark',1,False,2)
    for k in range(3): s.r(180+k*22,34,20,40,'steel',2.6+.3*(k%2)); [s.r(183+k*22,38+j*11,14,8,'steel',3.8) for j in range(3)]; [s.r(189+k*22,41+j*11,4,1,'dark',1) for j in range(3)]
    # desk
    s.r(0,72,W,5,'wood',5); s.r(0,77,W,27,'wood',2.3); s.r(16,62,34,10,'cream',4.6); s.r(18,60,34,2,'cream',5.6); [s.r(18+(k%2),62+k*2,30,1,'concrete',3) for k in range(5)]
    s.r(66,48,1,24,'steel',5); s.r(61,71,11,2,'steel',4)
    for k in range(6): s.poly([(60+k%2*2,69-k*3),(74-k%3,67-k*3),(75,69-k*3),(61,71-k*3)],'cream',5.4 if k%2 else 4.4)
    s.r(84,62,14,10,'cream',5); s.r(98,64,3,6,'cream',4); s.r(84,62,14,2,'wood',1.6); s.el(120,69,9,4,'pink',4.4); s.el(120,68,3,1.4,'wood',2); s.r(140,58,24,14,'dark',1.6); s.r(142,60,20,8,'green',4,True); s.light(120,40,120,70,.5); s.colour(206,20,70,50,(255,230,160),.14); return s.out(-.05)
def receipt():   # one (1) bribe
    s=page(); s.poly([(70,0),(186,0),(186,97),(180,104),(174,97),(168,104),(162,97),(156,104),(150,97),(144,104),(138,97),(132,104),(126,97),(120,104),(114,97),(108,104),(102,97),(96,104),(90,97),(84,104),(78,97),(70,104)],'cream',6,True); s.r(70,0,2,97,'cream',5,True)
    mid(s,'S.F.P.D.',128,5,'dark',0,True,2); mid(s,'DET. ORTIZ. CASH DESK',128,19,'concrete',2)
    for y in(27,69): [s.r(x,y,4,1,'concrete',3,True) for x in range(76,180,7)]
    for i,(a,b) in enumerate((('1 X BLIND EYE','36.00'),('SALES TAX','4.00'),('TIP','NO'))): text(s,a,76,33+i*11,'dark',1,True); text(s,b,180-twidth(b),33+i*11,'dark',1,True)
    text(s,'PAID',76,75,'dark',0,True,2); text(s,'$40',180-twidth('$40',2),75,'dark',0,True,2); mid(s,'NO REFUNDS. NO QUESTIONS',128,89,'concrete',2)
    for a in((139,49,178,61),): 
        x0,y0,x1,y1=a
    for t,x,y in(('PAID IN FULL',132,58),): s.r(x-3,y-4,twidth(t)+6,13,'red',4,True); s.r(x-2,y-3,twidth(t)+4,11,'cream',6,True); text(s,t,x,y,'red',4,True)
    return s.out(0)
def dome():   # the Sage Collective
    s=C('cream',3); yy,xx=np.mgrid[0:H,0:W]; s.r(0,0,W,W,'teal',3.6); s.l=3.4+1.2*np.clip(1-np.sqrt(((xx-128)/120)**2+((yy-10)/80)**2),0,1)
    for k in range(-8,9): s.ln(128,-14,128+k*26,78,'wood',3.4,t=2)
    for y,rx in((16,60),(40,104)): 
        for a in range(60): t=np.pi*a/59; s.r(128+rx*np.cos(t),y+10-16*np.sin(t),3,2,'wood',3)
    s.el(128,6,20,9,'yellow',5,True); s.light(128,10,90,70,1.0)
    s.r(0,74,W,30,'wood',3.2); [s.r(0,y,W,1,'wood',2.2) for y in(80,88,97)]; s.el(128,92,84,11,'pink',3.2); s.el(128,92,74,9,'pink',4.2); s.el(128,92,56,6.5,'orange',4.4); s.el(128,92,38,4.4,'yellow',4.4)
    def cry(x,y,h,m): s.poly([(x-h*.32,y),(x-h*.4,y-h*.6),(x,y-h),(x+h*.36,y-h*.62),(x+h*.3,y)],m,4,True); s.poly([(x-h*.32,y),(x-h*.4,y-h*.6),(x-h*.05,y-h*.5),(x-h*.05,y)],m,5,True); s.ln(x-h*.05,y-h*.5,x,y-h,m,6,True); s.light(x,y-h*.5,h*1.6,h*1.4,.6)
    s.r(8,62,62,14,'wood',4); s.r(8,62,62,2,'wood',5.4); cry(20,62,26,'pink'); cry(36,62,18,'teal'); cry(50,62,30,'glass'); cry(63,62,14,'pink')
    s.r(188,60,60,16,'wood',4); s.r(188,60,60,2,'wood',5.4); cry(200,60,20,'yellow'); cry(214,60,28,'glass'); cry(238,60,22,'pink')
    s.r(192,66,52,8,'cream',5.6); mid(s,'AIR $60',218,68,'red',3)
    for x in(84,172): s.r(x,18,2,16,'wood',2.4); s.el(x+1,38,8,6,'green',3.4); [s.ln(x+1,40,x-8+k*4,54+k%3*4,'green',4) for k in range(5)]
    s.poly([(104,62),(152,62),(158,74),(98,74)],'plum',4); s.r(104,60,48,3,'plum',5.4); s.el(128,52,8,9,'yellow',4.4); s.el(128,42,4.6,4.6,'yellow',5); s.r(121,58,15,3,'yellow',3.4)   # somebody gold, sat very still
    s.colour(128,30,140,80,(255,190,220),.2); return s.out(0)
def dock():   # after dark, off Pier Row
    s=C('night',2); yy,xx=np.mgrid[0:H,0:W]; r=np.random.RandomState(141); s.l=1.2+np.clip((yy-5)/50,0,1)*1.9; s.r(0,56,W,48,'night',1.4)
    for _ in range(44): s.px(r.randint(0,W),r.randint(0,34),'cream',r.choice([3,4,5]))
    s.el(44,16,9,9,'cream',5,True); s.el(47,14,7.4,7.4,'night',2); 
    for x,w,h in((120,16,14),(134,12,24),(146,18,18),(164,10,32),(174,16,22),(190,14,28),(204,20,15),(224,12,21),(236,20,12)):
        s.r(x,56-h,w,h,'plum',1.2); 
        for _ in range(h*w//26): s.px(x+1+r.randint(w-2),57-h+r.randint(max(1,h-3)),'yellow',5,True)
    for _ in range(90): x,y=r.randint(0,W),r.randint(58,90); s.r(x,y,r.randint(3,12),1,'night',3.2)
    for x in(140,169,197,230): [s.r(x-3+r.randint(4),58+j*3,r.randint(3,8),1,'yellow',4,True) for j in range(7)]
    [s.r(36+r.randint(12),58+j*3,r.randint(4,10),1,'cream',4.6,True) for j in range(9)]
    # the boat
    s.poly([(150,66),(246,62),(238,84),(162,84)],'cream',4.6); s.poly([(152,74),(243,71),(238,84),(162,84)],'red',3.4); s.r(176,56,40,9,'glass',2.6); s.r(176,55,42,2,'cream',5.4); s.ln(232,62,232,34,'steel',4.6); s.el(232,34,2,2,'red',5,True); mid(s,'NAMASTE',202,69,'dark',1)
    for x in(182,194,206): s.el(x,60,2.6,3,'cream',4.4)
    # planks and posts
    s.r(0,84,W,20,'wood',2.8); s.r(0,84,W,1,'wood',5); [s.r(x,85,1,19,'wood',1.4) for x in range(7,W,13)]
    for x in(20,120,248): s.r(x-4,68,8,24,'wood',3.2); s.r(x-4,68,8,2,'wood',5); s.r(x-4,68,1,24,'wood',4.4)
    s.r(62,46,3,40,'dark',2); s.el(63,44,5,5,'yellow',5,True); s.light(63,50,60,60,2.0); s.colour(63,60,66,56,(255,190,90),.4)
    for x,m in((84,'orange'),(94,'teal'),(103,'pink')): s.r(x,76,9,12,m,3.4); s.r(x,76,9,1,m,5); s.r(x+3,74,3,2,'dark',2)   # the luggage. It rustles
    return s.out(0)
def flam(s,x,y,m,l,g=False):   # the lamp
    pts=[(0,26),(2,20),(8,18),(14,20),(16,24),(12,28),(4,29)]; s.poly([(x+a,y+b) for a,b in pts],m,l,g)
    for a,b in(((3,22),(0,14)),((0,14),(3,7)),((3,7),(7,5)),((7,5),(8,9))): s.ln(x+a[0],y+a[1],x+b[0],y+b[1],m,l,g,2)
    s.r(x+7,y+9,3,3,'dark',1,g); s.ln(x+8,y+28,x+8,y+42,m,l,g); s.ln(x+12,y+28,x+12,y+35,m,l,g); s.ln(x+12,y+35,x+8,y+37,m,l,g); s.r(x+2,y+42,13,3,'yellow',3.6,g)
def office(gone=False):   # Richie's. The lamp's worth more than the building
    s=C('wood',2); r=np.random.RandomState(151); s.r(0,0,W,74,'red',1.7 if not gone else 1.3)
    for x in range(0,W,14): s.r(x,0,6,74,'red',2.3 if not gone else 1.7); s.px(x+2,12+(x*7)%50,'yellow',3)
    s.r(0,48,W,26,'wood',2.4); s.r(0,47,W,2,'wood',4.2); [s.r(x,50,1,24,'wood',1.4) for x in range(0,W,22)]
    for x,y,w,h in((14,8,30,24),(50,12,20,16)): 
        if not gone or x==50: s.r(x,y,w,h,'yellow',3); s.r(x+2,y+2,w-4,h-4,'teal',3); s.el(x+w/2,y+h/2,4,5,'cream',4.6); s.r(x+w/2-4,y+h-6,8,4,'orange',4)
        else: s.r(x,y,w,h,'red',3.0); s.px(x+w//2,y-2,'steel',5)
    s.r(188,6,56,36,'night',2); s.r(188,6,56,1,'wood',4); s.r(215,6,2,36,'wood',3)
    for k in range(7): s.r(189,8+k*5,54,2,'cream',3.2 if not gone else 4.2)
    if gone: s.light(214,30,90,70,1.7); s.colour(214,40,110,80,(255,220,170),.3)
    # the desk, and a safe he can't open
    s.r(0,74,W,30,'wood',1.6); s.r(70,62,122,6,'wood',4.8); s.r(74,68,114,30,'wood',3); s.r(78,72,34,11,'wood',3.8); s.r(78,85,34,11,'wood',3.8); s.r(150,72,34,24,'wood',3.8); s.px(95,77,'yellow',5); s.px(95,90,'yellow',5); s.px(167,80,'yellow',5)
    s.r(10,58,38,34,'steel',2.6); s.r(12,60,34,30,'steel',3.4); s.el(30,75,7,7,'steel',4.8); s.el(30,75,4,4,'dark',2); s.r(18,70,2,10,'yellow',4)
    if not gone:
        flam(s,80,16,'pink',5,True); s.light(90,38,80,60,1.5); s.colour(90,40,90,64,(255,90,160),.5); s.r(128,54,14,8,'dark',1.4); [s.r(160,60-k*2,18,2,'green',3.4+k%2) for k in range(4)]; s.el(148,60,4,2,'steel',4)
        s.ln(146,59,152,57,'wood',4); 
    else:
        s.el(90,62,8,2,'dark',2.4); s.r(124,58,26,5,'cream',6); [s.r(127,59+k,16,1,'concrete',3) for k in(0,2)]; s.ln(56,92,74,96,'dark',1); [s.r(x,y,5,2,'cream',5) for x,y in((60,98),(200,94),(214,99),(38,97))]
    return s.out(0)
def thelist():   # seven names
    s=C('wood',2.2); [s.r(0,y,W,1,'wood',1.2) for y in range(0,H,11)]; s.poly([(60,2),(190,-2),(194,101),(64,105)],'yellow',5.6,False); [s.r(66,y,122,1,'teal',4.4) for y in range(28,104,10)]; s.r(76,0,1,104,'red',4)
    text(s,'PEOPLE I OWE',82,5,'red',3,True,2 if twidth('PEOPLE I OWE',2)<108 else 1); s.r(82,15 if twidth('PEOPLE I OWE',2)>=108 else 17,70,1,'red',3)
    for i,(a,b) in enumerate((('SONNY','A GUN'),('DEACON','SPEAKERS'),('ORTIZ','TICKETS'),('SAGE','"CRYSTALS"'),('MO','212 SOUPS'),('GRAN','A CAR'),('LIONEL','THE LAMP'))):
        y=22+i*10; text(s,a,82,y,'dark',0); text(s,b,184-twidth(b),y,'concrete',2); s.r(80,y+2,106,1,'red',4,True)
    s.light(128,50,140,80,.6); s.el(214,84,15,15,'cream',4.6); s.el(214,84,12,12,'wood',2); s.r(228,78,7,12,'cream',4); s.r(16,20,30,4,'yellow',3.6); s.poly([(46,20),(52,22),(46,24)],'cream',5); return s.out(0)
def newlock():   # the blue door
    s=C('brick',2); s.brick(0,0,W,90,lv=2.6,seed=5); r=np.random.RandomState(161); s.r(0,90,W,14,'concrete',3.4); s.r(0,90,W,1,'concrete',5)
    s.r(56,0,62,90,'wood',1.6); s.r(60,0,54,90,'night',3.4); s.fix[0:90,60:114]=False; s.m[0:90,60:114]=s.names.index('steel'); s.l[0:90,60:114]=2.2; s.r(64,2,46,38,'teal',2.6); s.r(64,2,46,1,'teal',4.4); s.r(64,46,46,38,'teal',2.6); s.r(64,46,46,1,'teal',4.4); s.r(60,0,54,0,'teal',3); s.colour(87,44,40,60,(60,120,255),.5)
    s.r(100,38,16,22,'yellow',4.6); s.r(100,38,16,1,'yellow',6); s.el(108,38,7,8,'steel',4.6); s.el(108,38,4.4,5.4,'teal',2); s.r(100,40,16,20,'yellow',4.6); s.el(108,48,2.4,2.4,'dark',0); s.r(107,48,2,6,'dark',0)   # the new one
    s.poly([(66,18),(106,14),(108,34),(68,38)],'orange',4.4,False); mid(s,'GRADUATED',87,23,'cream',6,True); s.colour(87,26,30,20,(255,120,40),.3)
    s.ln(60,56,38,28,'cream',4); s.el(34,18,14,17,'orange',4.6); s.el(29,12,4,5,'orange',6); s.poly([(31,35),(37,35),(34,31)],'orange',3.6); mid(s,'YAY',34,16,'cream',6)
    s.r(140,8,58,44,'wood',2.6); s.r(144,12,50,36,'night',2); s.r(168,12,2,36,'wood',3); lantern(s,216,20); lantern(s,240,14); s.r(132,60,78,11,'red',3.6); mid(s,'LUCKY BOWL',171,63,'yellow',5); s.poly([(130,71),(212,71),(218,78),(124,78)],'red',2.6)
    for k in range(3): s.r(4+k*17,76-k%2*4,16,14+k%2*4,'orange',2.6); s.r(4+k*17,76-k%2*4,16,1,'orange',4.6); s.r(10+k*17,76-k%2*4,3,14,'yellow',3.6)
    s.r(20,64,20,10,'yellow',3.2); [s.r(22+k*5,65,2,9,'dark',2) for k in range(4)]; s.light(90,40,120,80,.7); return s.out(0)
def lineup():   # again, please. Slower
    s=C('concrete',3.4); s.r(0,0,W,86,'concrete',4.2)
    for k,y in enumerate(range(6,86,13)): s.r(0,y,W,1,'dark',2.4); text(s,"%d'%d"%(6-k//2,6 if k%2==0 else 0),4,y+2,'dark',2.2); text(s,"%d'%d"%(6-k//2,6 if k%2==0 else 0),240,y+2,'dark',2.2)
    for y in range(6,84,3): s.r(0,y,3,1,'dark',3)
    s.r(0,86,W,18,'wood',3); s.r(0,86,W,1,'dark',1.6)
    for x,h,m in((32,52,'teal'),(66,58,'plum'),(192,55,'orange'),(224,49,'steel')): s.el(x,86-h+6,7,8,'plum',2.2); s.r(x-12,86-h+14,24,h-14,m,2.0); s.r(x-7,86-h+22,14,8,'cream',4.6); text(s,str('1245'[[32,66,192,224].index(x)]),x-1,86-h+24,'dark',1)
    s.cone(128,0,104,20,80,2.0); s.colour(128,50,90,80,(255,240,190),.2)
    for x,y in((106,94),(118,98),(136,93),(148,99),(128,96),(162,96)): s.r(x,y,8,4,'green',4); s.r(x+3,y+1,2,2,'green',5.4)
    return s.out(0)
def homeli2(price,look,bad=False):
    old=F5['H']; 
    if bad: F5['H']=F5['H']
    a=bg2.homeli(price,look); return a
def rules():   # what was on Doug's phone
    s=page(); x=30; w=196; s.r(x-4,-4,w+8,H+8,'dark',0,True); s.r(x,0,w,H,'cream',6,True); s.r(x,0,w,14,'orange',4,True); s.poly([(x+7,8),(x+13,3),(x+19,8)],'cream',6,True); s.r(x+9,8,9,4,'cream',6,True); text(s,'HOW THE PRICE WORKS',x+25,5,'cream',6,True); text(s,'AGENTS ONLY',x+w-5-twidth('AGENTS ONLY'),5,'yellow',5,True)
    L=(('SOMEBODY LOOKS','+10,000',1),('SOMEBODY LOOKS AGAIN','+10,000',1),('NOISE','-1,000,000',0),('SMELLS','-1,000,000',0),('CRIME','-1,000,000',0),('BAD NEIGHBORS','-1,000,000',0),('THE OWNER MOVES OUT','RESETS AT MIDNIGHT',2))
    for i,(a,b,u) in enumerate(L):
        y=18+i*10; s.r(x+6,y-2,w-12,9,'cream',5,True); m='green' if u==1 else 'red' if u==0 else 'concrete'; text(s,a,x+20,y,'dark',0,True); text(s,b,x+w-10-twidth(b),y,m,3 if u!=1 else 2,True)
        if u<2: s.poly([(x+9,y+5),(x+12,y),(x+15,y+5)] if u else [(x+9,y),(x+12,y+5),(x+15,y)],m,3 if u!=1 else 2,True)
        else: s.r(x+10,y+2,5,1,m,2,True)
    return s.out(0)
def lot(night=False):   # Val's parking lot. It's a nice one
    s=C('night',2); yy,xx=np.mgrid[0:H,0:W]; r=np.random.RandomState(171); b=np.tile(BAY,(H//4+1,W//4+1))[:H,:W]
    if not night: s.r(0,0,W,60,'plum',3); s.l=5.4-yy/60*1.6-.9*((xx-190)/200)**2; s.m[:60]=s.names.index('pink'); s.l[:60]=2.4+(yy[:60]/60)*2.6
    else:
        s.l=1.0+np.clip(yy/60,0,1)*1.6
        for _ in range(50): s.px(r.randint(0,W),r.randint(0,40),'cream',r.choice([3,4,5]))
    for x,w,h in((0,22,20),(20,16,31),(38,20,16),(62,14,26),(78,24,14),(108,18,22),(128,14,36),(144,22,18),(170,16,28),(190,20,15),(214,18,24),(234,22,18)):
        s.r(x,62-h,w,h,'plum',1.5 if not night else .9); [s.px(x+2+r.randint(w-3),64-h+r.randint(max(1,h-5)),'yellow',5,True) for _ in range(h*w//40)]
    s.r(128+2,30,10,7,'red',4,True); s.px(134,26,'red',5,True)   # you can see the building from here
    s.r(0,62,W,42,'asph',3 if not night else 2.2); s.r(0,62,W,1,'concrete',4); 
    for x in range(0,W,10): s.ln(x,46,x+5,62,'steel',3); s.ln(x+5,62,x+10,46,'steel',3)
    s.r(0,46,W,1,'steel',4.4)
    for x in range(-20,W+40,44): s.poly([(x,70),(x+2,70),(x-10,104),(x-14,104)],'cream',4.6)
    # her car: blankets, curtains, a plant
    s.poly([(18,74),(28,62),(66,62),(78,74)],'teal',2.4); s.r(8,73,82,16,'teal',3); s.r(8,73,82,1,'teal',5); s.poly([(24,73),(31,64),(46,64),(46,73)],'pink',4,True); s.poly([(49,73),(49,64),(64,64),(72,73)],'pink',4,True); [s.r(x,65,1,8,'pink',5,True) for x in(34,38,42,53,57,61)]; s.r(10,77,8,3,'yellow',5,True)
    for x in(24,72): s.el(x,90,8,8,'dark',.6); s.el(x,90,4,4,'steel',4)
    s.r(38,56,14,6,'orange',3); [s.ln(45,56,38+k*4,48+k%2*2,'green',4) for k in range(5)]
    s.r(206,20,3,64,'dark',2.4); s.r(186,18,43,10,'yellow',4.4); mid(s,'PARK HERE',207,21,'dark',0); 
    if night:
        # everybody, and the stove
        s.r(112,66,44,24,'steel',3); s.r(112,66,44,2,'steel',5); [s.el(122+k*12,66,5,1.6,'orange',5,True) for k in range(3)]; s.r(118,54,18,11,'dark',2); s.r(117,53,20,2,'steel',4.4); [s.el(126+k*3,46-k*5,4-k*.6,4-k*.6,'cream',4) for k in range(4)]; s.r(118,74,14,12,'dark',1); s.r(120,76,10,8,'orange',4.6,True)
        bulbs(s,60,30,206,22,10,10,('yellow','orange')); s.light(134,70,110,60,1.9); s.colour(134,66,120,62,(255,160,70),.42)
    else: s.colour(128,20,180,60,(255,140,90),.2); s.light(207,30,60,70,.5)
    return s.out(0)
def topfloor():   # Homeli. There's no chairs; chairs are a mindset
    s=C('cream',4.4); r=np.random.RandomState(181); s.r(0,0,W,76,'night',1.4)
    for _ in range(40): s.px(r.randint(0,W),r.randint(0,26),'cream',r.choice([3,4,5]))
    for x,w,h in((0,20,34),(18,14,22),(34,22,44),(58,12,28),(72,20,36),(94,14,20),(110,24,30),(136,14,46),(152,20,26),(174,14,38),(190,22,24),(214,16,42),(232,24,30)):
        s.r(x,76-h,w,h,'plum',1.4); [s.r(x+2+r.randint(w-4),78-h+r.randint(max(1,h-6)),2,1,'yellow',5,True) for _ in range(h*w//34)]
    for x in range(0,W,51): s.r(x,0,3,76,'steel',4.6)
    s.r(0,0,W,5,'cream',5.4); s.r(0,40,W,1,'steel',3.4)
    # the gratitude wall
    s.r(8,10,64,44,'wood',4.6); s.r(8,10,64,1,'wood',6); mid(s,'GRATITUDE',40,13,'dark',1)
    for i in range(15): x=12+(i%5)*12; y=21+(i//5)*10; s.r(x,y,9,8,['yellow','pink','teal','orange'][(i*3)%4],5); s.r(x+2,y+3,5,1,'dark',3)
    s.r(176,12,70,20,'orange',4.4,True); s.poly([(182,23),(189,16),(196,23)],'cream',6,True); s.r(184,23,10,6,'cream',6,True); text(s,'HOMELI',201,18,'cream',6,True); mid(s,'FEEL FREE TO LEAVE',211,36,'cream',5)
    s.r(0,76,W,28,'wood',4.4); [s.r(0,y,W,1,'wood',3.2) for y in(83,91,100)]; 
    for x,m in((30,'teal'),(108,'pink'),(200,'yellow')): s.el(x,90,18,10,m,3.4); s.el(x-3,86,14,6,m,4.4)   # beanbags
    s.r(146,50,1,26,'green',3); s.el(146,48,9,12,'green',3.6); s.el(143,44,5,7,'green',4.8); s.r(140,74,12,9,'cream',5); s.light(128,20,160,80,.7); s.colour(210,22,70,40,(255,140,60),.3); return s.out(0)
def deed():   # everything from the corner to the other corner
    s=page(); s.poly([(40,3),(216,1),(218,102),(38,103)],'cream',6,True); s.r(44,6,168,1,'yellow',3,True); s.r(44,98,168,1,'yellow',3,True); s.r(44,6,1,93,'yellow',3,True); s.r(211,6,1,93,'yellow',3,True)
    mid(s,'BILL OF SALE',128,11,'dark',0,True,2); mid(s,'THE WHOLE STREET',128,26,'concrete',2)
    for i,(a,b) in enumerate((('LUCKY BOWL','YES'),('THE PINK PELICAN','YES'),('ONE LAMP POST','YES'))): text(s,a,52,34+i*8,'dark',1,True); text(s,b,204-twidth(b),34+i*8,'dark',1,True)
    s.r(50,58,156,13,'orange',4,True); text(s,'PRICE',55,62,'cream',6,True); text(s,'$11',96,60,'cream',6,True,2)
    for x in(52,132): s.r(x,86,66,1,'dark',2,True)
    for x0,pts in((54,((0,8),(4,0),(7,9),(11,1),(14,9),(20,3),(26,8),(34,4),(42,8))),(134,((0,6),(6,0),(4,10),(12,2),(20,9),(24,3),(30,9),(46,2)))):
        for a,b in zip(pts,pts[1:]): s.ln(x0+a[0],75+a[1],x0+b[0],75+b[1],'night',3,True)
    s.el(187,70,17,15,'red',4,True); s.el(187,70,15,13,'cream',6,True); s.el(187,70,13,11,'red',4,True); s.el(187,70,12,10,'cream',6,True); mid(s,'SOLD',187,68,'red',4); return s.out(0)
def motel():   # room nine
    s=C('wood',2); r=np.random.RandomState(191); s.r(0,0,W,76,'green',2.1)
    for x in range(0,W,12): 
        for y in range(4,72,12): s.px(x+(y//12%2)*6,y,'yellow',3.4); s.px(x+1+(y//12%2)*6,y+1,'orange',3)
    s.r(150,4,82,46,'wood',2); s.r(153,7,76,40,'night',2.2); [s.r(153+k*9,7,4,40,'orange',2.4) for k in range(3)]; [s.r(207+k*9,7,4,40,'orange',2.4) for k in range(3)]; mid(s,'LETOM',191,14,'red',5,True); s.colour(191,20,50,40,(255,60,60),.3)
    s.r(22,10,40,26,'yellow',2.8); s.r(24,12,36,22,'teal',3); s.poly([(24,34),(36,20),(44,28),(52,22),(60,34)],'green',3); s.px(70,8,'steel',5)
    s.r(0,76,W,28,'red',1.8); [s.px(r.randint(W),r.randint(78,104),'red',3) for _ in range(120)]
    s.r(4,58,120,30,'pink',2.6); s.r(4,58,120,3,'pink',4.2); [s.el(14+k*16,66,6,3,'yellow',3) for k in range(7)]; s.r(2,40,6,48,'wood',3.6); s.r(8,50,30,9,'cream',4.8); s.r(8,50,30,1,'cream',6)
    s.r(132,62,26,26,'wood',3.4); s.r(130,60,30,3,'wood',5); flam(s,136,15,'pink',5,True); s.light(146,38,90,70,1.8); s.colour(146,42,110,76,(255,90,160),.5)
    s.r(200,66,40,22,'steel',2.4); s.r(203,69,26,15,'glass',4,True); s.r(232,70,5,2,'yellow',5); s.r(232,75,5,2,'steel',5); s.ln(214,66,206,52,'steel',4); s.ln(218,66,228,50,'steel',4); return s.out(0)
R4=dict(gunshop=gunshop,block=block,onestar=onestar,squad=squad,receipt=receipt,dome=dome,dock=dock,office=office,office_b=lambda:office(True),thelist=thelist,newlock=newlock,lineup=lineup,homeli_c=lambda:homeli2('$24,000,000','9,112 WATCHING'),homeli_d=lambda:homeli2('$11','0 WATCHING'),rules=rules,lot=lot,lot_b=lambda:lot(True),topfloor=topfloor,deed=deed,motel=motel)
if __name__=='__main__':
    import sys; K=sys.argv[1:] or list(R4); D={k:R4[k]() for k in K}; n=len(D); cols=3; rows=(n+cols-1)//cols; im=np.zeros((108*rows,260*cols,3),np.uint8)
    for i,(k,a) in enumerate(D.items()): im[(i//cols)*108:(i//cols)*108+104,(i%cols)*260:(i%cols)*260+256]=a[:104]
    Image.fromarray(im).resize((780*3,108*rows*3),0).save('/tmp/plots/bg4.png')

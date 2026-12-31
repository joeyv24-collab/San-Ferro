# the third lot of rooms: upstairs over Lucky Bowl, the Pelican's stage, Gran's yard, Lionel's shop, the back seat, and the good news
from bg import *; import bg, bg2
def home():   # one room, one mattress, one heater that's off
    s=C('cream',2); r=np.random.RandomState(51); s.r(0,0,W,W,'teal',2.2)
    for x in range(0,W,12): s.r(x,0,1,74,'teal',2.7); s.r(x+5,(x*7)%60,3,3,'teal',3.0)
    for x,y,w,h in((60,0,26,16),(196,10,18,24)): s.el(x,y,w,h,'concrete',2.2); s.el(x+2,y,w-6,h-5,'concrete',2.7)   # damp
    s.ln(120,0,126,12,'dark',1.4); s.ln(126,12,121,22,'dark',1.4); s.ln(121,22,128,34,'dark',1.4)
    s.r(150,8,64,46,'wood',2.2); s.r(153,11,58,40,'night',2.6); s.r(181,11,2,40,'wood',2.6); s.r(153,30,58,2,'wood',2.6)
    for _ in range(18): x,y=r.randint(155,208),r.randint(24,46); s.r(x,y,2,2,'yellow',5,True)
    s.r(160,36,34,9,'red',4,True); text(s,'BOWL',177-twidth('BOWL')//2,38,'yellow',5,True); s.colour(177,44,70,60,(255,90,50),.34)
    s.r(148,5,68,3,'wood',4); [s.r(150+k*3,8,2,18+(k%3)*3,'plum',3.2) for k in range(5)]; [s.r(200+k*3,8,2,20+(k%2)*3,'plum',3.2) for k in range(4)]
    s.r(0,74,W,30,'wood',2.0); s.r(0,74,W,2,'wood',4); s.r(0,72,W,2,'cream',4.4)
    for y in(82,91): s.r(0,y,W,1,'wood',1.2)
    # the mattress, made up nicely
    s.r(6,72,84,20,'cream',4.2); s.r(6,72,84,2,'cream',5.6); s.r(6,90,84,3,'cream',2); s.r(34,68,56,18,'yellow',3.4); s.r(34,68,56,2,'yellow',5); [s.r(34+k*9,70,4,16,'dark',2.4) for k in range(6)]; s.r(9,65,24,10,'cream',5.6); s.r(9,73,24,2,'cream',3)
    # a crate with a lamp, unpaid things
    s.r(98,70,24,20,'orange',2.6); [s.r(98,y,24,2,'orange',3.8) for y in(70,76,82)]; s.r(108,56,3,14,'steel',4); s.poly([(101,58),(118,58),(114,47),(105,47)],'yellow',5,True); s.colour(110,58,60,46,(255,200,110),.42); s.light(110,58,70,50,1.2)
    for k in range(5): s.r(114+k%2,68-k*2,12,2,'cream' if k%2 else 'pink',5)
    # heater, stone cold
    s.r(126,72,22,18,'steel',2.8); [s.r(128+k*4,74,2,13,'steel',4) for k in range(5)]; s.r(126,70,22,2,'steel',4.6); s.r(146,88,3,2,'red',2)
    # the cat's furniture is better than theirs
    s.r(226,20,6,70,'wood',4); [s.r(226,y,6,1,'wood',2.4) for y in range(22,90,3)]; s.r(212,18,34,6,'pink',3.8); s.r(212,18,34,1,'pink',5.2); s.r(218,46,34,6,'pink',3.8); s.r(218,46,34,1,'pink',5.2); s.r(214,86,36,6,'pink',3.6); s.ln(246,24,246,34,'cream',4); s.el(246,37,3,3,'red',4.4)
    s.light(178,30,80,50,.6); return s.out(-.1)
def stage():   # drawn tall: Val's stage fills the screen
    old=bg.H; bg.H=128; 
    try:
        s=C('plum',1.2); r=np.random.RandomState(61); H_=128
        for x in range(0,W,9): k=2.4+1.0*np.sin(x*.7); s.r(x,0,5,92,'red',k); s.r(x+5,0,4,92,'red',max(.8,k-1.4)); s.r(x,0,1,92,'red',k+1.2)
        s.r(0,0,W,10,'red',2.6); [s.el(8+x,10,9,6,'red',3.2) for x in range(0,W,17)]; [s.el(8+x,9,7,4,'red',4.2) for x in range(0,W,17)]; s.r(0,0,W,2,'yellow',3.4)
        s.poly([(20,92),(236,92),(256,116),(0,116)],'wood',2.6); [s.ln(128+(i-8)*14,92,128+(i-8)*20,115,'wood',1.4) for i in range(17)]; s.r(0,116,W,12,'dark',1.4); s.r(0,116,W,1,'yellow',4.6)
        for i in range(13): x=8+i*20; s.el(x,118,4,3,'yellow',5,True); s.el(x,118,2,1.6,'cream',6,True); s.light(x,112,16,22,.7)
        s.el(128,96,30,7,'wood',4.4); s.el(128,95,27,5.6,'wood',5.2)   # the round bit in the middle
        s.r(126,0,4,95,'steel',4.6); s.r(126,0,1,95,'steel',6); s.r(129,0,1,95,'steel',2.4); s.r(122,0,12,3,'steel',3); s.r(121,93,14,3,'steel',4)
        s.cone(128,0,100,16,62,2.3); s.colour(128,60,86,76,(255,120,170),.36); s.light(128,96,70,22,1.0)
        for x,m in((26,'pink'),(226,'teal')): s.r(x-6,4,12,9,'dark',2.4); s.el(x,14,5,3,m,5,True); s.colour(x,30,40,60,(255,80,150) if m=='pink' else (80,220,220),.30)
        # the sign, half of it working
        for k,ch in enumerate('PELICAN'): text(s,ch,176+k*6,20,'pink',5 if k not in(3,5) else 2,True)
        text(s,'PINK',182,13,'pink',5,True); s.r(172,10,50,1,'dark',2); s.colour(196,22,40,30,(255,90,140),.3)
        text(s,'NO REFUNDS',18,60,'cream',3); return s.out(0,1.1)
    finally: bg.H=old
def yard():   # Ferro Towing: everything here belongs to somebody
    s=C('night',1); r=np.random.RandomState(71); yy,xx=np.mgrid[0:H,0:W]; s.r(0,0,W,W,'orange',3); s.l=5.2-(yy/60.0)*2.2; s.l=np.clip(s.l,2,5.4); s.el(60,44,20,20,'yellow',5,True); s.el(60,44,15,15,'cream',6,True)
    for x,h in((0,20),(20,30),(38,16),(150,26),(170,38),(190,24),(214,34),(236,20)): s.r(x,58-h,20,h,'plum',1.6)
    s.r(0,58,W,46,'asph',2.6)
    def heap(x,y,w,n):
        cols=['red','teal','yellow','steel','green','orange','cream']
        for k in range(n):
            m=cols[(k*3+x)%7]; X=x+r.randint(-3,4); Y=y-k*11; s.r(X,Y-7,w,8,m,3); s.r(X,Y-7,w,1,m,4.6); s.r(X+6,Y-12,w-18,6,m,2.6); s.r(X+8,Y-11,w-22,4,'glass',2.2); s.r(X+3,Y,7,3,'dark',.8); s.r(X+w-11,Y,7,3,'dark',.8); s.r(X+w-2,Y-5,2,2,'yellow',5); s.r(X,Y+1,w,1,'dark',.6)
    heap(4,72,40,5); heap(50,74,38,3); heap(206,72,42,5)
    s.r(196,2,3,60,'yellow',3); [s.ln(196,y,198,y+6,'dark',1) for y in range(4,60,8)]; s.r(120,2,80,4,'yellow',3.6); [s.r(x,2,4,4,'dark',1) for x in range(122,198,9)]; s.r(134,6,1,18,'dark',2); s.poly([(126,30),(142,30),(138,22),(130,22)],'red',3.6)   # the crane
    s.r(96,32,86,16,'wood',2); s.r(97,33,84,14,'cream',5); text(s,'FERRO TOWING',139-twidth('FERRO TOWING')//2,35,'red',3); text(s,'IT WAS LIKE THAT',139-twidth('IT WAS LIKE THAT')//2,41,'dark',2); s.r(104,48,3,30,'wood',2.4); s.r(172,48,3,30,'wood',2.4)
    for x in range(0,W,10): s.ln(x,62,x+5,76,'steel',3.4); s.ln(x+5,76,x+10,62,'steel',3.4)
    s.r(0,61,W,1,'steel',5); s.r(0,76,W,1,'steel',2)
    for _ in range(26): x,y=r.randint(0,W),r.randint(80,103); s.r(x,y,r.randint(3,9),1,'asph',3.8)
    s.el(150,94,26,4,'night',3.2); s.colour(60,50,150,70,(255,150,60),.34); return s.out(0)
def pawn():   # Lionel's: it all fell off a balcony
    s=C('wood',2); r=np.random.RandomState(81); s.r(0,0,W,74,'green',1.6)
    for x in range(0,W,16): s.r(x,0,1,74,'green',2.6); s.r(x+7,0,2,74,'green',2.1)
    for j,y in enumerate((26,50)):
        s.r(0,y,166,3,'wood',4.4); s.r(0,y+3,166,1,'dark',1)
        x=5
        while x<158:
            k=r.randint(6); 
            if k==0: s.el(x+6,y-6,5,6,'yellow',4.4); s.r(x+5,y-14,2,4,'yellow',5); w=14
            elif k==1: s.r(x,y-12,9,12,'plum',3.4); s.r(x+1,y-11,7,8,'cream',5); w=12
            elif k==2: s.r(x,y-9,14,9,'steel',3.4); s.el(x+7,y-5,3,3,'glass',4.6); w=17
            elif k==3: s.el(x+5,y-4,5,4,'red',3.8); s.r(x+3,y-15,4,9,'red',3.4); w=13
            elif k==4: s.r(x+2,y-16,3,16,'yellow',3.4); s.el(x+3.5,y-17,4,3,'yellow',5); w=10
            else: s.r(x,y-7,16,7,'teal',3.2); s.r(x,y-7,16,1,'teal',5); s.r(x+3,y-5,4,3,'yellow',5); w=19
            x+=w+r.randint(1,4)
    # the picture you're not to ask about
    s.r(174,8,72,48,'yellow',2.8); s.r(174,8,72,1,'yellow',5); s.r(178,12,64,40,'night',2.6); s.poly([(178,52),(200,28),(216,42),(228,32),(242,44),(242,52)],'teal',3); s.el(226,20,5,5,'cream',5.6); text(s,'NOT STOLEN',210-twidth('NOT STOLEN')//2,59,'cream',4)
    # counter and the glass
    s.r(0,74,W,4,'wood',5); s.r(0,78,W,26,'wood',2.2); s.r(10,82,150,18,'glass',2.2,True); 
    for i in range(12): x=16+i*12; m=['yellow','cream','pink','teal'][i%4]; s.el(x,94,3.4,2.6,m,4,True); s.px(x-1,92,'cream',6,True); s.r(x-4,97,9,2,'red',2,True)
    s.r(10,82,150,1,'glass',5,True); s.ln(20,99,34,83,'glass',4,True); s.ln(110,99,124,83,'glass',4,True)
    s.r(96,60,4,14,'yellow',3.4); s.poly([(84,62),(112,62),(106,52),(90,52)],'green',4.4); s.colour(98,66,80,40,(255,210,110),.4); s.light(98,60,90,46,1.4); return s.out(-.1)
def backseat():   # Barry's
    s=C('dark',2); s.r(0,0,W,W,'plum',1.4); s.r(0,4,W,30,'night',2.4)
    r=np.random.RandomState(91)
    for _ in range(26): x,y=r.randint(6,250),r.randint(8,30); s.r(x,y,r.randint(3,10),1,['yellow','orange','pink'][r.randint(3)],5,True)
    s.poly([(0,0),(W,0),(W,6),(214,6),(196,34),(60,34),(42,6),(0,6)],'dark',2.6); s.poly([(0,6),(40,6),(26,40),(0,40)],'dark',2.2); s.poly([(W,6),(216,6),(230,40),(W,40)],'dark',2.2); s.r(0,34,W,3,'dark',4)
    for x,w in((14,104),(138,104)): s.r(x,36,w,68,'red',2.4); s.r(x,36,w,3,'red',4.4); [s.r(x+4+k*(w//5),44,1,60,'red',1.4) for k in range(5)]; s.r(x+w//2-18,26,36,12,'red',3); s.r(x+w//2-18,26,36,2,'red',4.6)
    for x,y,m in((30,88,'yellow'),(210,92,'cream'),(196,84,'orange'),(48,94,'cream'),(226,86,'green')): s.r(x,y,9,5,m,4); s.r(x,y,9,1,m,5.4)
    s.r(176,70,5,24,'green',3.2); s.r(177,64,3,7,'green',3.6); s.r(176,78,5,7,'cream',5); s.colour(128,40,150,60,(255,120,90),.2); return s.out(0)
def notice():   # what came under the door
    s=C('teal',1.8); r=np.random.RandomState(95); s.r(0,0,W,W,'wood',1.8); [s.r(0,y,W,1,'wood',1) for y in range(0,H,13)]
    s.poly([(34,6),(220,2),(224,99),(38,103)],'cream',5.6,False); s.fix[:]=False; x0=46
    s.r(40,8,180,15,'orange',4,True); s.poly([(47,16),(53,11),(59,16)],'cream',6,True); s.r(49,16,8,5,'cream',6,True); text(s,'HOMELI',65,12,'cream',6,True); text(s,'YOUR HOME IS OUR HOME',214-twidth('YOUR HOME IS OUR HOME'),14,'cream',6,True)
    text(s,'CONGRATULATIONS!',130-twidth('CONGRATULATIONS!',2)//2,30,'red',3,True,2)
    for i,l in enumerate(('YOUR HOME HAS CHOSEN','SOMEBODY ELSE.')): text(s,l,130-twidth(l)//2,48+i*9,'dark',1,True)
    s.r(60,68,140,11,'orange',4,True); l='RENT DUE FRIDAY. ALL OF IT.'; text(s,l,130-twidth(l)//2,71,'cream',6,True); l='RATE YOUR EVICTION'; text(s,l,96-twidth(l)//2,87,'concrete',2,True)
    for k in range(5): x=146+k*11; s.poly([(x,86),(x+2,90),(x+6,90),(x+3,93),(x+4,97),(x,95),(x-4,97),(x-3,93),(x-6,90),(x-2,90)],'yellow' if k else 'yellow',4 if k else 5,True)
    for _ in range(70): x,y=r.randint(0,W),r.randint(0,H); s.r(x,y,r.randint(1,4),r.randint(1,3),['pink','yellow','teal','orange','red'][r.randint(5)],5,True) if (x<38 or x>220 or r.rand()<.10) else None
    s.light(128,50,150,90,1.6); return s.out(0)
R3=dict(home=home,stage=stage,yard=yard,pawn=pawn,backseat=backseat,notice=notice)
if __name__=='__main__':
    D={k:f() for k,f in R3.items()}; im=np.zeros((128*3,512,3),np.uint8)
    for i,(k,a) in enumerate(D.items()): im[(i//2)*128:(i//2)*128+a.shape[0],(i%2)*256:(i%2)*256+256]=a
    Image.fromarray(im).resize((1536,1152),0).save('/tmp/plots/bg3.png')

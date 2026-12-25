# more rooms: Auntie Mo's kitchen, a 25/8, the end of the pier, and the app
from bg import *; import bg
F5.update({',':'.. .. .. .# #.','/':'..# ..# .#. #.. #..','4':'#.# #.# ### ..# ..#','5':'### #.. ##. ..# ##.','6':'.## #.. ### #.# ###','7':'### ..# .#. .#. .#.','8':'### #.# ### #.# ###','9':'### #.# ### ..# ##.','%':'#.# ..# .#. #.. #.#'})
def lantern(s,x,y,m='red'): s.r(x-1,0,2,y-5,'dark',1); s.el(x,y,7,6,m,4); s.el(x-1,y-1,5,4,m,5); s.r(x-3,y-7,6,2,'yellow',4); s.r(x-3,y+5,6,2,'yellow',3.4); s.r(x-1,y+7,2,4,'yellow',4)
def kitchen():
    s=C('brick',2); r=np.random.RandomState(21); s.r(0,0,W,W,'green',2.5)
    for y in range(0,72,8):   # tiles, one or two gone
        for x in range(-(y//8%2)*8,W,16): s.r(x,y,15,7,'green',2.7+r.choice([0,0,.4,-.4])); s.r(x,y,15,1,'green',3.8)
    s.r(0,0,W,4,'wood',2); s.r(0,4,W,1,'wood',.4)
    # the menu, red and hand-lettered
    s.r(12,10,58,40,'red',3); s.r(12,10,58,1,'yellow',4); s.r(12,49,58,1,'yellow',3); s.r(12,10,1,40,'yellow',3.6); s.r(69,10,1,40,'yellow',3); text(s,'LUCKY BOWL',41-twidth('LUCKY BOWL')//2,14,'yellow',5)
    for i,(a,b) in enumerate((('SOUP','9'),('MORE SOUP','9'),('NO SOUP','12'),)): text(s,a,17,23+i*8,'cream',5); text(s,b,64-twidth(b),23+i*8,'yellow',5)
    # shelf of bowls and jars
    s.r(84,34,96,3,'wood',4.6); s.r(84,37,96,1,'wood',.4); s.r(84,34,96,1,'wood',5.6)
    for i in range(6): x=88+i*10; n=r.randint(2,5); [ (s.r(x-k%2*0,33-k*3,8,3,'cream',4.6 if k%2 else 5.4),s.r(x,32-k*3+1,8,1,'red' if k%2 else 'teal',3.6)) for k in range(n)]
    for x,m in((150,'orange'),(159,'green'),(168,'yellow')): s.r(x,23,7,11,m,3.6); s.r(x,23,1,11,m,5); s.r(x+1,21,5,2,'steel',4); s.r(x+1,27,5,4,'cream',5)
    # the window: steam and a street
    s.r(192,8,54,44,'wood',2); s.r(195,11,48,38,'night',2.2); s.r(218,11,2,38,'wood',2.4); s.r(195,29,48,2,'wood',2.4)
    for _ in range(12): x,y=r.randint(196,241),r.randint(12,27); s.r(x,y,2,3,'yellow',5,True)
    # stove, woks, fire
    s.r(0,68,W,5,'steel',4.6); s.r(0,68,W,1,'steel',6); s.r(0,73,W,2,'steel',1); s.r(0,75,W,29,'steel',2.2)
    for x in range(10,W,60): s.r(x,79,46,20,'steel',2.9); s.r(x,79,46,1,'steel',4.2); s.r(x+16,84,14,2,'steel',5)
    for x in(104,164):
        for k in range(9): h=r.randint(3,8); s.r(x-12+k*3,68-h,2,h,'orange',5 if k%2 else 4,True); s.r(x-12+k*3,68-h//2,2,h//2,'yellow',5,True)
        s.el(x,58,19,8,'dark',1.6); s.r(x-20,50,40,8,'green',2.5) if False else None; s.el(x,55,18,3.4,'dark',3); s.el(x,55,15,2.2,'orange',4.2); s.r(x+17,53,14,2,'dark',2.2)
        for k in range(8): s.px(x-10+k*3,54+k%2,['yellow','green','cream'][k%3],5)
    s.el(224,60,16,9,'steel',3.6); s.r(208,52,32,9,'steel',3.8); s.r(207,51,34,2,'steel',5.4); s.r(208,52,2,16,'steel',5); s.r(238,52,2,16,'steel',2)   # the stockpot that never empties
    yy,xx=np.mgrid[0:H,0:W]
    for x0,y0 in((104,48),(164,48),(224,46)):
        for k in range(26): t=k/26; cx=x0+6*np.sin(t*7+x0)+t*4; cy=y0-t*44; q=((xx-cx)/(3+t*7))**2+((yy-cy)/(2.6+t*3))**2<=1; s.l[q&(yy<50)]+=.30*(1-t)
    for x,y,m in((78,16,'red'),(186,15,'orange')): lantern(s,x,y,m); s.colour(x,y,40,36,(255,120,50),.45)
    for x in(8,34,58): s.r(x,55,1,8,'steel',5); s.el(x+.5,62,3,3,'steel',4)   # ladles
    s.r(2,54,66,2,'steel',4)
    s.light(134,60,110,44,1.5); s.light(41,30,40,30,.8); s.colour(134,62,110,40,(255,150,60),.38); return s.out(-.1)
def store():
    s=C('cream',3); r=np.random.RandomState(31); s.r(0,0,W,H,'teal',3.0)
    for x in(20,110,200): s.r(x,0,44,3,'cream',6,True); s.cone(x+22,3,104,26,52,1.0)
    s.r(0,6,W,9,'orange',4); s.r(0,15,W,1,'orange',2); q='25/8 25/8 25/8 25/8 25/8 25/8 25/8 25/8 25/8 25/8'; 
    for x in range(6,W,42): text(s,'25',x,8,'cream',6); s.ln(x+12,8,x+10,12,'cream',6); text(s,'8',x+15,8,'cream',6)
    # shelves of things in bags
    for y in(34,52,70):
        s.r(0,y,150,3,'cream',5); s.r(0,y+3,150,1,'dark',2)
        x=3
        while x<146:
            w=r.randint(6,11); h=r.randint(9,14); m=['red','yellow','orange','pink','green','plum'][r.randint(6)]; n=r.randint(1,4)
            for _ in range(n):
                if x+w>147: break
                s.r(x,y-h,w,h,m,3.8); s.r(x,y-h,1,h,m,5.2); s.r(x,y-h,w,2,m,5); s.r(x+1,y-h+4,w-2,4,'cream' if m!='yellow' else 'red',5); x+=w
            x+=r.randint(1,3)
    # fridges
    s.r(156,18,100,62,'steel',2); 
    for i in range(3):
        x=159+i*33; s.r(x,21,30,57,'glass',5,True)
        for y in(35,49,63,76):
            s.r(x,y,30,1,'steel',3,True)
            for k in range(6): m=['green','red','teal','orange','yellow','pink'][(k+i*2+y)%6]; s.r(x+2+k*5,y-9,3,9,m,4,True); s.r(x+3+k*5,y-11,1,2,m,5,True); s.r(x+2+k*5,y-6,3,2,'cream',5,True)
        s.r(x+27,40,2,16,'steel',6,True); s.colour(x+15,60,30,60,(120,220,255),.18)
    text(s,'COLD',207-twidth('COLD')//2,2,'red',3) if False else None
    # the counter: hot dogs going round, lottery, a bell nobody rings
    s.r(0,82,W,4,'orange',4.6); s.r(0,82,W,1,'orange',6); s.r(0,86,W,2,'orange',1.4); s.r(0,88,W,16,'cream',3.6)
    for x in range(0,W,20): s.r(x,88,10,16,'orange',3.6)
    s.r(14,66,40,16,'steel',3); s.r(16,68,36,8,'yellow',5,True)
    for i in range(6): s.r(18+i*6,70,4,6,'red',4,True); s.r(18+i*6,70,1,6,'orange',5,True)
    s.r(14,64,40,2,'steel',5); text(s,'HOT-ISH',34-twidth('HOT-ISH')//2,77,'red',3) if all(c in F5 for c in 'HOT-ISH') else text(s,'HOTTISH',34-twidth('HOTTISH')//2,77,'red',3)
    s.r(200,60,44,22,'plum',2.6)
    for i in range(5):
        for j in range(2): m=['yellow','pink','green','orange','teal'][(i+j*2)%5]; s.r(203+i*8,62+j*10,7,9,m,4.6); s.r(204+i*8,64+j*10,5,3,'cream',6)
    s.light(128,40,170,80,1.0); return s.out(-.2)
def pier():
    s=C('night',1); r=np.random.RandomState(41); yy,xx=np.mgrid[0:H,0:W]; s.l=.9+(yy/62.0).clip(0,1)*2.6
    for _ in range(46): x,y=r.randint(0,W),r.randint(0,40); s.px(x,y,'cream',r.choice([3,4,5]))
    s.el(204,20,11,11,'cream',5,True); s.el(200,17,3,2.4,'cream',4,True); s.el(208,24,2.4,2,'cream',4,True); s.el(207,14,1.6,1.4,'cream',4,True)
    # far shore, the bridge asleep with its lights on
    s.poly([(0,58),(30,50),(66,53),(104,46),(140,52),(190,47),(230,53),(256,50),(256,64),(0,64)],'plum',1.2)
    for x in(52,138):
        s.r(x,18,3,44,'red',2.2); s.r(x+7,18,3,44,'red',2.2); [s.r(x,y,10,2,'red',2.6) for y in(20,31,42)]; s.r(x+4,15,2,2,'red',5,True)
    for x in range(0,W):
        if x<57: y=56-((x+12)/69)**2*36
        elif x<143: u=(x-100)/43; y=52-32*u*u
        else: y=20+((x-143)/90)**.8*36
        s.px(x,int(min(56,max(18,y))),'red',2.6)
        if x%6==0: s.px(x,int(min(56,max(18,y))),'yellow',5,True)
    s.r(0,56,W,2,'red',2.4)
    for _ in range(34): x=r.randint(0,W); s.r(x,r.randint(50,60),1,1,['yellow','orange','cream'][r.randint(3)],5,True)
    # the bay
    s.r(0,62,W,42,'night',2.4)
    for _ in range(120): x,y=r.randint(0,W),r.randint(63,84); w=r.randint(3,12); s.r(x,y,w,1,'night',r.choice([3.4,4.2,1.6]))
    for k in range(11): w=max(2,20-k*1.4); s.r(204-w/2+r.randint(-3,3),64+k*2,w,1,'cream',4.6 if k<5 else 3.6)
    # planks, rail, a gull who has seen everything
    s.r(0,84,W,20,'wood',2.2)
    for i in range(-6,24): s.ln(128+(i-9)*13,84,128+(i-9)*22,103,'wood',.8)
    s.r(0,84,W,1,'wood',4.4)
    for x in range(8,W,48): s.r(x,64,5,24,'wood',2.6); s.r(x,64,5,2,'wood',4.4); s.r(x+4,64,1,24,'wood',1)
    for y in(68,77): s.r(0,y,W,2,'wood',3.2); s.r(0,y,W,1,'wood',4.2)
    s.el(58,61,5,3,'cream',5); s.el(63,58,2.6,2.4,'cream',5.6); s.r(65,58,3,1,'orange',5); s.px(64,57,'dark',0); s.r(52,60,4,2,'steel',3.4); s.r(57,63,1,3,'orange',4); s.r(60,63,1,3,'orange',4)
    s.r(232,30,2,56,'dark',2.4); s.r(222,30,12,2,'dark',2.4); s.r(219,31,8,3,'yellow',6,True); s.cone(223,34,100,3,30,2.0); s.colour(223,60,40,60,(255,190,90),.4); return s.out(0)
def homeli(price,look):   # somebody's phone, with our house on it
    s=C('dark',1); s.r(0,0,W,H,'plum',1.6); yy,xx=np.mgrid[0:H,0:W]; s.l+=1.2*np.clip(1-np.sqrt(((xx-128)/150)**2+((yy-52)/80)**2),0,1)
    x0=34; w=188; s.r(x0-5,-6,w+10,H+12,'dark',.4,True); s.r(x0-4,-6,w+8,H+12,'dark',2,True); s.r(x0,0,w,H,'cream',6,True)
    s.r(x0,0,w,15,'orange',4,True); s.poly([(x0+7,8),(x0+13,3),(x0+19,8)],'cream',6,True); s.r(x0+9,8,9,5,'cream',6,True); s.r(x0+12,10,3,3,'orange',4,True); text(s,'HOMELI',x0+25,4,'cream',6,True,1); text(s,'YOUR HOME IS OUR HOME',x0+w-4-twidth('YOUR HOME IS OUR HOME'),6,'cream',6,True)
    # the photo: two floors over a noodle shop
    px,py,pw,ph=x0+6,20,76,66; s.r(px,py,pw,ph,'teal',5,True); s.r(px,py+50,pw,16,'concrete',4,True); s.r(px+14,py+8,48,50,'brick',4,True); s.r(px+12,py+6,52,3,'cream',5,True)
    for j in range(2):
        for i in range(3): s.r(px+19+i*15,py+13+j*13,9,9,'cream',5,True); s.r(px+20+i*15,py+14+j*13,7,7,'yellow' if (i+j)%2 else 'glass',5 if (i+j)%2 else 2,True)
    s.r(px+14,py+38,48,6,'red',3,True); text(s,'LUCKY BOWL',px+38-twidth('LUCKY BOWL')//2,py+38,'yellow',5,True) if False else [s.r(px+18+i*5,py+40,3,2,'yellow',5,True) for i in range(8)]; s.r(px+18,py+45,24,13,'yellow',5,True); s.r(px+47,py+45,9,13,'green',3,True)
    s.r(px,py,34,8,'red',4,True); text(s,'HOT!',px+3,py+2,'cream',6,True)
    X=px+pw+7; text(s,'COZY WALK-UP',X,22,'dark',0,True); 
    for i,l in enumerate(('2 BED 1 SOUP','TENANTS CAN BE','REMOVED')): text(s,l,X,31+i*8,'concrete',2,True)
    text(s,price,X,57,'red',3,True,2 if twidth(price,2)<94 else 1); 
    s.poly([(X+89,66),(X+93,58),(X+97,66)],'red',3,True) if False else None
    s.r(X,73,92,11,'orange',4,True); text(s,look,X+46-twidth(look)//2,76,'cream',6,True)
    s.r(x0+6,91,w-12,1,'concrete',5,True); text(s,'SWIPE TO EVICT',x0+w-12-twidth('SWIPE TO EVICT'),95,'concrete',2,True); [s.px(x0+w-9+k,95+k,'orange',4,True) or s.px(x0+w-9+k,99-k,'orange',4,True) for k in range(3)]
    return s.out(0)
def carton():   # goes in front: a delivery
    im=np.zeros((52,92,4),np.uint8)
    def r_(x,y,w,h,c): im[max(0,y):y+h,max(0,x):x+w,:3]=c; im[max(0,y):y+h,max(0,x):x+w,3]=255
    K=(30,14,16); r_(4,18,84,34,K); r_(6,20,80,32,(196,138,78)); r_(6,20,80,2,(232,182,116)); r_(6,46,80,6,(168,110,62)); r_(42,20,8,32,(222,188,130)); r_(0,14,40,6,K); r_(1,15,38,4,(216,160,96)); r_(52,14,40,6,K); r_(53,15,38,4,(206,148,86))
    rs=np.random.RandomState(4)
    for k in range(26):   # not oregano
        x=38+rs.randint(-20,22); y=12+rs.randint(-6,6)-abs(x-46)//-8
        for a in(-2.4,-1.9,-1.57,-1.2,-.7):
            for t in range(1,8):
                X,Y=int(x+np.cos(a)*t),int(y+np.sin(a)*t)
                if 0<=X<92 and 0<=Y<22: im[Y,X]=(*[(28,92,52),(52,142,66),(104,196,82),(168,226,104)][(k+t)%4],255)
    c=C('cream',5); 
    s=C('dark',0); s.m[:]=0; text(s,'OREGANO',6,2,'red',3,True); g=(s.fix)[2:7,6:6+twidth('OREGANO')]; X0=9; 
    lab=np.array([[1 if g[j,i] else 0 for i in range(g.shape[1])] for j in range(5)])
    r_(X0-2,30,g.shape[1]+4,9,(255,244,222)); 
    for j in range(5):
        for i in range(g.shape[1]):
            if lab[j,i]: im[32+j,X0+i]=(150,30,30,255)
    e=(im[...,3]==0)&(np.roll(im[...,3],1,0)>0)|(im[...,3]==0)&(np.roll(im[...,3],-1,0)>0); im[e]=(24,12,18,255); return im
if __name__=='__main__':
    print([c for c in 'HOMELI-!.,$/%0123456789' if c not in F5])
    D=dict(k=kitchen(),s=store(),p=pier(),h=homeli('$1,100,000','214 WATCHING')); L=list(D.values()); im=np.concatenate([np.concatenate(L[i:i+2],1) for i in(0,2)],0); c=carton(); m=c[...,3]>0; im[52:104,84:176][m]=c[m][:,:3]; Image.fromarray(im).resize((im.shape[1]*4,im.shape[0]*4),0).save('/tmp/plots/bg2.png')

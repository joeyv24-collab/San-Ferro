import numpy as np
from PIL import Image
W,H=256,104
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.0
def hx(s): return np.array([[int(c[i:i+2],16) for i in(0,2,4)] for c in s.split()],float)
P={ # 7 steps, dark to light, hues drifting
 'brick':hx('14080f 2a0f18 471a1e 6b2a22 93402a bd6238 e08e54'),'wood':hx('120a0c 26130f 422014 63331a 8a4d24 b87236 e0a058'),'dark':hx('08060e 100c1a 1b1629 2b233c 403450 5a4a68 7a6886'),
 'plum':hx('100818 1e0e28 34163c 50224e 723260 9c4a72 c86e84'),'steel':hx('0a0c16 161a2a 283044 404c62 5e6e84 8696a8 b8c6d0'),'concrete':hx('16121c 28222e 403842 5c5258 7c7070 a09288 c6b8a4'),
 'cream':hx('2a1a22 4a3034 74504a a07a62 caa67e ecd0a0 fff2d0'),'red':hx('18060e 360a18 621220 942026 c83a2a f0683a ffa060'),'green':hx('06120e 0c241a 164028 266438 429048 74bc56 b4e078'),
 'teal':hx('04121a 08262e 104448 1c6a66 38988a 6cc6ac b4eed0'),'orange':hx('200a0a 481410 80240e bc4210 ee6a1c ff9c3c ffd07c'),'night':hx('06060f 0c0c1e 161634 24224e 38306a 584686 80649e'),
 'glass':hx('0a1420 142c3c 24506080'[:20]+' 24505e 3e7c84 68aaa8 a0d8cc e0fff0'),'yellow':hx('2a140a 54280c 8a4a10 c07a18 ecae28 ffd854 fff2a4'),'pink':hx('20081a 481034 7e1c4e ba346a ec5c84 ff94a0 ffccc8'),'asph':hx('0a0a12 14141e 20202c 30303c 44424e 5e5a64 807a80')}
class C:
    def __init__(s,mat='dark',lv=1): s.m=np.full((H,W),0,int); s.l=np.full((H,W),float(lv)); s.names=list(P); s.m[:]=s.names.index(mat); s.fix=np.zeros((H,W),bool); s.fc=np.zeros((H,W,3)); s.tint=[]
    def r(s,x,y,w,h,mat,lv,glow=False):
        x0,y0,x1,y1=max(0,int(x)),max(0,int(y)),min(W,int(x+w)),min(H,int(y+h))
        if x1>x0 and y1>y0: s.m[y0:y1,x0:x1]=s.names.index(mat); s.l[y0:y1,x0:x1]=lv; s.fix[y0:y1,x0:x1]=glow; 
        if glow and x1>x0 and y1>y0: s.fc[y0:y1,x0:x1]=P[mat][int(lv)]
    def px(s,x,y,mat,lv,glow=False): s.r(x,y,1,1,mat,lv,glow)
    def ln(s,x0,y0,x1,y1,mat,lv,glow=False,t=1):
        n=int(max(abs(x1-x0),abs(y1-y0),1))
        for i in range(n+1): s.r(round(x0+(x1-x0)*i/n),round(y0+(y1-y0)*i/n),t,t,mat,lv,glow)
    def el(s,cx,cy,rx,ry,mat,lv,glow=False):
        yy,xx=np.mgrid[0:H,0:W]; q=((xx+.5-cx)/rx)**2+((yy+.5-cy)/ry)**2<=1; s.m[q]=s.names.index(mat); s.l[q]=lv; s.fix[q]=glow; 
        if glow: s.fc[q]=P[mat][int(lv)]
    def poly(s,pts,mat,lv,glow=False):
        from PIL import ImageDraw; im=Image.new('1',(W,H)); ImageDraw.Draw(im).polygon(pts,fill=1); q=np.array(im); s.m[q]=s.names.index(mat); s.l[q]=lv; s.fix[q]=glow
        if glow: s.fc[q]=P[mat][int(lv)]
    def add(s,x,y,w,h,d): s.l[max(0,y):y+h,max(0,x):x+w]+=d
    def brick(s,x,y,w,h,mat='brick',lv=2.6,bw=9,bh=4,seed=1):
        r=np.random.RandomState(seed); s.r(x,y,w,h,mat,lv-1.5)
        for j in range(0,h,bh):
            o=(j//bh%2)*(bw//2)
            for i in range(-bw,w+bw,bw):
                d=r.choice([0,0,0,.35,-.4,.6,-.7]); x0,x1=max(x,x+i+o),min(x+w,x+i+o+bw-1); y1=min(y+h,y+j+bh-1)
                if x1>x0: s.r(x0,y+j,x1-x0,y1-y-j,mat,lv+d); s.r(x0,y+j,x1-x0,1,mat,lv+d+.35)
    def light(s,cx,cy,rx,ry,k,p=1.0):
        yy,xx=np.mgrid[0:H,0:W]; d=np.sqrt(((xx-cx)/rx)**2+((yy-cy)/ry)**2); s.l+=k*np.clip(1-d,0,1)**p
    def cone(s,x,y0,y1,w0,w1,k):
        yy,xx=np.mgrid[0:H,0:W]; t=np.clip((yy-y0)/(y1-y0),0,1); wd=w0+(w1-w0)*t; e=1-np.abs(xx-x)/np.maximum(wd,1); s.l+=np.where((yy>=y0)&(yy<=y1)&(e>0),k*(1-t*.55)*np.clip(e*2.2,0,1),0)
    def colour(s,cx,cy,rx,ry,c,k,p=1.2): s.tint.append((cx,cy,rx,ry,np.array(c,float),k,p))
    def out(s,shade=0,vig=.9):
        yy,xx=np.mgrid[0:H,0:W]; b=np.tile(BAY,(H//4+1,W//4+1))[:H,:W]; v=np.maximum(0,np.abs(xx-W/2)/(W/2)-.55)*1.6*vig+np.maximum(0,(yy/H)-.72)*2.2*vig; l=np.clip(np.floor(s.l+shade-v+b*0.95),0,6).astype(int); im=np.zeros((H,W,3))
        for i,n in enumerate(s.names): q=s.m==i; im[q]=P[n][l[q]]
        for cx,cy,rx,ry,c,k,p in s.tint:
            d=np.sqrt(((xx-cx)/rx)**2+((yy-cy)/ry)**2); a=k*np.clip(1-d,0,1)**p; a=np.floor(a*8+b)/8; a=np.where(s.fix,0,a)[...,None]; lum=im.mean(-1,keepdims=True)/255; im=im*(1-a)+(c*(0.25+0.95*lum)+im*.25)*a
        im[s.fix]=s.fc[s.fix]; return np.clip(im,0,255).astype(np.uint8)
F5={'A':'.#. #.# ### #.# #.#','B':'##. #.# ##. #.# ##.','C':'.## #.. #.. #.. .##','D':'##. #.# #.# #.# ##.','E':'### #.. ##. #.. ###','F':'### #.. ##. #.. #..','G':'.## #.. #.# #.# .##','H':'#.# #.# ### #.# #.#','I':'### .#. .#. .#. ###','J':'..# ..# ..# #.# .#.','K':'#.# #.# ##. #.# #.#','L':'#.. #.. #.. #.. ###','M':'#...# ##.## #.#.# #...# #...#','N':'#..# ##.# #.## #..# #..#','O':'.#. #.# #.# #.# .#.','P':'##. #.# ##. #.. #..','Q':'.#. #.# #.# ### .##','R':'##. #.# ##. #.# #.#','S':'.## #.. .#. ..# ##.','T':'### .#. .#. .#. .#.','U':'#.# #.# #.# #.# ###','V':'#.# #.# #.# #.# .#.','W':'#...# #...# #.#.# ##.## #...#','X':'#.# #.# .#. #.# #.#','Y':'#.# #.# .#. .#. .#.','Z':'### ..# .#. #.. ###','!':'# # # . #','0':'### #.# #.# #.# ###','1':'.#. ##. .#. .#. ###','$':'.## ##. .#. .## ##.',' ':'.. .. .. .. ..','2':'##. ..# .#. #.. ###','3':'##. ..# .#. ..# ##.',"'":'# # . . .','-':'.. .. ## .. ..','.':'. . . . #'}
def text(s,t,x,y,mat,lv,glow=False,sc=1):
    for ch in t:
        g=F5[ch].split()
        for j,row in enumerate(g):
            for i,c in enumerate(row):
                if c=='#': s.r(x+i*sc,y+j*sc,sc,sc,mat,lv,glow)
        x+=(len(g[0])+1)*sc
    return x
def twidth(t,sc=1): return sum(len(F5[c].split()[0])+1 for c in t)*sc-sc
PEL=[(18,3),(22,3),(25,6),(25,10),(23,12),(26,17),(30,20),(29,24),(24,27),(17,27),(11,24),(6,20),(1,17)]   # the pelican, in one tube
def spline(P_,n=10):
    P_=[P_[0]]+list(P_)+[P_[-1]]; o=[]
    for a,b,c,d in zip(P_,P_[1:],P_[2:],P_[3:]):
        for t in np.linspace(0,1,n,endpoint=False): o.append(tuple(.5*((2*q)+(-p+r)*t+(2*p-5*q+4*r-u)*t*t+(-p+3*q-3*r+u)*t**3) for p,q,r,u in zip(a,b,c,d)))
    return o+[P_[-2]]
def pelican(s,x,y,mat='pink',k=1.0):   # one bent tube: big bill, pouch, S-neck, round body, two legs
    T=[spline([(24,30),(15,27),(12,20),(16,14),(19,9),(16,4),(12,4),(10,7)]),[(10,7),(-3,14)],spline([(-3,14),(0,18),(6,18),(11,12)]),spline([(20,13),(26,13),(33,16),(41,15)]),spline([(41,15),(37,23),(31,29),(24,30)]),spline([(20,20),(26,24),(33,21)]),[(21,30),(21,36)],[(27,30),(27,36)],[(21,36),(18,36)],[(27,36),(24,36)]]
    for q in T:
        for a,b in zip(q,q[1:]): s.ln(x+a[0]*k,y+a[1]*k,x+b[0]*k,y+b[1]*k,mat,5,True)
    s.px(x+14*k,y+7*k,'cream',6,True)
def bottle(s,x,base,kind,mat,seed=0):
    w,h,n=[(5,11,4),(6,9,3),(4,13,5),(7,8,3)][kind]; s.r(x,base-h+n,w,h-n,mat,3); s.r(x+w//2-1,base-h-1,2,n+1,mat,3); s.r(x+w//2-1,base-h-2,2,2,'cream',3); s.r(x,base-h+n,1,h-n,mat,5); s.r(x+w-1,base-h+n,1,h-n,mat,1.6); s.r(x+1,base-h//2,w-2,3,'cream',4.2); s.px(x+w//2-1,base-h,mat,5)
def bar(alarm=False):
    s=C('brick',2); s.brick(0,0,W,72,lv=2.3,seed=4); r=np.random.RandomState(8)
    s.r(0,0,W,5,'wood',2); s.r(0,5,W,1,'wood',.4)
    for y in(33,58):   # shelves of bottles
        s.r(20,y,168,3,'wood',4); s.r(20,y+3,168,1,'wood',.3); s.r(20,y,168,1,'wood',5); 
        for x in(24,102,180): s.r(x,y+3,3,5,'wood',2.4)
        x=23
        while x<180:
            if y==33 and 76<x+3<126: x+=1; continue
            k=r.randint(4); bottle(s,x,y,k,['green','orange','teal','red','yellow','plum'][r.randint(6)]); x+=[5,6,4,7][k]+r.randint(1,4)
    s.r(75,2,56,42,'dark',.6); s.r(75,2,56,1,'dark',3); s.r(75,43,56,1,'dark',3); s.r(75,2,1,42,'dark',3); s.r(130,2,1,42,'dark',3); pelican(s,85,4,'pink',.86); x=103-twidth('PINK PELICAN')//2; text(s,'PINK PELICAN',x,37,'pink',6,True)
    # stage at the right: curtain, pole
    for x in range(194,W): s.r(x,6,1,72,'red',2.6+1.5*np.sin((x-194)*.72))
    s.r(192,4,W-192,5,'yellow',2.6); 
    for x in range(192,W,5): s.r(x,9,3,2,'yellow',3.2)
    s.r(228,6,2,72,'steel',5); s.r(230,6,1,72,'steel',2)
    # poster
    s.r(4,16,15,21,'cream',4.6); text(s,'BE',8,18,'red',3); s.el(11.5,28,4,4,'yellow',4.5); s.px(10,27,'dark',0); s.px(13,27,'dark',0); s.ln(10,30,13,30,'dark',0); 
    # counter
    s.r(0,72,196,4,'wood',5); s.r(0,72,196,1,'wood',6); s.r(0,76,196,2,'wood',1); s.r(0,78,196,26,'wood',2.4)
    for x in range(0,196,24): s.r(x+3,81,18,19,'wood',2.9); s.r(x+3,81,18,1,'wood',1.2); s.r(x+3,81,1,19,'wood',1.2); s.r(x+20,82,1,18,'wood',3.8)
    s.r(196,78,60,26,'plum',1.6); s.r(196,78,60,2,'orange',3)
    # taps and the tip jar
    for i,m in enumerate(('red','yellow','green')): s.r(148+i*7,60,3,6,m,4); s.r(149+i*7,66,1,6,'steel',5)
    s.r(145,70,24,2,'steel',4); s.r(34,63,9,9,'glass',4); s.r(34,63,9,1,'glass',6); s.r(36,66,5,5,'green',4); 
    s.light(103,22,95,52,1.9,1.1); s.light(40,70,60,40,.8); s.cone(160,6,72,3,30,1.5); s.cone(226,6,78,3,26,2.2); s.colour(103,24,90,58,(255,70,110),.62); s.colour(226,60,50,60,(255,120,50),.45)
    if alarm: s.colour(128,40,260,160,(255,40,30),.62,.6)
    return s.out(-.15)
def booth():
    s=C('dark',1.4); r=np.random.RandomState(3)
    for x in range(0,W): s.r(x,0,1,74,'plum',2.1+1.2*np.sin(x*.55)+.4*np.sin(x*.13))
    s.r(0,0,W,6,'wood',2); s.r(0,6,W,1,'wood',.3)
    for x,y in((26,20),(206,20)):   # speaker stacks
        s.r(x,y,30,66,'dark',2.4); s.r(x,y,30,1,'dark',4.6); s.r(x+29,y,1,66,'dark',.6)
        for cy,q in((y+13,8),(y+34,11),(y+56,8)): s.el(x+15,cy,q,q,'dark',.8); s.el(x+15,cy,q-2,q-2,'dark',3.2); s.el(x+15,cy,q*.4,q*.4,'dark',1.2); s.px(x+11,cy-3,'dark',5.4)
    s.el(128,17,11,11,'steel',3)   # mirror ball
    for j in range(-10,11,3):
        for i in range(-10,11,3):
            if i*i+j*j<100: s.r(128+i-1,17+j-1,2,2,'steel',r.choice([2,3,4,5,6])); 
    s.r(127,0,2,7,'steel',4)
    for k in range(26): x,y=r.randint(0,W),r.randint(8,70); s.r(x,y,3,2,['pink','yellow','teal','orange'][k%4],5,True)
    for x in(70,186): s.r(x-3,6,7,5,'steel',3); s.cone(x,10,100,2,34,2.0)
    text(s,'DJ NYX',107,36,'yellow',5,True,2) if False else None
    s.light(128,20,70,40,1.6); s.colour(70,60,60,70,(255,150,40),.5); s.colour(186,60,60,70,(150,70,255),.55); return s.out(.1)
def boothfront():   # goes in front of her
    s=C('dark',0); s.r(0,0,W,H,'dark',0); a=np.zeros((H,W),bool); y=80; s.r(0,y,W,3,'steel',4); s.r(0,y,W,1,'steel',6); s.r(0,y+3,W,21,'plum',2.2)
    for x in range(0,W,16): s.r(x,y+3,1,21,'plum',.6)
    for cx in(78,176): s.el(cx,y+1,22,3.4,'dark',1); s.el(cx,y+.6,20,2.6,'dark',2.4); s.el(cx,y+.6,6,1.1,'orange',4)
    s.r(112,y-4,32,5,'dark',2.6); s.r(112,y-4,32,1,'dark',5)
    for i in range(9): s.r(114+i*3,y-2,1,2,['green','yellow','red'][i//4],5,True)
    q='ON AIR'; s.r(108,y+7,40,11,'dark',.5); text(s,q,128-twidth(q,1)//2,y+10,'red',5,True); s.light(128,y,140,30,1); im=s.out(0); a[y:]=True; a[y-4:y,112:144]=True
    yy,xx=np.mgrid[0:H,0:W]
    for cx in(78,176): a|=((xx+.5-cx)/22)**2+((yy+.5-y-1)/3.4)**2<=1
    return im,a
def door():
    s=C('brick',2); s.brick(0,0,W,H,lv=1.7,seed=9); s.r(0,0,W,5,'wood',1.4); s.r(72,0,112,H,'wood',2.6); s.r(76,0,104,H,'wood',1.2); s.r(80,0,96,H,'yellow',5,True); yy,xx=np.mgrid[0:H,0:W]
    b=np.tile(BAY,(H//4+1,W//4+1))[:H,:W]; q=(xx>=80)&(xx<176); g=np.clip(1-np.sqrt(((xx-128)/70)**2+((yy-40)/85)**2),0,1); lv=np.clip(np.floor(3.6+g*3+b),0,6).astype(int); s.fc[q]=P['yellow'][lv[q]]
    # the office: a filing cabinet and, oh look, a safe
    s.r(148,58,26,46,'yellow',2,True); s.r(150,60,22,42,'yellow',3,True); s.el(161,79,6,6,'yellow',1,True); s.el(161,79,3,3,'yellow',4,True); s.r(160,72,2,15,'yellow',1,True); s.r(154,78,15,2,'yellow',1,True); s.r(84,40,16,64,'yellow',3,True)
    for y in(42,58,74,90): s.r(86,y,12,13,'yellow',4,True); s.r(90,y+5,4,2,'yellow',1,True)
    s.r(192,30,48,13,'cream',4.4); s.r(192,30,48,1,'cream',6); text(s,'STAFF ONLY',216-twidth('STAFF ONLY')//2,34,'red',3); s.r(20,38,30,24,'cream',3.4); text(s,'MOP',27,42,'dark',1); text(s,'DAY',28,51,'dark',1); s.light(128,60,120,90,1.7); s.colour(128,60,130,100,(255,190,80),.4); return s.out(0)
def street():
    s=C('night',1); r=np.random.RandomState(6)
    yy,xx=np.mgrid[0:H,0:W]; s.l=1.0+yy/H*2.6
    for _ in range(40): x,y=r.randint(150,W),r.randint(0,34); s.px(x,y,'cream',r.choice([3,4,5]))
    # up the hill: row houses, a tower light on the bridge
    for i,(x,t,m) in enumerate(((168,40,'plum'),(188,34,'steel'),(208,28,'plum'),(230,22,'steel'))):
        s.r(x,t,22,H,m,1.5); s.poly([(x-1,t),(x+11,t-9),(x+22,t)],m,1.1); 
        for a in(0,1):
            for b_ in(0,1,2): on=r.rand()<.4; s.r(x+4+a*9,t+6+b_*13,5,7,'yellow' if on else 'night',4.6 if on else 2,on)
        s.r(x+21,t,1,H,m,.3)
    s.brick(0,0,166,82,lv=2.7,seed=2); s.r(0,20,166,3,'concrete',4); s.r(0,23,166,1,'concrete',.8); s.r(162,0,5,82,'concrete',3.6); s.r(166,0,1,82,'concrete',.6)
    s.r(53,1,60,38,'dark',.5); s.r(53,1,60,1,'steel',4); s.r(53,1,1,38,'steel',4); s.r(112,1,1,38,'steel',4); s.r(53,38,60,1,'steel',4); q='PINK PELICAN'; text(s,q,83-twidth(q,1)//2,32,'pink',6,True); pelican(s,68,3,'pink',.74)
    # door + awning
    s.r(60,48,46,36,'wood',1.6)
    for x in(62,84): s.r(x,50,20,34,'red',3.4); s.r(x,50,20,1,'red',5); s.r(x+19,50,1,34,'red',1.4); s.r(x+4,54,12,13,'yellow',5,True); s.r(x+9,54,1,13,'wood',2); s.r(x+4,60,12,1,'wood',2)
    s.r(80,68,2,8,'yellow',4.6); s.r(85,68,2,8,'yellow',4.6)
    for i in range(14): s.r(55+i*4,40,4,7,'cream' if i&1 else 'orange',4.6 if i&1 else 3.8); s.r(55+i*4,47,4,1 if i&1 else 2,'cream' if i&1 else 'orange',3.8 if i&1 else 3)
    for x in(10,122):
        s.r(x,34,34,30,'wood',1.4); s.r(x+2,36,30,26,'plum',2.4); s.r(x+16,36,2,26,'wood',1.4); s.r(x-2,64,38,3,'concrete',4)
    s.r(14,40,11,16,'cream',4.6); text(s,'2',16,42,'red',3); text(s,'1',21,42,'red',3); s.r(16,49,7,1,'dark',1); s.r(16,51,7,1,'dark',1); s.r(141,41,12,16,'orange',4.4); s.r(143,43,8,6,'yellow',5); s.r(143,51,8,1,'dark',1); s.r(143,53,6,1,'dark',1)
    s.r(0,82,W,6,'concrete',3.4); s.r(0,82,W,1,'concrete',4.8); s.r(0,88,W,2,'concrete',1.2); s.r(0,90,W,14,'asph',2)
    for x in range(0,W,26): s.r(x,83,1,5,'concrete',2)
    s.r(118,68,9,14,'steel',3.2); s.r(117,67,11,2,'steel',4.6); s.r(121,70,1,12,'steel',2); s.r(124,70,1,12,'steel',2); s.el(131,77,5,5,'dark',1.6); s.el(137,79,4,3.5,'dark',1.4)   # bins
    s.r(148,72,5,10,'red',4); s.r(147,74,7,2,'red',4.8); s.r(149,70,3,2,'red',5)   # hydrant
    s.r(44,8,2,76,'dark',2.6); s.r(36,8,10,2,'dark',2.6); s.r(33,9,7,3,'yellow',6,True); s.cone(36,12,88,3,24,1.8)
    for i in range(5): s.r(62+i*8+(i%2)*3,93+i%3*3,14,1,'pink',3.6-(i%2)*.6)
    for i in range(4): s.r(28+i*3,92+i*3,12-i,1,'yellow',4)
    s.light(83,64,50,40,1.7); s.light(83,18,72,46,1.5); s.colour(83,18,84,60,(255,70,110),.6); s.colour(83,60,44,40,(255,180,80),.35); return s.out(0)
def skyline():   # the end of the opening: morning, the bridge, and somewhere to go
    s=C('orange',3); yy,xx=np.mgrid[0:H,0:W]; b=np.tile(BAY,(H//4+1,W//4+1))[:H,:W]
    sky=hx('2c1440 4a1c50 7a2850 b03c44 e25a30 fc8634 ffb450 ffe08c'); t=yy/62*6.2; t=t+1.6*np.clip(1-np.sqrt(((xx-150)/90)**2+((yy-60)/40)**2),0,1); im=sky[np.clip(np.floor(t+b),0,7).astype(int)]
    sun=(xx+.5-150)**2+(yy+.5-52)**2<=19**2; im[sun]=hx('fff4c0')[0]
    for k,y0 in enumerate(range(50,72,4)): im[y0:y0+1+k//2,:][sun[y0:y0+1+k//2,:]]=sky[6]
    r=np.random.RandomState(2)
    for cx,cy,w in((40,16,34),(96,9,26),(206,14,40),(180,26,30),(70,30,22),(236,32,24)):
        for j in range(3): x0,x1=cx-w//2+j*3+r.randint(4),cx+w//2-j*4; im[cy-j,max(0,x0):x1]=sky[min(7,2+cy//8+1+(j==0))]
    F=(lambda c,q: im.__setitem__(q,c)); hill=hx('8a2c3c 6a2038 48183a 2a1030'); f=lambda a,c,p:a+c*np.sin(xx/p)
    im[yy>=70+3*np.sin(xx/37+1)+2*np.sin(xx/11)]=hill[0]
    im[(yy>=72)]=np.where(((yy*3+xx//7+(xx*yy)//31)%5<2)[...,None],sky[5],hill[0]*1.15)[yy>=72]   # bay, glittering
    br=hx('c83418 7a1c18 ff7a34'); T=(34,122)   # the bridge
    for x in T:
        im[14:80,x:x+3]=br[0]; im[14:80,x+7:x+10]=br[0]; im[14:80,x+2:x+3]=br[1]; im[14:80,x+9:x+10]=br[1]
        for y in(14,26,38,50): im[y:y+3,x:x+10]=br[0]; im[y+2:y+3,x:x+10]=br[1]
    im[64:66,:180]=br[0]; im[66:67,:180]=br[1]; im[63:64,:180]=br[2]
    for x in range(0,180):
        if x<34: y=64-(x+10)/44*50 if x>-10 else 64; y=16+((34-x)/44)**1.3*46
        elif x<=131: u=(x-82.5)/48.5; y=60-44*u*u
        else: y=16+((x-131)/49)**1.2*46
        y=int(min(y,63)); im[y:y+1,x]=br[0]
        if x%4==0: im[y:63,x]=im[y:63,x]*.45+br[0]*.55
    for x,w,h in((176,8,34),(185,9,44),(195,7,30),(203,10,52),(214,8,38),(223,12,30),(236,8,46),(245,11,34)):   # downtown
        im[78-h:80,x:x+w]=hill[2]; im[78-h:80,x]=hill[1]; 
        for y in range(80-h,78,3):
            for q in range(x+2,x+w-1,2): 
                if r.rand()<.33: im[y,q]=sky[7]
    im[18:27,207:208]=hill[2]; im[18,207]=(255,80,60); im[(yy>=80+2*np.sin(xx/19)+1.5*np.sin(xx/7))&(xx>150)]=hill[2]
    im[yy>=88+3*np.sin(xx/23+2)]=hill[3]
    for x in range(-4,W,17):   # rooftops in front
        h=92+r.randint(0,5); im[h:,max(0,x):x+16]=hill[3]*.8; im[h,max(0,x):x+16]=hill[0]; im[h+4:h+7,max(0,x+5):x+8]=sky[6] if r.rand()<.6 else hill[2]
    return np.clip(im,0,255).astype(np.uint8)
def grow():
    s=C('concrete',2); s.r(0,0,W,80,'concrete',2.9); r=np.random.RandomState(5)
    for x in range(0,W,40): s.r(x,0,1,80,'concrete',1.6)
    for y in(26,53): s.r(0,y,W,1,'concrete',1.8)
    for _ in range(9): x,y=r.randint(0,W),r.randint(0,60); s.r(x,y,1,r.randint(6,20),'brick',3)
    def leaf(cx,cy,q,lv):
        for a in(-2.75,-2.2,-1.57,-.94,-.39,.25,2.9): 
            L=q*(1 if abs(a+1.57)<.1 else .85 if a<0 else .55); ex,ey=cx+np.cos(a)*L,cy+np.sin(a)*L*.95; s.ln(cx,cy,ex,ey,'green',lv+.5); mx,my=(cx+ex)/2,(cy+ey)/2; s.r(mx-1,my,3,1,'green',lv+.9); s.r(mx,my-1,1,3,'green',lv)
    def plant(x,base,q):
        s.poly([(x-7,base-9),(x+7,base-9),(x+5,base),(x-5,base)],'orange',3.4); s.r(x-8,base-11,17,3,'orange',4.4); s.r(x-1,base-11-q,2,q,'green',2)
        for k in range(5): yy=base-14-k*q/5.2; leaf(x-(5-k)*1.6,yy,8-k*.7,2.6+k*.3); leaf(x+(5-k)*1.6,yy,8-k*.7,2.9+k*.3)
        for k in range(3): s.el(x+(k-1)*4,base-14-q*.55-(k==1)*q*.4,2.6,4.2,'green',5); s.px(x+(k-1)*4,base-16-q*.55-(k==1)*q*.4,'orange',5)
    s.r(0,70,W,5,'wood',4.4); s.r(0,70,W,1,'wood',5.6); s.r(0,75,W,2,'wood',.8); s.r(0,77,W,27,'dark',1.1)
    for x in range(6,W,50): s.r(x,77,5,27,'wood',2.4)
    for x in range(18,W,36): plant(x,70,24+r.randint(0,7))
    for i,x in enumerate(range(30,W,64)):   # lamps
        s.r(x+2,0,1,6,'dark',1); s.r(x+30,0,1,6,'dark',1); s.poly([(x,12),(x+4,6),(x+29,6),(x+33,12)],'steel',3.4); s.r(x,12,34,2,'yellow',6,True); s.cone(x+16,14,96,16,40,2.0); s.colour(x+16,40,44,60,(255,200,70),.38)
    s.r(100,20,26,18,'cream',4.8); text(s,'FERNS',113-twidth('FERNS')//2,23,'green',3); text(s,'ONLY',113-twidth('ONLY')//2,30,'green',3)
    for i in range(7): x=14+i*34; s.r(x,88,13,12,'glass',3.4); s.r(x+1,91,11,8,'green',3.2); s.r(x,86,13,2,'yellow',4)
    return s.out(-.2)
def lab():
    s=C('steel',2); s.r(0,0,W,76,'steel',2.9); r=np.random.RandomState(12)
    for x in range(0,W,13): s.r(x,0,1,76,'steel',2.1)
    for y in range(0,76,13): s.r(0,y,W,1,'steel',2.1)
    for _ in range(12): x,y=r.randint(0,20)*13,r.randint(0,6)*13; s.add(x+1,y+1,12,12,r.choice([-.6,-.4,.4]))
    s.el(218,24,17,17,'dark',1); s.el(218,24,14,14,'dark',.3)   # the fan
    for a in range(5): t=a*1.2566+.3; s.poly([(218,24),(218+13*np.cos(t),24+13*np.sin(t)),(218+13*np.cos(t+.55),24+13*np.sin(t+.55))],'steel',4)
    s.el(218,24,3,3,'steel',5); s.r(202,23,33,1,'dark',2.4); s.r(217,8,1,33,'dark',2.4)
    s.r(8,5,44,28,'cream',4.6); s.r(8,5,44,8,'red',3.4); text(s,'SAFETY!',30-twidth('SAFETY!')//2,7,'cream',6); text(s,'DAYS SINCE',30-twidth('DAYS SINCE')//2,15,'dark',1); s.r(24,22,12,9,'dark',1); text(s,'0',28,24,'red',5,True)
    s.r(0,48,96,2,'steel',4.4); s.r(0,50,96,1,'steel',.8)
    for x,m in((4,'teal'),(16,'orange'),(28,'yellow'),(44,'teal'),(58,'red'),(72,'teal'),(84,'orange')): s.r(x,39,8,9,m,3.4); s.r(x,39,1,9,m,5.4); s.r(x+1,37,6,2,'cream',3.4); s.r(x+1,42,6,3,'cream',4.6)
    s.r(0,74,W,4,'steel',5); s.r(0,74,W,1,'steel',6); s.r(0,78,W,2,'steel',.8); s.r(0,80,W,24,'steel',2)
    for x in range(8,W,44): s.r(x,82,36,18,'steel',2.7); s.r(x+16,84,5,2,'steel',5)
    def flask(x,m,q,tall=False):
        if tall: s.r(x-3,74-26,7,24,'glass',3.6); s.r(x-2,74-14,5,12,m,5); s.r(x-4,74-27,9,1,'glass',6); s.r(x-3,74-26,1,24,'glass',6); s.r(x-5,72,11,2,'dark',2); return
        s.el(x,74-q,q,q,'glass',3.4); s.r(x-2,74-q*2-8,5,10,'glass',3.6); s.r(x-3,74-q*2-9,7,1,'glass',6)
        yy,xx=np.mgrid[0:H,0:W]; k=((xx+.5-x)**2+(yy+.5-74+q)**2<=(q-1)**2)&(yy>74-q-1); s.m[k]=s.names.index(m); s.l[k]=5; s.r(x-q+2,74-q-2,1,3,'glass',6); s.px(x+q//3,74-q+2,m,6); s.px(x-q//3,74-q+4,m,6)
    flask(108,'teal',9); flask(140,'orange',7); flask(166,'teal',10); flask(124,'yellow',0,True); flask(188,'pink',0,True); s.ln(108,48,124,44,'glass',5); s.ln(124,44,140,50,'glass',5); s.ln(166,44,188,42,'glass',5); s.ln(140,50,166,44,'glass',4)
    for x in(214,236): s.r(x,56,17,18,'yellow',4); s.r(x,56,17,1,'yellow',6); s.r(x,61,17,1,'yellow',2); s.r(x,68,17,1,'yellow',2); s.r(x+16,56,1,18,'yellow',2); s.poly([(x+8,62),(x+4,67),(x+12,67)],'dark',0)
    for x in(50,150): s.r(x,0,40,3,'cream',6,True); s.cone(x+20,3,100,22,52,1.5)
    s.colour(166,64,40,34,(60,240,200),.4); s.colour(140,66,24,24,(255,140,50),.35); return s.out(-.1)
FL=["......kkkk......","....kkPPPPkk....","...kPPHPPPPPk...","...kPHPPPPKPk...","...kPPPPPPPPkk..","...kPPPkkkPPPOk.","...kPPPk..kOOKk.","....kPPPk..kKk..","....kPPPk...k...",".....kPPPk......","......kPPPk.....","......kPPPk....."]
def flamingo():   # the pool float
    im=np.zeros((52,64,4),np.uint8); col=dict(k=(60,14,40),P=(255,120,140),H=(255,200,205),O=(255,244,224),K=(30,12,28),D=(220,74,110)); yy,xx=np.mgrid[0:52,0:64]
    def el(cx,cy,rx,ry,c): q=((xx+.5-cx)/rx)**2+((yy+.5-cy)/ry)**2<=1; im[q,:3]=c; im[q,3]=255
    el(34,40,27,11,col['k']); el(34,40,26,10,col['D']); el(34,38.5,25,8.6,col['P']); el(33,36,19,4,col['H']); el(33.5,37.2,19,4.4,col['P']); el(36,36,13,3.6,col['k']); el(36,36.6,12,3,(120,30,66)); el(54,33,8,5,col['k']); el(54,33,7,4,col['P']); el(56,31,6,3,col['H'])
    for t in np.linspace(0,1,70):   # neck
        x=16-5*np.sin(t*3.1)+t*3; y=38-t*25; 
        for rr,c in((5.2,col['k']),):
            el(x,y,rr,rr,c)
    for t in np.linspace(0,1,70): x=16-5*np.sin(t*3.1)+t*3; y=38-t*25; el(x,y,4.2,4.2,col['P'])
    for t in np.linspace(.05,.9,60): x=14.4-5*np.sin(t*3.1)+t*3; y=38-t*25; el(x,y,1.1,1.1,col['H'])
    el(21,10,7.6,6.4,col['k']); el(21,10,6.6,5.4,col['P']); el(19,8,2.6,1.6,col['H']); el(30,12.5,5.6,3.6,col['k']); el(29.4,12,4.6,2.6,col['O']); el(33,14,3,2.6,col['K']); el(23,8.6,1.6,1.8,col['K']); im[8,23]=(255,255,255,255); return im
def barfront():   # she works behind it
    s=C('wood',2.4); y=84; s.r(0,y,W,4,'wood',5); s.r(0,y,W,1,'wood',6); s.r(0,y+4,W,2,'wood',1); s.r(0,y+6,W,20,'wood',2.4)
    for x in range(0,W,24): s.r(x+3,y+9,18,19,'wood',2.9); s.r(x+3,y+9,18,1,'wood',1.2); s.r(x+3,y+9,1,19,'wood',1.2)
    s.r(20,y-13,11,13,'glass',4); s.r(20,y-13,11,1,'glass',6); s.r(21,y-7,9,7,'green',4); s.r(22,y-9,5,3,'green',5); s.r(80,y-3,16,4,'cream',4.4); s.r(83,y-4,9,1,'cream',5.4); s.light(110,y,150,40,1); im=s.out(0); a=np.zeros((H,W),bool); a[y:]=True; a[y-13:y,20:31]=True; a[y-3:y,80:96]=True; a[y-4,83:92]=True; return im,a
def title():
    from PIL import ImageFont,ImageDraw; import glob
    f=ImageFont.truetype(FONT,34); im=Image.new('L',(256,64),0); d=ImageDraw.Draw(im); a_,b_=d.textlength('SAN',font=f),d.textlength('FERRO',font=f); w=a_+b_+13; d.text((124-w/2,8),'SAN',font=f,fill=255); d.text((124-w/2+a_+13,8),'FERRO',font=f,fill=255); im=im.transform(im.size,Image.AFFINE,(1,.16,-5,0,1,0),Image.BICUBIC); m=np.array(im)>120
    from scipy import ndimage as ND
    o=np.zeros((64,256,4),np.uint8); k=ND.binary_dilation(m,iterations=2); sh=np.roll(np.roll(k,3,0),3,1); o[sh]=(24,10,24,255); o[k]=(24,10,24,255); ys=np.where(m.any(1))[0]; y0,y1=ys.min(),ys.max(); yy,xx=np.mgrid[0:64,0:256]; b=np.tile(BAY,(16,64)); r=hx('b02c14 dc4a16 ff6a1c ff8c30 ffb84c ffe28a')[::-1]
    t=np.clip(np.floor((yy-y0)/(y1-y0)*4.6+b*.9),0,5).astype(int); o[m,:3]=r[t][m]; e=m&~np.roll(m,1,0); o[e,:3]=(255,246,200); return o
def burst(seed):
    r=np.random.RandomState(seed); im=np.zeros((104,256,4),np.uint8); from PIL import ImageDraw; q=Image.new('1',(256,104)); d=ImageDraw.Draw(q)
    for i in range(52):
        a=i*2*np.pi/52+r.rand()*.08; c,s_=np.cos(a),np.sin(a); R=1/max(abs(c)/120,abs(s_)/54); L=.10+.20*r.rand()+(.10 if i%3==0 else 0); w=2.2+2.6*r.rand(); p=lambda t,o:(114+c*R*t-s_*o,50+s_*R*t+c*o); d.polygon([p(1.05,w),p(1.05,-w),p(1-L,0)],fill=1)
    m=np.array(q); im[m]=(255,248,232,255); return im
FONT=None
ALL=dict(bar=bar,booth=booth,door=door,street=street,skyline=skyline,grow=grow,lab=lab)
if __name__=='__main__':
    D={k:f() for k,f in ALL.items()}; D['alarm']=bar(True); fr,a=boothfront(); q=D['booth'].copy(); q[a]=fr[a]; q2=D['lab'].copy(); f=flamingo(); m=f[...,3]>0; q2[50:102,176:240][m]=f[m][:,:3]
    L=[D['street'],D['bar'],D['door'],q2]; im=np.concatenate([np.concatenate(L[i:i+2],1) for i in range(0,4,2)],0); Image.fromarray(im).resize((im.shape[1]*4,im.shape[0]*4),0).save('o.png')

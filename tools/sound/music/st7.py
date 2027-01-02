"""RENT CONTROL 80.8 (beats, and 808s your downstairs neighbor knows by name) and SLOW LANE FM (machines with their feelings on, singing down a tube). Every word and note's ours."""
from voice import *
from st01 import mel
from st23 import riser
from st6 import P
words("""no=N OW;parking=P AA R.K IH NG;any=EH.N IY;time=T AY M;street=S T R IY T;sweeper=S W IY.P ER;on=AA N;my=M AY;line=L AY N;six=S IH K S;tickets=T IH.K IH T S;the=DH AX;dash=D AE SH;and=AE N D;every=EH V.R IY;one=W AH N;of=AH V;them=DH EH M;is=IH Z;mine=M AY N
i=AY;parked=P AA R K T;it=IH T;a=AX;hill=HH IH L;put=P UH T;brick=B R IH K;behind=B IH.HH AY N D;wheel=W IY L;read=R EH D;sign=S AY N;had=HH AE D;was=W AH Z;another=AX.N AH.DH ER;meter=M IY.T ER;wants=W AA N T S;card=K AA R D;in=IH N;car=K AA R;truck=T R AH K;boulevard=B UH.L AX.V AA R D
rent=R EH N T;room=R UW M;rooms=R UW M Z;closet=K L AA.Z IH T;closets=K L AA.Z IH T S;got=G AA T;view=V Y UW;views=V Y UW Z;pay=P EY;for=F AO R;that=DH AE T;too=T UW;landlord=L AE N D.L AO R D;said=S EH D;he's=HH IY Z;sorry=S AA.R IY;then=DH EH N;he=HH IY;charged=CH AA R JH D;me=M IY
neighbor's=N EY.B ER Z;neighbor=N EY.B ER;living=L IH.V IH NG;yard=Y AA R D;skrt=S K ER T;yeah=Y EA;what=W AH T;uh=AH;ay=EY;hey=HH EY;bip=B IH P;beep=B IY P
mind=M AY N D;fog=F OH G;fam=F AE M;can't=K AA N T;see=S IY;road=R OW D;that's=DH AE T S;lot=L OH T;load=L OW D;at=AE T;roundabout=R AW N.D AX.B AW T;there's=DH EA Z;turn=T ER N;around=AX.R AW N D;round=R AW N D;two=T UW;hundred=HH AH N.D R AX D;yards=Y AA D Z;you'll=Y UW L;be=B IY;late=L EY T;later=L EY.T AX
take=T EY K;left=L EH F T;lights=L AY T S;you=Y UW;took=T UH K;waiter=W EY.T AX;been=B IY N;all=AO L;over=OW.V AX;map=M AE P;am=AE M;i'm=AY M;key=K IY;want=W OH N T;to=T UW;get=G EH T;home=HH OW M;before=B IH.F AO;dark=D AA K;listening=L IH S.N IH NG;recalculating=R IY.K AE L.K Y UH.L EY.T IH NG
missed=M IH S T;bridge=B R IH JH;has=HH AE Z;toll=T OW L;queue=K Y UW;visit=V IH.Z IH T;bruv=B R AH V;innit=IH.N IH T
roommates=R UW M.M EY T S;fork=F AO R K;spoon=S P UW N;knife=N AY F;says=S EH Z;moving=M UW.V IH NG;out=AW T;his=HH IH Z;life=L AY F;we=W IY;split=S P L IH T;eleven=IH.L EH.V AX N;there=DH EH R;are=AA R;us=AH S;here=HH IH R;met=M EH T;other=AH.DH ER;nine=N AY N;they=DH EY;come=K AH M;once=W AH N S;year=Y IH R
heater's=HH IY.T ER Z;heartbeat=HH AA R T.B IY T;window's=W IH N.D OW Z;draft=D R AE F T;asked=AE S K T;about=AX.B AW T;mold=M OW L D;laughed=L AE F T;share=SH EH R;couch=K AW CH;wear=W EH R;bill=B IH L;tear=T EH R;it's=IH T S;if=IH F;squint=S K W IH N T;bear=B EH R
fridge=F R IH JH;light=L AY T;but=B AH T;nothing=N AH.TH IH NG;kitchen=K IH.CH AX N;sink=S IH NG K;stove=S T OW V;shower=SH AW.ER;door=D AO R;floor=F L AO R;more=M AO R;says=S EH Z;his=HH IH Z
baby=B EY.B IY;you're=Y AO R;double=D AH.B AX L;right=R AY T;across=AX.K R AO S;heart=HH AA R T;your=Y AO R;hazards=HH AE.Z ER D Z;talk=T AO K;till=T IH L;dawn=D AO N;don't=D OW N T;tow=T OW;slow=S L OW;ooh=UW;oh=OW;night=N AY T
text=T EH K S T;when=W EH N;towed=T OW D;so=S OW;know=N OW;from=F R AH M;tell=T EH L;girl=G ER L;boy=B OY;call=K AO L;mama=M AA.M AX
lit=L IH T;candle=K AE N.D AX L;not=N AA T;love=L AH V;power's=P AW.ER Z;bill's=B IH L Z;above=AX.B AH V;grade=G R EY D;stay=S T EY;keep=K IY P;warm=W AO R M;burn=B ER N;it=IH T;down=D AW N;low=L OW;closer=K L OW.S ER;cold=K OW L D;old=OW L D;fuse=F Y UW Z;lose=L UW Z;nothing=N AH.TH IH NG;leave=L IY V;cause=K AH Z;with=W IH TH
closet's=K L AA.Z IH T S;heater=HH IY.T ER;away=AX.W EY;view's=V Y UW Z;room's=R UW M Z""")
def vinyl(g,seed=1,rate=9):   # dust
    r=np.random.default_rng(seed); x=np.zeros((2,g.N),F4); m=int(g.N/SR*rate); k=r.integers(0,g.N,m); x[r.integers(0,2,m),k]=r.exponential(1.,m)*r.choice([-1,1],m); x=flt(x,[('hp',900),('lp',6500)]); return x/np.abs(x).max()+flt(r.standard_normal((2,g.N)).astype(F4),[('hp',700),('lp',5200)])*.006
def chain(p,drive=2.2,lo=130,pres=5,air=7):   # what you do to a voice
    return p.eq(('hp24',lo),('pk',320,-3,.9),('pk',1600,3,.9),('pk',2700,pres-1,.8),('hs',6500,air)).fx(comp,10,5,.003,.07).fx(sat,drive,.1)
def tuck(g,p,db=6.):   # while there's somebody talking, the rest of them lean out of the way of the words
    n=g.mix.shape[1]; v=np.abs(p.b).max(0)[:n]; k=int(.06*SR); e=np.convolve(v,np.ones(k)/k,'same'); e=np.clip(e/(np.percentile(e[e>1e-4],60)+1e-9),0,1).astype(F4); f=np.fft.rfftfreq(n,1/SR); w=np.exp(-.5*(np.log2(np.maximum(f,1)/1650)/.75)**2)
    for c in(0,1): g.mix[c]-=(np.fft.irfft(np.fft.rfft(g.mix[c])*w,n)*e*(1-10**(-db/20))).astype(F4)
    return p
def dbl(p,ms=17,det=.35,mix=.5):   # said twice, not quite the same
    b=p.b; n=b.shape[1]; w=vd(b[0],(ms+det*lfo(n,.31))*SR/1000); q=vd(b[1],(ms*1.45+det*lfo(n,.23,.4))*SR/1000); p.b=np.array([b[0]+mix*w,b[1]+mix*q],F4); return p
def roll(n,seed,dens=.22):   # hats: eighths, with something always falling down the stairs
    r=np.random.default_rng(seed); o=''
    for b in range(n):
        for i in range(8): c='x' if i%2==0 else 'o'; o+=('r' if r.random()<dens and i not in(0,) else c)+('o' if r.random()<dens*.8 else '.')
    return o
# ---------------------------------------------------------------- RENT CONTROL 80.8: nobody talks. Beats, and the downstairs neighbor
def gap(g,p,*spans):   # everybody out for a beat, which is most of what makes the next one land
    e=np.ones(g.N,F4); r=int(.006*SR)
    for x0,x1 in spans: i,j=int(g.sec(x0*g.bpb)*SR),int(g.sec(x1*g.bpb)*SR); e[i:j]=0; e[max(0,i-r):i]=np.linspace(1,0,min(r,i)); 
    p.b*=e; return p
def low(p,dark=1900): return p.fx(sat,3.2,.15).fx(harm,1.1,7,170,dark).eq(('hp',30),('pk',60,1.5,.8),('pk',420,-2,.8))
def tail(g,dt,fb,rv,hf=.45,seed=70,room=.4):
    g.mix+=echo(g.send('dly'),g.sec(dt[0]),g.sec(dt[1]),fb,3400,450); g.mix+=conv(g.send('rev'),reverb_ir(rv,hf,.02,7000,300,seed)); g.mix+=conv(g.send('room'),reverb_ir(room,.6,.003,9500,300,seed+1,'plate'))
def noparking():   # trap: a music box, an 808 that won't sit still, and hats falling down the stairs
    g=Song('NO PARKING ANY TIME',140,44,'F minor',swing=.5,sections=[(0,'intro'),(4,'A'),(12,'B'),(20,'A2'),(28,'break'),(32,'A3'),(40,'out')]); KD=dict(d=.22,f=52,top=230,drv=3.,click=1.2); hole=[(11.75,12),(19.75,20),(31.5,32),(39.875,40)]
    ka='X.....x...x..... X..x......x...x.'; kb='X.........x..x.. X..x..x......... X.....x...x..... X.x......xx...x.'
    k=g.part('kick',False); k.hits(ka,'kick',4,8,**KD).hits(kb,'kick',12,8,**KD).hits(ka,'kick',20,8,**KD).hits('X...............................','kick',28,2,**KD).hits(ka,'kick',32,8,**KD).hits('X...............................','kick',40,4,**KD); gap(g,k,*hole).fx(sat,1.8).out(-19.5)
    A=mel('F1:1.5! F1:1 >Ab1:.5 F1:1 | Db2:.75! Db2:1.75 >Ab2:.5 F2:1 | Bb1:1.5! Bb1:1 >Db2:.5 Bb1:1 | C2:.75! C2:1.75 >C3:.5 G1:1'); B=mel('F1:2.5! >F2:.5 C2:1 | r:.75 F1:1.25 >Ab1:1 >F1:1 | Db2:2! >Db3:.5 >Db2:.5 Ab1:1 | C2:.5! C2:1.75 >E2:.25 >G2:.5 C2:1')
    s=g.part('bass'); [s.play(A,'boom',at,glide=.09,gate=.98,hum=.001,velh=.02) for at in(4,8,20,24,32,36)]; [s.play(B,'boom',at,glide=.1,gate=.98,hum=.001,velh=.02) for at in(12,16)]
    s.play(mel('F1:4! | r:4 | Db2:3 >Db1:1 | C2:2! r:2'),'boom',28,glide=.3,gate=1).play(mel('F1:4! | r:4 | Db2:4! | C2:3! >C1:1'),'boom',40,glide=.3,gate=1); gap(g,low(s),*hole).duck(.55,.09).out(-14.6)
    d=g.part('kit',False)
    for at,n in((4,8),(12,8),(20,8),(32,8)): d.hits('........X.......','clap',at,n,.95,d=.2).hits('........x.......','snare',at,n,.55,f=205,d=.13)
    d.hits('........X.......','clap',28,4,.6,d=.2).hits('..............................rr '+'.'*32,'snare',4,8,.30,f=250,d=.08).hits('..........................o..o..','rim',12,8,.38,.4).hits('..............................rr '+'.'*32,'snare',20,8,.30,f=250,d=.08).hits('..............................rr '+'.'*32,'snare',32,8,.30,f=250,d=.08).hits('x.x.x.x.xxxxxxxxrrrrrrrr........','snare',30,2,.34,f=230,d=.09)
    d.hits(roll(8,1),'hat',4,8,.30,.12).hits('x...x...x...x.r. x...x...x.x.x.xx','hat',12,8,.30,.12).hits(roll(8,2,.3),'hat',20,8,.30,.12).hits(roll(8,3,.34),'hat',32,8,.30,.12).hits('x...x...x...x...','hat',40,4,.22,.12).hits('..............x.','ohat',4,8,.18,-.25,choke=2).hits('......x.........','ohat',12,8,.18,-.25,choke=3).hits('..............x.','ohat',20,8,.18,-.25,choke=2).hits('......x.......x.','ohat',32,8,.18,-.25,choke=2)
    for at in(4,20,32): d.hits('X'+'.'*127,'crash',at,8,.27,.3 if at!=20 else -.3)
    d.hits('..x...x...x...x.','snap',0,4,.35,.3).hits('..x...x...x...x.','snap',28,4,.35,.3); gap(g,d,*hole).fx(comp,5,3,.008,.07).out(-18,room=-15)
    L=mel('F4:.5 C5:.5 Ab4:.5 C5:.5 G4:.5 C5:.5 Ab4:.5 E4:.5 | F4:.5 C5:.5 Ab4:.5 C5:.5 Db5:1 C5:1 | Bb4:.5 F5:.5 Db5:.5 F5:.5 C5:.5 F5:.5 Db5:.5 Bb4:.5 | C5:.5 G5:.5 E5:.5 G5:.5 Ab5:.5 G5:.5 E5:1'); L2=mel('F4:1 r:.5 C5:.5 Ab4:1 G4:1 | F4:1 r:1 Db5:1 C5:1 | Bb4:1 r:.5 F5:.5 Db5:1 C5:1 | C5:1 r:1 Ab5:1 G5:1')
    h=g.part('bell'); [h.play(L,'bell',at,gate=.95) for at in(0,4,8,20,24,28,32,36,40)]; [h.play(L2,'bell',at,gate=1.2) for at in(12,16)]
    h.eq(('hp',280),('pk',900,-2,.9)).fx(tape,.4,.9,6,.05,2).fx(chorus,.7,1.4,7,.35).cutauto([(0,700),(3.8,2600),(4,9000),(12,6000),(19.9,6000),(20,11000),(28,1100),(31.5,6000),(32,12000),(40,12000),(40.1,1800),(44,900)],.2,0); gap(g,h,(31.75,32)).out(-18.5,rev=-9,dly=-12)
    w=g.part('pad'); vv=voice(['Fm','Db','Bbm','C7'],'F3','C5',4); [w.play([[0,3.9,vv[i],.7]],'strings',at+i,cut=1500,a=.3) for at in range(4,44,4) for i in range(4)]; w.eq(('hp',300)).duck(.4,.15).out(-26,rev=-9)
    u=g.part('flute'); U=mel('r:1 C5:1 >Db5:.5 C5:.5 Ab4:1 | >F4:3 r:1 | r:1 Db5:1 >F5:.5 Db5:.5 Bb4:1 | >C5:2.5 >E5:.5 r:1'); [u.play(U,'whistle',at,glide=.06) for at in(12,16)]; [u.play(U,'whistle',at,glide=.06,tr=12,vel=.7) for at in(32,36)]; u.fx(tape,.3,.8,6,.05,8).eq(('hp',350)).out(-20.5,rev=-8,dly=-9)
    b=g.part('horns'); X=['F','Db','Bb','C']; [b.play([[0,.45,[nn(n+'3'),nn(n+'2')],1.],[1.5,.3,[nn(n+'3'),nn(n+'2')],.8]],'brass',at+i,cut=1900,fenv=1.2,a=.008,r=.08) for at in(20,24,32,36) for i,n in enumerate(X)]; b.fx(sat,2.2).eq(('hp',150),('pk',1300,3,.9)).out(-21,rev=-10)
    o=g.part('choir'); v5=voice(['Fm','Db','Bbm','C7'],'F4','C6',3); [o.play([[0,3.9,v5[i],.7]],'ooh',at+i) for at in(28,36) for i in range(4)]; o.out(-24,rev=-6)
    f=g.part('air',False); f.b=riser(g,3,4)+riser(g,18.75,19.75,5)+riser(g,29.5,31.5,6); f.out(-27,rev=-12); tail(g,(1,.75),.38,2.1,.4,71)
    return g.master([('ls',75,1.5),('hs',8000,1.5)],4,1.25,ride=[(0,-3),(3.9,-1.5),(4,0),(12,-.5),(19.9,-.5),(20,.2),(28,-2.5),(31.9,-1),(32,.4),(40,-1.5),(44,-3)])
def mindthefog():   # drill: the 808 slides about like a bus on wet leaves
    g=Song('MIND THE FOG',142,44,'E minor',swing=.5,sections=[(0,'intro'),(4,'A'),(12,'B'),(20,'A2'),(28,'break'),(32,'A3'),(40,'out')]); KD=dict(d=.2,f=54,top=240,drv=3.,click=1.3); hole=[(11.75,12),(19.5,20),(31.5,32),(39.75,40)]; full=((4,8),(12,8),(20,8),(32,8))
    kp='X.....x......... ...x..x......... X.....x.....x... ...x......x..x..'; kq='X.....x......x.. ...x............ X..x........x... ...x..x...x.....'; sn='........X....... ............X... ........X....... ............X.x.'
    k=g.part('kick',False); [k.hits(kq if at==12 else kp,'kick',at,n,**KD) for at,n in full]; k.hits('X'+'.'*63,'kick',28,4,**KD).hits('X'+'.'*63,'kick',40,4,**KD); gap(g,k,*hole).fx(sat,1.8).out(-20)
    s=g.part('bass'); a=mel('E1:1.5! >E2:.5 >B1:1 E1:1 | r:.75 E1:.75 >G1:1.5 >F#1:1 | C2:1.5! C2:.5 >G2:.5 >C2:1.5 | r:.75 B1:1.25 >D#2:.5 >B2:.5 >B1:1'); c=mel('E1:1.5! E1:1 >E2:.5 >E1:1 | r:.75 G1:1.25 >A1:.5 >B1:1.5 | C2:1.5! >C3:.5 >C2:1 >E2:1 | r:.75 B1:1.25 >F#2:1 >B1:1')
    [s.play(c if at in(12,16,24,36) else a,'boom',at,glide=.13,gate=1,hum=.001,velh=.02) for at in(4,8,12,16,20,24,32,36)]; [s.play(mel('E1:4! | >B1:4 | C2:4! | B1:2! >B0:2'),'boom',at,glide=.5,gate=1) for at in(28,40)]; gap(g,low(s),*hole).duck(.5,.09).out(-14.6)
    d=g.part('kit',False); ht='x..x..x.x..x..x. x..x..x.x..x.rx. x..x..x.x..x..x. x..x..r.x..xoxr.'; h2='x..x..x...x..x.. x..x..x...xr.x.. x..x..x...x..x.. x.rx..x.x.xxrxr.'
    for at,n in full: d.hits(sn,'snare',at,n,.95,f=230,d=.12,wire=1.).hits(sn,'clap',at,n,.45,.1,d=.12).hits(h2 if at in(12,32) else ht,'hat',at,n,.30,.15).hits('..o..o....o..o..','rim',at,n,.20,-.4,f=1).hits('..............o. ................','ohat',at,n,.17,-.25,choke=2).hits('X'+'.'*127,'crash',at,8,.24,.3)
    d.hits('x..x..x.x..x..x.','hat',2,2,.2,.15).hits('x..x..x.x..x..x.','hat',28,3,.22,.15).hits('x..x..x.x..x..x.','hat',40,4,.2,.15).hits('........X....... ............X...','rim',28,4,.5).hits('x..x..x..x..x.rr','snare',19,1,.3,.2,f=260,d=.07); gap(g,d,*hole).fx(comp,5,3,.008,.07).out(-18.3,room=-15)
    h=g.part('piano'); L=mel('E5:1 D#5:.5 E5:.5 B4:1 G4:1 | F#4:1.5 G4:.5 B4:2 | C5:1 B4:.5 C5:.5 G4:1 E4:1 | D#4:1.5 F#4:.5 A4:1 F#4:1'); L2=mel('B4:.5 E5:.5 G5:1 F#5:.5 E5:.5 D#5:1 | E5:1.5 B4:.5 G4:2 | G4:.5 C5:.5 E5:1 D5:.5 C5:.5 B4:1 | A4:1 F#4:1 D#4:1 B3:1')
    for at in range(0,44,4): q=L2 if at in(12,16,36) else L; h.play(q,'epdark',at,gate=1.2,vel=.9).play(q,'glock',at,tr=12,gate=.8,vel=.35)
    h.eq(('hp',260),('pk',2400,3,.9)).fx(tape,.3,.8,5.5,.05,3).cutauto([(0,900),(3.9,3000),(4,9000),(12,6000),(19.9,6000),(20,10000),(28,1200),(31.5,6000),(32,12000),(40,12000),(40.1,1800),(44,900)],.15,0); gap(g,h,(31.75,32)).out(-18.5,rev=-8)
    w=g.part('strings'); vv=voice(['Em','Bm','Cmaj7','B7'],'E3','C5',4); [w.play(rhythm('x..x..x.x.......' if i%2==0 else 'x..x..x.........',vv[i],vel=.75),'strings',at+i,a=.02,d=.2,s=.5,r=.12,gate=.8) for at in(4,8,20,24,32,36) for i in range(4)]; [w.play([[0,3.9,vv[i],.7]],'strings',at+i,a=.4,cut=1600) for at in(12,16,28,40) for i in range(4)]; w.eq(('hp',350)).duck(.3,.12).out(-23,rev=-9)
    u=g.part('ghost'); U=mel('r:4 | B5:2 >A5:2 | G5:4 | F#5:3 >D#5:1'); V=mel('E6:4 | >D6:4 | >C6:4 | >B5:4'); [u.play(U,'whistle',at,glide=.3) for at in(4,8,32)]; [u.play(V,'whistle',at,glide=.4) for at in(20,24,28,36)]; u.eq(('hp',500)).out(-25,rev=-4)
    o=g.part('choir'); v5=voice(['Em','Bm','Cmaj7','B7'],'G4','C6',3); [o.play(rhythm('X.....x.........',v5[i],vel=.8) if at!=28 else [[0,3.9,v5[i],.7]],'ooh',at+i,gate=1) for at in(12,16,28,32,36) for i in range(4)]; o.out(-23.5,rev=-6)
    f=g.part('air',False); f.b=riser(g,3,4)+riser(g,18.5,19.5,5)+riser(g,29.5,31.5,6); f.out(-28,rev=-12); tail(g,(.6667,.6667),.4,2.6,.35,72)
    return g.master([('ls',75,1.5),('hs',8000,1.5)],4,1.25,ride=[(0,-3),(3.9,-1.5),(4,0),(12,-.5),(19.9,-.5),(20,.2),(28,-2.5),(31.9,-1),(32,.4),(40,-1.5),(44,-3)])
def onefork():   # boom bap: a stoop, a saxophone, and a man who only owns the one record
    g=Song('TWO ROOMMATES, ONE FORK',90,28,'D minor',swing=.585,sections=[(0,'intro'),(2,'A'),(10,'hook'),(14,'B'),(22,'hook'),(26,'out')]); KD=dict(d=.3,f=54,top=150,drv=2.4); hole=[(9.75,10),(21.75,22)]
    kp='X......x..X..... X..x...x..X....x'; kq='X.......x.X..... X..x......X..x..'; k=g.part('kick',False); k.hits(kp,'kick',2,12,**KD).hits(kq,'kick',14,8,**KD).hits(kp,'kick',22,4,**KD).hits('X...............................','kick',26,2,**KD); gap(g,k,*hole).fx(sat,2.).eq(('lp',5000)).out(-18)
    d=g.part('kit',False); d.hits('....X..-.-..X..-','snare',2,24,.95,f=190,d=.17,wire=.9).hits('....x.......x...','clap',2,24,.3).hits('o.x.o.x.o.x.o.xo','hat',2,24,.26,.2).hits('..............x. ................','ohat',2,24,.16,.2,choke=2).hits('....X.......X...','snap',0,2,.5).hits('....X.......X...','snap',26,2,.5).hits('..o...o...o..o..','shaker',14,8,.3,-.35)
    for at in(10,22): d.hits('..x.x.xX........ '+'.'*48+'..x.x.xX........ '+'.'*16*3 if 0 else '..x.x.xX........ ........x.xx.xX. ..x.x.xX........ x..x..x.xXxXX...','scratch',at,4,.5,-.3)
    d.hits('..............xX','scratch',9,1,.5,.3).hits('..............xX','scratch',21,1,.5,.3); gap(g,d,*hole).fx(comp,6,4,.006,.08).fx(sat,1.7).eq(('lp',9500)).out(-16.5,room=-14)
    C4=['Dm9','G13','Cmaj9','A7#5']; vv=voice(C4,'C4','D5',4,rootless=True); r=g.part('rhodes'); [r.play(rhythm('x..o......x.o...' if i%2==0 else 'x.....o...x.....',vv[i],vel=.8),'ep',at+i,strum=.012,gate=1.4) for at in range(0,28,4) for i in range(4)]; r.fx(tape,.5,1.5,6.4,.08,5).eq(('hp',180),('lp',3800)).duck(.35,.14).out(-19.5,rev=-15)
    b=g.part('bass'); bl=mel('D2:1! r:.25 D2:.25 A2:.5 C3:.5 D3:.5 A2:1 | G2:1! r:.25 G2:.25 F2:.5 E2:.5 D2:.5 B1:1 | C2:1! r:.25 C2:.25 E2:.5 G2:.5 B2:.5 A2:1 | A1:1! r:.25 A1:.25 C#2:.5 F2:.5 E2:.5 C#2:1'); [b.play(bl,'finger',at,lay=.008,gate=.9) for at in range(0,28,4)]; gap(g,b,*hole).fx(sat,1.8).fx(harm,.5,4).eq(('pk',110,2,.9),('lp',1800)).out(-17)
    x=g.part('sax'); li=mel('r:2.5 A4:.5 C5:.5 D5:.5 | >F5:1.5 E5:.25 D5:.25 B4:2 | r:1 E5:.5 G5:.5 >A5:1 G5:.5 E5:.5 | >F5:.75 C#5:1.25 r:2'); [x.play(li,'sax',at,glide=.06) for at in(10,22)]
    x.play(mel('r:2.5 A4:.5 C5:.5 D5:.5 | >F5:2 r:2'),'sax',0,glide=.06).play(mel('r:2.5 A4:.5 C5:.5 D5:.5 | >A4:2 r:2'),'sax',26,glide=.06).fx(tape,.4,1,6,.05,7).eq(('hp',250),('lp',5200)).out(-19.5,rev=-9,dly=-12)
    v=g.part('vibes'); V1=mel('A5:.5 C6:.25 A5:.25 r:.5 F5:.5 r:.5 E5:.5 F5:1 | B5:.5 D6:.25 B5:.25 r:.5 A5:.5 G5:1 r:1 | G5:.5 B5:.25 G5:.25 r:.5 E5:.5 r:.5 D5:.5 E5:1 | C#5:.5 F5:.5 G5:.5 A5:.5 r:2'); V2=mel('r:1 F5:.25 A5:.25 C6:.5 A5:1 r:1 | r:1 F5:.25 A5:.25 B5:.5 G5:1 r:1 | r:1 E5:.25 G5:.25 B5:.5 D6:1 r:1 | C#6:.5 A5:.5 G5:.5 F5:.5 E5:1 r:1')
    v.play(V1,'bell',2,gate=1).play(V2,'bell',6,gate=1).play(V2,'bell',14,gate=1).play(V1,'bell',18,gate=1).fx(chorus,.9,1.2,5.5,.4).eq(('hp',300),('lp',6500)).out(-22.5,rev=-11,dly=-14)
    q=g.part('horns'); v5=voice(C4,'A3','C5',3,rootless=True); [q.play(rhythm('......x..x......' if i%2==0 else '..........x.X...',v5[i],vel=.85),'brass',at+i,cut=2100,fenv=1,a=.012,r=.06,gate=.8) for at in(10,14,18,22) for i in range(4)]; q.fx(sat,2.).eq(('hp',260),('lp',5000)).out(-23,rev=-12,room=-10)
    z=g.part('dust',False); z.b=vinyl(g,4); z.out(-36); tail(g,(.75,.5),.35,1.5,.45,73)
    return g.master([('ls',90,1.5),('hs',9000,-.5)],4,1.2,ride=[(0,-2.5),(1.9,-1.5),(2,-.3),(10,.3),(14,-.3),(22,.3),(26,0),(26.1,-2),(28,-2.5)])
def deposit():   # a soul record nobody can afford, played too fast, over drums the size of a garage
    g=Song('FIRST, LAST AND DEPOSIT',84,26,'F minor',swing=.57,sections=[(0,'intro'),(2,'A'),(10,'B'),(14,'A2'),(22,'out')]); KD=dict(d=.34,f=50,top=170,drv=2.6); hole=[(9.5,10),(13.75,14),(21.75,22)]
    kp='X..x......X..... X.x....x..X....x'; k=g.part('kick',False); k.hits(kp,'kick',2,8,**KD).hits('X.........X.....','kick',10,4,**KD).hits(kp,'kick',14,8,**KD).hits('X'+'.'*63,'kick',22,4,**KD); gap(g,k,*hole).fx(sat,2.).out(-18)
    s=g.part('bass'); bl=mel('Db2:1.5! Db2:1 >Ab1:.5 C2:1 | C2:1.5! C2:1 >E2:.5 G1:1 | F1:1.5! F1:1 >C2:.5 >Eb2:1 | Ab1:1.5! >Ab2:.5 >Ab1:1 C2:1'); [s.play(bl,'boom',at,glide=.1,gate=.97,hum=.001,penv=7) for at in(2,6,10,14,18)]; s.play(mel('Db2:4! | C2:4! | F1:4! | >Ab1:4'),'boom',22,glide=.3,gate=1); gap(g,s.fx(sat,2.4,.12).fx(harm,.8,6,160,1600),*hole).duck(.5,.12).out(-15.8)
    d=g.part('kit',False); hp='x.o.x.o.x.oox.or'; d.hits('....X.......X..-','snare',2,20,1.,f=185,d=.22,wire=.95).hits('....X.......X...','clap',2,20,.7,d=.25).hits(hp,'hat',2,8,.28,.2).hits('x...x...x...x...','hat',10,4,.24,.2).hits(hp,'hat',14,8,.28,.2).hits('..o...o...o...o.','tamb',14,8,.3,-.35).hits('..............x.','ohat',2,20,.16,-.2,choke=2).hits('X'+'.'*127,'crash',2,8,.24,.3).hits('X'+'.'*127,'crash',14,8,.26,-.3).hits('....X.......X...','snap',0,2,.5).hits('....X.......X...','snap',22,4,.4); gap(g,d,*hole).fx(comp,6,4,.007,.09).fx(sat,1.5).out(-16.8,room=-12)
    C4=['Dbmaj9','C7#5','Fm9','Ab']; v5=voice(C4,'Ab4','C6',3); o=g.part('choir')   # that's the record: cut up, a tone and a half too high, and it wobbles
    ch=['x..x..x.....x.x.','x.....x..x......','x..x..x.....x.x.','x..x....x.xxx...']; top=[['C6','Ab5','C6','Eb6','Db6'],['C6','Ab5','E5'],['Ab5','C6','Eb6','C6','Ab5'],['Eb6','C6','Ab5','C6','Db6','Eb6']]
    for at in(0,2,6,14,18,22):
        for i in range(4 if at else 2):
            ix=[j for j,c_ in enumerate(ch[i]) if c_=='x']; o.play([[j/4,min(((ix+[16])[q+1]-j)/4,1.4)*.92,sorted(set(v5[i][:2]+[nn(top[i][q])])),.85] for q,j in enumerate(ix)],'ooh',at+i,a=.02,r=.05,gate=.95,vibr=6.6,vibd=26,vibdel=.05)
    o.fx(tape,.6,2.2,5.,.1,11).fx(sat,1.8).eq(('hp',330),('pk',1500,4,.8),('lp',6500)).cutauto([(0,900),(1.9,3500),(2,9000),(22,9000),(22.1,2500),(26,900)],.15,0); gap(g,o,(9.75,10),(21.75,22)).out(-17.8,rev=-12,dly=-15)
    p=g.part('piano'); vv=voice(C4,'Ab3','C5',4); [p.play(rhythm('x...o...x...o...',vv[i],vel=.75),'ep',at+i,gate=1.2,strum=.008) for at in(2,6,10,14,18,22) for i in range(4)]; p.fx(tape,.4,1.2,6,.06,12).eq(('hp',220),('pk',1800,2,.9)).duck(.25,.14).out(-21,rev=-14)
    w=g.part('strings'); W=mel('r:1 F5:1 Eb5:.5 C5:.5 Ab4:1 | >Ab4:2 Bb4:1 C5:1 | r:1 C5:1 Eb5:.5 F5:.5 G5:1 | >Ab5:2 >Eb5:2'); w.play(W,'strings',10,a=.08,glide=.06).play(W,'strings',10,a=.08,tr=-12,glide=.06).play(W,'strings',18,a=.08,glide=.06,vel=.8).play(W,'strings',14,a=.08,glide=.06,vel=.8); w.eq(('hp',260)).out(-20.5,rev=-9)
    q=g.part('horns'); [q.play(rhythm('............x.X.' if i%2==0 else '......x.X.......',[nn(n) for n in t],vel=.9),'brass',at+i,cut=2300,fenv=1,a=.01,r=.06,gate=.8) for at in(14,18) for i,t in enumerate((('Db4','F4','Ab4'),('C4','E4','Bb4'),('C4','Eb4','Ab4'),('C4','Eb4','Ab4')))]; q.fx(sat,2.).eq(('hp',240),('lp',6000)).out(-22,rev=-11)
    z=g.part('dust',False); z.b=vinyl(g,6,7); z.out(-37); tail(g,(.75,.75),.35,1.9,.42,74)
    return g.master([('ls',80,1.5),('hs',9000,.5)],4,1.2,ride=[(0,-3),(1.9,-1.5),(2,0),(10,-.8),(13.9,-.5),(14,.4),(22,-1.5),(26,-3)])
# ---------------------------------------------------------------- SLOW LANE FM
def talkbox(g,ev,car,size=1.,seed=1,**k): mod=say(ev,g.N/SR,size=size,breath=.05,oq=.6,tilt=7000,seed=seed)[:g.N]; return vocode(g,mod,car,**k)
def singer(g,name,ev,preset='lead',tr=(0,),det=14,size=1.,seed=1,lu=-18,rev=-10,dly=-14,own=.22,**kw):
    """somebody singing through a tube: the notes on a synth, the words on top, and a bit of the throat itself so you can make them out"""
    c=g.part('~car'+name,True); nt=[]
    for t0,t1,s,m_,l in ev: nt.append((t0,t1,m_,l))
    b=np.zeros((2,g.N),F4); bt=60/g.bpm
    for i,(t0,t1,m_,l) in enumerate(nt):
        for j,q in enumerate(tr): prv=nt[i-1][2] if i and t0-nt[i-1][1]<.09 else None; k={**SUBD,**dict(saw=1,pulse=.35,pw=.3,uni=3,det=det,width=.7,cut=9000,fenv=0,fs=1,a=.012,d=1,s=1,r=.07,gain=.16,vibr=5.3,vibd=16,vibdel=.28,hp=90),**kw}; k['seed']=i*7+j+seed; k['from_']=hz(prv+q) if prv and prv!=m_ else 0; k['glide']=.05; lib.sub_note(b[0],b[1],g.N,mk(Sub,start=t0-.03,dur=t1-t0+.05,freq=hz(m_+q),vel=.8,**k))
    mod=say(ev,g.N/SR,size=size,breath=.06,tilt=7000,seed=seed,glide=.03,vib=(5.3,.28,.25))[:g.N]; y=vocode(g,mod,b); d=flt(np.array([mod,mod],F4),[('hp24',180),('pk',2700,4,.8),('hs',6500,5)]); y=y/(y.std()+1e-9)+own*d/(d.std()+1e-9); p=g.part(name); p.b=y.astype(F4); p.notes=[(t0/bt,(t1-t0)/bt,m_,l) for t0,t1,m_,l in nt]; p.fx(comp,9,4,.005,.1).fx(sat,1.5); dbl(p,19,.5,.45)
    if name=='vox': p.eq(('pk',1600,2.5,.9)); tuck(g,p); lu+=1.2
    p.out(lu,rev=rev,dly=dly); return p
def doubleparked():
    g=Song("YOU'RE DOUBLE PARKED",66,20,'C minor',swing=.56,sections=[(0,'intro'),(2,'verse'),(10,'hook'),(18,'out')]); KD=dict(d=.42,f=46,top=120,drv=1.8,click=.5)
    k=g.part('kick',False); k.hits('X.....x...x..... X..x..x...x.....','kick',2,16,**KD).hits('X...............','kick',18,2,**KD).out(-20)
    s=g.part('bass'); bl=mel('Ab1:1.5! Ab1:.5 >Ab2:.5 Eb2:1.5 | G1:1.5! G1:.5 >Bb1:1 D2:1 | F1:1.5! F1:.5 >C2:.5 Ab1:1.5 | Bb1:1.5! Bb1:.5 >F2:1 D2:1')
    for at in range(2,18,4): s.play(bl,'boom',at,glide=.1,gate=.95,penv=6,hum=.002)
    s.play(mel('Ab1:4! | G1:4!'),'boom',18,gate=.95,penv=6).play(mel('Ab1:4! | G1:4!'),'boom',0,gate=.95,penv=6).fx(sat,2.,.1).fx(harm,.6,5,160,1400).duck(.4,.12).out(-17.5)
    d=g.part('kit',False); d.hits('....X.......X...','snap',2,16,.9).hits('....x.......x...','clap',10,8,.5,d=.2).hits('....o.......o...','rim',2,16,.3).hits('x.oox.orx.oox.xo','hat',2,16,.2,.25).hits('......x.........','ohat',10,8,.14,-.3,choke=3).hits('..o...o...o...o.','shaker',2,16,.3,-.35).hits('X'+'.'*127,'crash',2,16,.18,.3).out(-22,rev=-16,room=-10)
    C4=['Abmaj9','Gm7','Fm9','Bb13']; vv=voice(C4,'Eb4','Eb5',4,rootless=True); r=g.part('rhodes')
    for at in range(0,20,4): [r.play([[0,3.6,vv[i],.8],[2.5,.5,vv[i],.35]] if i%2==0 else [[0,1.9,vv[i],.75],[2,1.9,vv[i],.6]],'ep',at+i,strum=.03,gate=1) for i in range(4)]
    r.fx(chorus,.5,2.4,9,.5).eq(('hp',170)).duck(.2,.2).out(-20.5,rev=-11)
    t=g.part('guitar'); li=mel('r:2.5 G4:.25 Bb4:.25 C5:.5 Eb5:.5 | >D5:1 Bb4:.5 G4:.5 r:2 | r:2 Ab4:.25 C5:.25 Eb5:.5 G5:1 | >F5:.5 D5:.5 Bb4:1 r:2')
    for at in(0,6,14,18): t.play(li if at<18 else li[:9],'clean',at,vibd=9,glide=.05,gate=1.3)
    t.eq(('hp',250)).fx(chorus,.8,1.8,8,.4).out(-24,rev=-8,dly=-9)
    w=g.part('strings'); v5=voice(C4,'G4','G5',3,rootless=True)
    for at in(10,14): [w.play([[0,3.9,v5[i],.7]],'strings',at+i,a=.5) for i in range(4)]
    w.out(-25,rev=-8); R=nn('C3')
    L1=("baby:.75^0 -:.5 you're:.5^3 double:.5^5 parked:1.25^3! | -:.5 right:.5^3 across:.5^2 my:.5^0 heart:1.5^2! | -:.5 put:.5^0 your:.5^3 hazards:.5^5! on:1^3 | -:.5 and:.25^2 we:.25^3 can:.5^5 talk:.5^7! till:.5^5 dawn:1.25^3!")
    L2=("i:.5^7 don't:.5! mind:1^5 -:.5 i:.5^7 don't:.5 mind:.5^5 | the:.5^3 tow:2^2! -:1 | take:.5^3 it:.5^5 slow:1^7! -:.5 take:.25^5 it:.25^3 slow:1^5! | -:.5 take:.25^3 it:.25^2 slow:2^0! | i:.5^7 don't:.5! mind:1^5 -:.5 i:.5^7 don't:.5 mind:.5^10 | the:.5^7 tow:2^5! -:1 | baby:.5^3 you're:.5 double:.5^5 parked:1.5^7! | -:.5 right:.5^3 across:.5^2 my:.5^3 heart:1.5^0!")
    words("can=K AE N"); ev=verse(g,L1,2,R)+verse(g,L1,6,R)+verse(g,L2,10,R); singer(g,'vox',ev,size=1.,seed=3,lu=-17.5)
    hv=verse(g,L2,10,R); cm={0,2,3,5,7,8,10}
    def third(m_):   # the next but one up the scale
        q=m_; c=0
        while c<2: q+=1; c+=(q%12) in cm
        return q
    singer(g,'harmony',[(a,b,s_,third(m_),l*.8) for a,b,s_,m_,l in hv],size=1.06,seed=9,lu=-24,rev=-8); o=g.part('oohs'); 
    for at in range(2,18,4): [o.play([[0,3.9,v5[i],.7]],'ooh',at+i) for i in range(4)]
    o.out(-26.5,rev=-7); z=g.part('rain',False); z.b=flt(np.random.default_rng(3).standard_normal((2,g.N)).astype(F4),[('hp',1400),('lp',7000)]); z.out(-41)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(.75),.4,3200,350); g.mix+=conv(g.send('rev'),reverb_ir(2.8,.4,.03,6500,250,75)); g.mix+=conv(g.send('room'),reverb_ir(.5,.5,.004,8000,300,76))
    return g.master([('ls',80,1.5),('hs',9000,1)],3.5,1.,ride=[(0,-2.5),(1.9,-1.5),(2,-.4),(10,.3),(18,0),(18.1,-1.5),(20,-2.5)])
def textme():
    g=Song("TEXT ME WHEN YOU'RE TOWED",100,30,'F# minor',swing=.54,sections=[(0,'intro'),(2,'hook'),(10,'verse'),(18,'hook'),(26,'out')]); KD=dict(d=.24,f=56,top=190,drv=2.4)
    kp='X..x....x.x..... X..x..x...x...x.'; k=g.part('kick',False); k.hits(kp,'kick',2,16,**KD).hits('X..x....x.x..... X..xx......xx.x.','kick',18,8,**KD).hits(kp,'kick',26,4,**KD).fx(sat,1.5).out(-19.5)
    d=g.part('kit',False); d.hits('....X.......X...','clap',2,28,.9).hits('....X.......X..x','snare',2,28,.5,f=240,d=.1).hits('x.xox.xrx.xox.xo','hat',2,28,.22,.2).hits('..o..o....o..o..','conga',10,8,.35,-.35,f=330,mode='slap').hits('..o..o....o..o..','conga',18,8,.35,-.35,f=330,mode='slap').hits('....X.......X...','snap',0,2,.6).hits('..............x.','ohat',2,28,.15,-.2,choke=2).fx(comp,5,3,.008,.08).out(-19,room=-13)
    C4=['F#m9','Dmaj9','Bm7','C#7#5']; vv=voice(C4,'E4','F#5',4,rootless=True); a=g.part('harp')
    for at in range(0,28,4):
        for i in range(4):
            n=vv[i]; o=[0,2,1,3,2,1,3,2]; a.play([[j*.5,.45,n[o[j]]+(12 if j in(3,6) else 0),.8 if j%4==0 else .6] for j in range(8)],'nylon',at+i,bright=.85,pick=.08,hard=.7,gate=1)
    a.play([[j*.5,.45,vv[i//8 % 4][[0,2,1,3,2,1,3,2][j%8]],.7] for i,j in((q,q) for q in range(16))],'nylon',28,bright=.85,pick=.08,hard=.7); a.eq(('hp',260),('hs',5000,3)).fx(chorus,.8,1.,6,.25).out(-21,rev=-13,dly=-16)
    b=g.part('bass'); bl=mel('F#1:.75! r:.25 F#2:.25 r:.25 F#1:.5 r:.5 A1:.5 >B1:.5 C#2:.5 | D2:.75! r:.25 D2:.25 r:.25 D2:.5 r:.5 A1:.5 >C#2:.5 D2:.5 | B1:.75! r:.25 B1:.25 r:.25 B1:.5 r:.5 F#2:.5 >E2:.5 D2:.5 | C#2:.75! r:.25 C#2:.25 r:.25 C#2:.5 r:.5 F2:.5 >G#2:.5 C#2:.5')
    for at in range(2,30,4): b.play(bl,'synbass',at,glide=.06,gate=.9)
    b.fx(sat,2.2).fx(harm,.6,5).duck(.4,.1).out(-17.8); e=g.part('stabs')
    for at in range(2,30,4): [e.play(rhythm('......x...x.....' if i%2 else '......x.........',vv[i],vel=.8),'stab',at+i,gate=.7) for i in range(4)]
    e.eq(('hp',300)).out(-26,rev=-13); R=nn('F#3')
    H=("text:.5^0! me:.5 when:.25^3 you're:.25 towed:1^5! -:.25 so:.25^3 i:.25 know:.5^2 | you're:.5^0 on:.25^2 the:.25^3 road:1.5^0! -:1 | text:.5^0! me:.5 from:.25^3 the:.25 lot:1^5! -:.25 tell:.5^7 me:.25^5 | what:.5^3 you:.25^2 got:1.5^0! -:1")
    V=("i:.25^-0 parked:.5 a:.25 block:.5! away:.25 from:.25 | your:.5^0 door:1! -:.5").replace('^-0','^0')
    V=("i:.25^0 left:.25 you:.5^3! at:.25 the:.25^2 light:1^0! -:.5 | you:.25^0 said:.25 you'd:.25^3 be:.25 all:.5^2 right:1^0! -:.5 | they:.25^5 took:.25 your:.25 car:.75^7! at:.25^5 ten:.5^3 | and:.25^3 then:.25 they:.25 took:.25^5 it:.25 again:.5^3! -:1 | "
       "your:.25^0 mama:.25^3! called:.25 my:.25^2 phone:1^0! -:.5 | she:.25^0 said:.25 girl:.5^3! you're:.25 not:.25^2 home:1^0! -:.5 | i:.25^5 said:.25 he's:.25 on:.25^7 a:.25 truck:.75^8! | and:.25^7 mama:.25^5 wish:.25^3 him:.25^2 luck:1^0! -:1")
    words("left=L EH F T;you'd=Y UW D;ten=T EH N;took=T UH K;again=AX.G EH N;called=K AO L D;phone=F OW N;wish=W IH SH;him=HH IH M;luck=L AH K;block=B L AA K;lot=L AA T;she=SH IY")
    hk=verse(g,H,2,R)+verse(g,H,6,R)+verse(g,H,18,R)+verse(g,H,22,R); vs=verse(g,V,10,R); fm={6,8,9,11,1,2,4}
    def up_(m_,k_):
        q=m_; c=0
        while c<k_: q+=1; c+=(q%12) in fm
        return q
    singer(g,'vox',hk+vs+verse(g,'|'.join(H.split('|')[:2]),26,R),size=1.02,seed=3,lu=-17.6); singer(g,'high',[(a_,b_,s_,up_(m_,2),l*.8) for a_,b_,s_,m_,l in hk],size=1.1,seed=5,lu=-22,rev=-9); singer(g,'low',[(a_,b_,s_,m_-12,l*.8) for a_,b_,s_,m_,l in hk],size=.9,seed=6,lu=-23,rev=-12)
    ad=[]; 
    for at in(3,7,19,23): ad+=verse(g,'text@3:.5^12 me:.5^10',at,R,loud=.9)
    for at in(11,15): ad+=verse(g,'uh@3:.5^7 oh:.5^5',at,R,loud=.9)
    singer(g,'adlib',ad,size=1.12,seed=8,lu=-25,rev=-6,dly=-8); u=g.part('bell'); 
    for at in(2,6,18,22,26): u.play(mel('r:3.5 C#6:.25 E6:.25 | r:4 | r:3.5 B5:.25 C#6:.25 | r:4'),'glock',at)   # you've got a message
    u.out(-26,rev=-9,dly=-10); g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(.5),.38,4000,400); g.mix+=conv(g.send('rev'),reverb_ir(1.7,.45,.02,8000,300,77)); g.mix+=conv(g.send('room'),reverb_ir(.35,.6,.003,10000,300,78,'plate'))
    return g.master([('ls',85,1.5),('hs',8500,1.5)],4,1.2,ride=[(0,-2.5),(1.9,-1.2),(2,0),(10,-.4),(18,.3),(26,0),(30,-.5)])
def candles():
    g=Song("CANDLES, THE POWER'S OUT",82,24,'F minor',swing=.6,sections=[(0,'intro'),(2,'verse'),(10,'hook'),(18,'verse'),(22,'out')]); KD=dict(d=.3,f=52,top=130,drv=1.8,click=.6)
    k=g.part('kick',False); k.hits('X.....x..x...... X..x......x.....','kick',2,20,**KD).eq(('lp',4500)).out(-20)
    d=g.part('kit',False); d.hits('....X..-....X.-.','rim',2,8,.9).hits('....X..-.-..X..-','snare',10,8,.7,f=180,d=.16,wire=.8).hits('....X..-....X.-.','rim',18,4,.9).hits('o.x.o.xoo.x.o.x.','hat',2,20,.2,.25).hits('..o...o...o...o.','shaker',10,8,.35,-.3).hits('..............x.','ohat',10,8,.14,.25,choke=2).hits('X'+'.'*127,'ride',10,8,.15,.3).fx(comp,4,3,.01,.1).out(-21,room=-11)
    C4=['Dbmaj9','C7#9','Fm9','Ebm9']; vv=voice(C4,'Eb4','Ab5',4,rootless=True); a=g.part('guitar')
    for at in range(0,24,4): [a.play(rhythm('x..x..o...x..o..' if i%2==0 else 'x.....x..o..x...',vv[i],vel=.75),'clean',at+i,strum=.014,gate=1.1,t60=2.4) for i in range(4)]
    a.eq(('hp',200),('pk',900,-2,.9)).fx(chorus,.7,1.6,8,.35).out(-20.5,rev=-13); r=g.part('organ')
    for at in range(2,24,4): [r.play([[0,3.9,vv[i],.6]],'combo',at+i,cut=1500,vibd=7) for i in range(4)]
    r.out(-29,rev=-10); b=g.part('bass'); bl=mel('Db2:1! r:.25 Db2:.25 Ab2:.5 F2:.5 Ab1:.5 B1:1 | C2:1! r:.25 C2:.25 G2:.5 Eb2:.5 C2:.5 E2:1 | F2:1! r:.25 F2:.25 C3:.5 Ab2:.5 F2:.5 E2:1 | Eb2:1! r:.25 Eb2:.25 Bb2:.5 Gb2:.5 Ab1:.5 C2:1')
    for at in range(0,24,4): b.play(bl,'finger',at,lay=.01,gate=.92)
    b.fx(sat,1.6).fx(harm,.4,4).out(-18); R=nn('F3')
    V=("i:.25^0 lit:.25 a:.25^3 candle:.5^5! -:.5 not:.5^3 for:.25^2 love:1^0! | -:.5 the:.25^0 power's:.25^3! out:.75^5 -:.25 the:.25^3 bill's:.5^5! above:.5^7 | my:.25^7 pay:.5! grade:1^5 -:.25 my:.25^3 pay:.5^2 grade:1^0! | -:4 | "
       "i:.25^0 lost:.25 the:.25^3 heater:.5^5! -:.25 lost:.5^3 the:.25^2 light:1^0! | -:.5 but:.25^0 i:.25^3 found:.5^5! you:.75 -:.25 so:.25^3 i'm:.25 all:.5^5 right:.75^7! | -:.5 it's:.25^5 old:.5 and:.25^3 it's:.25 cold:1^2! | -:1 but:.25^0 it's:.25^3 home:1.5^0!")
    H=("so:.5^7 stay:1! -:.5 closer:.5^5! -:.5 | keep:.5^3 me:.25 warm:1^5! -:.5 till:.25^3 the:.25^2 dawn:1^0 | burn:.5^7 it:.25 low:1.25^8! -:.5 burn:.5^7 it:.25^5 low:1^3! | -:.5 we've:.25^2 got:.25 no:.5^3 fuse:.75^5! to:.25^3 blow:1^0! | "
       "so:.5^7 stay:1! -:.5 closer:.5^10! -:.5 | keep:.5^8 me:.25^7 warm:1^5! -:1 | burn:.5^7 it:.25 low:1.25^8! -:.5 burn:.5^7 it:.25^5 low:1^3! | -:1 ooh:.5^5 ooh:.5^3 ooh:1.5^0")
    words("lost=L AO S T;found=F AW N D;we've=W IY V;blow=B L OW;i'm=AY M"); hv=verse(g,H,10,R); sc={5,7,8,10,0,1,3}
    def th(m_):
        q=m_; c=0
        while c<2: q-=1; c+=(q%12) in sc
        return q
    singer(g,'vox',verse(g,V,2,R)+hv+verse(g,'|'.join(V.split('|')[:4]),18,R),size=1.15,seed=4,lu=-17.6,own=.28); singer(g,'harmony',[(a_,b_,s_,th(m_),l*.8) for a_,b_,s_,m_,l in hv],size=1.12,seed=6,lu=-23.5,rev=-8)
    v5=voice(C4,'Ab4','Ab5',3,rootless=True); o=g.part('oohs'); 
    for at in(10,14): [o.play([[0,3.9,v5[i],.7]],'ooh',at+i) for i in range(4)]
    o.out(-25.5,rev=-7); t=g.part('keys'); t.play(mel('r:2 C5:.5 Eb5:.5 F5:.5 Ab5:.5 | >G5:1 Eb5:.5 C5:.5 r:2'),'ep',0,strum=0).play(mel('r:2 C5:.5 Eb5:.5 F5:.5 Ab5:.5 | >G5:1 Eb5:.5 C5:.5 r:2 | r:2 Ab4:.5 C5:.5 Eb5:.5 G5:.5 | >F5:1.5 Db5:.5 Bb4:1 r:1'),'ep',14).play(mel('r:2 C5:.5 Eb5:.5 F5:.5 Ab5:.5 | >G5:1 Eb5:.5 C5:.5 r:2'),'ep',22).out(-23,rev=-10,dly=-12)
    z=g.part('dust',False); z.b=vinyl(g,9,6); z.out(-40)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(.75),.35,3000,350); g.mix+=conv(g.send('rev'),reverb_ir(2.,.45,.02,7000,250,79)); g.mix+=conv(g.send('room'),reverb_ir(.45,.5,.004,8000,300,80))
    return g.master([('ls',90,1.5),('hs',9000,.5)],3.5,1.05,ride=[(0,-2.5),(1.9,-1.2),(2,-.4),(10,.4),(18,-.3),(22,-.8),(24,-2)])
# ---------------------------------------------------------------- what they play between tunes
def rentcontrol():   # RENT CONTROL 80.8: three bangs on the ceiling with a broom. Then it gets louder
    g=Song('ident6',70,1,'F minor'); d=g.part('broom',False); d.hits('x.x.x...........','kick',0,1,1,-.2,d=.12,f=120,top=200,click=1.5,drv=1.5).hits('x.x.x...........','rim',0,1,.5,-.2).out(-19,room=-7)
    b=g.part('boom'); b.play([[1.75,2.,nn('F1'),1.,nn('F2')]],'boom',glide=.4,gate=1).fx(sat,3.).fx(harm,1.,6,220,1800).out(-14.5); e=g.part('kit',False); e.hits('.......X...X....','clap',0,1,1,d=.2).hits('.......xrxrrx.x.','hat',0,1,.5,.2).out(-19,room=-12); h=g.part('bell'); h.play([[1.75+.25*i,.3,nn(n),.8] for i,n in enumerate(('F5','C6','Ab5','C6','G5','F5'))],'bell').out(-20,rev=-8)
    g.mix+=conv(g.send('room'),reverb_ir(.4,.6,.003,10000,300,93,'plate')); rooms7(g,1.3); return g.master([('ls',75,1.5)],4,1.2,-17)
def slowlane():   # SLOW LANE FM: an indicator that's been on since Tuesday, a chord, and the name
    words("lane=L EY N"); g=Song('ident7',60,1,'C minor'); t=g.part('tick',False); t.hits('x...o...x...o...','rim',0,1,1,.3,f=1).out(-27,rev=-18); r=g.part('rhodes'); r.play([[0,1.9,[nn(n) for n in('Ab2','G4','Bb4','C5','Eb5')],.8],[2,1.9,[nn(n) for n in('Bb2','Ab4','C5','D5','G5')],.8]],'ep',strum=.05,gate=1).fx(chorus,.5,2.4,9,.5).out(-20,rev=-8)
    singer(g,'vox',verse(g,"-:.5 slow:.75^7! lane:.75^5! ooh:.5^3 ooh:1.2^7!",0,nn('C3')),seed=3,lu=-17,rev=-7,dly=-9); singer(g,'high',verse(g,"-:.5 slow:.75^10! lane:.75^8! ooh:.5^7 ooh:1.2^10!",0,nn('C3')),seed=6,size=1.08,lu=-22,rev=-6); c=g.part('chime'); c.play([[3.0+.06*i,.5,nn(n),.5] for i,n in enumerate(('G5','Bb5','C6','Eb6','G6'))],'glock').out(-26,rev=-6); g.mix+=echo(g.send('dly'),.33,.5,.35,3500,400); rooms7(g,2.2); return g.master([('ls',90,1)],3.5,1.,-17)
def rooms7(g,t): g.mix+=conv(g.send('rev'),reverb_ir(t,.45,.02,6500,250,94))

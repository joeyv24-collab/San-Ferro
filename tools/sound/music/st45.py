from radio import *
from st23 import riser
def hydraulic():
    g=Song('HYDRAULIC FEELINGS',88,28,'F dorian',swing=.565,sections=[(0,'intro'),(4,'A'),(12,'B'),(16,'break'),(20,'A2')])
    A=['Fm9','Bb9','Fm9','Bb13']; B=['Dbmaj9','Eb9sus4','Fm9','C7#9']; vA=voice(A,'Eb3','D5',4,rootless=True); vB=voice(B,'Eb3','D5',4,start=vA[-1],rootless=True)
    k=g.part('kick',False); KD=dict(d=.28,f=52,top=160,drv=2.4); kp='X......x..x..... X..x...x.xx.....'
    k.hits(kp,'kick',2,14,**KD).hits('X...............','kick',16,3,**KD).hits(kp,'kick',20,8,**KD).fx(sat,1.5).out(-20)
    d=g.part('kit',False); SD=dict(f=188,d=.17,wire=.7)
    d.hits('....X..-.-..X..-','snare',2,14,.75,**SD).hits('....X..-.-..X..-','snare',20,8,.78,**SD).hits('....X.......X...','clap',4,12,.4).hits('....X.......X...','clap',20,8,.5).hits('....X.......X...','snap',16,4,.6)
    d.hits('........-.o.xxXX','snare',19,1,.6,**SD).hits('..........f.xrxX','snare',15,1,.4,**SD)
    d.hits('x-x-x-x.x-x-x-x- x-x.x-x-x-r-x-x-','hat',2,14,.2,.22).hits('x-x-x-x.x-x-x-x- x-x.x-x-x-r-x-x-','hat',20,8,.21,.22).hits('.......x........ ..............x.','ohat',4,24,.2,.22,choke=2)
    d.hits('x...x...x...x...','cowbell',4,8,.13,-.35,f=545).hits('x...x...x...x...','cowbell',20,8,.14,-.35,f=545).hits('oxoxoxoxoxoxoxox','shaker',12,4,.15,.5).hits('X'+'.'*127,'crash',4,16,.24,-.3).hits('X'+'.'*127,'crash',20,8,.28,.3)
    d.fx(comp,6,3,.01,.09).out(-19.5,room=-13,rev=-24)
    c=g.part('conga',False)
    for a,n in((0,4),(12,4),(16,4),(20,8)): c.hits('x..-x.-.x..-x.xx','conga',a,n,.5,-.45,f=208).hits('..x...x...x..x..','conga',a,n,.45,-.3,f=208,mode='slap').hits('.......x.......- ','conga',a,n,.5,-.6,f=150)
    c.out(-26,room=-10)
    b=g.part('bass')
    b1=mel('F2:.75! r:.25 F2:.25 r:.5 Eb2:.25 F2:.5 r:.5 C2:.5 Eb2:.5 | Bb1:.75! r:.25 Bb1:.25 r:.5 Ab1:.25 Bb1:.5 r:.5 D2:.5 Eb2:.5 | F2:.75! r:.25 F2:.25 r:.5 Eb2:.25 F2:.5 r:.25 C3:.25? >Eb3:.5 C3:.5 | Bb1:.75! r:.25 Bb2:.25 r:.5 Ab2:.25 Bb2:.5 r:.5 D2:.5 >Eb2:.5')
    b2=mel('Db2:.75! r:.25 Db2:.25 r:.5 Ab2:.25 Db3:.5 r:.5 C3:.25 Ab2:.25 Db2:.5 | Eb2:.75! r:.25 Eb2:.25 r:.5 Bb2:.25 >Eb3:.5 r:.5 Db3:.25 Bb2:.25 Eb2:.5 | F2:.75! r:.25 F2:.25 r:.5 C3:.25 F2:.5 r:.5 Eb3:.25 C3:.25 F2:.5 | C2:.75! r:.25 C2:.25 r:.5 G2:.25 C3:.5 r:.5 Bb2:.25 G2:.25 E2:.5')
    for at,m in((4,b1),(8,b1),(12,b2),(20,b1),(24,b1)): b.play(m,'funkbass',at,gate=.9,glide=.07,fd=.18)
    b.play([[0,3,nn('F2'),.8],[4,3,nn('Bb1'),.8],[8,3,nn('F2'),.8],[12,1.5,nn('Bb1'),.8],[14,1.8,nn('Bb2'),.8,nn('F2')]],'funkbass',16,fd=.5,glide=.3).play([[0,3,nn('F2'),.6],[8,3,nn('F2'),.7],[12,3,nn('Bb1'),.7]],'funkbass',0,fd=.5)
    b.fx(comp,7,4,.01,.12).fx(sat,2.2).fx(harm,.65).eq(('hp',36),('pk',700,3,.8)).duck(.35,.13).out(-18.4)
    e=g.part('keys'); pats=['x__.-.x__...o_-.','x_.-..x_..x__.-.']
    for at,v in((0,vA),(4,vA),(8,vA),(12,vB),(16,vA),(20,vA),(24,vA)):
        for i in range(4): e.play(rhythm(pats[i%2] if at!=16 else 'x_______________',v[i],vel=.75),'ep',at+i,strum=.01,gate=1.1)
    e.fx(sat,1.6,.2).fx(phaser,.16,350,2200,.45,1.).eq(('hp',170),('pk',1700,3,.8)); a_=lfo(g.N,g.bpm/60); e.b*=np.array([1+.2*a_,1-.2*a_],F4); e.duck(.2,.15).out(-22.5,rev=-14)
    u=g.part('guitar')
    for at,v in((4,vA),(8,vA),(20,vA),(24,vA)):
        for i in range(4): u.play(rhythm('....-x..-...-x-. ',[q+12 for q in v[i][1:]],vel=.8),'funk',at+i,gate=.6,strum=.004)
    u.eq(('hp',450)); u.fx(sweep,(1000*(2400/1000)**(.5+.5*lfo(g.N,g.bpm/60/4))).astype(F4),.35,1); u.b=np.array([u.b[0]*1.3,u.b[1]*.5],F4); u.out(-26,room=-12,rev=-18)
    l=g.part('lead')
    m1=mel('r:.5 C6:.5 >Eb6:1 C6:.5 Bb5:.5 Ab5:1 | >Bb5:1 Ab5:.5 F5:.5 G5:.5 >F5:1.5 | r:.5 C6:.5 >Eb6:1 F6:.5 Eb6:.5 >C6:1 | >D6:1.5 C6:.5 Bb5:.5 Ab5:.5 >F5:.75 r:.25')
    m2=mel('r:.5 C6:.5 >Eb6:1 C6:.5 Bb5:.5 Ab5:1 | >Bb5:1 Ab5:.5 F5:.5 >D6:1.5 C6:.5 | r:.5 Ab5:.25 C6:.25 >Eb6:.5 F6:.5 >G6:1 F6:.5 Eb6:.5 | >D6:1 Bb5:.5 Ab5:.5 >F5:1.5 r:.5')
    mb=mel('F5:1 Ab5:.5 C6:.5 >Eb6:1 C6:1 | Db6:1.5 Bb5:.5 >F5:1 Ab5:1 | G5:1 Ab5:.5 C6:.5 >F5:2 | E5:1 G5:1 Bb5:1 >C6:.75 r:.25')
    for at,m in((4,m1),(8,m2),(12,mb),(20,m1),(24,m2)): l.play(m,'worm',at,glide=.13,vibd=26,hum=.01,gate=1.0)
    l.play(m1,'lead',20,vel=.35,glide=.13).play(m2,'lead',24,vel=.35,glide=.13)
    l.fx(sat,1.5).eq(('hp',300),('pk',1800,2,.8)).fx(chorus,.6,1.2,7,.25).out(-19.5,rev=-12,dly=-13)
    s=g.part('strings'); vs=voice(B,'F4','C6',2); s.play([[i*4,3.95,vs[i],.7] for i in range(4)],'strings',12); vs2=[[65,72],[65,70],[65,72],[62,70]]
    s.play([[i*4,3.95,vs2[i],.6] for i in range(4)],'strings',16,a=.4).play([[i*4,3.95,vs2[i],.6] for i in range(4)],'strings',24,a=.2)
    s.play([[i*4,3.95,vs2[i],.55] for i in range(4)],'pad',0).eq(('hp',320)).fx(phaser,.1,500,2500,.2,.5).out(-26,rev=-9)
    q=g.part('bell'); q.play(mel('C6:.5 r:.5 Ab5:.5 r:.5 Eb5:.5 r:1.5 | r:2 D6:.5 r:.5 Bb5:.5 r:.5 | C6:.5 r:.5 Ab5:.5 r:.5 G5:.5 r:1.5 | r:1 F5:.5 Ab5:.5 Bb5:.5 D6:.5 r:1'),'glock',16).play(mel('Eb6:1 r:3 | r:2 D6:1 r:1 | C6:1 r:3 | r:2 F5:.5 Ab5:.5 Bb5:.5 r:.5'),'glock',0,vel=.8).out(-26,rev=-8,dly=-9)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(1.5),.36,3600,400); g.mix+=conv(g.send('rev'),reverb_ir(1.7,.45,.02,8000,280,21)); g.mix+=conv(g.send('room'),reverb_ir(.45,.55,.004,9000,220,22,'plate'))
    return g.master([('hs',7000,2)],4,1.0,ride=[(0,-1),(4,-.3),(12,.4),(16,-1.5),(19.9,-1),(20,.7),(28,.7)])

def primo():
    g=Song('TU PRIMO ME DEBE DINERO',92,28,'A minor',swing=.52,sections=[(0,'intro'),(4,'A'),(12,'B'),(16,'break'),(20,'A2')])
    A=['Am','E7','E7','Am','Dm','Am','E7','Am']; B=['F','C','E7','Am']; BR={'Am':('A2','C3','E3'),'E7':('E2','G#2','B2'),'Dm':('D2','F2','A2'),'F':('F2','A2','C3'),'C':('C2','E2','G2')}
    k=g.part('kick',False); KD=dict(d=.2,f=58,top=140,drv=2.2,click=.9); k.hits('X...x...X...x...','kick',0,16,velh=.05,**KD).hits('X...............','kick',16,4,**KD).hits('X...x...X...x.x.','kick',20,8,velh=.05,**KD).fx(sat,1.4).out(-21.5)
    u=g.part('guiro',False)
    for a,n in((0,16),(16,4),(20,8)): u.hits('X...X...X...X...','guiro',a,n,.6,.3,d=.21,n=24,hum=.005).hits('..xo..xo..xo..xo','guiro',a,n,.42,.3,d=.07,n=8,down=0,hum=.005)
    u.out(-25.5,room=-12)
    d=g.part('kit',False)
    d.hits('..x...x...x...xx ..x..x....x..x..','conga',0,28,.36,-.35,f=221).hits('x.-..-..x.-..-..','conga',0,28,.3,-.35,f=221,mode='mute').hits('......x.......x.','conga',0,28,.4,-.5,f=147)
    d.hits('X...X...X...X...','cowbell',0,4,.2,.12,f=590).hits('X...x...X...x...','cowbell',4,8,.16,.12,f=590).hits('X.x.X.x.X.x.X.x.','cowbell',12,4,.2,.12,f=590).hits('X...x...X...x...','cowbell',20,8,.18,.12,f=590)
    d.hits('....x.......x...','rim',4,8,.35,-.1).hits('....x.......x...','rim',20,8,.4,-.1).hits('..x...x...x...x.','shaker',4,24,.2,.5)
    d.hits('........x.x.xxrX','timbale',3,1,.55,.35,f=340).hits('..........xxr.X.','timbale',11,1,.5,.35,f=340).hits('X..x..X...x.x...'+'x.xxr.X...x.xxrX','timbale',18,2,.5,.35,f=340).hits('X..X..X...X.X...','clave',16,4,.3,-.1).hits('..........x.xrX.','timbale',27,1,.5,.35,f=340).hits('....x.......x...','timbale',20,7,.2,.35,f=420)
    for a in(4,12,20): d.hits('X...............','crash',a,1,.26,-.3)
    d.fx(comp,5,3,.01,.08).out(-19.8,room=-13)
    b=g.part('bass')
    def tum(c,v=0): r,t,f=[nn(q) for q in BR[c]]; return [[0,.9,r,.95],[1,.45,t,.7],[1.5,.45,f,.75],[2,.9,r if not v else r+(12 if r<45 else 0),.9],[3,.45,t if not v else f,.7],[3.5,.45,f if not v else t,.75]]
    def sq(at,ch): [b.play(tum(c,i%2),'finger',at+i,gate=.85,hard=.24,bright=.45) or None for i,c in enumerate(ch)]
    def sy(at,ch): [b.play(tum(c,i%2),'discobass',at+i,gate=.8,vel=.55) for i,c in enumerate(ch)]
    for f in(sq,sy): f(0,['Am','Am','E7','Am']);f(4,A);f(12,B);f(20,A)
    b.play([[0,1,nn('A2'),.9],[8,1,nn('E2'),.9],[12,.5,nn('E2'),.8],[13,.5,nn('G#2'),.8],[14,.5,nn('B2'),.8],[15,.5,nn('D3'),.8]],'finger',16,hard=.3)
    b.fx(comp,7,4,.01,.12).fx(sat,2).fx(harm,.6).eq(('hp',42),('pk',800,3,.8)).out(-18.8)
    s=g.part('organ'); seq={0:['Am','Am','E7','Am'],4:A,12:B,16:['Am','Am','E7','E7'],20:A}
    for at,ch in seq.items():
        v=voice(ch,'A3','F5',3)
        for i,c in enumerate(ch): s.play(rhythm({12:'..xx..x...xx..x.',16:'x...........x.x.'}.get(at,'..x...x...x...x.'),v[i],vel=.8),'combo',at+i,gate=.75)
    s.fx(sat,1.6).eq(('hp',300),('pk',1500,2,.8)).fx(chorus,.9,1,5,.4).out(-24.5,room=-10,rev=-20); s2=width(s.b,1)
    l=g.part('accordion')
    mA=mel('E5:.5 A5:.5 r:.25 A5:.25 G#5:.25 A5:.25 B5:.5 C6:.5 A5:1 | B5:.5 G#5:.5 r:.25 G#5:.25 F5:.25 G#5:.25 B5:.5 D6:.5 B5:1 | D6:.5 B5:.5 r:.25 B5:.25 A5:.25 G#5:.25 F5:.5 E5:.5 D5:1 | C5:.25 D5:.25 E5:.5 A5:.5 E5:.5 C5:.5 A4:.5 r:1 | F5:.5 A5:.5 r:.25 A5:.25 G5:.25 F5:.25 D6:1 A5:1 | E5:.5 A5:.5 r:.25 A5:.25 G5:.25 E5:.25 C6:1 A5:1 | B5:.25 C6:.25 B5:.25 A5:.25 G#5:.5 F5:.5 E5:.5 D5:.5 B4:1 | A4:.5 C5:.5 E5:.5 G#4:.5 A4:1 r:1')
    T3={0:3,2:3,4:3,5:4,7:4,8:3,9:3,11:3} # diatonic third below
    def th(ev): return [[t,q,n-T3[n%12],v*.6] for t,q,n,v,*_ in ev]
    l.play(mA,'accord',4,gate=.88).play(mA,'accord',20,gate=.88).play(th(mA),'accord',20,gate=.88)
    l.play([e for e in th(mA) if e[0]>=16],'accord',4,gate=.88).fx(sat,1.5).eq(('hp',330),('pk',1100,3,1.2),('pk',2800,4,1),('lp',8500)).out(-19.2,rev=-15,room=-12,dly=-18)
    q=g.part('guitar') # wet chicha-style guitar carries the B
    mB=mel('A4:.5 C5:.5 F5:1 E5:.5 D5:.5 C5:1 | E5:1.5 D5:.5 C5:.5 G4:.5 r:1 | G#4:.5 B4:.5 D5:1 C5:.5 B4:.5 G#4:1 | A4:1.5 B4:.25 C5:.25 A4:1 r:1'); mI=mel('A4:.25 C5:.25 E5:.25 C5:.25 A4:.5 E4:.5 A4:1 r:1 | r:2 C5:.25 D5:.25 E5:.5 D5:.25 C5:.25 A4:.5 | B4:.25 D5:.25 E5:.25 D5:.25 B4:.5 G#4:.5 E4:1 r:1 | A4:.5 E5:.5 C5:.5 G#4:.5 A4:1 r:1')
    q.play(trm(mB),'surf',12,hum=.008,vibd=12).play(mI,'surf',0,hum=.008).play(mel('r:4 | r:1 A4:.25 C5:.25 E5:.5 A5:1 G5:.5 E5:.5 | r:4 | r:1 E4:.25 G#4:.25 B4:.5 D5:.5 F5:.5 E5:.5 D5:.5'),'surf',16,hum=.008)
    q.play(mel('r:3 A4:.25 C5:.25 E5:.5 | r:4 | r:3 B4:.25 D5:.25 E5:.5 | r:3 E5:.25 C5:.25 A4:.5 | r:3 D5:.25 F5:.25 A5:.5 | r:4 | r:3 E5:.25 D5:.25 B4:.5 | r:4'),'surf',20,vel=.8)
    q.fx(sat,1.8).eq(('hp',230),('pk',2400,4,.8)); q.b*=(.75+.25*lfo(g.N,g.bpm/60*4)); q.out(-20.8,rev=-10,dly=-11)
    p=g.part('steel'); p.play([[t,q_,n,v*.8] for t,q_,n,v,*_ in mB],'steel',12,tr=12).play(mel('E5:.5 r:.25 E5:.25 C5:.5 A4:.5 r:2 | r:4 | D5:.5 r:.25 D5:.25 B4:.5 G#4:.5 r:2 | r:4'),'steel',16,tr=12).out(-25,rev=-11)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(1),.34,3200,400); g.mix+=conv(g.send('rev'),spring_ir(7,1.8))*.9; g.mix+=conv(g.send('room'),reverb_ir(.5,.55,.005,9000,220,23,'plate',.6))
    return g.master([('hs',6000,3.5)],4,1.1,ride=[(0,-1),(4,-.3),(12,.2),(16,-1.5),(19.9,-1),(20,.7),(28,.7)])
def trm(ev): # repeated picking on notes a beat or longer
    o=[]
    for e in ev:
        n=int(round(e[1]/.125)) if e[1]>=1 else 1; o+=[[e[0]+i*e[1]/n,e[1]/n,e[2],e[3]*(1 if i==0 else .62)] for i in range(n)]
    return o

def exitonly():
    g=Song('EXIT ONLY, BABY',108,32,'D minor',sections=[(0,'intro'),(4,'A'),(12,'B'),(20,'break'),(24,'A2')])
    A=['Dm9','Bbmaj7','Gm9','A7sus4','Dm9','Bbmaj7','Gm9','A7']; B=['Bbmaj7','C6','Am7','Dm9','Bbmaj7','C6','Am7','A7']; vA=voice([c.replace('A7sus4','7'and'A7sus4') for c in A],'F3','E5',4); vB=voice(B,'F3','E5',4,start=vA[-1])
    rA=['D2','Bb1','G1','A1']*2; rB=['Bb1','C2','A1','D2','Bb1','C2','A1','A1']
    k=g.part('kick',False); KD=dict(d=.28,f=50,top=190,drv=2.6,click=1.1)
    k.hits('X.......X.x.....','kick',4,16,**KD).hits('X...............','kick',20,4,**KD).hits('X...x...X.x.x...','kick',24,8,**KD).fx(sat,1.5).out(-19.3)
    n=g.part('snare',False); SD=dict(f=178,d=.24,wire=.8,body=.9,drv=2.2)
    n.hits('....X.......X...','snare',4,15,.9,**SD).hits('....X.....x.xxXX','snare',19,1,.9,**SD).hits('....X.......X...','snare',24,8,.95,**SD).hits('....X.......X...','clap',12,8,.4).hits('....X.......X...','clap',24,8,.45).fx(comp,8,4,.004,.12).out(-20,rev=-20,room=-5)
    d=g.part('kit',False)
    d.hits('x.o.x.o.x.o.x.o.','hat',4,8,.22,.25).hits('xooxxooxxooxxoox','hat',12,8,.18,.25).hits('xoxoxoxoxoxoxoxo','hat',24,8,.2,.25).hits('..x...x...x...x.','ohat',24,8,.18,-.2,choke=1.7).hits('o...o...o...o...','hat',20,4,.18,.25)
    td=g.part('toms',False)
    for f_,p_,pt in((190,-.6,'xx..............'),(150,-.1,'...xx...........'),(112,.35,'......xx........'),(84,.6,'.........x.x....')): td.hits(pt,'tom',11,1,.75,p_,f=f_,d=.4).hits(pt,'tom',23,1,.75,p_,f=f_,d=.4).hits(pt,'tom',31,1,.6,p_,f=f_,d=.4)
    td.out(-22,room=-8,rev=-18)
    for a in(4,12,20,24): d.hits('X...............','crash',a,1,.4,-.3)
    d.out(-24,room=-12)
    b=g.part('bass')
    def pump(at,rs,v=1,pat=(0,0,12,0,0,12,0,12)): 
        for i,r in enumerate(rs): b.play([[j*.5,.42,nn(r)+pat[j],(.9 if j%2==0 else .68)*v] for j in range(8)],'synbass',at+i)
    pump(4,rA,pat=(0,0,0,0,0,0,0,12)); pump(12,rB); pump(24,rA)
    b.play([[i*4,3.7,nn(r),.7] for i,r in enumerate(['Bb1','C2','D2','A1'])],'synbass',20,cut=200,fd=1.5,s=.9) if 0 else b.play([[i*4,3.7,nn(r),.7] for i,r in enumerate(['Bb1','C2','D2','A1'])],'synbass',20,cut=200,fd=1.5)
    b.fx(sat,2).fx(harm,.55).eq(('hp',36),('pk',800,2,.8)).duck(.5,.14).out(-18)
    a=g.part('arp'); up=[0,1,2,3,2,1,3,2]
    def arp(at,vs,v=1,tr=12): 
        for i,c in enumerate(vs): a.play([[j*.25,.22,c[up[(j*3)%8 if i%2 else j%8]]+tr-(12 if j%4==0 and tr else 0),(.85 if j%4==0 else .6)*v] for j in range(16)],'arp',at+i)
    arp(0,vA[:4]);arp(4,vA,.8,0);arp(12,vB,1,0);arp(20,vB[:4]);arp(24,vA,1,0)
    a.eq(('hp',240)).cutauto([(0,450),(3.9,4000),(4,2200),(12,5000),(20,900),(23.8,9000),(24,5000),(31.5,3000),(32,450)],.35).duck(.35,.16).out(-23,dly=-9,rev=-15)
    p=g.part('pad')
    p.play([[i*4,4.05,vA[i],.7] for i in range(4)],'pad',0).play([[i*4,4.02,vA[i],.65] for i in range(8)],'pad',4,a=.1).play([[i*4,4.02,vB[i],.75] for i in range(8)],'super',12,a=.06,cut=2200,vibd=0).play([[i*4,4.05,vB[i],.8] for i in range(4)],'pad',20,cut=1500).play([[i*4,4.02,vA[i],.7] for i in range(8)],'super',24,a=.06,cut=1800,vibd=0)
    p.eq(('hp',220),('pk',450,-2,.8)).fx(chorus,.45,2.4,9,.45).duck(.55,.24).out(-24,rev=-10)
    l=g.part('lead')
    m=mel('A5:1.5 F5:.5 D5:1 E5:1 | F5:1.5 D5:.5 >Bb4:2 | D5:1 G5:1 Bb5:1 A5:1 | >E5:3 D5:.5 E5:.5 | A5:1.5 F5:.5 D5:1 E5:1 | F5:1 G5:.5 A5:.5 >D6:2 | Bb5:1 A5:1 G5:1 D5:1 | >E5:2 C#5:1.75 r:.25')
    mb=mel('D5:1 F5:1 >Bb5:2 | C6:1.5 Bb5:.5 >G5:2 | E5:1 A5:1 >C6:2 | A5:3 r:1 | D5:1 F5:1 >D6:2 | E6:1.5 D6:.5 >C6:2 | E6:1 D6:1 C6:1 A5:1 | >C#6:3 r:1')
    l.play(m,'lead',4,glide=.06,gate=.97).play(mb,'super',12,glide=.06,gate=.97,cut=3600,vibd=14).play(m,'super',24,glide=.06,gate=.97,cut=4200,vibd=14).play([[t,q,n+12,v] for t,q,n,v,*_ in m if q>=1],'glock',24,vel=.45)
    l.fx(sat,1.6).eq(('hp',300),('pk',2400,2,.8)).out(-18.8,rev=-11,dly=-10)
    q=g.part('bell'); q.play(mel('F5:1 A5:1 D6:1.5 C6:.5 | E6:2 C6:1 G5:1 | F5:1 A5:1 D6:1 F6:1 | E6:3 r:1'),'bell',20).play([[i*4+3,.9,vA[i][3]+12,.6] for i in(0,1,2,3)],'bell',0).out(-22.5,rev=-8,dly=-8)
    w=g.part('sweep',False); w.b=riser(g,22,24)+riser(g,2,4,5)*.7+riser(g,24,26,7,300,7000,False)*.6; w.out(-29,rev=-9)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(1),.45,4200,350); g.mix+=conv(g.send('rev'),reverb_ir(2.4,.5,.025,8500,300,31)); g.mix+=conv(g.send('room'),reverb_ir(.6,.7,.002,9000,220,32,'gate',.2))
    return g.master([('hs',8000,1)],4,1.0,ride=[(0,-1),(4,-.6),(12,.4),(20,-1.8),(23.9,-.5),(24,.8),(32,.8)])

def redlight():
    g=Song('RUN THE RED, RUN IT AGAIN',132,42,'E minor',sections=[(0,'intro'),(4,'A'),(12,'B'),(20,'break'),(26,'A2'),(34,'B2')])
    A=['Em','Em','Cmaj7','D','Em','Em','Cmaj7','D']; B=['Am7','Em7','F','B7','Am7','Em7','F','B7']; vA=voice(A,'E3','D5',4) if 0 else voice(['Em7','Em7','Cmaj7','D6']*2,'E3','D5',4); vB=voice(B[:2]+['Fmaj7','B7']+B[4:6]+['Fmaj7','B7'],'E3','D5',4,start=vA[-1])
    rA=['E2','E2','C2','D2']*2; rB=['A1','E2','F2','B1']*2
    k=g.part('kick',False); KD=dict(d=.23,f=52,top=210,drv=2.6,click=1.3)
    k.hits('X...X...X...X...','kick',4,16,velh=.03,**KD).hits('X.......X.......','kick',20,4,**KD).hits('X...X...X...X...X.X.X.X.XXXXXXXX','kick',24,2,velh=.05,**KD).hits('X...X...X...X...','kick',26,16,velh=.03,**KD).fx(sat,1.6).out(-19)
    n=g.part('snare',False); SD=dict(f=190,d=.2,wire=.85,body=.85,drv=2.2)
    n.hits('....X.......X...','snare',4,8,.9,**SD).hits('....X.......X..x','snare',12,8,.9,**SD).hits('........X.......','snare',20,4,.9,**SD).hits('....X.......X...','snare',26,16,.95,**SD).hits('....X..x..X.XXXX','snare',19,1,.6,**SD).hits('o.o.o.o.x.x.x.x.xxxxxxxxXXXXXXXX','snare',24,2,.7,**SD).hits('x.xxX.xxX.xxXXXX','snare',41,1,.6,**SD).fx(comp,8,4,.004,.12).out(-20.3,rev=-21,room=-6)
    d=g.part('kit',False)
    d.hits('xoxoxoxoxoxoxoxo','hat',2,18,.17,.25).hits('xoxoxoxoxoxoxoxo','hat',26,16,.18,.25).hits('..X...X...X...X.','ohat',8,12,.2,-.2,choke=1.7).hits('..X...X...X...X.','ohat',26,16,.24,-.2,choke=1.7).hits('....o.......o...','tamb',34,8,.35,.4)
    td=g.part('toms',False)
    for f_,p_,pt in((190,-.6,'X..x............'),(150,-.1,'....X..x........'),(112,.35,'........X..x....'),(84,.6,'............X...')): td.hits(pt,'tom',11,1,.7,p_,f=f_,d=.35).hits(pt,'tom',33,1,.7,p_,f=f_,d=.35).hits(pt,'tom',23,1,.6,p_,f=f_,d=.35)
    td.out(-22,room=-9,rev=-18)
    for a in(4,12,20,26,34): d.hits('X...............','crash',a,1,.42,-.3)
    d.out(-23.5,room=-13)
    b=g.part('bass')
    def run(at,rs,v=1,alt=0):
        for i,r in enumerate(rs):
            pt=[0,0,12,0,0,12,0,0,12,0,0,12,0,0,12,10] if alt==0 else [0,0,12,0,0,0,12,0,0,0,12,0,7,0,12,7]
            b.play([[j*.25,.2,nn(r)+pt[j],(.95 if j%4==0 else .85 if pt[j]>0 else .62)*v] for j in range(16)],'synbass',at+i,cut=300,fd=.1,gate=.9)
    run(0,['E2']*4,.8); run(4,rA); run(12,rB,1,1); run(26,rA); run(34,rB,1,1); b.play([[0,7.5,nn('C2'),.8],[8,7.5,nn('D2'),.8]],'synbass',20,cut=240,fd=2.5); run(24,['E2','B1'],.75)
    b.fx(sat,2.4).fx(harm,.6).eq(('hp',38),('pk',900,3,.8)).cutauto([(0,350),(3.8,5000),(4,12000),(24,12000),(24.1,500),(25.9,9000),(26,12000),(42,12000)],.3).duck(.5,.11).out(-17.8)
    a=g.part('arp')
    for at,vs in((4,vA),(12,vB),(26,vA),(34,vB)):
        for i,c in enumerate(vs): a.play([[j*.25,.2,c[[0,2,1,3,2,1][j%6]],.85 if j%3==0 else .55] for j in range(16)],'arp',at+i,cut=1100)
    for i,c in enumerate(voice(['Cmaj7','Cmaj7','D6','D6','Em7','B7'],'E3','D5',4)): a.play([[j*.5,.45,c[[0,2,1,3,2,3,1,2][j]]+12,.7] for j in range(8)],'arp',20+i)
    a.eq(('hp',280)).cutauto([(0,3000),(4,2500),(12,5500),(19.8,7000),(20,1300),(25.8,9000),(26,4500),(42,8000)],.3).duck(.3,.12).out(-23.5,dly=-10,rev=-16)
    p=g.part('pad'); p.play([[i*4,4.02,vB[i],.75] for i in range(8)],'super',12,a=.04,cut=2200,vibd=0).play([[i*4,4.02,vB[i],.8] for i in range(8)],'super',34,a=.04,cut=2600,vibd=0).play([[i*4,4.02,vA[i],.6] for i in range(8)],'pad',26,a=.05).play([[0,8.05,voice(['Cmaj7'],'E3','D5',4)[0],.8],[8,8.05,voice(['D6'],'E3','D5',4)[0],.8]],'pad',20,cut=1300)
    p.play([[t,.3,[q+0 for q in vA[2 if t>=8 and t<12 else 3 if t>=12 else 0]],.9] for t in(0,2.5,8,10.5,12,14.5)],'stab',4).play([[t,.3,vA[2 if t>=8 and t<12 else 3 if t>=12 else 0],.9] for t in(0,2.5,8,10.5,12,14.5)],'stab',8).eq(('hp',230),('pk',450,-2,.8)).fx(chorus,.5,2,8,.4).duck(.5,.18).out(-23.5,rev=-12)
    l=g.part('lead')
    r_=mel('E5:.25! r:.25 E5:.25 G5:.25 r:.25 F#5:.25 E5:.5 >B4:1 D5:1 | E5:.25! r:.25 E5:.25 G5:.25 r:.25 A5:.25 G5:.5 >F#5:1 D5:1 | C5:.25! r:.25 C5:.25 E5:.25 r:.25 G5:.25 E5:.5 >C5:1 E5:1 | F#5:1 A5:1 >D5:1 F#5:1 | E5:.25! r:.25 E5:.25 G5:.25 r:.25 F#5:.25 E5:.5 >B4:1 D5:1 | E5:.25! r:.25 E5:.25 G5:.25 r:.25 A5:.25 B5:.5 >D6:1 B5:1 | C6:.25! r:.25 C6:.25 B5:.25 r:.25 G5:.25 E5:.5 >G5:1 E5:1 | >F#5:1 A5:1 >D6:1.5 r:.5')
    s_=mel('E5:1 A5:1 >C6:1.5 B5:.5 | G5:2 B5:1 E5:1 | F5:1 A5:1 >C6:1 F6:1 | >D#6:2 B5:1 F#5:1 | E5:1 A5:1 >C6:1.5 D6:.5 | >E6:2 D6:1 B5:1 | C6:1 A5:1 F5:1 C6:1 | >B5:2 D#6:1.5 r:.5')
    l.play(r_,'lead',4,glide=.05).play(s_,'super',12,glide=.06,gate=.97,cut=3800,vibd=14).play(r_,'lead',26,glide=.05).play(r_,'pluck',26,tr=12,vel=.5).play(s_,'super',34,glide=.06,gate=.97,cut=4600,vibd=14).play(s_,'lead',34,vel=.45,gate=.97,glide=.06)
    l.fx(sat,1.7).eq(('hp',300),('pk',2400,2,.8)).out(-18.6,rev=-13,dly=-11)
    q=g.part('bell'); q.play(mel('G5:1.5 E5:.5 B5:2 | r:2 G5:.5 A5:.5 B5:1 | A5:1.5 F#5:.5 D6:2 | r:2 A5:.5 B5:.5 D6:1 | E6:2 B5:1 G5:1 | F#5:1 A5:1 B5:1 D#6:1'),'bell',20).out(-21.5,rev=-8,dly=-8)
    w=g.part('sweep',False); w.b=riser(g,24,26)+riser(g,2,4,5)*.7+riser(g,26,28,7,300,7000,False)*.6+riser(g,33,34,9)*.6; w.out(-28.5,rev=-10)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(.5),.4,4200,400); g.mix+=conv(g.send('rev'),reverb_ir(1.9,.5,.02,9000,320,33)); g.mix+=conv(g.send('room'),reverb_ir(.5,.7,.002,9500,240,34,'gate',.2))
    return g.master([('hs',8000,1)],4,1.2,ride=[(0,-1),(4,-.5),(12,.4),(20,-2),(25.9,-.5),(26,.2),(34,.9),(42,.9)])

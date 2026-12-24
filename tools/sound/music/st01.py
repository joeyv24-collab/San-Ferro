from radio import *
def crackle(g,seed=1,rate=14):
    r=np.random.default_rng(seed); x=np.zeros((2,g.N),F4); n=int(g.N/SR*rate)
    for i in range(n):
        p=r.integers(g.N); a=r.exponential(.25)*(4 if r.random()<.03 else 1); m=int(SR*r.uniform(.0003,.0016)); c=r.standard_normal(m)*np.hanning(m)*a; q=r.uniform(.3,1); ix=(p+np.arange(m))%g.N; x[0,ix]+=c*q; x[1,ix]+=c*(1.3-q)
    h=r.standard_normal((2,g.N)).astype(F4)*.012; return flt(x+flt(h,[('hp',900),('lp',6000)]),[('hp',500),('lp',8500)])

def marine():
    g=Song('MARINE LAYER CAKE',78,24,'Eb major',swing=.585,sections=[(0,'intro'),(4,'A'),(12,'B'),(16,'A2'),(20,'out')])
    A=['Abmaj9','Gm7','Fm9','Bb13']; B=['Cm9','F9','Abmaj9','Abm6']
    cA=[['Abmaj9','Abmaj9'],['Gm7','C7b9'],['Fm9','Fm9'],['Bb13','Bb9sus4']]; sq=sum(cA,[])
    vA=voice(sq,'E3','C5',4,rootless=True); vB=voice(sum([[c,c] for c in B],[]),'E3','C5',4,start=vA[-1],rootless=True)
    k=g.part('kick',False)
    k.hits('x.....-...x..... x......x..x..-..',"kick",4,16,d=.22,f=56,top=140,click=.6,drv=2.6).hits('x...............x.........x.....','kick',20,4,d=.22,f=56,top=140,click=.6,drv=2.6)
    k.eq(('lp',5200),('pk',95,2,1)).fx(sat,1.6).out(-22,room=-16)
    d=g.part('kit',False)
    S1='....X..-.-..X... ....X..-....X.-- '; 
    d.hits(S1,'snare',4,12,.62,f=196,d=.13,wire=.55).hits('....X..-.-..X... ....X..-..-.f.xo','snare',16,4,.62,f=196,d=.13,wire=.55).hits('....x.......x...','rim',0,4,.4,.1).hits('....x..-....x...','rim',20,3,.45,.1).hits('....x..-..-.x.xx','snare',23,1,.5,f=196,d=.13,wire=.5)
    d.hits('....x.......x...','rim',4,16,.25,.05)
    d.hits('x-o.x-o-x.o-x-o.','hat',4,16,.23,.25,f=.86,noise=.9).hits('o.-.o.-.o.-.o.-.','hat',0,4,.2,.25,f=.86).hits('o.-.o.-.o.-.o.-.','hat',20,4,.2,.25,f=.86)
    d.hits('..............o.'+'.'*48,'ohat',4,16,.16,.25,choke=2).hits('..o...o...o...o.','shaker',12,8,.16,-.45)
    d.fx(comp,8,4,.006,.09).fx(sat,1.8).eq(('lp',6800),('hp',110),('pk',2200,1.5,1)).out(-20.5,room=-13,rev=-24)
    b=g.part('bass')
    bA=mel('Ab1:1.5 Ab1:.5? r:.5 Eb2:.5 G2:.5? Ab2:.5 | G1:1.5 D2:.5? C2:1 E2:.5 G1:.5 | F2:1.5 C2:.5? r:.5 F2:.5 Eb2:.5 C2:.5 | Bb1:1.5 F2:.5? Bb1:.5 r:.25 Bb1:.25? D2:.5 G1:.5')
    bB=mel('C2:1.5 G2:.5? r:.5 C2:.5 Bb1:.5 C2:.5 | F2:1.5 C2:.5? F2:.5 r:.5 A1:.5 G1:.5 | Ab1:1.5 Eb2:.5? Ab1:1 Bb1:.5 G1:.5 | Ab1:1.5 Ab1:.5? Eb2:1 Cb2:1')
    for at,p in((4,bA),(8,bA),(12,bB),(16,bA)): b.play(p,'finger',at,vel=1).play(p,'warm',at,vel=.8,sub=0,cut=400,hp=30,width=0,uni=1,vibd=0)
    b.play(mel('Ab1:3.5 r:.5 | G1:2 C2:2 | F2:3.5 r:.5 | Bb1:2 Bb1:1.5 G1:.5'),'finger',20)
    b.fx(sat,2.6).eq(('hp',38),('pk',750,4,.8),('lp',2600)).duck(.35,.16).out(-20.5)
    e=g.part('ep')
    pa=['x____.o__.-_x___','x______.o__.o___','x___.o____-_x___','x_____o_.x____-_']
    def play(vs,at,n,pats=pa,vel=.62):
        for i in range(n): e.play(rhythm(pats[i%4],(lambda s,i=i:vs[((i%4)*2+s//8)%len(vs)]),vel=vel),'epdark',at+i,strum=.013,gate=1.02)
    play(vA,0,4,['x____.-_x___-_._','x___.-__x____.o_']*2,.6); play(vA,4,8); play(vB,12,4); play(vA,16,4); play(vA,20,4,['x_______________','x_______x_______']*2,.5)
    e.fx(sat,1.5,.15).eq(('hp',150),('pk',280,-3,.8),('pk',1500,4,.8),('hs',4500,2)); tr=1+.28*lfo(g.N,g.bpm/60/1.5); tl=1-.28*lfo(g.N,g.bpm/60/1.5); e.b*=np.array([tr,tl],F4)
    e.fx(chorus,.5,1.6,8,.35).fx(tape,.42,.8,5.7,.05,2).cutauto([(0,900),(3.9,2600),(4,5200),(20,5200),(23,1200),(24,900)],.1,0).duck(.22,.25).out(-23.5,rev=-13)
    l=g.part('lead')
    m1=mel('r:.5 Eb5:.5 G5:.5 F5:.5 >Eb5:1 C5:1 | Bb4:1.5 D5:.5? C5:.5 Bb4:.5 G4:1 | Ab4:.5 C5:.5 Eb5:.5 >G5:1 F5:.5 Eb5:.5 C5:.5? | D5:1.5 C5:.5 >Bb4:1.5 r:.5')
    m2=mel('r:.5 Eb5:.5 G5:.5 F5:.5 >Eb5:1 G5:1 | >Bb5:1.5 G5:.5? E5:.5 G5:.5 >Bb4:1 | Ab4:.5 C5:.5 Eb5:.5 >G5:1 Ab5:.5 G5:.5 Eb5:.5? | F5:1 D5:.5 C5:.5 >Eb5:1.5 r:.5')
    mb=mel('G5:2 Eb5:1 D5:1 | A5:1.5 G5:.5 F5:1 Eb5:1 | C5:.5 Eb5:.5 G5:2 F5:.5 Eb5:.5 | F5:1 Eb5:1 >Cb5:1.5 r:.5')
    LS=dict(hum=.012,saw=.3,cut=2600,fenv=1)
    l.play(m1,'soft',4,**LS).play(m2,'soft',8,**LS).play(mb,'soft',12,**LS).play(m2,'soft',16,**LS).play([[t,q,n+12,v] for t,q,n,v,*_ in m2 if q>=1],'glock',16,vel=.5)
    l.fx(sat,2).eq(('hp',220),('pk',1300,3,.8),('lp',5200)).fx(tape,.42,1.1,5.3,.09,5).out(-20,rev=-11,dly=-13)
    h=g.part('answer') # nylon guitar answers in the gaps
    h.play(mel('r:3 C5:.5 D5:.5 | r:4 | r:4 | r:2.5 F5:.5 Eb5:.5 Bb4:.5'),'nylon',4).play(mel('r:2 Eb4:.5 G4:.5 Bb4:.5 D5:.5 | r:2 C5:1 A4:1 | r:2 Eb4:.5 G4:.5 Bb4:1 | r:2 Ab4:.5 Cb5:.5 Eb5:1'),'nylon',12)
    h.play(mel('Eb5:.5 C5:.5 Ab4:.5 G4:.5 Eb4:2 | D5:.5 Bb4:.5 G4:1 E4:1 G4:1 | C5:.5 Ab4:.5 G4:.5 F4:.5 Eb4:2 | D4:.5 F4:.5 G4:.5 C5:.5 D5:2'),'nylon',20,vel=.9).play(mel('r:4 | r:2.5 G4:.5 Bb4:.5 D5:.5 | r:4 | r:2 D4:.5 F4:.5 Bb4:.5 C5:.5'),'nylon',0,vel=.8)
    h.eq(('hp',180),('lp',6000)).fx(tape,.42,.8,5.7,.06,2).out(-24,rev=-9,dly=-12)
    f=g.part('pad'); f.play([[i*4,4.1,[x+0 for x in vB[i*2]][:3],.6] for i in range(4)],'pad',12).play([[i*2,2.05,vA[i][:3],.5] for i in range(8)],'pad',16)
    f.play([[i*2,2.05,vA[i][:3],.42] for i in range(8)],'pad',20).play([[i*2,2.05,vA[i][1:],.38] for i in range(8)],'pad',0)
    f.play([[0,3,nn('Eb3'),.7],[4,1.5,nn('Bb2'),.6],[8,3,nn('Eb3'),.7]],'brass',0,cut=300,fenv=.8,a=.5,r=1.4,uni=3,vibd=0,penv=0) # the bridge horn, a long way off
    f.eq(('hp',170),('lp',3800)).fx(phaser,.12,300,1800,.3,.8).out(-30,rev=-5)
    c=g.part('dust',False); c.b=crackle(g); c.out(-44)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(1.5),.42,2400,350); g.mix+=conv(g.send('rev'),reverb_ir(2.1,.35,.02,5200,220,1)); g.mix+=conv(g.send('room'),reverb_ir(.45,.5,.004,7000,200,2,'plate'))*1.
    return g.master([('pk',240,-1.5,.8),('hs',5200,1.5)],5,1.1,ride=[(0,-1),(4,0),(16,0),(16.1,.7),(20,.7),(20.5,-.5),(24,-1)])

def sidewalk():
    g=Song('SOFT LAUNCH, HARD LANDING',92,28,'D major',sections=[(0,'intro'),(4,'A'),(12,'B'),(16,'break'),(20,'A2')])
    A=['Gmaj7','F#m7','Bm7','A']; B=['Em9','Bm7','Bbmaj7','C69']
    vA=voice(A,'A3','E5',4); vB=voice(B,'A3','E5',4,start=vA[-1])
    seq=[(0,A,vA),(4,A,vA),(8,A,vA),(12,B,vB),(16,A,vA),(20,A,vA),(24,A,vA)]
    k=g.part('kick',False); k.hits('x.......x.x..... x......-x.x...x.','kick',4,12,d=.26,f=52,click=.8).hits('x.......x.x..... x......-x.x...x.','kick',20,8,d=.26,f=52,click=.8).fx(sat,1.5).out(-21.5,room=-20)
    d=g.part('kit',False)
    d.hits('....X.......X...'*3+'....X.......X.xx','snare',4,12,.75,f=172,d=.17).hits('....X.......X...'*3+'....X.......x-xX','snare',20,8,.75,f=172,d=.17).hits('..........xxxxXX','snare',19,1,.55,f=172,d=.17)
    d.hits('x.o.x.o.x.o.x.o-','hat',4,12,.22,.3).hits('x-o-x-o-x-o-x-o-','hat',20,8,.22,.3).hits('....o.......o...','tamb',12,4,.3,-.4).hits('..x...x...x...x.','tamb',20,8,.24,-.4).hits('X'+'.'*63,'crash',12,4,.3,.35).hits('X'+'.'*127,'crash',20,8,.34,-.35).hits('o...............','hat',0,4,.1,.3)
    d.fx(comp,6,3,.008,.1).out(-20.5,room=-12,rev=-22)
    b=g.part('bass')
    def eight(root,nxt,var=0): r=nn(root); w=r+12 if var else r; return [[i*.5,.5,[r,r,r,w,r,r,r+7,nn(nxt)-(1 if nn(nxt)!=r else 0) if 0 else r+7][i],.85 if i%2==0 else .62] for i in range(8)]
    rA=['G1','F#1','B1','A1']; rB=['E2','B1','Bb1','C2']
    for at,rs,v in((4,rA,0),(8,rA,1),(12,rB,0),(20,rA,1),(24,rA,1)):
        for i,r in enumerate(rs): b.play(eight(r,rs[(i+1)%4],v),'pickbass',at+i,gate=.95)
    b.play([[i*4,3.9,nn(r)+12,.6] for i,r in enumerate(rA)],'pickbass',16)
    b.fx(comp,8,4,.01,.12).fx(sat,2.4).eq(('hp',45),('pk',800,4,.9),('lp',4200)).fx(chorus,.7,1.2,7,.22).fx(width,.5,250).duck(.3,.16).out(-20.5)
    a=g.part('guitar') # picked arpeggio, the thing that never stops
    ap=[0,2,1,3,2,1,3,2]; 
    for at,_,v in seq:
        for i in range(4):
            c=v[i]; a.play([[j*.5,1.4,c[ap[j]]+(0),.8 if j in(0,3,6) else .58] for j in range(8)],'clean',at+i,vel=1 if at!=16 else .8)
    a.fx(comp,8,3,.008,.15).eq(('hp',180),('pk',2600,3,.8)).fx(chorus,.55,2.4,9,.5).out(-22.5,rev=-9,dly=-10)
    a2=g.part('shimmer'); 
    for at,v in((8,vA),(20,vA),(24,vA)):
        for i in range(4): a2.play(rhythm('..o.-..o.-..o...',lambda s:v[i][(s*7//3)%4]+12,vel=.6),'clean',at+i,gate=2.4,bright=.82)
    a2.eq(('hp',500),('hs',5000,2)).fx(chorus,.8,2.6,8,.6).out(-28,rev=-6,dly=-8)
    p=g.part('pad'); PV={at:voice(c,'B2','B3',3) for at,c,_ in seq}
    for at,_,v in seq:
        if at==4: continue
        p.play([[i*4,4.05,PV[at][i],.65] for i in range(4)],'pad',at,a=.9 if at in(0,16) else .3,cut=1100)
    p.eq(('hp',170),('pk',2000,3,.6)).fx(phaser,.09,350,2600,.25,.7).auto([(0,-3),(4,-1),(12,0),(16,3),(19.9,3),(20,0),(28,-2)]).duck(.4,.3).out(-27,rev=-6)
    l=g.part('lead')
    m1=mel('r:1 F#5:1 E5:.5 >D5:1.5 | C#5:1.5 A4:.5 B4:1 >C#5:1 | D5:2.5 F#5:.5 E5:.5 D5:.5 | >E5:3 r:1'); m2=mel('r:1 F#5:1 G5:.5 >A5:1.5 | F#5:1.5 E5:.5 C#5:1 A4:1 | B4:1 D5:1 F#5:1 A5:1 | >B5:2 A5:1 E5:.75 r:.25')
    mb=mel('G5:1.5 F#5:.5 E5:1 B4:1 | >D5:3 C#5:1 | D5:1.5 F5:.5 >A5:2 | G5:2 E5:1 D5:.75 r:.25')
    for at,m in((4,m1),(8,m2),(12,mb),(20,m1),(24,m2)): l.play(m,'worm',at,saw=.3,vibd=14,glide=.13,cut=2100,hum=.01)
    l.eq(('hp',250),('pk',1600,2,.8),('lp',6500)).fx(sat,1.5).fx(chorus,.5,1.8,9,.35).out(-18.8,rev=-9,dly=-12)
    gl=g.part('glock'); 
    gl.play([[e[0],e[1],e[2]+12,e[3]*.8] for e in m1 if e[1]>=1],'glock',20).play([[e[0],e[1],e[2]+12,e[3]*.8] for e in m2 if e[1]>=1],'glock',24).play(mel('F#5:1 r:1 A5:1 r:1 | C#6:1.5 r:2.5 | B5:1 r:1 F#5:1 r:1 | E5:2 r:2'),'glock',16)
    gl.fx(chorus,.7,1.4,7,.4).out(-26.5,rev=-6,dly=-9)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(1),.45,3800,300); g.mix+=conv(g.send('rev'),reverb_ir(3.2,.5,.03,8500,260,4)); g.mix+=conv(g.send('room'),reverb_ir(.55,.55,.003,9000,200,2,'gate'))
    return g.master([('pk',300,-1.5,.8),('hs',7000,1.5)],4,.9,ride=[(0,-1),(4,-.4),(12,.3),(16,-1),(19.9,-1),(20,.7),(28,.7)])

def scooter():
    g=Song('GHOST RIDE THE SCOOTER',98,30,'G minor',swing=.54,sections=[(0,'intro'),(2,'A'),(10,'B'),(18,'break'),(22,'A2')])
    k=g.part('kick',False); kp='X..x..x...x..... X..x..x....x..x.'
    KD=dict(d=.34,f=48,top=190,drv=2.8)
    k.hits(kp,'kick',2,16,**KD).hits('X...............X.......x.......','kick',18,4,**KD).hits(kp,'kick',22,7,**KD).hits('X..x..x...x.xxxx','kick',29,1,**KD).fx(sat,1.6).out(-19.5)
    d=g.part('kit',False)
    d.hits('....X.......X...','clap',0,18,.85).hits('....X.......X..x','clap',18,4,.8).hits('....X.......X...','clap',22,8,.95).hits('....x.......x...','snare',2,16,.4,f=210,d=.12).hits('....x.......x...','snare',22,8,.45,f=210,d=.12)
    d.hits('........'+'xxxxrrrr'.replace('x','o'),'snare',21,1,.5,f=260,d=.1).hits('..............rx','snare',9,1,.4,f=260,d=.1).hits('..............rx','snare',17,1,.4,f=260,d=.1)
    d.hits('x.o.x.oox.o.xoo. x.o.x.oox.o.r.o.','hat',2,16,.23,.2).hits('x.ooxoo.x.ooxor. x.ooxoo.r.ooxoo.','hat',22,8,.24,.2).hits('..............x.','ohat',2,16,.2,.2,choke=2).hits('..............x.','ohat',22,8,.2,.2,choke=2)
    d.hits('x..x..x...x.x...','cowbell',10,8,.17,-.45,f=600).hits('x..x..x...x.x...','cowbell',22,8,.15,-.45,f=600).hits('..x...x...x...x.','snap',18,4,.5,.35).hits('..x...x...x...x.','snap',0,2,.5,.35).hits('o.-.o.-.o.-.o.oo','hat',0,2,.2,.2).hits('o.-.o.-.o.-.o.oo','hat',18,4,.2,.2)
    d.hits('X'+'.'*127,'crash',2,16,.25,.3).hits('X'+'.'*127,'crash',22,8,.28,-.3)
    d.fx(comp,6,3,.01,.08).out(-18.5,room=-13)
    w=g.part('pea',False); w.hits('x.....x.........'+'.'*48,'whistle',0,2 if 0 else 4,.5,.3,d=.22).hits('x.x...X.........'+'.'*48,'whistle',18,4,.5,-.3,d=.2).hits('................x.x...X.........','whistle',28,2,.5,.3,d=.2).out(-27,rev=-8)
    b=g.part('bass')
    b1=mel('G2:.75! r:.25 G2:.5 r:.5 Bb2:.5 C3:.25 r:.25 >Db3:.5 C3:.5 | G2:.75! r:.25 G2:.25 r:.75 F2:.5 >G2:.5 r:1 | G2:.75! r:.25 G2:.5 r:.5 Bb2:.5 C3:.25 r:.25 >Db3:.5 C3:.5 | G2:.75! r:.25 D3:.25 r:.25 D3:.25? r:.25 >F3:.5 D3:.5 C3:.5 Bb2:.5')
    b2=mel('Eb2:.75! r:.25 Eb3:.25 r:.25 Eb2:.5 r:.5 Bb2:.5 >Eb3:.5 D3:.5 | F2:.75! r:.25 F3:.25 r:.25 F2:.5 r:.5 C3:.5 >F3:.5 F#2:.5 | G2:.75! r:.25 G3:.25 r:.25 G2:.5 r:.5 D3:.5 >F3:.5 G3:.5 | D2:.75! r:.25 D3:.25 r:.25 D2:.5 r:.5 A2:.5 >C3:.5 F#2:.5')
    for at,m in((2,b1),(6,b1),(10,b2),(14,b2),(22,b1),(26,b1)): b.play(m,'rubber',at,glide=.09,gate=.88)
    b.play(mel('G2:1.5! r:2.5 | r:2.5 F2:.5 F#2:1'),'rubber',0,glide=.2,vel=.8).play(mel('G2:.5! r:3.5 | r:2 G2:.5 r:.5 F2:.5 F#2:.5 | G2:.5! r:3.5 | G2:.5 r:1.5 >G3:2'),'rubber',18,glide=.25)
    b.fx(sat,2.8,.1).fx(harm,.85,6).eq(('hp',36),('pk',480,3,.8),('pk',1300,3,.9)).duck(.45,.13).out(-17.8)
    h=g.part('bell')
    h1=mel('G5:.5 r:.25 G5:.25 Bb5:.5 G5:.5 D5:.5 F5:.5 r:1 | r:.5 F5:.25 G5:.25 r:.5 D5:.5 C5:.5 D5:.5 r:1 | G5:.5 r:.25 G5:.25 Bb5:.5 G5:.5 D5:.5 F5:.5 r:1 | r:.5 C6:.25 Bb5:.25 r:.5 G5:.5 F5:.5 D5:.5 r:1')
    for at in(2,6,22,26): h.play(h1,'bell',at,gate=.8)
    h.play(h1[:len([e for e in h1 if e[0]<8])],'bell',0,gate=.8).play(h1,'bell',18,gate=.8,vel=.8)
    h.eq(('hp',350)).fx(chorus,.9,1,6,.3).cutauto([(0,900),(1.9,5000),(2,14000),(18,14000),(18.1,1100),(21.8,8000),(22,14000),(30,14000)],.2,0).out(-19.5,rev=-13,dly=-12)
    y=g.part('blip') # dry little answers on the off-beats, enter on the second time round
    bl=mel('r:1.75 G4:.25 r:1.5 D5:.25 r:.25 | r:1.75 F4:.25 r:.75 Bb4:.25 C5:.25 r:.75')
    for at in(6,8,22,24,26,28): y.play(bl,'arp',at,cut=1400,res=.6,gate=.8)
    y.play(bl,'arp',0,vel=.8).eq(('hp',300)).out(-26,dly=-8,rev=-16)
    s=g.part('stab'); vB=voice(['Ebmaj7','F','Gm7','D7'],'D4','Bb5',4)
    for at in(10,14):
        for i in range(4): s.play(rhythm('x..x....x.x..... ' if i%2==0 else 'x..x....x..x.x..',vB[i],vel=.8),'brass',at+i,gate=.8,uni=5,det=14,width=.9)
    for at in(24,28): s.play([[0,.4,voice(['Gm7'],'D4','Bb5',4)[0],.9],[4+2.5,.4,voice(['F'],'D4','Bb5',3)[0],.7],[4+3,.9,voice(['Gm7'],'D4','Bb5',4)[0],.8]],'brass',at,uni=5,det=14,width=.9)
    s.eq(('hp',260),('pk',1800,2,.8)).duck(.3,.12).out(-23.5,room=-10)
    l=g.part('whist'); wm=mel('D6:1 C6:.5 Bb5:.5 >G5:1 r:1 | A5:1 Bb5:.5 C6:.5 >A5:1 F5:1 | G5:.5 A5:.5 Bb5:1 >D6:1.5 C6:.5 | A5:1.5 F#5:.5 >D5:1 r:1')
    wm2=mel('D6:1 C6:.5 Bb5:.5 >G5:1 r:1 | A5:1 Bb5:.5 C6:.5 >F6:1 C6:1 | D6:.5 C6:.5 Bb5:1 >G5:1.5 Bb5:.5 | A5:.5 C6:.5 F#5:.5 A5:.5 >D6:1 r:1')
    l.play(wm,'whistle',10,glide=.1).play(wm2,'whistle',14,glide=.1).play([[e[0],e[1],e[2],e[3]*.9] for e in mel('r:4 | r:2 >G6:1 D6:.5 r:.5 | r:4 | r:1.5 F6:.5 >G6:1.5 r:.5')],'whistle',22,glide=.1).play(mel('r:4 | r:2 >G6:1 D6:.5 r:.5 | r:4 | r:1.5 F6:.5 >G6:1.5 r:.5'),'whistle',26)
    l.fx(sat,1.6).eq(('hp',400)).out(-21,rev=-12,dly=-12)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(.5),.35,4500,500); g.mix+=conv(g.send('rev'),reverb_ir(1.3,.5,.015,8500,350,6)); g.mix+=conv(g.send('room'),reverb_ir(.35,.6,.002,10000,300,7,'plate'))
    return g.master([('ls',90,1.5),('hs',7500,1.5)],4,1.2,ride=[(0,-1.5),(2,-.3),(10,.2),(18,-1.5),(21.9,-1),(22,.7),(30,.7)])

def catalytic():
    g=Song('HANDS OFF MY CATALYTIC',102,30,'E minor',swing=.53,sections=[(0,'intro'),(4,'A'),(12,'B'),(16,'break'),(20,'A2'),(28,'out')])
    KD=dict(d=.3,f=51,top=210,drv=2.6); k=g.part('kick',False); kp='X.....x.x..x.... X.....x.x.x...x.'
    k.hits(kp,'kick',4,12,**KD).hits('X.......X.......','kick',18,2,**KD).hits(kp,'kick',20,10,**KD).fx(sat,1.5).out(-19.5)
    d=g.part('kit',False)
    d.hits('....X.......X...','clap',4,12,.8).hits('....X.......X...','clap',20,10,.9).hits('....x..-....x.-.','snare',4,12,.5,f=230,d=.1).hits('....x..-....x.-.','snare',20,10,.5,f=230,d=.1).hits('....X.......X...','snap',0,4,.7).hits('....X.......X...','snap',16,4,.7)
    d.hits('oooooooorrrrXXXX','snare',19,1,.45,f=280,d=.09).hits('..........x.x.rx','snare',11,1,.4,f=280,d=.09)
    d.hits('..x...x...x...x.','ohat',4,12,.2,.2,choke=1.6).hits('..x...x...x...x.','ohat',20,10,.22,.2,choke=1.6).hits('oo.ooo.ooo.ooo.o','hat',4,12,.16,-.2).hits('oo.ooo.ooo.oro.o','hat',20,10,.18,-.2).hits('o.o.o.o.o.o.o.o.','hat',0,2,.15,-.2).hits('oo.ooo.ooo.oro.o','hat',2,2,.17,-.2).hits('..x..x..x..xx.x.','bongo',2,2,.35,-.5,f=440).hits('oo.ooo.ooo.ooo.o','hat',16,3,.15,-.2)
    d.hits('..x..x..x..x..x.','bongo',12,4,.3,-.5,f=440).hits('..x..x..x..xx.x.','bongo',16,4,.35,-.5,f=440).hits('x..x..x...x..x..','bongo',20,8,.2,.5,f=330).hits('X'+'.'*63,'crash',12,4,.22,.3).hits('X'+'.'*159,'crash',20,10,.28,-.3)
    d.fx(comp,6,3,.01,.08).out(-18.5,room=-14)
    b=g.part('bass')
    b1=mel('E2:.5! r:.25 E2:.25 r:.5 E2:.25? r:.25 G2:.5 >F2:.5 E2:.5 r:.5 | E2:.5! r:.25 E2:.25 r:.5 B2:.5 >D3:.5 B2:.5 A2:.5 G2:.5 | E2:.5! r:.25 E2:.25 r:.5 E2:.25? r:.25 G2:.5 >F2:.5 E2:.5 r:.5 | E2:.5! r:.25 E3:.25 r:.5 >D3:.5 B2:.25 A2:.25 G2:.5 F2:1')
    b2=mel('A2:.5! r:.25 A2:.25 r:.5 A2:.5 G2:.5 A2:.5 C3:.5 B2:.5 | A2:.5! r:.25 A2:.25 r:.5 E2:.5 G2:.5 A2:1 G2:.5 | F2:.5! r:.25 F2:.25 r:.5 F2:.5 C3:.5 F2:1 A2:.5 | B2:.5! r:.25 B2:.25 r:.5 F#2:.5 A2:.5 B2:.5 D#3:.5 F#2:.5')
    for at,m in((4,b1),(8,b1),(12,b2),(20,b1),(24,b1)): b.play(m,'rubber',at,glide=.08,cut=260,fd=.2,gate=.9,pw=.3)
    b.play(mel('E2:2! r:2 | r:3 G2:.5 F2:.5 | E2:2! r:2 | r:1 B2:.5 r:.5 >D3:.5 B2:.5 G2:.5 F2:.5'),'rubber',0,cut=230,glide=.1,fd=.4,vel=.8)
    b.play(b1[:len([e for e in b1 if e[0]<8])],'rubber',28,glide=.08,cut=260,fd=.2,gate=.9,pw=.3).play(mel('E2:3 r:1 | r:2 >F2:1.5 r:.5 | E2:3 r:1 | r:1 G2:1 >F2:2'),'rubber',16,a=.02,fd=.6)
    b.fx(sat,2.8,.1).fx(harm,.85,6).eq(('hp',36),('pk',480,3,.8),('pk',1500,3,.9)).duck(.45,.12).out(-17.8)
    h=g.part('hook')
    h1=mel('B4:.25 r:.25 E5:.5! r:.25 E5:.25 D5:.5 r:.5 B4:.5 G4:.5 A4:.5 | B4:.75 r:.25 G4:.5 F4:.5 >E4:1 r:1 | B4:.25 r:.25 E5:.5! r:.25 E5:.25 D5:.5 r:.5 B4:.5 G4:.5 A4:.5 | B4:.5 D5:.5 >F5:.5 E5:.5 >B4:1 r:1')
    for at in(0,4,8,20,24): h.play(h1,'pluck',at,cut=1300,gate=.85).play(h1,'marimba',at,tr=12,vel=.7)
    h.play(h1[:len([e for e in h1 if e[0]<8])],'pluck',28,cut=1300).fx(sat,1.5).eq(('hp',240),('pk',2200,2.5,.8)).cutauto([(0,1300),(3.7,6000),(4,14000),(28,14000),(29.9,1300),(30,1300)],.25,0).out(-19.8,rev=-15,dly=-11)
    s=g.part('str'); vB=voice(['Am7','Am7','F6','B7'],'C4','A5',4); s.play([[i*4,3.9,vB[i],.7] for i in range(4)],'strings',12)
    vv=voice(['Em7','F','Em7','F'],'B3','G5',3)
    for at in(24,): s.play(sum([rhythm('x_.x_...x_x_....' ,vv[i],at=i,vel=.7) for i in range(4)],[]),'strings',at,a=.02,r=.1)
    s.play([[i*4,3.9,vv[i],.6] for i in range(4)],'strings',16).eq(('hp',300)).duck(.25,.15).out(-24.5,rev=-11)
    l=g.part('lead'); lm=mel('C5:1 E5:.5 A5:.5 >G5:1 E5:1 | D5:.5 E5:.5 >C5:1 A4:1.5 r:.5 | A4:.5 C5:.5 >F5:1 E5:1 C5:1 | D#5:1.5 F#5:.5 >B5:1.5 r:.5')
    l.play(lm,'worm',12,glide=.09).play(mel('r:3 >B5:.5 r:.5 | r:4 | r:3 >E6:.5 D6:.5 | r:3 >B5:1')+[],'worm',20,glide=.12).play(mel('r:3 >B5:.5 r:.5 | r:2.5 B5:.5 >E6:.5 r:.5 | r:3 >E6:.5 D6:.5 | r:2 >F6:1 E6:1'),'worm',24,glide=.12)
    l.play(mel('E5:1 r:.5 G5:.5 >F5:1 E5:1 | r:4 | E5:1 r:.5 G5:.5 >B5:1 A5:.5 G5:.5 | >F5:2 >E5:1.5 r:.5'),'worm',16,vel=.8).fx(sat,1.5).out(-20.5,rev=-12,dly=-11)
    w=g.part('pea',False); w.hits('x.x.X...........','whistle',3,1,.5,.3,d=.16).hits('........x.x.X...','whistle',19,1,.5,-.3,d=.16).hits('....x.x.X.......','whistle',27,1,.5,.3,d=.16).out(-28,rev=-9)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(.75),.38,4200,450); g.mix+=conv(g.send('rev'),reverb_ir(1.2,.5,.015,9000,350,8)); g.mix+=conv(g.send('room'),reverb_ir(.3,.6,.002,10000,300,9,'plate'))
    return g.master([('ls',90,1.5),('hs',7500,1.5)],4,1.2,ride=[(0,-1.5),(3.9,-1.5),(4,-.2),(12,.4),(16,-1.5),(19.9,-.5),(20,.7),(30,.5)])

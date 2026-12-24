from radio import *
def riser(g,a,b,seed=3,lo=400,hi=9000,up=True):
    """noise sweep between two bars"""
    x=np.zeros((2,g.N),F4); s0=int(g.sec(a*g.bpb)*SR); s1=int(g.sec(b*g.bpb)*SR); n=s1-s0; r=np.random.default_rng(seed); u=np.arange(n)/n; u=u if up else 1-u
    e=(u**2.2 if up else u**3); x[:,s0:s1]=r.standard_normal((2,n))*e*np.minimum(1,(n-np.arange(n))/600)*np.minimum(1,np.arange(n)/600)
    fc=np.full(g.N,lo,F4); fc[s0:s1]=lo*(hi/lo)**u; return sweep(x,fc,.55,1)
def sweat():
    g=Song('SWEAT EQUITY',124,40,'C minor',swing=.53,sections=[(0,'intro'),(8,'A'),(16,'B'),(24,'break'),(32,'B2')])
    ch=['Cm9','Fm9','Abmaj9','G7#5']; v=voice(ch,'Eb3','D5',4,rootless=True)
    k=g.part('kick',False); KD=dict(d=.25,f=52,top=180,drv=2.4,click=1.1)
    k.hits('X...X...X...X...','kick',0,24,velh=.03,hum=.001,**KD).hits('X...X...X...X...','kick',32,8,velh=.03,hum=.001,**KD).hits('X...............'*3+'................','kick',24,4,**KD).eq(('hp',36)).fx(sat,1.5).out(-18.8)
    d=g.part('kit',False)
    d.hits('....X.......X...','clap',4,20,.75).hits('....X.......X...','clap',32,8,.85).hits('....x.......x...','snare',8,16,.35,f=200,d=.13).hits('....x.......x...','snare',32,8,.35,f=200,d=.13)
    d.hits('..X...X...X...X.','ohat',2,22,.30,.12,choke=1.7).hits('..X...X...X...X.','ohat',32,8,.33,.12,choke=1.7).hits('xo.ox-.oxo.ox-.o','hat',4,20,.17,-.2).hits('xo.ox-.oxo.ox-oo','hat',32,8,.19,-.2).hits('o.x.o.x.o.x.o.x.','shaker',8,16,.17,.45).hits('oxoxoxoxoxoxoxox','shaker',28,12,.14,.45)
    d.hits('x..x..x...x..x..','conga',16,8,.26,-.4,f=233).hits('..x..x..x..x..xx','conga',16,8,.2,-.55,f=175,mode='slap').hits('x..x..x...x..x..','conga',32,8,.26,-.4,f=233)
    d.hits('....o.......o...'*2+'....o...o...o.o.'+'x.x.x.x.xxxxXXXX','snare',28,4,.5,f=210,d=.12).hits('............xxXX','tom',15,1,.5,f=130).hits('x..x..x...x..x..','conga',4,4,.24,-.4,f=233).hits('oxoxoxoxoxoxoxox','shaker',24,4,.17,.45).hits('..x..x..x..x..xx','conga',24,4,.2,-.4,f=233).hits('X'+'.'*127,'crash',8,16,.3,.3).hits('X'+'.'*127,'crash',32,8,.36,-.3).hits('X'+'.'*63,'crash',24,4,.3,.2)
    d.fx(comp,5,3,.012,.09).eq(('hp',150)).out(-19,room=-15)
    b=g.part('bass')
    def dis(r,ap,var): # octave disco line with a walk into the next chord
        r=nn(r); o=r+12
        L=[[0,.45,r,.95],[.5,.22,o,.7],[.75,.2,o,.5],[1.25,.22,r,.6],[1.5,.4,o,.85],[2,.45,r,.85],[2.5,.22,o,.75],[2.75,.2,r+7,.55]]
        return L+([[3,.22,r+10,.7],[3.25,.2,o,.5],[3.5,.45,nn(ap),.8]] if not var else [[3,.3,o,.8],[3.5,.22,r+7,.7],[3.75,.22,nn(ap),.75]])
    rs=['C2','F2','Ab1','G1']; ap=['Eb2','G2','Bb1','B1']
    for at in(8,12,16,20,32,36):
        for i in range(4): b.play(dis(rs[i],ap[i],(at//4+i)%2),'discobass',at+i,gate=.85)
    b.play([[i*4,3.95,nn(rs[i]),.42] for i in range(4)],'discobass',24,cut=300,d=4,gate=1).play([[i*4+j*.5,.4,nn(rs[i])+(12 if j%2 else 0),.6+.04*i] for i in range(4) for j in range(8)],'discobass',28)
    b.fx(comp,7,4,.008,.1).fx(sat,2).fx(harm,.55).eq(('hp',38),('pk',900,2.5,.9)).duck(.5,.13).out(-17.6)
    s=g.part('stab'); pt=['..x..x....x..x..','..x..x..x...x-..','x..x..x...x..x..','..x..x....xx.x..']
    for at in(0,4,8,12,16,20,32,36): s.play(sum([rhythm(pt[i],v[i],at=i,vel=.8) for i in range(4)],[]),'stab',at,gate=1.1)
    s.play([[i*4,3.9,v[i],.7] for i in range(4)],'stab',28,s=.8,fs=.6)
    s.fx(sat,1.5).cutauto([(0,320),(7.7,3200),(8,1500),(16,2600),(24,2200),(28,350),(31.8,7000),(32,3800),(39.5,4200),(40,320)],.42).eq(('hp',170)).fx(phaser,.12,400,3500,.35,.6).duck(.72,.24).out(-20.5,rev=-14,dly=-15)
    e=g.part('keys'); 
    e.play([[i*4+q,d_,v[i],w] for i in range(4) for q,d_,w in((0,1.4,.8),(1.5,.9,.6),(2.5,1.4,.7))],'ep',24,strum=.012).play([[i*4+q,d_,v[i],w] for i in range(4) for q,d_,w in((0,1.4,.8),(1.5,.9,.6),(2.5,1.4,.7))],'ep',28,strum=.012)
    e.fx(chorus,.6,2,8,.45).eq(('hp',200),('pk',1800,4,.7),('hs',4500,5)).out(-22,rev=-11)
    t=g.part('strings')
    m1=mel('G5:1.5 Eb5:.5 F5:.5 G5:1.5 | Ab5:1.5 G5:.5 F5:1 C5:1 | Eb5:1.5 C5:.5 Eb5:.5 G5:1.5 | F5:1 Eb5:1 D5:1 B4:1'); m2=mel('G5:1.5 Eb5:.5 F5:.5 G5:1.5 | Ab5:1.5 Bb5:.5 C6:2 | Bb5:1 Ab5:1 G5:1 Eb5:1 | D5:3 r:1')
    for at in(16,32): t.play(m1,'strings',at,gate=1.02).play(m2,'strings',at+4,gate=1.02).play(m1,'strings',at,tr=12,vel=.42,gate=1.02).play(m2,'strings',at+4,tr=12,vel=.42,gate=1.02)
    t.play(mel('C5+G5:4 | C5+Ab5:4 | C5+Eb5:2 D5+G5:2 | B4+F5:3 r:1'),'strings',28,a=.3,vel=.8); # stabs that answer the tune
    t.play(mel('r:4 | r:3 C6:.25 r:.25 C6:.25 r:.25 | r:4 | r:3 G5:.25 A5:.25 B5:.25 D6:.25'),'strings',20,gate=.8)
    t.play(mel('r:4 | r:2 G5:.5 F5:.5 Eb5:.5 C5:.5'),'strings',6,gate=.85,vel=.8)
    t.eq(('hp',330),('pk',2800,2.5,.7)).fx(chorus,.8,1.5,8,.35).duck(.25,.16).out(-20.2,rev=-11)
    gl=g.part('sparkle'); gl.play([[i*4+j*.5,.5,v[i][[3,1,2,0,3,2,1,2][j]]+24-(12 if j%2 else 0),.7 if j%3==0 else .45] for i in range(4) for j in range(8)],'glock',24).out(-25,rev=-9,dly=-9)
    l=g.part('lead'); r1=mel('r:.5 G4:.25 r:.25 Bb4:.25 C5:.75 r:2 | r:.5 Ab4:.25 r:.25 C5:.25 Eb5:.75 >F5:.5 Eb5:.5 r:1 | r:.5 G4:.25 r:.25 Bb4:.25 C5:.75 r:2 | r:.5 B4:.5 D5:.5 Eb5:.5 >D5:.5 B4:.5 r:1')
    l.play(r1,'lead',8).play(r1,'lead',12).play(r1,'lead',36,vel=.7).play(r1,'lead',32,vel=.7).fx(phaser,.2,500,3000,.5,.9).fx(sat,1.6).eq(('pk',1500,3,.7)).out(-19.6,dly=-11,rev=-15)
    w=g.part('sweep',False); w.b=riser(g,28,32)+riser(g,6,8,5)*.6+riser(g,32,34,7,300,7000,False)*.6; w.out(-29,rev=-10)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(.5),.42,4000,500); g.mix+=conv(g.send('rev'),reverb_ir(1.7,.5,.018,9000,350,11)); g.mix+=conv(g.send('room'),reverb_ir(.4,.6,.003,10000,300,12,'plate'))
    return g.master([('hs',8000,1.5)],4,1.0,ride=[(0,-1),(8,-.4),(16,.3),(24,-1.5),(31.9,-.5),(32,.8),(40,.8)])

def cardio():
    g=Song('BACK ROOM CARDIO',122,40,'A minor',swing=.555,sections=[(0,'intro'),(4,'A'),(12,'B'),(20,'break'),(24,'A2'),(32,'B2')])
    A=['Fmaj7','G6','Em7','Am9']; B=['Dm9','Em7','Fmaj7','E7#9']; vA=voice(A,'E3','D5',4); vB=voice(B,'E3','D5',4,start=vA[-1])
    k=g.part('kick',False); KD=dict(d=.27,f=54,top=200,drv=2.6,click=1.2)
    k.hits('X...X...X...X...','kick',2,18,velh=.03,hum=.001,**KD).hits('X...X...X...X...','kick',24,16,velh=.03,hum=.001,**KD).eq(('hp',36)).fx(sat,1.5).out(-18.8)
    d=g.part('kit',False)
    for a,n in((4,16),(24,16)): d.hits('....X..-....X.-.','snare',a,n,.55,f=215,d=.13).hits('....X.......X...','clap',a,n,.55).hits('..X...X...X...X.','ohat',a,n,.30,.15,choke=1.6).hits('x-.xo.xox-.xo.xo','hat',a,n,.17,-.15).hits('....x.......x...','tamb',a,n,.26,.4)
    d.hits('..o...o...o...o.','ohat',0,4,.2,.15,choke=1.6).hits('....X.......X...','snap',20,4,.6).hits('x..x..x.x..x.x..','bongo',20,4,.4,-.4,f=420).hits('x..x..x.x..x.x..','bongo',12,8,.24,-.4,f=420).hits('..x..x....x..x..','cowbell',32,8,.13,.45,f=640).hits('..x.x.x...x.x.xx','bongo',0,4,.35,-.4,f=420)
    d.hits('........x.x.xxxX','snare',3,1,.5,f=215,d=.13).hits('........x.xxxxXX','snare',23,1,.5,f=215,d=.13).hits('..........x.x.xX','tom',31,1,.5,f=140).hits('............f.xX','snare',39,1,.45,f=215,d=.13)
    for a in(4,12,24,32): d.hits('X...............','crash',a,1,.32,.3)
    d.fx(comp,5,3,.012,.09).eq(('hp',150)).out(-19,room=-14)
    b=g.part('bass')
    bA=mel('F2:.5! r:.25 F2:.25? F3:.25 r:.25 E3:.25 F3:.25? r:.5 C3:.25 C3:.25? D3:.5 F2:.5 | G2:.5! r:.25 G2:.25? G3:.25 r:.25 F3:.25 G3:.25? r:.5 D3:.25 D3:.25? B2:.5 G2:.5 | E2:.5! r:.25 E2:.25? E3:.25 r:.25 D3:.25 E3:.25? r:.5 B2:.25 B2:.25? D3:.5 E2:.5 | A2:.5! r:.25 A2:.25? A3:.25 r:.25 G3:.25 A3:.25? r:.5 E3:.25 E3:.25? G3:.25 E3:.25 A2:.5')
    bB=mel('D2:.5! r:.5 D3:.25 r:.25 C3:.25 D3:.25? A2:.5 D3:.5 r:.25 D3:.25? E2:.5 | E2:.5! r:.5 E3:.25 r:.25 D3:.25 E3:.25? B2:.5 E3:.5 r:.25 E3:.25? E2:.5 | F2:.5! r:.5 F3:.25 r:.25 E3:.25 F3:.25? C3:.5 F3:.5 r:.25 F3:.25? F2:.5 | E2:.5! r:.5 E3:.25 r:.25 D3:.25 E3:.25? B2:.5 G#2:.5 E2:.25 G#2:.25? B2:.5')
    for at,m in((4,bA),(8,bA),(12,bB),(16,bB),(24,bA),(28,bA),(32,bB),(36,bB)): b.play(m,'funkbass',at,gate=.85)
    b.play(mel('F2:3 r:1 | G2:3 r:1 | E2:3 r:1 | A2:2 r:.5 G2:.5 E2:.5 E2:.5'),'funkbass',20,cut=200,fd=.4,vel=.6)
    b.fx(comp,7,4,.008,.1).fx(sat,2).fx(harm,.6).eq(('hp',38),('pk',1000,3,.8)).duck(.45,.12).out(-17.8)
    p=g.part('piano')
    pp=['x..x..x...x..x..','x..x..x..x..x...']
    for at,v in((0,vA),(4,vA),(8,vA),(12,vB),(16,vB),(24,vA),(28,vA),(32,vB),(36,vB)):
        for i in range(4): p.play(rhythm(pp[i%2],v[i],vel=.85),'dx',at+i,gate=1.3)
    p.play([[i*4,3.9,vA[i],.7] for i in range(4)],'dx',20,su=[.5,0,.4],id=[2,.1,2])
    p.eq(('hp',190),('pk',2500,3,.7),('hs',6000,3)).cutauto([(0,500),(3.6,2500),(4,9000),(20,9000),(20.1,1200),(23.8,9000),(40,9000)],.15).fx(chorus,.5,1.2,6,.3).duck(.55,.2).out(-20.8,rev=-14)
    u=g.part('guitar') # muted sixteenths through a slow wah
    sc=['-.x-..x--.x-.x-.','-.x-.-x--.xx.-x.']
    for at,v in((8,vA),(12,vB),(16,vB),(24,vA),(28,vA),(32,vB),(36,vB)):
        for i in range(4): u.play(rhythm(sc[i%2],[q+12 for q in v[i][1:]],vel=.8),'funk',at+i,gate=.62,strum=.004)
    u.fx(sat,1.6).eq(('hp',420)); u.fx(sweep,(900*(2600/900)**(.5+.5*lfo(g.N,g.bpm/60/8))).astype(F4),.35,1,0.); u.b=np.array([u.b[0]*.55,u.b[1]*1.3],F4); u.fx(chorus,.5,1,6,.25).out(-25,room=-12)
    h=g.part('hook')
    hA=mel('E5:.5! r:.25 E5:.25 D5:.5 C5:.5 >E5:1 r:1 | D5:.5! r:.25 D5:.25 C5:.5 B4:.5 >D5:1 G4:1 | B4:.5! r:.25 B4:.25 D5:.5 E5:.5 >G5:1 E5:1 | C5:.5 B4:.5 A4:1 r:2'); hA2=mel('E5:.5! r:.25 E5:.25 D5:.5 C5:.5 >E5:1 r:1 | D5:.5! r:.25 D5:.25 C5:.5 B4:.5 >D5:1 G5:1 | B5:.5! r:.25 B5:.25 A5:.5 G5:.5 >E5:1 D5:1 | E5:.5 G5:.5 A5:1 r:2')
    h.play(hA,'lead',4,cut=1500,fenv=2).play(hA2,'lead',8,cut=1500,fenv=2).play(hA,'lead',24,cut=1500,fenv=2).play(hA2,'lead',28,cut=1500,fenv=2).play(hA,'glock',24,tr=12,vel=.7).play(hA2,'glock',28,tr=12,vel=.7).play([e for e in hA if e[0]<8],'glock',20,tr=12,vel=.9)
    h.fx(sat,1.6).out(-20,rev=-14,dly=-12)
    t=g.part('strings'); tB=mel('A5:2 F5:1 E5:1 | G5:2 E5:1 B4:1 | C5:1 E5:1 A5:1.5 G5:.5 | G#5:1.5 B5:.5 D6:1 B5:1'); tB2=mel('A5:2 F5:1 A5:1 | B5:2 G5:1 E5:1 | A5:1 C6:1 E6:1.5 D6:.5 | B5:1.5 G#5:.5 E5:1 r:1')
    for at in(12,32): t.play(tB,'strings',at,gate=1.02).play(tB2,'strings',at+4,gate=1.02).play(tB,'strings',at,tr=-12,vel=.5).play(tB2,'strings',at+4,tr=-12,vel=.5)
    t.play([[i*4,4,[q+12 for q in vA[i][-2:]],.6] for i in range(4)],'strings',20,a=.4).eq(('hp',300),('pk',2800,2.5,.7)).duck(.25,.15).out(-20.8,rev=-11)
    c=g.part('brass'); 
    for at in(12,16,32,36): c.play(mel('r:3.5 D5+A5:.5 | r:4 | r:3.5 E5+A5+C6:.5 | r:2 D5+G#5+B5:.25 r:.25 D5+G#5+B5:.5 r:1'),'brass',at,gate=.8)
    c.eq(('hp',300)).out(-24.5,rev=-13,room=-12)
    w=g.part('sweep',False); w.b=riser(g,22,24)+riser(g,2,4,5)*.6+riser(g,24,25.5,7,300,7000,False)*.5; w.out(-30,rev=-10)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(.5),.38,4200,500); g.mix+=conv(g.send('rev'),reverb_ir(1.5,.5,.018,9500,350,13)); g.mix+=conv(g.send('room'),reverb_ir(.4,.6,.003,10000,300,14,'plate'))
    return g.master([('hs',8000,1.5)],4,1.0,ride=[(0,-1),(4,-.4),(12,.3),(20,-1.5),(23.9,-.5),(24,.4),(32,.8),(40,.8)])

def trem(ev,div=.25,minlen=1.): # double-picked tremolo on the long notes
    o=[]
    for e in ev:
        if e[1]<minlen: o.append(e); continue
        n=int(round(e[1]/div)); o+=[[e[0]+i*div,div,e[2],e[3]*(1 if i==0 else .72+.1*(i%2))]+([e[4]] if i==0 and len(e)>4 else []) for i in range(n)]
    return o
def shark():
    g=Song('SHARK IN A CROP TOP',168,52,'E minor',sections=[(0,'intro'),(4,'A'),(20,'B'),(28,'break'),(36,'A2'),(48,'out')])
    k=g.part('kick',False); d=g.part('kit',False); KD=dict(d=.2,f=62,top=170,drv=2,click=1.1,scoop=1)
    k.hits('X.......X.x.....','kick',0,28,**KD).hits('X...x...X...x...','kick',28,8,**KD).hits('X.......X.x.....','kick',36,16,**KD).fx(sat,1.4).out(-20.5,room=-14)
    sn='....X.x.....X...'; SD=dict(f=205,d=.16,wire=.85,drv=1.8); fill='X.xxX.xxX.xxXXXX'; 
    d.hits(sn*7+'....X.x.X.X.XXXX','snare',4,24,.8,.05,**SD).hits(sn*7+'....X.x.X.X.XXXX','snare',36,8,.8,.05,**SD).hits(sn*7+'X.XXX.XXX.X.XXXX','snare',44,8,.8,.05,**SD)
    d.hits(sn*3+'xxxxXXXXxxxxXXXX','snare',0,4,.8,.05,**SD)
    d.hits('x.o.x.o.x.o.x.o.','ride',4,24,.26,.35).hits('x.o.x.o.x.o.x.o.','ride',36,16,.26,.35).hits('x.o.x.o.x.o.x.o.','bellride',20,8,.13,.35).hits('X.x.x.X.x.x.X.x.','tom',28,8,.6,-.3,f=98).hits('....X.....X.....','tom',28,8,.55,.35,f=150).hits('..............XX','tom',28,8,.55,.1,f=200).hits('....x.......x...','rim',28,8,.5)
    for a in(4,12,20,36,44): d.hits('X...............','crash',a,1,.4,-.35)
    d.hits('xxxxxxxxXXXXXXXX','snare',35,1,.7,**SD).fx(comp,8,4,.006,.08).fx(sat,1.6).eq(('hp',120),('pk',420,-2,1)).out(-18.6,room=-9)
    A=['Em','Em','C','C','Am','Am','B7','B7']; B=['G','G','D','D','C','C','B7','B7']; R={'Em':'E2','C':'C2','Am':'A1','B7':'B1','G':'G1','D':'D2'}
    b=g.part('bass')
    def walk(c,i): r=nn(R[c]); t=4 if c not in('Em','Am') else 3; q=[r,r,r+7,r+7,r+12,r+7,r+t,r+7] if i%2==0 else [r,r,r+12,r+7,r+t,r+7,r,r-1 if c!='B7' else r+7]; return [[j*.5,.5,q[j],.85 if j%2==0 else .66] for j in range(8)]
    def gal(at,ch): 
        for i,c in enumerate(ch): b.play(walk(c,i),'pickbass',at+i,gate=.9)
    for at in(4,12,36): gal(at,A)
    gal(20,B); gal(44,A[4:]+A[:0]+['Em','Em','B7','Em']); gal(0,['Em','Em','B7','B7'])
    b.play(sum([[[i*4+j*.5,.5,nn('E2')+(q if i%4!=3 else q2),.8 if j%3==0 else .6] for j,(q,q2) in enumerate(zip([0,0,7,0,0,8,0,7],[0,3,5,6,7,6,5,3]))] for i in range(8)],[]),'pickbass',28,gate=.8,vel=.75)
    b.fx(comp,8,4,.008,.1).fx(sat,2.4).fx(harm,.5).eq(('hp',45),('pk',1100,4,.8),('lp',5000)).out(-18.8)
    r=g.part('rhythm'); VC=dict(zip(A+B,voice(A+B,'G3','E5',4)))
    def chop(at,ch,pat='..x...x...x..xx.',vel=.8): 
        for i,c in enumerate(ch): r.play(rhythm(pat,VC[c],vel=vel),'clean',at+i,gate=.8,strum=.006,relt=.05)
    chop(4,A);chop(12,A);chop(36,A);chop(44,A[4:]+['Em','Em','B7','Em']); chop(20,B,'x...x.x...x.x.x.',.85); r.play(sum([rhythm('X_______________',VC[c],at=i) for i,c in enumerate(['Em','Em','B7','B7'])],[]),'clean',0,strum=.018)
    r.fx(sat,2.2).eq(('hp',230),('pk',2600,3,.8),('lp',7500)); tr=(.72+.28*np.tanh(3*lfo(g.N,g.bpm/60*2/1.5))).astype(F4); r.b*=tr; r.b=np.array([r.b[0]*1.25,r.b[1]*.6],F4); r.out(-23.5,rev=-10,room=-18)
    l=g.part('lead')
    m1=mel('E4:1 G4:.5 F#4:.5 E4:1 B3:1 | E4:1 G4:.5 A4:.5 B4:2 | C5:1.5 B4:.5 A4:1 G4:1 | E4:1 G4:1 >C5:2 | A4:1 C5:.5 B4:.5 A4:1 E4:1 | A4:.5 B4:.5 C5:1 >E5:2 | D#5:1.5 C5:.5 B4:1 A4:1 | B4:3 r:1')
    m1b=m1[:-6]+[[a+24 if 0 else a,*z] for a,*z in mel('r:4|r:4|r:4|r:4|r:4|r:4| D#5:1 F#5:1 A5:1 C6:.5 B5:.5 | >E6:3 r:1')]
    m1=[e for e in m1]; m1b=[e for e in m1 if e[0]<24]+[e for e in mel('r:4|r:4|r:4|r:4|r:4|r:4|D#5:1 F#5:1 A5:1 C6:.5 A5:.5 | >B5:3 r:1')]
    mB=mel('D5:1.5 B4:.5 G4:1 B4:1 | D5:1 E5:.5 D5:.5 B4:2 | A4:1.5 F#4:.5 D4:1 F#4:1 | A4:1 B4:.5 A4:.5 F#4:2 | G4:1 C5:1 >E5:1.5 D5:.5 | C5:1 B4:1 G4:2 | F#4:1 A4:1 B4:1 >D#5:1 | F#5:3 r:1')
    mO=mel('A4:1 C5:.5 B4:.5 A4:1 E4:1 | A4:.5 B4:.5 C5:1 >E5:2 | D#5:1.5 C5:.5 B4:1 A4:1 | B4:2 A4:.5 G4:.5 F#4:.5 D#4:.5 | E4:1 G4:.5 F#4:.5 E4:1 B3:1 | E4:1 G4:.5 A4:.5 B4:2 | D#5:.5 C5:.5 B4:.5 A4:.5 G4:.5 F#4:.5 D#4:.5 F#4:.5 | E4:1 E3:3')
    LK=dict(vibd=9,gate=1.0,hum=.004)
    l.play(trem(m1,.25,2),'surf',4,**LK).play(trem(m1b,.25,2),'surf',12,**LK).play(trem(mB,.25,1.5),'surf',20,**LK).play(trem(m1,.25,1),'surf',36,**LK).play(trem(mO,.25,2),'surf',44,**LK)
    l.play([[0,4,nn('E3'),1.,nn('E5')],[4,3,nn('B3'),.9,nn('B4')]],'surf',0,glide=.5).play(trem(mel('B3:.5 C4:.5 D#4:.5 F#4:.5 A4:.5 B4:.5 C5:.5 D#5:.5'),.25,.5),'surf',3)
    l.play(trem(mel('E4:4 | F4:2 E4:2 | E4:4 | G4:1 F4:1 E4:1 D#4:1 | E4:4 | F4:2 G4:2 | B4:4 | B4:1 C5:1 B4:1 A4:1'),.25,1),'surf',28,vel=.8)
    l.play([[a,d_,n+12 if n<76 else n,v*.5] for a,d_,n,v,*_ in trem(m1,.25,1)],'surf',36,**LK)
    l.fx(sat,2.2,.15).eq(('hp',200),('pk',750,3,.8),('pk',3000,-3.5,.7)).fx(conv,cab_ir('surf')).out(-18.2,rev=-9)
    o=g.part('organ'); VO=dict(zip(A+B,voice(A+B,'G4','C6',3)))
    for i,c in enumerate(B): o.play(rhythm('x.x.x.x.x.x.x.x.',VO[c],vel=.6),'combo',20+i,gate=.5)
    for at,ch in((28,['Em','F','Em','B7','Em','F','Em','B7']),(12,A),(44,A[4:]+['Em','Em','B7','Em'])):
        VL=dict(zip(ch,voice([c.replace('B7','B') for c in ch],'E3','C#4',3))); [o.play([[0,3.8,VL[c],.6]],'combo',at+i) for i,c in enumerate(ch)]
    o.eq(('hp',250),('pk',1500,3,.7),('lp',5000)).out(-26,rev=-12)
    sp=conv(g.send('rev'),spring_ir()); g.mix+=flt(sp,[('lp',2600),('pk',900,2,.7)]); g.mix+=conv(g.send('room'),reverb_ir(.6,.55,.006,9000,180,15,'plate',.6))
    return g.master([('pk',350,-1,.8),('hs',7000,1)],4,1.3,ride=[(0,-1),(4,-.4),(20,.3),(28,-2),(35.5,-.3),(36,.8),(52,.8)])

def landlord():
    g=Song("LANDLORD'S IN MY SHOWER",184,56,'A minor',sections=[(0,'riff'),(8,'verse'),(16,'chorus'),(24,'riff'),(32,'break'),(40,'chorus'),(48,'solo')])
    k=g.part('kick',False); d=g.part('kit',False); KD=dict(d=.18,f=60,top=190,drv=2.4,click=1.4,scoop=2); SD=dict(f=192,d=.17,wire=.9,drv=2.2)
    k.hits('X.....x.X.x.....','kick',0,32,**KD).hits('X.......X.......','kick',32,8,**KD).hits('X.x...x.X.x.....','kick',40,16,**KD).fx(sat,1.6).out(-20,room=-13)
    f='....X.......X...'; fl='X.XXX.XXXXXXXXXX'
    d.hits(f*7+fl,'snare',0,32,.85,.04,**SD).hits('........X.......'*7+'xxxxxxxxXXXXXXXX','snare',32,8,.8,.04,**SD).hits(f*7+fl,'snare',40,16,.85,.04,**SD)
    for a,n,kd,gn in((0,8,'crash',.2),(8,8,'ohat',.32),(16,8,'crash',.24),(24,8,'crash',.2),(40,8,'crash',.24),(48,8,'ride',.34)): d.hits('X...x...X...x...' if kd=='crash' else 'x.x.x.x.x.x.x.x.',kd,a,n,gn,.35,choke=4 if kd!='ohat' else 1.8)
    d.hits('X.x.X.x.X.x.X.x.','tom',32,8,.55,-.35,f=92).hits('..............XX','tom',32,8,.5,.3,f=140).hits('....X.......X...','clap',32,8,.45,-.2)
    d.fx(comp,9,5,.005,.07).fx(sat,2).eq(('hp',110),('pk',450,-2,1)).out(-18.2,room=-8)
    r1='A2:.5! A2:.5 r:.5 C3:1! A2:.5 D3:1! | C3:.5! A2:.5 r:.5 G2:1! G2:.5 G#2:1!'; r2='A2:.5! A2:.5 r:.5 C3:1! A2:.5 D3:1! | E3:.5! D3:.5 r:.5 C3:1! B2:.5 G2:.5 G#2:.5'
    riff=mel(r1+' | '+r2,vel=.8); vr=[('A2',2),('D3',1),('A2',1),('A2',2),('G2',1),('E2',1)]; cr=['F2','C3','G2','A2','F2','C3','E2','E2']
    def verse(): 
        ev=[];t=0
        for r,n in vr:
            for i in range(n*8): ev.append([t+i*.5,.5,nn(r),1. if i%8 in(0,3,6) else .7])
            t+=n*4
        return ev
    def chor():
        ev=[]
        for i,r in enumerate(cr):
            for p,q in((0,1.5),(1.5,1.),(2.5,.5),(3,1.)): ev.append([i*4+p,q,nn(r),.95 if p==0 else .8])
        return ev
    for nm,pan,sd in(('gtrL',-1,1),('gtrR',1,2)):
        a=g.part(nm); pw=lambda ev:[[t,q,[n,n+7,n+12],v] for t,q,n,v,*_ in ev]
        a.b+=0; a.k=sd*500
        for at in(0,4,24,28,48,52): a.play(pw(riff),'dist',at,strum=.005,gate=.95,hum=.007)
        a.play([[t,q,[n,n+7],v] for t,q,n,v in verse()],'chug',8,strum=.003,gate=.9,hum=.006)
        for at in(16,40): a.play(pw(chor()),'dist',at,strum=.008,gate=1,hum=.007)
        if sd==1: a.play([[t,q,[n,n+7],v*.8] for t,q,n,v,*_ in riff],'mute',32).play([[t,q,[n,n+7],v*.8] for t,q,n,v,*_ in riff],'mute',36)
        y=amp(a.b[0]+a.b[1],14 if sd==1 else 10,.25 if sd==1 else .35,[('pk',650 if sd==1 else 900,2.5,.8)]); a.b=conv(np.array([y,y],F4),cab_ir('brit',5+sd)); a.b=np.array([a.b[0]*(1 if sd==1 else .22),a.b[1]*(.22 if sd==1 else 1)],F4)
        a.eq(('hp',105),('pk',1300,-2,.8)).auto([(0,0),(15.9,0),(16,-1.5),(23.9,-1.5),(24,0),(39.9,0),(40,-1.5),(56,-1.5)]).out(-21.3,room=-15)
    b=g.part('bass')
    for at in(0,4,24,28,32,36,48,52): b.play([[t,q,n-12 if n>=nn('E2')+12-0 else n-12,v] for t,q,n,v,*_ in riff],'pickbass',at,gate=.92)
    b.play([[t,q,n-12 if n>nn('F2') else n,v] for t,q,n,v in verse()],'pickbass',8,gate=.92)
    for at in(16,40): b.play([[i*4+j*.5,.5,nn(r)-(12 if nn(r)>nn('F2') else 0),.9 if j%2==0 else .7] for i,r in enumerate(cr) for j in range(8)],'pickbass',at,gate=.92)
    b.fx(comp,9,5,.006,.1).fx(sat,3.5,.2).fx(harm,.5,6).eq(('hp',42),('pk',900,3,.8),('lp',4500)).out(-18.6)
    l=g.part('lead'); mc=mel('C5:1.5 A4:.5 C5:1 D5:1 | >E5:2.5 D5:.5 C5:1 | D5:1.5 B4:.5 G4:1 B4:1 | A4:3 r:1 | C5:1.5 A4:.5 C5:1 F5:1 | >G5:2.5 F5:.5 E5:1 | E5:1 B4:1 G#4:1 B4:1 | >E5:3 r:1')
    ms=mel('>E5:1.5 D5:.5 C5:.5 A4:.5 r:.5 A4:.5 | C5:.5 D5:.5 >E5:1 G5:.5 E5:.5 D5:1 | A5:.5 G5:.5 E5:.5 A5:.5 G5:.5 E5:.5 D5:.5 C5:.5 | >E5:2.5 r:.5 G5:.5 G#5:.5 | >A5:1.5 G5:.5 E5:.5 D5:.5 r:.5 C5:.5 | D5:.5 E5:.5 G5:.5 A5:.5 >C6:2 | B5:.5 A5:.5 G5:.5 E5:.5 G5:.5 E5:.5 D5:.5 C5:.5 | >A4:2 r:.5 G4:.5 G#4:1')
    for at in(16,40): l.play(mc,'dist',at,vibd=22,glide=.06,gate=1.02).play([[a_,q,n+12,v*.6] for a_,q,n,v,*_ in mc],'dist',at) if at==40 else l.play(mc,'dist',at,vibd=22,glide=.06,gate=1.02)
    l.play(ms,'dist',48,vibd=28,glide=.09,gate=1.02)
    y=amp(l.b[0]+l.b[1],16,.3,[('pk',1300,4,.7)],2); l.b=conv(np.array([y,y],F4),cab_ir('brit',9)); l.fx(chorus,.7,.8,6,.2).out(-17.4,rev=-14,dly=-15)
    o=g.part('organ'); mv=mel('A4:.5 C5:.5 A4:.5 D5:1 C5:.5 A4:1 | r:.5 A4:.5 C5:.5 E5:1 D5:.5 C5:1 | D5:.5 F#5:.5 A5:1 F#5:.5 D5:.5 C5:.5 D5:.5 | E5:1.5 C5:.5 A4:1 r:1 | A4:.5 C5:.5 A4:.5 D5:1 C5:.5 A4:1 | r:.5 A4:.5 C5:.5 E5:1 G5:.5 E5:1 | D5:.5 B4:.5 G4:1 B4:.5 D5:.5 G5:1 | G#5:1 E5:1 B4:1 G#4:1')
    o.play(mv,'combo',8).play([[a_,q,n+12,v*.8] for a_,q,n,v,*_ in mv],'combo',8).play(sum([[[i*4+p,.45,[69,76,79 if i%2 else 81],.8] for p in(0,1.5,3)] for i in range(8)],[]),'combo',32).play(mel('A5:1.5 G5:.5 E5:1 D5:1 | C5:1 D5:.5 C5:.5 A4:2 | A5:1.5 G5:.5 E5:1 G5:1 | >E5:4'),'combo',36)
    for at in(16,40): o.play([[i*4,3.9,[x_ for x_ in v],.6] for i,v in enumerate(voice(['F','C','G','A5','F','C','E','E'],'A4','B5',2))],'combo',at,vel=.7)
    o.fx(sat,2.2).eq(('hp',350),('pk',1800,2,.8)).auto([(0,0),(15.9,0),(16,-7),(23.9,-7),(24,0),(39.9,0),(40,-7),(47.9,-7),(48,0),(56,0)]).out(-20.5,rev=-13,room=-12)
    g.mix+=echo(g.send('dly'),g.sec(1),g.sec(1.5),.3,3000,400); g.mix+=conv(flt(g.send('rev'),[('lp',2600)]),spring_ir(5,1.6)); g.mix+=conv(g.send('room'),reverb_ir(.55,.6,.005,9500,170,16,'plate',.6))
    return g.master([('pk',300,-1.5,.8),('hs',7000,-.5)],5,1.4,ride=[(0,0),(8,-1.2),(15.9,-1.2),(16,.6),(24,0),(32,-2.2),(39.5,-1),(40,.9),(56,.9)])

"""One more tune for every station, each picked to be nothing like anything else on the dial: a waltz, a trap beat made of a reversing truck,
dungeon techno, a very slow heavy one, a 12/8 slow dance, and drum & bass."""
from radio import *
from st01 import crackle
from st23 import riser
P['reese']=dict(saw=1,uni=5,det=34,width=.5,cut=520,fenv=.5,fa=.01,fd=.6,fs=.7,res=.12,drive=2.2,a=.008,d=1,s=.95,r=.05,gain=.28,lfor=.37,lfod=.9,hp=20)
P['boom']=dict(sine=1,saw=.05,cut=700,fenv=1.5,fa=.001,fd=.08,fs=.2,drive=1.9,a=.002,d=1.5,s=.45,r=.09,gain=.5,penv=12,pdec=.05,velcut=0,drift=0)
P['sax']=dict(saw=.9,pulse=.45,pw=.2,uni=2,det=5,width=.25,cut=1150,fenv=1.5,fa=.05,fd=.5,fs=.6,res=.18,drive=1.5,a=.028,d=.8,s=.85,r=.14,gain=.2,vibr=5,vibd=26,vibdel=.28,hp=170,noise=.03)
P['ooh']=dict(tri=.8,sine=.5,saw=.14,uni=4,det=12,width=.9,ftype=1,cut=950,res=.35,fenv=.5,fa=.12,fd=.8,fs=.7,a=.09,d=1,s=.9,r=.35,gain=.14,vibr=5.1,vibd=14,vibdel=.2,hp=200)
P['beep']=dict(pulse=.7,sine=.6,pw=.5,ftype=1,cut=5200,fenv=0,fs=1,a=.003,d=1,s=1,r=.02,gain=.2,drift=0,velcut=0,hp=400)

def waltz():
    g=Song('FOGHORN IN MY KITCHEN',78,32,'D minor',bpb=3,swing=.53,sections=[(0,'intro'),(4,'A'),(12,'B'),(20,'A2'),(28,'out')])
    A=['Dm','Dm','Gm6','Gm6','A7','A7','Dm','A7']; B=['F','C7','F','D7','Gm','Dm','E7','A7']; R={'Dm':'D2','Gm6':'G2','A7':'A1','F':'F2','C7':'C2','D7':'D2','Gm':'G2','E7':'E2'}
    vA=voice(A,'F3','D5',3); vB=voice(B,'F3','D5',3,start=vA[-1]); plan=[(0,['Dm','Gm6','A7','A7'],voice(['Dm','Gm6','A7','A7'],'F3','D5',3)),(4,A,vA),(12,B,vB),(20,A,vA),(28,['Dm','Gm6','Dm','A7'],voice(['Dm','Gm6','Dm','A7'],'F3','D5',3))]
    q=g.part('guitar') # oom, and the pah-pah
    b=g.part('bass')
    for at,ch,v in plan:
        for i,c in enumerate(ch):
            r=nn(R[c]); q.play([[0,1.2,r+12,.72],[1,.7,v[i],.52],[2,.8,v[i],.44]],'nylon',at+i,strum=.016,gate=1.05)
            if at: b.play([[0,2.2 if i%2==0 else 1.6,r if i%2==0 else (r+7 if r<nn('F2') else r-5),.85]]+([[2.5,.5,nn(R[ch[(i+1)%len(ch)]])-1,.45]] if i%4==3 else []),'finger',at+i,gate=1)
    q.eq(('hp',110),('pk',2400,2,.8),('lp',7000)).out(-22,rev=-14); b.fx(sat,2).fx(harm,.5).eq(('hp',40),('lp',2200)).out(-21.5)
    a=g.part('accordion')
    m1=mel('A4:1 D5:1 F5:1 | E5:1.5 D5:.5 A4:1 | Bb4:1 D5:1 G5:1 | F5:1.5 E5:.5 D5:1 | C#5:1 E5:1 G5:1 | F5:.5 E5:.5 C#5:1 A4:1 | D5:2 F5:1 | E5:1 C#5:1 A4:1',3)
    m2=mel('A4:1 D5:1 F5:1 | A5:1.5 G5:.5 F5:1 | G5:.5 F5:.5 E5:.5 D5:.5 Bb4:1 | D5:1.5 C#5:.5 D5:1 | E5:1 G5:1 Bb5:1 | A5:.5 G5:.5 E5:1 C#5:1 | D5:2.5 r:.5 | r:3',3)
    mb=mel('C5:1 F5:1 A5:1 | G5:1.5 E5:.5 C5:1 | A4:1 C5:1 F5:1 | F#5:1.5 D5:.5 A4:1 | Bb4:1 D5:1 G5:1 | F5:1.5 E5:.5 D5:1 | E5:1 G#4:1 B4:1 | C#5:1.5 A4:.5 E5:1',3)
    AC=dict(hum=.012,det=17,vel=.95,gate=.97)
    a.play(m1,'accord',4,**AC).play(mb,'accord',12,**AC).play(m2,'accord',20,**AC).play(mel('A4:1 D5:1 F5:1 | E5:2 D5:1 | D5:3 | r:3',3),'accord',28,**AC)
    for at,ch,v in plan[2:4]: a.play([[i*3,2.9,v[i][:2],.34] for i in range(8)],'accord',at,det=17)
    a.eq(('hp',230),('pk',1100,2.5,.8),('lp',6200)).fx(tape,.5,.6,5.1,.04,11).out(-18.8,rev=-11)
    t=g.part('toy') # somebody's music box, late
    t.play([[x[0],x[1],x[2]+12,x[3]*.7] for x in m2],'glock',20,lay=.02).play(mel('D6:1 A5:1 F5:1 | D6:1 Bb5:1 G5:1 | C#6:1 A5:1 G5:1 | E5:3',3),'glock',0,vel=.7).out(-26,rev=-7)
    d=g.part('kit',False) # brushes, mostly the sound of somebody sweeping up
    d.hits('x.......o.-.','shaker',4,24,.5,.15,steps=12,d=.22).hits('....o...o...','hat',4,24,.10,.2,steps=12,f=.8).hits('x...........','tom',4,24,.22,0,steps=12,f=78,d=.2).hits('........x...x...........','rim',12,8,.16,-.3,steps=12)
    d.eq(('lp',6500)).out(-28,rev=-12)
    h=g.part('horn'); [h.play([[0,2.6,nn('D2'),.9],[3.4,2.2,nn('D2'),.75]],'brass',at,cut=330,fenv=.9,a=.28,r=1.5,uni=3,vibd=0,penv=0) for at in(0,18,28)]; h.fx(sat,1.8).eq(('hp',60),('lp',1500)).out(-25,rev=-4)
    c=g.part('dust',False); c.b=crackle(g,5,9); c.out(-43)
    g.mix+=conv(g.send('rev'),reverb_ir(2.6,.35,.03,5200,200,31))
    return g.master([('pk',300,-1,.8),('lp',8200)],4,.9,side=.85)

def truck():
    g=Song('PARKED ON YOUR FOOT',140,44,'F minor',sections=[(0,'intro'),(4,'A'),(20,'B'),(28,'break'),(32,'A2')])
    b=g.part('bass'); k=g.part('kick',False)
    l1=mel('F1:1.5! r:.5 F1:.5 r:.5 Ab1:1 | r:1 F1:1.5 r:.5 >Eb2:1 | Db2:1.5! r:.5 Db2:.5 r:.5 C2:1 | r:.5 C2:1 r:.5 E2:.5 r:.5 >C2:1'); l2=mel('Db2:2! r:1 Db2:.5 C2:.5 | r:1 C2:1.5 r:.5 >E2:1 | F1:2! r:1 F1:.5 Ab1:.5 | r:1 >Bb1:1 C2:1 >Eb2:1')
    for at,l in((4,l1),(8,l1),(12,l1),(16,l1),(20,l2),(24,l2),(32,l1),(36,l1),(40,l1)):
        b.play(l,'boom',at,hum=.001,velh=.02,glide=.11,gate=1); kp=['.']*64
        for e in l: kp[int(round(e[0]*4))]='X' if e[1]>=1 else 'x'
        k.hits(''.join(kp),'kick',at,4,hum=.001,d=.16,f=60,top=230,drv=2.6)
    b.play([[0,3.5,nn('F1'),1.],[8,3.5,nn('Db2'),.9]],'boom',28,gate=1)
    b.fx(sat,2.2,.15).fx(harm,1.,6,220,1800).eq(('hp',30)).duck(.25,.06).out(-16.6); k.out(-22.5)
    d=g.part('kit',False)
    for at,n in((4,24),(32,12)): d.hits('........X.......','clap',at,n,.95,d=.2).hits('........x.......','snare',at,n,.5,f=235,d=.1)
    H='x.x.x.x.x.x.r.x. x.x.r.x.x.xxx.x. x.x.x.x.r.x.x.x. x.x.x.xxx.r.r.r.'; d.hits(H,'hat',4,8,.30,.18,rolls=3,f=1.1).hits(H,'hat',12,8,.30,.18,rolls=4,f=1.1).hits(H,'hat',20,8,.30,-.18,rolls=3,f=1.1).hits(H,'hat',32,12,.32,.18,rolls=4,f=1.1)
    d.hits('..............x.'+'.'*48,'ohat',4,24,.26,.2,choke=2).hits('..............x.'+'.'*48,'ohat',32,12,.26,.2,choke=2).hits('..........x..x..','rim',12,16,.28,-.5).hits('...x.......x..x.','rim',32,12,.28,.5).hits('....x.......x...','snap',28,4,.5,.3)
    d.hits('........................xxxxXXXX','snare',26,2,.4,f=300,d=.07).out(-19.5,room=-16)
    w=g.part('reversing') # the whole joke
    for at,n in((0,4),(28,4)): w.play([[i*2,1,nn('C6'),.8] for i in range(n*2)],'beep',at,hum=0,velh=0,gate=1)
    w.play([[i*2,1,nn('C6'),.55] for i in range(8)],'beep',16,hum=0,velh=0,gate=1).play([[i*4+2,1,nn('C6'),.5] for i in range(8)],'beep',36,hum=0,velh=0,gate=1); w.out(-27,room=-10)
    t=g.part('toy') # a music box that's been left in a hot car
    r1=mel('F5:.5 r:.5 C5:.5 r:.5 Ab5:.5 r:.5 G5:.5 r:.5 | F5:1 r:1 E5:1 r:1 | F5:.5 r:.5 Db5:.5 r:.5 Ab5:.5 r:.5 F5:.5 r:.5 | E5:1 r:1 C5:1 r:1'); r2=r1[:6]+mel('r:4 | r:4 | Db6:.5 C6:.5 Ab5:.5 F5:.5 Db5:1 r:1 | C5:.5 E5:.5 G5:.5 Bb5:.5 C6:1 r:1')
    for i,at in enumerate((0,4,8,12,16,28,32,36,40)): t.play(r2 if i%2 else r1,'glock',at,gate=1.3)
    t.fx(tape,.7,2.4,4.3,.16,7).fx(sat,1.6).eq(('hp',350),('lp',5200)).out(-21.5,rev=-9,dly=-13)
    s=g.part('strings'); vv=voice(['Dbmaj7','C7','Fm','Eb'],'F3','Eb5',4)
    for at in(20,24): s.play([[i*4+j,.3,vv[i],.8 if j%2==0 else .55] for i in range(4) for j in range(4)],'strings',at,a=.008,r=.08,gate=1)
    s.play([[i*8,7.8,[vv[2][0],vv[2][-1]],.5] for i in range(2)],'strings',28).eq(('hp',280)).out(-24,rev=-12)
    f=g.part('whist'); f.play(mel('Ab5:2 >C6:1 Bb5:1 | >G5:3 r:1 | Ab5:1.5 Bb5:.5 >C6:1 Eb6:1 | >Db6:1 C6:1 >G5:1.5 r:.5'),'whistle',24,glide=.12,vibd=28).out(-22.5,rev=-8,dly=-9)
    g.mix+=echo(g.send('dly'),g.sec(1.5),g.sec(1),.4,2600,500); g.mix+=conv(g.send('rev'),reverb_ir(2.4,.4,.02,6000,350,33)); g.mix+=conv(g.send('room'),reverb_ir(.3,.6,.002,9000,300,34,'plate'))
    return g.master([('ls',80,2),('hs',7500,1)],3,1.3,ride=[(0,-2),(3.9,-2),(4,0),(28,-2.5),(31.9,-2),(32,.6),(44,.6)])

def dungeon():
    g=Song('SAFE WORD IS TUESDAY',136,42,'A minor',sections=[(0,'intro'),(4,'A'),(12,'B'),(20,'break'),(26,'C'),(34,'D')])
    KD=dict(d=.3,f=49,top=230,drv=3.4,click=1.3,velh=.02,hum=.0005); k=g.part('kick',False); k.hits('X...X...X...X...','kick',0,20,**KD).hits('X...X...X...X...','kick',26,16,**KD).hits('X...............','kick',20,1,**KD).fx(sat,2.2).out(-17.2)
    u=g.part('rumble',False); u.b=flt(conv(k.b.copy(),reverb_ir(1.1,.3,.05,900,40,41)),[('hp',38),('lp24',150)]); u.fx(sat,3).duck(.85,.16).out(-22)
    ac=g.part('acid'); A_=nn('A1'); rr=np.random.default_rng(77)
    sq=[0,0,12,0,1,0,0,10,0,12,0,3,0,0,1,12, 0,0,12,0,0,7,6,0,13,12,0,0,3,1,0,10]; ac_=[1,.5,.9,.45,.8,.4,.5,.9,.45,1,.4,.8,.45,.5,.7,.9]
    def acid(at,n,tr=0,inst='acid',skip=()):
        ev=[]
        for i in range(n*16):
            j=i%32
            if j%16 in skip: continue
            sl=sq[j-1]!=sq[j] and j%16 in(4,9,11,15,8); ev.append([i*.25,.25 if not sl else .3,A_+sq[j]+tr,ac_[j%16]]+([A_+sq[j-1]+tr] if sl else []))
        ac.play(ev,inst,at,hum=.0008,velh=.04,gate=.72,glide=.05,velcut=2.6,res=.78)
    acid(4,16,skip=(1,5,12)); acid(20,6); acid(26,16); 
    ac.fx(sat,2.6,.2).cutauto([(0,240),(4,300),(12,900),(16,2200),(20,700),(23,1400),(25.9,7800),(26,1100),(30,2600),(34,1500),(41,5200),(42,240)],.55).fx(sat,1.8).eq(('hp',90),('pk',1100,2,.9)).duck(.35,.09).out(-18.4,dly=-17,room=-16)
    hi=g.part('scream') # a second box, an octave up, doing something else
    hv=[[i*.75,.3,nn('A3')+[0,12,1,0,15,13,12,3,0,12,10,7][i%12],.8 if i%3==0 else .55] for i in range(42)]; hi.play(hv,'acid',34,res=.82,cut=420,gate=.8,glide=.04,hum=.001).fx(sat,3).eq(('hp',300)).cutauto([(0,700),(34,700),(41.5,7000),(42,700)],.5).out(-22.5,dly=-10)
    d=g.part('kit',False)
    d.hits('..X...X...X...X.','ohat',4,16,.30,.1,choke=1.6).hits('..X...X...X...X.','ohat',26,16,.34,.1,choke=1.6).hits('....X.......X...','clap',12,8,.8,d=.2).hits('....X.......X...','clap',26,16,.9,d=.2).hits('xoxoxoxoxoxoxoxo','hat',8,12,.13,-.3).hits('xoxoxoxoxoxoxoxo','hat',26,16,.14,-.3)
    d.hits('x.x.x.x.x.x.x.x.','ride',34,8,.20,.3).hits('...x..x....x..x.','rim',0,20,.34,-.5).hits('...x..x....x..x.','rim',26,16,.3,-.5).hits('.....x....x....x','tom',12,8,.3,.5,f=180,d=.14).hits('.....x....x....x','tom',34,8,.3,.5,f=180,d=.14)
    d.hits('xoxoxoxoxoxoxoxoxxxxxxxxXXXXXXXX','snare',24,2,.55,f=220,d=.09); [d.hits('X...............','crash',a,1,.34,.3) for a in(12,26,34)]; d.out(-18.8,room=-11)
    w=g.part('whip',False) # crack
    wb=np.zeros((2,g.N),F4)
    for a in(4,12,20,26,34): 
        wb+=riser(g,a-.18,a,int(a)+3,900,12000)*.8
    w.b=wb; w.hits('X...............'+'.'*48,'snap',4,38,1.6,-.1).eq(('hp',700),('pk',2600,4,.8)); w.out(-23,rev=-6)
    s=g.part('stab'); c=[nn(x) for x in('A3','C4','E4','B4')]
    for at in(12,16,26,30,34,38): s.play([[2.5,.3,c,.9],[9.75,.25,[x-2 if x!=c[0] else x+1 for x in c],.6]],'stab',at,cut=700,res=.3)
    s.play([[0,20,[nn('A2'),nn('E3'),nn('Bb3')],.55]],'pad',20,a=2.5,cut=500).eq(('hp',200)).out(-23.5,dly=-3,rev=-6)
    z=g.part('sweep',False); z.b=riser(g,23,26,9)+riser(g,10.5,12,8)*.7+riser(g,26,28,4,300,8000,False)*.6; z.out(-27,rev=-8)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(.75),.62,2400,400); g.mix+=conv(g.send('rev'),reverb_ir(4.2,.35,.03,5200,260,43)); g.mix+=conv(g.send('room'),reverb_ir(.8,.4,.01,6500,250,44))
    return g.master([('ls',70,1.5),('hs',8500,1)],4,1.5,ride=[(0,-1.5),(4,-.8),(12,0),(20,-2),(25.9,-1),(26,.6),(42,.8)])

def doug():
    g=Song('HEAVY SECURITY DEPOSIT',72,22,'C minor',sections=[(0,'riff'),(8,'B'),(16,'break'),(18,'riff2')])
    k=g.part('kick',False); d=g.part('kit',False); KD=dict(d=.3,f=54,top=170,drv=2.6,click=1.2,scoop=2); SD=dict(f=168,d=.26,wire=.95,drv=2.4)
    k.hits('X.....x.X..x....','kick',2,6,**KD).hits('X...x.x.X.......','kick',8,8,**KD).hits('X..x..x.X..x..x.','kick',18,4,**KD).fx(sat,1.8).out(-18.6,room=-12)
    f='....X.......X...'; d.hits(f*5+'....X...X.XXXXXX','snare',2,6,.95,.04,**SD).hits(f*7+'....X...XXXXXXXX','snare',8,8,.95,.04,**SD).hits(f*3+'X...X..X....X...','snare',18,4,.95,.04,**SD)
    d.hits('X...x...X...x...','crash',2,6,.28,.35,choke=5).hits('x.o.x.o.x.o.x.o.','ride',8,8,.42,.35).hits('X...X...X...X...','crash',18,4,.32,-.3,choke=5).hits('....................X.X.X.X.XXXX','tom',0,2,.8,-.2,f=86,d=.5).hits('............XxXx','tom',15,1,.6,.3,f=120,d=.4).hits('x.......x.......x...x...x.x.xxXX','tom',16,2,.7,0,f=78,d=.5)
    for a in(8,12): d.hits('X...............','crash',a,1,.5,-.3)
    d.fx(comp,9,5,.008,.14).fx(sat,2).eq(('hp',90),('pk',420,-2,1)).out(-17.6,room=-6)
    r=mel('C2:1.5! C2:.5 Eb2:1! F2:.5 Gb2:.5 | F2:1! Eb2:.5 C2:1.5! Bb1:1 | C2:1.5! C2:.5 Eb2:1! F2:.5 Gb2:.5 | G2:1.5! Gb2:.5 F2:1! >Eb2:1'); cr=['Ab1','Bb1','C2','C2','Ab1','Bb1','G1','G1']
    half=mel('C2:3! C2:1 | Eb2:2! F2:1 Gb2:1 | F2:2! Eb2:1 C2:1 | Bb1:2! G1:2!')
    pw=lambda ev:[[t,q,[n,n+7,n+12],v]+([x[0]] if x else []) for t,q,n,v,*x in ev]
    for nm,sd in(('gtrL',1),('gtrR',2)):
        a=g.part(nm); a.k=sd*700; KW_=dict(strum=.01,gate=1,hum=.012)
        if sd==1: a.play(pw(r),'dist',0,**KW_)
        else: a.play(pw([e for e in r if e[0]>=8]),'dist',0,**KW_)
        a.play(pw(r),'dist',4,**KW_).play(pw(half),'dist',18,**KW_).play([[i*4+p,q,[nn(c),nn(c)+7,nn(c)+12,nn(c)+(16 if c not in('C2','G1') else 19)],v] for i,c in enumerate(cr) for p,q,v in((0,2.5,1.),(2.5,1.5,.8))],'dist',8,strum=.02,gate=1.02,hum=.012)
        y=amp(a.b[0]+a.b[1],26 if sd==1 else 20,.4,[('pk',480 if sd==1 else 620,3,.8),('hs',3000,-3)],3); a.b=conv(np.array([y,y],F4),cab_ir('brit',20+sd)); a.b=np.array([a.b[0]*(1 if sd==1 else .15),a.b[1]*(.15 if sd==1 else 1)],F4); a.eq(('hp',75),('lp',4800)).out(-20.5,room=-16)
    b=g.part('bass'); lo=lambda ev:[[t,q,n if n<nn('D2') else n-12 if n-12>=nn('E1') else n,v]+([x[0]] if 0 else []) for t,q,n,v,*x in ev]
    for at in(2,): b.play([[t-8,q,n,v] for t,q,n,v,*_ in r if t>=8],'pickbass',at,gate=.97)
    b.play([[t,q,n,v] for t,q,n,v,*_ in r],'pickbass',4,gate=.97).play([[i*4+p,q,nn(c),v] for i,c in enumerate(cr) for p,q,v in((0,1.5,1.),(1.5,1,.7),(2.5,1.5,.9))],'pickbass',8,gate=.97).play([[t,q,n,v] for t,q,n,v,*_ in half],'pickbass',18,gate=1)
    b.fx(comp,9,5,.008,.15).fx(sat,5,.3).fx(harm,.7,7).eq(('hp',36),('pk',700,3,.8),('lp',3200)).out(-17.8)
    l=g.part('lead'); m=mel('Eb5:2 C5:1 D5:1 | >F5:2.5 D5:.5 Bb4:1 | >G5:3 F5:.5 Eb5:.5 | C5:3 r:1 | Eb5:2 G5:1 F5:1 | >F5:2 Ab5:1 G5:1 | >D5:3 F5:1 | >B4:4')
    l.play(m,'dist',8,vibd=34,vibr=4.6,glide=.14,gate=1.03).play(mel('r:2 >G6:6',8),'dist',16,vibd=10,t60=12,gate=1,vel=.5).play(mel('>C6:4 | >C6:2 Gb5:2 | F5:2 Eb5:1 C5:1 | >B4:4'),'dist',18,vibd=34,vibr=4.6,glide=.2,gate=1.03,vel=.8)
    y=amp(l.b[0]+l.b[1],22,.35,[('pk',1000,4,.7)],2.4); l.b=conv(np.array([y,y],F4),cab_ir('brit',29)); l.fx(chorus,.4,1,7,.2).out(-17.2,rev=-10,dly=-13)
    c=g.part('clean'); cv=[['C3','G3','Eb4','G4'],['C3','Gb3','Eb4','A4']]; [c.play([[j*.5,2.2,nn(cv[i][[0,1,2,3,2,1,2,3][j]]),.8 if j==0 else .55] for j in range(8)],'clean',16+i,gate=1.1) for i in range(2)]; c.fx(chorus,.4,2.6,9,.5).eq(('hp',120)).out(-21,rev=-6)
    o=g.part('organ'); ov=voice(['Ab','Bb','Cm','Cm','Ab','Bb','G','G7'],'C4','C5',3); o.play([[i*4,4,v,.7] for i,v in enumerate(ov)],'combo',8,vibr=5.8,vibd=14).fx(sat,3).eq(('hp',250),('lp',3600)).out(-25,rev=-8)
    g.mix+=echo(g.send('dly'),g.sec(.75),g.sec(1),.35,2400,350); g.mix+=conv(g.send('rev'),reverb_ir(2.8,.4,.03,5000,220,51)); g.mix+=conv(g.send('room'),reverb_ir(.9,.5,.01,8000,130,52,'plate',.6))
    return g.master([('ls',95,2),('pk',300,-1.5,.8),('hs',6500,-1)],5,1.6,ride=[(0,-.5),(2,0),(8,.3),(16,-2.5),(17.9,-1.5),(18,.8),(22,.8)])

def sisters():
    T3=1/3; g=Song('CRUISE ME, FIX MY FENDER',66,20,'C major',grid=.5,swing=.5,sections=[(0,'intro'),(2,'A'),(6,'A2'),(10,'B'),(14,'up!'),(18,'tag')])
    up=1; A=['C','Am7','Dm7','G7']; B=['F','Fm','C','C7']; B=['F','Fm6','C','G7']; U=['Db','Bbm7','Ebm7','Ab7']; tg=['Db','G7']; plan=[(0,['C','G7']),(2,A),(6,A),(10,B),(14,U),(18,tg)]
    allc=sum([c for _,c in plan],[]); vs=voice(allc,'E3','D5',4); R={'C':'C2','Am7':'A1','Dm7':'D2','G7':'G1','F':'F2','Fm6':'F2','Db':'Db2','Bbm7':'Bb1','Ebm7':'Eb2','Ab7':'Ab1'}
    p=g.part('keys'); q=g.part('guitar'); b=g.part('bass'); i=0
    for at,ch in plan:
        for j,c in enumerate(ch):
            v=vs[i]; r=nn(R[c]); nx=nn(R[allc[(i+1)%len(allc)]]); i+=1
            if at!=0: p.play([[t*T3,T3*.8,v,.72 if t%3==0 else .46] for t in range(12)],'dx',at+j,hum=.006,ix=[1.5,.5,.3])
            ap=[0,1,2,3,2,1]; q.play([[t*T3,.9,v[ap[t%6]],.75 if t%6==0 else .5] for t in range(12)],'clean',at+j,gate=1.4)
            if at!=0: b.play([[0,1.5,r,.95],[1+2*T3,T3,r,.55],[2,1,r+7 if r<nn('D2') else r-5,.8],[3,2*T3,r,.7],[3+2*T3,T3,nx+(1 if nx<r else -1),.6]],'finger',at+j,gate=.96)
    p.eq(('hp',230),('pk',1600,2,.8),('lp',5000)).out(-24.5,rev=-15); tr=(.66+.34*lfo(g.N,g.bpm/60*3)).astype(F4); q.b*=tr; q.eq(('hp',180),('pk',2500,2,.8)).out(-22.5,rev=-8)
    b.fx(sat,2.2).fx(harm,.6).eq(('hp',40),('lp',2400)).out(-19.5)
    d=g.part('kit',False); S_=dict(steps=12)
    d.hits('x.-x.-x.-x.-','ride',2,16,.20,.3,**S_).hits('...x.....x..','rim',2,8,.5,.05,**S_).hits('...x.....x..','snare',10,8,.5,.05,f=190,d=.16,**S_).hits('x.....x....o','kick',2,16,.7,0,d=.2,f=58,top=130,click=.4,**S_).hits('...x.....x..','tamb',10,8,.34,-.4,**S_).hits('......xxxXXX','snare',13,1,.5,f=190,d=.14,**S_).hits('......xxxxXX','tom',9,1,.5,-.2,f=120,**S_)
    d.hits('X...........','crash',14,1,.3,.3,**S_).fx(comp,5,3,.01,.1).out(-22,room=-14,rev=-18)
    l=g.part('lead'); E=lambda s:mel(s)
    m1=E('G4:1/3 A4:1/3 C5:1/3 >E5:2 D5:1/3 C5:2/3 | >C5:1/3 B4:1/3 A4:1/3 A4:2 r:1 | A4:1/3 C5:1/3 D5:1/3 >F5:2 E5:1/3 D5:2/3 | D5:1/3 C5:1/3 B4:1/3 >G4:2 r:1')
    m2=E('G4:1/3 A4:1/3 C5:1/3 >E5:1 G5:1 E5:1/3 D5:2/3 | >C5:1 E5:1/3 D5:1/3 C5:1/3 A4:1 r:1 | F5:1/3 E5:1/3 D5:1/3 >A5:1 G5:1/3 F5:2/3 D5:1 | >E5:1/3 D5:1/3 B4:1/3 C5:2 r:1')
    mb=E('A5:2 G5:1/3 F5:2/3 C5:1 | >Ab5:2 G5:1/3 F5:2/3 D5:1 | >G5:1 E5:1/3 D5:1/3 C5:1/3 E5:2 | D5:1/3 E5:1/3 F5:1/3 G5:1/3 A5:1/3 B5:1/3 >D6:1 r:1')
    SX=dict(glide=.07,hum=.012,gate=1); l.play(m1,'sax',2,**SX).play(m2,'sax',6,**SX).play(mb,'sax',10,**SX).play(m2,'sax',14,tr=1,**SX).play(E('F5:1/3 Ab5:1/3 F5:1/3 >Db5:2 r:1 | r:1 D5:1/3 B4:1/3 G4:1/3 >F4:1 r:1'),'sax',18,**SX)
    l.fx(sat,2).eq(('hp',200),('pk',1100,3,.8),('pk',2800,2,1),('lp',6000)).out(-17.2,rev=-9)
    o=g.part('oohs') # three sisters, one microphone
    i=2; oh=voice(allc,'C4','A5',3)
    for at,ch in plan[1:]:
        for j,c in enumerate(ch):
            v=oh[i]; i+=1; o.play([[0,1.9,v,.7],[2+T3,.5,v,.5],[3,.9,v,.62]] if at>=6 else [[1,.8,v,.6],[3,.8,v,.6]],'ooh',at+j,gate=.98,hum=.014)
    o.play([[0,3.6,oh[0],.6],[4,3.6,oh[1],.6]],'ooh',0); o.fx(chorus,.5,1.6,9,.4).eq(('hp',260),('pk',800,3,.8),('lp',4200)).out(-22,rev=-7)
    gl=g.part('bells'); gl.play(E('E5:1/3 G5:1/3 C6:1/3 E6:1 r:2 | D6:1/3 B5:1/3 G5:1/3 F5:1 r:2'),'glock',0).play([[t*4+3,.9,vs[6+t][-1]+12,.6] for t in range(4)],'glock',6).out(-28,rev=-6)
    c=g.part('dust',False); c.b=crackle(g,9,11); c.out(-44)
    g.mix+=conv(g.send('rev'),reverb_ir(2.3,.4,.03,5200,240,61)); g.mix+=conv(g.send('room'),reverb_ir(.5,.5,.004,7000,200,62,'plate'))
    return g.master([('pk',260,-1.5,.8),('lp',8800)],5,1.1,side=.75)

def nowitness():
    g=Song('HIT AND FUN',174,52,'G minor',sections=[(0,'intro'),(8,'drop'),(24,'break'),(32,'drop2')])
    k=g.part('kick',False); KD=dict(d=.18,f=56,top=230,drv=2.6,click=1.3); kp='X.........X.....X.X.......X.....'
    k.hits(kp,'kick',8,16,**KD).hits(kp,'kick',32,20,**KD).fx(sat,1.6).out(-18.8)
    d=g.part('kit',False); SD=dict(f=212,d=.14,wire=1,drv=2.2); sp='....X..-.-..X..-....X..-.-.-X.-.'; 
    for at,n in((8,16),(32,20)): d.hits(sp,'snare',at,n,.95,.02,**SD).hits('x.-.o.-xo.x.-.x.o.-.x.-xo.x.-.xx','hat',at,n,.26,.25,f=1.15).hits('x...x...x...x...','ride',at,n,.30,-.3).hits('..x....x..x....x','shaker',at,n,.3,.5,d=.05)
    d.hits('x.-.o.-xo.x.-.x.o.-.x.-xo.x.-.xx','hat',4,4,.2,.25,f=1.15).hits('....X.......X...','rim',0,8,.3,.2).hits('xxxxxxxxXXXXXXXXXXXXXXXXXXXXXXXX','snare',30,2,.6,**SD).hits('........XXxXxxXX','snare',7,1,.6,**SD); [d.hits('X...............','crash',a,1,.42,.3) for a in(8,16,32,40)]; d.hits('............XxXX','snare',23,1,.7,**SD).hits('............XxXX','snare',39,1,.7,**SD)
    d.fx(comp,8,4,.004,.06).fx(sat,2.2).eq(('hp',140)).out(-16.8,room=-13)
    b=g.part('bass'); n1=mel('G1:4 | G1:2 Bb1:1 >F1:1 | >Eb1:4 | F1:2 >D2:1 F#1:1'); n2=mel('G1:1.5 r:.5 G1:.5 r:.5 >Bb1:1 | r:.5 G1:1 r:.5 >C2:1 Bb1:1 | Eb2:1.5 r:.5 Eb2:.5 r:.5 >D2:1 | r:.5 F1:1 r:.5 >F#1:2')
    for at,m in((8,n1),(12,n1),(16,n1),(20,n1),(32,n2),(36,n2),(40,n2),(44,n2),(48,n1)): b.play(m,'reese',at,glide=.09,gate=1).play([[t,q,x,v] for t,q,x,v,*_ in m],'boom',at,vel=.55,penv=0,gate=1)
    b.fx(sat,3,.2).fx(phaser,.33,250,1800,.5,.7).fx(harm,.5).eq(('hp',34),('pk',900,2,.8)).fx(width,1.1,160).duck(.4,.07).out(-17.4)
    s=g.part('pad'); pv=voice(['Gm9','Ebmaj7','Cm9','D7#9'],'F3','F5',4)
    for at in(0,24): s.play([[i*8,8.1,pv[i],.7] for i in range(4)],'pad',at,a=.8,cut=1300,fenv=1.4)
    for at in(8,16,32,40): s.play([[i*8,8.1,pv[i%4],.4] for i in range(4)],'pad',at,cut=700)
    s.fx(phaser,.1,300,3000,.35,.7).eq(('hp',230)).duck(.3,.12).out(-22.5,rev=-6)
    l=g.part('lead') # a siren that's learned a tune
    w=mel('G4:1 >D5:1 >G4:1 >D5:1 | >G4:1 >D5:1 >Bb4:2 | Eb4:1 >Bb4:1 >Eb4:1 >Bb4:1 | >F#4:1 >D5:1 >A4:2'); m=mel('D5:.75 >G5:.75 r:.5 F5:.5 D5:.5 >Bb4:1 | r:1 C5:.5 D5:.5 >F5:1 D5:1 | >Bb5:.75 G5:.75 r:.5 F5:.5 G5:.5 >Eb5:1 | r:1 D5:.5 C5:.5 >A4:1 F#4:1')
    for at in(24,28): l.play(w,'super',at,glide=.24,gate=1.02)
    for at in(40,44): l.play(m,'super',at,glide=.06)
    l.play(w[:4],'super',48,glide=.24,vel=.7).fx(sat,1.8).eq(('hp',300)).cutauto([(0,1500),(24,1000),(31.9,7000),(32,9000),(52,9000)],.2).duck(.2,.08).out(-19.3,rev=-12,dly=-10)
    a=g.part('arp'); 
    for at in(0,16,20,24,28,32,36): a.play([[i*.5,.3,pv[(i//16)%4 if at in(0,24) else (i//8)%4][[3,1,2,0,3,2,1,2][i%8]]+12,.8 if i%3==0 else .5] for i in range(32)],'arp',at,hum=.002,res=.55)
    a.cutauto([(0,500),(7.9,4000),(8,2000),(24,900),(31.9,8000),(32,3000),(52,3000)],.3).eq(('hp',350)).out(-25,dly=-7,rev=-13)
    z=g.part('sweep',False); z.b=riser(g,5,8)+riser(g,28,32,5)+riser(g,8,10,6,300,9000,False)*.7+riser(g,32,34,7,300,9000,False)*.7; z.out(-26,rev=-9)
    g.mix+=echo(g.send('dly'),g.sec(1.5),g.sec(1),.45,4000,450); g.mix+=conv(g.send('rev'),reverb_ir(3.4,.45,.02,8000,320,71)); g.mix+=conv(g.send('room'),reverb_ir(.35,.6,.002,9500,300,72,'plate'))
    return g.master([('ls',75,1.5),('hs',8000,1.5)],4,1.5,side=1.15,ride=[(0,-1.5),(7.9,-1),(8,0),(24,-2),(31.9,-1),(32,.6),(52,.6)])

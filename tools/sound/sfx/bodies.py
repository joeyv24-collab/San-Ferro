from lib import *
def thud(t,f0,f1,tau,d=2.2,skin=.5):
    # flesh, not a kick drum: short falling knock whose pitch is roughened by noise, inside dense low-mid noise
    n=N(t);x=tt(n);tau=tau*.55;j=but(G.r.standard_normal(n),None,140,1);j/=np.abs(j).max()
    f=(f1+(f0-f1)*np.exp(-x/.010))*(1+.30*j);y=np.sin(2*np.pi*np.cumsum(f)/SR)*expd(t,tau,.0012)*.75
    put(y,rn(t,f1*2.4,.9,tau*1.0,.001),0,skin*2.0);put(y,rn(t,f1*4.5,1.0,tau*.7,.0008),0,skin*2.0);put(y,rn(t,f1*8,1.1,tau*.4,.0005),0,skin*1.5)
    return sat(y,d,.15)
def slap(t,lo,hi,tau,comb=0):  # skin/leather slap; the comb gives the cupped air pocket
    y=nb(t,lo,hi,tau,.0004,1);
    if comb: k=N(comb);y[k:]-=.6*y[:-k].copy()
    return sat(y,1.8)
def grit(t,t0,t1,n,g,s=(1.5,3)): 
    tm=poiss(n,t0,t1);return scatter(t,tm,g*G.r.uniform(.2,1,n),['brick'],s)
# ---- jabs: slap and thud. knuckle, open leather, ribs, jaw
J=[dict(sl=(900,5200,.0065,.0005),th=(230,120,.028),g=(1.0,.95),kn=(620,.007,.5),cl=.10),
   dict(sl=(650,3800,.0095,.0009),th=(190,98,.038),g=(1.1,.9),kn=(430,.010,.35),cl=.16),
   dict(sl=(400,2300,.011,.0013),th=(165,84,.050),g=(.75,1.0),kn=(300,.016,.6),cl=.22),
   dict(sl=(1300,7000,.0045,.00035),th=(265,140,.022),g=(1.0,.8),kn=(980,.006,.75),cl=.07)]
for i,p in enumerate(J,1):
    seed(f'punch{i}');T=.2;y=z(T)
    put(y,thud(.16,*p['th']),.0012,p['g'][1]);put(y,slap(.06,*p['sl']),0,p['g'][0]*.95)
    f,ta,g=p['kn'];put(y,ring(.08,[f,f*1.62,f*2.41],[ta,ta*.7,ta*.5],[1,.6,.4]),.0006,g)
    if i==2: put(y,slap(.04,1200,5000,.004,.0004),.0125,.45)   # second contact as the glove rolls
    if i==4: put(y,slap(.03,2200,7000,.0025),.007,.4)
    y+=cloth(T,.045,.025,900,4500,p['cl'],90)
    fin(f'punch_{i}',limit(tilt(room(y,.13,.003,4200,.16,t=T),[4,5,4,3][i-1]),[7,4.5,4,6][i-1]),-2,['jab, knuckle','jab, two-part contact','body shot','jab, high and snappy'][i-1],fade=.05)
# ---- the floor-him hit
B=[dict(th=(175,62,.085),kn=[(148,.05,1),(236,.035,.8),(391,.02,.6),(655,.012,.35)],sl=(500,4200,.014,.0011),pre=.0),
   dict(th=(150,55,.10),kn=[(121,.06,1),(203,.05,.9),(322,.026,.7),(840,.010,.4)],sl=(350,3000,.018,.0016),pre=.0),
   dict(th=(205,70,.07),kn=[(172,.045,.9),(288,.034,.9),(505,.018,.7),(1130,.008,.5)],sl=(700,6000,.010,.0007),pre=.011)]
for i,p in enumerate(B,1):
    seed(f'pb{i}');T=.42;y=z(T);t0=p['pre']
    if t0: put(y,slap(.04,1400,6000,.003),0,.6)
    put(y,thud(.35,*p['th'],3.2,.75),t0+.001,1.0);put(y,slap(.09,*p['sl']),t0,.95)
    k=np.array(p['kn']);put(y,ring(.25,k[:,0]*1.0,k[:,1],k[:,2],bend=.06,bendt=.01),t0+.0015,.75)
    put(y,rn(.2,[520,380,690][i-1],1.2,.035,.002),t0+.002,.6)
    put(y,nb(.3,200,1500,.07,.01,1),t0+.008,.22);y+=cloth(T,t0+.10,.045,700,4200,.13,70)
    if i==2: put(y,thud(.12,130,80,.03),.115,.22)                 # heel drops after
    y=sat(y,1.8,.08);fin(f'punch_big_{i}',limit(tilt(room(y,.30,.008,3200,.24,t=T),5),4.5,rel=.05),-1,'floor-him hit',fade=.12)
# ---- swings
for i,(pk,f,w,q,T) in enumerate([(.085,(420,1500,520),.036,1.3,.22),(.12,(260,980,330),.05,1.1,.28),(.065,(700,2500,1100),.027,1.7,.18)],1):
    seed(f'wh{i}');x=noise(T);c=gpts(T,(0,f[0]),(pk,f[1]),(T,f[2]))
    y=svf(x,c,q,'bp')+.45*svf(noise(T),c*2.3,q*1.2,'bp')+.2*svf(noise(T),c*.5,1,'bp')
    fl=1+.35*np.sin(2*np.pi*np.cumsum(gpts(T,(0,30),(pk,62),(T,34)))/SR+u(0,6))  # sleeve flutter
    y=y/y.std()*bell(T,pk,w,1.15)*fl
    y+=cloth(T,pk+.02,.03,2000,8000,.25,120)
    fin(f'whoosh_{i}',sat(y,1.3),-7,['swing','wide heavy swing','quick swing'][i-1],fade=.04)
# ---- counter: catch, crack, a shove of air
seed('ctr');T=.42;y=z(T)
put(y,slap(.05,1500,7500,.004,.0005),0,.8);put(y,thud(.12,260,150,.022),.0008,.6)
put(y,hit(.12,'wood',1.9,m=8,click=1),.030,1.0);put(y,nb(.05,1800,9000,.0035),.030,1.0);put(y,thud(.2,200,82,.05,2.6),.031,.85)
w=svf(noise(.24),gpts(.24,(0,1900),(.24,520)),1.6,'bp');put(y,w/w.std()*bell(.24,.04,.02,3.5),.035,.16)
fin('counter_1',limit(tilt(room(y,.25,.006,4800,.25,t=T),4),3.5),-1.5,'parry then the answering crack 30 ms later',fade=.12)
# ---- a body meets the pavement: hip, shoulder, arm, cloth slide
for i,seq in enumerate([[(0,1,150,66,.06),(.062,.6,190,92,.04),(.135,.35,260,130,.022)],[(0,.7,185,85,.045),(.038,1,140,60,.075),(.17,.28,230,120,.025),(.215,.2,300,150,.018)]],1):
    seed(f'bf{i}');T=.48;y=z(T)
    for j,(tm,g,f0,f1,ta) in enumerate(seq):
        put(y,thud(.3,f0,f1,ta,2.6,.9),tm,g);put(y,nb(.05,500,3200,.009,.0005,1),tm,.55*g)
    y+=cloth(T,.09,.05,600,4200,.24,80);y+=cloth(T,.25,.07,900,5200,.11 if i==1 else .16,50)+grit(T,.03,.36,16,.09)
    fin(f'body_fall_{i}',limit(tilt(room(y,.16,.004,3200,.16,t=T),4),3),-2.5,'body to pavement',fade=.1)
# ---- clothesline: whoosh, forearm, a beat of air, back on the ground
seed('cl');T=.62;y=z(T)
w=svf(noise(.13),gpts(.13,(0,500),(.07,1500),(.13,900)),1.3,'bp');put(y,w/w.std()*pts(.13,(0,.15),(.055,1),(.075,.5),(.13,0)),0,.17)
put(y,thud(.25,210,80,.055,3.0,.9),.066,1.0);put(y,slap(.08,500,4200,.012,.0010),.065,1.0);put(y,rn(.1,560,1.3,.03),.066,.6)
y+=cloth(T,.19,.06,600,3800,.13,60)
put(y,thud(.3,140,58,.075,2.8,.9),.315,.85);put(y,nb(.06,400,3000,.011,.0005,1),.315,.55);put(y,thud(.2,190,95,.03),.372,.38);y+=grit(T,.33,.55,12,.1)
fin('clothesline_1',limit(tilt(room(y,.2,.005,3000,.18,t=T),4),4),-1.5,'arm hits at 65 ms, back lands at 315 ms',fade=.1)
# ---- steps
for i,(h,toe,gap,s,gr) in enumerate([(1,.55,.036,1.0,9),(.9,.7,.048,1.22,14),(1,.4,.029,.82,6),(.8,.8,.056,1.08,18)],1):
    seed(f'sh{i}');T=.15;y=z(T)
    for tm,g,ss in ((0,h,s),(gap,toe,s*1.3)):
        put(y,sweep(.05,310*ss,170*ss,.006,.010),tm,.7*g);put(y,hit(.05,'brick',.62*ss,click=.35 if i%2 else .15,ct=.00012),tm,.75*g);put(y,rn(.05,900*ss,1.2,.009,.0004),tm,.55*g)
    y=sat(y,1.8);y+=grit(T,.004,.11,gr,.22,(1.2,2.6))+cloth(T,gap+.01,.014,1800,7000,[.05,.09,.03,.12][i-1],200)
    fin(f'step_hard_{i}',tilt(room(y,.10,.004,4500,.13,t=T),6,900),-9,['boot, crisp','trainer, gritty','boot heel, low','trainer, scuffed'][i-1]+'; walk at about -8 dB',fade=.04)
for i,(f,n,sp,lo,hi) in enumerate([(150,26,.09,900,6500),(125,40,.12,600,4200),(170,18,.07,1400,8000),(138,32,.10,750,5200)],1):
    seed(f'ss{i}');T=.17;y=z(T)
    put(y,sweep(.1,f*1.6,f,.012,.011,.003),0,.35);put(y,rn(.1,f*3,1.0,.02,.003),0,.8);y=sat(y,1.5)
    for tm in poiss(n*3,.0,sp,1.3):   # blades and crumbs: tiny filtered grains
        d=u(.0015,.007);c=np.exp(u(np.log(lo),np.log(hi)));put(y,rn(d*3,c,2.5,d,d*.4),tm,u(.08,.75)*np.exp(-tm/.06))
    fin(f'step_soft_{i}',y,-12,['grass','loose dirt','dry grass','turf'][i-1]+'; walk at about -8 dB',fade=.05)
for i,(s,gap) in enumerate([(1,.040),(1.27,.028)],1):
    seed(f'sw{i}');T=.2;y=z(T)
    for tm,g,ss in ((0,1,s),(gap,.5,s*1.2)):
        put(y,ring(.18,np.array([176,287,421,603,884,1290])*ss,[.034,.028,.022,.015,.010,.006],[1,.9,.7,.6,.35,.25],bend=.05,bendt=.004),tm,.6*g)
        put(y,nb(.03,700,5000,.004),tm,.6*g)
    if i==2: put(y,svf(osc(gpts(.07,(0,330),(.07,410)),.07),900,3,'bp')*bell(.07,.035,.02),.07,.05)  # board gives
    fin(f'step_wood_{i}',tilt(room(sat(y,1.7),.14,.004,3500,.16,t=T),5,700),-9,'plank floor / pier',fade=.05)
# ---- roll and jump landing
seed('roll');T=.56;y=z(T);put(y,thud(.2,200,95,.035),0,.7);y+=cloth(T,.03,.02,500,3500,.35,90)
for tm,g,f in ((.105,.45,120),(.20,.5,105),(.285,.32,130)): put(y,thud(.2,f*1.7,f,.032,2,.7),tm,g)
y+=cloth(T,.17,.10,600,5200,.30,45)+grit(T,.02,.34,20,.10)
put(y,thud(.12,250,125,.026),.395,.65);put(y,hit(.05,'brick',.7,ct=.0001),.395,.4);put(y,hit(.05,'brick',.95,ct=.0001),.44,.25);y+=cloth(T,.42,.03,900,5500,.12,120)
fin('roll_1',limit(tilt(room(y,.12,.004,3500,.12,t=T),3),3),-5,'shoulder, back, feet at 0.39 s',fade=.06)
seed('land');T=.32;y=z(T);put(y,thud(.2,230,88,.045,2.8,.8),0,1);put(y,hit(.05,'brick',.6,ct=.0001),0,.6);put(y,thud(.12,260,120,.03),.031,.6);put(y,hit(.05,'brick',.8,ct=.0001),.031,.45)
y+=cloth(T,.07,.035,700,5000,.16,80)+grit(T,.01,.2,14,.16);fin('jump_land_1',limit(tilt(room(y,.13,.004,3500,.14,t=T),4),3),-4,'two feet, knees bend',fade=.07)
save_manifest()

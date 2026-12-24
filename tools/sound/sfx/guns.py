from lib import *
def clack(t,parts):  # mechanical: list of (time,gain,size,kind)
    y=z(t)
    for tm,g,s,k in parts: put(y,hit(min(.12,t),k,s,click=.5),tm,g)
    return y
def blast(t,t0,refl,hf,body,thump,noise_tau=.004,crk=1.0):
    # two bands saturated apart, so the thump cannot swallow the crack
    p=fried(t0);lo=z(t);hi=z(t)
    put(lo,p,0,.9)
    b=z(t)
    for f,q,tau,g in body: put(b,rn(t,f,q*.7,tau,.0003),0,g)
    lo+=1.25*b
    f0,f1,tf,tau,g=thump;put(lo,sweep(t,f0,f1,tf,tau*.6),0.0003,g*.55)
    lo=np.tanh(2.4*lo)
    put(hi,np.diff(p,append=0)*SR*t0*.35,0,1.0)
    for tm,g in refl: put(hi,np.diff(p,append=0)*SR*t0*.35,tm,g)
    put(hi,nb(min(t,.09),hf,None,noise_tau),0,1.5);put(hi,nb(t,hf*.8,9000,noise_tau*4.5,.001,1),.001,.5)
    hi=np.tanh(1.9*but(hi,900))
    return lo+crk*hi
# ---------------- pistol: snap, a barky body, slide action, short street air
PI=[dict(t0=.00034,refl=[(.0011,-.5),(.0027,.35)],hf=1800,body=[(430,1.6,.026,.8),(980,2,.016,.8),(2300,1.5,.009,.6)],thump=(260,95,.018,.045,.75),mech=[(.043,.10,1.15,'latch'),(.071,.13,.85,'latch')],air=(.055,350,3200,.26),sl=[(.062,.13,3000),(.118,.08,1800)]),
    dict(t0=.00026,refl=[(.0008,-.55),(.0019,.4),(.0043,-.25)],hf=2400,body=[(540,2.2,.021,.8),(1320,2.4,.014,.9),(3000,1.6,.007,.6)],thump=(300,115,.014,.036,.7),mech=[(.038,.14,.95,'latch'),(.060,.09,1.3,'latch')],air=(.045,500,4200,.24),sl=[(.047,.18,3600),(.137,.07,2000)]),
    dict(t0=.00045,refl=[(.0015,-.45),(.0036,.4)],hf=1400,body=[(340,1.5,.032,.9),(760,2,.020,.8),(1850,1.4,.011,.6)],thump=(230,82,.022,.055,.85),mech=[(.050,.12,.8,'latch'),(.082,.10,1.0,'latch')],air=(.068,280,2600,.28),sl=[(.081,.15,2600),(.152,.07,1500)])]
for i,p in enumerate(PI,1):
    seed(f'pistol{i}');T=.42
    y=sat(blast(.2,p['t0'],p['refl'],p['hf'],p['body'],p['thump']),3.4,.12);L=z(T);put(L,y)
    tau,lo,hi,g=p['air'];put(L,nb(T,lo,hi,tau,.003,1),.002,g)
    L=taps(L,[(a,g*2.2,l*1.3) for a,g,l in p['sl']],T);L=peak(L,[1500,2300,1050][i-1],5,1.2);L=limit(room(L,.3,.008,4500,.22,t=T),4);L+=2.6*clack(T,p['mech'])
    fin(f'pistol_{i}',limit(L,.5),-1,'9 mm sidearm, single round',fade=.12)
# ---------------- smg: shorter, drier, brighter; bolt clatter is part of the voice
SM=[((.00024,[(.0007,-.5),(.0016,.3)],2300,[(620,2,.015,.9),(1500,2,.010,.9),(3300,1.5,.006,.5)],(290,130,.010,.022,.65),.0028),[(.026,.24,1.0,'latch'),(.048,.17,1.35,'latch')],2600),
    ((.00028,[(.0010,-.45),(.0021,.35)],2000,[(520,1.8,.017,.9),(1750,2.6,.009,.9),(2700,1.5,.007,.6)],(260,120,.012,.024,.7),.0033),[(.030,.18,.85,'latch'),(.044,.22,1.1,'latch')],2000),
    ((.00021,[(.0006,-.55),(.0013,.4),(.0031,-.2)],2700,[(700,2.2,.013,.9),(1280,1.8,.012,.9),(3900,1.5,.005,.6)],(310,140,.009,.020,.6),.0024),[(.022,.17,1.2,'latch'),(.039,.13,.9,'latch'),(.056,.18,.75,'latch')],3200)]
for i,(b,m,lp) in enumerate(SM,1):
    seed(f'smg{i}');T=.19
    y=sat(blast(.12,*b),3.2,.1);L=z(T);put(L,y);put(L,nb(T,500,lp*1.4,.024,.002,1),.001,.2);put(L,clack(T,m),0,2.4)
    L=peak(L,[1250,1900,3000][i-1],6,1.4);L=peak(L,[2600,800,560][i-1],-5,1.2);L=taps(L,[(.034+.007*i,.10,lp)],T)
    fin(f'smg_{i}',limit(L*pts(T,(0,1),(.085,1),(.19,.12)),4.5),-2,'single SMG round; energy is over in 80 ms so 11 shots a second stay separate',fade=.07)
# ---------------- shotgun: wide boom, slap off the buildings, pump
def pump(t,back,fwd,s):
    y=z(t)
    for tm,ds,g in ((back,s,.8),(fwd,s*1.18,1.0)):
        sl=svf(noise(.075),gpts(.075,(0,1300*ds),(.075,2900*ds)) if tm==back else gpts(.075,(0,2700*ds),(.075,1500*ds)),1.6,'bp')*pts(.075,(0,.1),(.055,1),(.075,0))
        put(y,sl,tm-.06,.55*g)
        put(y,hit(.12,'latch',.75*ds,click=.7),tm,g);put(y,hit(.1,'plastic',.8*ds,click=0),tm+.001,.55*g);put(y,hit(.08,'latch',1.3*ds,click=.3),tm+.013,.4*g)
    return y
for i in (1,2):
    seed(f'shotgun{i}');T=1.02
    if i==1: b=blast(.4,.0007,[(.0021,-.45),(.0052,.35)],1100,[(230,1.2,.060,1.0),(560,1.4,.040,.9),(1300,1.3,.022,.8),(2900,1.2,.012,.5)],(190,58,.03,.095,.9),.009);pu=(.44,.60,1.0);sl=[(.088,.20,2400),(.171,.13,1500),(.29,.07,900)];air=(.10,220,2300)
    else: b=blast(.4,.0009,[(.0030,-.5),(.0071,.3),(.0113,-.2)],900,[(185,1.2,.075,1.0),(430,1.5,.050,1.0),(980,1.5,.030,.8),(2200,1.2,.015,.6)],(165,52,.036,.11,.95),.012);pu=(.47,.655,.84);sl=[(.067,.24,2000),(.21,.14,1300),(.33,.07,800)];air=(.12,180,1800)
    y=sat(b,3.8,.15);L=z(T);put(L,y);put(L,nb(T,air[1],air[2],air[0],.004,1),.003,.34);L=taps(L,sl,T);L=limit(room(L,.4,.012,3000,.2,t=T),7,rel=.05)
    put(L,pump(T,*pu),0,.36 if i==1 else .4)
    fin(f'shotgun_{i}',L,-1,'blast with the pump at ~0.45-0.65 s in the same file',fade=.1)
# ---------------- far away: the crack has gone, the city answers
def far(name,t0,fc,body,echo,T,note,seedn):
    seed(seedn);p=fried(t0,1.2);src=z(.16);put(src,but(p,None,fc*1.6),0,1.3)
    for f,q,tau,g in body: put(src,rn(.16,f,q,tau*.65,.001),.001,g*.8)
    src=but(sat(src,2.2,.1),150,fc,2);L=taps(src,echo,T)
    w=room(L,.9,.05,fc*.9,.17,6,.09,170,t=T)
    fin(name,sat(w*pts(T,(0,1),(T*.6,.8),(T,.1)),1.6),-4,note,fade=.35,hp=110)
far('pistol_far_1',.0011,1500,[(380,1.3,.030,.9),(760,1.5,.02,.8)],[(.142,.85,1500),(.262,.40,1100),(.43,.38,900),(.62,.16,700)],.95,'pistol streets away; play at -8 to -14 dB','pf1')
far('pistol_far_2',.0009,1900,[(470,1.6,.024,.9),(980,1.6,.016,.8)],[(.088,.45,1800),(.205,.80,1300),(.36,.30,950),(.54,.24,750)],.90,'pistol streets away; play at -8 to -14 dB','pf2')
far('shotgun_far_1',.0019,1050,[(250,1.1,.060,1.0),(520,1.3,.045,.9)],[(.178,.80,1100),(.34,.55,850),(.56,.36,650),(.80,.18,520)],1.2,'shotgun streets away; play at -8 to -12 dB','sf1')
# ---------------- small gun parts
seed('empty');y=z(.13);put(y,hit(.1,'latch',1.25,click=.8),0,1);put(y,hit(.1,'latch',.85,click=.2),.0045,.4);put(y,hit(.1,'plastic',1.7,click=0),.0046,.2);put(y,hit(.08,'latch',1.6,click=.2),.052,.16)
fin('gun_empty_1',limit(y,4),-8,'hammer on nothing')
# bullets into brick / pavement: slap, dust, bits falling
for i in (1,2,3):
    seed(f'bh{i}');T=.27;s=[1,.78,1.3][i-1];y=z(T)
    put(y,fried(.00022/s),0,.8);put(y,hit(.05,'brick',s,click=.7),0,1);put(y,rn(.09,[1150,820,1700][i-1],1.4,[.014,.02,.010][i-1]),.0005,.9);put(y,sweep(.06,520*s,260*s,.005,.007),0,.45);put(y,nb(.05,2200,9000,.006),0,.8)
    y=sat(y,2.6)
    put(y,nb(T,1800,7500,[.035,.05,.028][i-1],.004,1),.003,.16)
    k=[7,5,12][i-1];tm=[poiss(k,.03,.22,1.4),bounce(.05,.055,.72,k),poiss(k,.015,.14,1.0)][i-1]
    y+=scatter(T,tm,.32*G.r.uniform(.3,1,len(tm))*np.linspace(1,.35,len(tm)),['brick'],(1.0,2.2))
    fin(f'bullet_hit_{i}',limit(y,4),-3,['brick, crumbs patter','pavement, one chip bounces','stucco, a spray of grit'][i-1],fade=.05)
# bullets into car panels
for i in (1,2,3):
    seed(f'bm{i}');T=[.30,.26,.55][i-1];s=[1,1.35,1.12][i-1];y=z(T)
    put(y,fried(.00018),0,.7);put(y,but(hit(T,'panel',s*1.25,click=.8),420,None,1),0,1.0);put(y,hit(T,'tin',s*.9,click=0),.0006,.65);put(y,sweep(.08,620*s,300*s,.007,.010),0,.5);put(y,nb(.06,2500,9000,.007),0,.8)
    y=sat(y,2.8)
    if i==2: put(y,hit(.2,'panel',.8,click=.2,ct=.0002),.021,.35)     # punches through, knocks the far side
    if i==3:                                                        # ricochet: a tumbling, falling zing
        f=gpts(T,(0,4300),(.08,3500),(.5,1650));wob=1+.012*np.sin(2*np.pi*np.cumsum(gpts(T,(0,95),(.5,38)))/SR)
        zz=svf(noise(T),f*wob,28,'bp')*9+.35*np.sin(2*np.pi*np.cumsum(f*wob)/SR)+.12*np.sin(2*np.pi*np.cumsum(f*wob*2.02)/SR)
        zz=nrm(zz*(.6+.4*np.sin(2*np.pi*np.cumsum(gpts(T,(0,95),(.5,38)))/SR))*pts(T,(0,0),(.012,1),(.12,.6),(.5,0)));put(y,zz,.012,.33)
    fin(f'bullet_metal_{i}',limit(room(y,.12,.003,6000,.1,t=T),4),-3,['door skin','thin panel, exits behind','with a short ricochet'][i-1],fade=.08)
seed('bg');T=.42;y=z(T);put(y,fried(.00016),0,.8);put(y,hit(.1,'pane',1,click=1),0,1);put(y,nb(.1,2500,None,.012),0,.7);y=sat(y,2.4)
tm=poiss(34,.006,.30,2.2);y+=scatter(T,tm,.75*G.r.uniform(.2,1,34)*np.exp(-tm/.13),['glass'],(.7,1.3))
fin('bullet_glass_1',limit(y,4),-3,'window takes a round',fade=.08)
for i in (1,2):
    seed(f'cas{i}');T=.42;y=z(T);b=u(3300,3500) if i==1 else u(4000,4300)
    tm=bounce(0,[.115,.085][i-1],[.62,.70][i-1],[4,5][i-1])
    for j,t0 in enumerate(tm):
        q=np.array([1,1.012,1.47,2.02,2.61,3.3])*b*u(.985,1.015);modal(y,t0,q,np.array([.034,.03,.028,.022,.016,.01])*u(.8,1.3),np.array([.8,.6,.7,.55,.4,.3])*G.r.uniform(.4,1.2,6)*(.66**j))
        put(y,hit(.02,'brick',1.6,click=.5),t0,.35*.6**j)
    if i==2: put(y,but(noise(.12),3500,8000)*bell(.12,.05,.03)*(1+np.sin(2*np.pi*70*tt(N(.12)))),.24,.02) # rolls off
    fin(f'casing_{i}',nrm(y),-14,'brass on tarmac; already quiet',fade=.05)
save_manifest()

from lib import *
import sys
def out(y,rt=0,wet=0,lo=250,hi=4000,pre=.012,n=None,seed=9):
    """optional room, then a hard length so the memory budget is known"""
    if wet: y=y*1.0+0; h=ir(rt,R(seed),lo,hi,pre); w=conv(y,h,n or len(y)+len(h)); y=np.pad(y,(0,max(0,len(w)-len(y))))[:len(w)]+wet*w
    return y[:n] if n else y
def cry(sec,f,a,forms,**k):
    n=N(sec); return voice(curve(f,n,.012),curve(a,n,.006),[(curve(p,n,.012) if isinstance(p,list) else p,b,g) for p,b,g in forms],**k)
@sound('shot',['Gull: one long falling keeow.','Gull: three quick laughs.','Gull: thin mewing call, further off.'])
def gull():
    F=[([(0,1500),(.1,2700),(.45,2000)],900,1),(3900,1300,.55),(1250,500,.5)]
    a=cry(.5,[(0,760),(.05,1130),(.16,1290),(.30,1080),(.5,760)],[(0,0),(.018,.8),(.12,1),(.3,.75),(.5,0)],F,tilt=.35,jit=.016,jrate=90,breath=.13,sub=np.concatenate([np.full(N(.2),.12),np.full(N(.5)-N(.2),.45)]),growl=(95,.25),seed=3)
    b=np.zeros(N(.62))
    for i,(t,p) in enumerate(((0,1.0),(.19,1.07),(.385,.98))): c=cry(.17,[(0,820*p),(.035,1330*p),(.1,1180*p),(.17,800*p)],[(0,0),(.010,.9),(.06,1),(.12,.6),(.17,0)],F,tilt=.3,jit=.02,jrate=90,breath=.15,sub=.3,growl=(110,.3),seed=5+i); add(b,c,t,(.85,1,.8)[i])
    c=cry(.6,[(0,930),(.1,1450),(.3,1530),(.45,1330),(.6,1180)],[(0,0),(.05,.6),(.2,1),(.4,.7),(.6,0)],[([(0,1700),(.25,3000),(.6,2300)],1000,1),(1500,600,.6)],tilt=.6,jit=.012,breath=.10,sub=.08,seed=9)
    return [out(a,.5,.22,500,4000,.03,N(.60)),out(b,.4,.18,500,4000,.03,N(.66)),out(c,.7,.4,500,3200,.04,N(.68))]
@sound('shot',['Sea lion: one fat bark.','Sea lion: quick double bark.','Sea lion: long complaining bark with a wobble.'])
def sealion():
    def bark(d,p,s,l=1): return cry(d,[(0,250*p),(.04,400*p),(d*.5,430*p),(d,270*p)],[(0,0),(.014,.9),(d*.3,1),(d*.65,.7),(d,0)],[([(0,480),(d*.35,880*l),(d,520)],260,1),([(0,1200),(d*.35,1650*l),(d,1250)],420,.75),(2750,700,.35)],tilt=.35,jit=.03,jrate=120,breath=.22,sub=.55,growl=(62,.35),seed=s)
    a=bark(.33,1,11); b=np.zeros(N(.48)); add(b,bark(.2,1.16,12,1.1),0,.9); add(b,bark(.235,1.05,13),.235,1)
    n=N(.52); c=cry(.52,[(0,230),(.06,350),(.16,335),(.24,385),(.32,330),(.4,360),(.52,215)],[(0,0),(.02,.9),(.12,1),(.2,.7),(.26,1),(.33,.65),(.39,.85),(.52,0)],[([(0,450),(.12,800),(.24,650),(.34,820),(.52,480)],260,1),([(0,1150),(.2,1500),(.52,1150)],420,.7),(2600,700,.32)],tilt=.35,jit=.035,jrate=120,breath=.25,sub=.6,growl=(55,.45),seed=14)
    return [out(np.tanh(2*x/np.abs(x).max()),.35,.16,300,2500,.02,N(q)) for x,q in((a,.42),(b,.54),(c,.58))]
@sound('shot',['Wild parrot: harsh rattling screech.','Wild parrot: two-note squeal with a chirp.'])
def parrot():
    F=[(2600,1100,1),(4300,1500,.8),(1500,600,.35)]
    a=cry(.34,[(0,1500),(.04,2150),(.2,1950),(.34,1500)],[(0,0),(.008,1),(.2,.9),(.34,0)],F,tilt=.15,jit=.05,jrate=300,breath=.28,sub=.5,growl=(74,.85),seed=21)
    b=np.zeros(N(.40)); add(b,cry(.13,[(0,1700),(.05,2900),(.13,2300)],[(0,0),(.008,1),(.08,.8),(.13,0)],F,tilt=.3,jit=.03,jrate=200,breath=.2,sub=.3,growl=(120,.45),seed=22),0,.8)
    add(b,cry(.22,[(0,2500),(.06,3100),(.12,2450),(.22,1700)],[(0,0),(.01,1),(.12,.9),(.22,0)],F,tilt=.3,jit=.035,jrate=250,breath=.2,sub=.4,growl=(90,.6),seed=23),.165,1)
    return [out(a,.35,.18,700,5000,.02,N(.40)),out(b,.35,.18,700,5000,.02,N(.46))]
@sound('shot',['Pigeon: rolling coo.','Pigeon: shorter coo with an answering lift.'])
def pigeon_coo():
    F=[(430,260,1),(860,300,.30),(1350,500,.10)]
    a=np.zeros(N(.74)); add(a,cry(.42,[(0,350),(.1,430),(.3,455),(.42,395)],[(0,0),(.05,.7),(.2,1),(.36,.7),(.42,0)],F,tilt=.55,jit=.008,breath=.10,growl=(27,.8),seed=31),0); add(a,cry(.28,[(0,390),(.07,470),(.28,350)],[(0,0),(.04,.9),(.15,.8),(.28,0)],F,tilt=.6,jit=.006,breath=.12,seed=32),.445,.9)
    b=np.zeros(N(.56)); add(b,cry(.16,[(0,380),(.16,430)],[(0,0),(.04,.8),(.16,0)],F,tilt=.55,jit=.006,breath=.12,seed=33),0,.7); add(b,cry(.34,[(0,410),(.1,520),(.34,400)],[(0,0),(.05,1),(.2,.8),(.34,0)],F,tilt=.55,jit=.008,breath=.1,growl=(31,.65),seed=34),.19)
    return [out(np.tanh(1.6*x/np.abs(x).max()),.2,.12,300,1800,.01,len(x)) for x in(a,b)]
@sound('shot','Pigeon taking off: wing claps speeding away, feathers whistling.')
def pigeon_fly():
    r=R(41); y=np.zeros(N(.72)); t=0
    for i in range(9):
        a=(.85,1,.95,.8,.62,.46,.32,.2,.12)[i]; h=N(.075); x=T(h); w=r.normal(size=h); f=(950 if i<4 else 700)*r.uniform(.9,1.1)
        c=svf(w,f*2.2*np.exp(-x/.02)+f*.8,.9,'bp')*decay(h,.045,.0015 if i<4 else .008); c+= .5*bp(w,1500,5000,1)*decay(h,.012,.0005)*(i<5)+.12*np.sin(2*pi*(260*x-500*x*x))*decay(h,.05,.003)
        c+=.035*np.sin(2*pi*np.cumsum(1900+500*np.sin(pi*x/.075))/SR)*np.hanning(h); add(y,np.tanh(1.6*c/np.abs(c).max()),t,a) if t<.64 else None; t+=.082-.0022*i+r.uniform(-.004,.004)
    return out(y,.25,.15,500,4000,.01,N(.70))
@sound('shot',['Big dog, one deep woof.','Middling dog, sharp bark.','Little yapper, double.'])
def dog_bark():
    def b(d,f,l,s,g): return cry(d,[(0,f*.62),(.03,f*1.12),(d*.45,f),(d,f*.5)],[(0,0),(.007,1),(d*.35,.9),(d*.7,.35),(d,0)],[([(0,500*l),(d*.3,950*l),(d,520*l)],330*l,1),([(0,1300*l),(d*.3,1750*l),(d,1300*l)],520*l,.8),(2900*l,900,.4)],tilt=.4,jit=.035,jrate=150,breath=.32,sub=.45,growl=(g,.35),seed=s)
    a=b(.24,215,.82,51,48); c=b(.18,390,1.0,52,80); d=np.zeros(N(.32)); add(d,b(.105,820,1.45,53,120),0,.9); add(d,b(.12,900,1.5,54,120),.165)
    return [out(np.tanh(2.2*x/np.abs(x).max()),.45,.2,300,3000,.025,N(q)) for x,q in((a,.36),(c,.32),(d,.38))]
@sound('shot','Alley cat: a yowl that climbs, opens and sags into a growl.')
def cat():
    y=cry(.86,[(0,430),(.15,560),(.4,770),(.55,740),(.72,520),(.86,390)],[(0,0),(.05,.5),(.3,.9),(.45,1),(.7,.6),(.86,0)],[([(0,650),(.2,900),(.42,1500),(.62,1150),(.86,650)],330,1),([(0,2500),(.2,2300),(.42,2100),(.86,1700)],420,.8),(3700,800,.4)],tilt=.3,jit=.014,jrate=70,breath=.10,sub=curve([(0,.05),(.3,.1),(.5,.45),(.86,.8)],N(.86)),growl=(58,.35),seed=61)
    return out(np.tanh(1.6*y/np.abs(y).max()),.5,.2,400,3500,.03,N(.90))
@sound('shot',['Duck: one blunt quack.','Duck: two quacks, falling.'])
def duck():
    def q(d,f,s): return cry(d,[(0,f*.9),(.03,f*1.08),(d,f*.82)],[(0,0),(.008,1),(d*.6,.85),(d,0)],[([(0,900),(d*.4,1350),(d,1000)],380,1),(2450,500,.8),(3600,800,.35),(520,300,.25)],tilt=.05,jit=.03,jrate=100,breath=.18,sub=.25,growl=(f/6,.35),seed=s)
    a=q(.2,265,71); b=np.zeros(N(.36)); add(b,q(.15,290,72),0); add(b,q(.17,250,73),.18,.8); return [out(np.tanh(1.8*x/np.abs(x).max()),.25,.12,400,3500,.015,N(z)) for x,z in((a,.26),(b,.42))]
@sound('shot','Crow: one torn caw.')
def crow():
    y=cry(.36,[(0,470),(.05,590),(.2,560),(.36,430)],[(0,0),(.012,.9),(.15,1),(.28,.7),(.36,0)],[([(0,1100),(.1,1650),(.36,1250)],500,1),(2700,800,.6),(850,300,.4)],tilt=.1,jit=.055,jrate=220,breath=.38,sub=.75,growl=(66,.6),seed=81); return out(np.tanh(2*y/np.abs(y).max()),.6,.25,500,3500,.03,N(.5))
def reed(f,n,r,bright,wob=.002):
    """big air horn: many harmonics with a brassy bump, slow drift, breath"""
    ff=f*(1+wob*smooth_noise(n,r,3)); ph=2*pi*np.cumsum(ff)/SR; y=np.zeros(n)
    for k in range(1,34): fk=k*np.mean(f); y+=np.cos(k*ph+.35*k*k/12)/k**.55*(1+1.6*np.exp(-.5*(np.log2(fk/430)/.5)**2)+.6*np.exp(-.5*(np.log2(fk/1100)/.35)**2))/np.sqrt(1+(fk/bright)**4)
    return y/y.std()
@sound('shot','The bay foghorn: a high note, then a lower one that grunts off, rolling back from the far hills. Signature sound.')
def foghorn():
    n=N(3.5); r=R(91); y=np.zeros(n)
    a=N(.95); f1=curve([(0,150),(.10,164),(.85,164),(.95,158)],a,.03); y[:a]+=reed(f1,a,r,1500)*curve([(0,0),(.10,.75),(.3,1),(.82,.95),(.95,0)],a,.03)
    b=N(1.05); s=N(1.0); f2=curve([(0,112),(.08,123),(.82,122),(.95,104),(1.05,88)],b,.03); y[s:s+b]+=1.15*reed(f2,b,r,1300)*curve([(0,0),(.08,.8),(.25,1),(.85,.95),(1.05,0)],b,.03)
    y=sat(y*.45,1.5,asym=.15); air=lp(r.normal(size=n),700)*np.abs(lp(np.abs(y),12)); y+=.25*air
    e=y*.55
    for d,g,c in((.31,.34,1100),(.58,.30,850),(.93,.26,650),(1.37,.20,520)): q=np.zeros(n); q[N(d):]=lp(y,c,2)[:n-N(d)]; e+=g*q
    e=e+.8*conv(y,ir(3.2,r,110,1100,.06),n); e=hp(lp(e,2600,1),95,2); e=e/np.abs(e).max(); return np.tanh(1.3*e)
def bell(n,f,ratios,amps,t60,r,strike=.5,hard=5000):
    y=modal(n,f*np.array(ratios),amps,t60,r,.0003); d=f*np.array(ratios); y+=.55*modal(n,d*1.0035,amps,np.array(t60)*.8,r,.0003); h=N(.006); y[:h]+=strike*bp(r.normal(size=h),1800,hard+3000,1)*decay(h,.005,.0001); return y
@sound('shot',['Conductor bell: ding, ding-ding ... ding.','Conductor bell: short answer, di-ding ding.'])
def cable_bell():
    r=R(101); o=[]
    def hit(g,f=1): m=N(.9); return bell(m,1175*f,[.5,1,1.006,1.51,2.03,2.72,3.55,4.6],[.28,1,.6,.45,.55,.40,.28,.14],[.7,.62,.55,.42,.36,.24,.16,.1],r,.9)*g
    for pat,L in((((0,1),(.27,.75),(.385,.95),(.66,1)),1.05),(((0,.7),(.105,.95),(.33,1)),.80)):
        y=np.zeros(N(L)+N(.9))
        for t,g in pat:
            i=N(t+r.uniform(-.004,.004)*(t>0)); y[i:]*=.62; add(y,hit(g*r.uniform(.95,1.05)),i/SR)      # clapper damps what still rings
        o.append(out(np.tanh(1.1*y/np.abs(y).max()),.5,.16,700,5000,.02,N(L)))
    return o
@sound('shot','Freighter horn: low chord with a rattling edge, harbour behind it.')
def ship_horn():
    n=N(1.5); r=R(111); a=N(1.15); e=curve([(0,0),(.07,.8),(.2,1),(1.0,.97),(1.15,0)],a,.02); y=np.zeros(n)
    for f,g in((98,1),(123.8,.75),(147.6,.55)): y[:a]+=g*reed(curve([(0,f*.95),(.09,f),(1.15,f*.985)],a,.02),a,r,1300,.0015)*e
    y=sat(y*.35,2.0,asym=.2); z=np.zeros(n); d=N(.24); z[d:]=lp(y,1300)[:n-d]; y=y+.22*z+.45*conv(y,ir(1.4,r,180,1600,.04),n); return hp(y,85,2)
@sound('shot',['Thunder close by: torn crack, then the roll walking off.','Thunder far away: only the roll, in slow lumps.'])
def thunder():
    r=R(121); n=N(3.4); t=T(n); y=np.zeros(n)
    for tm,g,d in((0,.8,.05),(.022,.5,.03),(.047,1,.09),(.095,.6,.05),(.14,.95,.16),(.23,.5,.10),(.33,.6,.2)):
        h=N(d*2.2); x=T(h); w=r.normal(size=h); e=decay(h,d,.0004); add(y,(1.0*svf(w,5200*np.exp(-x/(d*.4))+380,.7,'lp')+.9*svf(w,900*np.exp(-x/d)+160,1.2,'bp'))*e,tm,g)
    for _ in range(90): tm=abs(r.normal())*.14; h=N(.012); add(y,bp(r.normal(size=h),900,6000,1)*decay(h,.009,.0002),tm,r.uniform(.2,1.1)*np.exp(-tm/.2))   # tearing
    def roll(lobes,cut,seed):
        q=R(seed); e=np.zeros(n)
        for tm,g,w1,w2 in lobes: e+=g*np.where(t<tm,np.exp(-((t-tm)/w1)**2),np.exp(-(t-tm).clip(0)/w2))
        e*=np.exp(.22*smooth_noise(n,q,9)); w=q.normal(size=n); z=svf(w,cut*np.exp(-t/2.2)*(.6+.5*e/e.max()),.8,'lp')*1.0+1.3*svf(q.normal(size=n),150+60*np.exp(-t),1.0,'bp'); return hp(z,48,2)*e
    a=y/np.abs(y).max()+0; rl=roll([(.25,1,.12,.35),(.75,.75,.2,.3),(1.25,.8,.2,.4),(1.95,.5,.25,.35),(2.6,.3,.25,.4)],620,5); a=1.0*a+.36*rl/np.abs(rl).max(); a=a+.55*conv(a,ir(2.4,r,70,1500,.05),n)*.9; a=np.tanh(2.4*a/np.abs(a).max())
    b=1.0*roll([(.35,.7,.22,.3),(.8,1,.22,.45),(1.5,.7,.25,.4),(2.15,.75,.25,.35),(2.8,.35,.25,.35)],800,6); b=b/np.abs(b).max(); b=b+.8*conv(b,ir(2.2,r,70,800,.05),n); b=np.tanh(2.6*b/np.abs(b).max())
    f=curve([(0,1),(2.5,1),(3.4,0)],n,.2); return [a*f,hp(lp(b,1500,1),95,1)*f]
@sound('shot','Church bell over the roofs, one stroke.')
def church_bell():
    n=N(1.6); r=R(131); y=bell(n,392,[.5,1,1.19,1.5,2.0,2.51,2.67,3.01,4.1,5.4],[.6,.8,.75,.35,1,.35,.3,.35,.2,.1],[3.5,2.4,1.9,1.4,1.5,.9,.8,.7,.4,.25],r,.5,3500); y=lp(y,4800,1); y=np.tanh(1.8*y/np.abs(y).max()); return out(y,1.6,.45,250,2500,.05,n)*curve([(0,1),(1.0,1),(1.6,0)],n,.1)
@sound('shot','A siren some streets away, passing: pitch sinks, houses smear it.')
def distant_siren():
    n=N(2.9); t=T(n); r=R(141); s=.5-.5*np.cos(2*pi*(t/1.35)); dop=1.035-.07/(1+np.exp(-(t-1.5)/.22)); f=(620*(1250/620)**s)*dop; ph=2*pi*np.cumsum(f)/SR
    y=sum(np.sin(k*ph)/k**1.1 for k in range(1,6)); y=sat(y*.3,1.5); e=.12+.88/(1+((t-1.5)/.62)**2); y=y*e*(1+.25*smooth_noise(n,r,5)).clip(.3,1.8)
    y=lp(hp(y,450),1500,2); y=.28*y+conv(y,ir(1.5,r,400,1700,.03),n); return y*curve([(0,.15),(.35,1),(2.2,1),(2.9,0)],n,.1)
@sound('shot',['Car horn a few streets off: an impatient long one.','Car horn a few streets off: two short pips.'])
def distant_horn():
    r=R(151); o=[]
    for fs,pat,L in(((392,494),((0,.34),),.68),((437,370),((0,.09),(.17,.13)),.62)):
        y=np.zeros(N(L))
        for t0,d in pat:
            h=N(d+.03); x=T(h); v=sum(np.sin(2*pi*f*k*x*(1+.001*k)+r.uniform(0,6))/k**.6*(1+1.2*np.exp(-.5*(np.log2(f*k/2000)/.5)**2)) for f in fs for k in range(1,14)); add(y,v*curve([(0,0),(.012,1),(d,.95),(d+.025,0)],h,.004),t0)
        y=sat(y/y.std()*.4,1.4); y=lp(y,1700,2); o.append(.4*y+.9*conv(y,ir(.95,r,300,2000,.02),len(y)))
    return o
@sound('shot',['Busker drums: open tone, ghost, tone.','Busker drums: low tone, slap, roll-off.'])
def busker_bongo():
    r=R(161); o=[]
    def hit(f,g,slap=0,d=.16):
        h=N(.3); x=T(h); ph=2*pi*np.cumsum(f*(1+.12*g*np.exp(-x/.012)))/SR; y=np.sin(ph)*decay(h,d,.0006)+.55*np.sin(1.59*ph+1)*decay(h,d*.5,.0005)+.4*np.sin(2.14*ph+2)*decay(h,d*.38,.0005)+.25*np.sin(2.9*ph)*decay(h,d*.25)+.3*np.sin(.62*ph)*decay(h,d*.6,.003)
        w=r.normal(size=h); return g*(y*(1-.35*slap)+(.5+1.3*slap)*bp(w,900,4500,1)*decay(h,.010+.012*slap,.0002)+.25*bp(w,300,900,1)*decay(h,.03))
    for pat in(((0,430,1,0),(.115,430,.3,.2),(.23,430,.8,0),(.345,322,.95,0)),((0,322,1,0),(.17,440,.85,1),(.285,430,.4,.1),(.342,430,.55,.1))):
        y=np.zeros(N(.62)); [add(y,hit(f,g,s)[:N(.62)-N(t)],t) for t,f,g,s in pat]; o.append(out(np.tanh(1.5*y/np.abs(y).max()),.4,.2,300,3500,.02,N(.62)))
    return o
@sound('shot',['Battered street piano, a middling note (E4-ish).','Battered street piano, low note (B2-ish) with a buzzing string.','Battered street piano, high note (G#5-ish), clacky.'])
def street_piano():
    r=R(171); o=[]
    for f,d,buzz,L in((329.0,1.5,.1,.85),(122.0,2.4,.45,.95),(824,.8,.05,.7)):
        n=N(L); t=T(n); y=np.zeros(n); B=.0009*(f/300)**1.1+.0003
        for det,g in((1,1),(1.0052,.8),(.9925,.6)):
            for k in range(1,int(9500/f)+1):
                fk=f*det*k*np.sqrt(1+B*k*k); 
                if fk>9500: break
                a=(1 if k>1 else .7)*abs(np.sin(pi*k/8.3))**.5/k**.85*np.exp(-fk/5200)/(1+(140/fk)**2); p=r.uniform(0,6.28); y+=g*a*(np.sin(2*pi*fk*t+p)*(.75*10**(-3*t/(d/(1+.16*k)*.55))+.25*10**(-3*t/(d/(1+.05*k)*1.6))))
        y/=np.abs(y).max(); y[:N(.0035)]*=.5-.5*np.cos(pi*np.arange(N(.0035))/N(.0035)); bz=np.clip(np.abs(y)-.12,0,1)*np.sign(y); y=y+buzz*hp(np.tanh(9*bz),900)*.6
        h=N(.07); kn=modal(h,[165,310,540,980],[1,.8,.6,.3],[.06,.045,.03,.02],r)*.16+.16*bp(r.normal(size=h),700,3200,1)*decay(h,.012,.0003); y[:h]+=kn; y=sat(y/np.abs(y).max(),2.4,asym=.1)
        y=cfilt(np.pad(y,(0,2000)),band(110,5200,1,0,[(480,.25,4),(1300,.3,4),(850,.12,-4)]))[:n]; o.append(out(y,.45,.16,250,3000,.015,n)*curve([(0,1),(L*.6,1),(L,0)],n,.05))
    return o
@sound('shot','Bus kneeling: valve clack, big sneeze of air, sputter.')
def bus_airbrake():
    n=N(.80); r=R(181); t=T(n); w=r.normal(size=n); e=curve([(0,0),(.012,1),(.10,.8),(.35,.42),(.62,.12),(.80,0)],n,.004)*(1+.18*smooth_noise(n,r,60)*(t>.25)); y=svf(w,900+2900*np.exp(-t/.22)+500,.9,'bp')*1.0+.4*bp(w,2500,7000,1)*np.exp(-t/.16)+.5*svf(r.normal(size=n),620+500*np.exp(-t/.15),3,'bp'); y*=e
    h=N(.06); y[:h]+=.35*modal(h,[240,610,1480],[1,.7,.4],[.05,.035,.02],r)*np.abs(y).max(); 
    for tm,g in((.60,.35),(.665,.22)): h=N(.04); i=N(tm); y[i:i+h]+=g*bp(r.normal(size=h),900,4000,1)*decay(h,.03,.002)*np.abs(y).max()
    y=np.tanh(2.2*y/np.abs(y).max()); return out(y,.35,.15,400,4000,.02,n)
@sound('shot','Dustbin lid dropped: clang, then wobbling faster and faster to rest.')
def garbage_lid():
    n=N(.88); r=R(191); y=np.zeros(n+N(.5)); f0=310; ra=np.array([1,1.41,1.93,2.47,3.12,3.9,4.85,6.1,7.7,9.6]); t=0; gap=.17; i=0
    while t<.78:
        g=1.0 if i==0 else .62*(.84**i); h=N(.45); a=r.uniform(.4,1,10)*ra**-.35*(1.0 if i else .9); q=modal(h,f0*ra*(1+.01*r.normal(size=10)),a,(.5 if i==0 else .22)*ra**-.55,r,.0003); m=N(.012); q[:m]+=1.3*bp(r.normal(size=m),700,6000,1)*decay(m,.010,.0002); add(y,q,t,g); t+=gap; gap=max(.026,gap*.80); i+=1
    y=np.tanh(1.8*y/np.abs(y).max()); return out(y,.35,.15,400,4500,.02,n)
@sound('shot','Our crossing signal: a woody tok that chirps upward, twice.')
def crosswalk_beep():
    y=np.zeros(N(.30))
    for t0,p in((0,1),(.125,1.19)):
        h=N(.10); x=T(h); ph=2*pi*np.cumsum(1080*p*(1+.42*(x/.1)**.7))/SR; v=(np.sin(ph)+.33*np.sin(3*ph)+.18*np.sin(5*ph))*curve([(0,0),(.003,1),(.05,.7),(.1,0)],h,.002); m=N(.03); v[:m]+=.5*modal(m,[760,1900],[1,.5],[.02,.012]); add(y,v,t0)
    y=sat(y*.6,1.4); y=lp(hp(y,600),5000); return out(y,.2,.14,700,4000,.012,N(.30))
if __name__=='__main__': run(sys.argv[1:] or None)

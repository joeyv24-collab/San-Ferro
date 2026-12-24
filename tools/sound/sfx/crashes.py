from lib import *
from bodies import thud
def crumple(t,t1,n,s,p=1.6,kinds=('panel','tin'),slope=1.0,ct=.0003):  # folding sheet metal: bursts of buckling clicks through a shared panel
    y=z(t);f,ta,am=mat('panel',s,40);tm=poiss(n,0,t1,p)
    for q in tm:   # power-law sizes; every buckle wakes a different subset of the panel's modes
        a=min(1,.10*(G.r.pareto(1.3)+.4))*np.exp(-slope*q/t1);w=am*G.r.uniform(0,1,len(am))**2/(1+(f*ct*u(.2,1.4))**2)
        modal(y,q,f*u(.96,1.04),ta*u(.3,.8),w*a,bend=u(0,.05),bendt=.02)
    return nrm(y)
def screech(t,f0,f1,q=9,rate=55):  # stick-slip metal on metal
    r=np.abs(but(noise(t),None,rate,1));r/=r.mean();x=noise(t)*r;c=gpts(t,(0,f0),(t,f1))*(1+.05*but(noise(t),None,20,1)/.02)
    c=np.clip(c,200,12000);y=svf(x,c,q,'bp')+.7*svf(x,c*1.83,q,'bp')+.5*svf(x,c*2.71,q,'bp');return nrm(y)
def spin(t,t0,t1,s,rate0,rate1):  # hub cap or lid settling: impacts speed up as it falls flat
    y=z(t);f,ta,am=mat('hub',s);q=t0;k=0
    while q<t1:
        x=(q-t0)/(t1-t0);a=(1-x)**.8*(.75+.25*(k%2))
        modal(y,q,f*(1+.012*(-1)**k),ta*(.22+.35*x),am*a*G.r.uniform(.5,1.2,len(f))/(1+(f*.00008)**2));q+=1/(rate0*(rate1/rate0)**(x**1.6));k+=1
    return nrm(y)
# ---------------- explosions
def boom(name,T,spec):
    seed(name);y=z(T)
    # crack: two fronts, bright shred
    put(y,sat(mix(.1,nrm(fried(spec['t0'])),(nb(.1,1500,None,.012),0,1.3),(nrm(fried(spec['t0']*1.6)),spec['gap'],.7),(nb(.09,900,8000,.016),spec['gap'],1.1)),2.6),0,.95)
    # fireball: noise whose top end collapses, with secondary gulps
    env=sum(g*np.where(tt(N(T))>=a,1-np.exp(-np.clip(tt(N(T))-a,0,9)/.006),0)*np.exp(-np.clip(tt(N(T))-a,0,9)/d) for a,g,d in spec['gulps'])
    fb=svf(noise(T),gpts(T,(0,6500),(.09,2600),(.45,850),(1.2,330),(T,170)),.9,'lp');fb/=fb[:N(.3)].std()
    tur=np.abs(but(noise(T),None,28,1));tur/=tur.mean()
    b=np.tanh(1.5*fb*env*(.55+.45*tur));put(y,b,.002,.85)
    # chest: falling knock, made audible on small speakers by folding it
    ch=np.sin(2*np.pi*np.cumsum(38+spec['ch']*np.exp(-tt(N(T))/.07))/SR)*expd(T,.22,.002);put(y,np.tanh(3.5*ch+.4)-np.tanh(.4),.002,.55)
    # crackle in the flames
    cr=z(T);
    for q in poiss(spec['ncr'],.05,1.3,1.4): put(cr,nb(u(.004,.014),u(700,1800),u(3500,9000),u(.001,.004)),q,u(.2,1)*np.exp(-q/.5))
    y+=.5*cr
    y=taps(limit(y,4,rel=.08),spec['ech'],T)
    # debris: chunks, sheet metal, glass, each falling later and lighter
    d=z(T)
    for kinds,n,a,b0,g,s in spec['deb']:
        tm=poiss(n,a,b0,1.0);x=(tm-a)/(b0-a);d+=scatter(T,tm,g*G.r.uniform(.15,1,n)**1.7*np.sin(np.pi*np.clip(x*.8+.15,0,1)),kinds,s)
    y=y*pts(T,(0,1),(.7,.85),(T,.45))+1.5*d
    fin(name,limit(room(y,.9,.02,2600,.2,t=T),3.5,rel=.08),-1,spec['note'],fade=.5,hp=38)
boom('explosion_1',2.25,dict(t0=.0011,gap=.021,gulps=[(0,1.0,.16),(.075,.8,.24),(.21,.45,.42)],ch=130,ncr=60,ech=[(.19,.30,1300),(.37,.2,800)],
  deb=[(['brick'],34,.40,1.75,.26,(.4,1.1)),(['panel','tin'],11,.45,1.5,.34,(.7,1.4)),(['glass'],30,.35,1.5,.13,(.6,1.2))],note='car goes up: crack, two gulps of fire, metal and glass come down'))
boom('explosion_2',2.35,dict(t0=.0016,gap=.034,gulps=[(0,.9,.12),(.05,1.0,.20),(.16,.7,.30),(.33,.35,.5)],ch=105,ncr=45,ech=[(.14,.35,1100),(.29,.25,900),(.48,.12,600)],
  deb=[(['brick'],58,.45,1.9,.30,(.3,.9)),(['wood','plastic'],18,.5,1.7,.26,(.7,1.3)),(['panel'],5,.7,1.6,.36,(.5,.9))],note='bigger and duller: masonry and timber rain'))
seed('exfar');T=1.9;src=mix(.7,(but(sat(nrm(fried(.004)),2),None,900),0,.6),(svf(noise(.7),gpts(.7,(0,900),(.7,260)),.9,'lp')*4*expd(.7,.13,.006),0,1))
ch=np.sin(2*np.pi*np.cumsum(46+70*np.exp(-tt(N(.7))/.08))/SR)*expd(.7,.16,.004);put(src,np.tanh(3*ch+.4)-np.tanh(.4),0,.5)
L=taps(sat(src,2),[(.21,.62,700),(.40,.42,560),(.66,.28,450),(.98,.14,380)],T);L=room(L,1.5,.05,700,.32,8,.15,120,t=T)
fin('explosion_far_1',sat(tilt(L,5,350),1.8),-4,'streets away, rolls round the hills; play at -8 to -12 dB',fade=.7,hp=60)
# ---------------- light bumps
for i,p in enumerate([dict(kn=1.0,n=26,t1=.16,sc=(2300,1500,.30),pl=1.0,s=1.0),dict(kn=.8,n=12,t1=.10,sc=(1500,2600,.42),pl=.6,s=1.25),dict(kn=1.0,n=40,t1=.22,sc=(3100,1900,.20),pl=1.3,s=.82)],1):
    seed(f'cl{i}');T=.52;y=z(T)
    put(y,thud(.2,210*p['s'],110*p['s'],.04,2.5,.9),0,.9*p['kn']);put(y,hit(.2,'plastic',.62*p['s'],click=.4,ct=.0002),0,.9*p['pl'])
    put(y,crumple(.4,p['t1'],p['n'],1.1*p['s']),.002,.95)
    f0,f1,l=p['sc'];q=screech(l,f0,f1);put(y,q*pts(l,(0,.2),(l*.25,1),(l,0)),[.03,.0,.05][i-1],[.34,.55,.22][i-1])
    if i==3: y+=scatter(T,bounce(.12,.09,.6,4),[.25,.18,.12,.08,.05],['plastic'],(1.2,1.5))        # trim clip skitters off
    fin(f'crash_light_{i}',limit(tilt(tilt(room(y,.18,.004,4200,.16,t=T),4,600),[4,2,4][i-1],2200),4),-2.5,['bumper knock and a short scrape','glancing scrape first','bumper pops, trim falls off'][i-1],fade=.1)
# ---------------- heavy
def heavy(name,T,p):
    seed(name);y=z(T)
    put(y,thud(.4,p['f'],p['f']*.42,.10,3.2,.95),0,1.0);put(y,nb(.2,250,2200,.045,.0006,1),0,.9);put(y,nb(.05,1500,9000,.006),0,.7)
    put(y,crumple(.8,p['c'],p['n'],p['s'],1.8,slope=1.6),.0005,1.25)
    put(y,hit(.5,'panel',p['s']*.8,40,click=.3,ct=.00025),.001,.7);y=sat(y,2.4)
    if p.get('second'): a,g=p['second'];put(y,sat(mix(.4,(thud(.3,170,80,.06,2.8),0,1),(crumple(.4,.16,40,p['s']*1.2),0,1.1)),2),a,g)
    k=p['glass'];tm=.012+poiss(k[0],0,k[1],2.4);y+=scatter(T,tm,k[2]*G.r.uniform(.15,1,k[0])*np.exp(-tm/(k[1]*.55)),['glass','glass','pane'],(.6,1.25))
    tm=poiss(p['bits'],.18,min(T-.15,.95),1.0);y+=scatter(T,tm,.28*G.r.uniform(.2,1,p['bits'])*np.exp(-tm/.6),['plastic','tin'],(.8,1.7))
    if 'hub' in p: a,b,s,g,r0,r1=p['hub'];q=screech(.12,1700,2300,5,90);put(y,spin(T,a,b,s,r0,r1),0,g)
    if 'groan' in p: a,l,f0,f1,g=p['groan'];put(y,screech(l,f0,f1,14,35)*bell(l,l*.35,l*.25),a,g)
    fin(name,limit(room(y,.35,.008,3600,.18,t=T),6,rel=.05),-1,p['note'],fade=.12)
heavy('crash_heavy_1',1.3,dict(f=190,c=.38,n=110,s=.9,glass=(70,.55,.55),bits=9,hub=(.42,1.24,1.0,.42,7,26),note='full crumple, glass, hub cap settles'))
heavy('crash_heavy_2',1.1,dict(f=160,c=.50,n=150,s=.72,second=(.13,.75),glass=(34,.40,.42),bits=12,groan=(.34,.5,900,620,.22),note='two-stage hit, bonnet folds and groans'))
heavy('crash_heavy_3',1.15,dict(f=220,c=.26,n=80,s=1.12,glass=(120,.80,.70),bits=8,hub=(.30,.98,1.28,.34,9,34),note='sharper, windscreen heavy, small cap rolls'))
# ---------------- glass and street furniture
for i in (1,2):
    seed(f'gs{i}');T=.78;y=z(T);put(y,fried(.0003),0,.6);put(y,hit(.2,'pane',[1,.7][i-1],click=1),0,1.0);put(y,nb(.2,[2000,1300][i-1],None,.022),0,.7)
    if i==2: put(y,hit(.2,'pane',.85,click=1),.045,.8);put(y,nb(.1,1800,None,.012),.045,.5)
    y=sat(y,2.2);n=[80,60][i-1];tm=.01+poiss(n,0,.62,[1.7,1.3][i-1]);y+=scatter(T,tm,[.75,.5][i-1]*G.r.uniform(.1,1,n)**1.5*np.exp(-tm/[.22,.33][i-1]),['glass'],[(.65,1.3),(.45,1.0)][i-1])
    fin(f'glass_smash_{i}',limit(room(y,.2,.004,7000,.14,t=T),4),-2,['shop pane','thicker pane, cracks then drops'][i-1],fade=.15)
PB=[('wood',.95,dict(k=['wood'],n=16,s=(.6,2.0),t=.5)),('plastic',1,dict(k=['plastic'],n=11,s=(.6,1.5),t=.5)),('tin',.62,dict(k=['tin','pole'],n=8,s=(.6,1.2),t=.55))]
for i,(k,s,d) in enumerate(PB,1):
    seed(f'pb_{i}');T=.72;y=z(T);put(y,thud(.2,200,105,.035,2.4),0,.65);put(y,hit(.4,k,s*.7,click=.6,ct=.0001),0,1.0);put(y,hit(.3,k,s*1.3,click=.6),.006,.8)
    if i==1:
        for q in poiss(26,.0,.09,1.2): put(y,nb(.012,u(500,1500),u(3500,8000),u(.0008,.003)),q,u(.2,1))    # splinters
        put(y,hit(.2,'wood',1.7,click=1),.028,.9)
    if i==2: put(y,svf(noise(.12),gpts(.12,(0,900),(.12,420)),4,'bp')*expd(.12,.03,.002)*2.5,.004,.7);put(y,hit(.2,'plastic',.45,click=.2),.15,.6)   # hollow bin, then it lands
    if i==3: put(y,crumple(.3,.12,30,1.5),.002,.8);y+=.42*spin(T,.24,.68,.8,8,24)*pts(T,(0,1),(.24,1),(.68,.3))
    y=sat(y,2.0);n=d['n'];tm=poiss(n,.07,d['t'],1.1);y+=scatter(T,tm,.55*G.r.uniform(.2,1,n)*np.exp(-tm/.3),d['k'],d['s'],(.00002,.00015))
    fin(f'prop_break_{i}',limit(tilt(room(y,.18,.004,4200,.15,t=T),[2,4,0][i-1]),4),-2.5,['timber: bench, fence, crate','plastic: bin, cone, barrier','metal: sign, news box'][i-1],fade=.1)
seed('thing');T=.26;y=z(T);put(y,thud(.2,230,150,.03,2.2,.9),0,1.0);f,ta,am=mat('pole',.72,11);put(y,nrm(ring(T,f,ta*.30,am*np.r_[.45,np.ones(10)]/(1+(f*.0002)**2),bend=.03,bendt=.006)),0,.8);put(y,nb(.04,900,5000,.004),0,.4)
fin('thing_hit_1',limit(tilt(room(y,.14,.004,3200,.16,t=T),3),4),-4,'dull knock on a post',fade=.1)
save_manifest()

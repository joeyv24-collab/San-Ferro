from lib import *
from bodies import thud,cloth
# tuned metal: small bell with a slightly split fundamental
def bellm(t,f,d,bright=1.0,strike=.25):
    q=np.array([.5,1,1.003,2.0,2.76,4.07,5.4,6.8]);a=np.array([.12,1,.55,.34,.42*bright,.24*bright,.18*bright,.1*bright]);y=ring(t,f*q,d*np.array([.9,1,.95,.5,.42,.25,.16,.1]),a)
    if strike: put(y,nb(.01,3000,None,.0015),0,strike)
    return nrm(y)
def coins(t,times,g,s=(.85,1.25)): return scatter(t,times,g,['coin'],s)
# ---- cash: drawer key, spring, bell, money settling. bell notes sit in the UI key (C minor pentatonic)
for i,(n1,n2,gap) in enumerate([(1567.98,2093.0,.085),(1864.66,2349.3*.8909,.075)],1):
    seed(f'cash{i}');T=.78;y=z(T)
    put(y,hit(.1,'latch',.72,click=.6),0,.75);put(y,hit(.1,'wood',1.35,click=.1),.001,.55);put(y,thud(.1,230,140,.016),0,.4)
    sl=svf(noise(.09),gpts(.09,(0,900),(.09,2200)),1.5,'bp');put(y,nrm(sl*pts(.09,(0,.2),(.075,1),(.09,0))),.012,.16)
    put(y,bellm(.65,n1,.17,.9),gap,.62);put(y,bellm(.65,n2,.20,.7),gap+.045,.5);put(y,hit(.1,'latch',1.0,click=.3),gap,.35)
    y+=coins(T,gap+[.11,.15,.20,.27][:3+i%2] if False else np.array([.11,.155,.215,.30])[:5-i]+gap,np.array([.30,.24,.18,.12])[:5-i])
    y+=cloth(T,gap+.10,.05,2500,9000,.05,150);fin(f'cash_{i}',limit(room(y,.28,.006,6500,.16,t=T),2),-5,'register: key, bell, coins',fade=.15)
seed('coins');T=.58;tm=np.r_[0,.035,.085,bounce(.13,.095,.72,6)];fin('coins_1',limit(room(coins(T,tm,np.r_[.9,.6,.8,.6*.8**np.arange(7)]*G.r.uniform(.6,1.1,len(tm)))+scatter(T,tm,.18*np.ones(len(tm)),['wood'],(1.2,1.8)),.15,.004,7000,.12,t=T),2),-8,'loose change',fade=.12)
# ---- cloth, bags, phone, tools
def bag(t,ts,lo): 
    y=z(t)
    for tm,g,f in ts: put(y,thud(.22,f*1.7,f,.05,2,1.1),tm,g);put(y,nb(.08,lo,2600,.018,.001,1),tm,.5*g)
    return y
seed('bagd');T=.42;y=bag(T,[(0,1,85),(.055,.4,115)],300)+cloth(T,.05,.04,500,4500,.3,70)+cloth(T,.17,.05,800,6000,.10,60);y+=scatter(T,bounce(.012,.045,.8,4),[.16,.12,.08,.05,.03],['latch'],(1.2,1.6))
fin('bag_drop_1',limit(tilt(room(y,.13,.004,3200,.14,t=T),3),4),-4,'canvas holdall, buckle',fade=.1)
seed('bagl');T=.40;y=cloth(T,.06,.045,500,5000,.55,75)+cloth(T,.19,.05,900,7000,.40,110)+cloth(T,.29,.04,700,4500,.22,60);y+=scatter(T,np.array([.10,.128,.215,.25]),[.4,.25,.3,.15],['latch'],(1.2,1.7));put(y,thud(.12,190,130,.025),.235,.4)
fin('bag_lift_1',limit(room(y,.10,.003,4500,.1,t=T),3),-8,'grab, strap, on the shoulder',fade=.08)
def bar(t,f,d,bright=1.0):  # glassy phone bar
    return ring(t,[f,f*2.0,f*3.93,f*6.2],[d,d*.5,d*.22,d*.1],[1,.22,.25*bright,.08*bright])
seed('ph');T=.92;y=z(T);x=tt(N(T))
for a,l in ((0,.17),(.23,.17)):
    b=N(l);q=tt(b);e=(1-np.exp(-q/.018))*np.clip((l-q)/.025,0,1);f=172*(1-.25*np.exp(-q/.03));p=2*np.pi*np.cumsum(f)/SR
    m=np.tanh(2.5*np.sin(p)+.6);c=np.clip(np.sin(p),.55,1)-.55;ch=svf(np.diff(c,append=0)*300+noise(l)*(c>.12)*.8,1900,2.5,'bp')+.7*svf(noise(l)*(c>.1),3600,3,'bp')    # the case chattering on the table
    put(y,(.42*svf(m,360,1.2,'bp')+.35*svf(m,860,2,'bp')+.75*ch)*e,a,1.9)
put(y,bar(.4,1244.5,.13),.45,.50);put(y,bar(.4,1864.7,.19),.555,.55)
fin('phone_buzz_1',room(y,.2,.005,6000,.14,t=T),-8,'two buzzes then Eb6, Bb6',fade=.15)
seed('ps');T=.32;y=z(T);w=svf(noise(.2),gpts(.2,(0,800),(.2,4200)),2.2,'bp');put(y,w/w.std()*bell(.2,.10,.05,.6),0,.10);put(y,bar(.25,1864.7,.05),.0,.35);put(y,bar(.25,2489.0,.08),.085,.5)
fin('phone_send_1',room(y,.18,.005,6000,.15,t=T),-10,'message away',fade=.1)
seed('cam');T=.24;y=z(T)
for tm,g,s in ((0,.6,1.35),(.012,1,.85),(.098,.8,1.05),(.108,.6,1.5)): put(y,hit(.08,'latch',s,click=.7),tm,g);put(y,hit(.06,'plastic',1.3*s,click=0),tm,.4*g)
put(y,thud(.08,330,220,.012),.012,.4);put(y,but(noise(.07),2500,9000,1)*pts(.07,(0,.3),(.05,1),(.07,0)),.03,.05);put(y,svf(osc(gpts(.1,(0,540),(.1,700)),.1),2600,3,'bp')*pts(.1,(0,0),(.02,1),(.1,0)),.115,.06)
fin('camera_shutter_1',limit(room(y,.09,.003,5500,.12,t=T),7),-6,'mirror up, curtain, mirror down',fade=.05)
seed('sp');T=.98;y=z(T);f,ta,a=mat('tin',.9,14)
for j,(tm,g) in enumerate([(0,1),(.062,.75),(.128,1),(.176,.6),(.232,.85)]): modal(y,tm,f*u(.97,1.03),ta*.55,a*g*G.r.uniform(.3,1,14)/6);put(y,hit(.05,'coin',.85,click=.6),tm,.33*g)
h=noise(.66);h=svf(h,gpts(.66,(0,3000),(.04,5200),(.5,4700),(.66,3400)),.9,'bp')+.35*svf(h,1500,1.5,'bp');tu=1+.18*but(noise(.66),None,45,1)/.02*.2;put(y,h/h.std()*tu*pts(.66,(0,0),(.006,1.25),(.05,1),(.56,.9),(.62,.3),(.66,0)),.31,.20)
put(y,hit(.05,'plastic',1.6,click=.5),.308,.35);put(y,hit(.05,'plastic',1.4,click=.4),.925,.2)
fin('spray_1',limit(room(y,.08,.003,6000,.08,t=T),2),-7,'ball rattle 0-0.28 s, then 0.6 s of paint',fade=.05)
seed('ke');T=.46;tm=np.sort(np.r_[0,.02,.05,.11,.13,.19,.235,.25,.31]);y=scatter(T,tm,np.array([1,.6,.8,.5,.9,.7,.8,.4,.35]),['coin','latch','coin'],(.62,1.05))+.0;y+=scatter(T,tm[::2],.4*np.ones(5),['latch'],(1.2,1.8))
fin('keys_1',limit(room(y,.10,.003,7000,.1,t=T),2),-9,'key ring',fade=.1)
seed('db');T=.62;x=tt(N(T));lo=pts(T,(0,0),(.10,0),(.14,1),(.52,.85),(.56,0),(T,0));f=gpts(T,(0,120),(.07,290),(.12,300),(.17,205),(.52,190),(T,90))*(1+.03*but(noise(T),None,18,1)/.02*.5)
m=osc(f,T)+.6*osc(f*2.51,T,'pulse');m=np.tanh(1.5*m);ch=np.clip(np.sin(2*np.pi*np.cumsum(f*.17)/SR),0,1)**2     # the bit grabbing once per flute
y=.40*svf(m,1300,1.2,'bp')+.25*svf(m,3100,2,'bp')+lo*(.5+.9*ch)*(.55*svf(noise(T),2700*(1+.05*np.sin(40*x)),5,'bp')+.4*svf(noise(T),6100,4,'bp')+.45*svf(noise(T)*ch,820,3,'bp'))
y*=pts(T,(0,.15),(.03,.7),(.12,.8),(.15,1),(.53,.95),(T,0));y+=.5*scatter(T,poiss(22,.14,.55),G.r.uniform(.1,.5,22),['tin'],(1.4,2.4));fin('drill_bite_1',limit(room(y,.1,.003,5000,.1,t=T),3),-5,'spin up, bites the steel, lets go; repeatable',fade=.05)
seed('sc');T=.11;y=z(T);put(y,hit(.1,'latch',1.5,click=.5),0,.8);put(y,hit(.1,'wood',2.6,ct=.00005,click=0),.0005,.4);put(y,hit(.09,'pole',2.2,ct=.00006,click=0),.0005,.28);fin('safe_click_1',room(y,.07,.003,5000,.12,t=T),-10,'one tumbler; small and close',fade=.04)
seed('so');T=1.15;y=z(T)
put(y,hit(.2,'latch',.62,click=.5),0,.6);put(y,thud(.2,220,120,.035,2.6),.002,.7)                                      # handle
for tm,g in ((.13,.7),(.165,.55),(.20,.75)): put(y,hit(.3,'pole',.62,ct=.0002,click=.3),tm,.5*g);put(y,thud(.2,180,95,.04,2.6),tm,.8*g)     # bolts draw
cr=svf(osc(gpts(.62,(0,74),(.2,98),(.42,83),(.62,64))*(1+.09*but(noise(.62),None,35,1)/.02*.25),.62),gpts(.62,(0,420),(.3,760),(.62,480)),5,'bp')+.5*svf(noise(.62),620,9,'bp');put(y,nrm(cr)*bell(.62,.26,.17),.30,.34)
a=svf(noise(.75),gpts(.75,(0,300),(.3,850),(.75,350)),1,'bp');put(y,nrm(a)*bell(.75,.25,.18),.28,.16)
put(y,thud(.3,150,72,.07,2.6),.90,.55);put(y,hit(.24,'panel',.55,ct=.0008),.90,.4);fin('safe_open_1',limit(tilt(room(y,.4,.010,2800,.2,t=T),2),4),-3,'handle, three bolts, heavy door swings to its stop',fade=.15)
# ---- alarm bell: electric hammer on a gong, exactly one second long and periodic
seed('ab');rate=15;L=SR;y=np.zeros(L*4);q=np.array([1,1.007,1.52,2.31,2.33,3.42,4.7,6.1])*880;ta=np.array([.30,.28,.2,.15,.14,.09,.06,.04]);a=np.array([.5,.4,.55,.8,.6,.6,.4,.25])
v=G.r.uniform(.8,1.1,(rate,8));dt=G.r.uniform(-.0015,.0015,rate);hh=[nb(.012,2000,9000,.002) for _ in range(rate)];tp=[hit(.03,'latch',1.1,click=.2) for _ in range(rate)]
for k in range(4*rate): 
    j=k%rate;t0=max(0,k/rate+dt[j]+.002);modal(y,t0,q,ta,a*v[j]*.2,ph=np.zeros(8));put(y,hh[j],t0,.25);put(y,tp[j],t0,.18)
y=np.tanh(1.6*y[2*L:3*L]/np.abs(y[2*L:3*L]).max());fin('alarm_bell_1',y,-4,'bank bell; loop is exactly 32000 samples; -4 dB in game',loop=True)
save_manifest()

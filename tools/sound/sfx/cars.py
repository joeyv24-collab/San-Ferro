from lib import *
from bodies import thud,cloth
def clunk(t,f0,f1,s,lat,g=1.0):  # car hardware: latch jaws, then sheet metal and foam taking the weight
    y=z(t)
    for tm,a,k in lat: put(y,hit(min(t,.12),'latch',k,click=.5),tm,a)
    return y
# doors
seed('do');T=.42;y=z(T);y+=clunk(T,0,0,1,[(0,.45,1.3),(.030,.8,.9),(.038,.5,1.5)]);put(y,thud(.12,240,150,.02),.031,.55);put(y,hit(.2,'panel',1.1,ct=.0004,click=0),.032,.4)
w=svf(noise(.3),gpts(.3,(0,420),(.15,900),(.3,500)),1.2,'bp');put(y,w/w.std()*bell(.3,.10,.05),.06,.075)     # seal lets go, hinge breathes
h=svf(osc(gpts(.17,(0,210),(.09,262),(.17,236))*(1+.02*but(noise(.17),None,40,1)/.03),.17),1150,5,'bp');put(y,nrm(h*bell(.17,.09,.035)),.12,.07)
put(y,thud(.12,170,110,.025,2,.7),.29,.26);fin('door_open_1',limit(room(y,.10,.003,3500,.10,t=T),4),-6,'handle, latch, hinge, check strap',fade=.08)
for i,(f0,f1,s,gap,lat) in enumerate([(205,92,1.0,.011,1.0),(175,78,.8,.017,.82)],1):
    seed(f'dc{i}');T=.38;y=z(T)
    put(y,svf(noise(.012),900,1,'bp')*pts(.012,(0,.1),(.010,1),(.012,0)),0,.10)                                # air squeezed out just before
    t0=.010;put(y,thud(.3,f0,f1,.075,2.6,.8),t0,1.0);put(y,hit(.3,'panel',.75*s,36,click=.15,ct=.0006),t0,.85)
    put(y,hit(.1,'latch',.8*lat,click=.6),t0+.002,1.1);put(y,hit(.1,'latch',1.25*lat,click=.4),t0+gap,1.1);put(y,hit(.1,'latch',.95*lat,click=.3),t0+gap*2.4,.3)
    if i==2: put(y,hit(.1,'plastic',1.1,ct=.0001),.095,.45);put(y,hit(.1,'plastic',1.3,ct=.0001),.117,.3)           # something in the door pocket
    fin(f'door_close_{i}',limit(tilt(room(sat(y,2.0),.13,.004,3500,.14,t=T),5.5,900),4),-3,['saloon, solid','older car, door pocket rattles'][i-1],fade=.1)
# starter + first catch. idle fundamental (firing rate) given in the note for the engine loop
def firing(t,rate,g,body,rough=.12):   # exhaust pulses through pipe resonances
    n=N(t);x=np.zeros(n);p=0;k=0;cyl=1+rough*G.r.standard_normal(4)
    i=0
    while i<n:
        a=g[i]*cyl[k%4]*u(.9,1.1);m=min(N(.012),n-i);q=tt(m);w=fried(.0022,1.0,.012)[:m]*a+.6*a*G.r.standard_normal(m)*np.exp(-q/.005);x[i:i+m]+=w
        i+=max(1,int(SR/rate[i]*u(.985,1.015)));k+=1
    y=.45*x
    for f,q,a in body: y+=a*svf(x,f,q,'bp')
    return y
for i,p in enumerate([dict(T=.95,hz=300,comp=10.5,on=.50,r=[(0,16),(.10,34),(.22,62),(.45,46)],body=[(130,2.5,1.1),(320,2.2,1.0),(760,2,.8),(1900,1.5,.45)],s=1.0,n='idle ends at ~46 firings/s'),
                      dict(T=.95,hz=235,comp=8.0,on=.56,r=[(0,12),(.13,26),(.25,44),(.39,34)],body=[(95,2.5,1.2),(230,2.2,1.1),(540,2,.9),(1400,1.5,.5)],s=.8,n='V8-ish; idle ends at ~34 firings/s')],1):
    seed(f'cs{i}');T=p['T'];n=N(T);x=tt(n);on=p['on']
    comp=.5+.5*np.sin(2*np.pi*np.cumsum(p['comp']*(1+.25*np.clip(x/on,0,1.2)))/SR-1.2)       # pistons coming up on compression drag the motor
    f=p['hz']*(1-.13*comp)*(1-np.exp(-x/.035)*.8);e=pts(T,(0,1),(on+.02,1),(on+.09,0),(T,0))*(1-np.exp(-x/.004))
    m=np.tanh(1.6*(.6*osc(f,T)+.4*osc(f*3.02,T,'pulse')))*(.55+.45*comp)
    m=svf(m,900*p['s'],1.1,'bp')*1.0+.55*svf(m,2300*p['s'],2,'bp')+.35*but(noise(T),700,5000,1)*(.3+.7*comp)
    y=.40*nrm(m)*e
    put(y,hit(.1,'latch',.8*p['s'],click=.7),0,.75);put(y,thud(.1,220,140,.018),.001,.35);put(y,hit(.1,'latch',1.1,click=.3),on+.085,.22)  # solenoid in, pinion out
    L=T-on;r=gpts(L,*p['r']);g=pts(L,(0,.45),(.06,1.0),(.20,1.0),(L,.62));fr=firing(L,r,g,p['body'],.18)
    put(y,sat(but(fr,60),3.0,.2)*pts(L,(0,.8),(.05,1),(.2,.95),(L,.62)),on,1.0)
    put(y,but(noise(L),400,3000,1)*bell(L,.13,.07,1.6)*.12,on)                              # intake gasp
    fin(f'car_start_{i}',limit(tilt(room(y,.08,.004,3000,.08,t=T),4,700),7),-3,'starter then catch; crossfade the engine loop in over the last 80 ms; '+p['n'],fade=.05)
seed('hb');T=.36;y=z(T);tm=0;k=0;g=.040
while tm<.24: 
    put(y,hit(.06,'latch',1.15+.035*k,click=.6),tm,.75+.03*k);put(y,hit(.06,'plastic',1.4,click=0,ct=.0001),tm+.0015,.35);tm+=g*u(.92,1.08);g*=.93;k+=1
put(y,thud(.1,240,150,.018),tm+.012,.6);put(y,hit(.08,'latch',.7,click=.4),tm+.012,.7)
w=svf(noise(.27),gpts(.27,(0,1500),(.27,2400)),3,'bp');put(y,w/w.std()*pts(.27,(0,.5),(.24,1),(.27,0)),0,.035);fin('handbrake_1',limit(room(y,.07,.003,4000,.12,t=T),4),-6,'ratchet then the pawl sits',fade=.05)
seed('tr');T=.50;y=z(T);put(y,svf(noise(.016),700,1,'bp')*pts(.016,(0,.1),(.013,1),(.016,0)),0,.14);t0=.013
put(y,thud(.35,165,72,.10,2.8,.9),t0,1);f,ta,a=mat('panel',.62,38);put(y,nrm(ring(.4,f,ta*1.2,a/(1+(f*.0008)**2))),t0,.95);put(y,hit(.1,'latch',.7,click=.6),t0+.003,.7);put(y,hit(.1,'latch',1.1,click=.4),t0+.021,.45)
put(y,rn(.3,190,5,.09,.004),t0,.45);put(y,hit(.1,'tin',1.3,ct=.0002),t0+.09,.12);fin('trunk_1',limit(tilt(room(sat(y,2),.16,.005,3200,.18,t=T),5,900),4),-3,'boot lid shut, hollow',fade=.12)
# horns: a diaphragm slapping its stop, into a flared horn
def horn(t,fs,res,drive,att,rel,lo,wob=0):
    n=N(t);x=tt(n);y=np.zeros(n);e=np.clip(x/att,0,1)**.7*np.clip((t-x)/rel,0,1)
    for f in fs:
        fr=f*(1-.055*np.exp(-x/(att*.8)))*(1-.05*np.clip((x-(t-rel))/rel,0,1))*(1+.0016*np.sin(2*np.pi*5.5*x+u(0,6)))*(1+.002*but(noise(t),None,30,1)/.03)
        ph=2*np.pi*np.cumsum(fr)/SR+u(0,6);s=np.sin(ph);d=np.tanh(1.8*drive*(s-.35)*e)+.22*np.maximum(0,np.sin(ph+.4))**24*e*1.6     # stop contact adds a hard edge each cycle
        y+=d-d.mean()
    y+=.03*noise(t)*e;y=but(y,1500,None,1)*1.0+.10*y;o=.10*y
    for f,q,g in res: o+=g*svf(y,f,q,'bp')
    return but(o,lo)*np.minimum(1,e*3)
for i,(fs,res,dr,at,re,lo,nt) in enumerate([((349.2,440.0),[(1150,2,.8),(2450,3,.9),(3800,3,.35)],3.2,.018,.05,250,'saloon, major third (F4 A4)'),
      ((493.9,587.3),[(1500,2.5,.9),(3100,4,.9)],2.2,.012,.035,380,'small hatch, minor third (B4 D5)'),
      ((233.1,277.2,349.2),[(720,2,1.0),(1500,2.2,.8),(2600,3,.4)],4.2,.03,.075,150,'big old boat, minor triad (Bb3 Db4 F4)')],1):
    seed(f'hn{i}');y=horn([.45,.40,.50][i-1],fs,res,dr,at,re,lo);T=len(y)/SR+.12
    fin(f'horn_{i}',sat(room(y,.22,.008,3500,.16,t=T),1.5),-5,nt+'; play at -6 dB in traffic',fade=.06)
seed('al');T=.36;y=z(T)
for tm,f0,f1,g in ((0,1650,2550,.9),(.155,1650,2750,1)):
    l=.085;f=gpts(l,(0,f0),(l,f1));q=np.tanh(3*np.sin(2*np.pi*np.cumsum(f)/SR))*pts(l,(0,0),(.004,1),(.07,1),(l,0));put(y,svf(q,2300,1.2,'bp')+.35*q,tm,g)
put(y,hit(.12,'latch',.9,click=.3),.012,.35);put(y,thud(.1,260,170,.015),.012,.3);put(y,hit(.12,'latch',.8,click=.3),.168,.3)      # locks thunk along
fin('car_alarm_chirp_1',room(y,.25,.012,5000,.2,t=T),-9,'piezo chirp with the central locking under it',fade=.08)
# nitro, blow-off, gears
seed('ni');T=.56;x=tt(N(T));y=z(T);put(y,hit(.1,'latch',.9,click=.8),0,.55);put(y,thud(.2,200,85,.05,3),.004,.75)
gs=svf(noise(T),gpts(T,(0,1300),(.06,2600),(.35,5200),(T,6200)),1.0,'bp')+.7*svf(noise(T),gpts(T,(0,380),(.12,900),(T,1500)),1.4,'bp');y+=.32*gs/gs.std()*pts(T,(0,.2),(.02,1),(.16,.75),(.42,.6),(T,0))
f=gpts(T,(0,620),(.30,1750),(T,2350))*(1+.004*but(noise(T),None,60,1)/.03);wh=np.sin(2*np.pi*np.cumsum(f)/SR)+.4*np.sin(2*np.pi*np.cumsum(f*1.5)/SR)+.25*np.sin(2*np.pi*np.cumsum(f*2.01)/SR)
y+=.42*wh*pts(T,(0,0),(.12,.5),(.34,1),(T,0));rl=osc(gpts(T,(0,62),(T,104)),T);y+=.34*np.tanh(2*svf(but(rl,240,None,1),gpts(T,(0,300),(T,1300)),2,'lp'))*pts(T,(0,0),(.05,1),(.4,.8),(T,0))
fin('nitro_on_1',limit(but(room(y,.12,.004,5000,.1,t=T),110),4),-3,'valve, rush of gas, lift in the turbo',fade=.12)
seed('bo');T=.37;x=tt(N(T));ph=np.cumsum(gpts(T,(0,38),(T,21)))/SR;fl=np.clip(np.sin(2*np.pi*ph+1.2),0,1)**.8
y=svf(noise(T),gpts(T,(0,3400),(.1,2400),(T,1100))*(.75+.35*fl),1.8,'bp');y+=.55*svf(noise(T),gpts(T,(0,900),(T,480)),2,'bp');y=y/y.std()*(.12+fl)*pts(T,(0,1),(.05,.9),(T,.06));put(y,nb(.05,1200,8000,.009),0,3)
fin('blowoff_1',limit(room(y,.08,.003,5000,.1,t=T),3),-6,'dump valve flutter, 38 slowing to 21 Hz',fade=.08)
for i in (1,2):
    seed(f'ge{i}');T=.17;y=z(T);s=[1,.82][i-1];put(y,hit(.08,'latch',.8*s,click=.25,ct=.00008),0,.45);put(y,thud(.14,210*s,120*s,.026,2,.8),[.016,.026][i-1],1);put(y,hit(.12,'plastic',.7*s,click=.1,ct=.0002),[.016,.026][i-1],.7)
    put(y,hit(.08,'latch',.62*s,click=.2,ct=.0001),[.019,.031][i-1],.5);fin(f'gear_{i}',room(y,.07,.003,2600,.1,t=T),-9,'lever into gate',fade=.05)
save_manifest()

from lib import *
import sys
def horn_speaker(f,n,r,drive=2.2,echo=.35):
    """electronic siren: hard pulse wave through a compression horn, mild breakup, one slap from the houses"""
    ph=cphase(f); fi=f; y=np.zeros(n)
    for k in range(1,30):                              # pulse of 38% duty, band-limited; horn response applied exactly per partial
        fk=k*fi; m=np.clip((14500-fk)/2000,0,1)
        if m.max()==0: break
        H=1/np.sqrt(1+(480/fk)**4)/np.sqrt(1+(fk/4600)**4)*(1+1.1*np.exp(-.5*(np.log2(fk/1250)/.33)**2)+.9*np.exp(-.5*(np.log2(fk/2700)/.25)**2)-.35*np.exp(-.5*(np.log2(fk/1850)/.15)**2))
        y+=np.sin(pi*k*.38)/k*H*m*np.cos(k*ph)
    y=y/y.std()*.5; y=sat(y,drive,asym=.18); y+=.010*cnoise(n,r,band(1500,6000,1)); y=cfilt(y,band(420,6500,2))
    return y+echo*cconv(y,ir(.55,r,400,3000,.045))
@sound('loop','Police wail, one full rise and fall, horn-speaker grit and a street slap.')
def siren_wail():
    n=N(3.2); r=R(201); up=int(n*.40); s1=1-np.exp(-3.0*np.linspace(0,1,up)); s2=np.exp(-2.6*np.linspace(0,1,n-up)); s1/=s1[-1]; s2=(s2-s2[-1])/(s2[0]-s2[-1])
    s=np.concatenate([s1,s2]); w=np.zeros(n); w[:N(.09)]=np.hanning(N(.09)); s=np.roll(cconv(s,w/w.sum()),-N(.045)); s=(s-s.min())/(s.max()-s.min())
    return horn_speaker(560*(1480/560)**s,n,r)
@sound('loop','Police yelp, five fast sweeps to the loop.')
def siren_yelp():
    n=N(1.5); r=R(203); p=(np.arange(n)*5/n)%1; s=np.where(p<.42,(1-np.exp(-3*p/.42))/(1-np.exp(-3)),(np.exp(-2.6*(p-.42)/.58)-np.exp(-2.6))/(1-np.exp(-2.6)))
    w=np.zeros(n); w[:N(.022)]=np.hanning(N(.022)); s=np.roll(cconv(s,w/w.sum()),-N(.011)); return horn_speaker(600*(1500/600)**s,n,r,2.4,.28)
@sound('loop','Helicopter: two-blade thwop with slap, turbine whine, tail rotor.')
def heli():
    k=16; n=N(1.5); r=R(211); t=T(n); P=n/k/SR; b=np.zeros(n); g=np.zeros(n)
    for i in range(k):
        a=(1,.82)[i%2] if i<k-1 else .9; a*=r.uniform(.93,1.05); m=N(.085); x=T(m); tt=i*P+r.uniform(-.0012,.0012)
        th=np.sin(2*pi*np.cumsum(75+110*np.exp(-x/.018))/SR)*decay(m,.075,.004); add(b,1.25*th,tt,a)
        s=bp(r.normal(size=m),320,1700,1)*decay(m,.034,.0015); s2=svf(r.normal(size=m),1500*np.exp(-x/.03)+350,1.4,'bp')*np.exp(-((x-.028)/.017)**2)
        add(b,.62*s/s.std()*.28,tt+.004,a); add(b,.5*s2/s2.std()*.3,tt+.006,a); h=np.hanning(N(P*1.1)); add(g,h,tt-.012,a)
    b=sat(b,1.7)
    air=svf(cnoise(n,r),420+500*g.clip(0,1),.7,'bp',True)*(.25+.75*g); tail=sum(np.sin(2*pi*cyc(71,n)*q*t+q*q)/q**.7 for q in range(1,12)); tail=cfilt(tail,band(200,900,1))
    wh=sum(a*np.sin(cphase(f*(1+.0025*rnd(n,r,5,-1,1)))) for f,a in((2310,1),(2322,.5),(3465,.45),(4630,.25),(1155,.4))); jet=cnoise(n,r,band(1200,5200,1,0,[(2900,.25,5)]))
    y=mix(b,air,-3); y=mix(y,tail/9,-13); y=mix(y,wh*(.8+.2*g),-13); y=mix(y,jet*(.7+.3*g),-13); return cfilt(y,band(65,7500,1))
@sound('loop','Drift: several patches of rubber howling a little apart, stick-slip roughness, grit under it.')
def tyre_squeal():
    n=N(2.2); r=R(223); y=np.zeros(n); lv=np.zeros(n)
    for f0,a in((690,1),(815,.8),(1010,.55),(572,.6)):
        f=f0*(1+.085*rnd(n,r,2.2,-1,1)+.035*rnd(n,r,11,-1,1)+.010*cnoise(n,r,band(1,90,1)))
        ph=cphase(f)+.16*cnoise(n,r,band(20,260,1)); am=(.35+.65*rnd(n,r,5))*(1-.45*rnd(n,r,55)); v=np.zeros(n)
        for k in range(1,11):
            fk=k*f0; H=.55+1.0*np.exp(-.5*(np.log2(fk/950)/.45)**2)+.95*np.exp(-.5*(np.log2(fk/2200)/.40)**2); v+=H/k**.75*np.sin(k*ph+r.uniform(0,6))
        y+=a*am*v; lv+=a*am
    y=sat(y/y.std()*.6,1.6,asym=.2); lv/=lv.max()
    grit=cnoise(n,r,band(700,4200,1,-2))*rnd(n,r,70)**1.5*lv; rub=svf(cnoise(n,r),900+200*rnd(n,r,6,-1,1),2.2,'bp',True)*lv; low=cnoise(n,r,band(180,520,1))*rnd(n,r,40)
    y=mix(y,grit,-8); y=mix(y,rub,-7); y=mix(y,low,-9); y=cfilt(y,band(220,5600,1)); return y+.18*cconv(y,ir(.25,r,300,2500))
@sound('loop','Sliding on dirt or in the wet: low rubbing with stones and spray.')
def tyre_scrub():
    n=N(1.7); r=R(227); b=cnoise(n,r,band(170,850,1,-1,[(430,.4,4)]))*(.45+.7*rnd(n,r,26))*rnd(n,r,3,.8,1.1); y=b
    ks=[]
    for _ in range(24): h=N(.02); f=r.uniform(500,2400); ks.append((bp(r.normal(size=h),f*.7,f*1.5,1)+.6*np.sin(2*pi*f*T(h)))*decay(h,r.uniform(.006,.018),.0003))
    st=np.zeros(n)
    for h in ks: x=np.zeros(n); i=r.integers(0,n,int(16*n/SR)); x[i]=(1+r.pareto(1.8,len(i))).clip(1,6); st+=cconv(x,h)
    y=mix(y,st,-1); f=cphase(205*(1+.06*rnd(n,r,4,-1,1)))+.6*cnoise(n,r,band(10,120)); y=mix(y,sum(np.sin(q*f+q)/q**.7 for q in range(1,8))*rnd(n,r,9),-10)
    y=mix(y,cnoise(n,r,band(1200,4200,1))*rnd(n,r,18),-9); return cfilt(sat(y/y.std()*.4,1.2),band(130,5000,1))
@sound('loop','Tarmac at speed: tyre roar round 900 Hz, tread, body boom and wind.')
def road_roll():
    n=N(2.0); r=R(229); t=T(n); y=cnoise(n,r,band(300,1500,1,0,[(850,.45,5)]))*(.8+.35*rnd(n,r,28))+.55*cnoise(n,r,band(90,300,1,0,[(190,.25,5)]))*rnd(n,r,10,.6,1.2)
    tr=svf(cnoise(n,r),cyc(620,n),18,'bp',True); y=mix(y,tr,-9); y=mix(y,cnoise(n,r,band(1500,5000,1,-2)),-9)
    s=np.zeros(n)
    for i in range(13): h=N(.03); add(s,bp(r.normal(size=h),300,1600,1)*decay(h,.025,.001),(i+r.uniform(.1,.9))*n/13/SR,r.uniform(.5,1))
    return cfilt(mix(y,s,-7),band(85,6000,1))
@sound('loop','Car body along a wall: shrieking panel, chatter and grit.')
def metal_scrape():
    n=N(2.0); r=R(233); ch=.35+.9*rnd(n,r,45)*rnd(n,r,7,.5,1.1); x=cnoise(n,r)*ch; y=.30*cfilt(x,band(400,4500,1))
    for f,q,a in((430,14,.8),(760,22,.9),(1130,30,1),(1610,34,1),(2230,40,.85),(2950,40,.6),(3900,40,.35)): y+=a*svf(x,f*(1+.05*rnd(n,r,3,-1,1)+.012*rnd(n,r,30,-1,1)),q,'bp',True)*rnd(n,r,6,.15,1)*np.sqrt(q)*.55
    f=cphase(1370*(1+.10*rnd(n,r,2.5,-1,1)+.02*rnd(n,r,40,-1,1)))+.5*cnoise(n,r,band(20,200)); sq=sum(np.sin(k*f+k)/k**.8 for k in range(1,7))*rnd(n,r,5)**2*(.5+.5*rnd(n,r,60)); y=mix(y,sq,-3)
    im=np.zeros(n)
    for i in range(46): h=N(.07); g=r.uniform(260,520); add(im,modal(h,g*np.array([1,1.7,2.6,4.1]),[1,.8,.6,.4],[.06,.05,.03,.02],r)+.5*np.pad(bp(r.normal(size=64),1000,5000,1),(0,h-64)),(i+r.uniform(-.4,.4))*n/46/SR,r.uniform(.3,1))
    y=mix(y,im,-1); y=cfilt(sat(y/y.std()*.45,1.7),band(260,6500,1)); return y+.2*cconv(y,ir(.25,r,300,3500))
@sound('loop','Fire: breathing roar, crackle of mixed sizes, a few soft pops.')
def fire():
    n=N(2.6); r=R(239); g=.45+.6*rnd(n,r,6)*rnd(n,r,2,.6,1.1); y=1.0*cnoise(n,r,band(140,520,1,-2))*g+.45*svf(cnoise(n,r),700+500*rnd(n,r,8),.8,'bp',True)*g**1.5*1.6+.10*cnoise(n,r,band(1800,5000,1))*rnd(n,r,12)
    y+=.25*cnoise(n,r,band(200,900,1))*np.clip(rnd(n,r,22)-.45,0,1)*3
    c=np.zeros(n)
    for i in range(int(46*n/SR)):
        f=r.uniform(900,5200); h=N(.018); a=(.15*(1+r.pareto(1.3))); a=min(a,1.0); add(c,(bp(r.normal(size=h),f*.6,min(f*1.5,12000),1)*1.3+.5*np.sin(2*pi*f*T(h)))*decay(h,r.uniform(.002,.010),.0002),(i+r.uniform(-1.5,1.5))*n/SR/int(46*n/SR),a)
    for i in range(6):
        h=N(.05); f=r.uniform(350,800); add(c,(np.sin(2*pi*f*T(h)*(1-2*T(h)))+.7*bp(r.normal(size=h),500,2500,1))*decay(h,.035,.0004),(i+r.uniform(-.35,.35)+.5)*n/SR/6,r.uniform(.45,.65))
    c+=.25*cconv(c,ir(.2,r,400,4000)); return cfilt(mix(y,c,+2.0),band(110,8000,1))
@sound('loop','Water cannon: pressurised jet, gurgle in the nozzle, splatter where it lands.')
def hose():
    n=N(1.6); r=R(241); y=cnoise(n,r,band(700,4200,1,-1,[(1900,.5,4)]))*(.7+.45*rnd(n,r,30))
    y=mix(y,svf(cnoise(n,r),520+260*rnd(n,r,12,-1,1),3,'bp',True)*rnd(n,r,16),-6); s=np.zeros(n)
    for i in range(260): h=N(.03); f=r.uniform(600,2600); add(s,np.sin(2*pi*(f*T(h)+f*5*T(h)**2))*decay(h,r.uniform(.008,.025),.001)+.4*bp(r.normal(size=h),1000,4500,1)*decay(h,.008),r.uniform(0,n/SR),min(1.0,.25*(1+r.pareto(1.6))))
    y=mix(y,s,-1.5); y=mix(y,cnoise(n,r,band(160,420,1))*rnd(n,r,8,.5,1),-9); return cfilt(sat(y/y.std()*.35,1.0),band(170,6500,1,-.5))
@sound('loop','Small hull on the bay: hollow slaps, gulps under the planks, trickle.')
def boat_water():
    n=N(2.4); r=R(251); y=cnoise(n,r,band(260,1500,1,-2))*rnd(n,r,2.5,.35,1)*.8; s=np.zeros(n)
    for i in range(8):
        tm=(i+r.uniform(-.3,.3)+.5)*n/SR/8; a=r.uniform(.65,1); h=N(.22); x=T(h); f=r.uniform(190,330)
        hull=np.sin(2*pi*(f*x*(1+.9*x)))*decay(h,.13,.006)+.6*np.sin(2*pi*f*2.35*x+1)*decay(h,.08,.004)
        add(s,.9*hull+.8*svf(r.normal(size=h),1900*np.exp(-x/.05)+450,1,'bp')*decay(h,.16,.005),tm,a)
        for _ in range(9): h=N(.05); f=r.uniform(420,1700); add(s,np.sin(2*pi*(f*T(h)+f*r.uniform(3,9)*T(h)**2))*decay(h,r.uniform(.02,.045),.002),tm+r.uniform(.03,.28),a*r.uniform(.08,.34))
    y=mix(y,s,+2); return cfilt(y+.2*cconv(y,ir(.18,r,180,2000)),band(130,5000,1))
@sound('loop','The cable running in its slot: steel hum, strands ticking over the sheaves, a rattling pulley.')
def cable_car():
    k=9; n=N(1.7); r=R(257); t=T(n); y=np.zeros(n); wob=.12*np.sin(2*pi*cyc(1.0,n)*t)
    for q,a in((1,.5),(2,1),(3,.7),(4,.75),(5,.4),(6,.45),(8,.3),(10,.2),(13,.12)): y+=a*np.sin(2*pi*cyc(93,n)*q*t+q*wob*3+r.uniform(0,6))*(1+.3*rnd(n,r,6,-1,1))
    y=mix(y,svf(cnoise(n,r),760+60*rnd(n,r,5,-1,1),6,'bp',True)*(.6+.4*rnd(n,r,20)),-4); y=mix(y,cnoise(n,r,band(900,3000,1,-2))*rnd(n,r,28)**1.3,-8); c=np.zeros(n)
    for i in range(k):
        for o,g in((0,1),(.052,.55)):
            h=N(.07); f=(1240,1310,1190)[i%3]; q=modal(h,f*np.array([1,1.62,2.33,3.4]),[1,.7,.55,.3],[.045,.035,.02,.012],r)*.5; q+=.45*modal(h,[330,515],[1,.7],[.05,.04],r); m=N(.004); q[:m]+=.8*bp(r.normal(size=m),1500,6000,1)
            add(c,q,i*n/SR/k+o+r.uniform(-.006,.006),g*r.uniform(.65,1))
    for i in range(38): h=N(.02); add(c,modal(h,[r.uniform(1800,2600),r.uniform(3000,4000)],[1,.6],[.012,.008],r),(i+r.uniform(-.4,.4))*n/SR/38,r.uniform(.05,.22))
    y=mix(y,c,+3.5); y=cfilt(sat(y/y.std()*.3,1.1),band(230,6000,1)); return y+.3*cconv(y,ir(.3,r,250,2200))
@sound('loop','Neon sign: thin mains buzz with small flickers. Keep it low.')
def neon_buzz():
    n=N(1.6); r=R(263); t=T(n); f=cyc(120,n); ph=2*pi*f*t; y=np.zeros(n)
    for k in range(1,42): fk=k*f; y+=(1 if k%2 else .65)*np.exp(-.5*(np.log2(fk/900)/1.15)**2)*(1+.9*np.exp(-.5*(np.log2(fk/2100)/.22)**2))*np.sin(k*ph+r.uniform(0,6))*(1+.35*rnd(n,r,7,-1,1))
    fl=np.ones(n); 
    for tm in(.13,.21,.62,.98,1.05,1.37): h=N(r.uniform(.012,.035)); add(fl,-np.hanning(h),tm,r.uniform(.3,.65))
    sp=cnoise(n,r,band(1500,6000,1))*np.clip(np.sin(ph),.6,1)*(.25+.9*(1-fl)); y=y/y.std()*fl; y=mix(y,sp-sp.mean(),-7); return cfilt(y,band(170,6500,1))
@sound('loop','Spray can held down: throaty hiss with flutter, not white noise.')
def spray_loop():
    n=N(1.5); r=R(269); y=cnoise(n,r,band(1100,7000,1,-1,[(3100,.4,6),(5200,.25,3)]))*(.75+.4*rnd(n,r,38))*rnd(n,r,4,.88,1.08)
    y=mix(y,svf(cnoise(n,r),1250+120*rnd(n,r,9,-1,1),5,'bp',True)*rnd(n,r,30,.4,1),-6); y=mix(y,cnoise(n,r,band(350,800,1))*rnd(n,r,20),-10); return cfilt(y,band(350,8500,1))
if __name__=='__main__': run(sys.argv[1:] or None)

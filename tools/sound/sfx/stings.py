from lib import *
from ui import mal,hz,small,air
from goods import bellm,coins
from bodies import thud
def brass(ns,d,vel=1.0,scoop=.6,rel=.05,fall=0,swell=False,vib=1.0,wah=None):  # a small section: each note its own player
    T=d+rel+(.22 if fall else 0);n=N(T);x=tt(n);out=np.zeros(n)
    for nn in ns:
        f=hz(nn);y=np.zeros(n);dl=u(0,.007)
        for c in (-6,1,7):
            cents=-100*scoop*np.exp(-x/.022)*u(.7,1.2)+c+14*vib*np.sin(2*np.pi*u(5.2,5.9)*x+u(0,6))*np.clip((x-.22)/.3,0,1)+5*but(G.r.standard_normal(n),None,6,1)/.008*.5
            if fall: cents=cents-100*fall*np.clip((x-d)/.22,0,1)**1.4
            y+=osc(f*2**(cents/1200),T)
        a=np.clip((x-dl)/.012,0,1);e=a*np.clip((T-x)/(rel+(.22 if fall else 0)),0,1)
        e*=(.62+.38*np.exp(-x/.07)) if not swell else (.55+.45*np.exp(-x/.05)+.75*np.clip((x-.15)/(d-.15),0,1)**1.6)
        top=(1300+3600*vel*np.exp(-x/.09)+(2600*np.clip((x-.15)/(d-.15),0,1)**1.6 if swell else 500))*np.clip(.25+(x-dl)/.018,.25,1)
        if wah is not None: top=wah(x)
        y=svf(y,np.clip(top,200,9000),1.1,'lp');y=y+.55*svf(y,1250,2.2,'bp')+.35*svf(y,2500,2.5,'bp')
        out+=(y+.10*svf(G.r.standard_normal(n),2200,1,'bp')*np.exp(-x/.02))*e
    return np.tanh(1.1*out/(2.2*np.sqrt(len(ns))))*vel
def bass(n,d,slap=.6):
    f=hz(n);T=d+.05;x=tt(N(T));fr=f*(1+.02*np.exp(-x/.01));y=.7*osc(fr,T)+.5*osc(fr*1.003,T,'pulse',pw=.4);y=svf(y,gpts(T,(0,2600),(.07,900),(T,420)),1.6,'lp');y=np.tanh(1.8*y)+.6*np.sin(2*np.pi*np.cumsum(fr)/SR)
    y+=slap*nb(T,1200,6000,.006)*2;return nrm(y*np.clip((d+.05-x)/.05,0,1)*(.7+.3*np.exp(-x/.09)))
def kick(): y=sweep(.22,185,56,.02,.07);put(y,nb(.01,1500,7000,.002),0,.7);return sat(y,2.8,.15)
def snare(g=1): 
    y=nb(.2,1300,8500,.045,0,1)*1.3;put(y,ring(.12,[188,331,476],[.04,.028,.018],[1,.7,.4]),0,.8);put(y,nb(.03,900,5000,.005),0,1.2);return sat(y,2)*g
def hat(d=.018): return nrm(but(osc(5230,.1,'pulse')+osc(7411,.1,'pulse')+osc(9127,.1,'pulse')+2*noise(.1),7200)*expd(.1,d))
def clav(ns,d): 
    y=z(d+.05)
    for n in ns: e=nb(.004,300,7000,.0015);put(y,ks(e,hz(n),.985,.22,d+.05))
    y=nrm(y);q=.045;y=svf(y,gpts(d+.05,(0,900),(q,2600),(d+.05,800)),3,'bp')+.4*y;return nrm(y*np.clip((d+.05-tt(len(y)))/.03,0,1))
def crowdless_tail(y,T,g=.2,rt=.5,lp=4500): return room(y,rt,.012,lp,g,8,.03,220,t=T)
if __name__=='__main__':
    # ---- gambling
    seed('w1');T=.80;y=z(T)
    for tm,n,g in ((0,'G5',.8),(.085,'Bb5',.8),(.17,'Eb6',1),(.175,'G6',.6)): put(y,mal(n,.13),tm,g)
    y+=coins(T,np.array([.20,.26,.34,.40]),np.array([.55,.4,.45,.3]));fin('win_small_1',crowdless_tail(y,T,.15,.3),-7,'small win',fade=.15)
    seed('w2');T=1.45;y=z(T);s=.092
    for k,n in enumerate(['Eb5','G5','Bb5','Eb6','C6','Eb6','G6']): put(y,mal(n,.13),k*s,.75);put(y,bellm(.4,hz(n)*2,.08,.6,.05),k*s,.16)
    put(y,brass(['G4','Bb4','Eb5'],.10,.9),0,.5);put(y,brass(['Ab4','C5','F5'],.10,.9),4*s,.5);put(y,brass(['G4','Bb4','Eb5','G5'],.34,1.0,fall=3),6*s,.7);put(y,kick(),0,.6);put(y,snare(),4*s,.35);put(y,kick(),6*s,.7)
    tm=poiss(12,.62,1.2,1.2);y+=coins(T,tm,G.r.uniform(.2,.5,12));fin('win_mid_1',limit(crowdless_tail(y,T,.16,.4),3),-4,'good win',fade=.2)
    seed('jp');T=3.05;y=z(T);s=.0833
    scale=['Eb5','G5','Bb5','C6'];up=['F5','A5','C6','D6'];hi=['G5','B5','D6','E6'];top=['Bb5','Eb6','G6','Bb6']
    k=0
    for ch in (scale,up,hi,top):                      # each pass climbs a step
        for j in (0,1,2,3,2,1,2,3)[:8 if ch is not top else 4]:
            put(y,mal(ch[j],.10,1.2),k*s,.62);put(y,bellm(.3,hz(ch[j])*2,.06,.7,.05),k*s,.13);k+=1
    for a,ns in ((0,['G4','Bb4','Eb5']),(8,['A4','C5','F5']),(16,['B4','D5','G5'])): put(y,brass(ns,.11,1),a*s,.5);put(y,brass(ns,.09,.9),(a+3)*s,.42);put(y,kick(),a*s,.6);put(y,snare(),(a+4)*s,.38);put(y,kick(),(a+6)*s,.4)
    put(y,brass(['Bb4','Eb5','G5','Bb5'],.52,1.05,swell=True,fall=4),24*s,.8);put(y,kick(),24*s,.8);put(y,snare(),24*s,.4)
    # the machine's own bell and the tray filling up
    v=1/19.;q=np.array([1,1.006,2.02,2.74,4.1])*1864.7
    for j in range(int(2.55/v)): modal(y,.02+j*v,q,np.array([.09,.09,.05,.04,.02]),np.array([.6,.5,.5,.4,.25])*.13*u(.8,1.1)*(1 if j*v<2.1 else .6))
    tm=poiss(74,.35,2.75,.9);y+=coins(T,tm,G.r.uniform(.12,.42,74),(.7,1.3));y+=scatter(T,tm[::3],G.r.uniform(.05,.2,len(tm[::3])),['tin'],(1.0,1.6))
    fin('jackpot_1',limit(crowdless_tail(y,T,.15,.45),4,rel=.06),-2,'slot machine pays out: climbing mallets, machine bell, tray of coins, brass',fade=.25)
    # ---- mission passed. 116 bpm, ii-V-I into Eb after a C minor vamp
    seed('mp');T=3.6;s=60/116/4;sw=lambda k:k*s+(.016 if k%2 else 0);br=z(T);rh=z(T);bs=z(T)
    Cm=['Bb3','Eb4','G4','D5'];Fm=['Ab3','Eb4','G4','C5'];Bb=['Ab3','D4','G4','C5'];Eb=['G3','Bb3','F4','C5','Eb5'];
    for k,ns,d,v in ((0,Cm,.10,1),(3,Cm,.09,.9),(10,Fm,.10,.95),(12,Bb,.17,1)): put(br,brass(ns,d,v),sw(k),1)
    for k,n,d in ((6,'G4',.09),(7,'Bb4',.09),(8,'C5',.17)): put(br,brass([n,n[:-1]+str(int(n[-1])-1)],d,1,scoop=.9),sw(k),.85)
    put(br,brass(Eb,1.05,1,swell=True),sw(14),1.0);put(br,brass(['Bb3','Eb4','G4','Bb4','Eb5'],.10,1.15,fall=5),sw(24),1.15)
    for k,n,d in ((0,'C2',.14),(2,'C3',.06),(3,'C2',.10),(5,'Bb1',.08),(6,'C2',.10),(8,'Eb2',.10),(9,'E2',.09),(10,'F2',.14),(12,'Bb1',.12),(13,'Bb2',.08),(14,'Eb2',.30),(17,'Eb3',.07),(18,'Bb1',.12),(20,'Eb2',.12),(21,'G2',.10),(22,'Ab2',.10),(23,'Bb2',.10),(24,'Eb2',.30)): put(bs,bass(n,d),sw(k),.9)
    for k in (0,3,6,10,14,17,20,24): put(rh,kick(),sw(k),.95)
    for k,g in ((4,.9),(12,.9),(20,.75),(22,.45),(23,.7),(24,1.0),(7,.18),(9,.2),(15,.15)): put(rh,snare(),sw(k),g)
    for k in range(24): put(rh,hat(.012 if k%4!=2 else .035),sw(k),(.26,.13,.30,.13)[k%4])
    put(rh,hat(.05),sw(24),.35)
    for k,ns in ((2,['G4','Bb4']),(5,['G4','C5']),(7,['Bb4','Eb5']),(9,['G4','Bb4']),(11,['Ab4','C5']),(13,['Ab4','D5']),(16,['G4','C5']),(17,['Bb4','Eb5']),(19,['G4','C5']),(21,['Bb4','Eb5'])): put(rh,clav(ns,.07),sw(k),.42)
    for j,n in enumerate(['Bb5','C6','Eb6','G6','Bb6']): put(rh,mal(n,.16),sw(14)+.05+j*.052,.22)
    y=nrm(br)*1.0+.62*bs/np.abs(bs).max()+.62*nrm(rh);y=tilt(peak(y,3000,2,.8),4,1700);fin('mission_pass_1',limit(crowdless_tail(y,T,.17,.55,5000),4.5,rel=.07),-1,'116 bpm, C minor vamp then Fm9 Bb13 Eb; music should duck ~12 dB under it',fade=.3)
    # ---- wasted: everything runs down
    seed('wa');T=2.6;x=tt(N(T));y=z(T)
    sl=2**(-(3.2*np.clip((x-.25)/2.3,0,1)**1.5)/12)*(1+.004*np.sin(2*np.pi*1.7*x)+.0025*np.sin(2*np.pi*4.3*x))
    for n,g,a in (('C3',1,0),('G3',.75,0),('Db4',.42,.10),('Eb4',.5,.0),('Ab4',.26,.35)):
        for c in (-9,0,8): y+=g*osc(hz(n)*sl*2**(c/1200),T)*np.clip((x-a)/.05,0,1)
    y=np.tanh(.35*y);y=svf(y,gpts(T,(0,2600),(.35,1300),(1.3,700),(T,240)),1.5,'lp');y+=.6*svf(y,520,2,'bp');y=nrm(y)*pts(T,(0,.7),(.06,1),(.5,.72),(1.6,.5),(T,0))*.62
    put(y,thud(.8,150,48,.42,3.2,.7),0,.95);put(y,nrm(ring(1.6,np.array([1,1.41,1.93,2.62,3.37,4.5,5.9])*196,np.array([.7,.6,.5,.4,.3,.2,.14]),[.5,.6,.8,.7,.6,.5,.4],bend=-.0)),0,.34)     # hit and a dark gong
    for tm,g in ((.95,.55),(1.17,.38),(1.95,.33),(2.17,.2)): put(y,thud(.25,130,72,.07,2.6,.6),tm,g)                                       # heart giving up
    for tm,n,g in ((.55,'G5',.20),(1.02,'Eb5',.17),(1.60,'Db5',.13)): f=hz(n)*sl[N(tm)];put(y,ring(.9,[f,f*1.005,f*2.76],[.3,.3,.1],[1,.8,.2]),tm,g*.6)
    cr=z(T);
    for q in poiss(26,.1,2.4): put(cr,nb(.003,1500,7000,.0006),q,u(.1,.5))
    y+=.10*cr;fin('wasted_1',sat(tilt(room(y,1.1,.03,2200,.28,8,.09,130,t=T),4,650),1.7),-2,'slow, low, tape running down',fade=.45,hp=42)
    # ---- busted: bars, cuffs, two notes that know better
    seed('bu');T=2.05;y=z(T)
    f,ta,a=mat('pole',.8,18);cl=nrm(ring(1.2,f,ta*1.9,a/(1+(f*.00012)**2)));put(y,cl,0,.75);put(y,thud(.4,190,82,.09,3,.9),0,.9);put(y,hit(.15,'latch',.7,click=.8),.002,.6);put(y,cl,.075,.28)
    y=limit(room(y,.9,.02,3000,.30,8,.07,150,t=T),3)*.85
    for j in range(7): put(y,hit(.05,'latch',1.5+.05*j,click=.5),.30+.024*j,.26)
    m=lambda x:500+1900*np.exp(-((x-.09)/.07)**2)
    put(y,brass(['Eb3','Bb3','Gb4'],.15,1,wah=m),.62,.62);put(y,kick(),.62,.5);w2=lambda x:380+1900*np.exp(-((x-.10)/.09)**2)+500*np.exp(-((x-.62)/.16)**2)
    put(y,brass(['C3','G3','Eb4'],.80,1.05,scoop=1.0,wah=w2,vib=1.8,rel=.2),.88,.80);put(y,bass('C2',.55,.4),.88,.42);put(y,kick(),.88,.65);put(y,bass('Eb2',.12,.4),.62,.36)
    fin('busted_1',limit(tilt(crowdless_tail(y,T,.12,.5,3500),3.5,900),3,rel=.07),-2,'cell door, cuffs, two wah-brass notes down',fade=.3)
    # ---- wanted level
    seed('su');T=.85;y=z(T);put(y,brass(['C4','Gb4','Db5'],.055,1.1,scoop=.4),0,.8);put(y,brass(['Db4','G4','D5'],.24,1.15,scoop=.8,vib=0),.13,1.0);tr=.55+.45*np.sign(np.sin(2*np.pi*15*tt(N(.45))))
    st=z(.45)
    for n in ('D5','Eb5','Ab5'):
        for c in (-8,7): st+=osc(hz(n)*2**(c/1200),.45)
    st=svf(st,3200,.8,'lp')*but(tr,None,60,1)*pts(.45,(0,.4),(.12,1),(.45,0));put(y,nrm(st),.15,.42);put(y,but(kick(),110),0,.4);put(y,but(kick(),110),.13,.5);put(y,hit(.2,'hub',.9,click=.6),.13,.22)
    fin('star_up_1',limit(tilt(crowdless_tail(y,T,.18,.4),3,1500),3),-3,'wanted level up: two stabs a semitone apart',fade=.18)
    seed('sg');T=1.25;y=z(T);air(y,0,.75,2300,480,.16,.28)
    for tm,n,g in ((0,'F5',.55),(.02,'C5',.5),(.20,'Eb5',.6),(.215,'Bb4',.55),(.40,'G5',.5),(.41,'D5',.42),(.42,'Eb4',.6),(.43,'Bb4',.5)): put(y,mal(n,.22,.6,.5,.3,t=.8),tm,g)
    pd=z(1.0)
    for n in ('Eb4','Bb4','D5','G5'): 
        for c in (-7,6): pd+=osc(hz(n)*2**(c/1200),1.0)
    pd=svf(pd,gpts(1.0,(0,500),(.35,1400),(1.0,420)),.7,'lp')*bell(1.0,.36,.22,1.7);put(y,nrm(pd),.12,.30);fin('stars_gone_1',crowdless_tail(y,T,.22,.55,4000),-7,'heat is off: breath out, warm Ebmaj9',fade=.3)
    seed('di');T=.82;y=z(T)
    put(y,nrm(svf(noise(.42),gpts(.42,(0,900),(.20,3400),(.42,1300)),1.3,'bp')*bell(.42,.15,.082,1.4)),0,.62)
    fl=nrm(but(noise(.10),1800,9000,1)*np.clip(np.sin(2*np.pi*np.cumsum(gpts(.10,(0,55),(.10,120)))/SR),0,1)**3);put(y,fl*bell(.10,.05,.03),.02,.22)         # card flexes
    put(y,hit(.1,'wood',1.3,ct=.0003,click=.05),.29,.28);put(y,nb(.05,900,5000,.008,.002,1),.29,.30);put(y,mal('C5',.13,.6,.5,.2),.30,.24);put(y,mal('G5',.15,.6,.5,.2),.315,.22)
    fin('district_1',crowdless_tail(y,T,.16,.35,4500),-11,'neighbourhood card slides in and lands at 0.29 s',fade=.2)
    # ---- things you pick up and buy (UI family, a touch of the object)
    seed('pu');T=.34;y=z(T);y+=.0;air(y,0,.08,700,2400,.35,.3);put(y,hit(.08,'wood',1.8,click=.3),0,.5);put(y,mal('C6',.07),.03,.7);put(y,mal('F6',.10),.085,.85);fin('pickup_1',small(y,T),-9,'grab it',fade=.08,hp=120)
    seed('ig');T=.75;y=z(T)
    for tm,n,g in ((0,'C5',.7),(.075,'F5',.7),(.15,'G5',.75),(.225,'C6',.95),(.23,'Eb6',.55),(.235,'G5',.4)): put(y,mal(n,.15),tm,g)
    put(y,bellm(.5,hz('C6')*2,.12,.6,.05),.225,.20);put(y,brass(['Eb4','G4','C5'],.16,.8,scoop=.4),.225,.38);air(y,.12,.22,1500,5200,.15);fin('item_get_1',limit(small(y,T,.26),2),-6,'something good went in the bag',fade=.15)
    seed('by');T=.55;y=z(T);put(y,hit(.1,'latch',.75,click=.5),0,.55);put(y,hit(.1,'wood',1.4,click=.2),0,.6);put(y,bellm(.45,hz('G6'),.10,.7),.07,.42);put(y,mal('G5',.10),.07,.55);put(y,mal('C6',.13),.14,.7);y+=coins(T,np.array([.15,.19]),np.array([.2,.15]))
    fin('buy_1',small(y,T),-8,'paid',fade=.12,hp=120)
    save_manifest()

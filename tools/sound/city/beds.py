from lib import *
import sys
import os
K=float(os.environ.get('CITY_K','1'))   # stretch factor for the bed lengths (1.0 = the memory-budget version)
def grid(rng,k,L,jit=0.35):
    """k evenly spread but unmetronomic times"""
    return (np.arange(k)+0.5+rng.uniform(-jit,jit,k))*L/k
def bell_env(n,p=0.5,sharp=2.2):
    t=np.linspace(0,1,n); u=np.where(t<p,t/p,(1-t)/(1-p)); return (0.5-0.5*np.cos(pi*u))**sharp
def stereo(n,rng,H,width=0.7):
    a,b,c=(cnoise(n,rng,H) for _ in range(3)); m=np.sqrt(1-width**2); return np.stack([m*a+width*b,m*a+width*c])
def carpass(rng,dur,hi=1500,lo=120):
    """a car a street or two off: tyre roar opening up and closing, with a little engine note that dips as it goes by"""
    n=N(dur); e=bell_env(n,rng.uniform(.4,.55)); w=rng.normal(size=n)
    y=svf(w,300+e*hi*0.55,0.6,'lp'); y=hp(y,lo)
    f=np.linspace(1.05,0.93,n)*rng.uniform(62,95); ph=2*pi*np.cumsum(f)/SR
    en=sum(np.sin(k*ph+rng.uniform(0,6))/k**0.8 for k in range(1,9)); en=lp(en,550)
    return (y/y.std()+0.35*en/en.std())*e
def carhorn(dur,f,rng,cut=1500):
    n=N(dur+0.05); t=T(n); y=np.zeros(n)
    for g in f:
        for k in range(1,14): y+=np.sin(2*pi*g*k*t+rng.uniform(0,6))/k**0.7*(1+0.6*(3<=k<=7))
    e=curve([(0,0),(.02,1),(dur-.02,.95),(dur+.04,0)],n); return lp(y,cut,2)*e/6
def bird(kind,rng):
    """little original calls; returns a mono event around unit level"""
    b=rng.uniform(2600,3900)
    def tone(d,f,a=None):
        n=N(d); tt=np.linspace(0,1,n); ff=np.interp(tt,np.linspace(0,1,len(f)),f); ph=2*pi*np.cumsum(ff*(1+0.004*smooth_noise(n,rng,80)))/SR
        e=np.sin(pi*tt**0.7)**1.3; return (np.sin(ph)+0.16*np.sin(2*ph)+0.05*np.sin(3*ph))*e
    seq=[]; gap=lambda d: np.zeros(N(d))
    if kind==0:                                  # tseep tseep
        for _ in range(rng.integers(2,4)): seq+= [tone(.055,[b*1.25,b*1.5,b*.9]),gap(rng.uniform(.07,.11))]
    elif kind==1:                                # trill
        m=rng.integers(7,11)
        for i in range(m): seq+=[tone(.026,[b*(1.1-.02*i),b*(.82-.015*i)])*(0.5+0.5*np.sin(pi*(i+.5)/m)),gap(.016)]
    elif kind==2:                                # slurred whistle, two notes
        seq=[tone(.13,[b*.72,b*.80,b*.78]),gap(.03),tone(.17,[b*.66,b*.60,b*.56])]
    elif kind==3:                                # warble
        n=N(.32); tt=np.linspace(0,1,n); ff=b*(.85+.14*np.sin(2*pi*13*tt*.32*1.0+2*tt)+.1*np.sin(2*pi*3.3*tt)); seq=[np.sin(2*pi*np.cumsum(ff)/SR)*np.sin(pi*tt)*(.7+.3*np.sin(2*pi*26*T(n)))]
    else:                                        # chip
        seq=[tone(.032,[b*1.45,b*.95])]
    return np.concatenate(seq)

@sound('bed','Downtown: two-sided traffic wash with cars passing left and right, HVAC hum, horns blurred far off.')
def bed_downtown():
    L=4.6*K; n=N(L); r=R(11); b=np.zeros((2,n))
    w=stereo(n,r,band(130,900,1,-2.5,[(420,.6,4),(850,.5,3)]),.75)
    for c in range(2): b[c]+=0.75*w[c]*rnd(n,r,1.2,.75,1.15)
    k=int(round(7*K))
    for i,t in enumerate(grid(r,k,L)):
        d=r.uniform(1.9,3.4); e=carpass(r,d,r.uniform(700,1700)); m=len(e); x=np.linspace(-1,1,m)*(1 if i%2 else -1)*r.uniform(.5,.95)
        a=(x+1)*pi/4; g=r.uniform(.3,.62); i0=N(t-d/2)%n; idx=(np.arange(m)+i0)%n
        b[0,idx]+=g*np.cos(a)*e*1.3; b[1,idx]+=g*np.sin(a)*e*1.3
    # building hum: fans, slightly beating
    t=T(n)
    for f,a in((118.6,.26),(121,.18),(177.4,.18),(237.2,.24),(296,.14),(355.8,.13),(474,.08)):
        p=r.uniform(0,6.28,2); f=cyc(f,n)
        for c in range(2): b[c]+=a*np.sin(2*pi*f*t+p[c])*(1+.2*np.sin(2*pi*cyc(.4,n)*t+p[1-c]))
    fan=stereo(n,r,band(260,520,2),.5); b+=0.10*fan
    # far horns, plates and brakes only through the street reverb
    hn=np.zeros((2,n)); far=np.zeros((2,n)); hs=[(349,440),(415,494),(311,392),(466,554)]
    for i,tm in enumerate(grid(r,4,L,.4)): add(hn,lev(carhorn((.16,.38,.13,.30)[i%4],np.array(hs[i%4])*r.uniform(.97,1.03),r,1900)),tm,(1,.62,1,.72)[i%4],(-.8,.5,.9,-.4)[i%4])
    for tm in grid(r,int(6*K),L,.4):
        q=modal(N(.12),[r.uniform(180,260),r.uniform(420,560),r.uniform(900,1300)],[1,.6,.25],[.08,.06,.04],r); add(far,q,tm,.8,r.uniform(-.8,.8)); add(far,q,tm+r.uniform(.09,.14),.6,r.uniform(-.8,.8))
    for tm in grid(r,3,L,.4):
        m=N(.35); f=r.uniform(1500,2100)*(1+.012*smooth_noise(m,r,12)); add(far,np.sin(2*pi*np.cumsum(f)/SR)*bell_env(m,.4),tm,.05,r.uniform(-.8,.8))
    wet=lambda q,d,a: np.stack([cconv(q[c]+.3*q[1-c],ir(d,R(a+c),220,2800,.03)) for c in range(2)])
    b=mix(b,wet(hn,2.2,50),-5.5); b=mix(b,wet(far,1.3,54)+.25*far,-5)
    return np.stack([sat(cfilt(x,band(70,4200,1)),.25) for x in b])

@sound('bed','Residential street: far wash, breeze in a few trees, a sparrow or two a block away.')
def bed_streets():
    L=4.6*K; n=N(L); r=R(21)
    b=.8*cnoise(n,r,band(120,600,1,-2,[(320,.7,4)]))*rnd(n,r,.9,.7,1.15)
    for i,t in enumerate(grid(r,3,L)): add(b,lp(carpass(r,2.4,900),1100),t-1.2,.33)
    for i in range(3):                                  # breeze: three moving bands, never one hiss
        g=rnd(n,r,1.4)**1.5; f=[900,1900,3300][i]*(1+.35*rnd(n,r,1.0,-1,1)); b+=[.30,.24,.13][i]*svf(cnoise(n,r),f,.9,'bp',True)*(.25+g)*1.5
    lv=cnoise(n,r,band(2200,5200,2))*rnd(n,r,24)**2*rnd(n,r,1.4)**1.5; b+=.35*lv
    s=np.zeros(n)
    for i,t in enumerate(grid(r,int(7*K),L,.42)): add(s,lev(bird((0,4,1,0,4,0)[i%6],r)),t,r.uniform(.6,1))
    b=mix(b,s+.7*cconv(s,ir(.6,r,900,5000)),-6)
    t=T(n); b+=.05*np.sin(2*pi*cyc(120,n)*t)+.05*np.sin(2*pi*cyc(240,n)*t)
    return cfilt(b,band(80,5500,1))

@sound('bed','Night: hush, street-lamp hum, soft crickets, a freight train rolling a long way off.')
def bed_night():
    L=4.8*K; n=N(L); r=R(31); t=T(n)
    b=.75*cnoise(n,r,band(110,420,1,-1,[(260,.6,3)]))*rnd(n,r,.8,.75,1.1)+.13*cnoise(n,r,band(500,2200,1))*rnd(n,r,1.2,.5,1.1)
    for f,a in((120,.24),(180,.10),(240,.26),(360,.18),(480,.10),(600,.06)): b+=a*np.sin(2*pi*cyc(f,n)*t+r.uniform(0,6))*(1+.25*rnd(n,r,1.5,-1,1))
    # train: jointed-rail rhythm, blurred by distance
    tr=np.zeros(n); k=int(round(L/.78)); P=L/k
    for i in range(k):
        for o,g in((0,1),(.105,.8),(.36,.55),(.455,.45)):
            h=modal(N(.16),[r.uniform(150,170),r.uniform(330,360),r.uniform(610,680)],[1,.8,.35],[.12,.09,.06],r); add(tr,h,i*P+o+r.uniform(-.008,.008),g*r.uniform(.7,1.1))
    roll=cnoise(n,r,band(140,520,2))*(.75+.25*cfilt(np.abs(tr),band(.01,6,1))/.2).clip(.5,1.4)
    b+=.32*roll*rnd(n,r,.5,.8,1.1); b=mix(b,cconv(tr,ir(.8,r,160,1100)),-2)
    cr=np.zeros(n)
    for j,(f,rate,g) in enumerate(((4150,2.2,1),(3890,1.8,.8),(4420,2.6,.55),(3600,2.0,.5),(4040,3.0,.4))):
        k=round(rate*L); 
        for i in range(k):
            for q in range(3 if j%2 else 4):
                m=N(.017); e=np.sin(pi*np.linspace(0,1,m))**1.2; add(cr,np.sin(2*pi*f*(1+.004*r.normal())*T(m))*e,(i+.13*j+r.uniform(-.03,.03))*L/k+q*.028,g*(.6+.13*q)*r.uniform(.7,1))
    b=mix(b,.5*cr+cconv(cr,ir(.7,r,1500,5000)),-9)
    return cfilt(b,band(80,5600,2))

@sound('bed','Park: leaves moving on both sides, small birds spread over the picture, city far behind.')
def bed_park():
    L=4.6*K; n=N(L); r=R(47); b=np.zeros((2,n))
    b+=.42*stereo(n,r,band(130,520,1,-1),.6)
    for c in range(2):
        g=rnd(n,r,.9,.12,1)
        for fc,a,rt in((1300,.30,9),(2500,.34,16),(4100,.20,26)):
            fl=(.35+rnd(n,r,rt)**2*1.6); b[c]+=a*svf(cnoise(n,r),fc*(1+.25*rnd(n,r,2,-1,1)),1.1,'bp',True)*fl*g*2.0
        rs=np.zeros(n)                                   # single leaves ticking
        ti=r.integers(0,n,int(420*L)); rs[ti]=r.normal(size=len(ti))*g[ti]**2*r.pareto(2.5,len(ti)).clip(0,4)
        b[c]+=.55*cconv(rs,bp(r.normal(size=N(.004)),1500,6000)*decay(N(.004),.004))
    far=np.zeros((2,n)); near=np.zeros((2,n)); kinds=[1,0,4,2,0,3,4,1,2,0,4,3,0]
    for i,t in enumerate(grid(r,int(round(13*K)),L,.45)):
        ev=lev(bird(kinds[i%13],r))*(.7 if kinds[i%13]==2 else 1); p=(-.9,.6,-.2,.9,-.6,.3,.8,-.8,.1,-.4)[i%10]; g=r.uniform(.35,.8); add(far,ev,t,g,p); add(near,ev,t,g*r.uniform(.3,1),p)
    b=mix(b,1.3*near+.55*np.stack([cconv(far[c]+.4*far[1-c],ir(1.1,R(70+c),1200,5500,.02)) for c in range(2)]),-.5)
    return np.stack([cfilt(x,band(90,6200,1)) for x in b])

@sound('bed','Shore: two overlapping swells crossing the picture, fizzing foam, a bell buoy rocking out in the bay.')
def bed_shore():
    L=5.2*K; n=N(L); r=R(53); b=.45*stereo(n,r,band(120,480,1,0),.7)
    k=max(2,int(round(2*K)))
    for i in range(k):
        d=5.2; m=N(d); s=np.linspace(0,1,m); t0=i*L/k+r.uniform(-.25,.25); pan=(-.55,.5,-.2)[i%3]; tt=T(m)
        rise=lambda c,wa,wb: np.where(tt<c,np.exp(-((tt-c)/wa)**2),np.exp(-np.abs((tt-c)/wb)**1.3))
        ed=np.minimum(1,np.minimum(tt/.6,(d-tt)/.8)).clip(0,1); g=(1,.8,.9)[i%3]
        for q in range(2):
            wn=r.normal(size=m); ll=(1,.55)[q]; P=pan*(1,-1)[q]
            low=svf(wn,220+260*rise(1.7,.9,.8),.8,'bp')*rise(1.75,.9,.75)*1.5
            mid=svf(r.normal(size=m),500+900*rise(2.0,.6,.7),.6,'bp')*rise(2.05,.55,.65)*1.35
            foam=bp(r.normal(size=m),1500,5200,1)*(.45+.9*np.clip(lp(np.abs(r.normal(size=m)),35)*1.2-.6,0,2))*rise(2.45,.5,1.0)*.85
            add(b,(low+mid+foam)*ed,t0,g*ll,P)
        # bubbles in the back-wash
        for _ in range(110):
            f=r.uniform(700,2800); h=N(.02); t1=t0+2.4+abs(r.normal())*1.1
            add(b,np.sin(2*pi*(f*T(h)+f*6*T(h)**2))*decay(h,.018),t1,r.uniform(.03,.16),pan+r.uniform(-.4,.4))
    bu=np.zeros((2,n)); 
    for t,g in zip(np.array([.35,1.25,1.75,3.05,4.1,4.55])/5.6*L,(.8,1,.5,.9,.7,1)):
        f=r.choice([468,471,474]); h=modal(N(1.6),f*np.array([1,1.007,2.02,2.74,4.1,5.3]),[1,.6,.55,.5,.22,.1],[1.5,1.3,.8,.6,.3,.2],r,.002); add(bu,h,t,g*r.uniform(.8,1),.45)
    b=mix(b,.4*bu+np.stack([cconv(bu[c],ir(1.8,R(80+c),300,2500,.03)) for c in range(2)]),-6)
    return np.stack([cfilt(x,band(80,6000,1)) for x in b])

@sound('bed','Wind for bridges and hill tops: gusts sweeping their pitch, a loose cable moaning.')
def bed_wind():
    L=5.0*K; n=N(L); r=R(61); t=T(n)/L; g=.2+.36*(1+.55*np.sin(2*pi*(2*t+.12*np.sin(2*pi*t)))+.45*np.sin(2*pi*3*t+1.1))+.12*rnd(n,r,2.5,-1,1); g=g.clip(.05,1); g2=np.roll(g,int(.41*n))*.8+.2*rnd(n,r,2)
    b=.55*cnoise(n,r,band(100,420,1))*(.45+.8*g)*rnd(n,r,9,.75,1.1)
    b+=1.5*svf(cnoise(n,r),330+620*g**1.2+70*rnd(n,r,5,-1,1),2.0,'bp',True)*(.18+g**1.4)
    b+=1.2*svf(cnoise(n,r),560+900*g2+90*rnd(n,r,6,-1,1),2.4,'bp',True)*(.12+.8*g2**1.5)
    b+=.5*svf(cnoise(n,r),1500+1500*g,1.0,'bp',True)*(.1+g**2)
    for f,a,m in((392,.5,g),(431,.32,g2),(655,.18,g)):     # aeolian tone: very narrow noise, breathing with the gust
        b+=a*svf(cnoise(n,r),f*(1+.07*m),45,'bp',True)*11*m**1.5*1.2
    e=np.sqrt(cfilt(b*b,lambda f:np.exp(-(f/1.6)**2)).clip(1e-6)); b=b*(e/e.mean())**-.5            # even the gusts out so none marks the loop
    return cfilt(b,band(90,4800,1))

_babble_cache={}
def babble(n,r,voices,rate=4.4):
    """people without speech: hundreds of overlapping vowel-ish grains. Vowels, pitch and timing are shuffled per grain, so there is nothing to catch."""
    V=np.array([[320,900,2400],[430,1100,2300],[560,1300,2450],[680,1150,2500],[600,950,2400],[480,1700,2500],[380,1950,2600],[520,1500,2350]],float)
    out=np.zeros(n); L=n/SR
    for v in range(voices):
        fem=v%2; base=r.uniform(170,235) if fem else r.uniform(95,145); sc=1.15 if fem else 1.0; g=r.uniform(.7,1.0); bright=r.uniform(.5,1.0)
        k=int(round(rate*L*r.uniform(.8,1.15))); ts=grid(r,k,L,.45); talk=rnd(n,r,.5)
        for t in ts:
            if talk[int(t*SR)%n]<.28: continue
            d=r.uniform(.12,.34); m=N(d); s=np.linspace(0,1,m); f0=base*2**(r.normal(0,2)/12)*(1+r.uniform(-.12,.10)*s)*(1+.01*smooth_noise(m,r,20))
            p=np.cumsum(f0)/SR+r.uniform(); x=2*(p%1)-1; x=x-lp(x,60,1); x=lp(x,900,1)+.10*r.normal(size=m)
            a,c=V[r.integers(8)],V[r.integers(8)]; F=(a[:,None]+(c-a)[:,None]*(s**1.0))*sc
            y=svf(x,F[0],5,'bp')+.62*svf(x,F[1],8,'bp')*1.3+.32*bright*svf(x,F[2],9,'bp')*1.6
            if r.uniform()<.25:                            # breathy noise in place of a consonant, dull
                h=N(.05); q=bp(r.normal(size=h),1600,4200,1)*np.hanning(h); y[:h]+=.10*q
            add(out,y*np.sin(pi*s**.8)**.8,t,g*r.uniform(.6,1.1))
    return out/np.sqrt(np.mean(out**2))

@sound('bed','Busy pavement: a wide murmur of people with no syllable to catch, soles and cloth, a little street behind.')
def bed_crowd():
    L=4.8*K; n=N(L); r=R(71)
    near=babble(n,r,22); far=babble(n,r,30); w=.55*near+.75*cconv(near+far,ir(.8,r,200,3200,.008))+.35*far
    w=cfilt(w,band(230,3600,1,2.5,[(520,.35,-3),(1500,.7,5)])); b=w/w.std()
    st=np.zeros(n)
    for t in grid(r,int(9*L),L,.5):
        h=N(.05); e=bp(r.normal(size=h),r.uniform(250,500),r.uniform(1200,2600),1)*decay(h,r.uniform(.02,.05),.002); add(st,e,t,r.uniform(.3,1)); 
        if r.uniform()<.5: add(st,e[::1]*.6,t+.06,.6)
    b+=.9*st+.35*cconv(st,ir(.5,r,250,3000))
    b+=.35*cnoise(n,r,band(130,650,1))*rnd(n,r,1,.7,1.1)+.10*cnoise(n,r,band(1200,3200,1))*rnd(n,r,8,.2,1)
    return cfilt(b,band(110,4800,1))

def clank(r,size=1.0,dur=1.2):
    f=r.uniform(210,330)/size; ra=np.array([1,1.58,2.24,2.92,3.76,5.1,6.7,8.3])*(1+.02*r.normal(size=8))
    y=modal(N(dur),f*ra,r.uniform(.3,1,8)*np.array([.7,1,1,.9,.7,.45,.3,.2]),np.array([.9,.8,.7,.5,.45,.3,.2,.15])*dur,r)
    h=N(.012); y[:h]+=1.2*bp(r.normal(size=h),500,3500,1)*decay(h,.012); return y
@sound('bed','Docks and industry: transformer hum, extractor fan, a winch, far clanks at no fixed rhythm.')
def bed_warehouse():
    L=5.0*K; n=N(L); r=R(83); t=T(n); b=np.zeros(n)
    for f,a in((60,.2),(120,.5),(120.4,.2),(180,.16),(240,.30),(300,.12),(360,.20),(480,.10),(600,.07),(720,.04)): b+=.5*a*np.sin(2*pi*cyc(f,n)*t+r.uniform(0,6))*(1+.15*rnd(n,r,2,-1,1))
    fan=cnoise(n,r,band(160,700,1,0,[(310,.25,5),(640,.2,4)])); ff=cyc(7.4,n); b+=.55*fan*(1+.22*np.sin(2*pi*ff*t)+.1*np.sin(4*pi*ff*t+1))*rnd(n,r,1,.85,1.1)
    # winch motor winding a long way off
    f=cphase(610+90*rnd(n,r,.8)); wh=np.sin(f)+.5*np.sin(2*f+1)+.25*np.sin(3*f+2); far=np.zeros(n); wh=wh*(.55+.45*rnd(n,r,1.2))
    for tm,g in zip(np.array([.2,.93,1.21,2.05,2.75,3.62,3.88,4.7])/5.4*L,(.6,.35,.8,.45,.9,.4,.6,.5)): add(far,lev(clank(r,r.uniform(.6,1.5))),tm,.55+.45*g)
    for tm in grid(r,int(14*K),L,.5): add(far,lev(clank(r,r.uniform(.25,.5),.18)),tm,r.uniform(.12,.3))   # chain and small stuff
    b=mix(b,cconv(wh+.4*cnoise(n,r,band(500,1500)),ir(1.2,r,250,1800)),-12); b=mix(b,cconv(far,ir(2.0,r,220,2600,.02))+.12*far,-.5)
    return sat(cfilt(b,band(75,4000,1)),.3)

@sound('bed','Indoors: fridge with a faint rattle, street behind the glass.')
def bed_room():
    L=3.1*K; n=N(L); r=R(97); t=T(n); f=cyc(59.4,n); ph=2*pi*f*t+.25*np.sin(2*pi*cyc(.6,n)*t); b=np.zeros(n)
    for k,a in((1,.12),(2,.55),(3,.13),(4,.36),(5,.10),(6,.22),(8,.12),(10,.07),(12,.05),(16,.025)): b+=.9*a*np.sin(k*ph+r.uniform(0,6))*(1+.18*rnd(n,r,2.5,-1,1))
    b+=.30*cnoise(n,r,band(200,900,1,0,[(430,.3,5)]))*(1+.12*np.sin(2*ph))
    rat=np.clip(np.sin(2*ph+.5*rnd(n,r,6,-1,1)),.72,1)-.72; b+=.55*cfilt(rat*cnoise(n,r),band(1200,2600,2))*rnd(n,r,3)**2*1.6
    s=cnoise(n,r,band(90,240,2))*rnd(n,r,1,.6,1.1)
    for tm in grid(r,2,L,.2): add(s,lp(carpass(r,2.2,600),260),tm-1.1,1.6)
    b+=.42*s+.05*cnoise(n,r,band(700,2600,1))
    return cfilt(b,band(70,3600,1))

@sound('bed','Club through a wall: 122 bpm, two bars, thump with the wall buzzing along, muffled bass and offbeat, people under it.')
def bed_club():
    bars=max(2,int(round(2*K))); beat=60/122; L=beat*4*bars; n=N(L); r=R(101); b=np.zeros(n); W=np.zeros(n)
    m=N(.30); tt=T(m); ph=2*pi*np.cumsum(50+95*np.exp(-tt/.028))/SR; kick=np.sin(ph)*decay(m,.34,.002); kick=np.tanh(2.6*kick)
    for i in range(4*bars): add(b,kick,i*beat,1.0 if i%4 else 1.06)
    root=np.array([55,55,65.4,49]); pat=[(.5,0,.32),(1.5,0,.3),(1.75,1,.2),(2.5,0,.32),(3.25,2,.2),(3.5,0,.3)]
    for br in range(bars):
        for q,s,d in pat:
            f=root[(br*2)%4]*[1,1.189,1.335][s]; h=N(d*beat*1.6); x=T(h); y=sum(np.sin(2*pi*f*k*x+k)/k for k in range(1,9)); y=lp(y,420)*curve([(0,0),(.01,1),(d*beat*1.3,.7),(d*beat*1.55,0)],h); add(b,y,(br*4+q)*beat,.40)
        for q in(1,3): h=N(.16); add(W,bp(r.normal(size=h),500,1500)*decay(h,.13,.003),(br*4+q)*beat,.75)
        for q in range(8): 
            if q%2: h=N(.06); add(W,bp(r.normal(size=h),900,2400)*decay(h,.05,.002),(br*4+q*.5)*beat,.30)
    mus=cfilt(sat(b,2.2,asym=.25),band(62,430,2,2.5,[(210,.35,5),(330,.25,4)]))
    env=cfilt(np.abs(b),band(.01,18,1)).clip(0); 
    buzz=cfilt(np.sign(np.sin(2*pi*cyc(98,n)*T(n)+.4*rnd(n,r,8,-1,1)))*np.clip(env-.25,0,1)**1.5,band(420,1300,2)) # door panel
    pad=cnoise(n,r,band(200,380,2))*(1-.55*np.clip(env*1.4,0,1))          # the room 'breathing' under the kick
    ppl=cfilt(babble(n,r,14),band(180,650,2)); ppl/=ppl.std()
    y=mix(mus,buzz,-7); y=mix(y,cfilt(W,band(250,900,1)),-8); y=y+.05*pad+.05*ppl; y=y*.9+.35*cconv(y,ir(.5,r,90,900))
    return sat(cfilt(y,band(60,2600,1)),.8)

def shower(n,r,rate,kern,lo=1.6,top=6):
    """poisson drops; each kernel gets its own train; heavy-tailed sizes so that single drops stand out of the mass"""
    y=np.zeros(n); per=rate*n/SR/len(kern)
    for h in kern:
        k=r.poisson(per); x=np.zeros(n); i=r.integers(0,n,k); np.add.at(x,i,(1+r.pareto(lo,k)).clip(1,top)*r.choice([-1,1],k)); y+=cconv(x,h)
    return y
@sound('bed','Rain on the street: single drops, plinks in puddles and splats over a soft body, not hiss.')
def rain():
    L=2.6*K; n=N(L); r=R(113); o=[]
    def tick(a,b,d): h=N(d*2.5); return bp(r.normal(size=h),a,b,1)*decay(h,d,.0002)
    def plink(): f=r.uniform(900,3300); h=N(.035); x=T(h); return np.sin(2*pi*(f*x+f*r.uniform(1,7)*x**2))*decay(h,r.uniform(.012,.03),.001)
    c=.30*cnoise(n,r,band(350,2600,1,-1.5))
    for ch in range(2):
        t1=[tick(1400,r.uniform(4500,7500),r.uniform(.002,.005)) for _ in range(26)]; t2=[tick(450,r.uniform(1500,2600),r.uniform(.006,.014)) for _ in range(16)]; p=[plink() for _ in range(40)]
        y=.30*shower(n,r,420,t1,1.6,6)+.40*shower(n,r,170,t2,1.7,6)+.22*shower(n,r,70,p,1.7,6)
        y=y/y.std()+c*.5+.16*cnoise(n,r,band(400,2400,1,-1)); g=np.zeros(n)       # gutter trickle
        if ch==0: g=svf(cnoise(n,r),700+500*rnd(n,r,14),5,'bp',True)*rnd(n,r,9)**1.5*2
        o.append(y+.35*g)
    return np.stack([cfilt(x,band(200,6500,1,-.6)) for x in o])
@sound('bed','Rain on a car roof from inside: dull drumming of thin sheet metal, closed cabin.')
def rain_roof():
    L=2.4*K; n=N(L); r=R(127); ks=[]
    for _ in range(36):
        f=r.uniform(210,420); h=N(.075); q=modal(h,f*np.array([1,1.47,2.1,2.9,4.2]),r.uniform(.3,1,5)*[1,.8,.7,.45,.25],np.array([.055,.045,.035,.022,.014])*r.uniform(.7,1.2),r,.0008); m=N(.004); q[:m]+=.35*bp(r.normal(size=m),700,3000,1)*decay(m,.004); ks.append(q)
    y=shower(n,r,260,ks,1.6,5); y=y/y.std()+.35*cfilt(shower(n,r,700,ks[:12],2.5,3),band(150,900,1))/6
    y+=.30*cnoise(n,r,band(130,500,1))+.2*cconv(y,ir(.13,r,200,1500)); return sat(cfilt(y,band(130,2300,1)),.3)
@sound('loop','Air past an open window at speed: buffeting body with a breathy edge.')
def wind_rush():
    L=2.2; n=N(L); r=R(131); t=T(n); bf=(.55+.75*rnd(n,r,13))*(1+.22*np.sin(2*pi*cyc(9.2,n)*t+2*rnd(n,r,3)))
    b=.9*cnoise(n,r,band(110,380,1,0,[(180,.3,3)]))*bf+.75*svf(cnoise(n,r),620+260*rnd(n,r,7,-1,1),.8,'bp',True)*1.6*rnd(n,r,16,.5,1.2)
    b+=.5*svf(cnoise(n,r),1900+500*rnd(n,r,5,-1,1),.8,'bp',True)*rnd(n,r,22,.4,1.2)*1.4+.10*cnoise(n,r,band(3000,5500,1))*bf
    return cfilt(b,band(90,6000,1))
if __name__=='__main__': run(sys.argv[1:] or None)

from lib import *
# One family: C minor pentatonic (C Eb F G Bb), mallets on wood with a plucked string underneath, one small room for all.
NN={'C':0,'Db':1,'D':2,'Eb':3,'E':4,'F':5,'Gb':6,'G':7,'Ab':8,'A':9,'Bb':10,'B':11}
def hz(n): 
    k=n[:-1];return 440*2**((NN[k]+12*(int(n[-1])+1)-69)/12)
def mal(f,d=.16,hard=1.0,pl=.45,wood=.5,t=None):
    f=hz(f) if isinstance(f,str) else f;d=d*(700/f)**.35;T=t or d*6
    y=ring(T,[f,f*1.0028,f*2.003,f*3.01,f*3.93,f*9.1],[d,d*.9,d*.55,d*.35,d*.24,d*.05],[.72,.36,.27,.12*hard,.36*hard,.14*hard])
    e=but(G.r.standard_normal(N(.004))*np.hanning(N(.004)),200,3500);put(y,nrm(ks(nrm(e),f,.985,.45,T)*expd(T,d*.8)),0,pl)      # string body
    put(y,hit(min(T,.05),'wood',2.4,m=7,click=.12,ct=.00004),0,wood);p=np.max(np.abs(y));return p*(np.tanh(1.3*y/p+.25)-np.tanh(.25))/.75
def small(x,t,g=.22):
    st=G.r;G.r=np.random.default_rng(77);y=room(x,.20,.005,5200,g,8,.018,250,t=t);G.r=st;return y
def ui(name,T,ls,pk,note,ex=None):
    seed(name);y=z(T)
    for l in ls: tm,n,g=l[:3];k=l[3] if len(l)>3 else {};put(y,mal(n,**k),tm,g)
    if ex: ex(y)
    fin(name,small(y,T),pk,note,fade=.06,hp=120)
def air(y,tm,l,f0,f1,g,c=.5): put(y,nrm(svf(noise(l),gpts(l,(0,f0),(l,f1)),1.6,'bp')*bell(l,l*c,l*.24)),tm,g)
if __name__=='__main__':
    ui('ui_move_1',.11,[(0,'G5',.9,dict(d=.022,wood=1.1,pl=.3))],-14,'cursor step; safe to repeat fast')
    ui('ui_accept_1',.34,[(0,'G5',.7,dict(d=.06)),(.062,'C6',1.0,dict(d=.11))],-10,'yes')
    ui('ui_back_1',.28,[(0,'G5',.7,dict(d=.05)),(.058,'C5',.9,dict(d=.09,hard=.7))],-11,'back')
    def dn(y): put(y,hit(.1,'wood',.95,ct=.0003,click=.05),0,.6);put(y,hit(.1,'wood',.9,ct=.0003,click=.05),.095,.6)
    ui('ui_deny_1',.28,[(0,'Eb4',.9,dict(d=.045,hard=.4,wood=.9)),(0,'Bb3',.6,dict(d=.045,hard=.4)),(.095,'Eb4',.9,dict(d=.055,hard=.4,wood=.9)),(.095,'Bb3',.6,dict(d=.05,hard=.4))],-10,'no: two muted knocks',dn)
    ui('ui_tab_1',.18,[(.012,'Bb5',.9,dict(d=.045,wood=.8))],-12,'page tab',lambda y:air(y,0,.07,1200,3200,.22))
    ui('ui_open_1',.48,[(0,'C5',.7,dict(d=.09)),(.045,'G5',.75,dict(d=.10)),(.09,'Bb5',.75,dict(d=.11)),(.135,'Eb6',.9,dict(d=.13))],-10,'menu opens',lambda y:air(y,0,.22,700,3800,.28,.6))
    ui('ui_close_1',.36,[(0,'Bb5',.75,dict(d=.06)),(.042,'G5',.7,dict(d=.07)),(.084,'C5',.9,dict(d=.09,hard=.7))],-11,'menu shuts',lambda y:air(y,0,.18,3400,700,.26,.35))
    def tick(y): put(y,hit(.03,'wood',4.2,m=6,click=.6),0,.8);put(y,ring(.05,[1864.7,3100],[.006,.004],[.8,.5]),0,1.2)
    ui('wheel_tick_1',.07,[],-14,'weapon wheel detent',tick)
    def lock(y): put(y,hit(.05,'wood',2.7,m=6,click=.5),0,.6);put(y,hit(.05,'wood',3.2,m=6,click=.6),.028,.9)
    ui('map_lock_1',.20,[(.028,'Eb6',.7,dict(d=.05))],-12,'cursor snaps to an icon',lock)
    def pin(y): put(y,hit(.1,'wood',1.5,click=.5),0,1.0);air(y,.0,.05,2600,900,.2)
    ui('waypoint_set_1',.46,[(.0,'G5',.55,dict(d=.05)),(.075,'F5',.6,dict(d=.08)),(.15,'C6',1.0,dict(d=.15))],-10,'pin down, route ready',pin)
    ui('popup_1',.44,[(0,'F5',.8,dict(d=.12)),(.012,'Bb5',.75,dict(d=.14)),(.10,'F6',.35,dict(d=.12))],-11,'message card',lambda y:air(y,0,.12,900,2600,.18))
    ui('arrived_1',.95,[(0,'G5',.7,dict(d=.12)),(.10,'Bb5',.75,dict(d=.12)),(.20,'C6',.8,dict(d=.16)),(.33,'C5',.6,dict(d=.22)),(.335,'Eb6',.7,dict(d=.2)),(.34,'G6',.85,dict(d=.24))],-9,'you are here')
    # time slows: a wound-down chord, with the high end draining out
    seed('wo');T=.46;x=tt(N(T));r=gpts(T,(0,1),(.30,.36),(T,.30));y=z(T)
    for n,g in (('C5',.7),('G5',.6),('Eb6',.5)):
        p=2*np.pi*np.cumsum(hz(n)*r)/SR;y+=g*(np.sin(p)+.3*np.sin(2*p)+.18*np.sin(3.93*p))
    y+=.9*nrm(svf(noise(T),gpts(T,(0,5200),(.32,520),(T,400)),1.4,'bp'))*.8;y=svf(y,gpts(T,(0,7000),(.35,800),(T,600)),.9,'lp')*pts(T,(0,1),(.12,.85),(.34,.5),(T,0))*(1+.18*np.sin(2*np.pi*np.cumsum(gpts(T,(0,26),(T,7)))/SR))
    put(y,hit(.1,'wood',1.7,click=.4),0,.9);put(y,sweep(T,190,82,.1,.13,.002),0,.6);fin('wheel_open_1',small(sat(y,1.5),T),-9,'time slows; pair with a low-pass on the music',fade=.09,hp=70)
    # aim and bullseye: same room, drier and more tactical
    seed('lt');T=.12;y=z(T);put(y,hit(.05,'latch',1.3,click=.5),0,.7);put(y,ring(.1,[2489,4100],[.016,.007],[.6,.25]),.001,1);put(y,hit(.05,'wood',2.6,click=.2),.030,.45);put(y,ring(.08,[1864.7],[.014],[.4]),.030,1)
    fin('lock_target_1',small(y,T,.14),-13,'soft tactical tick',fade=.04,hp=200)
    seed('be');T=.42;y=z(T);put(y,nb(.03,1400,7500,.004),0,.9);put(y,hit(.1,'wood',1.6,click=1),0,.8);put(y,sweep(.12,330,130,.014,.026),0,.9);y=sat(y,2.2)
    put(y,ring(T,[1567.98,1567.98*1.004,3135.96,4310,6270],[.075,.07,.045,.03,.018],[.7,.5,.5,.4,.25]),.006,.42);put(y,mal('C6',.05,wood=.3),.006,.3)
    fin('bullseye_1',limit(small(y,T,.18),3),-4,'headshot confirm: thock and a short steel ping on G',fade=.1)
    save_manifest()

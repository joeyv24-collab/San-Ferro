# engines: every cylinder fires a pressure pulse into a pipe. Loops hold the same whole number of engine cycles at every speed, so the game can run
# all layers off one crank angle and fade between them without phasing. usage: gen_engine.py outdir [names]
import numpy as np, sys, json, wave
from scipy.signal import lfilter, butter, sosfilt
SR=32000; CYC=20
def periodic(fn,x,n):   # run a filter to its steady state on a looping input
    y=fn(np.concatenate([x,x,x])); return y[2*n:3*n]
def bp(x,lo,hi,n,o=2): s=butter(o,[lo/(SR/2),min(.98,hi/(SR/2))],'band',output='sos'); return periodic(lambda v:sosfilt(s,v),x,n)
def lp(x,f,n,o=2): s=butter(o,min(.98,f/(SR/2)),output='sos'); return periodic(lambda v:sosfilt(s,v),x,n)
def hp(x,f,n,o=2): s=butter(o,f/(SR/2),'high',output='sos'); return periodic(lambda v:sosfilt(s,v),x,n)
def pipe(x,ms,refl,damp,n):   # a tube: the pulse comes back upside down, duller each time
    d=max(2,int(ms*SR/1000)); a=np.zeros(d+2); a[0]=1; a[d]=refl*(1-damp); a[d+1]=refl*damp; return periodic(lambda v:lfilter([1],a,v),x,n)
def engine(E,rpm,load,seed):
    r=np.random.default_rng(seed); n=int(round(CYC*120/rpm*SR)); ncyl=len(E['fire']); src=np.zeros(n); den=np.zeros(n); t=np.arange(n)
    amp=1+E['uneven']*r.standard_normal(ncyl)*.5; idle=rpm<1300
    for c in range(CYC):
        for k in range(ncyl):
            jit=(E['rough']*(1.6 if idle else 1)*(1 if load else 1.5))*r.standard_normal()
            at=(c+E['fire'][k]/720)/CYC*n+jit*.006*n/CYC; a=amp[k]*(1+.13*r.standard_normal()*(1 if load else 2))
            w=max(3.,E['pulse']*SR/1000*(1500/ (rpm+700))**.45); L=int(w*9); i0=int(np.floor(at)); u=(np.arange(L)-(at-i0))/w; p=np.where(u>0,u*np.exp(1-u),0)-.32*np.where(u>1.6,(u-1.6)*np.exp(1-(u-1.6)/1.7)/1.7,0)
            np.add.at(src,(i0+np.arange(L))%n,a*p); np.add.at(den,(i0+np.arange(L))%n,a*np.maximum(0,p))
    nz=r.standard_normal(n)
    breath=bp(nz,350,2600,n)*(.15+den)*E['breath']*(1.0 if load else .45)
    x=src*(1 if load else .55)+breath
    y=x+0; 
    for ms,refl,damp,g in E['pipes']: y=y+g*pipe(x,ms,refl,damp,n)
    y/=np.sqrt(np.mean(y**2)); y=np.tanh(y*(E['drive'] if load else E['drive']*.55))
    body=sum(g*bp(y,f*.8,f*1.25,n) for f,g in E['body'])
    y=.55*lp(y,E['bright']*(1 if load else .42)*(0.55+rpm/7000),n)+body
    # the mechanical side: valve ticks, chain and fan, a diesel's knock
    tick=np.zeros(n); m=E['valves']
    for c in range(CYC*m):
        i=int((c+.13*r.standard_normal()*.3)/(CYC*m)*n)%n; L=60; tick[(i+np.arange(L))%n]+=np.exp(-np.arange(L)/9.)*r.standard_normal(L)*(1+.4*r.standard_normal())
    y=y+E['tick']*bp(tick,1800,6500,n)*(1.4 if idle else .8)
    if E.get('knock'):
        kn=np.zeros(n)
        for c in range(CYC):
            for k in range(ncyl):
                i=int((c+E['fire'][k]/720)/CYC*n+r.standard_normal()*6)%n; L=260; q=np.arange(L); kn[(i+q)%n]+=np.exp(-q/38.)*(np.sin(q*2*np.pi*1350/SR)+.7*np.sin(q*2*np.pi*2310/SR+k))*(1+.35*r.standard_normal())
        y=y+E['knock']*kn*(1.2 if load else .8)*(1.1 if rpm<1800 else .6)
    for order,g in E.get('whine',[]):   # gears, blowers: tied to the crank
        kk=int(round(order*CYC*2)); y=y+g*np.sin(2*np.pi*kk*t/n+.4*np.sin(2*np.pi*3*t/n))*(rpm/6000)*(1 if load else .4)
    y=hp(y,E.get('hp',55)*1.3,n)   # a handheld's speaker has nothing under 300: lean on the middle until the engine can be heard without its bass
    mid=np.tanh(1.8*bp(y,420,2600,n)/np.sqrt(np.mean(y**2))*1.2); fr=np.fft.rfftfreq(n,1/SR); want=.42 if load else .30
    y/=np.sqrt(np.mean(y**2)); base=y.copy()
    for g in np.arange(0,2.6,.1):
        y=base+g*mid; X=np.abs(np.fft.rfft(y))**2
        if X[(fr>=300)&(fr<6000)].sum()/X.sum()>=want: break
    rms=np.sqrt(np.mean(y**2)); y=y/rms*.16; y=np.tanh(y*1.6)/1.6
    return y
even=lambda n,o=0:[720/n*i+o for i in range(n)]
V8=[0,90,180,270,360,450,540,630]
def cross(d=9): return [a+(d if i in(1,2,4,7) else -d) for i,a in enumerate(V8)]   # the burble: two banks, uneven gaps at each pipe
S={
 'i4':   dict(rpms=[850,1700,2900,4300,6000],fire=even(4),uneven=.22,rough=.35,pulse=1.5,breath=.55,pipes=[(7.1,.52,.35,.7),(3.3,.4,.3,.4)],drive=1.5,body=[(210,.5),(520,.35),(1150,.18)],bright=2600,valves=8,tick=.10),
 'hatch':dict(rpms=[950,1900,3300,5000,6900],fire=even(3),uneven=.18,rough=.4,pulse=1.2,breath=.6,pipes=[(5.2,.55,.3,.8),(2.1,.45,.25,.5)],drive=1.7,body=[(330,.5),(760,.4),(1600,.25)],bright=3400,valves=6,tick=.14),
 'sport':dict(rpms=[1000,2200,3800,5800,8000],fire=even(8),uneven=.10,rough=.15,pulse=.85,breath=.7,pipes=[(4.4,.6,.22,.9),(2.7,.5,.2,.7),(9.0,.3,.4,.4)],drive=2.3,body=[(260,.4),(690,.5),(1450,.45),(2900,.2)],bright=5200,valves=8,tick=.05,whine=[(9.5,.012)]),
 'v8':   dict(rpms=[650,1400,2400,3600,5200],fire=cross(14),uneven=.38,rough=.35,pulse=2.1,breath=.45,pipes=[(10.5,.58,.35,.9),(5.1,.42,.3,.5)],drive=2.0,body=[(140,.5),(330,.55),(820,.3)],bright=2300,valves=8,tick=.05,hp=45),
 'truck':dict(rpms=[600,1050,1600,2200,2900],fire=even(6),uneven=.25,rough=.3,pulse=2.6,breath=.8,pipes=[(12.5,.5,.4,.8),(6.3,.4,.3,.4)],drive=1.8,body=[(120,.5),(270,.5),(640,.35)],bright=1900,valves=12,tick=.08,knock=.34,whine=[(14.3,.03),(21.7,.012)],hp=45),
 'boat': dict(rpms=[700,1600,2800,4000,5400],fire=even(6),uneven=.3,rough=.5,pulse=1.7,breath=1.2,pipes=[(8.2,.62,.45,1.0),(3.9,.5,.4,.6)],drive=2.1,body=[(190,.6),(440,.5),(980,.25)],bright=2100,valves=6,tick=.03,whine=[(6.5,.02)]),
 'ski':  dict(rpms=[1200,2600,4300,6200,8200],fire=even(6),uneven=.12,rough=.35,pulse=.8,breath=1.3,pipes=[(3.6,.62,.3,1.0),(1.9,.5,.25,.7)],drive=2.2,body=[(420,.5),(950,.5),(2100,.35)],bright=4200,valves=6,tick=.04,whine=[(12.5,.02)]),
 'moto': dict(rpms=[1300,3200,5800,8600,11600],fire=even(4),uneven=.08,rough=.16,pulse=.62,breath=.75,pipes=[(3.0,.62,.22,1.0),(1.7,.5,.2,.7),(6.1,.3,.35,.35)],drive=2.5,body=[(420,.45),(1050,.55),(2100,.45),(3300,.22)],bright=5600,valves=4,tick=.03,whine=[(6.3,.028)]),
 'twin': dict(rpms=[650,1250,2000,2900,4000],fire=[0,315],uneven=.30,rough=.55,pulse=2.4,breath=.45,pipes=[(9.2,.60,.32,1.0),(4.6,.45,.3,.6)],drive=2.4,body=[(110,.55),(260,.6),(620,.4),(1300,.2)],bright=2300,valves=4,tick=.10),
 'thump':dict(rpms=[1100,2400,4200,6200,8400],fire=[0],uneven=.22,rough=.55,pulse=1.5,breath=.7,pipes=[(5.0,.62,.25,1.0),(2.2,.5,.22,.7)],drive=2.7,body=[(190,.45),(560,.55),(1350,.5),(2600,.25)],bright=4200,valves=2,tick=.06),
 'moped':dict(rpms=[1400,2700,4300,5900,7400],fire=[0,360],uneven=.20,rough=.45,pulse=.75,breath=.55,pipes=[(2.9,.66,.3,1.0),(1.5,.5,.25,.6)],drive=1.9,body=[(640,.55),(1300,.5),(2500,.3)],bright=3900,valves=1,tick=.05),
}
if __name__=='__main__':
    out=sys.argv[1]; man=[]; tot=0
    for name,E in S.items():
        if len(sys.argv)>2 and name not in sys.argv[2:]: continue
        for i,rpm in enumerate(E['rpms']):
            for load in (1,0):
                y=engine(E,rpm,load,hash((len(name)*31+ord(name[0]),i,load))&0xffff); f=f'eng_{name}_{i}{"on" if load else "off"}.wav'; tot+=len(y)/SR
                w=wave.open(f'{out}/{f}','wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(y,-1,1)*32767).astype('<i2').tobytes()); w.close(); man.append(dict(name=f[:-4],file=f,loop=True,rpm=rpm,load=load,peak=float(np.abs(y).max())))
    json.dump(man,open(out+'/manifest.json','w'),indent=0); print('seconds',tot,'peaks',min(m['peak'] for m in man),max(m['peak'] for m in man))

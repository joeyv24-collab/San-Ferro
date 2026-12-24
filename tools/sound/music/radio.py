"""San Ferro car radio: shared synth, drum, mixing and mastering library. All buffers are circular, so every track loops exactly."""
import ctypes as C, numpy as np, os, re, itertools, zlib
import scipy.fft as F, scipy.signal as S
from scipy.io import wavfile
SR=64000; F4=np.float32
here=os.path.dirname(os.path.abspath(__file__))
lib=C.CDLL(os.path.join(here,'core.so'))
def struct(name,fields):
    fl=[]
    for f in fields.split():
        if '*' in f: a,b=f.split('*'); fl.append((a,C.c_double*int(b)))
        else: fl.append((f,C.c_double))
    return type(name,(C.Structure,),{'_fields_':fl})
Sub=struct('Sub','start dur freq from_ glide vel pan gain saw pulse pw pwmd pwmr tri sine sub noise uni det width ftype cut fenv ktrk res drive velcut lfor lfod fa fd fs fr a d s r vibr vibd vibdel penv pdec drift seed hp')
Fm=struct('Fm','start dur freq from_ glide vel pan gain a r det vibr vibd vibdel cr*4 mr*4 ix*4 id*4 is_*4 lv*4 dc*4 su*4 fb velix')
Ks=struct('Ks','start dur freq from_ glide vel pan gain t60 bright pick hard relt vibr vibd vibdel seed body')
fp=np.ctypeslib.ndpointer(F4,flags='C'); D=C.c_double; Lg=C.c_long
lib.sub_note.argtypes=[fp,fp,Lg,C.POINTER(Sub)]; lib.fm_note.argtypes=[fp,fp,Lg,C.POINTER(Fm)]; lib.ks_note.argtypes=[fp,fp,Lg,C.POINTER(Ks)]
lib.vdelay.argtypes=[fp,fp,Lg,fp]; lib.svfsweep.argtypes=[fp,fp,Lg,fp,D,C.c_int,D]; lib.phaser.argtypes=[fp,fp,Lg,fp,D,D]
lib.comp.argtypes=[fp,fp,fp,Lg,D,D,D,D,D,fp]; lib.limiter.argtypes=[fp,fp,Lg,D,D,D]; lib.limiter.restype=D
lib.place.argtypes=[fp,fp,Lg,fp,Lg,Lg,D,D]
for f in ('sub_note','fm_note','ks_note','vdelay','svfsweep','phaser','comp','place'): getattr(lib,f).restype=None
def mk(st,**k):
    o=st()
    for a,v in k.items():
        if isinstance(v,(list,tuple)):
            for i,x in enumerate(v): getattr(o,a)[i]=x
        else: setattr(o,a,float(v))
    return o
# ---------------------------------------------------------------- theory
PC={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def nn(s):
    m=re.fullmatch(r'([A-Ga-g])([#b]*)(-?\d)',s)
    if not m: raise ValueError('note '+s)
    return PC[m[1].upper()]+m[2].count('#')-m[2].count('b')+12*(int(m[3])+1)
def hz(m): return 440*2**((m-69)/12)
Q={'':(0,4,7),'m':(0,3,7),'5':(0,7),'7':(0,4,7,10),'m7':(0,3,7,10),'maj7':(0,4,7,11),'maj9':(0,4,7,11,14),'m9':(0,3,7,10,14),'9':(0,4,7,10,14),
 '13':(0,4,10,14,21),'6':(0,4,7,9),'m6':(0,3,7,9),'69':(0,4,7,9,14),'sus4':(0,5,7),'sus2':(0,2,7),'7sus4':(0,5,7,10),'9sus4':(0,5,7,10,14),'7b9':(0,4,7,10,13),
 '7#9':(0,4,7,10,15),'7#5':(0,4,8,10),'dim':(0,3,6),'dim7':(0,3,6,9),'m7b5':(0,3,6,10),'add9':(0,4,7,14),'madd9':(0,3,7,14),'m11':(0,3,7,10,14,17),'maj7#11':(0,4,7,11,18),'aug':(0,4,8)}
def chord(s):
    """'Fm9/Ab' -> (bass pc, [pcs])"""
    b=None
    if '/' in s: s,bs=s.split('/'); b=(PC[bs[0]]+bs.count('#')-bs[1:].count('b'))%12
    m=re.fullmatch(r'([A-G])([#b]?)(.*)',s); r=(PC[m[1]]+(m[2]=='#')-(m[2]=='b'))%12
    return (r if b is None else b),r,[(r+i)%12 for i in Q[m[3]]]
def voice(chords,lo,hi,n=4,start=None,rootless=False):
    """voice-led voicings: smallest total movement, no semitone clusters at the bottom, top line kept smooth"""
    out=[];prev=start; lo=nn(lo) if isinstance(lo,str) else lo; hi=nn(hi) if isinstance(hi,str) else hi
    for c in chords:
        b,r,p=chord(c); must=list(dict.fromkeys(p))
        if rootless and len(must)>n-0 and r in must: must.remove(r)
        if len(must)>n: # drop the fifth first, then the root
            for x in ((r+7)%12,r):
                if len(must)>n and x in must: must.remove(x)
        cand=[m for m in range(nn(lo) if isinstance(lo,str) else lo,(nn(hi) if isinstance(hi,str) else hi)+1) if m%12 in must]
        best=None
        for v in itertools.combinations(cand,n):
            pcs={x%12 for x in v}
            if len(pcs)<min(n,len(must)): continue
            iv=np.diff(v)
            if (iv<2).any() and iv[0]<3: continue
            if iv.max(initial=0)>9: continue
            cost=0.25*(v[-1]-v[0])+3*(iv==1).sum()
            if prev: cost+=sum(abs(a-b) for a,b in zip(v,prev))+0.8*abs(v[-1]-prev[-1])
            else: cost+=abs(np.mean(v)-(cand[0]+cand[-1])/2)
            if best is None or cost<best[0]: best=(cost,v)
        if best is None: return voice(chords,lo-1,hi+1,n,start,rootless)
        out.append(list(best[1])); prev=best[1]
    return out
def mel(s,beats=4,tr=0,vel=.75):
    """'C5:1 D5:.5? r:.5 >E5:2! | _:1 ...'  ! accent  ? soft  > slide from last note  _ tie. Every bar is checked for length."""
    ev=[];t=0.;last=None
    for bi,bar in enumerate(s.strip().strip('|').split('|')):
        t0=t
        for tok in bar.split():
            sl=tok[0]=='>'; tok=tok.lstrip('>'); v=vel
            while tok[-1] in '!?': v=min(1,v*1.28) if tok[-1]=='!' else v*.6; tok=tok[:-1]
            n,d=tok.split(':'); d=float(eval(d))
            if n=='_': ev[-1][1]+=d
            elif n!='r':
                ns=[nn(x)+tr for x in n.split('+')]
                ev.append([t,d,ns if len(ns)>1 else ns[0],v,last if sl else None]); last=ns[-1]
            t+=d
        assert abs(t-t0-beats)<1e-6,f'bar {bi+1} is {t-t0} beats: {bar}'
    return ev
# ---------------------------------------------------------------- filters / measurement (FFT = exactly circular)
_n={}
def bq(kind,f,g=0,q=.707):
    A=10**(g/40); w=2*np.pi*f/SR; al=np.sin(w)/(2*q); c=np.cos(w); r=2*np.sqrt(A)*al
    if kind=='pk': b=[1+al*A,-2*c,1-al*A];a=[1+al/A,-2*c,1-al/A]
    elif kind=='ls': b=[A*((A+1)-(A-1)*c+r),2*A*((A-1)-(A+1)*c),A*((A+1)-(A-1)*c-r)];a=[(A+1)+(A-1)*c+r,-2*((A-1)+(A+1)*c),(A+1)+(A-1)*c-r]
    elif kind=='hs': b=[A*((A+1)+(A-1)*c+r),-2*A*((A-1)+(A+1)*c),A*((A+1)+(A-1)*c-r)];a=[(A+1)-(A-1)*c+r,2*((A-1)-(A+1)*c),(A+1)-(A-1)*c-r]
    elif kind=='hp': b=[(1+c)/2,-(1+c),(1+c)/2];a=[1+al,-2*c,1-al]
    elif kind=='lp': b=[(1-c)/2,1-c,(1-c)/2];a=[1+al,-2*c,1-al]
    elif kind=='bp': b=[al,0,-al];a=[1+al,-2*c,1-al]
    return np.array(b),np.array(a)
def curve(eq,n):
    if n>400000: # the responses are smooth: work out every 24th bin and interpolate
        m=24; k=np.arange(0,n//2+m+1,m); H=_curve(eq,np.exp(-2j*np.pi*k/n)); a=np.arange(m)/m
        H=(H[:-1,None]*(1-a)+H[1:,None]*a).reshape(-1)[:n//2+1]; return H.astype(np.complex64)
    return _curve(eq,np.exp(-2j*np.pi*np.arange(n//2+1)/n)).astype(np.complex64)
def _curve(eq,z):
    H=np.ones(len(z),np.complex128)
    for e in eq:
        k,f=e[0],e[1]
        if k in('hp24','lp24'):
            for q in(.541,1.307): b,a=bq(k[:2],f,0,q); H*=(b[0]+z*(b[1]+z*b[2]))/(a[0]+z*(a[1]+z*a[2]))
            continue
        if k in('hp','lp','bp'): b,a=bq(k,f,0,e[2] if len(e)>2 else .707)
        else: b,a=bq(k,f,e[2],e[3] if len(e)>3 else .707)
        H*=(b[0]+z*(b[1]+z*b[2]))/(a[0]+z*(a[1]+z*a[2]))
    return H
def flt(x,eq):
    n=x.shape[-1]; return F.irfft(F.rfft(x,axis=-1,workers=2)*curve(eq,n),n,axis=-1,workers=2).astype(F4)
def one(x,eq): # one-shots: zero padded
    n=len(x)+8000; return flt(np.pad(np.asarray(x,F4),(0,n-len(x))),eq)[:len(x)]
KW=[('hs',1681.97,3.99984,.7072),('hp',38.135,.5003)]
def momentary(x,sr=SR):
    y=flt(x,KW); p=(y.astype(np.float64)**2).sum(0); h=int(.1*sr); m=len(p)//h; b=p[:m*h].reshape(m,h).mean(1); b=np.concatenate([b,b[:3]])
    return -0.691+10*np.log10(np.convolve(b,np.ones(4)/4,'valid')+1e-12)
def lufs(x):
    l=momentary(x); g=l[l>-70]
    if not len(g): return -99.
    t=10*np.log10(np.mean(10**(g/10)))-10; return float(10*np.log10(np.mean(10**(g[g>t]/10))))
db=lambda x:10**(x/20)
# ---------------------------------------------------------------- impulse responses
_ir={}
def reverb_ir(t60=1.8,hf=.45,pre=.015,bright=9000,lowcut=180,seed=1,shape='hall',early=.35):
    key=(t60,hf,pre,bright,lowcut,seed,shape,early)
    if key in _ir: return _ir[key]
    r=np.random.default_rng(seed); n=int(SR*min(t60*1.15+.05,6)); t=np.arange(n)/SR; out=np.zeros((2,n))
    edges=[60,250,700,1600,3500,7000,14000]
    for ch in range(2):
        w=r.standard_normal(n)
        for i in range(len(edges)-1):
            fr=i/(len(edges)-2); T=t60*((1.08 if i==0 else 1)*(1-fr)+hf*fr)
            sos=S.butter(2,[edges[i],edges[i+1]],'bp',fs=SR,output='sos'); out[ch]+=S.sosfilt(sos,w)*10**(-3*t/T)
        dens=1-np.exp(-t/(.018 if shape=='hall' else .004)); out[ch]*=dens
        if shape=='gate': g=.22; out[ch]=S.sosfilt(sos,w)*0+w*(t<g)*(0.6+.4*t/g)*np.where(t>g-.02,np.clip((g-t)/.02,0,1),1)
        for k in range(14): # early reflections
            d=int(SR*(.004+.05*(k/14)**1.2+.004*r.random())); out[ch,d]+=early*18*(.86**k)*r.choice([-1,1])*(.5+.5*r.random())
    p=int(pre*SR); out=np.pad(out,((0,0),(p,0)))
    sos=np.vstack([S.butter(1,bright,'lp',fs=SR,output='sos'),S.butter(2,lowcut,'hp',fs=SR,output='sos')]); out=S.sosfilt(sos,out)
    out/=np.sqrt((out**2).sum(1).mean()); _ir[key]=out.astype(F4); return _ir[key]
def spring_ir(seed=3,t=2.6):
    """two dispersive springs: every round trip smears into a downward 'drip' chirp"""
    n=int(SR*t); f=np.arange(n//2+1)*SR/n; out=[]
    for ch,(taus) in enumerate([(.0333,.0412),(.0361,.0389)]):
        H=np.zeros(n//2+1,complex)
        for j,tau in enumerate(taus):
            fc=4300+300*j+150*ch; x=np.clip(f/fc,0,.985); gd=tau/np.sqrt(1-x**2)*(1+.6*x**4)
            ph=-2*np.pi*np.cumsum(gd)*SR/n; mag=1/(1+(f/3900)**10)*(f/(f+140)); g=.80-.02*j
            for k in range(1,34): H+=(g**k)*mag**(.35*k+.65)*np.exp(1j*ph*(k*2-1))*(-1)**k
            x2=np.clip(f/9000,0,.95); H+=.25*(-1)**j*np.exp(-1j*2*np.pi*np.cumsum(tau*.55/np.sqrt(1-x2**2))*SR/n)/(1+(f/6500)**6)*(f/(f+400))
        y=F.irfft(H,n); y*=np.minimum(1,(t-np.arange(n)/SR)/.3); out.append(y)
    out=np.array(out); out/=np.sqrt((out**2).sum(1).mean()); return out.astype(F4)
def cab_ir(kind='brit',seed=5):
    """speaker cabinet: resonant low corner, scooped or barky mid, presence, steep fall above 4.5 kHz, plus cone break-up notches and a near-wall bounce"""
    n=4096; f=np.arange(n//2+1)*SR/n+1e-9; r=np.random.default_rng(seed)
    spec={'brit':[('hp',95,1.2),('pk',120,3,1.2),('pk',420,-2,.9),('pk',2300,2.5,1.1),('lp24',3900)],'surf':[('hp',110,.9),('pk',250,2,1),('pk',700,-2,.8),('pk',2600,1,1),('lp24',5200)],'bass':[('hp',50,1),('pk',90,3,1),('pk',500,-2,1),('pk',1500,3,1),('lp24',3800)]}[kind]
    H=curve(spec,n).astype(complex); ir=F.irfft(H,n); c=ir.copy()
    for k in range(9): d=int(SR*(.00012+.0016*r.random())); c[d:]+=ir[:-d]*.22*r.choice([-1,1])
    c*=np.exp(-np.arange(n)/900.); return (c/np.sqrt((c**2).sum())).astype(F4)
def conv(x,ir):
    n=x.shape[-1]; ir=np.atleast_2d(ir)
    k=np.zeros((ir.shape[0],n),F4)
    m=min(n,ir.shape[1]); k[:,:m]=ir[:,:m]
    return F.irfft(F.rfft(x,axis=-1,workers=2)*F.rfft(k,axis=-1,workers=2),n,axis=-1,workers=2).astype(F4)
def echo(x,tl,tr,fb,lp=3500,hp=250,ping=True):
    """tempo echo solved in closed form (LTI), each repeat a bit darker"""
    n=x.shape[-1]; w=2j*np.pi*np.arange(n//2+1)/n; X=F.rfft(x,axis=-1,workers=2); T=curve([('lp',lp),('hp',hp)],n)
    a=np.exp(-w*round(tl*SR))*T; b=np.exp(-w*round(tr*SR))*T
    if ping: m=(X[0]+X[1])*.5; den=1-fb*fb*a*b; l=a*m/den; r=fb*b*l
    else: l=a*X[0]/(1-fb*a); r=b*X[1]/(1-fb*b)
    return F.irfft(np.array([l,r]),n,axis=-1,workers=2).astype(F4)
# ---------------------------------------------------------------- nonlinear / moving effects
def sat(x,drive=2.,asym=0.,mix=1.): # level-independent: drive is relative to the signal's own loud level
    ref=np.percentile(np.abs(x[...,::7]),99.5)+1e-9; u=x/ref*drive; y=np.tanh(u+asym)-np.tanh(asym); y=y*ref/np.tanh(drive)
    y=y-y.mean(-1,keepdims=True); return (x*(1-mix)+y*mix).astype(F4)
def amp(x,gain=12,asym=.25,tone=(),second=2.5):
    """two valve stages with coupling-cap high-passes between, 128k oversampled"""
    n=x.shape[-1]; ref=np.percentile(np.abs(x[...,::7]),99)+1e-9; X=flt(x/ref,[('hp',130,.7),('pk',800,3,.6),('lp',3200,.6)])
    u=S.resample_poly(np.pad(X,[(0,0)]*(X.ndim-1)+[(64,64)],mode='wrap'),2,1,axis=-1)
    y=np.tanh(gain*u+asym)-np.tanh(asym); y=S.resample_poly(y,1,2,axis=-1)[...,64:64+n]
    y=flt(y.astype(F4),[('hp',90),('lp',7500)]+list(tone)); y=np.tanh(second*y-.1)+np.tanh(.1); return y.astype(F4)
def lfo(n,rate,ph=0,shape='sin'):
    T=n/SR; k=max(1,round(rate*T)); a=(np.arange(n)*(k/n)+ph)%1; return np.sin(2*np.pi*a).astype(F4) if shape=='sin' else (1-4*np.abs(a-.5)).astype(F4)
def vd(x,d):
    y=np.zeros_like(x); lib.vdelay(np.ascontiguousarray(x),y,len(x),np.ascontiguousarray(d,F4)); return y
def chorus(x,rate=.6,depth=2.2,base=9,mix=.45,wide=True):
    n=x.shape[-1]; o=[]
    for c in range(2):
        s=0
        for k in range(2): s=s+vd(x[c],(base+k*3.1+depth*lfo(n,rate*(1+.23*k),.25*c*(1 if wide else 0)+.37*k))*SR/1000)
        o.append(x[c]*(1-mix*.5)+s*mix*.6)
    return np.array(o,F4)
def tape(x,wow=.35,wdep=.7,flut=6.1,fdep=.05,seed=0):
    """wow, flutter and slow random drift: both channels together so the image stays put"""
    n=x.shape[-1]; r=np.random.default_rng(seed); K=max(8,int(n/SR*1.3)); p=r.standard_normal(K); a=np.arange(n)*(K/n); i=a.astype(int); f=a-i; f=f*f*(3-2*f)
    rw=p[i%K]*(1-f)+p[(i+1)%K]*f
    d=((1.5+wdep*2)+wdep*(.6*lfo(n,wow)+.45*rw)+fdep*lfo(n,flut))*SR/1000; d=np.maximum(d,2); return np.array([vd(x[0],d),vd(x[1],d)],F4)
def sweep(x,fc,res=.2,typ=0,drive=0.):
    fc=np.ascontiguousarray(np.broadcast_to(fc,x.shape[-1]),F4); y=np.zeros_like(x)
    for c in range(2): lib.svfsweep(np.ascontiguousarray(x[c]),y[c],x.shape[-1],fc,res,typ,drive)
    return y
def phaser(x,rate=.3,lo=300,hi=2500,fb=.4,mix=1.):
    n=x.shape[-1]; y=np.zeros_like(x)
    for c in range(2):
        l=.5+.5*lfo(n,rate,.12*c); lib.phaser(np.ascontiguousarray(x[c]),y[c],n,(lo*(hi/lo)**l).astype(F4),fb,mix)
    return y
def comp(x,over=6,ratio=3,att=.01,rel=.12,knee=6,key=None):
    """threshold sits `over` dB below the signal's own loud peaks"""
    x=np.ascontiguousarray(x,F4).copy(); k=np.abs(x).max(0) if key is None else key; th=20*np.log10(np.percentile(k[::5],99)+1e-9)-over; gr=np.zeros(x.shape[-1],F4)
    lib.comp(x[0],x[1],np.ascontiguousarray(k,F4),x.shape[-1],th,ratio,att,rel,knee,gr); return x
def width(x,w,mono_below=None):
    m=(x[0]+x[1])*.5; s=(x[0]-x[1])*.5*w
    if mono_below: s=flt(s,[('hp',mono_below)])
    return np.array([m+s,m-s],F4)
def haas(x,ms=11,g=.8): return np.array([x[0],np.roll(x[1],int(ms*SR/1000))*g],F4)
def harm(x,amt=.5,drive=5,lo=280,hi=2400,asym=.35):
    """bass for small speakers: harmonics made from the low end alone, laid back in above it"""
    y=flt(x,[('lp',420)]); y=sat(y,drive,asym); y=flt(y,[('hp24',lo),('lp24',hi)]); return x+y*amt*np.sqrt((x**2).mean()/((y**2).mean()+1e-12))
# ---------------------------------------------------------------- drums (one-shots at 64 kHz, returned peak = 1)
def T(d): return np.arange(int(d*SR))/SR
def fin(x,fade=.01,front=.0004):
    x=np.asarray(x,np.float64); x=x-0; m=int(fade*SR); x[-m:]*=np.linspace(1,0,m)**2; k=max(2,int(front*SR)); x[:k]*=np.linspace(0,1,k); return (x/np.abs(x).max()).astype(F4)
def nz(r,n): return r.standard_normal(n)
def bpn(r,n,lo,hi,o=2): return S.sosfilt(S.butter(o,[lo,min(hi,SR*.48)],'bp',fs=SR,output='sos'),nz(r,n+2000))[2000:]
def ker(kind,seed=0,**k):
    r=np.random.default_rng(zlib.crc32(kind.encode())+seed*101); j=lambda s:1+s*r.standard_normal(); g=k.get
    if kind=='kick':
        d=g('d',.32); t=T(d*1.5); f=g('f',50)*j(.006)+(g('top',170)*j(.03))*np.exp(-t/g('sw',.022))+g('top2',500)*np.exp(-t/.004); ph=2*np.pi*np.cumsum(f)/SR
        b=np.sin(ph)*np.exp(-t*2.6/d)*np.minimum(1,t/.0008); x=np.tanh(b*g('drv',2.2))/np.tanh(g('drv',2.2))
        c=bpn(r,len(t),1800,7000)*np.exp(-t/.004)*.30*g('click',1); beat=np.sin(2*np.pi*g('beat',2700)*t)*np.exp(-t/.0022)*.35*g('click',1)
        x=x+c+beat+bpn(r,len(t),180,700)*np.exp(-t/.03)*.18*g('air',1); return fin(one(x,[('hp',28),('pk',300,-g('scoop',3),.9)]),.06)
    if kind=='snare':
        d=g('d',.18); t=T(d*2.2); f=g('f',185)*j(.012); pb=1+.55*np.exp(-t/.007)
        b=np.sin(2*np.pi*np.cumsum(f*pb)/SR)*np.exp(-t/(d*.42))+.55*np.sin(2*np.pi*np.cumsum(f*1.78*pb)/SR+1)*np.exp(-t/(d*.26))+.22*np.sin(2*np.pi*f*2.7*t)*np.exp(-t/(d*.18))
        w=bpn(r,len(t),1100,5200,1)*np.exp(-t/(d*.45))+.8*bpn(r,len(t),4500,13000,1)*np.exp(-t/(d*.62)); w/=np.abs(w).max()
        st=bpn(r,len(t),900,9000,1)*np.exp(-t/.0035); st/=np.abs(st).max(); x=g('body',.75)*b+g('wire',.75)*w+g('stick',.7)*st
        return fin(np.tanh(one(x,[('hp',110)])*g('drv',1.6)),.03)
    if kind=='rim':
        t=T(.09); x=sum(a*np.sin(2*np.pi*f*j(.01)*t+i)*np.exp(-t/q) for i,(f,a,q) in enumerate([(470,.6,.014),(1120,.9,.011),(1720,1,.009),(2850,.5,.005),(4100,.35,.003)])); x+=.5*bpn(r,len(t),1500,8000)*np.exp(-t/.0015)
        return fin(np.tanh(x*1.6),.02)
    if kind=='clap':
        d=g('d',.16); t=T(d*2.2); e=np.zeros(len(t))
        for i,o in enumerate([0,.0098*j(.08),.0205*j(.08),.0288*j(.06)]):
            q=t-o; e+=np.where(q>=0,np.exp(-np.maximum(q,0)/(.0032 if i<3 else d*.38)),0)*[.75,.8,.9,1][i]
        n=nz(r,len(t)+2000); x=S.sosfilt(S.butter(2,[820,2300],'bp',fs=SR,output='sos'),n)[2000:]*1.6+S.sosfilt(S.butter(1,[2300,9500],'bp',fs=SR,output='sos'),n)[2000:]*.55
        return fin(np.tanh(x*e*1.5),.04)
    if kind=='snap':
        t=T(.12); x=bpn(r,len(t),1900,3400,2)*np.exp(-t/.018)+.5*np.where(t>.011,1,0)*bpn(r,len(t),1500,5200,1)*np.exp(-np.maximum(t-.011,0)/.012); return fin(x,.03)
    if kind in('hat','ohat','ride','crash','bellride'):
        d={'hat':.045,'ohat':.32,'ride':.9,'crash':1.7,'bellride':.8}[kind]*g('d',1); t=T(d*(2.4 if kind=='hat' else 1.7)); x=np.zeros(len(t))
        base=g('f',1)*j(.004); fr=np.array([263.,400,421,474,587,845,1203,1530])*base
        if kind in('hat','ohat'):
            for i,f in enumerate(fr[:6]): x+=S.square(2*np.pi*(f*1.55*t+r.random()))
            x=S.sosfilt(S.butter(3,6200,'hp',fs=SR,output='sos'),x)*.55; x/=np.abs(x).max(); w=bpn(r,len(t),6500,15000,1); w/=np.abs(w).max(); x=x*.6+w*g('noise',.7)
            x*=np.exp(-t/(d*.42))+.5*np.exp(-t/.004)
        else:
            m=220 if kind=='crash' else 190; f=np.sort(np.exp(r.uniform(np.log(1500 if kind!='crash' else 900),np.log(14800),m)))
            for q in f: x+=np.sin(2*np.pi*q*t+6.28*r.random())*np.exp(-t/(d*.45*(3500/(q+2200))**.55))*(q/3000)**.8*r.uniform(.3,1)
            x/=np.abs(x).max(); w=bpn(r,len(t),4500,15000,1); w/=np.abs(w).max(); x=x*.8+w*(.45*np.exp(-t/(d*.22)) if kind=='crash' else .12*np.exp(-t/.05))
            if kind!='crash': x+=.5*bpn(r,len(t),3000,10000)*np.exp(-t/.0018)
            if kind=='bellride': x=x*.6+.5*sum(np.sin(2*np.pi*q*t)*np.exp(-t/.22) for q in(822,1251,1893,2610))/2
            if kind=='crash': x*=np.minimum(1,.35+t/.012)
        return fin(x,d*.4,.0002)
    if kind=='tom':
        f=g('f',110); d=g('d',.32); t=T(d*1.8); q=f*(1+.45*np.exp(-t/.03)); ph=2*np.pi*np.cumsum(q)/SR; x=np.sin(ph)*np.exp(-t/(d*.42))+.35*np.sin(ph*1.59)*np.exp(-t/(d*.2))+.2*np.sin(ph*2.14)*np.exp(-t/(d*.12))+.35*bpn(r,len(t),700,5000)*np.exp(-t/.007)+.12*bpn(r,len(t),200,1200)*np.exp(-t/.09)
        return fin(np.tanh(x*1.8),.05)
    if kind=='conga':
        f=g('f',210)*j(.008); m=g('mode','open'); d={'open':.26,'mute':.07,'slap':.10,'bass':.22}[m]; t=T(d*2.2); q=f*(.62 if m=='bass' else 1)*(1+.10*np.exp(-t/.012)); ph=2*np.pi*np.cumsum(q)/SR
        x=np.sin(ph)*np.exp(-t/(d*.42))+.42*np.sin(1.61*ph+.5)*np.exp(-t/(d*.2))+.25*np.sin(2.22*ph)*np.exp(-t/(d*.13))+.14*np.sin(3.1*ph)*np.exp(-t/(d*.08))
        x+={'open':.22,'mute':.35,'slap':1.3,'bass':.12}[m]*bpn(r,len(t),900 if m!='bass' else 300,5500 if m!='bass' else 1200,1)*np.exp(-t/(.004 if m!='slap' else .009))*1.4; return fin(np.tanh(1.4*x),.03)
    if kind=='bongo': 
        f=g('f',420)*j(.008); t=T(.2); ph=2*np.pi*np.cumsum(f*(1+.08*np.exp(-t/.006)))/SR; return fin(np.sin(ph)*np.exp(-t/.045)+.4*np.sin(1.6*ph)*np.exp(-t/.02)+.5*bpn(r,len(t),1500,7000)*np.exp(-t/.004),.04)
    if kind=='guiro':
        d=g('d',.24); n=int(d*SR); x=np.zeros(n+3000); sp=g('n',26); down=g('down',1)
        for i in range(int(sp)):
            u=(i+.15*r.random())/sp; p=int((u**(.85 if down else 1.15))*n); k=T(.014); a=(.55+.45*np.sin(np.pi*min(1,u*1.15)))*r.uniform(.75,1.1)
            c=sum(q*np.sin(2*np.pi*f*r.uniform(.97,1.03)*k)*np.exp(-k/s) for f,q,s in((2350,.9,.0022),(3650,1,.0016),(5400,.7,.001),(1150,.4,.002)))+.35*nz(r,len(k))*np.exp(-k/.0008); e=min(len(k),len(x)-p); x[p:p+e]+=a*c[:e]
        return fin(one(x,[('hp',700),('pk',3200,3,1)]),.01)
    if kind=='cowbell':
        f=g('f',562)*j(.004); t=T(.35); x=(S.square(2*np.pi*f*t)+S.square(2*np.pi*f*1.482*t+1))*(np.exp(-t/.018)*.7+np.exp(-t/.09)*.4); return fin(np.tanh(one(x,[('bp',f*2.1,.9),('hp',400)])*2),.05)
    if kind=='shaker':
        d=g('d',.07); t=T(d*2); e=np.minimum(1,t/(d*.45))**1.6*np.exp(-np.maximum(t-d*.45,0)/(d*.3)); return fin(bpn(r,len(t),4800,12000,1)*e,.02)
    if kind=='tamb':
        d=g('d',.13); t=T(d*2.2); x=.35*bpn(r,len(t),5500,14000,1)*np.exp(-t/(d*.4))
        for q in np.exp(r.uniform(np.log(4200),np.log(12500),22)): o=r.uniform(0,.012); x+=.22*np.sin(2*np.pi*q*t)*np.exp(-np.maximum(t-o,0)/(d*r.uniform(.2,.5)))*(t>o)
        return fin(x+.5*bpn(r,len(t),1200,6000)*np.exp(-t/.003),.04)
    if kind=='timbale':
        f=g('f',330)*j(.006); t=T(.45); x=sum(a*np.sin(2*np.pi*f*m*t+i)*np.exp(-t/q) for i,(m,a,q) in enumerate([(1,1,.10),(1.59,.6,.07),(2.14,.5,.05),(2.65,.35,.05),(3.6,.35,.035),(5.1,.25,.03)])); return fin(np.tanh(x+.8*bpn(r,len(t),2000,9000)*np.exp(-t/.003)),.08)
    if kind=='clave':
        t=T(.12); f=g('f',2480)*j(.003); return fin(np.sin(2*np.pi*f*t)*np.exp(-t/.022)+.25*np.sin(2*np.pi*f*2.71*t)*np.exp(-t/.006),.03)
    if kind=='whistle':
        d=g('d',.3); t=T(d); tr=36*j(.03); a=.62+.38*np.sin(2*np.pi*tr*t+1.5*np.sin(2*np.pi*tr*t)); f=g('f',2550)*(1+.022*np.sin(2*np.pi*tr*t))*(1-.12*np.exp(-t/.02)); ph=2*np.pi*np.cumsum(f)/SR
        x=(np.sin(ph)+.18*np.sin(2*ph)+.4*np.sin(ph*1.063))*a+.12*bpn(r,len(t),1800,5200); return fin(x*np.minimum(1,t/.012)*np.minimum(1,(d-t)/.03),.02,.004)
    if kind=='sub808':
        f=g('f',55); d=g('d',.6); t=T(d*1.5); ph=2*np.pi*np.cumsum(f*(1+2.2*np.exp(-t/.012)))/SR; return fin(np.tanh(np.sin(ph)*np.exp(-t*2.5/d)*2.6),.1)
    if kind=='scratch':
        t=T(.16); f=700+1500*np.abs(np.sin(2*np.pi*9*t+g('p',0))); x=np.tanh(3*np.sin(2*np.pi*np.cumsum(f*.35)/SR))*.4+bpn(r,len(t),600,4000); return fin(one(x*np.sin(np.pi*t/.16)**.6,[('bp',1600,.8)]),.02)
    raise KeyError(kind)
VAR={}
_soft={}
def soften(kind,x,k): # quiet hits are duller, not just quieter
    if kind in('hat','ohat','shaker','crash','ride','tamb','guiro'): return x
    i=id(x)
    if i not in _soft: _soft[i]=one(x,[('hs',1800,-6)])
    return _soft[i]
def by(seq,per=16): return lambda i: seq[(i//per)%len(seq)]
def shots(kind,nvar=4,**k):
    key=(kind,nvar,tuple(sorted(k.items())))
    if key not in VAR: VAR[key]=[ker(kind,i,**k) for i in range(nvar)]
    return VAR[key]
# ---------------------------------------------------------------- instrument presets
SUBD=dict(from_=0,glide=0,pan=0,gain=.2,pw=.5,uni=1,det=10,width=.7,ftype=0,cut=2000,drive=1,fa=.002,fd=.3,fs=.4,fr=.3,a=.004,d=.3,s=.7,r=.15,pdec=.05,drift=4,vibr=5.2,vibdel=.25,ktrk=.4,velcut=1)
P={
 'pad':dict(saw=.8,pulse=.25,pwmd=.18,pwmr=.35,uni=5,det=16,width=.95,cut=850,fenv=1.1,fa=.7,fd=2,fs=.7,res=.12,a=.45,d=2,s=.85,r=1.1,gain=.10,lfor=.13,lfod=.35,hp=120),
 'warm':dict(tri=.7,saw=.35,uni=3,det=9,width=.8,cut=700,fenv=.9,fa=.05,fd=.8,fs=.4,res=.05,a=.03,d=1.4,s=.6,r=.5,gain=.16,hp=90),
 'strings':dict(saw=1,uni=7,det=21,width=1,ftype=1,cut=3200,fenv=.7,fa=.12,fd=1,fs=.7,a=.07,d=1,s=.85,r=.32,gain=.10,hp=220,vibr=5.6,vibd=7,vibdel=.15),
 'super':dict(saw=1,pulse=.2,uni=7,det=19,width=.9,cut=4200,fenv=1.4,fa=.01,fd=.5,fs=.5,res=.15,a=.006,d=.8,s=.75,r=.22,gain=.12,hp=180,vibr=5.4,vibd=11,vibdel=.3),
 'pluck':dict(saw=.8,pulse=.4,pw=.35,uni=3,det=9,width=.7,cut=750,fenv=2.6,fa=.001,fd=.16,fs=.05,res=.35,a=.002,d=.28,s=.12,r=.2,gain=.18,hp=150),
 'arp':dict(saw=.7,pulse=.5,pw=.28,uni=2,det=8,width=.5,cut=900,fenv=2.2,fa=.001,fd=.13,fs=.12,res=.45,a=.002,d=.22,s=.25,r=.12,gain=.17,hp=140),
 'stab':dict(saw=1,uni=5,det=14,width=.9,cut=1100,fenv=1.8,fa=.002,fd=.22,fs=.15,res=.22,a=.003,d=.3,s=.35,r=.13,gain=.13,hp=160),
 'brass':dict(saw=1,uni=3,det=8,width=.6,cut=900,fenv=2.2,fa=.035,fd=.3,fs=.55,res=.1,a=.018,d=.5,s=.8,r=.1,gain=.17,hp=130,penv=-.5,pdec=.06),
 'rubber':dict(saw=.55,pulse=.7,pw=.42,sub=.55,cut=230,fenv=3.1,fa=.004,fd=.17,fs=.18,res=.5,drive=1.8,a=.003,d=.4,s=.75,r=.05,gain=.34,ktrk=.6),
 'funkbass':dict(saw=.8,pulse=.4,pw=.3,sub=.35,cut=260,fenv=2.9,fa=.002,fd=.12,fs=.2,res=.42,drive=2,a=.002,d=.25,s=.7,r=.045,gain=.32,ktrk=.5,velcut=2),
 'discobass':dict(saw=.7,tri=.6,sub=.0,cut=420,fenv=2.2,fa=.001,fd=.1,fs=.18,res=.25,drive=1.8,a=.002,d=.3,s=.6,r=.05,gain=.38,ktrk=.4,velcut=1.6),
 'acid':dict(saw=1,cut=260,fenv=3.2,fa=.001,fd=.14,fs=.08,res=.72,drive=2.2,a=.002,d=.3,s=.6,r=.04,gain=.3),
 'synbass':dict(saw=.9,pulse=.5,sub=.5,uni=2,det=6,width=0,cut=330,fenv=2.3,fa=.002,fd=.13,fs=.22,res=.3,drive=1.7,a=.002,d=.3,s=.7,r=.04,gain=.3,ktrk=.4),
 'worm':dict(saw=.4,sine=.55,pulse=.12,uni=2,det=5,width=.35,cut=2600,fenv=.4,fa=.02,fd=.5,fs=.7,res=.1,a=.016,d=.6,s=.9,r=.09,gain=.24,vibr=5.5,vibd=20,vibdel=.22,hp=200),
 'whistle':dict(sine=1,noise=.012,cut=9000,a=.03,d=.4,s=.9,r=.12,gain=.26,vibr=5.3,vibd=17,vibdel=.2,penv=-1.2,pdec=.07,velcut=0),
 'lead':dict(saw=.8,pulse=.5,pw=.35,pwmd=.1,pwmr=.6,uni=3,det=9,width=.5,cut=2100,fenv=1.4,fa=.01,fd=.5,fs=.55,res=.2,drive=1.3,a=.006,d=.6,s=.85,r=.12,gain=.17,vibr=5.6,vibd=16,vibdel=.28,hp=180),
 'soft':dict(tri=.9,sine=.35,saw=.08,uni=2,det=7,width=.4,cut=2200,fenv=.6,fa=.02,fd=.6,fs=.5,a=.022,d=.8,s=.75,r=.2,gain=.24,vibr=4.8,vibd=11,vibdel=.3,hp=150),
 'combo':dict(pulse=.8,tri=.4,pw=.5,uni=2,det=6,width=.5,ftype=1,cut=3800,fs=1,fenv=0,a=.004,d=1,s=.95,r=.04,gain=.13,vibr=6.4,vibd=9,vibdel=0,hp=220),
 'accord':dict(pulse=.6,pw=.22,saw=.4,uni=3,det=13,width=.45,ftype=1,cut=4300,fenv=.25,fa=.05,fd=.4,fs=.8,a=.022,d=.5,s=.9,r=.055,gain=.14,vibr=5,vibd=5,vibdel=.2,hp=240),
}
FMD=dict(from_=0,glide=0,pan=0,gain=.25,a=.002,r=.25,det=0,velix=1.2,fb=0,vibr=5,vibd=0,vibdel=.2)
FM={
 'ep':dict(cr=[1,1,2.001],mr=[1,14,1],ix=[1.25,.55,.35],id=[1.3,.16,.7],is_=[.25,0,.1],lv=[1,.32,.12],dc=[5,.7,1.8],su=[0,0,0],r=.22,det=5,gain=.26),
 'epdark':dict(cr=[1,1],mr=[1,7],ix=[1.35,.5],id=[1.6,.14],is_=[.4,0],lv=[1,.4],dc=[7,.7],su=[0,0],r=.3,det=6,gain=.3),
 'bell':dict(cr=[1,2.76,5.4],mr=[3.5,1.41,2.1],ix=[1.4,.7,.5],id=[.5,.25,.1],is_=[.12,0,0],lv=[.8,.3,.16],dc=[1.6,.8,.3],su=[0,0,0],r=.6,det=6,gain=.22),
 'glock':dict(cr=[1,2.756,5.404],mr=[1,1,1],ix=[.25,.1,0],id=[.1,.05,.05],is_=[0,0,0],lv=[.8,.35,.15],dc=[1.1,.35,.14],su=[0,0,0],r=.5,det=3,gain=.22),
 'marimba':dict(cr=[1,3.93,9.2],mr=[1,1,1],ix=[.3,.2,0],id=[.05,.03,.03],is_=[0,0,0],lv=[1,.3,.1],dc=[.5,.12,.04],su=[0,0,0],r=.2,gain=.3),
 'steel':dict(cr=[1,2.0,3.01],mr=[2,1,1],ix=[.9,.6,.5],id=[.35,.3,.2],is_=[.1,0,0],lv=[.9,.45,.25],dc=[.9,.7,.35],su=[0,0,0],r=.25,det=8,gain=.23),
 'dx':dict(cr=[1,1,1],mr=[1,3,1],ix=[2.6,.9,.4],id=[.35,.1,.8],is_=[.3,0,.2],lv=[.7,.4,.4],dc=[1.2,.4,1.4],su=[.25,0,.2],fb=.7,r=.08,gain=.28),
}
KSD=dict(from_=0,glide=0,pan=0,gain=.8,t60=3,bright=.75,pick=.18,hard=.5,relt=.09,vibr=5.4,vibd=0,vibdel=.25,body=.6)
KP={
 'clean':dict(t60=4.5,bright=.72,pick=.22,hard=.32),'surf':dict(t60=3.2,bright=.82,pick=.12,hard=.6),'dist':dict(t60=6,bright=.74,pick=.16,hard=.5,relt=.05),
 'chug':dict(t60=.32,bright=.45,pick=.12,hard=.5,relt=.04),'mute':dict(t60=.22,bright=.6,pick=.12,hard=.55,relt=.04),'funk':dict(t60=1.3,bright=.8,pick=.10,hard=.65,relt=.04),
 'pickbass':dict(t60=2.8,bright=.55,pick=.13,hard=.55,relt=.05,gain=1),'finger':dict(t60=2.2,bright=.36,pick=.25,hard=.16,relt=.05,gain=1.2),'nylon':dict(t60=2.2,bright=.6,pick=.28,hard=.3,relt=.12),
}
# ---------------------------------------------------------------- song
class Part:
    def __init__(s,song,name,scale=True,tonal=True): s.g=song;s.name=name;s.b=np.zeros((2,song.N),F4);s.notes=[];s.k=0;s.rng=np.random.default_rng(zlib.crc32((song.title+name).encode()));s.tonal=tonal
    def play(me,ev,inst,at=0,tr=0,vel=1,gate=.92,hum=.006,velh=.07,strum=0,pan=None,lay=0,mono=False,**kw):
        """ev: list of (beat,dur,note|[notes],vel[,slide_from]); at: bar number the events count from"""
        g=me.g; tab,base,st,fn=(P,SUBD,Sub,lib.sub_note) if inst in P else (FM,FMD,Fm,lib.fm_note) if inst in FM else (KP,KSD,Ks,lib.ks_note)
        ev=sorted(ev,key=lambda e:e[0])
        for i,e in enumerate(ev):
            b,d,ns,v=e[:4]; fr=e[4] if len(e)>4 else None; b=b+at*g.bpb; ns=ns if isinstance(ns,(list,tuple)) else [ns]
            jit=float(np.clip(me.rng.normal(0,hum),-2.2*hum,2.2*hum)); t0=g.sec(b)+jit+lay; t1=g.sec(b+d)
            for q,m in enumerate(ns):
                m=m+tr; me.k+=1; vv=float(np.clip(v*vel*(1+me.rng.normal(0,velh)),.05,1.1))
                k={**base,**tab[inst],**kw}; k['gain']=k['gain']*(1 if inst in KP else vv**1.15)
                if pan is not None: k['pan']=pan
                if 'pspread' in k: ps=k.pop('pspread'); k['pan']=ps*(2*q/max(1,len(ns)-1)-1)
                if fr is not None: k['from_']=hz(fr+tr); k['glide']=k['glide'] or .07
                t=t0+q*strum; dur=max(.02,(t1-g.sec(b))*gate-(q*strum))
                if inst not in FM: k['seed']=me.k*3+len(me.name)*17
                fn(me.b[0],me.b[1],g.N,mk(st,start=max(0,t) if t>-.05 and b==0 else t,dur=dur,freq=hz(m),vel=vv,**k))
                me.notes.append((b,d,m,vv))
        return me
    def hits(s,pat,kind,at=0,bars=1,gain=1.,pan=0.,hum=.004,velh=.10,steps=16,lay=0.,choke=None,rolls=3,**k):
        """drum strings: X accent x hit o soft - ghost . rest f flam r roll. pattern repeats over `bars`; '|' and spaces ignored"""
        g=s.g; pat=re.sub(r'[\s|]','',pat); assert len(pat)%steps==0,(len(pat),pat); V=shots(kind,4,**k); n=bars*steps; V_={'X':1.,'x':.8,'o':.52,'-':.27,'f':.9,'r':.62}
        for i in range(n):
            c=pat[i%len(pat)]
            if c=='.': continue
            v=V_[c]; b=(at+i/steps)*g.bpb; hs=[(0,v)]
            if c=='f': hs=[(-.024,v*.4),(0,v)]
            if c=='r': st=60/g.bpm*g.bpb/steps/rolls; hs=[(q*st,v*(.7+.3*q/rolls)) for q in range(rolls)]
            for dt,vv in hs:
                vv=float(np.clip(vv*(1+s.rng.normal(0,velh)),.05,1.15)); t=g.sec(b)+dt+lay+float(np.clip(s.rng.normal(0,hum),-2*hum,2*hum)); x=V[s.rng.integers(len(V))]
                if vv<.6: x=soften(kind,x,k)
                p=pan+s.rng.normal(0,.03); st=int(round(t*SR)); l=np.cos((p+1)*np.pi/4)*1.414*vv*gain; r=np.sin((p+1)*np.pi/4)*1.414*vv*gain
                if choke: # let the next hat close this one
                    m=min(len(x),int((g.sec(b+g.bpb/steps*choke)-g.sec(b))*SR)); x=x[:m].copy(); q=min(m,900); x[-q:]*=np.linspace(1,0,q)
                lib.place(s.b[0],s.b[1],g.N,x,len(x),st%g.N,l,r)
                if s.name=='kick': g.kicks.append((t,vv))
        return s
    # -- processing chain
    def fx(s,f,*a,**k): s.b=np.ascontiguousarray(f(s.b,*a,**k),F4); return s
    def eq(s,*e): return s.fx(flt,e)
    def auto(s,pts,interp='lin'): # gain automation in dB over bars
        s.b*=db(s.g.curve(pts)).astype(F4); return s
    def cutauto(s,pts,res=.25,typ=3,drive=.0): return s.fx(sweep,s.g.curve(pts,True),res,typ,drive)
    def duck(s,depth=.7,rel=.22,att=.004,hold=.02):
        g=s.g; e=np.zeros(g.N,F4)
        n=int((att+hold+rel*2.2)*SR); t=np.arange(n)/SR; c=np.where(t<att,t/att,np.where(t<att+hold,1,.5+.5*np.cos(np.pi*np.clip((t-att-hold)/rel,0,1)))).astype(F4)
        for k,v in g.kicks:
            st=int((k-att)*SR); ix=(np.arange(n)+st)%g.N; e[ix]=np.maximum(e[ix],c*min(1,v*1.1))
        s.b*=1-depth*e; return s
    def out(s,lu,rev=None,dly=None,room=None,wide=None,mono=None):
        """set the part's own loudness (LUFS while it is playing), then mix it and its sends"""
        g=s.g
        if wide is not None or mono: s.b=width(s.b,1 if wide is None else wide,mono)
        s.b*=db(lu+g.trim.get(s.name,0)-lufs(s.b)); g.mix+=s.b; g.parts[s.name]=(s.b if g.keep else None,s.notes,lu,s.tonal)
        for nm,a in(('rev',rev),('dly',dly),('room',room)):
            if a is not None: g.send(nm)[:]+=s.b*db(a)
        return s
class Song:
    def __init__(s,title,bpm,bars,key,bpb=4,swing=.5,grid=.25,sections=(),keep=True,trim=None):
        s.title,s.bpm,s.bars,s.key,s.bpb,s.swing,s.grid=title,bpm,bars,key,bpb,swing,grid; s.sections=sections; s.keep=keep; s.trim=trim or {}
        s.N=4*F.next_fast_len(int(round(bars*bpb*60/bpm*SR/4)),real=False); s.bpm=bars*bpb*60*SR/s.N; s.mix=np.zeros((2,s.N),F4); s.parts={}; s.sends={}; s.kicks=[]
    def sec(s,b):
        p=2*s.grid; k=np.floor(b/p+1e-9); x=(b-k*p)/p; w=x/.5*s.swing if x<.5 else s.swing+(x-.5)/.5*(1-s.swing); return float((k+w)*p*60/s.bpm)
    def part(s,name,tonal=True): return Part(s,name,tonal=tonal)
    def send(s,n):
        if n not in s.sends: s.sends[n]=np.zeros((2,s.N),F4)
        return s.sends[n]
    def curve(s,pts,log=False):
        x=np.arange(0,s.N,64)/s.N*s.bars; xs=[p[0] for p in pts]; ys=np.array([p[1] for p in pts],float)
        y=np.interp(x,xs,np.log(ys) if log else ys); y=np.convolve(np.concatenate([y[-40:],y,y[:40]]),np.hanning(83)[1:-1]/41,'same')[40:-40]; y=np.exp(y) if log else y; return np.interp(np.arange(s.N),np.arange(0,s.N,64),y).astype(F4)
    def ret(s,name,x,lu=None):
        if lu is not None: x=x*db(lu)
        s.mix+=x; s.parts['~'+name]=(x if s.keep else None,[],0,False)
    def master(s,eq=(),glue=4,drive=.9,target=-16.,ceil=-1.25,side=1.0,ride=None):
        drive*=.5
        if ride: s.mix*=db(s.curve(ride)).astype(F4)
        x=flt(s.mix,[('hp',32,.7)]+list(eq)); x=width(x,side,130); x=comp(x,glue,2,.025,.18,8)
        pk=np.percentile(np.abs(x[:,::3]),99.9); u=x/pk*drive; x=np.where(np.abs(u)<9,np.tanh(u),0)*pk/drive; x=x.astype(F4)
        g=0.
        y=None
        for it in range(5):
            y=np.ascontiguousarray(x*db(g if it else target-lufs(x)),F4)
            if it==0: g=target-lufs(x)
            s.gr=lib.limiter(y[0],y[1],s.N,db(ceil),.004,.09); l=lufs(y)
            if abs(l-target)<.05: break
            g+=target-l
        z=F.irfft(F.rfft(y,axis=-1)[:,:s.N//4+1],s.N//2,axis=-1)/2
        pk=np.abs(z).max(); lim=db(-1.02)
        if pk>lim: z=np.clip(z,-lim,lim)
        s.final=z.astype(F4); s.lufs=lufs(F.irfft(np.pad(F.rfft(z,axis=-1),((0,0),(0,s.N//2-s.N//4))),s.N,axis=-1).astype(F4)*2); return s
    def write(s,path):
        r=np.random.default_rng(1); q=np.round(s.final*32767+(r.random(s.final.shape)-r.random(s.final.shape))*.5); wavfile.write(path,32000,np.clip(q,-32768,32767).astype(np.int16).T)
def bars(ev,n,length,bpb=4): return [[e[0]+k*length*bpb]+list(e[1:]) for k in range(n) for e in ev]
def rhythm(pat,notes,at=0,bpb=4,steps=16,dur=None,vel=.75):
    """play a chord or note on a drum-string rhythm; '_' holds the last hit"""
    pat=re.sub(r'[\s|]','',pat); V_={'X':1.,'x':.8,'o':.52,'-':.3}; ev=[]
    for i,c in enumerate(pat):
        if c in V_: ev.append([at*bpb+i*bpb/steps,bpb/steps,notes(i) if callable(notes) else notes,V_[c]*vel/.8])
        elif c=='_' and ev: ev[-1][1]+=bpb/steps
    if dur:
        for e in ev:e[1]=dur
    return ev

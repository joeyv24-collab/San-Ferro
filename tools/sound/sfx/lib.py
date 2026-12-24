# San Ferro one-shots: shared synthesis tools. Everything runs at 96 kHz, delivered at 32 kHz.
import numpy as np, ctypes, os, zlib, json, subprocess, sys
from scipy import signal as S
from scipy.ndimage import maximum_filter1d, uniform_filter1d
from scipy.io import wavfile
H=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(H,'..','out')
so=os.path.join(H,'dsp.so')
if not os.path.exists(so) or os.path.getmtime(so)<os.path.getmtime(so[:-2]+'c'):
    subprocess.check_call(['gcc','-O3','-ffast-math','-shared','-fPIC','-o',so,so[:-2]+'c','-lm'])
C=ctypes.CDLL(so); D=ctypes.c_double; I=ctypes.c_int
def P(a): return a.ctypes.data_as(ctypes.POINTER(D))
SR=96000
class G: r=np.random.default_rng(0)
def seed(s): G.r=np.random.default_rng(zlib.crc32(s.encode()))
def u(a,b): return float(G.r.uniform(a,b))
def N(t): return int(round(t*SR))
def tt(n): return np.arange(n)/SR
def z(t): return np.zeros(N(t))
def noise(t): return G.r.standard_normal(N(t))
def arr(v,n): return np.ascontiguousarray(np.broadcast_to(np.asarray(v,float),(n,)),dtype=float).copy()
def svf(x,fc,q=0.707,mode='lp'):
    n=len(x);y=np.zeros(n);x=np.ascontiguousarray(x,dtype=float)
    C.svf(P(x),P(y),I(n),P(arr(fc,n)),P(arr(q,n)),I({'lp':0,'bp':1,'hp':2}[mode]),D(SR));return y
def but(x,lo=None,hi=None,o=2):
    if lo: x=S.sosfilt(S.butter(o,lo,'hp',fs=SR,output='sos'),x)
    if hi: x=S.sosfilt(S.butter(o,hi,'lp',fs=SR,output='sos'),x)
    return x
def peak(x,f,db,q=1.0):   # RBJ peaking eq
    A=10**(db/40);w=2*np.pi*f/SR;al=np.sin(w)/2/q
    b=[1+al*A,-2*np.cos(w),1-al*A];a=[1+al/A,-2*np.cos(w),1-al/A];return S.lfilter(np.array(b)/a[0],np.array(a)/a[0],x)
def expd(t,tau,a=0.0):
    n=N(t);x=tt(n);e=np.exp(-x/tau)
    if a>0: k=N(a);e[:k]*=0.5-0.5*np.cos(np.pi*np.arange(k)/k)
    m=n//5;e[n-m:]*=.5+.5*np.cos(np.pi*np.arange(m)/max(m,1));return e
def pts(t,*p):  # piecewise linear envelope (time,value) pairs
    p=np.array(p,float);return np.interp(tt(N(t)),p[:,0],p[:,1])
def gpts(t,*p):  # geometric interpolation (for frequencies)
    p=np.array(p,float);return np.exp(np.interp(tt(N(t)),p[:,0],np.log(p[:,1])))
def bell(t,c,w,skew=1.0):
    x=tt(N(t));return np.where(x<c,np.exp(-((x-c)/w)**2),np.exp(-((x-c)/(w*skew))**2))
def nb(t,lo,hi,tau,a=0.0,o=2):
    x=but(noise(t),lo,hi,o);x/=np.sqrt(np.mean(x**2))+1e-9;return 0.4*x*expd(t,tau,a)
def rn(t,f,q,tau,a=0.0):   # noise through one resonance
    x=svf(noise(t),f,q,'bp');x/=np.sqrt(np.mean(x**2))+1e-9;return 0.4*x*expd(t,tau,a)
def sweep(t,f0,f1,tf,tau,a=0.0005,ph=0.0):  # thump: sine falling f0->f1
    x=tt(N(t));f=f1+(f0-f1)*np.exp(-x/tf);return np.sin(ph+2*np.pi*np.cumsum(f)/SR)*expd(t,tau,a)
def put(dst,src,t=0.0,g=1.0):
    i=N(t);m=min(len(src),len(dst)-i)
    if m>0: dst[i:i+m]+=g*src[:m]
    return dst
def mix(t,*ls):
    y=z(t)
    for l in ls:
        if not isinstance(l,tuple): l=(l,)
        put(y,l[0],l[1] if len(l)>1 else 0,l[2] if len(l)>2 else 1)
    return y
def nrm(x,p=1.0): return x*(p/(np.max(np.abs(x))+1e-12))
def sat(x,d=2.0,bias=0.0): # normalised soft clip
    x=nrm(x);y=np.tanh(d*x+bias)-np.tanh(bias);return nrm(y)
def limit(x,db,look=0.0012,rel=0.03):
    x=nrm(x)*10**(db/20);w=N(look);e=maximum_filter1d(np.abs(x),2*w+1)
    e=np.maximum(e,1.0);a=np.exp(-1/(rel*SR))
    # release smoothing in log domain
    l=np.log(e);r=l.copy();d=1/(rel*SR)
    idx=np.arange(len(l));m=np.maximum.accumulate(l+idx*d);r=m-idx*d;r=np.maximum(r,l)
    r=uniform_filter1d(r,w);return np.clip(x*np.exp(-r),-1,1)
def fried(t0,b=1.4,t=None):
    t=t or t0*8;x=tt(N(t));return (1-x/t0)*np.exp(-b*x/t0)
def modal(y,t,f,tau,amp,bend=0.0,bendt=0.01,ph=None):
    f=np.ascontiguousarray(f,float);k=f<15500;f=f[k].copy();tau=arr(tau,len(k))[k].copy();amp=arr(amp,len(k))[k].copy()
    ph=np.zeros(len(f)) if ph is None else arr(ph,len(f))
    if len(f): C.modes(P(y),I(len(y)),I(N(t)),I(len(f)),P(f),P(tau),P(amp),P(ph),D(bend),D(bendt),D(SR))
    return y
def ring(t,f,tau,amp,**k):  # always closes to zero, so a short window never clicks
    y=modal(z(t),0,np.array(f,float),np.array(tau,float),np.array(amp,float),**k);m=len(y)//4;y[-m:]*=.5+.5*np.cos(np.pi*np.arange(m)/m);return y
def osc(f,t,kind='saw',ph=None,pw=0.5):
    n=N(t);y=np.zeros(n);C.osc(P(y),I(n),P(arr(f,n)),D(u(0,1) if ph is None else ph),D(pw),I(0 if kind=='saw' else 1),D(SR));return y
def ks(exc,f,fb,damp,t):
    x=z(t);put(x,exc);y=np.zeros(len(x));C.ks(P(x),P(y),I(len(x)),D(SR/f-damp/(1-damp)),D(fb),D(damp));return y
# ---- materials: return (f,tau,amp) mode sets
def mat(kind,s=1.0,m=None):
    r=G.r
    def mk(m,lo,hi,t0,fr,te,ae,tj=.35):
        f=np.exp(np.linspace(np.log(lo),np.log(hi),m)+r.normal(0,.5*np.log(hi/lo)/m,m))*s
        return f,t0*(f/fr)**te*np.exp(r.normal(0,tj,m)),np.abs(r.normal(.8,.45,m))*(f/fr)**ae
    if kind=='panel': return mk(m or 34,170,6500,.075,400,-.55,-.15)
    if kind=='tin': return mk(m or 22,520,8000,.07,1000,-.5,0)
    if kind=='hub': return mk(m or 16,640,8200,.26,1000,-.55,-.1,.2)
    if kind=='glass': return mk(m or 6,2300,11500,.045,3000,-.7,0)
    if kind=='pane': return mk(m or 20,700,10000,.03,2000,-.5,.1)
    if kind=='wood': return mk(m or 11,170,3000,.045,250,-.75,-.25)
    if kind=='plastic': return mk(m or 10,330,4200,.018,500,-.45,-.1)
    if kind=='brick': return mk(m or 12,480,7000,.0045,1000,-.4,-.05)
    if kind=='pole': return mk(m or 9,310,6500,.16,500,-.7,-.2,.2)
    if kind=='latch': return mk(m or 12,850,7500,.009,1500,-.5,0)
    if kind=='coin':
        f0=u(3600,5600)*s;q=np.array([1,1.004,1.53,2.08,2.09,2.74])
        return f0*q,np.array([.11,.1,.06,.06,.05,.03])*u(.7,1.2),np.array([.8,.7,.35,.5,.4,.3])*r.uniform(.6,1.2,6)
def hit(t,kind,s=1.0,m=None,hard=1.0,click=.3,ct=None):  # one struck object; ct = contact time (softer = longer)
    f,ta,a=mat(kind,s,m) if isinstance(kind,str) else kind
    if ct: a=a/(1+(f*ct*2)**2)
    y=ring(t,f,ta,a);y=nrm(y)
    if click: put(y,nrm(but(G.r.standard_normal(N(.004))*expd(.004,.0007),1500*hard,None)),0,click)
    return y
def scatter(t,times,amps,kinds,s=(.7,1.4),ct=(0,0),m=None):  # shower of little impacts
    y=z(t);sets=[]
    for tm,a in zip(times,amps):
        k=kinds[int(G.r.integers(len(kinds)))] ;f,ta,am=mat(k,u(*s),m)
        c=u(*ct)
        if c>0: am=am/(1+(f*c*2)**2)
        modal(y,max(0,tm),f,ta,am*a/ (np.sum(am)+1e-9)*2.2)
    return y
def poiss(n,t0,t1,p=1.0): return np.sort(t0+(t1-t0)*G.r.uniform(0,1,n)**p)
def bounce(t0,gap,r,n):
    o=[t0]
    for i in range(n): o.append(o[-1]+gap);gap*=r
    return np.array(o)
def room(x,rt=.2,pre=.004,lp=6000,mixg=.25,early=6,size=.02,hp=180,t=None):  # noise tail + a few early taps, darkening with time
    n=N(rt*1.4);e=G.r.standard_normal(n)
    a=svf(e,lp*np.exp(-tt(n)/(rt*.55))+500,.6,'lp')*np.exp(-6.9*tt(n)/rt);a=but(a,hp)
    ir=np.zeros(n+N(pre));ir[N(pre):]=a/np.sqrt(np.sum(a**2))*.8
    for i in range(early): ir[min(len(ir)-1,N(pre*.5+size*G.r.uniform(.1,1)))]+=G.r.choice([-1,1])*u(.12,.4)
    w=S.fftconvolve(x,ir);y=np.zeros(max(len(x),N(t) if t else 0) if t else len(w));put(y,x);w=but(w,hp,lp);put(y,w,0,mixg);return y
def taps(x,ls,t):  # discrete echoes (time,gain,lowpass) smeared by a short diffuser
    y=z(t);put(y,x)
    for tm,g,l in ls:
        d=G.r.standard_normal(N(.018))*expd(.018,.005);d/=np.sqrt(np.sum(d**2))
        put(y,but(S.fftconvolve(x,d),120,l),tm,g)
    return y
def cloth(t,c,w,lo=700,hi=5000,g=1.0,rough=60):
    x=but(noise(t),lo,hi);r=np.abs(but(noise(t),None,rough,1));r/=r.mean();return g*.4*x/x.std()*bell(t,c,w)*r**1.3
MAN={}
def fin(name,x,pk=-1.0,note='',dur=None,fade=.02,hp=45,loop=False,trim=True):
    x=np.asarray(x,float)
    if not loop:
        x=but(x,hp);
        if trim:
            i=np.argmax(np.abs(x)>np.max(np.abs(x))*.006);x=x[max(0,i-N(.0004)):]
        if dur: x=x[:N(dur)] if len(x)>N(dur) else x
        # drop inaudible tail
        e=maximum_filter1d(np.abs(x),N(.01));k=np.nonzero(e>np.max(e)*10**(-54/20))[0]
        x=x[:k[-1]+1].copy();f=min(N(fade),len(x)//2);x[-f:]*=.5+.5*np.cos(np.pi*np.arange(f)/f)
        k=N(.0003);x[:k]*=np.linspace(0,1,k)
        y=S.resample_poly(np.concatenate([x,np.zeros(96)]),1,3,window=('kaiser',7.0));y[-1]=0
        y-=0
    else: 
        m=len(x);y=S.resample_poly(np.tile(x,3),1,3,window=('kaiser',7.0));y=y[m//3:2*(m//3)];y=y-y.mean()
    y=nrm(y,10**(pk/20))
    if not os.path.isdir(OUT): os.makedirs(OUT)
    wavfile.write(os.path.join(OUT,name+'.wav'),32000,np.round(y*32767).astype(np.int16))
    MAN[name]=dict(name=name,group=name if name[:5]=='horn_' else name.rsplit('_',1)[0],file=name+'.wav',loop=bool(loop),peak_db=pk,note=note)
def save_manifest(order=None):
    p=os.path.join(OUT,'manifest.json');old={}
    if os.path.exists(p): old={e['name']:e for e in json.load(open(p))}
    old.update(MAN);l=[old[k] for k in sorted(old) if os.path.exists(os.path.join(OUT,k+'.wav'))]
    json.dump(l,open(p,'w'),indent=1)
def tilt(x,db,f=800):  # lift everything above f
    return x+(10**(db/20)-1)*but(x,f,None,1)

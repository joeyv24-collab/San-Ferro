"""Shared synth helpers. Everything for loops is done on a circle (FFT filters, wrapped events), so loops have no seam at all."""
import numpy as np, ctypes, os, json, wave
from scipy import signal
SR=32000
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.environ.get('CITY_OUT') or os.path.join(HERE,'..','out')
_c=ctypes.CDLL(os.path.join(HERE,'svf.so')); _d=np.ctypeslib.ndpointer(dtype=np.float64,flags='C')
_c.svf.argtypes=[_d,_d,ctypes.c_int,_d,_d,ctypes.c_int,ctypes.c_double]
pi=np.pi
def R(s): return np.random.default_rng(s)
def db(x): return 10**(x/20)
def N(sec): return int(round(sec*SR))
def T(n): return np.arange(n)/SR
def _arr(v,n): return np.ascontiguousarray(np.broadcast_to(np.asarray(v,float),(n,)),dtype=np.float64)
def svf(x,fc,q=1.0,mode='bp',circ=False):
    m={'lp':0,'bp':1,'hp':2}[mode]; n=len(x); fc=_arr(fc,n); q=_arr(q,n)
    if circ: x=np.tile(x,2); fc=np.tile(fc,2); q=np.tile(q,2)
    x=np.ascontiguousarray(x,dtype=np.float64); y=np.empty(len(x)); _c.svf(x,y,len(x),fc.copy(),q.copy(),m,SR)
    return y[n:] if circ else y
def but(x,kind,f,o=2,circ=False):
    s=signal.butter(o,f,{'lp':'low','hp':'high','bp':'band'}[kind],fs=SR,output='sos')
    return signal.sosfilt(s,np.tile(x,2))[len(x):] if circ else signal.sosfilt(s,x)
def lp(x,f,o=2,circ=False): return but(x,'lp',f,o,circ)
def hp(x,f,o=2,circ=False): return but(x,'hp',f,o,circ)
def bp(x,a,b,o=2,circ=False): return but(x,'bp',[a,b],o,circ)
# ---- circular noise
def band(lo,hi,o=2,tilt=0.0,peaks=()):
    """gain curve: butterworth skirts, tilt in dB/oct about 1k, peaks (f, width_oct, dB)"""
    def H(f):
        f=np.maximum(f,1.0); g=1/np.sqrt(1+(lo/f)**(2*o))/np.sqrt(1+(f/hi)**(2*o))*(f/1000)**(tilt/6.02)
        for fc,w,d in peaks: g=g*db(d*np.exp(-0.5*(np.log2(f/fc)/w)**2))
        return g
    return H
def cnoise(n,rng,H=None):
    X=rng.normal(size=n//2+1)+1j*rng.normal(size=n//2+1); X[0]=0
    if H is not None: X=X*H(np.fft.rfftfreq(n,1/SR))
    x=np.fft.irfft(X,n); return x/np.sqrt(np.mean(x**2))
def cfilt(x,H): return np.fft.irfft(np.fft.rfft(x)*H(np.fft.rfftfreq(len(x),1/SR)),len(x))
def rnd(n,rng,rate,lo=0.0,hi=1.0,floor=0.0):
    """smooth random periodic control signal, bandwidth ~rate Hz, scaled lo..hi"""
    k=max(1,int(round(rate*n/SR))); X=np.zeros(n//2+1,complex); a=np.arange(1,k+1)
    X[1:k+1]=(rng.normal(size=k)+1j*rng.normal(size=k))/np.sqrt(1+(a/k*1.5)**2)
    x=np.fft.irfft(X,n); x=(x-x.min())/(x.max()-x.min()); return lo+(hi-lo)*x
def cyc(f,n): return max(1,round(f*n/SR))*SR/n          # nearest frequency with whole cycles
def cphase(f,n=None):
    """phase from freq track, scaled so that it closes on whole cycles"""
    c=f.sum()/SR; f=f*(max(1,round(c))/c); return 2*pi*(np.cumsum(f)-f[0])/SR
def add(buf,ev,t,g=1.0,pan=None):
    n=buf.shape[-1]; i=int(round(t*SR))%n; L=len(ev)
    if L>n: ev=ev[:n]; L=n
    idx=(np.arange(L)+i)%n
    if buf.ndim==1: buf[idx]+=g*ev
    else:
        p=0.0 if pan is None else pan; a=(p+1)*pi/4
        buf[0,idx]+=g*np.cos(a)*1.414*ev; buf[1,idx]+=g*np.sin(a)*1.414*ev
def ir(rt,rng,lo=150,hi=4000,pre=0.0,damp=1.0,dens=None):
    n=N(rt*1.15); t=T(n); x=rng.normal(size=n)
    a=lp(x,hi*0.35,1)*1.6; b=x-a
    h=a*10**(-3*t/rt)+b*10**(-3*t/(rt*0.45))*damp
    h=bp(h,lo,hi,1); m=N(0.012); h[:m]*=np.linspace(0,1,m)**2
    h/=np.sqrt(np.sum(h**2)); return np.concatenate([np.zeros(N(pre)),h])
def cconv(x,h):
    n=len(x)
    if len(h)>n:
        k=int(np.ceil(len(h)/n)); h=np.pad(h,(0,k*n-len(h))).reshape(k,n).sum(0)
    return np.fft.irfft(np.fft.rfft(x)*np.fft.rfft(h,n),n)
def conv(x,h,n=None): y=signal.fftconvolve(x,h); return y if n is None else np.pad(y,(0,max(0,n-len(y))))[:n]
def sat(x,d=1.0,os=4,asym=0.0):
    """soft clip, 4x oversampled (circular resample, so loops stay loops)"""
    n=len(x); u=signal.resample(x,n*os); u=np.tanh(d*u+asym)-np.tanh(asym); return signal.resample(u,n)/np.tanh(max(d,1e-6))
def curve(pts,n,smooth=0.004):
    """breakpoints (t, v) seconds, smoothed"""
    t,v=zip(*pts); y=np.interp(T(n),t,v); m=max(1,N(smooth))
    if m>2:
        w=np.hanning(m+2)[1:-1]; y=np.convolve(np.pad(y,(m,m),mode='edge'),w/w.sum(),'same')[m:-m]
    return y
def decay(n,t60,att=0.0008):
    t=T(n); e=10**(-3*t/t60); m=max(1,N(att)); e[:m]*=0.5-0.5*np.cos(pi*np.arange(m)/m); return e
def modal(n,freqs,amps,t60,rng=None,att=0.0004):
    t=T(n); y=np.zeros(n)
    for i,(f,a,d) in enumerate(zip(freqs,amps,t60)):
        if f<SR*0.47: y+=a*np.sin(2*pi*f*t+(rng.uniform(0,6.28) if rng is not None else 0))*10**(-3*t/d)
    m=max(1,N(att)); y[:m]*=np.linspace(0,1,m); return y
def smooth_noise(n,rng,rate):
    x=lp(rng.normal(size=n+4000),rate,2)[4000:]; return x/(x.std()+1e-12)
def voice(f0,amp,forms,tilt=1.0,jit=0.01,jrate=60,breath=0.1,sub=0.0,growl=None,floor=0.02,seed=0,kmax=70,bhi=9000):
    """animal voice: additive harmonics shaped by (possibly moving) resonances, jitter, subharmonics, growl and breath"""
    n=len(f0); rng=R(seed); f=f0*(1+jit*smooth_noise(n,rng,jrate)); ph=2*pi*np.cumsum(f)/SR
    def E(fk):
        g=np.full(n,floor)
        for fc,bw,a in forms: g=g+a/(1+((fk-fc)/(bw/2))**2)
        return g
    y=np.zeros(n); K=min(kmax,int(14000/np.percentile(f,20)))
    ks=[(k,1.0) for k in range(1,K+1)]+([(k-0.5,sub) for k in range(1,min(K,30)+1)] if np.any(sub) else [])
    for k,g in ks:
        fk=k*f; m=np.clip((14500-fk)/1500,0,1)
        y+=g*k**(-tilt)*E(fk)*m*np.sin(k*ph+rng.uniform(-1.2,1.2))
    if breath:
        w=rng.normal(size=n); b=sum(a*svf(w,fc,np.asarray(fc)/bw) for fc,bw,a in forms); b=lp(b,bhi,2)
        y+=breath*b/(b.std()+1e-9)*(np.sqrt(np.mean((y*amp)**2))/np.sqrt(np.mean(amp**2)))
    if growl:
        r,d=growl; gp=2*pi*np.cumsum(r*(1+0.15*smooth_noise(n,rng,25)))/SR; y*=1-d*(0.5+0.5*np.sin(gp))
    return y*amp
# ---- measuring / saving
def kweight(f):
    z=np.exp(-2j*pi*f/48000)
    a=(1.53512485958697-2.69169618940638*z+1.19839281085285*z**2)/(1-1.69065929318241*z+0.73248077421585*z**2)
    b=(1-2*z+z**2)/(1-1.99004745483398*z+0.99007225036621*z**2); return np.abs(a*b)
def lufs(x):
    x=np.atleast_2d(x); n=x.shape[1]; X=np.fft.rfft(x)*kweight(np.fft.rfftfreq(n,1/SR)); y=np.fft.irfft(X,n)
    return -0.691+10*np.log10(np.sum(np.mean(y**2,axis=1))+1e-20)
REG=[]
def sound(kind,note='',names=None):
    def d(fn): REG.append((fn,kind,note,names)); return fn
    return d
def limit(x,ceil):
    """transparent-ish knee limiter by memoryless soft knee over 0.6*ceil"""
    k=0.6*ceil; a=np.abs(x); o=np.where(a>k,k+(ceil-k)*np.tanh((a-k)/(ceil-k)),a); return np.sign(x)*o
def write(name,x):
    x=np.atleast_2d(x); d=np.clip(np.round(x*32767),-32768,32767).astype('<i2')
    with wave.open(os.path.join(OUT,name+'.wav'),'wb') as w:
        w.setnchannels(x.shape[0]); w.setsampwidth(2); w.setframerate(SR); w.writeframes(d.T.tobytes())
def finish(name,x,kind,note):
    x=np.array(x,float)
    if kind in('bed','loop'):
        tgt=-23 if kind=='bed' else -20; x=x-x.mean(axis=-1,keepdims=True)
        for _ in range(4):
            x=limit(x*db(tgt-lufs(x)),db(-1.0))
        x-=x.mean(axis=-1,keepdims=True)
    else:
        x=hp(x,30,1); p=np.abs(x).max(); i=int(np.argmax(np.abs(x)>p*0.02)); i=max(0,i-16); x=x[i:].copy()
        x[:16]*=np.linspace(0,1,16); m=min(len(x)//4,N(0.12)) ; x[-m:]*=(0.5+0.5*np.cos(pi*np.arange(1,m+1)/m))
        x*=db(-3)/np.abs(x).max()
    write(name,x); x=np.atleast_2d(x)
    return dict(name=name,file=name+'.wav',loop=kind!='shot',peak_db=round(20*np.log10(np.abs(x).max()),1),lufs=round(lufs(x),1),
                sec=round(x.shape[1]/SR,3),channels=x.shape[0],note=note)
def run(only=None):
    p=os.path.join(OUT,'manifest.json'); man={m['name']:m for m in json.load(open(p))} if os.path.exists(p) else {}
    import time
    for fn,kind,note,names in REG:
        t0=time.time(); nm=fn.__name__
        if only and not any(o in nm for o in only): continue
        r=fn(); r=r if isinstance(r,list) else [r]
        for i,x in enumerate(r):
            name=nm if len(r)==1 else f'{nm}_{i+1}'
            nt=note[i] if isinstance(note,(list,tuple)) else note
            man[name]=finish(name,x,kind,nt)
        print(nm,round(time.time()-t0,1),'s',flush=True)
    json.dump(list(man.values()),open(p,'w'),indent=1)
    tot=sum(m['sec']*m['channels'] for m in man.values()); print('TOTAL mono seconds',round(tot,2),len(man),'files')
def st_loud(x,h=1600):
    x=np.atleast_2d(x); n=x.shape[1]; e=0
    for c in x: y=np.fft.irfft(np.fft.rfft(c)*kweight(np.fft.rfftfreq(n,1/SR)),n)**2; e=e+y[:n//h*h].reshape(-1,h).mean(1)
    return -0.691+10*np.log10(e+1e-20)
def mix(b,layer,level):
    """add a detail layer so that its loudest moments (97th pct of 50 ms) sit `level` dB from the bed's own loudness"""
    return b+layer*db(lufs(b)+level-np.percentile(st_loud(layer),97))
def lev(ev):
    """scale an event to unit perceived level (peak 25 ms K-weighted), so no single one jumps out of a loop"""
    e=st_loud(np.pad(ev,(0,1600)),800).max(); return ev*db(-e-12)

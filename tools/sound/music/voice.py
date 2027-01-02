"""Words for the radio. There's no recording of anybody: a pulse goes through five moving resonances, the way a throat does it, and the pitch is locked to the tune.
It sounds like a machine doing its best, so that's who the artists are. say() takes syllables with a place on the beat; the lines are all ours."""
from radio import *
import subprocess
_so='/tmp/sf_voice.so'; subprocess.check_call(['gcc','-O2','-shared','-fPIC','-o',_so,here+'/voice.c','-lm']); _v=C.CDLL(_so); _v.voice.argtypes=[fp,Lg,fp,Lg,Lg,D,D]; _v.voice.restype=None
# vowels: where the resonances sit, and where they're going
VOW={'IY':((300,2200,2950),(270,2300,3010)),'IH':((400,1880,2560),)*2,'EH':((560,1760,2500),)*2,'AE':((690,1660,2430),(650,1700,2430)),'AA':((730,1120,2500),)*2,'AO':((590,900,2500),)*2,'UH':((450,1080,2300),)*2,'UW':((330,1150,2250),(300,950,2250)),
 'AH':((640,1210,2500),)*2,'AX':((500,1450,2450),)*2,'ER':((480,1300,1660),(460,1320,1640)),'EY':((500,1850,2550),(330,2250,2850)),'AY':((740,1180,2500),(380,2080,2650)),'OY':((540,880,2450),(360,1950,2600)),'AW':((740,1300,2500),(420,900,2350)),'OW':((540,1000,2350),(380,820,2350)),
 'EA':((560,1800,2500),(520,1480,2450)),'OH':((590,920,2450),(450,820,2400))}
# the rest: resonances, voice, breath, hiss, nose, where the hiss sits, how wide, how much up top, how long
K={'W':((300,620,2200),.62,0,0,0,0,.055),'Y':((270,2250,3000),.62,0,0,0,0,.05),'R':((330,1080,1450),.62,0,0,0,0,.055),'L':((340,1080,2800),.60,0,0,0,0,.05),
 'M':((280,1050,2200),.55,0,0,1,0,.06),'N':((290,1600,2600),.55,0,0,1,0,.055),'NG':((290,2100,2800),.5,0,0,1,0,.07),
 'F':((340,1000,2100),0,.05,.20,0,(4200,3800,.5),.08),'V':((280,1050,2150),.42,0,.09,0,(4200,3800,.4),.05),'TH':((340,1350,2550),0,.05,.18,0,(5600,4200,.6),.075),'DH':((290,1350,2550),.45,0,.05,0,(5600,4200,.4),.04),
 'S':((330,1500,2600),0,0,.40,0,(6400,2200,1.),.09),'Z':((280,1500,2600),.32,0,.34,0,(6400,2200,.9),.07),'SH':((320,1850,2600),0,0,.50,0,(3100,1500,.5),.09),'ZH':((280,1850,2600),.32,0,.34,0,(3100,1500,.4),.07),'HH':(None,0,.75,.03,0,(2500,3000,.1),.055)}
STOP={'P':((350,850,2100),0,(1200,1600,.25),.35),'B':((280,850,2100),1,(1100,1500,.2),.22),'T':((350,1750,2650),0,(5200,2600,1.),.75),'D':((280,1750,2650),1,(4800,2600,.8),.40),'K':((320,1950,2450),0,(2300,1000,.25),.70),'G':((280,1950,2450),1,(2200,1000,.2),.40)}
VOICELESS=set('P T K F TH S SH HH CH'.split())
def _syl(p):
    """'S T AA P' -> onset, vowel, coda"""
    q=p.split(); i=[j for j,x in enumerate(q) if x in VOW][0]; return q[:i],q[i],q[i+1:]
def _expand(c): return {'CH':['T','SH'],'JH':['D','ZH']}.get(c,[c])
def say(syl,total,size=1.,breath=.0,oq=.62,tilt=5200,seed=1,glide=.03,vib=(0,0,.3),hopms=2):
    """syl: [(t, end, 'S T AA P', midi or [(frac,midi)..], loud)], times in seconds, t = when the vowel lands. size: >1 is a shorter throat"""
    hop=int(SR*hopms/1000); n=int(total*SR); nf=n//hop+3; A=np.zeros((nf,14),F4); A[:,4:9]=np.array([500,1500,2500,3400,4300])*size; A[:,9+1]=4000; A[:,11]=2000; A[:,13]=oq; ix=lambda t:int(np.clip(round(t*SR/hop),0,nf-1)); f0=np.full(nf,np.nan); seg=[]; syl=sorted(syl,key=lambda e:e[0])
    def fm(a,b,v0,v1=None): i,j=ix(a),max(ix(a)+1,ix(b)); k=np.linspace(0,1,j-i)[:,None]; A[i:j,4:7]=(np.array(v0)*(1-k)+np.array(v1 if v1 is not None else v0)*k)*size
    def put(a,b,c,x): A[ix(a):max(ix(a)+1,ix(b)),c]=x
    def cons(c,a,b,vow,loud,coda=False):
        if c in STOP:
            f,vd,(fc,fb,hf),am=STOP[c]; d=b-a; bl=min(.014 if vd else .018,d*.3); asp=0 if vd else min(.032 if not coda else .012,d*.35); fm(a,b,f); put(a,b,1,0); put(a,b-bl-asp,1,.16*loud if vd else 0); put(b-bl-asp,b-asp,3,am*loud*(.75 if coda else 1)); put(b-bl-asp,b,10,fc); put(b-bl-asp,b,11,fb); put(b-bl-asp,b,12,hf)
            if asp: put(b-asp,b,2,.55*loud); fm(b-asp,b,f,vow)
            if vd: put(b-bl,b,1,.35*loud)
            return
        f,av,ah,af,nz,hs,_=K[c]; fm(a,b,f if f else vow); put(a,b,1,av*loud); put(a,b,2,ah*loud); put(a,b,3,af*loud); put(a,b,9,nz)
        if hs: put(a,b,10,hs[0]); put(a,b,11,hs[1]); put(a,b,12,hs[2])
    dur=lambda c:{'P':.07,'B':.055,'T':.065,'D':.05,'K':.07,'G':.055}.get(c) or K[c][6]
    P_=[]
    for t,e,p,m,l in syl: o,v,c=_syl(p); o=[y for x in o for y in _expand(x)]; c=[y for x in c for y in _expand(x)]; P_.append([t,e,o,v,c,m,l])
    for i,(t,e,o,v,c,m,l) in enumerate(P_):
        lo=sum(dur(x) for x in o); prev=P_[i-1] if i else None; room=(t-prev[0]) if prev else t; k=min(1,max(.35,room*.45/lo)) if lo else 1; a=t-lo*k; 
        if prev and prev[1]>a: prev[1]=a
        P_[i].append(k)
    for t,e,o,v,c,m,l,k in P_:
        v0,v1=VOW[v]; a=t-sum(dur(x) for x in o)*k
        for x in o: d=dur(x)*k; cons(x,a,a+d,v0,l); a+=d
        lc=sum(dur(x) for x in c); kc=min(1,max(.3,(e-t)*.5/lc)) if lc else 1; ve=max(t+.03,e-lc*kc); q=t+(ve-t)*.35; fm(t,q,v0); fm(q,ve,v0,v1); put(t,ve,1,l); put(t,ve,2,breath*l); put(t,ve,3,0); put(t,ve,9,.35 if c and c[0] in('M','N','NG') else 0); put(t+(ve-t)*.0,t+(ve-t)*.6,9,0)
        a=ve
        for x in c: d=dur(x)*kc; cons(x,a,a+d,v1,l*.85,True); a+=d
        st=t-sum(dur(x) for x in o)*k; i0,i1=ix(st),ix(max(e,a))+1; pts=m if isinstance(m,(list,tuple)) else [(0,m)]; f0[i0:i1]=pts[0][1]
        for fr,mm in pts[1:]: f0[ix(t+(e-t)*fr):i1]=mm
        tt=(np.arange(i0,i1)*hop/SR-t); 
        if vib[1]: f0[i0:i1]+=np.where(tt>vib[2],np.minimum(1,(tt-vib[2])/.25),0)*vib[1]*np.sin(2*np.pi*vib[0]*tt)
    w=np.where(np.isnan(f0),0,np.arange(nf)); np.maximum.accumulate(w,out=w); f0=f0[w]; f0=np.where(np.isnan(f0),45,f0)
    g=lambda s:S.windows.gaussian(int(s*8)|1,s)/S.windows.gaussian(int(s*8)|1,s).sum(); con=lambda x,s:np.convolve(np.pad(x,(200,200),'edge'),g(s/hopms),'same')[200:-200]
    f0=con(f0,glide*1000/2.5); A[:,0]=440*2**((f0-69)/12)
    for j in(4,5,6): A[:,j]=con(A[:,j],11)
    for j in(1,9): A[:,j]=con(A[:,j],5)
    for j in(2,3): A[:,j]=con(A[:,j],2.2)
    x=np.zeros(n,F4); _v.voice(x,n,np.ascontiguousarray(A),nf,hop,seed,tilt); return x
# a little dictionary: what the songs say
LEX={}
def words(t):
    for l in t.strip().split('\n'):
        for e in l.split(';'):
            if '=' in e: a,b=e.split('='); LEX[a.strip()]=[s.strip() for s in b.split('.')]
def verse(g,text,at,root,bpb=4,loud=1.,gate=.92,tr=0):
    """'word@beat' picks a place; otherwise syllables follow each other a sixteenth (or the last given step) at a time. word:len sets the step, ^n / _n move the pitch, - is a rest. Bars are split by |"""
    out=[]; step=.25
    for b,bar in enumerate(text.strip().split('|')):
        p=0.; off=0
        for w in bar.split():
            m=re.fullmatch(r"([A-Za-z0-9'\-]+)(?:@([\d.]+))?(?::([\d.]+))?((?:[\^_]\d+)*)(!?)",w); assert m,w
            if m[2] is not None: p=float(m[2])
            if m[3]: step=float(m[3])
            for c in re.findall(r'[\^_]\d+',m[4]): off=int(c[1:])*(1 if c[0]=='^' else -1)
            if m[1]=='-': p+=step; continue
            if m[1].lower() not in LEX: raise KeyError('no such word yet: '+m[1])
            for i,s in enumerate(LEX[m[1].lower()]):
                t0=g.sec((at+b)*bpb+p); t1=g.sec((at+b)*bpb+p+step*gate); out.append((t0,t1,s,root+off+tr,loud*(1.12 if m[5] else 1))); p+=step
    return out
def track(g,name,ev,**k):   # onto a part of the song, both ears
    x=say(ev,g.N/SR,**k); p=g.part(name); p.b[:]=x[:g.N]; p.notes=[]; return p
def vocode(g,mod,car,bands=22,lo=110,hi=9000,att=.004,rel=.022,hiss=.35):
    """the voice shapes the chord: the machine with its feelings on"""
    e=np.geomspace(lo,hi,bands+1); out=np.zeros((2,g.N),F4); ca,cr=np.exp(-1/(att*SR)),np.exp(-1/(rel*SR)); M=F.rfft(mod); Cc=F.rfft(car,axis=-1); f=np.arange(g.N//2+1)*SR/g.N
    for a,b in zip(e,e[1:]):
        c=np.sqrt(a*b); H=np.exp(-.5*(np.log(np.maximum(f,1)/c)/(np.log(b/a)*.55))**2).astype(F4); m=np.abs(F.irfft(M*H,g.N)).astype(F4); m=np.maximum(0,F.irfft(F.rfft(m)*np.exp(-.5*(f/32.)**2),g.N)); out+=F.irfft(Cc*H,g.N,axis=-1).astype(F4)*m
    h=flt(mod,[('hp24',5200)]); out+=np.array([h,h])*hiss*np.abs(out).std()/(h.std()+1e-9); return out.astype(F4)

# the lock-picking bits: a pick gun's hammer, somebody going psst, somebody dozing off. usage: gen_extra.py outdir
import numpy as np, sys, json, wave
from scipy.signal import butter, sosfilt
SR=32000; r=np.random.default_rng(4)
def bp(x,lo,hi,o=2): return sosfilt(butter(o,[lo/(SR/2),hi/(SR/2)],'band',output='sos'),x)
def out(n,x,pk):
    x=x/np.abs(x).max()*pk; k=int(.01*SR); x[-k:]*=np.linspace(1,0,k); w=wave.open(f'{sys.argv[1]}/{n}.wav','wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); return dict(name=n,file=n+'.wav',loop=False)
def tap(x,at,fr,amp,dec,hiss):
    s=int(at*SR); t=np.arange(min(SR//5,len(x)-s))/SR; x[s:s+len(t)]+=amp*(np.sin(2*np.pi*fr*t)+.5*np.sin(2*np.pi*fr*2.71*t+.4)+.3*np.sin(2*np.pi*fr*4.2*t))*np.exp(-t/dec)+hiss*r.standard_normal(len(t))*np.exp(-t/.004)
t=np.arange(int(.24*SR))/SR; a=np.zeros_like(t); tap(a,0,880,.5,.014,.6); tap(a,.013,2850,.5,.022,.25)
for i in range(6): tap(a,.05+i*.022,3200+(i*577)%1500,.17,.014,.05)
b=np.zeros(int(.5*SR))
for k in range(2):
    s=int(k*.2*SR); q=np.arange(int(.2*SR))/SR; e=np.minimum(1,q/(.004 if k==0 else .02))*np.exp(-q/(.02 if k==0 else .09)); b[s:s+len(q)]+=bp(r.standard_normal(len(q)),2600,7600)*e
t=np.arange(int(.75*SR))/SR; c=bp(r.standard_normal(len(t)),480,1900)*np.sin(np.pi*np.minimum(1,t/.75))*(.6+.4*np.sin(2*np.pi*8*t))
json.dump([out('snap_1',a,.5),out('psst_1',b,.4),out('hush_1',c,.35)],open(sys.argv[1]+'/manifest.json','w'))

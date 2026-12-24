# reloading: the old magazine drops out, the new one slaps in, the slide comes back and goes home, one shell, the pump.
# adds to the extra folder's manifest. usage: gen_reload.py outdir
import numpy as np, sys, json, wave
from scipy.signal import butter, sosfilt
SR=32000; r=np.random.default_rng(11); O=sys.argv[1]
def bp(x,lo,hi,o=2): return sosfilt(butter(o,[lo/(SR/2),hi/(SR/2)],'band',output='sos'),x)
def buf(s): return np.zeros(int(s*SR))
def out(n,x,pk):
    x=x-x.mean(); x=x/np.abs(x).max()*pk; k=int(.012*SR); x[-k:]*=np.linspace(1,0,k); x[:16]*=np.linspace(0,1,16)
    w=wave.open(f'{O}/{n}.wav','wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); return n
def metal(x,at,fr,amp,dec,parts=((1,1),(2.76,.55),(5.4,.28),(8.9,.12))):   # a bar being hit: partials that don't line up
    s=int(at*SR); n=min(int(dec*9*SR),len(x)-s); t=np.arange(n)/SR
    for m,a in parts:
        if fr*m<14000: x[s:s+n]+=amp*a*np.sin(2*np.pi*fr*m*t+r.random()*6)*np.exp(-t/(dec/m**.5))
def knock(x,at,amp,lo,hi,dec):   # the dull part of it
    s=int(at*SR); n=min(int(dec*8*SR),len(x)-s); t=np.arange(n)/SR; x[s:s+n]+=amp*bp(r.standard_normal(n),lo,hi)*np.exp(-t/dec)
def slide(x,at,dur,amp,lo,hi,up):   # metal running along metal
    s=int(at*SR); n=int(dur*SR); t=np.arange(n)/n; g=np.sin(np.pi*t)**.6*(t if up else 1-t*.5); teeth=1+.5*np.sign(np.sin(2*np.pi*t*(14 if up else 11))); x[s:s+n]+=amp*bp(r.standard_normal(n),lo,hi)*g*teeth
E=[]
x=buf(.24); metal(x,0,2350,.35,.010); knock(x,0,.5,900,4200,.006); slide(x,.018,.075,.32,1500,6000,False); knock(x,.10,.16,260,900,.016); E.append(out('mag_out_1',x,.42))
x=buf(.26); slide(x,0,.045,.28,1300,5200,True); knock(x,.050,1.0,300,1900,.013); metal(x,.052,1480,.42,.016); metal(x,.064,3100,.22,.010); knock(x,.064,.35,2000,7000,.005); E.append(out('mag_in_1',x,.60))
x=buf(.34); slide(x,0,.070,.40,1700,7500,True); metal(x,.066,2050,.30,.011); knock(x,.066,.4,1200,5200,.006); slide(x,.105,.034,.36,2200,8500,True); knock(x,.139,1.0,500,3600,.010); metal(x,.139,1720,.50,.022); metal(x,.139,3920,.22,.013); E.append(out('rack_1',x,.58))
for k in (1,2):
    x=buf(.20); knock(x,0,.35,1600,5200,.004); slide(x,.008,.055,.26,900,3800,True); knock(x,.066,.9,260,1500,.012); metal(x,.068,1180*(1+.06*k),.30,.012); E.append(out(f'shell_in_{k}',x,.46))
x=buf(.44); knock(x,0,.4,300,1500,.008); slide(x,.004,.085,.55,800,5200,True); knock(x,.090,1.0,240,2100,.014); metal(x,.090,980,.42,.020); slide(x,.165,.070,.50,900,5800,True); knock(x,.236,1.0,260,2600,.016); metal(x,.236,1240,.55,.028); metal(x,.240,2900,.22,.016); E.append(out('pump_1',x,.72))
M=O+'/manifest.json'; m=[e for e in json.load(open(M)) if e['file'][:-4] not in E]; json.dump(m+[dict(name=n,file=n+'.wav',loop=False) for n in E],open(M,'w')); print(E)

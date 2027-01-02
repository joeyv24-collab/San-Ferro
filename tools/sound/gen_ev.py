# electric motors: a whine tied to how fast it's turning, a bit of fan, and next to nothing when you've stopped. Same loops as gen_engine.py
# (twenty turns of the engine in each, so the game runs them off one crank angle). usage: gen_ev.py outdir
import numpy as np, sys, json, wave
from gen_engine import SR, CYC, bp, lp, hp
RPM=[900,2400,4600,7400,10500]; LOUD=[(.016,.014),(.045,.028),(.068,.044),(.082,.056),(.092,.064)]
def motor(rpm,load,i,seed):
    r=np.random.default_rng(seed); n=int(round(CYC*120/rpm*SR)); t=np.arange(n)/n; y=np.zeros(n); rev=CYC*2; hz=rpm/60
    wob=.5*np.sin(2*np.pi*3*t)+.3*np.sin(2*np.pi*7*t+1)   # nothing's ever quite round
    for order,g,roll in ((6,.50,0),(9,1.0,0),(9.05,.55,0),(18,.50,0),(27,.22,0),(36.1,.16,0),(48,.10,0)):
        f=order*hz
        if f>9000: continue
        k=int(round(order*rev)); y+=g*(1 if load else .62)*np.sin(2*np.pi*k*t+wob*(order/9)+order)*(1/(1+(f/3800)**2))
    nz=r.standard_normal(n); y+=.42*bp(nz,260,1500,n)*(1.3 if load else 1)+.20*bp(nz,1800,5200,n)*(i/4)
    y=hp(y,140,n); y=lp(y,5200,n); y/=np.sqrt(np.mean(y**2)); return y*LOUD[i][0 if load else 1]
if __name__=='__main__':
    out=sys.argv[1]; man=[]
    for i,rpm in enumerate(RPM):
        for load in (1,0):
            y=motor(rpm,load,i,91+i*2+load); f=f'eng_ev_{i}{"on" if load else "off"}.wav'
            w=wave.open(f'{out}/{f}','wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(y,-1,1)*32767).astype('<i2').tobytes()); w.close(); man.append(dict(name=f[:-4],file=f,loop=True,peak=float(np.abs(y).max()))); print(f,len(y),'peak %.2f'%man[-1]['peak'],'seam %.4f'%abs(y[0]-y[-1]))
    json.dump(man,open(out+'/manifest.json','w'),indent=0)

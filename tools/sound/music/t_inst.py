import time; from radio import *
g=Song('test',120,8,'C'); 
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
for nm in list(P)+list(FM)+list(KP):
    p=g.part(nm); t=time.time(); m=40 if 'bass' in nm or nm in('rubber','acid','finger') else 64
    p.play([[0,2,m,.8],[2,.25,m,.8],[2.5,.25,m,.8],[3,2,m+7,.5],[8,4,m,.8]],nm,hum=0,velh=0)
    x=p.b[0]; seg=x[int(.2*SR):int(.9*SR)]; X=np.abs(F.rfft(seg*np.hanning(len(seg)),1<<18)); f=np.arange(len(X))*SR/(1<<18); lo=hz(m)
    band=(f>lo*.9)&(f<lo*1.1); c=(f*X**2).sum()/(X**2).sum(); pk=f[band][X[band].argmax()]
    print(f'{nm:10s} {time.time()-t:.2f}s peak {np.abs(p.b).max():.3f} lufs {lufs(p.b):.1f} centroid {c:.0f} cents {1200*np.log2(pk/lo):+.1f} nan {np.isnan(x).any()} hi>250Hz {10*np.log10((X[f>250]**2).sum()/(X**2).sum()):.1f}dB')

from radio import *
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
L=['kick','snare','rim','clap','snap','hat','ohat','ride','crash','bellride','tom','conga','bongo','guiro','cowbell','shaker','tamb','timbale','clave','whistle','sub808']
fig,ax=plt.subplots(3,7,figsize=(21,9))
for a,k in zip(ax.flat,L):
    x=ker(k,1); f,t,Z=S.spectrogram(np.pad(x,(200,2000)),SR,nperseg=512,noverlap=448,nfft=2048); Z=10*np.log10(Z+1e-12); a.pcolormesh(t*1000,f,Z,vmin=Z.max()-70,vmax=Z.max(),shading='auto'); a.set_ylim(60,16000); a.set_yscale('log'); a.set_title(f'{k} {len(x)/SR*1000:.0f}ms rms{20*np.log10(x.std()):.0f}')
plt.tight_layout(); plt.savefig('../work/drums.png',dpi=60)

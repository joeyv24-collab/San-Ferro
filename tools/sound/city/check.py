import sys,json; from lib import *
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
def rd(p):
    w=wave.open(p); x=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,w.getnchannels()).T/32768; return x
def bands(x):
    X=np.abs(np.fft.rfft(x))**2; f=np.fft.rfftfreq(len(x),1/SR); e=[X[(f>=a)&(f<b)].sum() for a,b in((0,150),(150,300),(300,800),(800,2000),(2000,4500),(4500,16000))]; return 10*np.log10(np.array(e)/sum(e)+1e-9)
def main(names,png):
    man={m['name']:m for m in json.load(open(OUT+'/manifest.json'))}; sel=[k for k in man if any(k.startswith(q) for q in names)] if names else list(man)
    print(f"{'name':17s} sec  ch  LUFS peak crest dc     |<150 <300 <800  <2k <4.5k  >4.5k| seam  spread prom")
    for k in sel:
        x=rd(f'{OUT}/{k}.wav'); m=x.mean(0); n=len(m); pk=np.abs(x).max(); rms=np.sqrt(np.mean(x**2)); b=bands(m)
        X=np.fft.rfft(m)*kweight(np.fft.rfftfreq(n,1/SR)); y=np.fft.irfft(X,n)**2; h=1600; e=10*np.log10(y[:n//h*h].reshape(-1,h).mean(1)+1e-9)
        if man[k]['loop']:                      # seam: jump and 2nd difference at the join against the file's own 99.9 percentile
            z=np.concatenate([x[:,-200:],x[:,:200]],1); d2=np.abs(np.diff(z,2,axis=1))[:,195:203].max(); ref=np.percentile(np.abs(np.diff(x,2,axis=1)),99.9); sm=f'{d2/ref:4.2f}'
        else: sm=f'{np.argmax(np.abs(m)>pk*.02)/32:3.1f}ms/{abs(m[-1]):.0e}'
        print(f"{k:17s}{n/SR:5.2f} {x.shape[0]} {lufs(x):6.1f} {20*np.log10(pk):5.1f} {20*np.log10(pk/rms):5.1f} {m.mean():+.4f} |"+' '.join(f'{v:5.0f}' for v in b)+f"| {sm}  {np.percentile(e,95)-np.percentile(e,5):4.1f} {e.max()-np.median(e):4.1f}")
    if png:
        c=3; rr=int(np.ceil(len(sel)/c)); fig,ax=plt.subplots(rr,c,figsize=(20,3.6*rr),squeeze=False)
        for a in ax.flat[len(sel):]: a.axis('off')
        for a,k in zip(ax.flat,sel):
            x=rd(f'{OUT}/{k}.wav').mean(0); x=np.tile(x,2) if man[k]['loop'] else x; nf=1024 if len(x)>SR else 512
            f,t,S=signal.spectrogram(np.pad(x,(200,200)),SR,nperseg=nf,noverlap=nf-max(64,len(x)//900)if len(x)//900<nf else 0,nfft=2048); D=10*np.log10(S+1e-14); a.pcolormesh(t,f,D,vmin=D.max()-65,vmax=D.max(),cmap='magma',shading='nearest'); a.set_yscale('log'); a.set_ylim(60,16000); a.set_title(k,fontsize=11)
        plt.tight_layout(); plt.savefig('../png/'+png,dpi=62)
if __name__=='__main__':
    a=sys.argv[1:]; main(a[1:],a[0] if a else None)

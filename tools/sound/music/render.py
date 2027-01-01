import sys,time,pickle,json; from radio import *
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
ALL={}
for m in('st01','st23','st45','st6'):
    try: mod=__import__(m)
    except ModuleNotFoundError as e:
        if e.name==m: continue
        raise
    ALL.update({k:v for k,v in vars(mod).items() if callable(v) and getattr(v,'__module__','')==m and v.__code__.co_argcount==0 and not k.startswith('_')})
MAJ=[0,2,4,5,7,9,11]; 
def keyset(k):
    r,q=k.split(); r=(PC[r[0]]+r.count('#')-r[1:].count('b'))%12; return {(r+i)%12 for i in({'major':MAJ,'minor':[0,2,3,5,7,8,10,11],'dorian':[0,2,3,5,7,9,10],'mixolydian':[0,2,4,5,7,9,10]}[q])}
def band(x,a,b):
    X=np.abs(F.rfft(x.mean(0) if x.ndim>1 else x))**2; f=np.arange(len(X))*SR/((len(X)-1)*2); return 10*np.log10(X[(f>=a)&(f<b)].sum()/X.sum()+1e-12)
def report(g,name):
    print(f'\n== {name}: {g.title} {g.bpm:.2f}bpm {g.key} {g.N/SR:.1f}s  LUFS {g.lufs:.2f} peak {20*np.log10(np.abs(g.final).max()):.2f} dBFS  limiter max {g.gr:.1f} dB crest {20*np.log10(np.abs(g.final).max()/g.final.std()):.1f}')
    x=g.final; m=x.mean(0); print('  bands dB 0-60 -120 -250 -500 -1k -2k -4k -8k -16k:',' '.join(f'{10*np.log10(v+1e-12):.0f}' for v in bands(m)))
    mono=lufs(up(np.array([m,m]))); print(f'  mono loss {mono-g.lufs:+.1f} LU  corr {np.corrcoef(x)[0,1]:.2f}  DC {x.mean():.1e}  seam step {np.abs(x[:,0]-x[:,-1]).max():.3f} vs p99.9 step {np.percentile(np.abs(np.diff(x)),99.9):.3f}')
    ks=keyset(g.key); out=[]
    for n,(b,notes,lu,ton) in g.parts.items():
        if ton: out+= [(n,round(t/g.bpb,2),m) for t,d,m,v in notes if m%12 not in ks]
    c={}
    for n,t,m in out: c.setdefault((n,['C','Db','D','Eb','E','F','F#','G','Ab','A','Bb','B'][m%12]),[]).append(int(t))
    print('  out of key:',{k:sorted(set(v)) for k,v in c.items()})
    # register clashes between different parts: overlapping notes 1 semitone apart, or a lead sat inside a sustained chord part
    P_=[(n,t,t+d*.9,m) for n,(b,notes,lu,ton) in g.parts.items() if ton for t,d,m,v in notes if d>=.4]; P_.sort(key=lambda z:z[1]); cl={}
    for i,a in enumerate(P_):
        for b in P_[i+1:]:
            if b[1]>=a[2]-.2: break
            if a[0]!=b[0] and abs(a[3]-b[3])==1: cl.setdefault(tuple(sorted((a[0],b[0]))),[]).append((int(a[1]//g.bpb)))
    print('  semitone rubs (bars):',{k:sorted(set(v)) for k,v in cl.items()})
    tot=g.mix; hp=[('hp24',250)]
    for n,(b,notes,lu,ton) in g.parts.items():
        if b is None: continue
        if n=='bass': 
            y=flt(b,hp); mix=flt(tot,hp); print(f'  bass above 250 Hz: {lufs(y):.1f} LUFS vs whole mix above 250: {lufs(mix):.1f} ->{lufs(y)-lufs(mix):+.1f}; pre-master mix {lufs(tot):.1f}')
    for n,(b,notes,lu,ton) in g.parts.items():
        if b is not None and ton: pass
    acc=flt(tot,[('hp24',500),('lp24',4000)])
    for n in('lead','hook','bell','strings','accordion','whist','guitar','organ'):
        if n in g.parts and g.parts[n][0] is not None and g.parts[n][3]:
            y=flt(g.parts[n][0],[('hp24',500),('lp24',4000)]); a,b=momentary(y),momentary(acc-y); on=a>a.max()-10; print(f'  {n} over the rest 500-4k while playing: {np.median(a[on]-b[on]):+.1f} dB',end=';')
    print(); print('  parts:',' '.join(f"{n}:{lufs(b):.1f}/{band(b,250,500):.0f}/{band(b,500,2000):.0f}/{band(b,2000,8000):.0f}" for n,(b,_,lu,_2) in g.parts.items() if b is not None))
def up(z): n=z.shape[-1]; return (F.irfft(np.pad(F.rfft(z,axis=-1),((0,0),(0,n//2))),n*2,axis=-1)*2).astype(F4)
def bands(m):
    X=np.abs(F.rfft(m))**2; f=np.arange(len(X))*32000/len(m); e=[20,60,120,250,500,1000,2000,4000,8000,16000]; return [X[(f>=a)&(f<b)].sum()/X.sum() for a,b in zip(e,e[1:])]
def picture(g,name):
    x=g.final; sr=32000; T_=x.shape[1]/sr; bar=T_/g.bars; fig,ax=plt.subplots(4,1,figsize=(17,12),gridspec_kw=dict(height_ratios=[3,2,1.3,1.5]))
    f,t,Z=S.spectrogram(x.mean(0),sr,nperseg=2048,noverlap=1024); Z=10*np.log10(Z+1e-13); ax[0].pcolormesh(t,f[1:],Z[1:],vmin=Z.max()-80,vmax=Z.max()-5,shading='auto',cmap='magma'); ax[0].set_yscale('log'); ax[0].set_ylim(40,16000)
    names=[n for n in g.parts if g.parts[n][0] is not None and n[0]!='~']; H=np.array([momentary(g.parts[n][0]) for n in names]); ax[1].imshow(H,aspect='auto',extent=[0,T_,len(names),0],vmin=-45,vmax=-15,cmap='viridis'); ax[1].set_yticks(np.arange(len(names))+.5,names)
    ax[2].plot(np.arange(H.shape[1])*.1,momentary(up(x))[:H.shape[1]],lw=1); ax[2].set_ylim(-34,-8); ax[2].grid(alpha=.4); ax[2].set_xlim(0,T_)
    cm=plt.get_cmap('tab10')
    for i,n in enumerate([n for n in names if g.parts[n][3]]):
        for t0,d,m,v in g.parts[n][1]: ax[3].plot([t0*60/g.bpm,(t0+d*.9)*60/g.bpm],[m,m],color=cm(i%10),lw=1.6,alpha=.8)
        ax[3].plot([],[],color=cm(i%10),label=n)
    ax[3].legend(ncol=1,fontsize=7,loc='upper right'); ax[3].set_xlim(0,T_)
    for a in ax:
        for b,s in g.sections: a.axvline(b*bar,color='c',lw=.8)
    ax[0].set_title(name+' '+g.title+'  '+' | '.join(f'{b}:{s}' for b,s in g.sections)); plt.tight_layout(); plt.savefig(f'../work/{name}.png',dpi=62); plt.close()
if __name__=='__main__':
    for n in (sys.argv[1:] or ALL):
        t=time.time()
        try: g=ALL[n]()
        except Exception: import traceback; print(n); traceback.print_exc(limit=-2,file=sys.stdout); continue
        g.write(f'../work/{n}.wav'); report(g,n); picture(g,n); print(f'  [{time.time()-t:.0f}s]',flush=True)

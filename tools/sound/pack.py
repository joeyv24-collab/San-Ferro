# packs the finished WAVs into what the game loads: assets/snd.bin (effects, loops, engines) and assets/radio.bin (the stations, streamed off disk)
# usage: pack.py <folder with sfx/ city/ engine/ extra/ music/, each with out/manifest.json> <assets folder>
import sys,json,wave,struct,ctypes,os,subprocess,numpy as np
from scipy.signal import resample_poly
src,dst=sys.argv[1:3]; here=os.path.dirname(os.path.abspath(__file__)); so='/tmp/sf_adpcm.so'
subprocess.check_call(['gcc','-O2','-shared','-fPIC','-o',so,here+'/adpcm.c']); C=ctypes.CDLL(so)
def enc(x,pred=0,idx=0):
    x=np.ascontiguousarray(x,dtype='<i2'); out=(ctypes.c_uint8*((len(x)+1)//2))(); p,i=ctypes.c_int(pred),ctypes.c_int(idx); C.enc(x.ctypes.data_as(ctypes.POINTER(ctypes.c_int16)),len(x),out,ctypes.byref(p),ctypes.byref(i)); return bytes(out),p.value,i.value
def rd(f):
    w=wave.open(f); assert w.getframerate()==32000 and w.getsampwidth()==2,f; return np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,w.getnchannels())
def narrow(x):   # nothing up there? half the rate will do
    X=np.abs(np.fft.rfft(x.astype(float).mean(1)))**2; f=np.fft.rfftfreq(len(x),1/32000); return X[f>7000].sum()/(X.sum()+1e-9)<2e-5
ents=[]; data=b''; stat={}
for part in ('sfx','city','engine','extra'):
    m=f'{src}/{part}/out/manifest.json'
    if not os.path.exists(m): print('missing',part); continue
    for e in json.load(open(m)):
        x=rd(f'{src}/{part}/out/{e["file"]}'); rate=32000; loop=bool(e.get('loop')); name=e['file'].rsplit('/',1)[-1][:-4]; assert len(name)<24,name
        if x.shape[1]==2 and not loop: x=x.mean(1,keepdims=True).astype('<i2')
        if part!='engine' and narrow(x) and len(x)>4000:
            if loop: n=len(x)&~1; y=resample_poly(np.concatenate([x[:n]]*3).astype(float),1,2,axis=0)[n//2:n]
            else: y=resample_poly(x.astype(float),1,2,axis=0)
            x=np.clip(np.round(y),-32768,32767).astype('<i2'); rate=16000
        fmt=1 if loop and part!='engine' else 0; b=b''; st=[]
        for c in range(x.shape[1]):
            ch=x[:,c]
            if fmt: ch=ch[:len(ch)&~1]; _,p,i=enc(ch); q,_,_=enc(ch,p,i); b+=q; st+=[p,i]   # second time round, so the loop starts in the state it ends in
            else: b+=ch.tobytes()
        while len(st)<4: st.append(0)
        data+=b'\0'*(-len(data)%4); ents.append((name,len(data),len(x)&~1 if fmt else len(x),rate,fmt,x.shape[1],loop,st)); data+=b; stat[part]=stat.get(part,0)+len(b)
hd=struct.pack('<4sI',b'SFS1',len(ents)); base=len(hd)+len(ents)*52
for n,o,l,r,f,c,lp,st in ents: hd+=struct.pack('<24sIII4BhhhhI',n.encode(),base+o,l,r,f,c,lp,0,*st,0)
open(dst+'/snd.bin','wb').write(hd+data); print('snd.bin',len(hd+data),'sounds',len(ents),stat)
m=f'{src}/music/out/manifest.json'
if os.path.exists(m):
    T=sorted(json.load(open(m)),key=lambda t:(t['station'],t['file'])); ads=json.load(open(f'{src}/music/out/adverts.json')); BL=1024; blob=b''; rows=[]
    for t in T:
        x=rd(f'{src}/music/out/{t["file"]}'); n=(len(x)+BL-1)//BL; last=len(x)-(n-1)*BL; x=np.concatenate([x,np.zeros((n*BL-len(x),2),'<i2')]); start=len(blob); s=[(0,0),(0,0)]; out=[]
        for k in range(n):
            for c in (0,1): q,p,i=enc(x[k*BL:(k+1)*BL,c],*s[c]); out.append(struct.pack('<hBB',s[c][0],s[c][1],0)+q); s[c]=(p,i)
        blob+=b''.join(out); rows.append((t['station'],start,n,last,t['title'],t['artist']))
    ns=max(t['station'] for t in T)+1; h=struct.pack('<4sIII',b'SFR1',ns,len(rows),BL); base=len(h)+ns*(24+48+3*64)+len(rows)*(16+32+32)
    for s in range(ns):
        q=[t for t in T if t['station']==s][0]; h+=struct.pack('<24s48s64s64s64s',q['station_name'].encode(),q['tagline'].encode(),*[a.encode() for a in ads[s][:3]])
    for s,o,n,la,ti,ar in rows: h+=struct.pack('<IIII32s32s',s,base+o,n,la,ti.encode(),ar.encode())
    open(dst+'/radio.bin','wb').write(h+blob); print('radio.bin',len(h+blob),'tracks',len(rows))

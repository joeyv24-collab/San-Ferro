# adds the third tune and the bit between tunes to every station in assets/radio.bin, without touching what's in there already
# with --stations: puts the stations in radio_stations.py on the end of the dial instead
# usage: addradio.py <folder with the rendered WAVs> <assets folder>   (render.py waltz truck ... and idents.py write them)
import sys,struct,ctypes,os,subprocess,wave,numpy as np
src,dst=sys.argv[1:3]; here=os.path.dirname(os.path.abspath(__file__)); so='/tmp/sf_adpcm.so'; subprocess.check_call(['gcc','-O2','-shared','-fPIC','-o',so,here+'/adpcm.c']); C=ctypes.CDLL(so); BL=1024
NEW=[('waltz','FOGHORN IN MY KITCHEN','THE DAMP COUPLE'),('truck','PARKED ON YOUR FOOT','BIG TOW'),('dungeon','SAFE WORD IS TUESDAY','THE OTHER DUNGEON'),('doug','HEAVY SECURITY DEPOSIT','DOUG AND THE EYEBROWS'),('sisters','CRUISE ME, FIX MY FENDER','THE SCRAPING SISTERS'),('nowitness','HIT AND FUN','DJ NO WITNESSES')]
def enc(x,pred,idx):
    x=np.ascontiguousarray(x,dtype='<i2'); out=(ctypes.c_uint8*((len(x)+1)//2))(); p,i=ctypes.c_int(pred),ctypes.c_int(idx); C.enc(x.ctypes.data_as(ctypes.POINTER(ctypes.c_int16)),len(x),out,ctypes.byref(p),ctypes.byref(i)); return bytes(out),p.value,i.value
def rd(f): w=wave.open(f); assert w.getframerate()==32000 and w.getnchannels()==2,f; return np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2)
def pack(x):
    n=(len(x)+BL-1)//BL; last=len(x)-(n-1)*BL; x=np.concatenate([x,np.zeros((n*BL-len(x),2),'<i2')]); s=[(0,0),(0,0)]; out=[]
    for k in range(n):
        for c in (0,1): q,p,i=enc(x[k*BL:(k+1)*BL,c],*s[c]); out.append(struct.pack('<hBB',s[c][0],s[c][1],0)+q); s[c]=(p,i)
    return b''.join(out),n,last
d=open(dst+'/radio.bin','rb').read(); _,ns,nt,_=struct.unpack('<4s3I',d[:16]); st=d[16:16+ns*264]; o=16+ns*264; T=[]
for i in range(nt):
    s,off,n,la=struct.unpack('<4I',d[o:o+16]); ti,ar=d[o+16:o+48],d[o+48:o+80]; o+=80
    if ti.strip(b'\0') and ti.split(b'\0')[0].decode() not in [t for _,t,_ in NEW]: T.append((s,d[off:off+n*2*(4+BL//2)],n,la,ti,ar))
rows=[]; blob=b''; pad=lambda t:t.encode().ljust(32,b'\0')
if '--stations' in sys.argv:   # two whole new ones on the end, with everything that was there left exactly as it was
    from radio_stations import STATIONS
    old=d[16+ns*264+nt*80:]; base0=16+ns*264+nt*80; R=[]; o=16+ns*264
    for i in range(nt): s_,off,n,la=struct.unpack('<4I',d[o:o+16]); R.append((s_,off-base0,n,la,d[o+16:o+48],d[o+48:o+80])); o+=80
    have=[st[i*264:i*264+24].split(b'\0')[0].decode() for i in range(ns)]; blob=old; z=lambda t,n: t.encode().ljust(n,b'\0')
    for name,tag,ads,tunes,ident in STATIONS:
        if name in have: sys.exit(name+' is on the dial already')
        for t,n_ in [(name,18),(tag,44)]+[(a,60) for a in ads]+[(t[1],26) for t in tunes]+[(t[2],24) for t in tunes]: assert len(t)<=n_ and t==t.upper() and t.isascii(),t
        s_=len(st)//264; st+=z(name,24)+z(tag,48)+b''.join(z(a,64) for a in ads); x=rd(f'{src}/{ident}.wav'); a=np.abs(x.astype(int)).max(1); e=min(len(x),np.nonzero(a>120)[0][-1]+6400); x=x[:e].astype(float); x[-3200:]*=np.linspace(1,0,3200)[:,None]; ib,inn,il=pack(np.round(x).astype('<i2')); at=len(blob); blob+=ib
        for f,ti,ar in tunes: b,n,la=pack(rd(f'{src}/{f}.wav')); R.append((s_,len(blob),n,la,pad(ti),pad(ar))); blob+=b; R.append((s_,at,inn,il,pad(''),pad(''))); print(name,ti,f'{n*BL/32000:.1f}s')
    ns=len(st)//264; base=16+ns*264+len(R)*80; h=struct.pack('<4s3I',b'SFR1',ns,len(R),BL)+st+b''.join(struct.pack('<4I',s_,base+o,n,la)+ti+ar for s_,o,n,la,ti,ar in R); open(dst+'/radio.bin','wb').write(h+blob); print('radio.bin',ns,'stations',len(R),'rows',len(h+blob)); sys.exit()
for s in range(ns):
    f,ti,ar=NEW[s]; assert len(ti)<=26 and len(ar)<=24; b,n,la=pack(rd(f'{src}/{f}.wav')); tunes=[t[1:] for t in T if t[0]==s]+[(b,n,la,pad(ti),pad(ar))]
    x=rd(f'{src}/ident{s}.wav'); a=np.abs(x.astype(int)).max(1); e=min(len(x),np.nonzero(a>120)[0][-1]+6400); x=x[:e].astype(float); x[-3200:]*=np.linspace(1,0,3200)[:,None]; ib,inn,il=pack(np.round(x).astype('<i2')); at=len(blob); blob+=ib
    for b,n,la,ti,ar in tunes: rows.append((s,len(blob),n,la,ti,ar)); blob+=b; rows.append((s,at,inn,il,pad(''),pad('')))   # the same few seconds after each of them: a tune with no name
    print(s,[r[4].split(b'\0')[0].decode() or f'({r[2]*BL/32000:.1f}s)' for r in rows if r[0]==s])
base=16+ns*264+len(rows)*80; h=struct.pack('<4s3I',b'SFR1',ns,len(rows),BL)+st+b''.join(struct.pack('<4I',s,base+o,n,la)+ti+ar for s,o,n,la,ti,ar in rows); open(dst+'/radio.bin','wb').write(h+blob); print('radio.bin',len(h+blob))

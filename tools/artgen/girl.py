import numpy as np, ctypes, struct, subprocess, os
from PIL import Image
L=ctypes.CDLL('/tmp/pix/ras.so'); A='/tmp/pix/assets/'; NAMES=['neato','nyx','nexa']
def mdl(who):
    d=open(A+NAMES[who]+'.mdl','rb').read(); p=4; T=[]
    n,=struct.unpack_from('<I',d,p); p+=4
    for _ in range(n):
        w,h=struct.unpack_from('<HH',d,p); p+=4; T.append(np.frombuffer(d,np.uint8,w*h*4,p).reshape(h,w,4).copy()); p+=w*h*4
    p=d.rfind(b'FACE'); F=[]
    p+=4; nf,=struct.unpack_from('<I',d,p); p+=4
    for _ in range(nf):
        s,r,rest,k=struct.unpack_from('<iiii',d,p); p+=16; C=[]
        for _ in range(k): w,h=struct.unpack_from('<HH',d,p); p+=4; C.append(np.frombuffer(d,np.uint8,w*h*4,p).reshape(h,w,4).copy()); p+=w*h*4
        F.append((s,r,rest,C))
    return T,F
MD=[mdl(i) for i in range(3)]
def dump(jobs):   # (who, clip, t)
    os.makedirs('/tmp/pix/dump',exist_ok=True); todo=[j for j in jobs if not os.path.exists(path(*j))]
    if not todo: return
    s=''.join(f'{3+i} pixdump {w} {c},{t}\n' for i,(w,c,t) in enumerate(todo))+f'{5+len(todo)} quit\n'
    open('/tmp/pix/d.txt','w').write(s); subprocess.run('cd /tmp/pix; SF_SCRIPT=d.txt timeout 100 xvfb-run -a -s "-screen 0 960x544x24" ./san-ferro-desktop >d.log 2>&1',shell=True)
def path(w,c,t): return f'/tmp/pix/dump/{w}_{c}_{t}.bin'
def load(w,c,t):
    dump([(w,c,t)]); d=open(path(w,c,t),'rb').read(); p=4; ns,=struct.unpack_from('<i',d,0); S=[]
    for _ in range(ns):
        tx,n=struct.unpack_from('<ii',d,p); p+=8; S.append((tx,n,np.frombuffer(d,np.float32,n*2,p).reshape(n,2))); p+=n*8
    n,=struct.unpack_from('<i',d,p); p+=4; V=np.frombuffer(d,np.float32,n*3,p).reshape(n,3)
    for _ in range(4): V=level(w,S,V)
    return S,V
def level(w,S,V):
    """Her head leans to one side in most poses. A drawing wants both eyes on one line: turn the head back upright about the neck."""
    if w!=0: return V
    s=[q[0] for q in MD[w][1] if q[1]==0][0]; o=sum(n for _,n,_ in S[:s]); e=V[o:o+S[s][1]]; m=e[:,0].mean(); e=e.copy(); a,b=e[e[:,0]>m].mean(0),e[e[:,0]<=m].mean(0); d=a-b; f=np.cross(d,[0,1,0]); f/=np.linalg.norm(f); flat=np.array([d[0],0,d[2]]); ang=np.arctan2(d[1],np.linalg.norm(flat))
    c=(a+b)/2; pv=np.array([c[0]*.3,1.46,c[2]*.3]); t=np.clip((V[:,1]-1.40)/.07,0,1); t=t*t*(3-2*t)
    for sg in (1,-1):
        k=f*sg; th=ang*t; P=V-pv; R=P*np.cos(th)[:,None]+np.cross(k,P)*np.sin(th)[:,None]+k*(P@k)[:,None]*(1-np.cos(th))[:,None]+pv; q=R[o:o+S[s][1]]; d2=q[q[:,0]>q[:,0].mean()].mean(0)-q[q[:,0]<=q[:,0].mean()].mean(0)
        if abs(d2[1])<abs(d[1])*.9: return R.astype(np.float32)
    return V
def normals(V,sid):
    P=V.reshape(-1,3,3); fn=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); key=np.concatenate([np.round(V*2000).astype(np.int64),np.repeat(sid,3)[:,None]*0],1); _,inv=np.unique(key,axis=0,return_inverse=True); inv=inv.ravel()
    acc=np.zeros((inv.max()+1,3)); np.add.at(acc,inv,np.repeat(fn,3,0)); N=acc[inv]; return N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-9)
def look(eye,at,roll=0):
    eye,at=np.array(eye,float),np.array(at,float); f=at-eye; f/=np.linalg.norm(f); r=np.cross(f,[0,1,0]); r/=np.linalg.norm(r); u=np.cross(r,f); c,s=np.cos(roll),np.sin(roll); return eye,f,r*c+u*s,u*c-r*s
def render(who,clip,t,cam,fov,W,H,pos=(0,0,0),yaw=0,face=(None,None,None),scale=1.0,buf=None,sidbase=0,hidepupil=False):
    # face: eyes, mouth, brows cells. returns dict of hi-res buffers
    S,V=load(who,clip,t); T,F=MD[who]; tex=[x for x in T]; sid=np.concatenate([np.full(n//3,i) for i,(tx,n,uv) in enumerate(S)]); tid=np.concatenate([np.full(n//3,tx) for tx,n,uv in S]).astype(np.int32); uv=np.concatenate([q for _,_,q in S])
    keep=np.ones(len(sid),bool); roles={}
    for s,r,rest,C in F:
        roles[s]=r; want={0:face[0],2:face[1],3:face[2]}.get(r); want=rest if want is None else want
        if r==1:
            if hidepupil or (face[0] in (2,3,7)): keep[sid==s]=False
            continue
        if want==-1: keep[sid==s]=False; continue
        if 0<=want<len(C): tex.append(C[want]); tid[sid==s]=len(tex)-1
    N=normals(V,sid); c,s_=np.cos(yaw),np.sin(yaw); R=np.array([[c,0,s_],[0,1,0],[-s_,0,c]]); P=(V*scale)@R.T+np.array(pos); N=N@R.T
    e,f,r,u=cam; D=P-e; x=D@r; y=D@u; z=D@f; k=(H/2)/np.tan(np.radians(fov)/2); X=W/2+x/z*k; Y=H/2-y/z*k; zz=-1/z
    vv=np.stack([X,Y,zz,N@r,N@u,-(N@f),uv[:,0],uv[:,1]],1).astype(np.float32).reshape(-1,24)[keep]; tid=tid[keep].astype(np.int32); sid=(sid[keep]+sidbase).astype(np.int32)
    fc_={}
    for s,r_,rest,C in F:
        o=sum(n for _,n,_ in S[:s]); q=slice(o,o+S[s][1]); pp=P[q]; px=X[q]; py=Y[q]; zc=z[q]; xs=V[q][:,0]
        if r_ in(0,3):
            for sd,mm in(('L',xs>0),('R',xs<0)):
                if mm.any(): fc_[('eye' if r_==0 else 'brow')+sd]=((px[mm].min()+px[mm].max())/2,(py[mm].min()+py[mm].max())/2,zc[mm].mean(),px[mm].max()-px[mm].min(),py[mm].max()-py[mm].min())
        elif r_==2: fc_['mouth']=((px.min()+px.max())/2,(py.min()+py.max())/2,zc.mean(),px.max()-px.min(),py.max()-py.min())
    if buf is None: buf=dict(rgb=np.zeros((H,W,3),np.uint8),z=np.full((H,W),1e9,np.float32),n=np.zeros((H,W,3),np.float32),id=np.full((H,W),-1,np.int32),uv=np.zeros((H,W,2),np.float32))
    tp=(ctypes.c_void_p*len(tex))(*[q.ctypes.data for q in tex]); tw=np.array([q.shape[1] for q in tex],np.int32); th=np.array([q.shape[0] for q in tex],np.int32); vv=np.ascontiguousarray(vv)
    pt=lambda a: a.ctypes.data_as(ctypes.c_void_p)
    L.ras(pt(vv),pt(tid),pt(sid),len(vv),tp,pt(tw),pt(th),W,H,pt(buf['rgb']),pt(buf['z']),pt(buf['n']),pt(buf['id']),pt(buf['uv'])); buf['roles']=roles; buf['face']=fc_; return buf

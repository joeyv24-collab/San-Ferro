# Kirby, off her own model: the front half of her, looking up at you
import json,sys,numpy as np,ctypes; from PIL import Image
from girl import L,look
from cast3 import F2,ND,show
D=json.load(open('/tmp/kirzip2/in/Kirby/work/kirby_mesh.json')); T='/tmp/kirzip2/in/Kirby/textures/'; import glob
def cat(yaw=.45,pitch=.10,ppu=300,w=128,h=112,cy=None,K=6,at=(0,0)):
    A=np.array(Image.open(T+'kirby256.png').convert('RGBA')); E=np.array(Image.open(glob.glob(T+'*eyes*.png')[0]).convert('RGBA')); V=[];S=[];TT=[]
    for n,(part,d) in enumerate(D.items()):
        P=np.array(d['v'])
        for f,uv in zip(d['f'],d['uv']):
            for k in range(1,len(f)-1):
                for j in(0,k,k+1): V.append((*P[f[j]],uv[j][0],1-uv[j][1]))
                S.append(n); TT.append(1 if part=='eyes' else 0)
    V=np.array(V); P=np.stack([V[:,0],V[:,2],V[:,1]*-1],1) if False else np.stack([V[:,0],V[:,2],V[:,1]],1)   # (left, up, forward)
    lo,hi=P.min(0),P.max(0); c,s=np.cos(yaw),np.sin(yaw); R=np.array([[c,0,s],[0,1,0],[-s,0,c]]); c,s=np.cos(pitch),np.sin(pitch); R=np.array([[1,0,0],[0,c,-s],[0,s,c]])@R; Q=P@R.T
    Fn=np.cross(Q[1::3]-Q[0::3],Q[2::3]-Q[0::3]); key=np.round(Q*3000).astype(int); _,inv=np.unique(key,axis=0,return_inverse=True); inv=inv.ravel(); ac=np.zeros((inv.max()+1,3)); np.add.at(ac,inv,np.repeat(Fn,3,0)); N=ac[inv]; N/=np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-9)
    W,H=w*K,h*K; X=W/2+(Q[:,0]-at[0])*ppu*K; Y=H/2-(Q[:,1]-at[1])*ppu*K; vv=np.stack([X,Y,-Q[:,2],N[:,0],N[:,1],N[:,2],V[:,3],V[:,4]],1).astype(np.float32).reshape(-1,24); vv=np.ascontiguousarray(vv)
    b=dict(rgb=np.zeros((H,W,3),np.uint8),z=np.full((H,W),1e9,np.float32),n=np.zeros((H,W,3),np.float32),id=np.full((H,W),-1,np.int32),uv=np.zeros((H,W,2),np.float32)); tex=[A.copy(),E.copy()]; tp=(ctypes.c_void_p*2)(*[q.ctypes.data for q in tex]); pt=lambda a:a.ctypes.data_as(ctypes.c_void_p); tw=np.array([q.shape[1] for q in tex],np.int32); th=np.array([q.shape[0] for q in tex],np.int32); tid=np.array(TT,np.int32); sid=np.array(S,np.int32)
    L.ras(pt(vv),pt(tid),pt(sid),len(vv),tp,pt(tw),pt(th),W,H,pt(b['rgb']),pt(b['z']),pt(b['n']),pt(b['id']),pt(b['uv'])); 
    B=lambda a:a.reshape(h,K,w,K,*a.shape[2:]).swapaxes(1,2).reshape(h,w,K*K,*a.shape[2:]); s=b['id']>=0; l=np.array((-.5,.65,.6)); l/=np.linalg.norm(l); lam=b['n']@l; cb,bs,bl,bz=B(b['rgb'].astype(float)),B(s),B(lam),B(b['z']); o=np.zeros((h,w,4),np.uint8); Z=np.full((h,w),1e9)
    for y,x in zip(*np.where(bs.mean(-1)>=.5)):
        q=bs[y,x]; col=np.median(cb[y,x][q],0); k=np.median(bl[y,x][q]); k=1.12 if k>.45 else .92 if k>-.05 else .62; o[y,x,:3]=np.clip(col*k+(0 if k>.7 else np.array([14,0,20])),0,255); o[y,x,3]=255; Z[y,x]=np.median(bz[y,x][q])
    S_=o[...,3]>0; q=Image.fromarray(o[...,:3]).quantize(20,method=Image.MEDIANCUT,dither=0).convert('RGB'); o[...,:3]=np.where(S_[...,None],np.array(q),0)
    e=S_&~np.roll(S_,-1,1); o[e,:3]=np.clip(o[e,:3]*.35+np.array((255,120,60))*.65,0,255); dk=np.zeros_like(S_)
    for dy,dx in((0,1),(1,0),(0,-1),(-1,0)): zn=np.roll(np.roll(Z,-dy,0),-dx,1); sn=np.roll(np.roll(S_,-dy,0),-dx,1); dk|=S_&sn&(zn-Z>.035)
    o[dk,:3]=F2.INK; e=ND.binary_dilation(S_)&~S_; o[e,:3]=F2.INK; o[e,3]=255; print(lo,hi); return o
if __name__=='__main__': show([cat(yaw=-.45,pitch=-.05,ppu=118,at=(.05,.74)),cat(yaw=.5,pitch=.12,ppu=100,at=(0,.70)),cat(yaw=.15,pitch=.05,ppu=150,at=(.0,.86))],3,4).save('/tmp/plots/k4.png')

from girl import *
from collections import Counter
def srgb(h): return tuple(int(h[i:i+2],16) for i in (0,2,4))
# ramps: dark -> light, hue shifted
RAMP={
 'skin':['7a5a86','b08fb4','dcc6d8','f6ecee','ffffff'],
 'crim':['2a0a1e','5a0f2c','961634','c81f3e','f0506a'],
 'ink' :['0c0812','191320','2c2436','453a54','6c5f80'],
 'yel' :['5a2a10','a85a14','e09a1c','fccf30','fff08a'],
 'lil' :['3a2060','6a44a0','9a74d0','c4a2ee','ecd8ff'],
 'pur' :['1c0f3a','3c2272','5c38a8','8058d0','a98af0'],
 'gry' :['3a3a48','6a6a7c','9a9aac','c8c8d4','eeeef4'],
 'dress':['120c1c','241a30','3a2c48','574868','80708e'],
 'pink':['5a1030','a02050','e03a70','ff70a0','ffb0c8']}
RAMP={k:np.array([srgb(x) for x in v],np.uint8) for k,v in RAMP.items()}
KEYS=list(RAMP)
def classify(rgb,who):
    # texel colour -> (material index, own shade offset)
    c=rgb.astype(np.float32)/255; mx=c.max(-1); mn=c.min(-1); sat=(mx-mn)/np.maximum(mx,1e-3); r,g,b=c[...,0],c[...,1],c[...,2]
    mat=np.full(mx.shape,KEYS.index('ink')); off=np.zeros(mx.shape,np.float32)
    white=(sat<0.12)&(mx>0.55); mat[white]=KEYS.index('skin'); off[white]=np.where(mx[white]<0.75,-1,0)
    yel=(sat>=0.3)&(r>0.45)&(g>0.3)&(b<0.62*r)&(g>0.5*r); mat[yel]=KEYS.index('yel'); off[yel]=np.where(mx[yel]<0.66,-1.4,np.where(g[yel]<0.66*r[yel]+0.02,-0.8,0))
    crim=(sat>=0.4)&(r>0.3)&(g<0.45*r); mat[crim]=KEYS.index('crim'); off[crim]=np.where(mx[crim]>0.85,1.2,np.where(mx[crim]<0.5,-0.8,0))
    lil=(sat>=0.12)&(b>0.5)&(b>=r)&(r>g); mat[lil]=KEYS.index('lil'); off[lil]=np.where(mx[lil]<0.75,-0.8,0)
    pur=(sat>=0.4)&(b>0.25)&(b>r*1.15)&(mx<0.78); mat[pur]=KEYS.index('pur')
    dr=(~white)&(~yel)&(~crim)&(~lil)&(~pur)&(mx>0.2); mat[dr]=KEYS.index('dress'); off[dr]=np.where(mx[dr]>0.35,0.6,0)
    return mat,off
def pixel(b,k,L=(-0.45,0.65,0.6),who=0,amb=0.0,outline=True):
    H,W=b['id'].shape; h,w=H//k,W//k; L=np.array(L)/np.linalg.norm(L)
    mat,off=classify(b['rgb'],who); lam=(b['n']*L).sum(-1); nz=b['n'][...,2]
    solid=b['id']>=0; M=np.full((h,w),-1); lv=np.zeros((h,w)); Z=np.full((h,w),1e9)
    B=lambda a:a[:h*k,:w*k].reshape(h,k,w,k,*a.shape[2:]).swapaxes(1,2).reshape(h,w,k*k,*a.shape[2:])
    bs,bm,bo,bl,bz=B(solid),B(mat),B(off),B(lam),B(b['z'])
    cov=bs.mean(-1); 
    for y in range(h):
        for x in range(w):
            if cov[y,x]<0.45: continue
            s=bs[y,x]; cnt=np.bincount(bm[y,x][s],minlength=len(KEYS)); m=cnt.argmax(); M[y,x]=m; q=s&(bm[y,x]==m); lv[y,x]=2.0+1.55*bl[y,x][q].mean()+bo[y,x][q].mean()+amb; Z[y,x]=np.median(bz[y,x][q])
    idx=np.clip(np.floor(lv+0.35),0,4).astype(int)
    out=np.zeros((h,w,4),np.uint8)
    for m,kn in enumerate(KEYS): q=M==m; out[q,:3]=RAMP[kn][idx[q]]; out[q,3]=255
    return out,M,idx,Z

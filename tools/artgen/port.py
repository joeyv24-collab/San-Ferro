from conv import *
import face2 as F2
from scipy import ndimage as ND
SK=KEYS.index('skin'); YE=KEYS.index('yel')
def comps_clean(M,idx,mn=3,keep=()):
    for it in range(3):
        lab=np.where(M>=0,M*8+idx,-1); out=lab.copy(); ch=False
        for v in np.unique(lab):
            if v<0: continue
            L,n=ND.label(lab==v); 
            if not n: continue
            sz=ND.sum(lab==v,L,range(1,n+1))
            for c in np.where(sz<mn)[0]+1:
                ys,xs=np.where(L==c); nb=[]
                for y,x in zip(ys,xs):
                    for dy,dx in((0,1),(1,0),(0,-1),(-1,0)):
                        Y,X=y+dy,x+dx
                        if 0<=Y<M.shape[0] and 0<=X<M.shape[1] and L[Y,X]!=c and lab[Y,X]>=0: nb.append(lab[Y,X])
                if nb: out[ys,xs]=Counter(nb).most_common(1)[0][0]; ch=True
        M=np.where(out>=0,out//8,-1); idx=np.where(out>=0,out%8,0)
        if not ch: break
    return M,idx
def shadow(who,clip,t,yaw,b,cam,fov,W,H,L,bias=0.012):
    # does the light reach each hi-res pixel?
    S,V=load(who,clip,t); c,s=np.cos(yaw),np.sin(yaw); R=np.array([[c,0,s],[0,1,0],[-s,0,c]]); at=np.array([0,1.2,0]); eye=at+L*8; lc=look(eye,at); n=1400; lf=2*np.degrees(np.arctan(1.0/8))
    lb=render(who,clip,t,lc,lf,n,n,yaw=yaw,face=(-1,-1,-1),hidepupil=True); e,f,r,u=cam; k=(H/2)/np.tan(np.radians(fov)/2); yy,xx=np.mgrid[0:H,0:W]; sol=b['id']>=0; z=np.where(sol,-1/np.where(sol,b['z'],1),0)
    P=e+((xx+.5-W/2)/k*z)[...,None]*r+((H/2-yy-.5)/k*z)[...,None]*u+z[...,None]*f; e2,f2,r2,u2=lc; D=P-e2; zz=D@f2; k2=(n/2)/np.tan(np.radians(lf)/2); X=(n/2+(D@r2)/zz*k2).astype(int); Y=(n/2-(D@u2)/zz*k2).astype(int); ok=sol&(X>=0)&(X<n)&(Y>=0)&(Y<n); lit=np.ones((H,W),bool)
    d=np.where(lb['id']>=0,-1/np.where(lb['id']>=0,lb['z'],1),1e9); lit[ok]=zz[ok]<=d[Y[ok],X[ok]]+bias; return lit
def portrait(who,clip,t,yaw,w=150,h=130,ppu=160,top=1.79,cx=0,K=8,L=(-0.55,0.6,0.75),pitch=0.0,rim=(255,120,60),rimside=1,lz=0.03,flower=True,eyeover=0):
    L=np.array(L,float)/np.linalg.norm(L); dist=3.2; fov=2*np.degrees(np.arctan(h/ppu/2/dist)); cy=top-h/ppu/2; cam=look((cx,cy+pitch,dist),(cx,cy,0)); W,H=w*K,h*K
    b=render(who,clip,t,cam,fov,W,H,yaw=yaw,face=(-1,-1,-1),hidepupil=True); mat,off=classify(b['rgb'],who); lam=(b['n']*L).sum(-1); lit=shadow(who,clip,t,yaw,b,cam,fov,W,H,L); half=L+np.array([0,0,1]); half/=np.linalg.norm(half); sp=(b['n']*half).sum(-1)
    lev=np.where(lit&(lam>0.12),3.0,np.where(lam>-0.25,2.0,1.0)); hair=np.isin(mat,[KEYS.index(q) for q in('crim','lil','ink','pur')])
    lev=np.where(lit&(lam>0.93)&~hair&(mat!=SK),3.6,lev); lev=np.where((mat==SK)&lit&(lam>0.12),4.0,lev); lev=np.where((mat==SK)&~(lit&(lam>0.12)),2.0,lev); lev=np.where(hair&lit&(sp>0.955)&(sp<0.985),4.0,lev)
    fl=(mat==YE)&(off<-0.5); off=np.where(mat==YE,0,off)
    B=lambda a:a.reshape(h,K,w,K,*a.shape[2:]).swapaxes(1,2).reshape(h,w,K*K,*a.shape[2:]); s=b['id']>=0; bs,bm,bl,bo,bz=B(s),B(mat),B(lev),B(off),B(b['z']); cov=bs.mean(-1); M=np.full((h,w),-1); idx=np.zeros((h,w),int); Z=np.full((h,w),1e9)
    for y,x in zip(*np.where(cov>=0.5)):
        q=bs[y,x]; m=np.bincount(bm[y,x][q],minlength=len(KEYS)).argmax(); q=q&(bm[y,x]==m); M[y,x]=m; idx[y,x]=int(np.clip(np.floor(np.median(bl[y,x][q])+np.clip(bo[y,x][q].mean(),-1,1)*0.8+0.4),0,4)); Z[y,x]=np.median(bz[y,x][q])
    M,idx=comps_clean(M,idx,4)
    out=np.zeros((h,w,4),np.uint8)
    for m,kn in enumerate(KEYS): q=M==m; out[q,:3]=RAMP[kn][idx[q]]; out[q,3]=255
    if flower:   # the print on the tops: find each blossom at full size, stamp a clean little one
        lb,n=ND.label(ND.binary_closing(fl&s,iterations=3)); 
        for i,sl in enumerate(ND.find_objects(lb),1):
            a=(lb[sl]==i).sum(); 
            if a<K*K*9: continue
            yy,xx=np.where(lb[sl]==i); y,x=int((yy.mean()+sl[0].start)/K),int((xx.mean()+sl[1].start)/K); wd=(sl[1].stop-sl[1].start)/K; ht=(sl[0].stop-sl[0].start)/K
            if wd>16 or ht>16: 
                continue
            for dy,dx,c in((0,-2,1),(0,2,1),(-2,0,1),(2,0,1),(-1,-1,1),(-1,1,1),(1,-1,1),(1,1,1),(0,-1,1),(0,1,1),(-1,0,1),(1,0,1),(0,0,4)):
                if 0<=y+dy<h and 0<=x+dx<w and M[y+dy,x+dx]==YE: out[y+dy,x+dx,:3]=RAMP['yel'][max(0,idx[y+dy,x+dx]-2) if c==1 else 4]
    # ink
    S=M>=0; dark=np.zeros_like(S)
    for dy,dx in((0,1),(1,0),(0,-1),(-1,0)):
        n=np.roll(np.roll(S,-dy,0),-dx,1); zn=np.roll(np.roll(Z,-dy,0),-dx,1); zd=lambda q:-1/q; dark|=S&n&((zd(Z)-zd(zn))>lz)
    for k,kn in enumerate(KEYS): q=dark&(M==k); out[q,:3]=F2.INK
    if rim is not None:   # a coloured light from behind
        for d in (1,2):
            e=S&~np.roll(S,-rimside*d,1); e&=~dark; 
            for k,kn in enumerate(KEYS): 
                q=e&(M==k)&(idx>0); c=RAMP[kn][3 if kn!='skin' else 4]*0.35+np.array(rim)*0.65; out[q,:3]=np.clip(c+ (25 if kn!='ink' else -10),0,255).astype(np.uint8)
    e=(ND.binary_dilation(S)&~S); out[e,:3]=F2.INK; out[e,3]=255
    f=b['face']; g={k:(v[0]/K,v[1]/K) for k,v in f.items()}; eL,eR=g['eyeL'],g['eyeR']; cxx=(eL[0]+eR[0])/2; nR=f['eyeR'][2]<f['eyeL'][2]; near=eR if nR else eL
    A=dict(eL=eL,eR=eR,m=g['mouth'],cx=cxx,nearR=nR,right=near[0]<cxx,front=abs(f['eyeR'][2]-f['eyeL'][2])<0.012,span=abs(eL[0]-eR[0])); mk=(M==SK); mk=mk|(ND.binary_dilation(mk,iterations=eyeover)&(M>=0)&(np.abs(Z-np.median(Z[int(near[1]),max(0,int(near[0])-1):int(near[0])+2]))<0.09)) if eyeover else mk; A['M']=M; A['idx']=idx; return out,M,A,mk
def show(ims,cols,z=4,bg=(92,58,72)):
    q=[(o[...,:3]*(o[...,3:]/255)+np.array(bg)*(1-o[...,3:]/255)).astype(np.uint8) for o in ims]; rows=[np.concatenate(q[i:i+cols],1) for i in range(0,len(q),cols)]; im=np.concatenate(rows,0); return Image.fromarray(im).resize((im.shape[1]*z,im.shape[0]*z),0)

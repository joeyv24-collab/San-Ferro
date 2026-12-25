from port import *
SL=ctypes.CDLL('/tmp/pix/sdf.so')
RAMP.update({k:np.array([srgb(x) for x in v],np.uint8) for k,v in {
 'rskin':['4a1e2a','8a4238','c87850','eeb07e','ffd6a8'],'red':['3a0a18','7a1626','b82c2c','e2502c','ff8a50'],'cream':['4a3a48','8a7468','c8b08c','eeddb4','fffbe0'],
 'gold':['5a2e10','a86414','e6a81e','ffdc50','fffac0'],'metal':['1a1a28','3c4258','747e96','b4bed0','f0f6ff'],'org':['5a1c10','a83c10','ee6a1c','ffa040','ffd890'],'cig':['3a1a14','6a3420','96562e','ba7a44','dca068']}.items()})
RM=['rskin','ink','red','cream','gold','ink','skin','metal','cig','org','org']
def sculpt(who,yaw,w,h,ppu,top,cx=0,K=6,L=(-0.55,0.6,0.75),rim=(255,120,60),rimside=1,lz=0.03,shadow_only=False,hair=False):
    L=np.array(L,np.float32); W,H=w*K,h*K; mat=np.zeros((H,W),np.int32); nb=np.zeros((H,W,3),np.float32); zb=np.zeros((H,W),np.float32); lit=np.zeros((H,W),np.uint8); loc=np.zeros((H,W,3),np.float32); F=ctypes.c_float; pt=lambda a:a.ctypes.data_as(ctypes.c_void_p); cy=top-h/ppu/2
    SL.sculpt(who,F(yaw),F(cx),F(cy),F(ppu*K),W,H,pt(L),pt(mat),pt(nb),pt(zb),pt(lit),pt(loc)); L=L/np.linalg.norm(L); lam=nb@L; hf=L+np.array([0,0,1]); hf/=np.linalg.norm(hf); sp=nb@hf; li=(lit>0)&(lam>0.10)
    lev=np.where(li,3.0,np.where(lam>-0.25,2.0,1.0)); lev=np.where((mat==0)&li&(sp>0.955),4.0,lev); lev=np.where((mat==0)&~li,np.where(lam>-0.1,2.0,1.0),lev); lev=np.where(mat==1,np.where(li&(sp>0.93),4.0,lev),lev) if hair else np.where((mat==1)&li&(sp>0.9),4,np.where(mat==1,1,lev)); lev=np.where((mat==5)&(sp>0.93),4,np.where(mat==5,1,lev)); lev=np.where((mat==4)&(sp>0.9),4,lev); lev=np.where((mat==9)|(mat==10),lev+0.5,lev)
    B=lambda a:a.reshape(h,K,w,K,*a.shape[2:]).swapaxes(1,2).reshape(h,w,K*K,*a.shape[2:]); s=mat>=0; bs,bm,bl,bz,bo=B(s),B(mat),B(lev),B(zb),B(loc); M=np.full((h,w),-1); idx=np.zeros((h,w),int); Z=np.full((h,w),1e9); P=np.zeros((h,w,3))
    for y,x in zip(*np.where(bs.mean(-1)>=0.5)):
        q=bs[y,x]; m=np.bincount(bm[y,x][q],minlength=11).argmax(); q=q&(bm[y,x]==m); M[y,x]=m; idx[y,x]=int(np.clip(np.floor(np.median(bl[y,x][q])+0.4),0,4)); Z[y,x]=np.median(bz[y,x][q]); P[y,x]=np.median(bo[y,x][q],0)
    M,idx=comps_clean(M,idx,3); out=np.zeros((h,w,4),np.uint8)
    for m,kn in enumerate(RM): q=M==m; out[q,:3]=RAMP[kn][idx[q]]; out[q,3]=255
    S=M>=0; dark=np.zeros_like(S)
    for dy,dx in((0,1),(1,0),(0,-1),(-1,0)): n=np.roll(np.roll(S,-dy,0),-dx,1); zn=np.roll(np.roll(Z,-dy,0),-dx,1); dark|=S&n&(zn-Z>lz)
    return out,M,idx,Z,P,S,dark
def finish(out,M,idx,S,dark,rim,rimside,names=RM):
    out[dark,:3]=F2.INK
    if rim is not None:
        for d in (1,2):
            e=S&~np.roll(S,-rimside*d,1)&~dark
            for m,kn in enumerate(names): q=e&(M==m); out[q,:3]=np.clip(RAMP[kn][3]*0.35+np.array(rim)*0.65+(25 if kn!='ink' else -10),0,255).astype(np.uint8)
    e=(ND.binary_dilation(S)&~S); out[e,:3]=F2.INK; out[e,3]=255; return out
def flowers(out,M,idx,P,m,seed=3,col=((255,226,150),(70,170,140),(255,250,235))):
    r=np.random.RandomState(seed); h,w=M.shape; pts=[]
    for _ in range(900):
        y,x=r.randint(3,h-3),r.randint(3,w-3)
        if M[y,x]!=m or any((y-a)**2+(x-b)**2<15**2 for a,b,_ in pts): continue
        pts.append((y,x,len(pts)%3))
    for y,x,c in pts:
        for j,row in enumerate(["..a.a..",".aaaaa.","..aba..",".aaaaa.","..a.a.."]):
            for i,ch in enumerate(row):
                Y,X=y+j-2,x+i-3
                if ch!='.' and 0<=Y<h and 0<=X<w and M[Y,X]==m:
                    q=np.array(col[c] if ch=='a' else RAMP['gold'][3]); out[Y,X,:3]=(q*(0.5 if idx[Y,X]<=1 else 0.72 if idx[Y,X]==2 else 1)).astype(np.uint8)
if __name__=='__main__':
    ims=[]
    for w,y in((0,0),(1,0),(2,1.25)):
        o,M,i,Z,P,S,d=sculpt(w,y,170,130,195,1.72 if w==1 else 1.71); 
        if w<2: flowers(o,M,i,P,2)
        ims.append(finish(o,M,i,S,d,(255,120,60),1))
    show(ims,3,4).save('o.png')

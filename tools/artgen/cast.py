from rich import *
W_,H_=170,130
def girl(who,clip,t,yaw,e,b,m,g=(0,0),over=3,top=1.79,sL=0,sR=0,md=(0,0),nose=None,far=None,even=False,**k):
    o,M,A,mk=portrait(who,clip,t,yaw,w=W_,h=H_,ppu=195,top=top,eyeover=over,**k); print(who,{q:(tuple(round(float(z),1) for z in v) if isinstance(v,tuple) else v) for q,v in A.items() if q in('eL','eR','m','right')}); A['eL']=(A['eL'][0]+sL,A['eL'][1]); A['eR']=(A['eR'][0]+sR,A['eR'][1]); A['front']=A['front'] or even
    if even: ey=round((A['eL'][1]+A['eR'][1])/2); A['eL']=(A['eL'][0],ey); A['eR']=(A['eR'][0],ey)
    o0=o.copy(); F2.eyes(o,who,A,e,b,mk,g)
    if far: x,y,rows=far; o[:,:x+7]=o0[:,:x+7]; F2.put(o,rows,x,y,dict(F2.C,P=(24,10,24)),False,mk)
    F2.mouth(o,A,m,mk,*md)
    if nose: o[nose[1],nose[0]:nose[0]+2,:3]=RAMP['skin'][1]; o[nose[1]-1,nose[0]+(1 if A['right'] else 0),:3]=RAMP['skin'][2]
    return o,M,A
RX=30
RAMP['cig']=np.array([srgb(x) for x in ['2a120e','4a2216','6e3a1e','8e5228','b8783c']],np.uint8)
R_=dict(K=F2.INK,W=(255,248,236),P=(30,14,20),k=(138,66,56),r=(200,110,84),T=(222,86,96),R=(110,18,34))
def richie(pose):
    o,M,i,Z,P,S,d=sculpt(pose,0,W_+RX*2,H_,195,1.72); flowers(o,M,i,P,2); finish(o,M,i,S,d,(255,120,60),1); p=lambda rows,x,y,f=False:F2.put(o,rows,x+RX,y,R_,f)
    if pose==0:
        p(["..rrrrrr..","KKKKKKKKKK","KKWPPPWWKK",".KWPPPWWK.","..KKKKKK..","k..rrrr..k",".kkkkkkkk."],74,28); p([".rrrrr.","KKKKKKKK","KWPPPWKK",".WPPPWK.",".KKKKK..","k.rrr..k",".kkkkkk."],98,27)
        for x0,y0,x1,y1 in((71,24,85,22),(97,22,107,20)):
            for t in range(4): F2_line(o,RX+x0+(1 if t in(0,3) else 0),y0+t,RX+x1,y1+t,F2.INK)
        rs=np.random.RandomState(4)
    else:
        p(["..KKKKKKK..",".KWWWWWWWK.","KWWWWWWWWWK","KWWWWPPWWWK","KWWWWPPWWWK","KWWWWWWWWWK",".KWWWWWWWK.","..KKKKKKK..","..k.kkk.k..","...k...k..."],64,27); p([".KKKKKKK.","KWWWWWWWK","KWWWWWWWK","KWWPPWWWK","KWWPPWWWK","KWWWWWWWK",".KWWWWWK.","..KKKKK..","..kkkkk.."],91,28)
        for x0,y0,x1,y1 in((62,19,77,25),(103,20,89,25)):
            for t in range(4): F2_line(o,RX+x0,y0+t,RX+x1,y1+t,F2.INK)
        p([".KKKKKKKKKKKKKK.","KWWWWWWWWWWWWWWK","KWWWWWWWWWWWWWWK","KRRRRRRRRRRRRRRK","KRRRRRRRRRRRRRRK","KRRTTTTTTTTTTRRK",".KRTTTTTTTTTTRK.","..KKTTTTTTTTKK..","....KKKKKKKK...."],74,54)
        for (x,y) in((112,8),(116,14),(118,21)): pass
    return o
def F2_line(o,x0,y0,x1,y1,c):
    n=int(max(abs(x1-x0),abs(y1-y0),1))
    for i in range(n+1): o[int(round(y0+(y1-y0)*i/n)),int(round(x0+(x1-x0)*i/n)),:3]=c
def shadowgirl():
    o,M,i,Z,P,S,d=sculpt(2,0.0,W_,H_,138,1.80,cx=0.0); M=np.where(np.isin(M,[0,1,5]),5,M); 
    for m,kn in enumerate(RM): q=M==m; o[q,:3]=RAMP[kn][0] if m not in(10,7) else RAMP[kn][np.minimum(i[q],2)]
    finish(o,M,i,S,np.zeros_like(d),(255,190,90),1); return o
CAST=[('neato_a',lambda:girl(0,'Cross',1.2,-0.16,'half','calm','flat',even=True,sR=3,sL=-1,nose=(86,47))[0]),('neato_b',lambda:girl(0,'Shrug',0.75,-0.16,'wide','up','yell',even=True,sR=3,sL=0,nose=(84,45))[0]),
 ('nyx_a',lambda:girl(1,'Wave',0.7,0.35,'open','up','grin',over=0)[0]),('nyx_b',lambda:girl(1,'Shrug',0.75,-0.3,'wide','up','yell2',over=0,far=(71,35,['.KKKK.','KWWWWK','KWWWWK','KWPPWK','KWPPWK','KWWWWK','KWWWWK','.KKKK.']))[0]),
 ('nexa_a',lambda:girl(2,'Cross',1.2,-0.3,'half','one','smirk',top=1.80,nose=(75,76))[0]),('nexa_b',lambda:girl(2,'Talk',2.8,0.3,'open','angry','t1',top=1.80,nose=(92,77))[0]),
 ('richie_a',lambda:richie(0)),('richie_b',lambda:richie(1)),('newgirl',shadowgirl)]
if __name__=='__main__':
    import pickle; D={n:f() for n,f in CAST}; pickle.dump(D,open('cast.pkl','wb'))
    a=[np.pad(D[n],((0,0),((230-D[n].shape[1])//2,)*2,(0,0))) for n,_ in CAST]; show(a,3,3).save('o.png')

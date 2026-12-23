import numpy as np
INK=(24,12,28)
C={'K':INK,'W':(255,255,255),'S':(190,170,212),'H':(255,255,255),'R':(122,20,44),'T':(230,92,108),'k':(150,112,158),'c':(206,178,210)}
IR=[ # iris stamps: NEATO small and dark, NYX gold, NEXA violet
 (["..PPP..",".PPPPP.","PPPPPPP","PHHPPPP","PHHPPDP",".PPPDP.","..PPP.."],dict(P=(28,10,20),D=(150,34,56))),
 ([".DDDDDD.","DPPPPPPD","DPHHPPDD","DPHHPPID","DIPPPIID","DIIIIIhD",".DIIhhD.","..DDDD.."],dict(P=(48,24,16),D=(140,70,14),I=(250,184,30),h=(255,238,130))),
 ([".DDDDDD.","DPPPPPPD","DPHHPPDD","DPHHPPID","DIPPPIID","DIIIIIhD",".DIIhhD.","..DDDD.."],dict(P=(24,10,44),D=(58,28,120),I=(132,80,220),h=(196,160,255)))]
TINY=([".PP.","PPPP","PPPP",".PP."],dict(P=(24,10,24)))
E={}
E['open']=(["....KKKKKK...","..KKKKKKKKKK.",".KKKKSSSSKKKK","KKKSSSSSSSSKK","KKWWSSSSSSWWK",".KWWWWWWWWWWK","..WWWWWWWWWW.","..WWWWWWWWWW.","..KWWWWWWWW..","...KWWWWWK...",".K..KKKKK....","K..K........."],
 ["...KKKKK..",".KKKKKKKK.","KKKSSSSKKK","KSSSSSSSKK","KWSSSSSWWK","WWWWWWWWWK","WWWWWWWWW.","WWWWWWWWW.",".WWWWWWWK.","..WWWWWK..","...KKKK.K.",".........K"])
E['half']=([".............",".............","...kkkkkkk...",".kkkkkkkkkkk.","KKKKKKKKKKKKK","KKKKKKKKKKKKK",".KWSSSSSSSWWK","..WWWWWWWWWW.","..KWWWWWWWW..","...KWWWWWK...",".K..KKKKK....","K..K........."],
 ["..........","..........","..kkkkkk..","kkkkkkkkk.","KKKKKKKKKK","KKKKKKKKKK","KWSSSSSWK.","WWWWWWWWW.",".WWWWWWWK.","..WWWWWK..","...KKKK.K.",".........K"])
E['wide']=(["...KKKKKKK...",".KKKWWWWWKKK.","KKWWWWWWWWWKK","KWWWWWWWWWWWK","KWWWWWWWWWWWK","KWWWWWWWWWWWK","KWWWWWWWWWWWK","KWWWWWWWWWWWK",".KWWWWWWWWWK.","..KKWWWWWKK..","K..KKKKKK....",".K..........."],
 ["..KKKKKK..",".KKWWWWKK.","KKWWWWWWKK","KWWWWWWWWK","KWWWWWWWWK","KWWWWWWWWK","KWWWWWWWWK","KWWWWWWWWK",".KWWWWWWK.","..KKWWKK..","....KK...K","........K."])
E['happy']=([".............",".............",".............","....KKKKKK...","..KKKKKKKKKK.",".KKKKK..KKKKK","KKKK......KKK","KKK........KK","KK..........K",".............",".............","............."],
 ["..........","..........","..........","...KKKKK..",".KKKKKKKK.","KKKK..KKKK","KKK....KKK","KK......KK","K........K","..........","..........",".........."])
E['shut']=([".............",".............",".............",".............","...kkkkkkk...",".kkkkkkkkkkk.","KKKKKKKKKKKKK","KKKKKKKKKKKKK",".KKKKKKKKKKK.",".K..K..K.....","K..K.........","............."],
 ["..........","..........","..........","..........","..kkkkkk..",".kkkkkkkk.","KKKKKKKKKK","KKKKKKKKKK",".KKKKKKKK.","...K..K..K","..........",".........."])
M={'flat':["KKKKKKKK"],'smile':["K........K","KK......KK",".KKKKKKKK."],'smirk':["........KK","......KKK.","KKKKKKK..."],'frown':["..KKKKKK..",".KK....KK.","KK......KK"],
 'cat':["K...KK...K","KK.KKKK.KK",".KKK..KKK."],
 't1':["..KKKKKK..",".KRRRRRRK.","..KRTTRK..","...KKKK..."],'t2':[".KKKKKKKK.","KWWWWWWWWK","KRRRRRRRRK",".KRRTTRRK.","..KTTTTK..","...KKKK..."],'t3':["...KKKK...","..KRRRRK..","..KRRRRK..","..KTTTTK..","...KKKK..."],
 'grin':["KKKKKKKKKKKKKK","KWWWWWWWWWWWWK",".KWKWWKWWKWWK.","..KWWWWWWWWK..","...KKKKKKKK..."],
 'yell':["..KKKKKKKK..",".KWWWWWWWWK.","KWWWWWWWWWWK","KRRRRRRRRRRK","KRRRRRRRRRRK","KRRTTTTTTRRK",".KTTTTTTTTK.","..KKTTTTKK..","....KKKK...."],
 'yell2':["...KKKKKK...","..KWWWWWWK..",".KRRRRRRRRK.",".KRRRRRRRRK.",".KRTTTTTTRK.","..KTTTTTTK..","...KKKKKK..."],
 'wobble':["KK..KKK..KK",".KKKK.KKKK."]}
def put(img,rows,x,y,col,flip=False,mask=None,only=None):
    for j,r in enumerate(rows):
        if flip: r=r[::-1]
        for i,ch in enumerate(r):
            if ch=='.': continue
            X,Y=int(x)+i,int(y)+j
            if 0<=X<img.shape[1] and 0<=Y<img.shape[0] and (mask is None or mask[Y,X]) and (only is None or only[Y,X]): img[Y,X,:3]=col[ch]; img[Y,X,3]=255
def eyes(img,who,A,kind,brow,mask,gaze=(0,0)):
    right=A['right']; H,W=img.shape[:2]
    for side in ('eL','eR'):
        cx,cy=A[side]; isnear=(side=='eR')==A['nearR']; rows=E[kind][0 if isnear else 1]; w=len(rows[0]); x=int(round(cx-w/2)); y=int(round(cy-6)); fl=not right
        if A['front']: rows=E[kind][0]; w=13; x=int(round(cx-w/2)); fl=cx>A['cx']
        put(img,rows,x,y,C,fl,mask); 
        if kind in('open','half','wide'):
            only=np.zeros((H,W),bool)
            for j,r in enumerate(rows):
                r=r[::-1] if fl else r
                for i,ch in enumerate(r):
                    if ch in 'WS' and 0<=x+i<W and 0<=y+j<H: only[y+j,x+i]=True
            ir,ic=TINY if kind=='wide' else IR[who]; iw=len(ir[0]); d=(1 if right else -1)*(0 if A['front'] else (0 if isnear else 0)); 
            col=dict(C); col.update(ic); put(img,ir,int(round(cx-iw/2))+gaze[0]+d,y+(3 if kind!='wide' else 4)+gaze[1]+(1 if len(ir)<8 and kind!='wide' else 0),col,False,only&(mask if mask is not None else True))
        # brows: tapering 2px strokes
        o,i_=dict(calm=(0,0),up=(-3,-4),angry=(-2,3),sad=(2,-3),one=(1,1)).get(brow,(0,0)); 
        if brow=='one' and isnear: o,i_=-2,-3
        s=1 if cx>A['cx'] else -1; L=12 if isnear or A['front'] else 9; yb=cy-10
        for t in range(L):
            q=t/(L-1); X=int(round(cx+s*(L/2-t-0.5))); Y=yb+o+(i_-o)*q-1.5*np.sin(q*3.14); 
            for th in range(2 if 0.25<q<0.95 else 1):
                YY=int(round(Y))+th
                if 0<=X<W and 0<=YY<H and (mask is None or mask[YY,X]): img[YY,X,:3]=INK
def mouth(img,A,m,mask,dx=0,dy=0):
    rows=M[m]; w=len(rows[0]); put(img,rows,int(round(A['m'][0]-w/2))+dx,int(round(A['m'][1]-min(len(rows),4)/2))+dy,C,not A['right'],mask)

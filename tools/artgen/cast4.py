# Gran, Lionel, Barry, the groom, and Val with one shoe
from cast3 import *; import cast
RAMP.update({k:np.array([srgb(x) for x in v],np.uint8) for k,v in {
 'lea':['1e0e10','45201a','74382a','a65a3c','d48c5e'],'lea2':['160c14','3a1a1c','643026','8e4a34','ba7450'],'scarf':['4a3a48','9a8078','d8c8b0','f6ecd8','fffdf2'],'lens':['5a1c10','c05a18','ff9a30','ffc860','fff0b8'],
 'gskin':['4e2a2c','96584e','cc8c70','f0bc98','ffe2c4'],'lskin':['3e2638','86606a','c4a098','ecd0be','fff0e2'],'ghair':['26242e','52505e','8a8898','c2c0cc','f4f2f8'],'turt':['0a0a16','161a30','262e4c','3e4a70','66749c'],'glov':['5a5468','a49cac','dcd6dc','f8f4f2','ffffff'],'hank':['7a5a70','c89aa8','f0ccd0','ffeae6','ffffff'],'bag':['1c100c','3e2414','68401e','946030','c08a4c'],
 'bskin':['4a2426','944c3e','d08a68','f4ba92','ffdcba'],'suit':['12141e','262c3e','3e4860','5e6a84','8a96ae'],'tie':['3a0a1a','7e1430','c0283e','ee5050','ff9080'],'bhair':['1c1214','3a2620','604032','8a604a','b48a6c'],
 'fskin':['5a2620','a8533a','e68e60','ffbe8a','ffe0b4'],'polo':['3a1034','7c2458','c4447e','ff78a4','ffb6c8'],'blond':['3e200c','8a5016','cc8c26','f4c84a','fff0a0'],'sash':['4a4054','a0949c','e6dcd4','fffaf0','ffffff'],'cup':['3a0810','861420','ca2a2a','f85a3a','ffa070']}.items()})
GN=['gskin','silver','lea','cream','gold','ink','scarf','metal','lea2','org','lens']; LN=['lskin','ghair','turt','cream','gold','ink','glov','metal','bag','org','hank']; BN=['bskin','bhair','suit','cream','gold','ink','sash','metal','cig','org','tie']; FN=['fskin','blond','polo','cream','gold','ink','sash','metal','cig','org','cup']
def base(who,names,top=1.72,**k):
    o,M,i,Z,P,S,d=render(who,names,top=top); finish(o,M,i,S,d,(255,120,60),1,names); return o,M,i,P
def bags(o,x,y,w,c): 
    for i in range(w): o[y,x+i,:3]=c
def tilt(o,rows,x,y,k,E=E_):   # a drawing that leans: every k columns, down one
    for j,r in enumerate(rows):
        for i,ch in enumerate(r):
            if ch!='.': o[y+j+(i//k if k>0 else -(i//-k)),x+i,:3]=E[ch]
def gran():
    o=R[6][0].copy(); p(o,["K.........K",".KKKKKKKKK.","KKWWPPPWWKK",".KWWPPPWWK.","..KKKKKKK..",".k.......k.","..kkkkkkk.."],97,37); p(o,["K.......K",".KKKKKKK.","KKPPPWWKK",".KPPPWWK.","..KKKKK..",".k.....k.","..kkkkk.."],117,38)
    for x0,y0,x1,y1 in((96,35,107,37),(117,36,126,33)): F2_line(o,x0,y0,x1,y1,RAMP['ghair'][1]); F2_line(o,x0,y0-1,x1,y1-1,RAMP['ghair'][2])
    p(o,["K................K","KKKKKKKKKKKKKKKKKK",".KWWWWWWWWGGWWWWK.","..KWWWWWWWGGWWWK..","...KRRTTTTTTRRK...","....KKKKKKKKKK...."],101,58); p(o,["kkkk"],108,67)
    for x0,y0,x1,y1 in((93,38,95,41),(93,44,95,43),(128,38,131,36),(128,44,131,45),(98,52,95,60),(121,53,124,60),(103,31,115,31),(105,28,113,28),(99,47,103,48),(118,48,122,47)): F2_line(o,x0,y0,x1,y1,RAMP['gskin'][1])
    for x,y,w in((92,30,4),(91,33,3),(92,36,2),(126,29,4),(127,32,4),(127,35,3)): o[y:y+3,x:x+w,:3]=RAMP['ghair'][3]; o[y+2,x:x+w,:3]=RAMP['ghair'][2]
    for x0,y0,x1,y1 in((95,34,107,36),(117,35,127,32)): 
        for t,cn in((0,4),(1,3),(2,1)): F2_line(o,x0,y0+t,x1,y1+t,RAMP['ghair'][cn])
    return o
def lionel(b):
    o=R[8 if b else 7][0].copy()
    if b:   # it's the cat
        p(o,["KK.....","..KK...","....KKK","..KK...","KK....."],98,33); p(o,[".....KK","...KK..","KKK....","...KK..",".....KK"],117,33); p(o,["ll","lW","l."],101,41); p(o,["ll","Wl",".l"],123,41); p(o,["TTTT","TTTT",".TT."],111,44)
        for x0,y0,x1,y1 in((97,27,106,31),(124,27,115,31)): F2_line(o,x0,y0,x1,y1,RAMP['ghair'][1])
        for x,y in((96,70),(134,68),(92,62),(140,60),(100,78)): o[y,x:x+2,:3]=(214,232,236); o[y,x:x+2,3]=255
        return o
    p(o,["..kkkkkkk.","KKKKKKKKKKK",".KWWWPPPWK.","..KKKKKKK..","..k....k...","...kkkk...."],101,33); p(o,[".kkkkk.","KKKKKKKK",".KWPPPK.","..KKKK..","..k..k..","...kk..."],119,33)
    for x0,y0,x1,y1 in((100,28,110,26),(119,26,126,29)): F2_line(o,x0,y0,x1,y1,RAMP['ghair'][1]); F2_line(o,x0,y0+1,x1,y1+1,RAMP['ghair'][1])
    return o
def barry():
    o=R[9][0].copy(); tilt(o,["K........K",".KK....KK.","...KKKK...",".k.k..k.k."],98,40,3); tilt(o,["K.......K",".KK...KK.","...KKK...",".k.k.k.k."],119,47,3)
    tilt(o,["...KKKKK...","..KRRRRRK..",".KRRRRRRRK.",".KRRRTTTRK.","..KTTTTTK..","...KKKKK..."],100,59,4); 
    for k,(x,y) in enumerate(((101,66),(101,67),(100,68),(100,69),(100,70),(100,71),(99,72),(99,73),(99,74))): o[y,x,:3]=(214,236,240); o[y,x+1,:3]=(168,196,212)
    o[75:78,98:102,:3]=(214,236,240); return o
def groom():
    o=R[10][0].copy(); p(o,["K..................","KKKKKKKKKKKKKKKKKKK",".KWWWWWWWWWWWWWWWK.",".KWkWWkWWkWWkWWkWK.","..KWWWWWWWWWWWWWK..","...KKRRTTTTTRRKK...",".....KKKKKKKKK....."],104,57); p(o,["kkkkk"],110,66); p(o,["WW...","W...."],98,41); p(o,["WW","W."],117,40)
    F={'G':[".KK","K..","K.K","K.K",".KK"],'R':["KK.","K.K","KK.","K.K","K.K"],'O':[".K.","K.K","K.K","K.K",".K."],'M':["K.K","KKK","K.K","K.K","K.K"]}
    for n,ch in enumerate("GROOM"): p(o,[r.replace('K','R') for r in F[ch]],82+n*7,86+n*7)
    return o
def val(w=11):
    o,M,i,Z,P,S,d=sculpt(w,0.0,170,130,138,1.80,cx=0.0); M=np.where(np.isin(M,[0,1,5]),5,M)
    for m,kn in enumerate(rich.RM): q=M==m; o[q,:3]=RAMP[kn][0] if m!=10 else RAMP['fskin' if 0 else 'red'][np.minimum(i[q]+1,4)]
    finish(o,M,i,S,np.zeros_like(d),(255,190,90),1,rich.RM); return o
if __name__=='__main__':
    import pickle,sys
    if 'r' in sys.argv: R={w:base(w,n,t) for w,n,t in((6,GN,1.63),(7,LN,1.735),(8,LN,1.72),(9,BN,1.70),(10,FN,1.765))}; pickle.dump(R,open('cast4.pkl','wb'))
    else: R=pickle.load(open('cast4.pkl','rb'))
    show([gran(),lionel(0),lionel(1),barry(),groom(),np.pad(val(),((0,0),(30,30),(0,0)))],3,4).save('/tmp/plots/c4.png')

from cast2 import *; import pickle
S3=pickle.load(open('/tmp/pix/cast2.pkl','rb'))
LENS=["..GGGGGGGGG..",".GggggggggGG.","GgLLLLLLLLLgG","GLLLLLLLLLLLG","GLLLLLLLLLLLG","GLLLLLLLLLLLG","GLLLLLLLLLLLG","GLLLLLLLLLLLG","GgLLLLLLLLLgG",".GgLLLLLLLgG.","..GGGGGGGGG.."]
def lens(o,x,y,eye,ex,ey,f=False):
    a=o[y:y+11,x:x+13,:3].copy(); p(o,[r.replace('L','.') for r in LENS],x,y,f)
    for j,r in enumerate(LENS):   # tinted glass: her skin, a bit cooler, with a slash of shine
        for i,c in enumerate(r):
            if c=='L':
                q=o[y+j,x+i,:3].astype(float); o[y+j,x+i,:3]=(q*.62+np.array([196,214,226])*.38).astype(np.uint8)
                if (i-j) in (4,5) and j<6: o[y+j,x+i,:3]=(238,246,250)
    p(o,eye,x+ex,y+ey,f)
def mo(k):
    o,M,i,Z,P,S,d=S3[k]; o=o.copy(); flowers(o,M,i,P,2,seed=5,col=((255,226,150),(255,150,170),(210,250,230))); finish(o,M,i,S,d,(255,120,60),1,MO)
    if k==0:
        lens(o,100,50,["KKKKKK.","KPPPPKK",".PPPP.."],4,4); lens(o,117,50,["KKKKKK.","KPPPPKK",".PPPP.."],3,4); p(o,["GGGG"],113,54)
        p(o,["K.........K",".KK.....KK.","...KKKKK..."],111,68); p(o,["kkk"],115,72)
    else:
        lens(o,94,48,[".KKKK.","KWWWWK","KWPPWK","KWPPWK",".KKKK."],3,3); lens(o,111,48,[".KKKK.","KWWWWK","KWPPWK","KWPPWK",".KKKK."],3,3); p(o,["GGGG"],107,52)
        for x0,y0,x1,y1 in((95,45,106,50),(123,45,112,50)):
            for t in range(3): F2_line(o,x0,y0+t,x1,y1+t,RAMP['silver'][0])
        p(o,["..KKKKKKKK..",".KWWWWWWWWK.","KRRRRRRRRRRK","KRRRTTTTRRRK",".KRTTTTTTRK.","..KKKKKKKK.."],103,67)
    # Lucky Bowl, on her apron
    bx=108; by=106; p(o,["...G..G..G....","....G..G..G...","...G..G..G....","..............","GGGGGGGGGGGGGG","cccccccccccccc",".cRccRccRccRc.","..cccccccccc..","...GGGGGGGG..."],bx-2,by)
    return o
def doug():
    o,M,i,Z,P,S,d=S3[2]; o=o.copy(); finish(o,M,i,S,d,(255,120,60),1,DG)
    p(o,["..KKKKK..",".KWWWWWK.","KWWWWWWWK","KWWPPPWWK","KWWPHPWWK","KWWPPPWWK",".KWWWWWK.","..KKKKK.."],100,33); p(o,["..KKKKK..",".KWWWWWK.","KWWWWWWWK","KWWPPPWWK","KWWPHPWWK","KWWPPPWWK",".KWWWWWK.","..KKKKK.."],116,33)
    for x0,y0,x1,y1 in((100,31,106,28),(118,28,124,30)): F2_line(o,x0,y0,x1,y1,(70,34,30)); F2_line(o,x0,y0+1,x1,y1+1,(70,34,30))
    p(o,["KKKKKKKKKKKKKKK","KWWWWWWWWWWWWWK","KWWWWWWWWWWWWWK",".KRRRRRRRRRRRK.","..KRTTTTTTTRK..","...KKTTTTTKK...",".....KKKKK....."],106,54); p(o,["bbbb",".bb."],98,48); p(o,["bbbb",".bb."],123,48)
    q=["KKKKKKKKKKKKKKKKKKKKK","KcccccccccccccccccccK","KcKKccKKccKcKccKKKccK","KcKcKKccKcKcKcKccccK."]
    name=["KK..",]
    F={'D':["KK.","K.K","K.K","K.K","KK."],'O':[".K.","K.K","K.K","K.K",".K."],'U':["K.K","K.K","K.K","K.K","KKK"],'G':[".KK","K..","K.K","K.K",".KK"]}
    x,y=121,92; W=19; H=9
    for j in range(-1,H+1):
        for i in range(-1,W+1): o[y+j,x+i,:3]=F2.INK if j in(-1,H) or i in(-1,W) else (255,240,214)
    for n,ch in enumerate("DOUG"): p(o,[r.replace('K','O') for r in F[ch]],x+2+n*4,y+2)
    # 25/8 on the cap
    G={'2':["WW.","..W",".W.","W..","WWW"],'5':["WWW","W..","WW.","..W","WW."],'/':["..W","..W",".W.","W..","W.."],'8':["WWW","W.W","WWW","W.W","WWW"]}
    for n,ch in enumerate("25/8"): p(o,G[ch],106+n*4+(1 if ch=='8' else 0),8)
    return o
if __name__=='__main__': show([mo(0),mo(1),doug()],3,4).save('/tmp/plots/mo0.png')

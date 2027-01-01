# Sonny, Deacon, Ortiz, Sage, Clay and Linda. python3 cast5.py r (slow, sculpts them), then export5.py
from cast4 import *; import pickle,sys
RAMP.update({k:np.array([srgb(x) for x in v],np.uint8) for k,v in {
 'snskin':['4e2420','94503c','d08a60','f0b88a','ffdeb8'],'snhair':['20181c','4a3c3e','7c6a66','a8968c','d6c8ba'],'chk':['1a1020','4a2434','8a3c3c','c05c48','e88c64'],'vest':['5a1c0c','a83c0c','ee6a14','ff9430','ffc46c'],'shell':['3a0a14','7e1624','c42c34','ee5444','ff9078'],
 'dcskin':['4a3236','8c6460','c89c8c','eccab4','fff0de'],'dchair':['4a4454','8c849a','c4bccc','ece6ee','ffffff'],'cler':['0c0a12','1a1722','2c2836','464052','6c6478'],
 'ozskin':['42221c','7e4632','b87450','dca074','f8cca0'],'ozhair':['1a161c','3a343e','625a66','8e8692','c0bac2'],'ozcoat':['2e2018','5c4028','94703e','c49c5c','ecca8c'],
 'sgskin':['52302c','9c6450','d89c7c','f8cca6','ffe8ce'],'sghair':['3e1810','7a341a','b85c28','e08a40','ffbe74'],'robe':['1c3a44','3c6c74','78aaa8','b4dcd0','e8fff4'],'cryst':['1a3c5a','2c80a4','54c8dc','a0f4f4','f0ffff'],'bead':['3c1a24','702c3c','a84c54','d0786c','f0a88c'],
 'clskin':['52302a','a0604a','dc9a72','ffcaa0','ffe6c8'],'clhair':['2a160c','5a3214','94602a','c89048','f0c47c'],'knit':['5a4a4c','a08c84','d8c8b4','f6ecd8','fffcf0'],'stub':['4a2c26','8c5a46','b87e5e','d09a76','e0b48e'],'wooden':['3e1c0c','7c3c14','c46c24','eca044','ffd080'],
 'lnskin':['5a2628','a4504a','e08a70','ffb894','ffdcc0'],'lnhair':['4a2c10','8a5a1e','c89438','ecc668','fff0b0'],'house':['3a1434','7a2c5c','bc4c80','e880a4','ffbcc8'],'rolr':['0e3a3e','1e7074','40b0a8','84dcc8','d0fff0'],'pin':['4a240e','8a4c1e','c88440','eeb870','ffe4b0']}.items()})
SN=['snskin','snhair','chk','cream','gold','ink','sash','shell','tie','org2','vest']; DN=['dcskin','dchair','cler','cream','gold','ink','sash','metal','cig','org','vest']; ON=['ozskin','ozhair','ozcoat','cream','gold','ink','sash','metal','cig','org','org2']
SG=['sgskin','sghair','robe','cream','gold','ink','sash','metal','bead','org','cryst']; CN=['clskin','clhair','knit','cream','gold','ink','sash','metal','stub','org','wooden']; LD=['lnskin','lnhair','house','cream','gold','ink','sash','metal','pin','cig','rolr']
W5=((13,SN,1.735),(14,SN,1.72),(15,DN,1.735),(16,DN,1.745),(17,ON,1.70),(18,ON,1.70),(19,SG,1.72),(20,SG,1.74),(21,CN,1.745),(22,CN,1.75),(23,LD,1.70))
E_['i']=(54,150,148); E_['q']=(206,178,150)
F35={'P':["KK.","K.K","KK.","K..","K.."],'E':["KKK","K..","KK.","K..","KKK"],'W':["K...K","K...K","K.K.K","KK.KK","K...K"],'A':[".K.","K.K","KKK","K.K","K.K"],'I':["K","K","K","K","K"],'D':["KK.","K.K","K.K","K.K","KK."]}
def word(o,t,x,y,c='R'):
    for ch in t: p(o,[r.replace('K',c) for r in F35[ch]],x,y); x+=len(F35[ch][0])+1
def brow(o,x0,y0,x1,y1,c,t=2):
    for k in range(t): F2_line(o,x0,y0+k,x1,y1+k,c)
def sonny(b):
    o=R[14 if b else 13][0].copy(); c=RAMP['snhair'][1]
    if b:
        p(o,["K......K",".KKKKKK.",".k.k.k.."],102,40); p(o,["K.....K",".KKKKK.","..k.k.k"],121,41); brow(o,101,36,109,31,c); brow(o,121,32,128,36,c); word(o,"PEW",108,11); p(o,["L","L","l"],104,44); p(o,["kkkkkk"],114,66)
        return o
    p(o,["....kkkkk","..kKKKKKK","KKKWWPPWK",".KWWWPPWK","..KKKKKK.",".k.....k.","..kkkkk.."],97,35); p(o,["....kkkkk","..kKKKKKK","KKKWWPPWK",".KWWWPPWK","..KKKKKK.",".k.....k.","..kkkkk.."],115,35,True); brow(o,97,33,105,28,c); brow(o,115,28,124,33,c); word(o,"PEW",108,11); p(o,["kkkkkkk"],107,63); return o
def deacon(b):
    o=R[16 if b else 15][0].copy(); c=RAMP['dchair'][0]
    if b: p(o,["K......K",".KKKKKK.","..k.k.k."],98,43); p(o,["K.......K",".KKKKKKK.",".k.k.k..."],114,41); brow(o,98,38,105,35,c,1); brow(o,114,34,122,35,c,1); p(o,["..KKKK..",".KRRRRK.",".KRTTRK.","..KKKK..","...kk..."],104,61); return o
    p(o,["..kkkkk..","KKKKKKKKK",".KWWPPPK.","..KKKKK..",".k.....k."],103,39); p(o,["..kkkk..","KKKKKKKK",".KWPPPK.","..KKKK..",".k....k."],120,39); brow(o,103,35,111,35,c,1); brow(o,120,35,127,35,c,1); p(o,["K...........K",".KKKKKKKKKKK.","...kkkkkkk..."],107,61); return o
def ortiz(b):
    o=R[18 if b else 17][0].copy(); c=RAMP['ozhair'][0]; s=RAMP['ozskin'][1]; g=1 if b else 0
    e=["kkkkkkkkkk","KKKKKKKKKK",".KWWPPPWK.","..KKKKKK..","k........k",".kkkkkkkk."]; p(o,e,99+g,39); p(o,e,115+2*g,39); brow(o,99+g,35,109+g,34,c); brow(o,115+2*g,30,125+2*g,33,c)
    for x0,y0,x1,y1 in((104,57,102,62),(121,57,123,62),(127,40,129,42)): F2_line(o,x0+g,y0,x1+g,y1,s)
    if b: p(o,[".KKKKKKKKKK.","KWWWWWWWWWWK",".KRRTTTTRRK.","..KKKKKKKK.."],107,60)
    else:
        p(o,["KKKKKKKKKKK..","..........KK.","...kkkkkk...."],106,61); word(o,"PAID",158,53); r=np.random.RandomState(3)
        for y in range(61,75,4): w=r.randint(4,10); o[y,159:159+w,:3]=(150,130,120); o[y,169:172,:3]=(90,70,70)
    return o
def sage(b):
    o=R[20 if b else 19][0].copy(); c=RAMP['sghair'][1]
    if b: p(o,["K......K",".KKKKKK.","K.k..k.K"],104,43); p(o,["K.....K",".KKKKK.","K.k.k.K"],121,43); brow(o,104,38,111,36,c,1); brow(o,121,36,127,38,c,1); p(o,["K.......K",".KRRRRRK.","..TTTTT.."],111,64); return o
    p(o,["KKKKKKK..","KWiPiWKK.",".KWiPiWK.","..kkkkk.."],101,39); p(o,["..KKKKKKK",".KKWiPiWK",".KWiPiWK.","..kkkkk.."],117,39); brow(o,101,34,108,32,c,1); brow(o,118,32,126,34,c,1); p(o,["K.........K","RKKKKKKKKKR",".RWWWWWWWR.","..RRRRRRR.."],105,60); return o
def clay(b):
    o=R[22 if b else 21][0].copy(); c=RAMP['clhair'][1]
    if b:
        p(o,[".KKKKKK.","KWWWWWWK","KWWPPWWK","KWWPPWWK","KWWWWWWK",".KKKKKK.","..kkkk.."],100,36); p(o,[".KKKKKK.","KWWWWWWK","KWWPPWWK","KWWPPWWK","KWWWWWWK",".KKKKKK.","..kkkk.."],117,36); brow(o,100,31,107,28,c); brow(o,117,28,125,31,c); p(o,["KKKKKKKKKKKKKKKK","KHHkHHkHHkHHkHHK","KkkkkkkkkkkkkkkK","KHHkHHkHHkHHkHHK",".KKKKKKKKKKKKKK."],104,57)
        for x,y in((96,52),(134,33),(137,40)): o[y:y+3,x:x+2,:3]=(190,226,240); o[y:y+3,x:x+2,3]=255
        return o
    e=[".KKKKKKKK.","KWWWPPHWWK",".KWWPPPWK.","..kkkkkk.."]; p(o,e,101,40); p(o,["KKKKKKKK.","KWPPHWWWK",".WPPPWWK.","..kkkkk.."],119,40); brow(o,101,36,110,33,c); brow(o,119,33,127,35,c); p(o,["KK...............KK",".KKKKKKKKKKKKKKKKK.","..KHHqHHqHHqHHqHK..","..KHHqHHqHHqHHqHK..","...KHqHHqHHqHHqK...","....KKKKKKKKKKK...."],106,56); return o
def linda():
    o=R[23][0].copy(); c=RAMP['lnhair'][0]; p(o,["KKKK.......",".KWKKKKK...",".KWWWPPKKK.","..KWWPPWWK.","...KKKKKK..","..k.....k.."],95,43); p(o,["KKKK.......",".KWKKKKK...",".KWWWPPKKK.","..KWWPPWWK.","...KKKKKK..","..k.....k.."],117,43,True); brow(o,94,38,106,44,c,3); brow(o,117,44,129,38,c,3); F2_line(o,109,41,110,46,RAMP['lnskin'][1]); F2_line(o,113,41,113,46,RAMP['lnskin'][1]); p(o,[".KKKKKKKKKKKKKKKKK.","KWWWWWWWWWWWWWWWWWK","KRRRRRRRRRRRRRRRRRK",".KRRTTTTTTTTTTTRRK.","..KKKKKKKKKKKKKKK.."],103,62); p(o,["DD","DD"],99,59); return o
ALL5=dict(sonny_a=lambda:sonny(0),sonny_b=lambda:sonny(1),deacon_a=lambda:deacon(0),deacon_b=lambda:deacon(1),ortiz_a=lambda:ortiz(0),ortiz_b=lambda:ortiz(1),sage_a=lambda:sage(0),sage_b=lambda:sage(1),clay_a=lambda:clay(0),clay_b=lambda:clay(1),linda=linda)
if __name__=='__main__':
    if 'r' in sys.argv: R={w:base(w,n,t) for w,n,t in W5}; pickle.dump(R,open('cast5.pkl','wb'))
    else: R=pickle.load(open('cast5.pkl','rb'))
    L=[f() for f in ALL5.values()]; show(L+[L[0]],4,3).save('/tmp/plots/c5.png')

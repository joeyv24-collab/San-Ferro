# Auntie Mo and Doug: same clay, same light as Richie, their own colours
from rich import *; import rich, face2 as F2
from cast import F2_line
W_,H_=230,130
RAMP.update({k:np.array([srgb(x) for x in v],np.uint8) for k,v in {
 'mskin':['4e2420','8e4c3a','c68056','eab284','ffdcb0'],'dskin':['5a2a2c','a05a4c','e09a78','ffc8a0','ffe6c8'],'silver':['2c2440','56506e','8e8aa8','c8c6d8','f8f6ff'],'brn':['1e0e12','3c1c1a','64321e','8e5028','c07e40'],
 'plm':['2a1040','4c2068','763a92','a45cb6','d694d8'],'apr':['4a0c18','8a1a24','c42e2c','ee5a38','ff9660'],'jade':['06281e','0e4c36','1c7e56','42b47c','9ce8b0'],'tea':['0a2430','124450','1e6e78','36a09a','84d8bc'],'org2':['5a1c10','a83c10','ee6a1c','ffa040','ffd890']}.items()})
def render(who,names,**k):   # rich.sculpt, but hair gets proper light on it and the colours are ours
    old=rich.RM[:]; rich.RM[:]=names; o,M,i,Z,P,S,d=sculpt(who,0,W_,H_,195,k.get('top',1.72),hair=True); rich.RM[:]=old; return o,M,i,Z,P,S,d
MO=['mskin','silver','plm','cream','gold','ink','apr','metal','cig','org2','jade']; DG=['dskin','brn','tea','cream','gold','ink','cream','metal','cig','org2','org2']
E_=dict(K=F2.INK,W=(255,250,240),P=(36,18,24),k=(142,76,58),G=(255,206,72),g=(196,120,30),L=(214,232,236),l=(168,196,212),R=(150,28,40),T=(230,96,100),H=(255,255,255),b=(238,140,110),D=(60,26,40),O=(238,106,28),o=(168,60,16),c=(255,240,214))
def p(o,rows,x,y,f=False): F2.put(o,rows,x,y,E_,f)
if __name__=='__main__':
    import pickle; pickle.dump([render(w,n) for w,n in((3,MO),(4,MO),(5,DG))],open('cast2.pkl','wb'))

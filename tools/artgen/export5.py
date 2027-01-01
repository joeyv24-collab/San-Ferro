# the fourth lot, for chapters two and three: python3 cast5.py r (slow, sculpts them), then this
import sys; import bg4, cast5, cast, pickle, numpy as np; from PIL import Image
cast5.R=pickle.load(open('cast5.pkl','rb')); O='/home/claude/san-ferro/tools/art/'
def sv(n,a): Image.fromarray(a).save(O+n+'.png')
for n,f in cast5.ALL5.items(): a=f()[:128].copy(); a[a[...,3]==0]=0; sv(n,a); print(n,a.shape)
for n,f in bg4.R4.items(): sv(n,f()[:104])
# Richie, with a mop. He's never held one before and it shows
a=np.array(Image.open(O+'richie_a.png').convert('RGBA')); b=np.zeros_like(a); INK=(20,8,20)
def ln(x0,y0,x1,y1,c,w):
    n=int(max(abs(x1-x0),abs(y1-y0))); 
    for i in range(n+1):
        x=int(round(x0+(x1-x0)*i/n)); y=int(round(y0+(y1-y0)*i/n))
        if 0<=y<b.shape[0]: b[y,max(0,x):x+w,:3]=c; b[y,max(0,x):x+w,3]=255
ln(31,127,44,18,INK,6); ln(32,127,45,18,(184,116,54),4); ln(32,127,45,18,(232,170,92),1)
r=np.random.RandomState(4)
for k in range(15):
    t=k/14; x0=36+t*20; x1=28+t*36+r.randint(-2,3); y1=34+r.randint(0,9)
    ln(x0,10,x1,y1,INK,4); ln(x0+1,10,x1+1,y1-1,((236,232,222),(206,200,196),(250,248,240))[k%3],2)
ln(35,9,57,9,INK,3); ln(36,10,56,10,(226,64,52),3); ln(36,11,56,11,(226,64,52),3); ln(36,12,56,12,(150,30,40),3)
m=a[...,3]>0; b[m]=a[m]; sv('richie_c',b)

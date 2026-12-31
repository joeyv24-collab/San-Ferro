# the third lot: python3 cast4.py r (slow, sculpts them), then this
import bg3, cast4, cat4, pickle, numpy as np; from PIL import Image
cast4.R=pickle.load(open('cast4.pkl','rb')); O='/home/claude/san-ferro/tools/art/'
def sv(n,a): Image.fromarray(a).save(O+n+'.png')
for n,a in (('gran',cast4.gran()),('lionel_a',cast4.lionel(0)),('lionel_b',cast4.lionel(1)),('barry',cast4.barry()),('groom',cast4.groom()),('val',cast4.val(12)),('valshoe',cast4.val(11)),
            ('kirby_a',cat4.cat(yaw=-.45,pitch=-.05,ppu=118,at=(.05,.74))),('kirby_b',cat4.cat(yaw=.15,pitch=.05,ppu=150,at=(.0,.86)))): a=a[:128].copy(); a[a[...,3]==0]=0; sv(n,a); print(n,a.shape)
for n,f in bg3.R3.items(): sv(n,f())
a=cat4.cat(yaw=.15,pitch=.05,ppu=150,at=(.0,.86)).copy(); H=[(120,40,24),(214,74,24),(255,98,36),(255,160,90)]
xs=lambda y:[x for x in range(128) if a[y,x,3]>0]
for y in range(103,109):   # Lionel's partner's harness, on its new owner
    r=xs(y)
    if r:
        for x in range(r[0]+1,r[-1]): a[y,x,:3]=H[0] if y in(103,108) else H[3] if y==104 else H[2] if x<(r[0]+r[-1])*.6 else H[1]
for y in range(94,104):
    c=int(np.mean(xs(y)))+1
    for x in range(c-3,c+4): a[y,x,:3]=H[0] if x in(c-3,c+3) else H[3] if x==c-2 else H[2]
c=int(np.mean(xs(105)))+1
for y in range(101,111):
    for x in range(c-5,c+6):
        d=((x-c)**2+(y-105.5)**2)**.5
        if 3.2<=d<=4.9 and y<112: a[y,x,:3]=(255,220,90) if d<4.3 else (120,70,20)
a[a[...,3]==0]=0; sv('kirby_c',a)

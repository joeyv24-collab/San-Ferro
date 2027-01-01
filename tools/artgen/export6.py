# the sixth lot: python3 cast6.py r (slow, sculpts them), then this
import bg6, cast6, pickle, numpy as np; from PIL import Image
O='/home/claude/san-ferro/tools/art/'
def sv(n,a): Image.fromarray(a).save(O+n+'.png')
for n,a in cast6.made(pickle.load(open('cast6.pkl','rb'))).items(): a=a[:128].copy(); a[a[...,3]==0]=0; sv(n,a); print(n,a.shape)
for n,f in bg6.R6.items(): sv(n,f()[:104])

import pickle, bg, numpy as np; from PIL import Image
bg.FONT='/usr/share/fonts/opentype/inter/InterDisplay-BlackItalic.otf'; O='/home/claude/san-ferro/tools/art/'
def sv(n,a): Image.fromarray(a).save(O+n+'.png')
D=pickle.load(open('/tmp/pix/cast.pkl','rb'))
for n,a in D.items():
    a=a[:128].copy(); a[a[...,3]==0]=0; sv(n,a); print(n,a.shape)
for n,f in bg.ALL.items(): sv(n,f())
sv('alarm',bg.bar(True))
for n,f in(('boothfront',bg.boothfront),('barfront',bg.barfront)): im,a=f(); q=np.zeros((104,256,4),np.uint8); q[a,:3]=im[a]; q[a,3]=255; sv(n[:11],q)
sv('flamingo',bg.flamingo()); t=bg.title(); sv('title',t); sv('burst0',bg.burst(1)); sv('burst1',bg.burst(2)); sv('burst2',bg.burst(3))

# the second lot of drawings: python3 cast2.py (slow, sculpts them), then this
import bg, bg2, cast3, numpy as np; from PIL import Image
O='/home/claude/san-ferro/tools/art/'
def sv(n,a): Image.fromarray(a).save(O+n+'.png')
for n,a in(('mo_a',cast3.mo(0)),('mo_b',cast3.mo(1)),('doug',cast3.doug())): a=a[:128].copy(); a[a[...,3]==0]=0; sv(n,a)
for n,a in(('kitchen',bg2.kitchen()),('store',bg2.store()),('pier',bg2.pier()),('homeli_a',bg2.homeli('$1,100,000','214 WATCHING')),('homeli_b',bg2.homeli('$1,200,000','215 WATCHING')),('carton',bg2.carton())): sv(n,a)

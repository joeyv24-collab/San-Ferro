# Nyx and Neato with other things on their minds, and the hat. python3 cast6.py r (slow, sculpts them), then export6.py
import sys,pickle; from cast import *
INK_=(20,10,24)
def ell(o,cx,cy,rx,ry,cols,lit=(-.5,-.7),ink=True,only=None):
    yy,xx=np.mgrid[0:o.shape[0],0:o.shape[1]]; dx,dy=(xx-cx)/rx,(yy-cy)/ry; d=dx*dx+dy*dy; B=np.tile(np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.,(o.shape[0]//4+1,o.shape[1]//4+1))[:o.shape[0],:o.shape[1]]
    if ink: q=((xx-cx)/(rx+1.4))**2+((yy-cy)/(ry+1.4))**2<=1; q=q if only is None else q&only; o[q]=INK_+(255,)
    q=d<=1; q=q if only is None else q&only; l=np.clip(2.2+1.9*(dx*lit[0]+dy*lit[1])+B*.9-.45,0,len(cols)-1).round().astype(int); c=np.array(cols)[l]; o[q,:3]=c[q]; o[q,3]=255
def pol(o,pts,cols,k=2.0,slope=(0,0),ink=True):
    from PIL import Image,ImageDraw
    h,w=o.shape[:2]; im=Image.new('1',(w,h)); d=ImageDraw.Draw(im); d.polygon(pts,fill=1); q=np.array(im)
    if ink: im2=Image.new('1',(w,h)); d2=ImageDraw.Draw(im2); [d2.polygon([(x+a,y+b) for x,y in pts],fill=1) for a in(-1,0,1) for b in(-1,0,1)]; o[np.array(im2)]=INK_+(255,)
    yy,xx=np.mgrid[0:h,0:w]; cx=sum(p[0] for p in pts)/len(pts); cy=sum(p[1] for p in pts)/len(pts); B=np.tile(np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.,(h//4+1,w//4+1))[:h,:w]
    l=np.clip(k+(xx-cx)*slope[0]+(yy-cy)*slope[1]+B*.9-.45,0,len(cols)-1).round().astype(int); c=np.array(cols)[l]; o[q,:3]=c[q]; o[q,3]=255
rgb=lambda s:[tuple(int(x[i:i+2],16) for i in(0,2,4)) for x in s.split()]
PUR=rgb('241034 46205e 6e3490 9a52bc c884e0'); FUR=rgb('6c5a7c a08cac ccb8d0 eee2f0 ffffff'); GLD=rgb('7a4210 c27a18 f0b428 ffe070 fff6c0'); PNK=rgb('7e1c4e ba346a ec5c84 ff94a0 ffccc8')
def boss(a,big=False):   # the hat, the coat, the chain. Same face
    o=np.zeros((a.shape[0]+0,a.shape[1],4),np.uint8); o[:]=a; cx=86
    # fur on the shoulders, white, and quite a lot of it
    r=np.random.RandomState(7); h,w=o.shape[:2]; yy,xx=np.mgrid[0:h,0:w]; q=np.zeros((h,w),bool); f=np.zeros((h,w))
    for sx in(-1,1):
        L=[(cx+sx*(13+t*40),73+t*t*58,11.5-1.5*t) for t in np.linspace(0,1,14)]+[(cx+sx*(15+t*5),78+t*54,10) for t in np.linspace(0,1,10)]
        for x,y,R in L: q|=((xx-x)/R)**2+((yy-y)/R)**2<=1
        for _ in range(150):   # tufts: short strokes, falling away from the neck
            x,y,R=L[r.randint(len(L))]; an=r.rand()*6.28; x0,y0=x+np.cos(an)*R*.95,y+np.sin(an)*R*.95; n=r.randint(3,7)
            for k in range(n): X,Y=int(x0+sx*k*.45),int(y0+k*.8); (0<=X<w and 0<=Y<h) and q.__setitem__((Y,X),True)
    e=q.copy(); e[1:]|=q[:-1]; e[:-1]|=q[1:]; e[:,1:]|=q[:,:-1]; e[:,:-1]|=q[:,1:]; o[e]=INK_+(255,)
    B=np.tile(np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.,(h//4+1,w//4+1))[:h,:w]; d=np.abs(xx-cx); f=3.5-(yy-70)*.022-np.abs(d-30)*.012-np.where(d<17,.9,0)
    for _ in range(330):
        X,Y=r.randint(0,w),r.randint(60,h); sx=1 if X>cx else -1; v=r.choice([-1.3,-.9,.8])
        for k in range(r.randint(3,8)): a_,b_=int(X+sx*k*.4),Y+k; (0<=a_<w and 0<=b_<h) and f.__setitem__((b_,a_),f[b_,a_]+v)
    l=np.clip(np.floor(f+B*.9),0,4).astype(int); o[q,:3]=np.array(FUR)[l][q]
    # the chain
    for k in range(25): t=k/24; x=cx-17+34*t; y=72+15*np.sin(np.pi*t); o[int(y)-1:int(y)+2,int(x)-1:int(x)+2]=INK_+(255,)
    for k in range(25): t=k/24; x=cx-17+34*t; y=72+15*np.sin(np.pi*t); o[int(y),int(x),:3]=GLD[3 if k%3 else 1]
    pol(o,[(cx-5,86),(cx+5,86),(cx+6,92),(cx,99),(cx-6,92)],GLD,2.4,(-.15,-.1)); o[90:95,cx-1:cx+1,:3]=GLD[0]
    return o
def hat(o,cx=86,y=17):   # Big Teddy's. It's not too big
    ell(o,cx,y+3,40,7.5,PUR,(-.3,-.6)); ell(o,cx+1,y+5,31,4.2,PUR[:2]+PUR[:1],(0,0),False)
    pol(o,[(cx-23,y+2),(cx-21,y-9),(cx-15,y-16),(cx-6,y-14),(cx,y-11),(cx+7,y-15),(cx+15,y-16),(cx+20,y-8),(cx+23,y+2),(cx+12,y+5),(cx-12,y+5)],PUR,2.3,(-.06,-.06)); pol(o,[(cx-6,y-14),(cx,y-11),(cx+7,y-15),(cx+3,y-5),(cx-2,y-4)],PUR,.8,(0,0),False)
    pol(o,[(cx-23,y-3),(cx-12,y),(cx+12,y),(cx+23,y-3),(cx+23,y+3),(cx+12,y+6),(cx-12,y+6),(cx-23,y+3)],rgb('a06a1c e0a030 f8c850 ffe084'),1.7,(-.03,0),False)
    r=np.random.RandomState(3)
    for x in range(cx-21,cx+22,5): yy=y+(0 if abs(x-cx)>13 else 2)+r.randint(0,3); o[yy:yy+2,x:x+3,:3]=(60,30,20); o[yy,x+1,:3]=(206,120,40)
    for k in range(22): t=k/21; x=cx+19+t*19; yy=y-1-t*25+9*t*t; w=4.6*np.sin(np.pi*min(1,t*1.02+.1)); [o.__setitem__((int(yy+q*.6),int(x+q*.5)),PNK[3 if abs(q)<1.5 else 2 if k%4 else 1]+(255,)) for q in np.arange(-w,w+.5,.5) if 0<=int(yy+q*.6)<o.shape[0]]
    for k in range(22): t=k/21; x=int(cx+19+t*19); yy=int(y-1-t*25+9*t*t); 
    return o
def lift(a,n): o=np.zeros_like(a); o[n:]=a[:-n]; return o   # room for a hat
def made(D):
    O=dict(nyx_c=D['nyx_c'],nyx_d=D['nyx_d'],neato_c=D['neato_c'],neato_d=D['neato_d']); O['boss']=hat(lift(boss(D['neato_e']),16),86,26); return O
if __name__=='__main__':
    if 'r' in sys.argv:
        D=dict(nyx_c=girl(1,'Cross',1.2,0.3,'half','sad','flat',over=0)[0],nyx_d=girl(1,'Idle',1.2,0.3,'open','up','smile',over=0)[0],neato_c=girl(0,'Cross',1.2,-0.16,'half','calm','smile',even=True,sR=3,sL=-1,nose=(86,47))[0],neato_d=girl(0,'Idle',1.2,0.25,'open','sad','flat')[0],neato_e=girl(0,'Primp',1.0,-0.16,'half','calm','smirk')[0]); pickle.dump(D,open('cast6.pkl','wb'))
    D=pickle.load(open('cast6.pkl','rb')); L=list(made(D).values()); show(L+[L[0]],3,4).save('/tmp/plots/c6.png')

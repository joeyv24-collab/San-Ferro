"""What each station plays between tunes, three or four seconds of it, so you know where you are without anybody having to talk."""
from radio import *
from st23 import riser
from st6 import P
def air(g,a,b,lo,hi,seed=1,shape=1.):   # a burst of air between two beats
    x=np.zeros((2,g.N),F4); s=int(g.sec(a)*SR); n=int((g.sec(b)-g.sec(a))*SR); r=np.random.default_rng(seed); u=np.arange(n)/n; x[:,s:s+n]=r.standard_normal((2,n))*np.minimum(1,u*40)*(1-u)**shape; return flt(x,[('hp24',lo),('lp24',hi)])
def rooms(g,t=1.2,hf=.45,seed=90): g.mix+=conv(g.send('rev'),reverb_ir(t,hf,.02,6500,250,seed))
def fogbell():   # LOW VISIBILITY: a bell buoy, and whatever it's warning you about
    g=Song('ident0',60,1,'D minor'); b=g.part('bell'); b.play([[0,1.2,nn('F5'),.9],[.9,1.2,nn('F5'),.55],[1.55,1.,nn('E5'),.7]],'bell',hum=0).out(-20,rev=-5)
    h=g.part('horn'); h.play([[1.1,1.9,[nn('D2'),nn('A2')],1.]],'brass',cut=420,fenv=1.1,a=.16,r=.4,uni=3,penv=0).fx(sat,2.4).eq(('hp',60),('lp',2200)).out(-16,rev=-9); w=g.part('sea',False); w.b=air(g,0,3.6,300,2600,3,.6); w.out(-32); rooms(g,2.2,.35); return g.master([],4,.9,-17)
def sideshow():   # SLAP TAX: a whistle, somebody's tires, and the bottom falling out
    g=Song('ident1',75,1,'F minor'); w=g.part('pea',False); w.hits('x.x.X...........','whistle',0,1,1,0,d=.2).out(-21,rev=-12)
    t=g.part('tires',False); n=g.N; T_=np.arange(n)/SR; e=np.clip((T_-.75)/.08,0,1)*np.clip((2.35-T_)/.35,0,1); f=1250+260*np.sin(2*np.pi*1.7*T_)+90*np.sin(2*np.pi*11*T_); ph=2*np.pi*np.cumsum(f)/SR; r=np.random.default_rng(4); y=(np.tanh(2.5*np.sin(ph+.9*np.sin(ph*.503)))+.5*np.sin(ph*1.49))*(.6+.4*np.sin(2*np.pi*37*T_))+r.standard_normal(n)*.5; t.b=flt(np.array([y*e,np.roll(y,90)*e],F4),[('hp',700),('pk',1400,5,2),('lp',5200)]); t.out(-20,rev=-10)
    b=g.part('boom'); b.play([[1.6,1.9,nn('F1'),1.,nn('F2')]],'boom',glide=.35,gate=1).fx(sat,2.4).fx(harm,1.,6,220,1800).out(-15); s=g.part('scratch',False); s.hits('............x.xX','scratch',0,1,1,-.2).out(-20); rooms(g); return g.master([('ls',80,2)],4,1.2,-17)
def crack():   # HILLTOP HARNESS: pew, pew, and a whip
    g=Song('ident2',90,1,'A minor'); z=g.part('zap'); z.play([[0,.45,nn('A4'),.9,nn('A7')],[.5,.45,nn('A4'),.75,nn('A7')]],'super',glide=.28,hum=0,gate=1).fx(phaser,.8,600,4000,.5,1).out(-19,rev=-10,dly=-9)
    w=g.part('whip',False); w.b=riser(g,.30,.44,3,900,13000)*1.2; w.hits('.......X........','snap',0,1,3).hits('.......X........','clap',0,1,1.2).eq(('hp',600),('pk',2600,5,.8)).out(-15,rev=-7); d=g.part('kit',False); d.hits('..........X.X...','clap',0,1,1).hits('............X...','crash',0,1,.5).out(-17,rev=-12); g.mix+=echo(g.send('dly'),g.sec(.5),g.sec(.25),.4,4500,500); rooms(g,1.6); return g.master([],4,1.,-17)
def plugin():   # BLOWN CONE: in goes the lead, up comes the squeal, four on the sticks
    g=Song('ident3',100,1.5,'E minor') if 0 else Song('ident3',100,2,'E minor'); n=g.N; T_=np.arange(n)/SR; h=g.part('hum',False); e=np.clip((T_-.12)/.02,0,1)*np.clip((4.4-T_)/.1,0,1); y=sum(np.sin(2*np.pi*60*k*T_+k)*a for k,a in((1,.5),(2,1),(3,.5),(4,.5),(6,.35),(9,.25)))*e; h.b=flt(np.array([y,y],F4),[('hp',50),('lp',2200)]); h.hits('..XX............................'.replace('XX','x-'),'rim',0,2,1.5).out(-30)
    f=g.part('squeal'); f.play([[.7,2.2,nn('E5'),.8,nn('E4')]],'dist',t60=14,glide=.9,vibd=14,gate=1); y=amp(f.b[0]+f.b[1],26,.3,(),3); ev=np.clip((T_-.5)/1.3,0,1)**2*np.clip((1.95-T_)/.05,0,1); f.b=conv(np.array([y*ev,y*ev],F4),cab_ir('brit',3)); f.out(-20)
    c=g.part('sticks',False); c.hits('............X.X.X.X.'+'.'*12,'clave',0,2,1,f=1900).hits('............X.X.X.X.'+'.'*12,'rim',0,2,.6).out(-19,room=-8)
    a=g.part('gtr'); a.play([[5,.9,[nn('E2'),nn('B2'),nn('E3')],1.],[6,.35,[nn('G2'),nn('D3'),nn('G3')],1.]],'dist',strum=.006); y=amp(a.b[0]+a.b[1],18,.3); a.b=conv(np.array([y,y],F4),cab_ir('brit',6)); d=g.part('kit',False); d.hits('....................X...X.......','snare',0,2,1,f=190).hits('....................X...........','crash',0,2,.6).hits('....................X...X.......','kick',0,2,1).out(-15,room=-9); a.out(-15,room=-12); g.mix+=conv(g.send('room'),reverb_ir(.6,.55,.006,9000,170,91,'plate',.6)); return g.master([('hp',60)],4,1.3,-17)
def hopping():   # THREE WHEEL: the pumps, three bounces, and the horn he's so proud of
    g=Song('ident4',88,1.5,'F major') if 0 else Song('ident4',100,2,'F major'); a=g.part('pssh',False)
    for i,(p,q) in enumerate(((0,.35),(.75,1.1),(1.5,1.85))): a.b+=air(g,p,q,1800,9000,10+i,1.5)
    a.out(-20,rev=-14); m=g.part('pump'); m.play([[p,.34,nn('D4'),.8,nn('D3')] for p in(0,.75,1.5)],'pluck',glide=.2,cut=2600,s=.9,d=2,hum=0,res=.5).eq(('hp',300)).out(-26)
    d=g.part('thud',False); d.hits('..x-..x-..X--...................'.replace('-','.'),'kick',0,2,1,d=.24,f=62,top=110).hits('...o...o...oo...................','tamb',0,2,.5).hits('...x...x...x....................','rim',0,2,.6).out(-16,room=-12)
    h=g.part('horns'); L='r:2.5 C5:.25 C5:.25 A4:.5 C5:.5 | F5:1.25 r:2.75'; 
    for tr in(0,-5): h.play(mel(L),'brass',tr=tr,uni=2,cut=2600,fenv=1,a=.008,r=.05,gate=.9,hum=0,vibd=0,penv=0)
    h.fx(sat,2.4).eq(('hp',350),('pk',1500,5,.9),('lp',6000)).out(-16,rev=-12); g.mix+=conv(g.send('room'),reverb_ir(.4,.5,.004,8000,200,92)); rooms(g,1.1); return g.master([('ls',90,1.5)],4,1.1,-17)
def unlock():   # NO HEADLIGHTS: somebody else's car unlocking, somebody else's engine, and everybody looking for it
    g=Song('ident5',60,1,'D minor'); b=g.part('beep'); b.play([[0,.07,nn('D6'),.9],[.14,.07,nn('D6'),.9]],'beep',hum=0,velh=0,gate=1).out(-22,rev=-12)
    e=g.part('engine'); e.play([[.55,.55,nn('D2'),.9,nn('D1')],[1.15,1.5,nn('A2'),1.,nn('F1')]],'reese',glide=.35,cut=900,fenv=1.5,gate=1).fx(sat,4,.3).eq(('hp',45),('pk',700,4,.8)).out(-16)
    s=g.part('siren'); ev=[[1.3+i*.3,.32,nn('A4') if i%2==0 else nn('D5'),.35+.08*i]+([nn('D5') if i%2==0 else nn('A4')] if i else []) for i in range(7)]; s.play(ev,'super',glide=.14,hum=0,gate=1).eq(('hp',500),('lp',2600)).out(-23,rev=-5); z=g.part('sweep',False); z.b=riser(g,.28,.72,5,400,7000); z.out(-24,rev=-10); rooms(g,2.4); return g.master([],4,1.3,-17)
from st7 import rentcontrol,slowlane
IDENTS=[fogbell,sideshow,crack,plugin,hopping,unlock,rentcontrol,slowlane]
if __name__=='__main__':
    for i,f in enumerate(IDENTS):
        g=f(); g.write(f'../work/ident{i}.wav'); x=g.final; m=np.abs(x).max(0); k=np.array([20*np.log10(np.sqrt((x[:,j:j+1600]**2).mean())+1e-6) for j in range(0,x.shape[1]-1600,3200)]); print(i,g.title,f'{x.shape[1]/32000:.2f}s lufs {g.lufs:.1f} peak {20*np.log10(m.max()):.1f}',' '.join(f'{v:.0f}' for v in k))

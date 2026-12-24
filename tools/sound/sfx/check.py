import sys,os;sys.path.insert(0,os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import measure as m,numpy as np,json
x=m.load('alarm_bell_1');print('bell len',len(x),'seam step',abs(x[0]-x[-1]),'typical step p99',np.percentile(abs(np.diff(x)),99), 'curv',abs((x[1]-x[0])-(x[0]-x[-1])),np.percentile(abs(np.diff(x,2)),99))
r=np.random.default_rng(1);y=np.zeros(32000*2)
for k in range(20):
    a=m.load('smg_%d'%r.integers(1,4));i=int(k*32000/11);y[i:i+len(a)]+=a[:len(y)-i]
e=10*np.log10(np.convolve(y**2,np.ones(160)/160,'same')+1e-9)[3000:50000];P=2909
fold=e[:len(e)//P*P].reshape(-1,P).mean(0);print('smg burst: swing between rounds %.1f dB, peak of sum %.2f'%(fold.max()-fold.min(),abs(y).max()))
M=json.load(open(m.O+'manifest.json'));import glob,os
print(len(M),len(glob.glob(m.O+'*.wav')),sum(os.path.getsize(f) for f in glob.glob(m.O+'*.wav'))/1e6,'MB')
need='pistol:3 smg:3 shotgun:2 pistol_far:2 shotgun_far:1 gun_empty:1 bullet_hit:3 bullet_metal:3 bullet_glass:1 casing:2 lock_target:1 bullseye:1 punch:4 punch_big:3 whoosh:3 counter:1 body_fall:2 clothesline:1 explosion:2 explosion_far:1 crash_light:3 crash_heavy:3 glass_smash:2 prop_break:3 thing_hit:1 door_open:1 door_close:2 car_start:2 handbrake:1 trunk:1 horn_1:1 horn_2:1 horn_3:1 car_alarm_chirp:1 nitro_on:1 blowoff:1 gear:2 step_hard:4 step_soft:4 step_wood:2 roll:1 jump_land:1 cash:2 coins:1 pickup:1 item_get:1 buy:1 bag_drop:1 bag_lift:1 phone_buzz:1 phone_send:1 camera_shutter:1 spray:1 keys:1 drill_bite:1 safe_click:1 safe_open:1 alarm_bell:1 ui_move:1 ui_accept:1 ui_back:1 ui_deny:1 ui_tab:1 ui_open:1 ui_close:1 wheel_open:1 wheel_tick:1 map_lock:1 waypoint_set:1 popup:1 arrived:1 win_small:1 win_mid:1 jackpot:1 mission_pass:1 wasted:1 busted:1 star_up:1 stars_gone:1 district:1'
g={}
for e in M: g[e['group']]=g.get(e['group'],0)+1
w=dict((a.split(':')[0],int(a.split(':')[1])) for a in need.split());print('missing/different',{k:(v,g.get(k)) for k,v in w.items() if g.get(k)!=v},set(g)-set(w))
def f0(n,t0,t1):
    x=m.load(n)[int(t0*32000):int(t1*32000)];x=x*np.hanning(len(x));S=abs(np.fft.rfft(x,1<<18));f=np.fft.rfftfreq(1<<18,1/32000);return f[S.argmax()]
for n,a,b,h in (('ui_accept_1',.09,.3,1046.5),('ui_back_1',.09,.25,523.25),('ui_tab_1',.03,.15,932.3),('waypoint_set_1',.2,.4,1046.5),('phone_buzz_1',.6,.8,1864.7),('horn_1',.1,.4,440)): v=f0(n,a,b);print(n,'%.1f Hz want %.1f, %+.0f cents'%(v,h,1200*np.log2(v/h)))

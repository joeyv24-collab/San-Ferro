# swords, bats, bread, saws and the bigger guns. usage: gen_arms.py outdir   (then addsnd.py assets/snd.bin outdir)
import numpy as np, sys, json, wave
from scipy.signal import butter, sosfilt, sosfiltfilt
SR = 32000; r = np.random.default_rng(11); made = []
T = lambda s: np.arange(int(s * SR)) / SR
def f(x, lo=None, hi=None, o=2):
    if lo and hi: return sosfilt(butter(o, [lo/(SR/2), hi/(SR/2)], 'band', output='sos'), x)
    return sosfilt(butter(o, (lo or hi)/(SR/2), 'high' if lo else 'low', output='sos'), x)
N = lambda t: r.standard_normal(len(t))
def out(n, x, pk, loop=False):
    x = x / np.abs(x).max() * pk
    if not loop: k = int(.01*SR); x[-k:] *= np.linspace(1, 0, k)
    w = wave.open(f'{sys.argv[1]}/{n}.wav', 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); made.append(dict(name=n, file=n+'.wav', loop=loop))
def sweep(t, f0, f1, p=1.0):   # phase of a tone sliding from f0 to f1
    return 2*np.pi*np.cumsum(f0 + (f1-f0)*(t/t[-1])**p)/SR
def ring(t, fs, dec, amp=None): return sum((1 if amp is None else amp[i])*np.sin(2*np.pi*q*t + i*1.3)*np.exp(-t/(dec*(1 - .07*i))) for i, q in enumerate(fs))
def moving(t, c0, c1, c2, width=.5):   # noise through a band whose middle goes up and back down: air over an edge
    n = N(t); y = np.zeros_like(t); K = 14; e = np.interp(np.linspace(0, 1, len(t)), [0, .45, 1], [c0, c1, c2])
    for i in range(K):
        c = 500*(9000/500)**(i/(K-1)); w = np.exp(-(np.log(e/c)/width)**2); y += f(n, c*.8, min(c*1.25, 15000), 1)*w
    return y
# a blade going by, and what it does
for i, (d, hi) in enumerate(((.20, 5200), (.22, 4300), (.27, 5900))):
    t = T(d); e = np.sin(np.pi*np.minimum(1, t/d))**2.2; x = moving(t, 1200, hi, 1500, .42)*e
    x += .05*np.sin(sweep(t, 2600+300*i, 2100))*e*np.sin(np.pi*t/d); out(f'blade_{i+1}', x, .55)
for i in range(3):
    t = T(.30); x = f(N(t), 1800, 8200)*np.exp(-t/.022)*1.0 + f(N(t), 260, 1500)*np.exp(-t/.05)*np.minimum(1, t/.006)*1.3
    x += .9*np.sin(sweep(t, 170-12*i, 62, .5))*np.exp(-t/.055) + .16*ring(t, [3300+170*i, 5210, 7480], .05)
    wet = f(N(t), 700, 3000)*np.clip(np.sin(2*np.pi*(38+6*i)*t+i), 0, 1)*np.exp(-((t-.07)/.045)**2)*.55; out(f'slice_{i+1}', x + wet, .8)
for i in range(2):
    t = T(.55); fs = np.array([1240, 2130, 3170, 4380, 5820, 7300])*(1 + .06*i); x = ring(t, fs, .13, [.5, .9, 1, .7, .5, .3]) + f(N(t), 2500)*np.exp(-t/.006)*1.6; out(f'clang_{i+1}', x, .7)
t = T(.70); x = f(N(t), 2600, 12000)*np.interp(t, [0, .05, .22, .30, .7], [0, .35, 1, .15, 0]) + .5*ring(np.maximum(0, t-.2), [3480, 5230, 7150, 9100], .16)*(t > .2); out('swordout_1', x, .5)
# wood on somebody, bread on somebody, a clean seven-iron, sorry, nine
for i in range(2):
    t = T(.28); x = ring(t, [430+30*i, 905, 1530, 2470], .030, [1, .8, .7, .4]) + .9*np.sin(sweep(t, 190, 70, .5))*np.exp(-t/.06) + f(N(t), 900, 6000)*np.exp(-t/.008)*1.5; out(f'batcrack_{i+1}', x, .85)
for i in range(2):
    t = T(.18); x = ring(t, [310+40*i, 540, 870], .020) + f(N(t), 300, 2400)*np.exp(-t/.018)*1.2 + .3*f(N(t), 3000, 9000)*np.exp(-((t-.03)/.02)**2); out(f'bread_{i+1}', x, .7)
t = T(.40); x = ring(t, [2380, 4130, 6320], .07, [1, .5, .3]) + f(N(t), 1500, 9000)*np.exp(-t/.005)*1.4 + .5*np.sin(sweep(t, 210, 90))*np.exp(-t/.04); out('iron_1', x, .75)
# guns. A crack, a body, and the street giving it back
def gun(d, crack, body, f0, f1, tail, tone, seed, room=.25):
    t = T(d); x = f(N(t), 1500)*np.exp(-t/crack)*1.5 + f(N(t), 120, tone)*np.exp(-t/body)*1.7 + 1.5*np.sin(sweep(t, f0, f1, .4))*np.exp(-t/(body*1.4))
    x = np.tanh(x*1.6); ta = f(N(t), 180, tone*.7)*np.exp(-t/tail)*room*np.minimum(1, t/.02); x += ta
    for k, g in ((.047, .16), (.083, .11), (.131, .07)): s = int(k*SR); x[s:] += g*x[:-s]
    return x
for i in range(3): out(f'rifle_{i+1}', gun(.42, .010, .030+.003*i, 230-14*i, 60, .11, 3600, i), .85)
for i in range(2): out(f'magnum_{i+1}', gun(.75, .012, .070, 170-10*i, 38, .20, 2600, i, .4), .95)
for i in range(3): out(f'mini_{i+1}', gun(.22, .007, .020, 260+18*i, 80, .05, 4300, i, .15), .7)
t = T(.95); x = f(N(t), 300, 3400)*np.interp(t, [0, .02, .10, .5, .95], [0, 1, .7, .3, 0]) + 1.2*np.sin(sweep(t, 130, 45, .5))*np.exp(-t/.09) + .5*moving(t, 1500, 4200, 900, .5)*np.interp(t, [0, .1, .95], [0, 1, 0]); out('rocket_1', x, .85)
t = T(.62); ph = sweep(t, 90, 520, .8); x = np.interp(t, [0, .5, .62], [.3, 1, .8])*(.5*np.sin(ph) + .35*np.sign(np.sin(ph*.5)) + .25*np.sin(ph*3.02)); out('spinup_1', f(x, 120, 5200) + .12*f(N(t), 2000), .4)
t = T(.16); x = ring(t, [2900, 4700], .02) + f(N(t), 1500, 8000)*np.exp(-((t-.06)/.012)**2)*.6; out('pin_1', x, .5)
# loops. A whole number of turns, so the end meets the beginning
def saw(rpm, d, load):
    fr = rpm/60; n = max(1, round(fr*d)); L = int(n/fr*SR); t = np.arange(L)/SR; ph = (t*n/(L/SR)) % 1
    x = np.exp(-ph*(7-3*load))*np.sin(2*np.pi*ph*(3.2+1.8*load)) + .55*np.exp(-((ph+.5) % 1)*9)*np.sin(2*np.pi*ph*7.3)
    jit = np.repeat(1 + .22*r.standard_normal(n), int(np.ceil(L/n)))[:L]; x *= jit
    noise = f(np.concatenate([N(t)]*2), 1400, 7500)[L:]; chain = np.sin(2*np.pi*round(L/SR*(700+500*load))*t/(L/SR)); y = np.concatenate([x + noise*(.10+.25*load)*(.6+.4*np.sin(2*np.pi*ph)) + chain*(.05+.16*load)]*3)
    y = sosfiltfilt(butter(2, [90/(SR/2), 7800/(SR/2)], 'band', output='sos'), y)[L:2*L]; return np.tanh(y*(1.4+load))
out('saw_idle', saw(2400, 1.0, 0), .5, True); out('saw_cut', saw(7800, 1.2, 1), .62, True)
L = int(1.4*SR); t = np.arange(L)/SR; n = np.concatenate([N(t)]*3); y = f(n, 140, 1500)*1.2 + f(n, 1800, 6500)*.35; y = y[L:2*L]*(1 + .25*np.sin(2*np.pi*round(1.4*7)*t/1.4) + .15*np.sin(2*np.pi*round(1.4*13)*t/1.4+1)); k = 1600; q = np.linspace(0, 1, k); z = (f(n, 140, 1500)*1.2 + f(n, 1800, 6500)*.35)[2*L:2*L+k]; y[:k] = y[:k]*q + z*(1-q) if len(z) == k else y[:k]; out('flamejet', y, .6, True)
json.dump(made, open(sys.argv[1] + '/manifest.json', 'w'))

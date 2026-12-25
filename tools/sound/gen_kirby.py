# a cat: content, unimpressed, on her way, and in the building. usage: gen_kirby.py outdir   (then addsnd.py assets/snd.bin outdir)
import numpy as np, sys, json, wave
from scipy.signal import butter, sosfilt
SR = 32000; r = np.random.default_rng(9); made = []; T = lambda s: np.arange(int(s*SR))/SR
def f(x, lo, hi, o=2): return sosfilt(butter(o, [lo/(SR/2), hi/(SR/2)], 'band', output='sos'), x)
def out(n, x, pk):
    x = x/np.abs(x).max()*pk; k = int(.015*SR); x[-k:] *= np.linspace(1, 0, k); w = wave.open(f'{sys.argv[1]}/{n}.wav', 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); made.append(dict(name=n, file=n+'.wav', loop=False))
def voice(t, f0, form, breath=.12):   # a buzz, a throat, a bit of air
    ph = 2*np.pi*np.cumsum(f0)/SR; g = sum(np.sin(k*ph)/k**.75 for k in range(1, 14)); return sum(a*f(g, c*.8, c*1.25, 1) for c, a in form) + breath*f(r.standard_normal(len(t)), 1500, 7000)
# purr: twenty-five little pops a second, louder breathing in
t = T(1.9); ph = (t*25.5) % 1; pop = np.exp(-ph*7)*(1 + .25*r.standard_normal(len(t))); x = f(f(r.standard_normal(len(t)), 60, 420)*pop, 50, 500) + .9*np.sin(2*np.pi*76*t)*pop; x *= (.62 + .38*np.sin(2*np.pi*t/1.9 - .8))*np.minimum(1, t/.15)*np.minimum(1, (1.9-t)/.25); out('purr_1', x, .75)
t = T(.62); x = f(r.standard_normal(len(t)), 1900, 9500)*np.interp(t, [0, .04, .22, .5, .62], [0, 1, .8, .35, 0])*(1 + .35*np.sin(2*np.pi*31*t)); out('hiss_1', x, .55)
for i, (a, b, c, d) in enumerate(((430, 760, 540, .34), (520, 900, 700, .26))): t = T(d); f0 = np.interp(t, [0, .45*d, d], [a, b, c])*(1 + .03*np.sin(2*np.pi*28*t)); out(f'mrrp_{i+1}', voice(t, f0, [(950, 1), (1900, .7), (3200, .3)])*np.interp(t, [0, .03, .6*d, d], [0, 1, .8, 0]), .5)   # hello
for i in range(2): t = T(.50); f0 = np.interp(t, [0, .10, .28, .50], [480, 980+80*i, 860, 420])*(1 + .05*np.sin(2*np.pi*41*t)); out(f'yowl_{i+1}', np.tanh(voice(t, f0, [(1100, 1), (2100, .9), (3700, .5)], .2)*1.2)*np.interp(t, [0, .02, .3, .5], [0, 1, .85, 0]), .6)
t = T(.34); x = sum(np.sin(2*np.pi*q*t + i)*np.exp(-t/d) for i, (q, d) in enumerate(((4150, .10), (5630, .07), (7280, .05), (3320, .05)))); y = x.copy()
for s, g in ((.055, .6), (.10, .8), (.17, .35)): k = int(s*SR); y[k:] += g*x[:-k]
out('jingle_1', y, .28)
json.dump(made, open(sys.argv[1] + '/manifest.json', 'w'))

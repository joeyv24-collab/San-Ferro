# several hundred people with an opinion, and the bell. usage: gen_pit.py outdir   (then addsnd.py assets/snd.bin outdir)
import numpy as np, sys, json, wave
from scipy.signal import butter, sosfilt
SR = 32000; r = np.random.default_rng(5); made = []; T = lambda s: np.arange(int(s*SR))/SR
def f(x, lo, hi, o=2): return sosfilt(butter(o, [lo/(SR/2), hi/(SR/2)], 'band', output='sos'), x)
def out(n, x, pk):
    x = np.tanh(x/np.abs(x).max()*1.5); x = x/np.abs(x).max()*pk; k = int(.02*SR); x[-k:] *= np.linspace(1, 0, k)
    w = wave.open(f'{sys.argv[1]}/{n}.wav', 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); made.append(dict(name=n, file=n+'.wav', loop=False))
def folk(d, n, rise, vowel, env):   # a lot of throats a little out of step, each on its own note, through roughly the same mouth
    t = T(d); y = np.zeros_like(t)
    for i in range(n):
        f0 = r.uniform(105, 340)*(1 + rise*np.interp(t, [0, .25*d, .6*d, d], [0, 1, .85, .3])) * (1 + .012*np.sin(2*np.pi*r.uniform(4, 7)*t + r.uniform(0, 6))); ph = 2*np.pi*np.cumsum(f0)/SR + r.uniform(0, 6)
        g = np.sum([np.sin(k*ph)/k**.9 for k in range(1, 9)], axis=0); s = r.uniform(0, .22); e = np.interp(t - s, *env); y += g*e*r.uniform(.5, 1)
    v = sum(a*f(y, c*.82, c*1.2, 1) for c, a in vowel); n0 = r.standard_normal(len(t)); return v/np.abs(v).max() + .55*f(n0, 500, 3800)*np.interp(t, *env)/3
yeah = [(720, 1), (1250, .7), (2600, .3)]; ooh = [(330, 1), (760, .45), (2300, .10)]
for i in range(2): out(f'roar_{i+1}', folk(2.1, 46, .30, yeah, ([0, .10, .7, 1.4, 2.1], [0, 1, .85, .4, 0])), .62)
out('ooh_1', folk(1.1, 34, -.14, ooh, ([0, .08, .45, 1.1], [0, 1, .7, 0])), .55)
t = T(1.9); x = sum(a*np.sin(2*np.pi*q*t + i)*np.exp(-t/d) for i, (q, a, d) in enumerate(((820, 1, .75), (1660, .8, .5), (2470, .55, .33), (3310, .35, .2), (4600, .25, .1)))) + np.exp(-t/.004)*r.standard_normal(len(t))*.8; x2 = x.copy(); s = int(.26*SR); x2[s:] += x[:-s]; out('bell_1', x2, .6)
json.dump(made, open(sys.argv[1] + '/manifest.json', 'w'))

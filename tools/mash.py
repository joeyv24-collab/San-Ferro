"""Test harness: somebody who has never held a controller, sat on it. python3 tools/mash.py SEED FRAMES > script.txt"""
import random, sys
seed=int(sys.argv[1]); N=int(sys.argv[2]); r=random.Random(seed); o=[f"0 time {r.randrange(24)}","1 weather 0","2 money 60000"]
B=['cross','circle','square','triangle','l','r','start','select','up','down','left','right']; W=[10,5,6,10,6,9,2,2,3,3,4,4]
f=20; held={}
while f<N:
    k=r.random()
    if k<.30: o.append(f"{f} stick {r.uniform(-1,1):.2f} {r.uniform(-1,1):.2f}")
    elif k<.34: o.append(f"{f} stick 0 0")
    elif k<.92:
        b=r.choices(B,W)[0]; d=r.choice([2,2,3,6,12,30]); o.append(f"{f} hold {b}"); o.append(f"{f+d} release {b}")
    elif k<.945: o.append(f"{f} tpw {r.randrange(300,4300)} {r.randrange(300,4300)}")
    elif k<.955: o.append(f"{f} car {r.randrange(15)}")
    elif k<.965: o.append(f"{f} wanted {r.randrange(6)}")
    elif k<.975: o.append(f"{f} gohome")
    elif k<.985: o.append(f"{f} wp {r.randrange(300,4300)} {r.randrange(300,4300)}")
    elif k<.99: o.append(f"{f} weather {r.randrange(6)}")
    else: o.append(f"{f} screen {r.randrange(9)}")
    f+=r.choice([1,2,3,4,6,9])
o.append(f"{N+5} quit"); o.sort(key=lambda s:int(s.split()[0])); print("\n".join(o))

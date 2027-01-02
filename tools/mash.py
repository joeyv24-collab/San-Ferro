"""Test harness: somebody who has never held a controller, sat on it. python3 tools/mash.py SEED FRAMES [all] > script.txt    all (or wild, for more of it): lands them in missions, rides, brawls and offices as well"""
import random, sys
seed=int(sys.argv[1]); N=int(sys.argv[2]); r=random.Random(seed); o=[f"0 time {r.randrange(24)}","1 weather 0","2 money 60000"]
B=['cross','circle','square','triangle','l','r','start','select','up','down','left','right']; W=[10,5,6,10,6,9,2,2,3,3,4,4]
ALL=len(sys.argv)>3; f=20; held={}; last=0
MORE=[lambda: f"race {r.randrange(5)}", lambda: f"trial {r.randrange(5)}", lambda: "racecp", lambda: f"job {r.randrange(6)}", lambda: "jobgo", lambda: "jobgo", lambda: f"event {r.randrange(8)}", lambda: "evgo", lambda: "evcar", lambda: f"beat {r.choice(['break','ticket','line','chase','nap','dance','selfie','stroll','callout','lunch','runaway'])}", lambda: "beatgo",
    lambda: "turfwar", lambda: "killwave", lambda: "provoke", lambda: f"vanspawn {r.randrange(3)}", lambda: "vantp", lambda: "vanjack", lambda: "vandrop", lambda: "front raid", lambda: f"front play {r.randrange(2)}", lambda: f"front own {r.randrange(4)}", lambda: f"pitwave {r.randrange(1,9)}", lambda: "pitclear", lambda: "goto marina", lambda: "boat", lambda: "rampgo",
    lambda: f"order {r.randrange(3)} {r.randrange(1,8)}", lambda: f"order {r.randrange(3)} {r.randrange(1,8)}", lambda: f"swapto {r.randrange(3)}", lambda: f"wanted {r.randrange(3,6)}", lambda: f"wanted {r.randrange(3,6)}", lambda: f"cabto {r.randrange(300,4300)} {r.randrange(300,4300)}", lambda: "crewdown 1", lambda: "stowbag", lambda: f"goods {r.randrange(8)} 3", lambda: f"sell 1 {r.randrange(8)}", lambda: f"spotsay {r.randrange(38)} {r.randrange(3)}", lambda: "witnesscrime", lambda: "lightning", lambda: f"sideshow {r.randrange(3)}", lambda: "sidein", lambda: "sidehype", lambda: f"wreck 1"]
def extra():
    return r.choice([lambda: f"mission {r.randrange(24)}", lambda: f"mission {r.randrange(24)}", lambda: "storynear 20", lambda: f"storystep {r.randrange(6)}", lambda: "storystep 1", lambda: "storydie", lambda: "storybust", lambda: "storykill",
        lambda: f"brawl {r.randrange(1,6)}", lambda: f"foe {r.randrange(1,4)} {r.randrange(4,14)}", lambda: f"wield {r.randrange(0,18)}", lambda: "fists", lambda: "boom 0.3", lambda: "ridebook", lambda: "ridewith", lambda: "crewcar", lambda: f"rob {r.randrange(8)}",
        lambda: f"goto {r.choice(['dump','pkg','rampage','biz','office','ramp 2','race 1','hideout 1','hideout 3'])}", lambda: f"inhideout {r.randrange(6)}", lambda: f"time {r.randrange(24)}", lambda: f"clubact {r.randrange(6)}", lambda: f"clubnight {r.randrange(6)}",
        lambda: f"spottalk {r.randrange(25)}", lambda: "spotnow", lambda: "spotyes", lambda: f"comic {r.randrange(42)} 0", lambda: f"storypage {r.randrange(24)}", lambda: f"hat {r.randrange(10)}", lambda: "enter  ", lambda: f"money {r.randrange(0,90000)}", lambda: "storydone " + f"{r.randrange(1<<24):x}"] + MORE)()
if ALL: o += ["3 sideauto", "3 spots 1", "3 walkins 1", "3 storyauto 1", "4 storydone " + f"{r.randrange(1<<24) if r.random() < .6 else (1<<24)-1:x}"]
while f<N:
    if f//300 != last: last=f//300; o.append(f"{f} leavehome")   # nobody stays in all day
    if ALL and r.random() < (.06 if sys.argv[3] == 'wild' else .016): o.append(f"{f} {extra()}"); f+=r.choice([2,10,30])
    k=r.random()
    if k<.30: o.append(f"{f} stick {r.uniform(-1,1):.2f} {r.uniform(-1,1):.2f}")
    elif k<.34: o.append(f"{f} stick 0 0")
    elif k<.92:
        b=r.choices(B,W)[0]; d=r.choice([2,2,3,6,12,30]); o.append(f"{f} hold {b}"); o.append(f"{f+d} release {b}")
    elif k<.945: o.append(f"{f} tpw {r.randrange(300,4300)} {r.randrange(300,4300)}")
    elif k<.955: o.append(f"{f} car {r.choice([r.randrange(28), r.randrange(23, 28)])}")
    elif k<.965: o.append(f"{f} wanted {r.randrange(6)}")
    elif k<.975: o.append(f"{f} gohome"); o += [f"{f+q} leavehome" for q in (240, 420, 700)]
    elif k<.979: o.append(f"{f} {r.choice(['boat','ski','goto marina','ridepack'])}")
    elif k<.985: o.append(f"{f} wp {r.randrange(300,4300)} {r.randrange(300,4300)}")
    elif k<.99: o.append(f"{f} weather {r.randrange(6)}")
    else: o.append(f"{f} screen {r.randrange(9)}")
    f+=r.choice([1,2,3,4,6,9])
o.append(f"{N+5} quit"); o.sort(key=lambda s:int(s.split()[0])); print("\n".join(o))

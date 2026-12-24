"""collect finished renders into out/ with the manifest and adverts"""
import json,os,shutil,numpy as np,sys; from scipy.io import wavfile
ST=[("LOW VISIBILITY","YOU CAN'T SEE US EITHER",["marine","sidewalk"],["DAMP HOODIE","MOIST AVENUE"],["WETSUIT MIKE'S USED WETSUITS. HE PEED IN THEM. HE'S HONEST.","FOG IN A CAN. IT'S JUST A CAN. $34.","MOLD GARDEN SPA. BREATHE IN. NO, SERIOUSLY, DON'T."]),
("SLAP TAX RADIO","WE RATTLE YOUR LICENSE PLATE HOLE",["scooter","catalytic"],["YUNG PARKING TICKET","LIL HUBCAP"],["SUB WOOFER DEPOT: LOOSEN YOUR TEETH AND YOUR EX.","BIG RON'S CAR WINDOWS. SEE YOU TOMORROW. AND THURSDAY.","TRUNK JELLY. FOR SQUEAKY TRUNKS. DO NOT GET CREATIVE."]),
("HILLTOP HARNESS FM","ALL TOPS WELCOME, SHIRTS CHECKED",["sweat","cardio"],["MIRRORBALL GAG","THE BOTTOM LINE DANCERS"],["GLITTER-B-GONE. IT WILL NOT BE GONE. IT IS NEVER GONE.","THE LEATHER LAUNDROMAT: WE'VE SEEN WORSE. NOT MUCH WORSE.","MOUSTACHE RENTALS. BY THE HOUR. PLEASE RINSE."]),
("BLOWN CONE RADIO","TURN IT UP TILL THE LANDLORD CRIES",["shark","landlord"],["THE WET SANDWICHES","THE EVICTION ERECTIONS"],["RICK'S CLOSET FOR RENT. $2900. RICK STAYS IN THE CLOSET.","SURF WAX OR HAIR GEL? ONE TIN. NO REFUNDS. NO ANSWERS.","AMP REPAIR BY DOUG. DOUG HAS NO EYEBROWS. TRUST DOUG."]),
("THREE WHEEL FM","WE BOUNCE SO YOU DON'T HAVE TO",["hydraulic","primo"],["SLOW LEAK","LOS FRENOS FLOJOS"],["TIA CHELA'S HOT SAUCE. YOU'LL FEEL IT TWICE.","HOP SHOP HYDRAULICS: MAKE YOUR CAR DO IT DOGGY STYLE.","SHOCKS SO SOFT YOUR SEAT WILL CALL YOU BACK."]),
("NO HEADLIGHTS FM","DRIVE LIKE THE WARRANT IS REAL",["exitonly","redlight"],["NEON MIDLIFE","TURBO LAWSUIT"],["BAIL BY GAIL. SHE'S SEEN YOUR BUTT ON THE CAMERAS.","FAKE PLATES, REAL SMILES. ASK FOR DENISE. DON'T SAY DENISE.","GETAWAY INSURANCE. WE ALSO WON'T BE HERE TOMORROW."])]
from importlib import import_module; import re
src=''.join(open(f).read() for f in('st01.py','st23.py','st45.py')); info={}
for m in re.finditer(r"def (\w+)\(\):\n    g=Song\((['\"])(.*?)\2,(\d+),(\d+),'(.*?)'",src): info[m[1]]=(m[3],int(m[4]),int(m[5]),m[6])
sys.argv=['x']; import render as R
man=[];tot=0; os.makedirs('../out',exist_ok=True)
for i,(sn,tag,tr,ar,ads) in enumerate(ST):
    assert len(sn)<=18 and len(tag)<=44 and all(len(a)<=60 for a in ads),(sn,[len(a) for a in ads])
    for j,(t,a) in enumerate(zip(tr,ar)):
        title,bpm,bars,key=info[t]; assert len(title)<=26 and len(a)<=24
        for z in(sn,tag,title,a,*ads): assert z.isascii() and z==z.upper(),z
        f=f'radio_{i}{"ab"[j]}_{t}.wav'; shutil.copy(f'../work/{t}.wav','../out/'+f); sr,x=wavfile.read('../out/'+f); assert sr==32000 and x.dtype==np.int16 and x.shape[1]==2
        y=x.T.astype(np.float32)/32768; sec=x.shape[0]/sr; tot+=sec; l=R.lufs(R.up(y)); pk=20*np.log10(np.abs(y).max()); assert 65<=sec<=90 and pk<=-1 and abs(l+16)<.3,(t,sec,pk,l)
        man.append(dict(name=f'radio_{i}{"ab"[j]}',file=f,loop=True,station=i,station_name=sn,tagline=tag,title=title,artist=a,bpm=round(bars*240/sec,3),bars=bars,key=key,seconds=round(sec,3),samples=x.shape[0],lufs=round(float(l),2),peak_db=round(float(pk),2),note='stereo, loops end to start in tempo'))
        print(f,title,a,f'{sec:.1f}s {l:.2f} LUFS {pk:.2f} dBFS')
json.dump(man,open('../out/manifest.json','w'),indent=1); json.dump([s[4] for s in ST],open('../out/adverts.json','w'),indent=1); print('total min',tot/60)

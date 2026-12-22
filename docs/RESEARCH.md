# San Ferro design reference: GTA Chinatown Wars and GTA 6

Research compiled December 2026, after GTA 6 launched (November 19, 2026, PS5 and Xbox Series).
Sources: GTA wiki pages, GTABase, Gamepressure, Ludo.guide and Bloxodes for Chinatown Wars, and
GTABase, Red Bull, AlcastHQ, iXBT, GameLeap, Dotesports and MeowDB for GTA 6 (all post-launch guides).
Everything below is paraphrased. Where sources disagree, both versions are noted.

Each section ends with **→ San Ferro**: what we keep, what we change, and where it lives in our code.

---

## Part 1: Chinatown Wars (DS 2009, PSP 2009, iOS 2010, Android 2014)

### 1.1 Presentation and camera
- A scaled-down GTA IV Liberty City, with Alderney left out. Boroughs: Broker, Dukes, Bohan, Algonquin.
- The camera is angled down at the action and fully rotatable (360°). It is not pure top-down.
- The DS version is cel-shaded with black outlines. The PSP version drops cel-shading for a cleaner
  "classic" look with ambient lighting, but cutscenes stay comic-style (painted panels).
- The PSP version adds 5 story missions (the reporter Melanie Mallard), 3 more Riding Shotgun
  missions, 5 more Rampages (35 instead of 30), 4 more Time Trials (30 instead of 26),
  exclusive radio stations, and QTE versions of the touch minigames.
- **→ San Ferro:** our tilted camera (~66°) with speed-based zoom matches. Next: free camera
  rotation on the D-pad (already there) plus "D-pad up = snap behind you" like the PSP
  version. Cutscenes as comic panels fit our style and are cheap to make.

### 1.2 Controls, PSP version (reference for our Vita layout)
| Action | PSP CTW |
|---|---|
| Move / steer | Analog stick |
| Accelerate | ✕ |
| Brake / reverse | □ |
| Handbrake | R |
| Drive-by fire | ○ (pistol or SMG only) |
| Enter / exit car | △ |
| Re-centre camera | D-pad ↑ |
| Sprint (on foot, tires you out) / horn and siren (in car) | D-pad ↓ |
| Side missions, dumpsters, cancel | SELECT |
| Pause / PDA | START |
- Targeting is **auto lock-on**: it locks onto the nearest enemy you're facing, and a shoulder
  button cycles targets. Reviewers called this lock-on unreliable. Throwables (grenades,
  Molotovs) were awkward on DS because they needed the touchscreen.
- Sprint drains stamina. The Paramedic gold medal unlocks unlimited sprint.
- **→ San Ferro:** the Vita has a second stick, which fixes CTW's weakest point (aiming).
  Keep our twin-stick aim with soft lock. Add a **"CTW PSP" control preset** (✕ gas, □ brake,
  R handbrake, ○ drive-by) next to our current one (R gas, L brake, ○ handbrake, right-stick
  drive-by). Use the Vita **front touchscreen** for the DS-style minigames, with a
  button/QTE fallback.

### 1.3 HUD
- Bottom-left: round radar, which flashes red/blue while police can see you.
  Police cars are **not** shown on the radar.
- Top-right: clock, current weapon and ammo, wanted stars, and a row of **police-car icons**
  (the takedown counter; a disabled car gets an X).
- Bottom: context prompts. District names appear when you enter a district.
- **PDA** (DS lower screen; PSP menu) as the hub: email, contacts, map/GPS waypoint, trade
  screen with a gang Turf Map, Ammu-Nation online store, music player, stats.
- **→ San Ferro:** we have the radar, clock, stars and takedown icons. Add red/blue radar flashing
  when seen, and build the PDA as a pause-menu hub (email/tips, map, Ammu-Nation, stash,
  properties, stats).

### 1.4 Wanted system (the CTW signature)
- **6 stars.** Stars stack: repeated small crimes seen by police build up.
- **Losing stars by takedowns:** at each level, disable as many cop cars as you have stars
  (1★ = 1 car, 2★ = 2 cars, … 6★ = 6 cars). Ram them at speed, push them into walls or
  water. A disabled car gets an X. **Shooting cop cars doesn't count** and raises heat. After the
  requirement is met there's a short delay, then a probation period with flashing stars.
  Committing a crime during probation brings the full level back.
- Pursuit intensity lags behind the stars: disabling cars drops the stars, but the chase stays
  at its original intensity until the stars fall well below it.
- **Other ways out:** stars decay over time at low levels. At 1★, hiding out of sight works;
  at 2★ and above it doesn't. **Pay 'n' Spray** clears everything instantly if police don't see
  you go in, and the clock jumps **3 hours**. Also cleared by being wasted, saving at a
  safehouse, or finishing a Rampage or most odd jobs. Cop bribes don't exist.
- **Response by stars:**
  - 1★: officers try to arrest, using nightsticks on foot; cars follow fairly slowly.
  - 2★: police shoot to kill more often, cars ram and try to run you off the road, and the
    Coast Guard comes if you take to the water.
  - 3★: helicopter, cruiser roadblocks and spike strips, NOOSE Enforcers (tough vans) with Micro SMGs.
  - 4★: FIB Ranchers (easier to disable than Enforcers) join, also with Micro SMGs.
  - 5★: more of everything, more aggressive.
  - 6★: the army: Rhino tanks firing their turrets, and soldiers with AK-47s.
- **Crime values:** 1★ for attacking civilians, damaging cars, ramming a police car, firing a
  gun in public, carjacking or stealing a parked car, driving with the alarm going, or running a
  toll booth. 2★ for a random drug bust. Shooting a cop (wounding or killing) is sometimes
  listed as 2★, though the main article says it jumps straight to 3★. Continued violence
  against police climbs toward 6★.
- **Arrest:** from 3★ up, arrest is nearly impossible. Police can drag you out of a car, and
  you're busted if they succeed. On foot, running from a 1★ arrest makes it 2★.
- **Busted:** fine of **10% of your cash**, **all weapons taken**, released hours later at a
  police station, and any drugs in the holdall confiscated.
  **Wasted:** costs money but **you keep your weapons**.
- **→ San Ferro (changes to make):**
  1. Takedowns needed = **number of stars** (we currently use (stars+1)/2).
  2. Wrecking a cruiser **by gunfire shouldn't count** as a takedown and should add heat.
     Ramming and crashes count.
  3. Add probation (flashing stars) and the "pursuit level lags behind stars" rule.
  4. Escalation: helicopter and roadblocks at 3★, FIB Ranchers at 4★, the military with a tank at 6★.
  5. Busted = 10% cash, lose weapons and holdall. Wasted = hospital fee, keep weapons.
  6. Pay 'n' Spray clears stars if unseen and advances the clock 3 h.

### 1.5 Drug dealing (CTW's economy)
- Unlocked early by a story mission. **6 drugs** in 3 tiers. Typical market values:
  Downers and Weed ≈ $20 or less; Acid and Ecstasy ≈ $200–500; Coke and Heroin > $1,000 each.
- **80 dealers** spread across neighbourhoods. Each sells one drug and pays extra for one
  preferred drug. The **Turf Map** on the PDA shows which gang buys and sells what. Buy where
  a drug is cheap, sell where it's wanted.
- **Gang preferences (sells → buys):** Hustlers Downers→Acid; Angels of Death Coke→Ecstasy;
  Irish Acid→Ecstasy; Yardies Weed→Downers; Midtown Heroin→Acid; Mob Ecstasy→Coke;
  Russians Ecstasy→Coke; Spanish Lords Coke→Ecstasy; Triads Downers→Heroin.
- The **trade screen** shows a green arrow (profit) or red arrow (loss) against market value.
- **Tip-off emails** arrive at random with temporary deals (dirt-cheap stock or premium buyers)
  that **expire after 2 in-game days**.
- **Storage (the "stash" mechanic):** each safehouse has a **Stash Box** with unlimited
  storage that's never lost, shared across all safehouses. You can't trade from it; you
  move drugs into the **Holdall**, which you carry everywhere. The holdall holds **50 units**,
  raised to **100** by the Excess Delivery gold medals, and is **confiscated if busted**.
- **Risk:** any deal can be raided by police (instant 2★). Bigger deals raise the chance.
- **Other supply:** hijack rival gangs' drug vans (searched at a secluded safehouse; drivers
  have SMGs and armour; vans may be empty), raid the Spanish Lords' warehouse (closed some
  days), search green dumpsters, and story rewards.
- **100 security cameras** (the collectible): destroy them with grenades or Molotovs. Each
  one lowers drug buy prices, **up to 40% off in total**, and lowers the raid chance.
- **Safehouse trophies:** deal 30 of each tier, a $2,000 profit in one deal, a $500 loss in one deal,
  find 40 and then 80 dealers, own all 21 safehouses.
- **→ San Ferro "goods" economy:** keep the full structure. Replace drugs with your choice
  of goods (contraband, stolen electronics, jewellery… or keep drugs; it's your game).
  Per-district gangs with sell/buy preferences, tip-offs on the PDA, stash at safehouses,
  holdall with capacity upgrades, raid chance, and CCTV cameras as collectibles that lower
  prices. Bonus: CCTV also ties into GTA 6's heat system (see 2.3).

### 1.6 Safehouses and property
- **21 safehouses**: 7 come with the story and **14 are bought** for **$7,000–$15,000**.
  14 of the 21 have a **garage**. They give you a save point, stash box, garage, weapon
  deliveries and a laptop for email. One comes from a scratch card.
- Story bulletin board: photos of the bosses you've worked for, with each one's completed
  missions listed.
- **→ San Ferro:** spread ~20 safehouses across our 17 districts at varied prices, about 2/3 with
  garages. Buy them at a "For Sale" sign or on the PDA. Each has a save point, stash box,
  garage slot(s) and an Ammu-Nation delivery point.

### 1.7 Weapons
- 7 slots, about 24 weapons:
  - Melee: Taser (fires like a gun but uses the melee slot), nightstick, bat, sword, chainsaw.
  - Handguns: pistol, twin pistols, revolver.
  - Shotguns: pump, stubby, double-barrel.
  - SMGs: Micro SMG and SMG.
  - Rifles: assault and carbine.
  - Heavy: flamethrower, minigun, RPG.
  - Thrown: flashbang, Molotov, grenade, proximity mine.
  - Special: time/car bomb and detonator. The sniper rifle is mission-only and assembled in a minigame.
- **Ammu-Nation is online**: you order on the PDA and the weapon is **delivered to the
  nearest safehouse**. Example prices: shotgun $600, stubby $800, double-barrel $1,000,
  assault rifle $2,500, carbine $3,500.
- **Liberty City Gun Club**: a shooting range with 5 weapons; gold earns a **permanent 25% discount**.
- **Red dumpsters** hold weapons; **green** ones hold money, health and drugs.
  **Ammu-Nation delivery trucks** (blue star) can be hijacked; their drivers are tough.
- **Molotovs** are refilled in a minigame at a gas station.
- **→ San Ferro:** add slots (melee / handgun / shotgun / SMG / rifle / heavy / thrown),
  throwables on L+right-stick or the touchscreen, the online Ammu-Nation with safehouse delivery,
  dumpsters, armoured truck hijacks, and a gun club. Refill Molotovs with a gas-station touch minigame.

### 1.8 Vehicle theft
- Older cars need a screwdriver in the ignition, others get hotwired, and newer expensive
  cars need their immobiliser hacked. These are all touch minigames on DS and QTEs on PSP.
- Carjack occupied cars directly. You can whistle or hold a button to hail a taxi.
- Cars can be flipped and set on fire. No flyable aircraft. Boats (Speeder) and the Rhino tank exist.
- **→ San Ferro:** 3 theft tiers decided by car class (old → screwdriver twist, mid →
  hotwire wire-match, new → immobiliser code), done on the front touchscreen or by QTE.
  This merges nicely with GTA 6's alarms and trackers (2.5).

### 1.9 Side activities, odd jobs and their rewards
| Activity | How it works | Bronze / Gold | Gold reward |
|---|---|---|---|
| **Taxi Driver** (any cab) | timed fares to destinations; tip bonus for 5 in a row | 5 / 15 fares | **Bulletproof taxis** |
| **Paramedic** (ambulance) | 5 waves of 2–4 patients, timed; rough driving triggers a heart attack → revive minigame | 1 / 5 missions | **Infinite sprint** |
| **Firefighter** (fire truck) | hose out burning cars | 3 / 10 fires | **Fireproof** |
| **Vigilante** (any police vehicle) | police computer gives crimes: gang activity, stolen car chase, fleeing suspect; timed travel, then untimed fight | 5 crimes at 60% kill / 100% | **Double armour** |
| **Noodle Run** ×2 (Dragon Wagon) | timed deliveries; rival noodle vans attack later on | 8 / 12 deliveries | +25 health, $2,000; gold: **regenerate below 25% HP** |
| **Excess Delivery** ×2 (mail van) | grab packages before rival gang Burritos do, 5 waves | 3 / 5 packages | **Holdall doubled** |
| **Tattoo Parlor** | draw tattoos (touch) on recruits | 10 in a row | — |
| **HoboTron** | survival arena in a cemetery, 6 rounds | 1 round | — |
| **Fast Tracks** | tank time trial at the airport | < 45 s | — |
| **Gun Club** | 5 weapon shooting galleries | 5,000 pts each | **25% Ammu-Nation discount** |
| **Riding Shotgun** | you shoot while a Triad drives; destroy gang cars and the leader's van | 400 pts (5, or 8 on PSP) | — |
| **Rampages** | 30 (35 PSP) timed kill/destroy challenges, each with a given weapon | medals ~$1k–5.5k | clears wanted |
| **Street Races** | 8 races, finish top 3 | — | — |
| **Time Trials** | 26 (30 PSP) | — | — |
| **Unique stunt jumps** | 30 billboards smashed by jumping into them | — | — |
| **Scratch cards** | bought at stores; instant-win touch scratching; one prize is a safehouse | — | — |
| **Random characters** | 8 people, 14 missions | — | money, an Infernus, a safehouse |
- **→ San Ferro:** this is the activity menu for phase 4, and the gold rewards make perfect
  long-term upgrades. Taxi, Paramedic, Firefighter and Vigilante map directly onto our Cabbie,
  Engine and Cruiser (plus an ambulance to build). Noodle Run fits the Lantern District
  perfectly. Stunt-jump billboards can reuse our rooftop billboards.

### 1.10 Mission structure
- About 50 story missions (60 on PSP) from several bosses, each a contact. Missions often
  embed minigames. Instant mission replay is built in (CTW is praised for it).
- **→ San Ferro:** contact-based mission chains, instant retry, and a mission-select board at the safehouse.

---

## Part 2: GTA 6 (released November 19, 2026)

### 2.1 Two protagonists, switching and the partner
- Jason Duval and Lucia Caminos. You play solo as either, or as a pair. Switch any time in
  the open world (unlocked after an early-chapter mission; blocked in some story moments).
- **Inputs:** hold D-pad → then R1 to switch; hold D-pad → then △ to **call your partner** to you.
  Hold D-pad → alone shows relationship status. **L2 on the partner** = the interaction target.
- **In cars:** when both ride together, switching swaps driver and passenger, so one drives
  while the other shoots. You can make the partner drive and tell them to speed up, slow down
  or pull over.
- **Partner commands and interactions (post-launch):**
  - Hand over a loot bag (each character carries 2): target with L2, then △.
  - Pass long guns (rifles and shotguns only, not pistols or grenades) through the interaction menu.
  - **Wait**: the partner stays at the wheel as getaway driver.
  - **Follow**: the partner drives a second stolen car behind you (deliver 2 cars at once).
  - **Distract Police**: removes one star. If you're driving, the partner jumps out to draw
    the cops; if they're driving, you jump out and they speed off.
  - **Sell Loot**: the partner takes the bags to a fence alone and is unavailable until done.
  - **Help**: a text message; the partner rushes over by car.
  - Robberies: when you threaten a guard, the partner covers them at gunpoint while you loot.
  - Stealth: crouching makes the partner sneak too, and they'll use a suppressed pistol
    quietly, but **won't take guards out on their own**.
  - Buy for both at stores (□ buys for the partner). Shared weapon purchases. Gym together.
- Partner AI fights by itself (melee and guns) and can handle a separate room in a split firefight.
- Relationship has 4 tiers. Romance doesn't gate the crime partnership; some scenes need closeness.
- Fighting styles differ: Lucia does technical kickboxing/MMA, Jason is a street brawler.
- **→ San Ferro (3 protagonists: Neato, Nexa, Nyx):** this is the template for the "one button
  for swap and commands" idea.
  - **Tap □** = swap to the next crew member nearby. **Hold □** = radial menu (we have 3, not 2).
  - Context commands: **Follow / Wait (getaway) / Drive (make the partner drive; speed up,
    slow down) / Distract police (−1★) / Cover (hold hostages and guards) / Sell loot / Help
    (come to me) / Split up**.
  - Give each sister a distinct fighting style and perk, e.g. Nyx is small and fast, Nexa hits hard.
  - Partner AI rules from GTA 6 worth copying: never steal the player's kill in stealth,
    auto-press shared doors and buttons, cover hostages during robberies.

### 2.2 Wanted level (6 stars)
- Crimes don't automatically make you wanted. Police respond when a **witness calls it in**,
  an **alarm** goes off, or a stolen car's **tracker** reports itself.
- **Star states:** hollow = crime reported, suspect unknown; solid white = in pursuit (they can
  see you); flashing white = they've lost sight of you; **red** = you've escaped but you're inside
  the **search zone** (heat area). Committing a crime or being recognised there brings the stars back.
- Six stars at most; tanks reportedly appear at the top. Three stars is hard to lose in the
  city without a fast car. Killing police escalates things.
- Police are **not on the minimap**. A Focus mode shows them.
- Evasion: break line of sight, leave the red zone, ladders, unlocked doors, foliage, **duck
  down in a parked car (hold ○)**, slide over car hoods, shoot open gates.
- Non-lethal options: aim for armour or legs (wounded cops limp away), suppressing fire to make
  them back off, shoot tires, shoot at the helicopter to drive it off. Cops can be offered surrender.
- **Wasted or busted:** you lose carried cash, a small bank fee, weapons you don't own, and stash bags.
  Owned weapons come back from your car trunk or an Ammu-Nation locker.
- **→ San Ferro:** blend this with CTW: keep CTW's takedowns as the main way to drop stars, and add
  GTA 6's **witness reporting** (we partly have this), **hollow → white → flashing → red** star
  states, and a **red search zone on the radar**. Ducking in a parked car is easy to add.

### 2.3 Heat (what the police know)
- Red icons under the stars list the evidence the police have:
  - **Appearance**: change hair or accessories (hairdresser) to clear it.
  - **Outfit**: change clothes.
  - **Vehicle**: switch cars or **respray at Pay 'n' Spray**.
  - **Visible weapon**: holster it (long guns can't be hidden).
  - **Partner**: **split up**.
  - **CCTV**: destroy the recorder on site. **Cloud CCTV** can't be destroyed.
  - Blood stains and exploded dye packs also identify you; shower at a safehouse.
- Masks stop CCTV from giving a usable description.
- **→ San Ferro:** ideal and cheap for us. Track 4–5 evidence flags (vehicle, outfit, weapon,
  crew together, CCTV). While red-zone heat is active, police patrols that see you and match a
  flag re-trigger your stars. **CTW's 100 CCTV cameras double as heat sources**: shoot them out
  before a job. Pay 'n' Spray clears the vehicle flag; a safehouse wardrobe clears the outfit flag.

### 2.4 Robberies and money
- **Three kinds of money:** bank balance (safe; an app manages it), **cash** (lost if wasted or
  busted, so deposit it at ATMs), and **loot in duffel bags** (worthless until sold to a fence).
- **Targets:** 91 stick-ups (convenience stores, fast food, liquor stores), pawn shops and
  jewellery stores (35 smash-and-grabs between them; jewellery ≈ $10k–25k), 7 payday-loan stores,
  22 banks (14 small, 8 large; a large-bank vault pays up to ~$205k), 39 gang hideout
  operations, armoured trucks, and ATMs towed with a winch.
- **Store robbery flow:**
  1. The map shows the security level (Low, Medium, High) and an estimated take.
  2. Handle the clerk: threaten them to empty the till (bagged note by note) or knock them out.
  3. **Cameras** record you, and the security-room footage identifies you unless destroyed.
  4. Smashing cases or kicking doors **triggers the alarm** unless you disable the wall panel first.
  5. A **Snap Gun** opens the back room quietly; kicking it in is loud.
  6. The **safe code** is random each time; find it on a guard, a sticky note, or a computer
     (or a fence texts it to you). Forcing the safe is loud.
  7. Staff, guards and customers can fight back. Robbed stores close for a while.
     Police may set up a perimeter in case you return.
- **Banks:** marked bills hide **dye packs** that ruin the cash unless you have a jammer. Make
  guards kneel and drop their weapons. Back entrances need explosives or the snap gun.
  **Vaults open only when an armoured cash truck delivers**: follow one in or buy a tip.
  Vault jobs always mean 4★.
- **Fences** specialise in cars, jewellery, marked bills or narcotics.
- **Getaways:** park near the exit (loud) or hide the car in a parking garage (quiet), swap
  outfits from the trunk, change cars or respray, split up (if one is caught, the other keeps
  the bags), and bank the cash.
- **→ San Ferro (phase 4 robberies):** a smaller version of the same loop that fits a Vita:
  1. Store types per district: 24/7s, gas stations, pawn shops, a jeweller in Ferro Financial,
     banks in Financial and Market South, an armoured truck route.
  2. Inside each: a clerk (threaten or knock out), a till (hold a button to bag cash), a camera
     (shoot it to clear CCTV heat), an alarm panel, a back-room safe (code from a clerk or a
     sticky note, or a loud touchscreen safe-crack minigame).
  3. Loot goes into the holdall as **duffel value** and must be fenced.
  4. Cash vs bank: deposit at ATMs and safehouses. Cash is lost when busted.
  5. Crew roles from the command wheel: one covers the staff, one loots, one waits in the car.

### 2.5 Vehicles: theft, trackers, Pay 'n' Spray, garages
- **WAiNK app**: scan a car before stealing it to see its security, tools needed, tracker
  level, registration cost and resale value.
- **Theft tiers:** old cars get hotwired; locked cars need the window smashed (alarm → police)
  or a lock pick; **keyless** cars need a **key cloner** (unlocked through fence jobs).
  Carjacking occupied cars is a QTE, and passengers may fight back.
- **Trackers:** none / standard (yellow; reports you if you sit still; blocks modding) /
  advanced (needs later story progress).
- **Pay 'n' Spray:** repairs, respray, appraises the value, **registers** stolen cars as
  personal vehicles (around $4,000), removes standard trackers, buys up to 3 stolen cars a
  day, and repaint breaks a chase. It stays closed while you're wanted.
- **Fences:** Moses buys and registers tracker-free cars (~$1–2k, first registration free,
  refuses cars stolen near his shop, short cooldown between sales); a high-end dealer buys
  cars on a "WANTED" board.
- **Garages** are bought through a real-estate phone app, with **8 garages** reported. Each
  personal car needs a space. Registered cars can be called up, recovered from impound and
  stored; unregistered cars vanish.
- **Trunks** hold weapons, outfits (5) and loot bags.
- Fuel: run out of gas, refuel at stations (hold the trigger ~10 s), and gas stations repair too.
- Handling depends on the drivetrain: rear-wheel-drive cars need gentle throttle, supercars
  are bad off-road, and a flipped car can't be rolled back. Detailed crash damage with brief
  slow motion on big hits. Narrower roads and rush-hour traffic.
- **→ San Ferro (phase 3 cars):** this is the "Pay 'n' Spray registers cars" mechanic from your wishlist.
  1. A Ferro-style scanner on the PDA: aim at a car to see its class, alarm and tracker.
  2. Pay 'n' Spray: repair, respray (clears the vehicle heat flag and 1–2 stars if unseen,
     CTW-style clock skip), **register** ($ by car class) into a garage slot, or sell.
  3. Garages are tied to safehouses (CTW) plus standalone garages. Registered cars respawn
     there and can be recovered from impound.
  4. Trunk storage for weapons, outfits and loot.
  5. Optional fuel later (maybe skip; it adds little top-down).

### 2.6 Combat, aiming and equipment
- Carry 2 handguns + 2 long guns (one long gun on your back, one visibly in hand); the rest go
  in the car trunk. Openly carrying a ready weapon scares people, and you holster automatically
  in crowds.
- Auto-aim is **off by default**, and aiming is customisable. Heavier recoil than GTA 5.
- **Focus** (click both sticks): slows time, highlights targets (lethal vs non-lethal) and items.
- **Criminal Profile:** Professional → Aggressive → Violent → Psycho (and one more). It judges
  *how* you commit crimes, and the top tier is irreversible. Each character has their own profile.
- Hostages and human shields, zip-tie NPCs, carry and loot bodies, disarm enemies, crouch for
  stealth, drive-bys from windows and truck beds, and fire with either hand.
- Equipment: binoculars, body armour, flashlight, food/drinks, duffel bags, trauma kits, immobiliser bypass.
- **→ San Ferro:** soft lock stays (Vita players want it). Cheap wins: a Focus-lite on one
  button (brief slow-mo plus highlighted cops and loot), a weapon-limit loadout with trunk
  storage, hostages for robberies, and a criminal-profile stat that changes how fast police
  escalate (violent players get shot at sooner).

### 2.7 Health, body and life-sim systems
- Health regenerates partly on its own; food, a "Zombix" drink and sleeping restore it fully.
  Stamina drains when sprinting or fighting. Gyms permanently raise health and stamina, and
  minigames raise Focus. Eating changes body weight and exercise builds muscle.
- **→ San Ferro:** skip most of it. Possible lite version: a vending-machine heal and a gym
  minigame that raises max health (fits the CTW gold-medal upgrades).

### 2.8 World and activities
- Leonida: Vice City plus the Keys, Grassrivers (wetlands), Port Gellhorn, Ambrosia and Mount
  Kalaga. Roughly double GTA 5's map. Huge numbers of enterable interiors (malls, clubs, banks,
  gun stores).
- Activities: basketball, kayaking, mini-golf, pool, diving, skydiving, jet skis, fishing,
  hunting, wrestling, shooting ranges, races (circuit racing is new). Taxis and RydeMe for fast
  travel. Social media feed (Snapmatic) with NPC events you can travel to.
- Dynamic world: rush-hour traffic, footprints, sweat, NPCs that react to drawn weapons,
  every NPC individually designed.
- **→ San Ferro:** for a Vita, "interiors" means small one-room robbery interiors (store,
  bank lobby, pawn shop) loaded as separate cells. Taxi fast travel (hail a cab, skip the
  ride) is cheap and useful. A Snapmatic-style PDA feed can spawn random events
  (street race, gang fight, armoured truck) on the map.

---

## Part 3: San Ferro mechanics map (what goes where)

| Wishlist item | CTW basis | GTA 6 basis | Phase |
|---|---|---|---|
| Stash at safehouses | Stash box + holdall + capacity upgrades | Duffel loot that must be fenced | 3 |
| Multiple safehouses to buy | 21 safehouses, $7–15k, garages | Garages via real-estate app | 3 |
| Cars to buy / Pay 'n' Spray registration | Pay 'n' Spray clears stars and skips 3 h | Register, respray, sell, trackers, scanner | 3 |
| Taxi, police, fire jobs and minigames | Taxi / Vigilante / Firefighter / Paramedic + gold perks | — | 4 |
| Robbing stores, pawn shops, gas stations, banks | Store Wars, truck hijacks, dumpsters | Full robbery loop, fences, dye packs, vaults | 4 |
| Wanted system | 6★, takedowns, escalation, Pay 'n' Spray | Witnesses, star states, red zone, heat icons, distract police | refine now |
| 3 protagonists + commands | — | Switching, Wait/Follow/Drive/Distract/Sell, partner AI rules | 5 |
| Every CTW mechanic | Dealing economy, CCTV, rampages, minigames, PDA, Ammu-Nation online, gun club, scratch cards, stunt billboards, noodle runs | — | 4–6 |

### Corrections to make to the current build (found during this research)
1. Takedowns needed per star = **star count** (currently (stars+1)/2).
2. Cruisers wrecked by **gunfire** shouldn't count as takedowns and should add heat;
   ramming and crashes count. Cars pushed into water count.
3. **Busted:** −10% cash, lose weapons (and holdall goods). **Wasted:** fee, keep weapons.
   (Currently both reset weapons with flat fees.)
4. Radar should flash red/blue when police can see you, and police cars shouldn't appear on
   the radar (we don't draw them now, which is correct).
5. Add probation (flashing stars) after a takedown or escape; a crime during probation
   restores the level.
6. Add a "CTW PSP" control preset.

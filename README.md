# San Ferro

A personal-use PS Vita homebrew game: top-down crime sandbox in the style of
*GTA: Chinatown Wars*, set in San Ferro, a fictional San Francisco.

## The long night (this version)

- **Motorcycles and bikes:** the Donor 900, the Kneecap 250, the Midlife, the Mopey and the Nobrakes. They're at the curb in twos and threes, in traffic, and on LemonLot. **TRIANGLE** gets on. Hold **CIRCLE** for a wheelie. One of the girls rides behind you, the other takes her own, and Kirby gets the milk crate. Hit something hard and you come off.
- **Boats and jet skis** you can see people on, and the girls ride along.
- **Map tabs:** START, then **SELECT** for the next one (or tap one): robberies, hideouts, safehouses, businesses, shops, side jobs, drug deals, rides, things to do, sights. It jumps to the nearest, **X** sends you there. Hold SELECT and the D-pad goes back or forward.
- **Two new stations:** RENT CONTROL 80.8 (rap beats, no words) and SLOW LANE FM (R&B, sung by a robot).
- **Val's new body** everywhere she turns up, and her stage in pixel art again. **START** during the act lets her walk off.
- **Shadows** with the right outline, including under street lamps at night.
- **Sprinting, steering, the girls following, no legs after WASTED, front wheels, the bag icon:** all from your notes. The full list's in `CHANGELOG-overnight.md`, from 458.

## The Bay

- **Cars that belong here:** scrapers in candy paint on rims that never stop turning, hybrids with a kayak and too many stickers, tech shuttles, Waynos that drive themselves, and vans people live in. Each neighborhood has its own mix. All five are on LemonLot.
- **Hydraulics:** stop in an El Suave and tap **X**. The stick picks the front, the back or a side. Keep tapping and it goes higher.
- **Sideshows:** after half past nine at night, the pink car on the map. Drive into the middle, stick right over, hold **R** and **X**. When they've all lost their minds somebody leaves you a gold one. Then run.

## People in the cars, the road, and the menus

- **Who's driving:** hair, faces and shoulders through the glass in every car, and dye jobs show. Kirby's smaller and sits low between the seats.
- **The road:** curbs bump, dirt flies, old cars puff, fast ones pop, and hubcaps roll off in a hard hit.
- **The phone:** pages slide, hold a direction to keep going, tap a page's name to go to it, and the money page shows everything you've got.
- **Feet, miles and commas** everywhere.
- **Nothing overlaps:** cards, messages, markers and prompts keep out of each other's way, and WASTED has the screen to itself.
- **Every pass ends with a speed run and a bug search** from now on. The minimap's a fifth of the work it was.

## The big check

- **Bugs:** a whole day of robots and checkers. Possible crashes at four stars, in races and in Silent Retreat are fixed, menus don't run at double speed on the real thing any more, your parked car's safe from missions, and nothing covers up what people are saying. The full list's in `CHANGELOG-overnight.md`, 429 on.
- **Loading:** about three times quicker to the title, and no freeze after WASTED or BUSTED.
- **If you change anything in `assets/`**, run `python3 tools/squeeze.py` afterwards: the game's built from `packed/`. If you change how the city's laid out, run `SF_PLAN=write ./san-ferro-desktop` first.

## Hits, crashes and money

General polish, starting with the things you do all the time.

- **Fights:** no flashes. Heads snap, people fold, stumble and spin, and there are four ways to go down. The world holds still for a blink when it lands, and the last one goes in slow motion.
- **Crashes:** sparks, glass and paint come off, and the car rocks on its springs.
- **Explosions:** drawn with an ink line like everything else, and the wheels come off.
- **Money:** bills fly up off the street into the counter.
- **Cars:** getting in and out is cleaner, and the car dips when somebody sits down.

## The story's locked in

- **Start a new game to see it properly.** The new scenes play by themselves after the jobs they belong to. If you finished a job before this version, play it again from STORY on the phone and its scene comes after.
- **The girls point things out** when they're with you: safes, cameras, notes, back doors, hideouts and so on, with an arrow on it. The button's underneath the first few times. If one of them suggests somewhere, **D-pad right** puts it on the map.
- **They talk on the way** as well. Both can be switched off on the CONTROLS page of the phone.
- **Your office at the Pink Pelican** is the white ring to the right of the door (the cash icon on the map). △ goes in. Left and right pick tonight's act, D-pad up is how full the glasses get, □ empties the till. The night's added up at five in the morning.
- **THE MANAGEMENT** is the purple hat. Hold □, then OUTFIT.

## The whole story

All 24 missions, start to finish. START, then R for **STORY**: left and right change chapter.

- **Chapter 2, PAID:** Family Business (Sonny's gun truck), Noise Complaint and One Star (Deacon), Officer Material (Ortiz), Good Energy and Silent Retreat (Sage), Prime Cut and Closing Costs (Richie).
- **Chapter 3, OWED:** Couch Surfing (Mo), Recognizable (Ortiz), Open House (Lionel), Encore (Deacon), Something in the Water (Gran and Sage), Tips Welcome (Val), Graduation and Last Call (everybody).
- **SELECT is the odd button out** on some of them: the siren, Mo's soup, Deacon's bass. The card in the corner always says.
- **Die on a floor of Homeli tower** and you start again on that floor.
- **What people do for you afterwards:** Mo's stove in the parking lot fixes you up. Ortiz sells favors at the station ($2,500: next time you're busted you keep everything). The Saints leave you alone. Spray & Pray is half price. Val keeps everything she makes. At the very end the whole street pays you rent every morning.
- **STORY OPENS IT** now locks guns online, vans, turf wars, hideouts, police work, farms and labs, boats, the Moo Palace and banks until somebody's shown you how. ALL OPEN is still how it starts.

## Chapter one

- **All eight missions of chapter one are in,** with a new opening. Start a new game to see it from the top, or find them on the phone: START, then R for **STORY**. An old save keeps what it's done, and Richie, Mo and Lionel have work for it.
- **The people:** Richie (R) and Val (V) are at the Pink Pelican, Val's on the pier after that. Auntie Mo (M) is at Lucky Bowl, Gran (G) at Ferro Towing, Lionel (L) by the pier. Somebody texts you when there's a new one.
- **They're standing there.** Walk up to whoever's under the letter and press TRIANGLE. The noodle run has people waiting on the corner, too.
- **Under a SPRAY & PRAY the roof rolls back** so you can see your car.
- **Val's stage:** the pink shoe on the map, outside the Pelican. Left stick keeps her up. X spin, TRIANGLE climb, SQUARE hang, CIRCLE floor, L listen. The front row show what they want. Different moves in a row pay more. **R takes a bow and keeps the money;** fall and it's Richie's. Better nights open worse costumes.
- **Kirby's yours from the start,** but in STORY OPENS IT she stays at home till Lionel gives her his old partner's harness.
- **Val's in the third slot now.** Her body's `assets/nexa.mdl` (the file kept its old name), made from the model you sent with `tools/val.py` and `tools/wear.py`, and she's an outline in the scenes (`tools/art/val.png`, `valshoe.png`).
- **ALL OPEN / STORY OPENS IT** on the STORY page still decides whether the city's all there or opens up a mission at a time. ALL OPEN is how it starts.

## The home stretch

- **The save menu is the Vita's own.** The same one the games off a cartridge use: pick a slot, it asks, it saves. SQUARE at home to save, LOAD GAME on the title screen to load
  - If the Vita won't put it up, the game asks the same things itself on a dark blue screen, and says in the bottom left corner what the Vita's answer was. A photo of that corner is all it takes to fix. Blank screen? Hold **L and R** for two seconds. `ux0:data/SanFerro/log.txt` has the whole story
- **The mini map's made for walking now.** On foot it comes in close and has the buildings on it, so it looks like what you're looking at. Your pin's the big one with a ring round it. Everything else off the edge is small.
- **Arrows on the ground** are there if you want them, but they're off: the map does the job. Phone, CONTROLS, ARROWS ON THE GROUND.
- **Over the map:** which way at the next corner, how far that is, what the road's called, and how far there is to go.
- **100% is a real thing.** Every bar on the STATS page counts, the save menu says the same number, and there's something at the end of it.
- **A crash and a leak, gone.** Opening a menu just as a car went over the top of a hill could take the game down. Seeing the whole city used up memory it never gave back.
- **Quieter.** It doesn't tell you you're out of breath every ten seconds, or that you lost something you never went after. Barge a gangster once and he tells you about it. Twice is a fight.

## From your play test before that

- **Fast cars drive like fast cars.** Richie's Vela GT, the Ragazza, the Cruiser and the rest of the quick ones stop shorter, turn tighter and don't slide unless you ask them to. His is tougher too, and he left the keys in it.
- **Kirby's a good dog with better aim.** One of them at a time, off his feet, and then she needs a moment. He gets up again. She lends you one life, and wants a nap before she'll do it twice.
- **Hotwiring is done by hand.** Spin the cover off, plug three wires into their own colors with the stick (or a finger), spin it over. There's no clock. Three wrong ones set the alarm off. A car you've wired stays wired.

## Cops and paramedics with a life of their own

- **With no stars, watch them.** Eight things the police get up to: a donut break on the hood, a parking ticket and the man who's got it, a sobriety line, a foot chase, a nap in the cruiser, dancing till somebody looks, selfies, a stroll. Three for the ambulance: a call-out with the paddles, lunch, and a stretcher that's got away down a hill. People stop, film it and have opinions.
- **You can join in.** Floor the thief: $60. Stand in front of the stretcher: $75. △ at the donut box takes one, and they're counting. △ by a paramedic with a hand free patches you up for $40.
- **Somebody really hurt** gets a real ambulance, and gets up again.
- **Point a gun near a cop** and he asks, then he tells you, then it's a star. Put it away in time and nothing happens.
- **Sirens clear the road.** Traffic pulls over for police, for ambulances, and for you if you're driving one.
- **Quicker to start, smoother to drive.** It reads the memory card and builds the city at the same time, and new blocks are built on another core while you drive. The city's the same, to the last window.

## The story, and a map you can read

- **Each one teaches something** on a card in the corner: fighting, driving and saving; hold-ups; dealing. Go down in the middle and ✕ starts it again, with nothing taken off you.
- **STORY** is a new page of the phone (START, then R). It lists chapter one, takes you to a job, lets you play one again, or skip to one. **□** there switches the city between ALL OPEN (how it starts) and STORY OPENS IT.
- **Map colours say what a place is for:** orange story, gold earn, green deal, purple sell, blue spend, pink fun, white yours, red trouble. SELECT (or a tap on the key) shows one colour at a time.
- **New places:** the Pink Pelican on Pier Row and Lucky Bowl in the Lantern District. Home is now the blue door next to Lucky Bowl.

## The south, and the back way round

- **Alleys** are the dashed lines on the map. They all go right through, on foot or in a car, and the camera comes in close while you're down one. The bins are worth a look (TRIANGLE).
- **High streets:** eight of them south of the middle. Look for the gates over the road.
- **New places:** a motel, a drive-in, a skatepark, a wrecker's yard, a flea market, crazy golf, two big empty lots for drifting, and more. They're all landmarks on the map, and the cars parked at them are real.
- **Kirby** has her own model now.

## Swords, guns, cars and a cat

- **Katana:** sprint and keep tapping R. Every hit in a run counts, and the run pays when it ends. It sends bullets back.
- **Weapons:** hold SQUARE. Three rows: what you swing, what you shoot, what you throw. HOLD R to aim a throw, let go to throw.
- **WEB** (phone, last tab): LEMONLOT for cars, PEW & SONS for guns by drone, SKIPLIST for things nobody needs.
- **The Moo Palace:** the pink cow on the map, down south. TRIANGLE in the ring to start. Walk out of the gate between rounds to keep the pot.
- **The sisters:** D-pad → twice for the obvious order. Hold L and press D-pad → to send them somewhere, or at somebody. They fight with what you're fighting with, and pick each other up.
- **Kirby:** follows you, knocks one of them over now and then, rides in the car, and can't be hurt. TRIANGLE when it's quiet to pet her. Her cat tree is in the safehouse.

## Sneaking about

- **Tap ○** to roll, **hold ○** to crouch. She stays down, through rolls too, until you hold it again or sprint. Crouched you're quieter and harder to spot.
- **Grab somebody:** crouch, come up behind them (or behind anybody with their hands up), △. Then △ puts them to sleep, □ empties their pockets, R shoves (gun out: R shoots, L shoves), ○ lets go. Left stick back drags them. While you've got them nobody shoots, for about 16 seconds. The bar is your grip.
- **Sprinting (✕)** at a parked car's bonnet or boot slides over it; into people shoulders through them. **△ in a moving car** jumps out.
- **Back doors:** 25/8s, pawn shops and jewellers have a staff door in the alley behind. △ starts the **snap gun**: R snaps the pins up, and for a moment they're all above the line and it goes green: L turns it then, and two of them stay up. Turn early or late, or snap again before they've settled, and it jams and drops one. Hammering the buttons won't open it. □ kicks it in, ○ gives up.
- **Inside:** hold △ at the alarm box, then at the desk for the tapes. L whistles: the clerk comes to look, and out on the street people stop and turn round. △ behind somebody while crouched puts them to sleep. Leave unseen for a clean-job bonus.
- **Locked cars:** △ at the door. Feel along with the left stick, push up when it catches. □ breaks the window and sets the alarm off.

## Visual pass: people, streets, HUD

- **The people** (`src/cast.cpp`, built by `tools/cast.py`) - 39 kinds of San Ferran, each a proper rounded body with a 15-bone skeleton, put together from about 180 pieces (bottoms, tops, heads, things to carry) and hundreds of colours, so no two look the same. Cops, the SWOT team, FYI agents, soldiers, gangs, shop clerks and bank staff have their own clothes. Two clean tones like a comic panel and an ink outline that stays about a pixel wide.
- **In-betweens** - `Carry` in `src/model.h` hands each bone's leftover movement to the next clip, so nothing fades or pops. `src/animator.h` adds leaning, breath and eyes on top. Clips for the sisters are written in `tools/clips.py` and put into the models by `tools/addclips.py`.
- **Swapping a model** - put a different `assets/nexa.mdl` (or `neato`, `nyx`) in place, same bone names. Then `python3 tools/squeeze.py`. Missing clips are borrowed from Neato's and refitted to its proportions (`Model::adopt`), its height is matched, and the mask is sized to its hair.
- **How they move** - 52 clips from `tools/cast_clips.py`, blended by how fast they're really going: several walks, a jog, a run, a panic. They chat with their hands, laugh, text, phone, dance, cower, put their hands up, get knocked down either way and get up again. Umbrellas come out in the rain. Four breeds of dog.
- **What they cost** - no more than the old ones: vertices that move together share one matrix, colours come from a small table per person, faces only up close, and the lot goes to the screen in two draws. People built into the scenery (sunbathers, audiences, the wedding) are a lighter version in `src/people.inc`.
- **In Blender** - `blender -b --factory-startup --python tools/cast_blend.py -- assets/cast.bin "San Ferro People.blend" sheet.png` builds a file with everybody dressed, rigged and named, and every move as an action.
- **Sun and shade** (`src/sunlight.inc`, `src/weather.cpp`) - every shadow in the city follows the sun from east to west and stretches out morning and evening; then it's the moon's turn. The shapes are also marked in the picture's stencil, so the sunny side and the shade get their own colours, and whoever walks into the shade goes dark with it.
- **Night** (`src/nightlight.inc`) - street lamps, shop windows, awnings and headlights light up whatever they fall on, people included, and bring its own colours back. Lamps come on a few at a time and the old ones stutter. Windows go on and off one by one through the evening.
- **Weather** - fog comes in as banks that slide between the buildings; rain makes the ground dark, then fills puddles that grow and dry up; tyres throw spray; wind gusts lean the rain and blow leaves and rubbish about; lightning turns the night into day for an instant. The bay takes its colour from the sky.
- **Streets** - kerbstones with an ink edge wherever road meets pavement, plus patched asphalt, cracks, manholes, oil drips and storm drains on the roads. All baked into the city mesh.
- **HUD** - crew chips restyled in the HUD's ink style, each with a colour avatar and an hp track that turns amber when low. Big comic titles (district names, WASTED/BUSTED) take 6 text passes instead of 18.
- **Model sheet** (debug): `lineup 1|2|3 [heading]` stands rows of civilians / cops and gangs / poses beside you, and `camh N` pulls the camera in.

## Look + speed pass (Chinatown Wars research)

- **Ink on every building** - Chinatown Wars outlines everything in black. Buildings now get ink on all four corners (both faces, so it holds as the camera swings round), along the line where walls meet the pavement, and round bare roof edges. It's baked into the city mesh, so it costs no extra draw calls.
- **Outlined HUD text is one quad per letter** - the ink outline is baked into the font texture instead of drawing every letter nine times. Same look, a ninth of the text geometry.
- **`SF_GPROF=1`** prints where render time goes each 150 frames (world, shadows, peds, cars, weather, night, fx, haze, HUD), plus a HUD breakdown.

## Crew orders: hold fire, shotgun seat, getaway driver, GRAB LOOT

- **Hold fire on cops** - hold D-pad right, circle (shows whenever you're wanted). Partners keep shooting gangs and anyone who jumps them, but leave the cops alone so the stars don't climb. A blue chip on the crew strip shows it's on.
- **Switch seats** - in a car with a partner, hold D-pad right, cross: they take the wheel at any speed and you slide over to ride shotgun. Square swaps back.
- **Character switch mid-chase** - driving with a crew member riding along? Switch to them and you land in the passenger seat: the character you left keeps the wheel and drives the getaway while you shoot. Switch back and you're driving again.
- **Riding shotgun** - your gun comes out on its own and locks onto the nearest chasing cop car, cop, gang member or armed attacker with a clear shot. Push the right stick toward a side to pick another, R to fire (hold for automatics).
- **Getaway driver** - partners drive flat out away from the cops: they plot escape routes off the chase, break sideways when cut off, thread round roadblocks, traffic and trams, and back out and turn round at dead ends. Once the stars are gone they ease off and drive you home, or to your waypoint. Your ride is as tough with them at the wheel as it is with you.
- **GRAB LOOT** - on a job, hold D-pad right, square. The partner works the place on their own: registers, jewel cases, teller drawers and open vault trolleys, all into their own bags (they wait by the counter if the cash isn't out yet). Square again tells them to stop.

## Cops, civilians + crew

**Cops follow Chinatown Wars' ladder.**
- **1 star:** cruisers tail you at a distance (no ramming). Officers on foot use the nightstick and try to cuff you.
- **2 stars:** they shoot, ram and try to run you off the road.
- **3 stars:** the chopper joins, roadblocks go up, and SWOT Enforcers arrive. They're black vans that take more to stop, with SMG teams.
- **4 stars:** FYI agents in black Velas (fast, a bit easier to stop), wearing suits and carrying SMGs. Spike strips appear.
- **5 stars:** more units, sent faster, and the chopper's marksman.
- **6 stars:** the army arrives in olive trucks that are very hard to stop, with soldiers carrying SMGs and shotguns.

Officers on foot surround you instead of lining up, and sidestep while they shoot. Takedowns still only count
when you ram; shooting them out doesn't count.

**Civilians.**
- **Witnesses:** when no cop sees a crime, whoever did pulls out a phone. A red phone appears over their head and a
  "!" on the radar. Floor them, run them off or mug them before they finish the call and it never gets reported.
- **Tough guys:** one in five fight back. Punch one and he gets up swinging. Jack some drivers' cars and they come
  after you ("HEY! THAT'S MY CAR!").
- **Armed civilians:** one in twenty carries a pistol and shoots back when gunfire breaks out, or when you point
  a gun at him.
- **Muggings (GTA 6):** aim at a civilian and they put their hands up. Keep the gun on them and they drop their
  cash for you to grab. It's a 1-star crime if someone sees.

**Crew.**
- They go after whoever's attacking you before anything else.
- In a gunfight they take cover behind the nearest car.
- They step aside rather than shoot through you.
- They floor an unarmed brawler instead of shooting him.
- They call out where trouble's coming from ("NYX: COPS ON THE RIGHT!").
- They heal up between fights.
- At 1 star they don't open fire on the cops (it's cuffs, not bullets yet).

## HUD: GTA 6 layout, Chinatown Wars ink

- **Top-left vitals:** thin bars with icons, as in GTA 6. Health is pink with a heart and a divider (anything past
  it is bonus health). Stamina (bolt) only shows while you're using it, and car health (car) while you drive.
  The bars fade out when you're healthy and nothing's going on.
- **Top-right, top to bottom:** clock; cash next to a green card; the bank next to VENMOO's blue "V"; stars (hidden
  until you're wanted). Stars are red while the cops can still pick you out by something, and gold once you match
  nothing. Below them, red circles show what they've got on you (outfit, car, partner, face), with the CTW
  takedown counter beside them. Then the ammo count over the weapon, then bags. Unarmed and calm, the weapon box fades.
- **Minimap:** a rounded rectangle bottom-left, as in GTA 6. A pink GPS line and live distance tab lead to your
  waypoint. A pulsing pink search area shows where the cops are hunting, and a red patch shows lingering heat.
  Your arrow sits in a black disc. The rim still flashes red and blue while they can see you (CTW).
- **Prompts:** white words with real button glyphs (green triangle, red circle, blue cross, pink square, L/R
  pills), bottom-centre, instead of "TRIANGLE:" text in a box. Menu footers use the same glyphs.

## Money, police memory + van jobs

**Pocket cash vs the bank (GTA 6).** The green number is cash on you; die or get busted and it's gone. The bank
is safe and has no limit. Each crew member carries their own pocket cash, up to $50,000 each. Anything over that
drops as a cash pile ("$" on the radar, kept for a day): switch to someone with room and walk over it. About 100 ATMs stand on curbs all over the city (green "A" on the radar points to the nearest one):
TRIANGLE to deposit or withdraw. Shops take cards (pocket first, then the bank). Laundered robbery cash goes
straight into the account. Hospital bills and fines now come out of the bank.

**VENMOO at dealers.** In the trade screen, SQUARE switches between CASH (pocket) and VENMOO (the blue app with
the cow). VENMOO deals go to and from the bank, minus a 2% fee, and every payment leaves a paper trail that makes
a police setup more likely for a few days. Memos are public. Don't write "NOT DRUGS". One dealer in five is cash only.

**Hats + glasses, and what the cops know.** Threadz sells hats (ball cap, beanie, bucket, trucker, cowboy, top
hat, fisherman, gold crown) and glasses (shades, aviators, nerd specs, star shades, ski visor, 3D glasses). Hold
□ and pick OUTFIT anywhere to swap them on the spot, which is how you stop matching the description. Icons left of the stars show what the police have:
your look, your car, your partner, your face. Lit means you still match; struck through means you've shaken it.
- Change your look or car while they can't see you and passing cops have to get much closer to pick you out,
  and the stars cool off faster.
- Lose them and the area stays hot for a couple of minutes (red patch on the radar, "AREA STILL HOT"). Extra
  patrols work it, and a cop who spots you there looking the same gets a long look ("?"). Stay in sight and
  you're wanted again.
- The plate stays on file a while longer: a respray at Spray & Pray clears the car.

**Van jobs (Chinatown Wars).** Pew & Sons trucks (blue star on the roof) and gang product vans (their colour
striped on the roof) drive around. Jack one, lose any cops, and drive it into a purple lockup ring (five round the
city, "L" on the radar). TRIANGLE to crack it: torch the doors by holding R and keeping the right stick on the
spark, or crowbar the van by pumping the left stick, then pick a panel. Loot goes to the stash: gun crates and
ammo, a gang's product, or marked bills. Sometimes it's empty.

**Tails (GTA 6).** A gang's supply van ("V") drives its load to one of their stash houses. Follow it in without
riding its bumper and that hideout gets a fresh load: double the safe, double the crates. The armoured truck
("$") runs cash to a bank on the delivery schedule. The vault is open while it unloads, and if you tailed it
there the trolleys are 50% fatter. A meter shows your distance and how suspicious they are. Get made and the van
bolts, or the truck calls off the drop. You can jack the security truck too: 3 stars and a 40-second tracker.

## The overhaul

A 5-agent pass over performance, graphics, gameplay and the world. Measured with `SF_PERF=1` (render/update ms, draw calls, triangles) on the same three bench routes:

| | before | after |
|---|---|---|
| draw calls / frame | 200–340 | 48–66 |
| triangles / frame | 50–80k | 5–9k |
| render (desktop harness) | 12–26 ms | 6–16 ms |
| simulation step | 0.22–0.35 ms | 0.06–0.12 ms |
| biggest piece of chunk streaming | up to 16 ms in one frame | ~0.3 ms per step, time-budgeted |
| boot | 75 ms | 53 ms (and no second read of the 8.9 MB model) |

- **Render:**
  - Chunks are split into culled 32 m tiles, and neighbouring tiles merge into one draw.
  - The sea is only drawn where there's water.
  - Streaming is broken into small steps with a time budget and builds ahead in the direction you're moving.
  - The HUD is batched (150+ draws down to about 18).
  - Cars, peds, shadows and glows are frustum-culled.
  - Car outline and body share one buffer; character poses are cached; cable-car rails are culled in pieces.
- **Simulation:**
  - Collision uses a grid per chunk instead of testing every box.
  - `carById` uses binary search, and car-car collision finds pairs by sorting.
  - Ped mesh building is about twice as fast, and the stunt-ramp height lookup is a grid.
  - Cruisers left far behind in a chase are replaced closer in.
- **Graphics:**
  - Time-of-day colour grading: golden hour, purple dusk, readable indigo night.
  - Chinatown Wars-style water with shore foam.
  - Wet-street reflections and lightning in storms.
  - Lightbar, muzzle-flash and fire light on the ground.
  - Speed streaks, a heartbeat throb at low health, and animated wanted stars.
- **World:**
  - Ferro Creek, which you can jump at the "bridge out" streets.
  - A Transamerica-style pyramid, Ferro Tower, a Coit-style tower with hill stairs, and a pier ferris wheel.
  - Bridge lamps and a toll plaza, a windmill and a conservatory.
  - Pagoda roofs and market stalls in Lantern, murals and flag strings in Mission, and a Painted Ladies row.
  - Container cranes on the docks, a beach with towels, umbrellas and lifeguard towers, and building sites with tower cranes.
  - 18 stunt ramps, a hideout for every gang, and boats at the marinas when you arrive.
  - Four safehouse room themes: walk-up, loft, waterfront warehouse and penthouse.

## Play-feel pass

**Driving:** cars have weight: the engine winds up, the brakes bite in, the nose dips and the body leans. **Drift:** turn and tap ✕ (handbrake) at real speed (45 km/h and up; heavier cars need more). The back comes round the front, rear-wheel-drive style. A Vela hangs right out, a cab slides, a van only steps out a little. Drifting pays nothing and fills nothing: it's for fun and for corners. There are two ways to hold one. The easy way: gas and stick into the corner. The GTA 6 way: come off the gas, turn in and hold ✕, let go the moment the back moves, steer the other way and give R short presses. She stays sideways as long as you keep tapping, and the stick widens or tightens the line. Stick to the middle and floor it, and she snaps into line with the street (`straight` in `drive()`); stop tapping and she just comes in. Keep ✕ held and she goes right round. A dab of L while turning flat out also starts one. From a standstill, R + ✕ + stick is donuts, and the camera holds still for them. **Drift setup:** $5,000 at Spray & Pray, on a car that's yours: starts lower, goes further, lasts longer, and stays on the car. The phone's HOW TO page has it a step at a time (GO SIDEWAYS). See `drive()` in `src/vehicle.cpp`; `drivetest` in a test script prints how each car stops, turns and slides.
**Fighting:** ✕ is sprint, R is the fist. Jab, jab, big one. A red **!** means he is about to swing: hit him first (counter) or roll through it (◯ twice). Punch at a sprint for a clothesline. With a gun, hold your aim on one target until the ring turns gold: the next pistol shot counts more than double.
**Camera (`src/main.cpp`, `src/look.cpp`):** Chinatown Wars style. It keeps turning until you're heading up the screen, on foot and in cars; D-pad ← snaps it behind you at once. It follows the way you're travelling more than the way the nose points, so a drift doesn't whip it round. It never zooms out by itself for a landmark: a prompt offers the view, hold D-pad ← to take it. Beside tall towers it leans further overhead so nothing blocks you. In an alley it comes down to about three quarters of the height (`world::tight`, how shut in you are) and goes back up when you're out.
**Lock-on (L):** with a gun out, tap **L** to lock the best target ahead (red ring). Tap again to cycle clockwise; threats come first (cops when you're wanted, angry gang members). **R** fires at the locked target. Push the right stick well away from the target, or walk off for a few seconds, to let go. Right-stick aim assist now stays on the target it has instead of flicking between two. Next to a partner and not aiming, L still talks to them. Kills knock people back by the weapon's punch.
**Cops can only see what's in front of them:** buildings block their line of sight, so crimes behind a wall go unwitnessed.
**Losing the cops (GTA-style search):** when no cop can see you, the stars blink and they search outward from where they last saw you, guessing you kept going the same way. The chopper's searchlight sweeps that area, and it only locks on again if the light finds you. Stay unseen and you lose a star at a time, faster once you're well clear of that spot. **SPOTTED!** resets the clock. Right after a crime, dispatch talks them onto you for a few seconds.
**PIT manoeuvres (3+ stars):** cruisers line up on your back wheel and cut in to spin you out.
**Spike strips (4+ stars):** roadblocks lay spikes 20 m short of the cars. Shredded tyres mean a lower top speed, less grip and a wandering car until a Spray & Pray.
**Partners:** they walk round walls and parked cars instead of into them, sprint to keep up, hold their spot when you stop, and stay behind the way you're heading (aiming doesn't send them running round you). Lost partners reappear just off screen.

## Safehouse rooms

Walk through the door of a safehouse you own into a little 3D room seen from a fixed camera, the way Chinatown Wars does it. Walk up to things and press △:
- **Couch:** save, or sleep 6 hours (heals you and lets the heat die down).
- **Stash box:** the shared stash, the same one in every safehouse.
- **Wardrobe:** wear anything you've bought at Threadz or Clipperz, for free. Any crew member can wear it.
- **Whiteboard:** your progress board.
- **Trophy shelf:** gold cups for gold job ranks, plus the Key to the City for owning every safehouse.
- **Your crew have lives.** Anyone not out with you is at home some of the time and out the rest: Nyx at the arcade or the club, Val at the salon and then on shift at the Pelican, Neato down at the pier. The map and the crew wheel say where. **Go there and she's there:** △ says hi and she comes along. Start trouble next to her and she joins in.
- **At home they're busy:** gaming on the couch, asleep on it, the arcade machine, dancing, yoga, pizza on the floor, the plan, the mirror, Kirby. They come and go while you're in. Talk to one to **play as her**, do **her hair and clothes**, or **head out together**.
- **Hair dye is for everybody:** buy the bottle once at Clipperz, then use it on all three from the wardrobe (**R** for the next girl). The black parts stay black.
- **Door:** pick who comes out with you: **go solo, bring everyone, or bring just one**. Anyone left behind stays home; call them later with MEET UP (hold D-pad →).

Partners who were right behind you follow you in. While you're inside, the city waits.

## Phase 7: gangs, hideouts, GTA 6 bags, stick minigames

**Gang turf** (the PDA map shows who owns each district; a tag under your weapon shows whose turf you're on)
- Six gangs hold the city's districts, and their crews hang on the corners in their colours. Leave them be and they leave you be. Hit one and that gang shoots on sight on its own turf for a few minutes.
- **Turf wars:** drop 8 of a gang's soldiers on their own turf and they declare war. Survive three waves and the district is yours ($1000). Your turf pays a daily cut ($250 per district), and your own corner boys hang there.
- **They'll try to take it back:** some days a rival moves on one of your districts. Get there within 6 game hours and drop the attackers, or lose it.
- **Drug territory:** dealing on your own turf pays 20% more and costs 10% less. Selling on another gang's corner heats them up, and sometimes they come to collect.

**Gang hideouts** (GTA 6's illegal operations; "G" on the radar once you've found one)
- Each one stays hidden until you're close: "ROBBERY OPPORTUNITY". Inside are 4–6 armed guards plus two on the door. Get seen or fire a shot and they all come at you.
- **Key valuables:** the safe, the product crates, and the gold watches and guns on the table. It only counts as robbed when you've bagged all of them. A guard may carry the safe code (hold △); otherwise **spin the right stick to drill it**.
- The product crates fill your bags automatically, and full bags leave the rest behind.
- Cops are slow to care about gang-on-gang noise, unless the shooting drags on. A cleared hideout restocks after 3 game days.

**Bags, GTA 6 style**
- Two bags max. **The second bag takes a hand: pistol or fists only** while you're carrying two.
- **Hold D-pad ↓ to drop a bag** (tap still switches weapons). Walk over it and press △ to pick it up.
- **Wasted:** your bags stay where you fell, marked on the radar, for a game day. Go back for them. **Busted:** the cops keep them.
- **Trunks only once you've lost the cops.**
- **Hand a bag to a partner:** crew wheel > GIVE BAG (TAKE BAG for one of hers), or △ right next to her.
- **Who buys what:** dealers buy street product (Smokes, Bootlegs, Fireworks, Pills). Fences buy Electronics, Jewelry and marked bank bills, each at their own rate, and the rates change daily, so check both fences.
- **Everyone carries two:** you and each partner can hold 2 bags apiece. Hand one over from the crew wheel. If their hands are full, they'll tell you.
- **The stash (CTW):** one stash box is shared by every safehouse you own, and it takes anything from your bags: goods, Electronics, Jewelry and marked bills. **STORE EVERYTHING** empties your bags into it in one go and launders any dirty cash.

**Stick minigames** (the touch minigames, redone the way Chinatown Wars did them on PSP)
- **Hotwiring:** spin the stick to get the cover off, carry each wire to its own color with the stick (or drag it with a finger), then spin again. No clock; three wrong ones and it wakes up.
- **Tattooing:** steer the needle with either stick. It inks while you push and is pulled onto the stencil line when you're close.
- **Dumpster diving:** flick the stick the way each of four arrows points before time runs out.
- **Drilling hideout safes:** spin the right stick.

## Phase 6: the open world

Like GTA 6 and Chinatown Wars, the city is the point. All of this is on the radar and tracked on the PDA's STATS tab.

**Side jobs** (get in the vehicle, press SELECT; each job has a gold rank with a perk)
- **Taxi**, overhauled: fares now come in types. *Rush jobs* tip big for speed; *nervous tourists* stop tipping at the first bump; *thrill seekers* pay for air; *groups* have two stops. The meter runs and passengers react to your driving.
- **Police car missions** (vigilante), overhauled: each call is a different crime. *Stolen cars*: beat one up until it gives up, then stop next to it to **arrest** for double pay. *Armed robbers* shoot back. *Street racers* come in pairs. *Gang hit squads* come for you.
- **Noodle run** (new; Lucky Bowl's Pico in Lantern, "N" on the radar): drive past customers slowly to hand over orders before they go cold, then go back to the shop to reload. Gold perk: stamina lasts twice as long.
- **Pew & Sons run** (new; the Bison at Pew & Sons, "A"): stop at each drop to unload crates while rival crews ambush the truck. Gold perk: 100 free rounds a day.
- **Tattoo parlors** (new, "I"): work a 5-customer shift as the artist. Trace the stencil with your finger on the touchscreen. Pay depends on coverage, neatness and speed; two botched jobs end the shift. 25 tattoos earns a 20% trade discount at Threadz and Clipperz.

**Cable cars** ("C"): maroon-and-cream cars run three loops through the hills and stop at each stop. Press △ to hop on, even mid-chase if one is slow enough. On board you get your breath back, heal, and can shoot from the running board; stay out of cop sight for a while and the heat drops. △ hops off.

**Stamina**: sprinting now drains a gauge under your health bar. Run it dry and you're winded until you recover.

**Chaos + collectibles**
- **Unique stunt jumps**: 10 wooden ramps on beaches, plazas and parks. Clear the distance for a bonus. Any big air pays a little.
- **Dumpster diving**: about 90 dumpsters around town. Press △ to dig for goods, cash, ammo, snacks, or a rat bite. Each refills daily.
- **Hidden packages**: 40 of them, visible only up close. Rewards at 10, 20, 30 and 40 (bigger bags, cash, ammo, $25k).
- **Rampages**: red skulls. Get N kills in 60 seconds with the weapon you're given.
- **Street races + time trials** (chequered flags, "R"): stop on a flag and press △. Races are $100 in, $800 to win, against three rivals. Time trials ask you to beat par.

**Owning the city**
- **Farms and labs** (orange on the map): two nurseries and two "cleaning suppliers" to buy. A nursery comes with a crop up: trim it yourself, or send one of the girls (about a game hour, she texts). It regrows in 12 game hours. Labs run batches and can take up to three hired hands. Rivals raid places with stock in them.
- **Group chat, bottom right**: two bubbles at a time. Crew wheel > HANG OUT to meet up, GO SELL to send her to a dealer with a bag.
- **Radio (`src/radio.cpp`)**: hold D-pad ↓ in a car for the next of eight stations. Volumes are on the phone's CONTROLS page.
- **Sound (`src/audio.cpp`, `tools/sound`)**: every sound is synthesised by the scripts in `tools/sound` (see its README) and packed into `assets/snd.bin` and `assets/radio.bin`. `SF_AUDIO_WAV=out.wav` records what a test script sounds like.
- **Cabs (`src/taxi.cpp`)**: a lit roof sign means it's empty. Hold △ on foot to hail the nearest one, or phone for one if there's none about. Get in, pick where to go, ride along or press ✕ to skip there. The fare depends on the distance. No cabs with the cops on you.
- **RIDE ME (`src/rideme.cpp`)**: the rideshare app, third page on the phone. Up and down pick where, left and right pick what in: CHEAP, NORMAL, SLOW (never over twenty), SIDEWAYS (drives like the girls do when you tell them to step on it, and doesn't stop for the police) or GOLD. Prices go up in the rain, at rush hour, in the small hours and when you're wanted. Your stranger's car has a pink light on the roof and a blip on the map; △ gets you in, ✕ skips the ride. Twelve drivers, each with a car, a rating and something on their mind: □ GO ON hears the rest of it, ○ SHH shuts them up. Then you rate them (and tip, or don't), and they rate you. Under 3 stars only the cheap ones come, under 2 nobody does until you send everybody a fruit basket ($400); 4.8 and up is 15% off. Hear all twelve out for $5,000. Test harness: `rideapp 3 1`, `ridebook 3 1`, `ridewith 0`, `ridestars 2.5`, `ridestat`
- **Map (START)**: right stick zooms, the left stick moves the cursor and it locks onto icons and names them, D-pad hops from icon to icon, ✕ sets or clears the waypoint, △ comes back to you. All three girls are on it, and on the radar.
- **Being driven**: the girls and cabbies follow the exact route the map draws (`pathDrive` in `src/traffic.cpp`), stop at red lights, and squeeze through a jam if they're stuck.
- **Phone (START)**: MAP, TEXTS, TRADE (stock and today's deals), MONEY (weekly books), PROPERTY, STATS, CONTROLS.
- **Riding along**: film camera (D-pad up to switch it off); crew wheel > STEP ON IT and she cuts up: flat out, in and out of the traffic, sideways round the corners. SLOW DOWN and she's a normal person again.
- **Hold CIRCLE while parked**: engine off, lights off, get down.
- **Cutscenes** are pixel art stills, one or two drawings per person. The drawings are plain PNGs in `tools/art/` (one drawn pixel = 4 on screen): edit any of them, run `python3 tools/mkpix.py`, build. Scenes are two tables in `src/comic.cpp`, the frames and the lines. To give someone new a part, add their PNGs and a name to `PIC`/`WHO` there. `tools/artgen/` is how the first set was made.
- **Businesses** ("$"): car wash, bait shop, laundromat, bar, arcade, towing yard, tea house, nightclub. Each earns per game day, and the safe holds three days of takings, so drop by to collect. Each can be upgraded once for +50%.
- **Threadz** (shirts, trousers) and **Clipperz** (hair colours): these recolour your character's actual texture, keeping the print and shading. Each crew member has their own look, and it's saved.

**Boats + jet skis** ("M" marinas on the waterfront): speedboats and jet skis are moored at the pier edge. They slide like boats, leave a wake, and you can only get out where there's somewhere to stand.

## Phase 5: the crew

Three playable characters, the three sisters: **NEATO**, **NYX** (short, black+yellow) and **VAL** (tall, purple). Each has their own model (`assets/neato.mdl`, `nyx.mdl`, `nexa.mdl`). Names and colours live in `src/crew.cpp`.

**The crew wheel.** D-pad → opens it and stops time. Point with a stick: ✕ her, □ both of them, △ play as her, L / R changes girl. **D-pad → twice** gives the obvious order without opening it. Hold L and press D-pad → to send them where you're facing, or at whoever you're aiming at. Switching far away (150 m+) while wanted, with no cop in sight, leaves the heat with the old character. Clockwise from the top:

| Spot | What it is | When things change |
|---|---|---|
| Top | SWITCH | |
| Top right | HANG OUT (she's not with you), WAIT HERE, FOLLOW ME | |
| Right | PICK ME UP: she brings a car and drives you to your waypoint, or home | in a car together: YOU DRIVE / I'LL DRIVE |
| Bottom right | GETAWAY: she waits outside, engine running | she's driving you: PULL OVER |
| Bottom | GO SELL | robbery or hideout: GRAB LOOT. She's driving you: STEP ON IT |
| Bottom left | HOLD FIRE / FIRE AT WILL | |
| Left | GIVE BAG / TAKE BAG, on foot or in the car (GRAB BAG if there's one on the ground) | somebody to fight, or wanted: ATTACK |
| Top left | SPLIT UP: she heads home | wanted: DISTRACT |

- A calm ride (YOU DRIVE, not wanted) obeys traffic and stops at your waypoint. If cops show up it turns into a getaway.

**Partners act on their own:**
- **Robbing:** they come in through the door, take a spot and hold the room. The clerk keeps filling the register while you crack the safe, runners get pinned to the floor, and guards they're watching surrender.
- **Fighting:** they shoot cops when you're wanted, plus guards and armed clerks. They ride along in your car and shoot out the windows.
- **Getaway driver:** they grab the car you last drove (or anything empty nearby, or turn up in their own) and bring it round to the street outside the store with the engine running. Hop in with △ next to it and you ride shotgun: **right stick shoots**, and they floor it to your nearest safehouse, running red lights if you're wanted. △ at low speed gets you out.
- **Downed, not dead:** stand over a downed partner and **hold △** to revive them. Leave them 30 seconds and they're taken to hospital ($150). Their bags stay where they fell, same as yours.

**Bags per character:** △ right next to a partner opens a bag swap with them. **They pick bags up too:** anything lying near you, without being asked (crew wheel > GRAB BAG for one further off, up to 45 m). You can see what each of them's carrying on her back and on top of her name. GRAB LOOT works in gang hideouts: they do the crates and the table, the safe's yours. PUT THE LOT AWAY stashes and launders theirs with yours. Busted or wasted, you only lose the bags of whoever got caught. The others scatter home with theirs.

## Robberies 2.0

Modelled on GTA 6's free-roam robberies, done Chinatown Wars top-down. Stores are now real rooms you walk into, with the roof cut away so the camera sees inside.

**Stores:** gas stations, 25/8s, pawn shops, jewelers (new) and banks, 30 or so across the districts.

**25/8 ("Open an extra day")** is the corner shop, and nearly every district has one. The till holds $40-$180 and the clerk isn't paid enough to argue: one star at most, once somebody's reported it. Stand at the counter and press **△** (don't aim at anybody) to shop instead: snacks that heal, an energy drink that lets you sprint for 45 seconds, a first aid kit, the mask, and **scratchers**. Gas stations sell the same.

**Scratchers:** six cards from $5 to $100, each with its own rules and a top prize of $5,000 to $25,000. Rub the foil off with a finger, or move the coin with the **left stick** while holding **✕**. **△** scratches the lot, **○** has the clerk check it for you. They give back about 70% over time and each shop only gets a few a day.

**How a hold-up goes**
1. **Mask up (optional).** Buy one at a 25/8 counter ($60, unarmed) and press **○** to wear it. Unmasked, the store camera and anyone who sees you can identify you. Shoot out the camera (it has a blinking red light) to wipe the footage.
2. **Hold the clerk at gunpoint** (aim at them). The hold-up starts and they put their hands up.
3. **Keep them covered.** The register only fills while you aim at them. **L** shouts, which speeds them up and puts runners on the floor. Look away and they stall, then either hit the silent alarm or pull a shotgun. Pawn shop owners are the most likely to fight.
4. **Customers** either hit the floor or run outside to call 911. Punch a caller to knock the phone away. If you leave people cowering unwatched, they'll eventually make a run for it.
5. **Grab the cash bag** off the counter (**△**). If the clerk is down, hold **△** to smash the register for less.
6. **Safe in the back office.** Each store's code is on a note: on the office desk or dropped somewhere nearby outside, shown as a glowing scrap of paper. With the code, hold **△** to dial it. Without it, crack the dial: spin the **right stick**. The dial is white when you are far off or not touching it, turns greener as you get close, and goes bright green on the sweet spot; hold it there until it clicks, three times. **○** gives up.
7. **Hostages.** Press **□** next to someone with their hands up or cowering. While you hold them, cops won't shoot or arrest you, but you can't sprint. **□** lets them go.

**Heat**
- Nothing is wanted until someone reports it: a witness's call, the silent alarm, a guard's radio, or the jewelry and vault alarms.
- Then gray stars and a **police ETA** countdown. When it hits zero the stars go live.
- If you're still at the store when they arrive, they surround it.
- If you're masked, unseen and 120 m+ away when they arrive, the response mostly misses you.
- Unmasked robberies get your face on file. For 6 minutes any cop who sees you starts a 2-star chase.
- Masked robbers can take the mask off out of sight while wanted to go **incognito** (-1 star, once per job).

**Jewelers:** smash the six display cases (punch or shoot) for jewelry. The alarm goes off at the first smash.

**Banks**
- Aim at the two guards before they draw to disarm them.
- Cover the tellers: if one goes uncovered too long, they hit the alarm.
- Get behind the counter through the staff gate at the right end to empty the three teller drawers.
- Crack the manager's safe in the back left.
- **The vault** (back right) only opens while the armored truck is delivering: every 4 hours, 50 minutes at a time. The bank blip flashes gold when it's open, and the vault door shows the next delivery time.
- Stepping in sets off the alarm: 30 seconds and 4 stars. Each cash trolley fills a whole bag with $12–18k in **marked bills**.

**Dirty money:** register, drawer and safe cash rides in your bags as dirty cash. Walk into an owned safehouse to launder it. **Marked bills won't launder:** take them to a **fence** (white **M** on the radar, at Pier Row and the Mission) for 65%. Busted or wasted, it's all gone, same as goods.

Each robbed store closes (shutter down) for a day.

## Polish pass

Everything got a Chinatown Wars-style overhaul: dark ink outlines, bold flat colors, and a comic-book HUD.

- **Look:** textured ground and roofs (asphalt, paving, grass, gravel, planks, sand), brick and concrete facades, and smoother bay water. Cars, Neato and pedestrians get dark ink outlines.
- **Neato:** 9 new animations. She aims at what she's shooting with the gun in her hand, jabs, leans into a sprint, puts her hands up when busted, celebrates, laughs and shrugs, and fidgets when idle.
- **Cars:** more detailed bodies. Two new models: the **Pico** hatchback and the **Bison** pickup, which has a 4-bag bed. Brake lights show day and night, and head and tail lights glow after dark. Traffic floors it away from gunfire.
- **Police:** a **chopper** at 4+ stars. Its searchlight counts as cops seeing you, it shoots at 5 stars, and shooting it down counts as 2 takedowns. **Roadblocks** go up ahead of you at 3+ stars.
- **Weather:** San Ferro fog (mornings and some evenings, thicker by the bay), rain showers with wet roads, and an overcast/clear cycle. A small icon by the clock shows the current weather.
- **Sound:** all sounds are synthesized at runtime (no audio files): guns, punches, explosions, crashes, engine, tyre squeal, sirens, chopper, water cannon, cash, menu sounds, popup chimes and the WASTED/BUSTED stings.
- **Streets:** pedestrians get hats, hair styles, coats, suits, bags, phones and dog walkers. They chat in groups, check their phones, flinch when hit, duck near gunfire and scatter.
- **City:** hydrants, benches, bus shelters, phone booths, planters, street trees, painted-lady row houses in pastels with bay windows, shopfronts with awnings, fire escapes, water towers, rooftop gardens, helipads, cable car rails, waterfront palms, pier crates and moored boats, Lantern District lantern strings and a gate.
- **HUD:** comic WASTED/BUSTED screens, stacking pop-in popups, a rolling money counter, a health bar that flashes on hits, pulsing stars, a NOW ENTERING district card, a restyled radar and PDA menus, and smoother camera look-ahead and shake.
- **Effects:** explosion shockwaves and scorch marks, and brass casings from your guns.

**Vita performance is unmeasured.** Downtown in the rain is the worst case: about 67K world vertices, plus about 30K for pedestrians and their outlines, plus rain. If it's slow, these are the knobs to turn down:
- the pedestrian outline distance (`d2 < 60 * 60` in `peds.cpp`)
- the rain streak count (`weather.cpp`)
- the lantern-string chance (`world.cpp`)

## Phase 4: side jobs + robberies

### Side jobs
Get in the right vehicle and press **SELECT** to start (SELECT again quits). Hop out and you've got 10 seconds to get back in.

| Job | Vehicle | What you do | Gold | Perk |
|---|---|---|---|---|
| Taxi | Cabbie | Stop beside the waving fare, drive them across town before the meter runs out. Fast, clean rides tip more. A fare bailing resets your streak. | 25 fares in a row | Fares pay double |
| Vigilante | Cruiser | Take out fleeing suspects (ram or shoot). More suspects per level. From level 3 they shoot back. | Level 12 | Max health 150 |
| Firefighter | Engine | Hose burning cars with the **right stick** (works off the job too, and knocks people over). Leave a fire too long and it spreads. | Level 12 | Fireproof |
| Paramedic | Ambulance (new) | Pick up the patient, get them to San Ferro General. The clock gets tighter each level. | Level 12 | Health regenerates |

- Job vehicles always wait at their depots, marked on the radar: **+** hospital, **!** police HQ, **F** fire stations, **T** cab ranks.
- Starting vigilante in a cop car you just took wipes a 1-star wanted level (you're deputized). At 2+ stars, lose the heat first.
- Job records and gold perks show on the PDA's STATS tab and are saved.

### Robberies
28 stores across the city: gas stations, 25/8s, pawn shops and banks (**R**/**B** on the radar, gray = closed).

- Walk into the marker armed and press **△**. Stay inside while the bar fills. The clerk puts their hands up.
- Sometimes the clerk stalls. Press **R** to fire a warning shot, or nothing moves.
- The alarm brings the cops, and it gets worse past halfway. Banks pay $6k–$12k but bring 3–4 stars. Pawn shops also hand over hot jewelry and electronics.
- Leaving early keeps whatever's been bagged so far. Each store closes for a day after a robbery.
- **The cash is dirty and sits in your bag.** Get busted or wasted before you reach a safehouse and it's gone. Walk into any owned safehouse to launder it into your money.

### Also new
- **Hotwiring** (CTW): parked Vela GTs and Ragazzas want hotwiring, once each.
- **△ behind a car now only opens the trunk when there's something to move.** Otherwise it steals the car like you'd expect.
- New vehicle: **Ambulance** (shows up in traffic and at the hospital, registers at a Spray & Pray).

## Bags + trunks

Goods now travel in **bags**, not in your pockets.

- A bag holds a set amount of goods (and room for cash later). You carry **2 at most**. They show on Neato's back and hip, and on the HUD with their street value.
- **△ standing at the rear of a parked car** opens the trunk. Move bags between you and the trunk (Mule 6, Engine 0, everything else 1–2).
- **Busted = you lose every bag you're holding.** Busted inside a car means that car is **impounded with its trunk**. Your registered car gets released, but its trunk is gone.
- **Wasted = you lose every bag you're holding too**, plus a hospital bill. Bags already in a trunk or the stash are safe.
- Garages keep the trunk contents of stored cars. A personal car that gets wrecked is towed home, but its trunk burns.
- Bags, trunks and garaged cars are saved (save format SFS2; old saves still load).
- Ready for later: bags belong to a per-character slot (3 crew), so handoff between protagonists will plug straight into phase 5.

## Phase 3: property, the stash, Spray & Pray

- **Safehouses**: 17 across San Ferro. You start with the Lantern Walk-up; the
  rest cost $6,000–$15,000 (green marker = yours, yellow = for sale). Inside:
  **save**, **stash**, **sleep** (+6 h, full health).
- **The stash (CTW)**: you carry goods in a **holdall** (50 slots) and keep the
  rest in a **stash box** shared by every safehouse. Stash goods can't be lost;
  holdall goods are seized if you're busted.
- **Goods economy**: 6 goods in 3 tiers (Smokes, Bootlegs / Fireworks, Pills /
  Electronics, Jewelry). 48 dealers on street corners; 6 district gangs each
  dump one good cheap and pay well for another (see the PDA's turf table).
  Green prices are good deals, red are bad. Big deals risk a police setup (2★).
  **Tip-off emails** about cheap stock or big buyers expire after 2 days.
- **100 CCTV cameras** on the traffic-light poles: shoot them out to cut prices
  (up to −40%) and reduce raids.
- **Spray & Pray** (5 drive-through arches): respray + repair for $100, which also
  clears your stars if no cop saw you drive in (the clock jumps 3 hours, then
  probation); **register** a stolen car into a garage; **sell** up to 3 cars a day.
- **Garages and personal cars**: each garage holds 2 cars. Drive a registered car
  onto the blue garage marker to store it, and walk onto the marker to take one
  out. Wrecked personal cars get towed home.
- **Ferro Motors** (Market South): buy a Feroce, Cabbie, Mule or Vela GT in any
  colour, delivered and registered.
- **PDA (START)**: map with waypoint, mail, goods and turf, property, stats.
  Radar blips for safehouses, Spray & Prays, dealers, the dealership and the
  waypoint.
- **Save/load**: `ux0:data/SanFerro/save.dat`, loaded automatically on boot.
- **Wanted fixes from the research**: takedowns needed = your star count;
  cruisers wrecked by gunfire don't count (and add heat); probation (flashing)
  after losing a star; the radar flashes red/blue while police see you; busted =
  −10% cash plus your guns and holdall; wasted = a hospital fee, but you keep
  your guns.

## Combat + polish update

- **Guns**: Pistol, SMG and Shotgun. Aim with the right stick and fire with R;
  aiming soft-locks onto the nearest target (cops first when you're wanted)
  with a red ring. Tracers, muzzle flash, blood and sparks. Bullets stop at
  walls and damage cars, so you can shoot cruisers into takedowns.
  D-pad ↑/↓ switches weapons.
- **Drive-bys**: while driving, the right stick aims (a dashed line shows where)
  and L shoots.
- **Cops shoot back**: from 2 stars, cops on foot hold position and fire. From
  3 stars, cruisers shoot from the car. SWAT (4+ stars) carry SMGs. Shots fired
  near cops (or reported by civilians) raise your heat.
- **Pickups**: weapon and health pickups in fixed spots around the city
  (they respawn after 4 minutes). Dead cops drop pistol ammo.
- **Traffic lights** at every proper intersection: AI cars stop at red, and
  pedestrians cross on their signal.
- **Pedestrians**: body types, heights, hairstyles, caps, skirts, bags and
  elderly folks, plus SWAT in vests.
- **Driving feel**: fixed the physics so momentum carries through turns and
  handbrake drifts actually slide, leaving skid marks and tyre smoke. Smoother
  analog steering.
- **City detail**: hydrants, bins, newspaper boxes, benches, bus shelters,
  rooftop billboards, and neon blade signs and storefront strips that glow at
  night (Lantern District, Mission Flats, Pier Row, Market South). Nights are
  a little brighter.

## Phase 2: traffic, pedestrians, police

- **Traffic**: cars drive in right-hand lanes across the whole road grid,
  turn at intersections, and brake for cars, pedestrians and you. Cruisers
  patrol too.
- **Pedestrians**: low-poly locals walk the sidewalks (busier downtown), dive
  away from speeding cars, scatter at explosions, and go flying if you hit them.
- **Wanted system, Chinatown Wars style (6 stars)**: most crimes only count if
  a cop sees them (and civilians sometimes call it in). Pursuing cruisers
  navigate the grid to cut you off and ram you; from 4 stars, black SWAT vans
  join in. Cops get out and chase you on foot. Stay within arm's reach of one
  for about a second and you're **BUSTED**.
- **Takedowns**: wreck the number of cruisers shown under your stars to drop a
  star, or break contact long enough to lose them.
- **Damage**: cars smoke, catch fire and explode, chaining into nearby cars and
  people. Health and car-health bars; **WASTED** respawns you at the hospital,
  BUSTED at the station, and both cost money.
- **Carjacking**: △ on an occupied car throws the driver out (a cop driver will
  come after you). Punch with R.

## Phase 1

- **The whole city**, 4.6 km square and generated from code: 17 districts, the
  hills, the bay, piers, the Crimson Span bridge, and landmarks (the Spire,
  Signal Tower, the Crown mast).
- **World streaming**: 192 m chunks build and unload around the camera, and
  only the chunks the camera can see get drawn.
- **Neato** as the player, with her real Idle and Walk animations baked from
  her rig.
- **Six cars**: Feroce sedan, Cabbie taxi, Vela GT, Mule van, Cruiser (police)
  and Engine (fire truck). Arcade handling with handbrake drifts, and you
  catch air off the hills.
- **CTW-style camera**: steep overhead view that pulls back with speed,
  follows the car's heading, and rises above tall buildings.
- **HUD**: rotating radar, clock, money, and district name popups.
- **Day/night cycle** (1 real second = 1 game minute): street lamps, lit
  windows, headlights, and lanterns in the Lantern District.

## Controls

| | On foot | Driving |
|---|---|---|
| Left stick | move | steer |
| Right stick | aim (soft lock-on) | aim, and **L** shoots (fire engine: water cannon) |
| ✕ | sprint (hold, or tap: PDA > CONTROLS) | handbrake |
| ○ | tap: dodge roll (nothing hits you mid-roll). Hold: crouch, until you hold it again or sprint | nitro (hold); refills by itself in about 16 seconds |
| R | fire / punch | gas |
| L | whatever the tab at the top left says: lock on / next target, start a robbery, shout, whistle (crouched) | brake / reverse |
| △ | steal car, use, enter, pick up | get out / Spray & Pray / garage |
| □ | tap: reload. Twice: swap to your sword (once more for the gun). Hold: weapons page (time stops): weapons, mask, outfit. In a robbery next to someone cowering: hostage | tap: reload. Hold: weapons page |
| D-pad → | crew wheel (time stops): ✕ her, □ both, △ play as her. **Press it twice:** the obvious order | same |
| L + D-pad → | send them: that one, or over there | |
| D-pad ↑ | hold: mask on / off | film camera, when somebody else drives |
| D-pad ↓ | hold: drop a bag | radio page (time stops): point at a station to hear it, ✕ keeps it, ○ puts the old one back |
| D-pad ← | tap: center the camera behind you; hold: look at a nearby landmark | same |
| START | PDA | PDA |
| SELECT | debug overlay | start / quit a side job |

Buttons can be moved around in the PDA, on the CONTROLS tab.

Wheels: point with either stick and press ✕, or hold the button, point and let go. L / R changes sister on the crew wheel.

**Saving:** eight slots of your own plus one the autosave keeps to itself. Both only happen in a safehouse: SQUARE opens the save menu, and the autosave writes itself as you come in the door and again as you leave. Nothing's saved on the street; the map page says how long it's been. The title screen carries on from the newest (START) or lists them all (TRIANGLE), with NEW GAME at the end. Files are in `ux0:data/SanFerro/`: `save.dat` is slot 1, `save2.dat` to `save8.dat` the rest, `auto.dat` the autosave, each with the one before it as `.bak`. The code's in `saves.cpp`.

**Looks:** Threadz (tops, legs, hats, glasses), Clipperz (hair) and the wardrobe in any safehouse, all with a mirror. `tools/wear.py` works out which bit of each model is which and writes `assets/wear.bin`; run it again if a model changes, and add a line to its RULES for a new one. The dye is `wear.cpp`, the hats and glasses `hats.inc`.

**How to:** the last page of the phone (START, then L). Twelve lessons; ✕ shows you on the street, a step at a time. They're a table at the top of `guide.cpp`.

**Map:** START. Right stick zooms, or drag it with a finger; tap an icon to pick it, tap it again (or ✕) to set a waypoint. SELECT shows one kind of place at a time.

## Installing on the Vita

1. Every push to GitHub builds the game. Open the **Actions** tab, pick the
   latest run, and download **san-ferro-vpk** (a zip containing `san-ferro.vpk`).
2. Copy the VPK to the Vita and install it with VitaShell.
3. **Requires `libshacccg.suprx`** in `ur0:data/`. Most homebrew 3D ports need
   it too. If you don't have it, run *ShaRKF00D* once to extract it.

## Building

- **Vita:** done for you by `.github/workflows/build.yml`. The first run
  installs VitaSDK (about 5 minutes); later runs use the cache. Locally:
  `cmake -S . -B build && cmake --build build` with `VITASDK` set.
- **Desktop test build (Linux):** `make -f Makefile.linux && ./san-ferro-desktop`
  Keys: WASD to move, arrows to aim, Space = ✕, K = R, J = L, C = ○, E = △,
  Q = □, Tab = SELECT.
  Setting `SF_SCRIPT=file` plays back scripted input and takes screenshots
  (see the smoke test in the workflow).

## Assets

Kirby is `python3 tools/kirby2bin.py kirby_mesh.json kirby256.png FX_Kirby_eyes.png assets/kirby.bin`: her points, bones and pictures. Her movements are written out in `src/kirbyrig.inc`, the same numbers she was animated with.
The boot screen is `tools/mkboot.py` (it writes `sce_sys/pic0.png`, `assets/boot.bin` and the bubble's page), the map's pictures are `tools/mapicons.py`.

`assets/neato.mdl` is generated from `neato.fbx`:

```
python3 tools/fbx2mdl.py neato.fbx textures/ assets/neato.mdl --maxtex 512 \
    --anim Idle=Neato_Idle:10 --anim Walk=Neato_Walk:15
```

The tool bakes any of the rig's 29 animations by name. Current build:
`--anim Idle=Neato_Idle:10 --anim Walk=Neato_Walk:15 --anim Punch=Neato_Point:20 --anim Down=Neato_LaidRest:6 --anim Surprised=Neato_Surprised:12 --anim Aim=Neato_PointAtYou:12 --anim Wave=Neato_Wave:12 --anim Power=Neato_PowerPose:10 --anim Laugh=Neato_Laugh:10 --anim Shrug=Neato_Shrug:12 --anim Cross=Neato_Idle_ArmsCrossed:8 --anim Think=Neato_Think:8 --anim Talk=Neato_Talk:10 --anim Flip=Neato_HairFlip:12`. Add more `--anim` flags
as the game needs them (Wave, Point, PowerPose…).

Nyx and Nexa are exported to FBX with their actions baked, then converted with the same anim names and order as Neato:
`python3 tools/fbx2mdl.py nyx_game.fbx tex/ assets/nyx.mdl --maxtex 512 --q16 --face eyes:0,pupils:0,mouths:0,brows:0 --anim Idle=Neato_Idle:5 --anim Walk=Neato_Walk:12 ...`
(`--face` picks the expression cell from each FX_ strip: Neato is `pupils:1,mouths:1`, Nexa `mouths:1`; `--q16` halves the file.) When exporting: take textures from the model's own `textures/` folder,
**The current format is SFM4 (`--skel`)**: bones and skin weights instead of baked frames. Add `--skel` to the commands above (drop `--q16`) and the converter also appends the gameplay clips from `tools/clips.py`
(run, skid, strafes, guns, punches, falls, get-ups, death, car doors), solved for that sister's own proportions. Edit a pose there, reconvert all three, done. `src/animator.h` decides which clip plays when.
key the arms' `IK_FK` to 1 in every clip, and drop curves for the missing `eyes-base` bone from `Neato_LaidRest` or Blender skips it. Nexa's arm clips must be retargeted from Nyx's rig (different rest axes).
The game picks the mesh per crew slot in `selectModel()` in `main.cpp`.

## Roadmap

1. ✅ Engine, streaming, full district layout, Neato, cars and driving
2. ✅ Traffic and pedestrians, police and the wanted system
3. ✅ Safehouses with the stash, buying property, garages, Spray & Pray registration
4. ✅ Taxi, vigilante, firefighter, paramedic jobs with gold perks; robberies with dirty cash
5. ✅ Three-person crew: GTA 6-style partner menu (meet up, you drive, split up, distract law, pull over, speed up), L to talk, getaway driver, bag handoff, partner AI that reacts to the situation (Nyx's models still to come)
6. ✅ Missions: all three chapters, 24 of them
7. Bug hunt and polish pass over the whole game, story unlocks on. Final build by January 10

## Code map

- `sneak.cpp` snap gun + slim jim, `backdoor.inc` / `backdraw.inc` quiet robberies, `green.inc` trees + street furniture, `sea.inc` the bay, `paint.inc` road paint + graffiti
- `lots.inc` the prop-stage kit (`Set`) and back yards, `roofs.inc` / `roofs2.inc` rooftop scenes, `shore.inc` / `shore2.inc` landmarks round the edge and in the park, `inside.inc` what's inside the shops, `landmarks4.inc` the Pink Pelican and Lucky Bowl, `people.inc` people who are part of the scenery

| File | What |
|---|---|
| `src/stage.cpp`, `src/stageart.inc` | Val's stage: the act, and how it all looks |
| `src/homelife.inc`, `src/whereabouts.inc` | What the girls do at home, and where they are when they're not there |
| `src/rideme.cpp` | RIDE ME: the page, the drivers and what they say, the ratings (`src/taxi.cpp` does the driving) |
| `src/comic3.inc` | the scenes between the jobs, and the ending. Which job each one follows is `after_` in story.cpp |
| `src/walkin.cpp` | the three of them walking in at half speed |
| `src/wham.cpp` | what a hit feels like: flashes, slow motion, dust, crashes, explosions, bits that come off |
| `src/club.cpp` | running the Pink Pelican, and what people say to the hat |
| `src/spot.cpp`, `src/spotlines.inc` | the girls noticing things, having ideas and talking on the way: `notice` is when, spotlines.inc is the words |
| `src/story.cpp` | the missions: one table of steps each, the bosses' letters, passed / failed, the STORY page, what the story opens |
| `src/story2.inc`, `src/story3.inc` | chapters two and three: a table of steps and the moving parts for each job |
| `src/lines2.inc`, `src/comic2.inc`, `src/rows2.inc` | what they say on the job, the scenes, and the phone's list |
| `src/comic.cpp` | the scenes between them, two tables each |
| `src/world.cpp` | San Ferro: coastline, hills, districts, roads, buildings, streaming, collision |
| `src/vehicle.cpp` | car models and arcade physics |
| `src/main.cpp` | player, camera, HUD, day/night, busted/wasted, main loop |
| `src/traffic.cpp` | lane driving AI and police grid navigation |
| `src/peds.cpp` | pedestrians and cops on foot: what they decide to do |
| `src/cast.cpp` | the same people as bodies: outfits, poses, skinning, dogs |
| `src/police.cpp` | wanted level, witnesses, takedowns, evasion |
| `src/arms.cpp`, `src/arms.inc` | everything you swing, throw or carry on your shoulder, runs, fires, shields and the people who need them |
| `src/kit.h`, `src/menus.inc` | what every menu is made of, and the menus |
| `src/web.cpp` | the phone's shops: cars, guns by drone, things nobody needs |
| `src/pit.cpp` | fight night at the Moo Palace |
| `src/wires.cpp` | hotwiring |
| `src/saves.cpp`, `src/sysdlg.cpp` | saving and loading: the console's own menu, and our copy of it for when that won't play (pictures: `assets/save.bin`) |
| `src/sysdlg.cpp` | asking the Vita for its own save menu |
| `src/gps.cpp`, `src/streetmap.inc` | the way there by road and on foot; the map up close |
| `src/kirby.cpp`, `src/kirbyrig.inc` | the cat: what she does, and her model, bones and movements |
| `src/alleys.inc`, `src/alleydress.inc` | where the alleys and high streets go, and what's in them |
| `src/landmarks3.inc` | the block-sized places in the south |
| `src/parks.inc`, `src/landmarks2.inc` | what goes on in parks and yards; the castle, the rocket, the arena |
| `src/fx.cpp` | smoke, fire, explosions, siren lights, skid marks |
| `src/weapons.cpp` | guns, hitscan, tracers, lock-on, pickups |
| `src/econ.cpp` | goods, dealers, gangs, tip-offs, CCTV |
| `src/prop.cpp` | safehouses, garages, Spray & Pray, dealership, save/load |
| `src/ui.cpp` | menus and the PDA |
| `src/jobs.cpp` | side jobs: taxi, vigilante, firefighter (water cannon), paramedic, depots, gold perks |
| `src/audio.cpp` | synthesized sound: mixer, Vita audio thread, WAV capture on Linux (`SF_AUDIO_WAV`) |
| `src/weather.cpp` | fog, rain, weather cycle |
| `src/hud.h` | comic HUD helpers: popups, money, health, WASTED/BUSTED screens |
| `src/crew.cpp` | the crew: GTA 6 partner menu, switching, partner AI, chauffeur/getaway driving |
| `src/act.cpp` | phase 6 hub: shop menus, stamina, activity save data |
| `src/tattoo.cpp` | tattoo parlors + the touch tracing minigame |
| `src/extras.cpp` | stunt ramps, dumpsters, hidden packages, rampages, races + time trials |
| `src/biz.cpp` | businesses, Threadz + Clipperz (texture recolouring) |
| `src/cable.cpp` | cable car routes, stops and riding |
| `src/boats.cpp` | marinas, boat spawning, wakes |
| `src/gangs.cpp` | gang turf, turf wars + defending, drug territory, hideout robberies |
| `src/home.cpp` | walk-in safehouse rooms (fixed camera), crew select, wardrobe, trophies |
| `src/bags.cpp` | GTA 6 bags: drop/pick up, bags left where you fell, one free hand |
| `src/rob.cpp` | robberies: store rooms, clerk/customer/guard AI, witnesses + police ETA, masks, safes, hostages, banks + vault, marked bills + fences |
| `docs/RESEARCH.md` | CTW + GTA 6 design reference |
| `src/model.cpp` | baked vertex-animation model loader |
| `src/render.cpp` | mesh building, VBOs, 2D and font |
| `src/platform_vita.cpp` / `platform_x11.cpp` | Vita (vitaGL) and Linux test backends |

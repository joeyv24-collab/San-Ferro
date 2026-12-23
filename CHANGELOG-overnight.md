# Overnight changes (Mon 2026-12-21, 1am to 8am)

1. **Nexa is playable** (crew slot 3, replaces JUNO): her own model from nexa.blend, 3.4k tris, same rig and animations. Taller than Neato; Nyx is shorter (model scale per character).
2. **Nyx model** converted from the live Blender scene (earlier tonight); crew slot 2 (replaces VEX).
3. **Cops rebuilt** with sturdier proportions (blocked out in Blender first): longer legs, broad shoulders, slightly smaller heads.
4. **Fixed the purple see-through wash** on the player character (existed before tonight: the x-ray silhouette was drawing over her own body in the open).
5. **Vita diagnostics log**: `ux0:data/SanFerro/log.txt` is rewritten each launch with boot timings, model vertex counts and a line every 10 s (fps, worst frame, draws, tris, peds, cars, stars, position). Send it back after the first test.
6. **Smaller model files**: new int16 format (`--q16`), 16 MB per sister instead of 50.
7. **Cars**: number plates, door handles, sill strips and windscreen glints on road cars.
8. **Lots**: weeds, dirt and grass patches, cones, crates, tyre stacks, bins and litter scattered on bare ground.
9. **Explosions** scale down their particle count when the pool is busy (chain reactions).
10. **PDA HELP tab** (START, then L/R): every control for on foot and driving, plus where the log file is.
11. **Auto quality governor**: if the frame rate averages under 25 for 4 s the game drops to quality 1, then 2 (smaller crowd, shorter draw distance for outlines and faces on people). It climbs back when the frame rate recovers above 40. Each change is written to the log. Set `SF_FORCEQ=n` on desktop to test.
12. **Crew chips and partner wheel** now show N / Y / X (all three names started with N).

## Model fixes (Dec 21, evening)

13. **Nyx's textures**: the first export used an outdated texture set. She now has her bat jacket, ripped stockings and boots.
14. **Faces**: eyes, pupils, mouths and brows show one proper expression. Before, the whole expression strip was squashed onto the face. All three sisters.
15. **Knockdowns**: Nyx and Nexa now fall down. The stretched white spike on everyone's shoulder is gone (skin weights are normalised in `fbx2mdl.py`).
16. **Nexa's arms**: her arm bones have different rest axes, so every arm clip is transferred from Nyx's rig. She aims, waves, punches and emotes correctly.
17. **Purple wash**: the see-through silhouette is now drawn before the player, so it only appears behind buildings.
18. **Crew tint removed**: partners show their real outfits. The coloured ring at their feet still tells them apart.

## Gameplay animations (Dec 21, night)

19. **Bone animation (SFM4)**: the sisters are skinned models now, so clips blend, layer (legs run while arms aim) and cost almost no memory. Model files: 43 MB -> 6 MB.
20. **33 new clips** in `tools/clips.py`, fitted to each sister's proportions: jog, sprint, start, skid; aimed run, backpedal and strafes; pistol, SMG and shotgun stances and recoil (with pump); draw, holster;
    left / right / hook combo and guard; flinch front and back; fall, get up (both ways), death; car in, out and carjack, from either side.
21. **Feet follow the ground**: stride speed comes from distance covered, so there's no skating at any speed.
22. **Car doors**: she runs to the nearer door, opens it, hauls the driver out if there is one, and climbs in. CIRCLE cancels before the grab. Cars moving faster than a crawl are still entered instantly.
23. **Punches** chain left, right, hook, and land when the fist does. Fists and nightsticks now stagger you briefly instead of flooring you; cars and explosions still put you on your back.

## Before the first Vita playtest (Dec 21, evening)

24. **Wheels.** Nearby cars have round wheels that roll with speed and front wheels that steer. The closest 12 cars get them (6 when the quality governor steps down); farther ones keep the plain wheels.
25. **Impact.** Landing a punch freezes the action for a couple of frames and kicks the camera, more on the combo finisher. Hard car crashes freeze briefly too.
26. **Nexa's hair** trails on a spring: streams back in a run, swings on when she stops or turns.
27. **Ski mask** is now a knit cap and a bandana, sized to her face. **Hats and glasses** are measured from the eyes and ride on the head bone, so they fit all three sisters and tilt with the head.
28. **Safehouses** go by their name: Mission Loft is a loft, Bayview Warehouse is a warehouse.
29. **Faces.** Blinking, wincing when hit, eyes shut when knocked out, gritted teeth in a fight, narrowed eyes when aiming, and expressions for the emotes. All drawn from the original face sheets.
30. **Crash log.** `ux0:data/SanFerro/log.txt` notes each change as it happens: loading steps, car, sister, weapon, heat, menus, safehouse, explosions, pop-ups. The run before it is kept as `log_previous.txt`.

## After the first Vita playtest (Dec 21, late)

31. **Driving buttons**: R gas, L brake / reverse, X handbrake. Counter-steering was backwards (it spun you further round); fixed, and drifts now hold an angle and keep your speed.
32. **Dodge roll** on CIRCLE. Nothing hits you mid-roll. The mask moved to the weapon wheel.
33. **Weapon wheel** (SQUARE) and **crew wheel** (D-pad right). Time stops while they're open. Orders keep their place on the wheel; ones that don't apply go grey and say why.
34. **Sisters can drive**: a route planner over the street grid (they used to turn at random), right-hand lane, overtaking, slowing for corners and people, lights rolled only when clear. Getaways avoid junctions with cops. Police use the same planner.
35. **Sisters on foot** walk round buildings (A*), move for a clear shot, fall back when hurt, and take an ATTACK order.
36. Holding L near a sister no longer opens a talk menu, so lock-on always works.
37. The log notes any freeze over 0.2 s and whether streaming caused it.

## The big batch (Dec 21, near midnight)

38. **Every car rebuilt**: shaped bodies with sloped bonnets, raked glass with reflections, pillars, wheel arches, proper lights, badges and trim. New alloys, brighter paint.
39. **Every person rebuilt**: tapered limbs, rounded heads, real hair shapes, flared trousers, coats, hoods, caps and helmets. Cops, NOOSE, FIB and army too.
40. **Gunfights**: cops, gangs and armed civilians use parked cars as cover, duck, peek after a beat, and flank. They walk round cars.
41. **Police driving**: planned routes, weaving through traffic. Two-star cops lean on you instead of launching at you.
42. **Switching sisters across town**: pull up, wipe to her colour, drop in on her. This removes the one-second freeze (the game used to stop and build everything the camera flew over).
43. **Getting started**: eight short lessons, done by playing. Hold SELECT to skip.
44. **Getaways**: she shoves past or squeezes round cars that box her in instead of queueing behind them.
45. **Bug sweep** (nine fixes): enemies no longer shoot the car they're hiding behind or get stuck crouching; no driverless car after re-ordering a sister who's already driving; sisters don't get stranded in parked cars; no menus opening under the switch wipe; no switching halfway through a car door; rolls end when you start on a car; waypoints in the water work; drivers creep past people standing in the road.

## The overnight look (Dec 22)

46. **The city repainted**: flat, bold Chinatown Wars ground, warm pavements per district, coloured roofs with air-con, skylights and stair huts, richer facades, rounder trees.
47. **Streets feel lived in**: parked cars line the kerbs around you wherever you go.
48. **Crash dents**: cars crumple and scrape where they were hit, and it builds up. Explosions wreck them all round. A respray fixes it.
49. **Weather you notice**: rain on about two days in three (rain on the first night, after sunset), heavier rain, umbrellas, headlights on, slicker roads, rain sound (duller inside a car) and thunder.
50. **Day and night**: shadows soften under cloud and after dark, cloud shadows drift over the city, a soft light follows you at night, and each sunrise brings a forecast.

## Things happen to you (Dec 22, afternoon)

51. **Street events**: roam for about a minute and the city comes to you. Chase a purse snatcher (and give it back, or don't), race someone who pulls up beside you, stop robbers with the cash still in the car, bring a collector the exact car he wants (every dent costs you), or pick up a stranger with people after them. Ignore one and it passes. They never start while you're wanted, on a job, robbing or racing.
52. **Style combos**: near misses, oncoming near misses, slipping the cops, drifts, big air and flat-out runs chain into a multiplier. It pays when the timer runs out, and a proper crash loses it. Best combo is in the PDA stats.
53. **Nitro**: CIRCLE while driving. Style fills the bottle (blue bar under the car's health).
54. **CONTROLS page** (PDA, last tab): move any job to any face or shoulder button, on foot and driving separately. Sprint can be HOLD or TAP TO RUN. On-screen prompts follow your choices, and it all saves with the game.

## Side business and a new look (Dec 22, evening)

55. **Weed farms and labs**: four places to buy (orange on the PDA map), $30,000 to $140,000. Water the crop, come back in about 30 game hours, trim it; or hold the dial and work the valves in a lab, come back in 24, and break it up with a hammer. How well you play sets how much you get.
56. **Hired hands**: up to three per place, paid daily. They speed up a batch, look after it halfway through and can do either job for you, not as well. Labs need at least one. Don't pay and they quit.
57. **Selling it**: every dealer buys Weed and Crystal. Prices change every three days, and each dealer pays less the more you sell him, so spread it round.
58. **Raids**: rivals sometimes hit a place with stock in it. Get there in time and clear them out, or lose some. Steel doors make it rarer.
59. **New lettering** on every screen: bold and condensed with a comic ink edge, instead of the blocky pixel font.
60. **A cleaner HUD**: cash, weapon, crew and health fade away until they matter. Button prompts moved bottom-right, messages are smaller, and the crew wheel is now a ring of square plates.
61. **Weapon page**: SQUARE stops time and opens a grid of what you're carrying, the way Chinatown Wars did on PSP. Stick or D-pad to move, X to pick.
62. **Light map with street routes**: the pink line follows the roads instead of pointing straight at the pin.

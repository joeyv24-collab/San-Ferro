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
63. **The city, repainted**: painted asphalt, paving, brick, tile, plaster and rust on every surface, grey streets with double yellow lines and tyre marks, dusty walls, and the bright colour kept for signs, awnings and cars.
64. **Golden Gate orange** replaces pink and purple in every menu, the HUD, the route line and the sunset. Nyx is yellow now, so she and Nexa stop looking alike in the UI.
65. **Farms and labs, built again**: real 3D rooms with lamps, rust, posters and glassware. Four hand-made games: snip the buds as the ring closes, hold the pressure dial, turn the valves in order, crack the slab with a hammer.
66. **No workers on the weed farms.** Buy one and there's a crop up. Trim it yourself, or send Nyx or Nexa: about an hour of game time, and she texts when it's done. It regrows in 12 game hours. Labs still take hired hands.
67. **The group chat**: small see-through bubbles bottom right, two at a time, a face and a name on each, yours on the right in orange. Each sister writes in her own way. No phone calls anywhere.
68. **Meeting up**: ask, she says she's coming, "almost there", then she pulls up in a car.
69. **Send her to sell**: crew wheel, GO SELL. Pick the product and the dealer; the list shows what each one pays, how long the trip is and what you'd make. She texts on the way, keeps 5% for gas, and the money goes to the bank. You can change the plan while she's out.
70. **Phone, seven pages.** TEXTS: the chat and the dealers' tip-offs. TRADE: what you, the girls, your cars and the home stash are holding, beside today's best deals. MONEY: the week's books, where it came from, where it went, day by day.
71. **Monday's slip**: last week's profit drops in at the top of the screen.
72. **Weapon page** in a red-and-gold frame, with nothing behind it. Messages moved to the left, above the map, so nothing overlaps.
73. **Cutscenes like Chinatown Wars**: black page, tilted white frames that slam in one at a time, frozen poses, print dots, typed lines, no voices. Three so far: how it starts (the Pink Pelican), the first farm, the first lab. X next, O skip.
74. **Film camera**: when one of the girls drives, or you're on a cable car, the view drops low and cuts between six shots. D-pad up turns it off. The right stick, trouble, or a gun gives you the normal view.
75. **They drive like people**: normal speed, stopping at reds, indicators on, until you pick STEP ON IT or somebody shoots at you. Chased, they floor it, and slow down again once you've lost them.
76. **Indicators and traffic lights**: every car signals before it turns, yours too, and hazards go on while a lift waits at the kerb. The lights are proper three-lamp signals. In a test, 169 of 171 cars stopped for red.
77. **Lie low**: parked, hold CIRCLE. Engine off, lights off, everybody down. If no cop saw you do it, they have to be right on top of you to find you, and they give up sooner.
78. All three of you fit in any car with doors.
79. Menus that fill the screen no longer draw the city behind them, so they run quicker.
80. **Cutscenes redrawn as pixel art**, like Chinatown Wars: still drawings, two of each sister and Richie, one of the new girl as a shadow in the office door. Seven painted rooms, a pixel title, and a flamingo. Whoever is talking gives a little hop and the others dim.
81. Saves from before this play the new opening once more.

## The San Francisco update

82. **A new map, shaped like San Francisco.** Ocean on the left, bay on the right, a traced coastline with beaches, cliffs, piers and lakes. 22 districts. Roads that aren't a grid: Markup Street cuts across on the diagonal, the Embarcadon't follows the water, Drive-By Drive runs along the ocean, and there are winding park roads.
83. **Golden Fields**, the big park: windmill, glasshouse, bandshell, tea garden, swan boats, and bison you should not VENMOO.
84. **Two bridges.** Golden Bridge goes to Vista Point and a rainbow tunnel. Bay Bridge reaches Pleasure Island and stops there; Oakland is behind the barrier.
85. **Things worth a detour:** the Big Fork, the Pointy Building, Captain Crusty, the Standoff, the Overpriced Sisters, City Hall, the Palace of Fine-ish Arts, the Wiggle, Greg, Pier 69, the Ferry Building, the ballpark, Alcatrash and more. Walk up to one and the camera pulls back and tips down to show it off. Everywhere else it stays at the usual Chinatown Wars angle.
86. **Rooftops have lives.** Hot tubs, washing lines, raves, sunbathers (censored), "tomatoes", crime scenes, tents to rent, and messages painted for passing helicopters.
87. **Painted streets.** Lane markings that face whoever is driving at them, chalk on the pavements, coloured crossings, and big paintings in the middle of some junctions.
88. **Every street has a name**, on signs you can read whichever way you arrive, and on the map.
89. **Made-up brands everywhere:** shop fronts, blade signs, two-sided billboards that face the traffic, painted roof ads, bus shelters and posters.
90. **Gas stations**, GASP and PUMP & DUMP. The pumps explode.
91. **25/8 stores** in 16 districts: rob the till for very little money, or buy snacks, masks and four kinds of scratch card. Rub the screen to scratch.
92. **Park Mercedes Pad:** a new safehouse on the circle by the lake, with a garage. Yours from the start, even in an old save.
93. **The map page zooms** (SQUARE), shows road and landmark names, and draws your route.
94. Neato's eyes are level in the cutscene drawings.
95. Fixed: cops stuck behind their own car, partners stuck in shop doorways, a partner shuffling along the kerb when told to drive, overlapping words on the crew chips.
96. **Runs lighter:** about half the work per frame on the busiest streets. People, wheels, signals and lighting all cost less, the city loads in smaller bites, and details too small to see from far away are skipped.

## The Sneaky update

97. **Crouch and roll.** Tap CIRCLE to crouch, tap twice to roll. Crouched you're slower, quieter and harder to spot. Sprinting stands you back up.
98. **Back doors.** Every 25/8, pawn shop and jeweller has a staff door round the back, in its own alley. Inside: an alarm box to kill, tapes to wipe, a clerk who looks round, daydreams and goes to check on noises. L whistles. TRIANGLE behind somebody while crouched puts them to sleep. Get out unseen for a clean-job bonus.
99. **Closing time.** Pawn shops and jewellers lock up from 21:00 to 7:00. The back door still opens, but you've got 24 seconds to find the alarm.
100. **Snap gun.** R snaps the pins up, L turns while they're above the line. SQUARE kicks the door in instead, and everybody hears it.
101. **Slim jim or a brick.** About half the parked cars are locked. Feel along the door with the stick and pull up when it catches, or press SQUARE and smash the window. Smashing sets off the alarm, and the window stays broken.
102. **Trees, redrawn:** street trees in iron grates, big round park trees, pines, wind-bent cypresses, blossom with fallen petals, bushes, flower beds. They all get the same black comic outline as the buildings.
103. **Water, redrawn:** turquoise in the shallows, deep blue further out, a net of light on the surface, wave crests that drift, and foam that climbs the shore and slides back. Wet sand on the beaches.
104. **Buildings, repainted:** five kinds of front, sixteen different windows each (curtains, blinds, plants, a cat judging you), whole windows only, and lights at night that match the window they're in. Bigger buildings get a cornice in a trim colour.
105. **Street furniture, rebuilt:** lamps, hydrants, bins you can see into, newspaper boxes, mailboxes, benches, planters, parking meters, solar panels, water tanks.
106. **Beaches:** striped umbrellas, sunbathers, coolers, sandcastles. The ballpark has a crowd.
107. **Graffiti instead of joke road signs.** The city paints STOP, BUS LANE and DO NOT ENTER, plain and scuffed. Somebody else added the rest with a spray can. The street-name signs work the same way: a normal green sign, and then somebody got to it.
108. Shadows and pools of lamplight lie along the hills instead of cutting into them, and the gaps where the bridges meet the land are gone.

## The Glow-up update

Everything in the city that scored 8 or lower got another go.

109. **Rainbow tunnel:** a real hill, six rainbow hoops you can see from above, and the paint has spilled down the road.
110. **Vista Point:** a proper terrace with a compass (north, bagels, money, your ex), coin telescopes, a tour bus, a photo frame and a hot dog cart.
111. **Alcatrash:** barred windows, a roof with an exercise yard, a pipe from the mainland delivering the trash, guard towers, a lighthouse and a tank of soup.
112. **Pleasure Island:** three painted hangars, a festival stage with a crowd and a toilet queue, a campsite, food stalls, and Sir Quacks.
113. **Golden Fields:** the bandshell has a band and an audience, the tea garden has a new pagoda, koi pond, moon bridge and raked gravel (with a scooter in it), the glasshouse is stained glass, the fountains have water, and the bison are bison. Days since Kyle: 0.
114. **Cliff Restaurant, Pier 69 and the Ferry Building:** a roof terrace, a big lit-up gate and a crab merry-go-round, and a market under a terracotta roof.
115. **Landmarks have visitors now:** a wedding on the City Hall lawn, fans at the Standoff, spaghetti under the Big Fork, a hot dog stand under the Signal Tower, lanterns over the Fortune, black tie at the Silver Spoon, beachgoers at the Other Lake, picnickers by the cannons, and an honest sales graph outside the Pointy Building.
116. **Lake Mercedes and the racetrack:** a landing with rowing boats, five Mercedes that missed the turn, reeds and ducks. The old racetrack has its finish arch and a gold statue of the horse that came fourth.
117. **Both bridges:** thick round cables, and a footway each side with joggers, tourists and gulls.
118. **Rooftops:** ten more scenes, no more big empty roofs, and pitched roofs with patched tiles, chimneys, skylights and cats.
119. **Back yards:** twenty kinds, from an allotment to goat yoga. Weeds and dandelions instead of brown squares.
120. **The docks:** containers have ribs and labels (LIVE BEES, NOT DRUGS, EVERSTUCK).
121. **Indoors:** the pawn shop is full of other people's stuff, the bank has a loans desk and a gold pig, the jeweller has a chandelier, and every safehouse looks lived in: a cat, pizza, an arcade machine, THE PLAN on the whiteboard.
122. **Memory:** all of that, and the city uses less memory than before. It loads what's near you or ahead of you, keeps outlines and plain shapes in a smaller format, and builds each block in smaller bites so there's less chance of a hitch.

## The people update

123. **Everybody is new.** 39 kinds of people instead of blocky ones: tech bros, tourists, builders, goths, joggers, cyclists, drag queens, old ladies, leather daddies, a burner, a man in a bathrobe, and one or two who forgot to get dressed (censored). Real shapes, rounded heads, hair, hats, bags and clothes, mixed from about 180 pieces.
124. **They move like people.** 42 new animations: different walks for different people, jogging, running, panicking, chatting with their hands, laughing, texting, calling, dancing, cowering, hands up, punching, falling both ways and getting back up. One thing flows into the next.
125. **Uniforms:** cops, the SWOT team, FYI agents, the army, gangs in their colours, shop clerks in aprons, bankers in suits.
126. **Rain:** about half of them have an umbrella. The other half hunch.
127. **Shadows** are shaped like people now, for you as well as them.
128. **Dogs:** hounds, sausages, fluffs and frenchies, with collars, trotting legs and wagging tails.
129. **The scenery's people** match: sunbathers, the hot tub, roof yoga, the wedding, the crowds at the stages.
130. **More of them:** a few more people on every street, for the same work as before.
131. **Our own names:** the last borrowed ones are gone. The gun shop is Pew & Sons, the respray is Spray & Pray, and the heavy police are the SWOT team and the FYI.

## The sky update

132. **The sun moves.** Every shadow in the city swings round from morning to evening: long and blue at breakfast, short at noon, very long at sunset. At night the moon takes over.
133. **Sun and shade are different colours.** Honey-coloured streets with violet shade at golden hour, peach and blue at dawn. Walk into the shade and you, the people and the cars go dark too.
134. **Night has real light in it.** Lamps, shop windows and headlights light up what they fall on, including people, and there are more street lamps so no road is pitch black. They come on a few at a time at dusk.
135. **Windows have bedtimes.** They switch on and off one by one all evening, and only a few night owls are left at 3 am.
136. **Fog you can see roll in:** banks of it slide between the buildings and glow round the street lamps. It stays thinner round you.
137. **Rain:** wet dark streets, puddles that grow and then dry up, rain that leans with the wind, spray off tyres, and long lamp reflections at night.
138. **Lightning** turns the whole street to daylight for a split second, with hard black shadows.
139. **Wind:** leaves and litter blow about on grey days.
140. **The bay changes colour:** violet with gold crests at sunset, ink with moonlight on it at night, slate in the rain. It sparkles when the sun's low.
141. **Safehouses have real windows:** you can see what time it is outside, and the sun crosses the floor.
142. **The small hours are quieter**, except round the bars.

## The handling update

143. **Cars have weight.** The engine winds up, the brakes bite in, the nose dips when you stop and lifts when you go, and the body leans out of a corner and settles again. Big things (the Mule, the fire engine) take longer over all of it.
144. **Proper handbrake drifts.** Going 30 or so, turn and tug X: the tail swings out and she slides. Stay on the gas and steer into it to hold it, more stick for more angle. Let the stick go or steer the other way to catch it. It always costs a bit of speed, so it's for corners, not for everywhere. The front wheels point where you're going.
145. **No gas and hold X** for a handbrake turn, all the way round if you want.
146. **In the rain** the fast ones will slide on the gas alone.
147. **Hitting a wall** ends a drift.
148. **Fists are a fight now.** Two jabs rock him, the third one floors him. You turn to whoever you mean and step into it.
149. **Read them:** a red "!" over somebody's head means he's about to swing. Hit him first for a counter that puts him straight down, or roll (O twice) and he stumbles past.
150. **They take turns:** a crowd circles and comes in one or two at a time, instead of all at once.
151. **Clothesline:** punch at a sprint. Knock one man into another and they both feel it; into a wall and it goes CRUNCH.
152. **Comic words** when it lands: BIFF, WHAM, EVICTED, NAP TIME. People you floor drop a few dollars.
153. **Steady aim:** hold your aim on one person and the ring closes in and turns gold. A pistol shot then is a BULLSEYE.
154. **Speed:** a second core now bends everybody into their poses while the first draws the city, so the main one does about 40% less work, on a sunny street or a rainy night. Shadows and new blocks are built in smaller bites, rain and fog cost less, and the maths is quicker. The picture is the same, checked frame against frame.
155. **The bubble** on the home screen is centred, and the circle no longer cuts the name off.

## From the first long play test

156. **The camera follows you.** On foot and in cars it keeps swinging round until the way you're going is up the screen, the way Chinatown Wars does it. Tap D-pad LEFT and it's behind you at once.
157. **Landmarks don't grab the camera any more.** Near one you get HOLD DPAD LEFT: SEE THE ... and it's up to you. Next to tall towers the camera leans further overhead instead of pulling away.
158. **Drifts swing the back end round**, rear-wheel-drive style, so you actually get round the corner. They need real speed, and it matters what you're in: a Vela hangs right out, a cab slides, a van barely steps out, a fire engine won't.
159. **Drifting is just for fun:** no money, no nitro. Nitro fills back up by itself in about 16 seconds.
160. **Aim from a car:** the right stick only aims now, L shoots.
161. **Cabs.** A lit roof sign means it's empty. Hold TRIANGLE to hail it, or to phone for one. Pick where to go, ride along or skip the ride, pay when you get out.
162. **The map** zooms on the right stick, the cursor locks onto icons and says what they are, X sets the waypoint, and the girls are on it.
163. **The girls drive the route on the map**, every turn of it, in lane and stopping at red lights. The route itself is right in more places too: it used to cut across a pavement now and then.
164. **Partner orders, all checked:** a pick-up honks, says she's outside and gives you GET IN WITH NYX; PULL OVER goes to the kerb; a new waypoint gets a parked driver moving again; they come over sooner; and they step in with their fists instead of hiding behind a car from somebody unarmed.
165. **You're not blamed** for what the driver hits while you're a passenger.
166. **Faster on foot:** jog and sprint are about a third quicker, half a push on the stick is a proper walk. Cops run faster too.
167. **Text bubbles** sit right in the corner.
168. **Nothing stands in the road.** Newspaper boxes, mailboxes and phone booths no longer turn up in the middle of the slanting streets. Every solid thing in the city was checked.
169. **North on the radar** is white, so it doesn't look like Neato.
170. **No more comic words** on punches. The hits speak for themselves.

## Between play tests

171. **The dips to 46 fps:** the little face in a text bubble was a whole 3D girl being posed and drawn from scratch every frame. It's posed once now. The girls' own bodies are bent on the second core and drawn with a third of the work, so having one or both beside you hardly costs anything.
172. **Directions** are only worked out again when they really change, instead of every few steps while somebody's driving to you.
173. **The Embarcadon't goes round the Ferry Building** instead of through its corner. Every building was checked against every road.
174. **Rain costs half as much** to draw and looks the same: the wet street, the puddles and their bright edges go down in one pass instead of three.
175. **"I'm outside - hop in"** is said once. If you walk on she follows quietly.

## The sound

176. **All of it is new.** 253 sounds made from scratch in tools/sound (nothing borrowed), mixed by a new sound engine on the second core: louder, deeper, in stereo, placed around you, duller the further off they are or if you're behind a car window or indoors, with a bit of echo between tall buildings.
177. **Engines.** Seven of them (the Feroce and cabs, the Pico, the Vela, the V8s, the trucks, the speedboat, the jet ski), each at five speeds, on the gas and off it, with a real gearbox. The two nearest cars have theirs going too.
178. **Tyres, wind, road, scraping along walls, nitro, handbrake, doors, starters, three horns.** Drivers honk if you stand in their way, or if you nearly hit them.
179. **Guns and fists** have weight, and guns a few streets off sound a few streets off. Bullets sound like what they hit, and shells land. Punches change with how they land.
180. **Footsteps**, different on pavement, grass and boards.
181. **The city:** a bed of sound for downtown, the back streets, parks, the docks, the shore, bridges, crowds, clubs and indoors, that changes with the hour and the weather. Gulls, dogs, a church bell on the hour, distant sirens, and a foghorn when the fog's in.
182. **Six radio stations, twelve original tunes,** no voices. Every car comes tuned to something. Hold D-PAD DOWN for the next station. Now and then a sponsor's message slides in, as text. Some cars thump past with it on.
183. **SOUND VOLUME and RADIO VOLUME** on the phone's CONTROLS page.
184. **Time stopping** (the wheels) puts the whole world behind a door.

## The way everybody moves

185. **No more joins.** One movement used to fade into the next, so people stopped and slid. Now what's left of the last one carries over and dies away, for the three of you and everybody on the street.
186. **In-between moves:** pulling up out of a jog, doubling back at a run, little steps when turning on the spot, bending double when out of breath, scooping things up without stopping, a whistle, an arm out for a cab.
187. **Weight.** Everybody leans into corners, and against speeding up and stopping. Heads turn into the bend first, and she looks at people walking by, or over her shoulder at the police. Arms swing wider, because from up there that's what you see.
188. **Stealth grab.** Crouch, come up behind somebody, △. Then △ puts them to sleep, □ goes through their pockets, R shoves (with a gun out, R shoots past them and L shoves), ○ lets go. Pull back on the stick to drag them. Nobody shoots at you through a person, for a while. Coppers, gangsters and hard nuts work your arm loose: watch the bar. Works on anybody with their hands up, too.
189. **Sprint at the bonnet or boot of a parked car** and she goes over it. **Sprint into people** and she puts a shoulder through them.
190. **△ in a moving car** bails out. It rolls on without you.
191. **Real car doors.** Hinges, weight, a bounce, a slam that rocks the car, seats and trim inside. The Vela's go up. Partners and police climb in and out instead of appearing, and partners head for their door when you head for yours.
192. **People in cars.** You can see who's in them through the glass, your own lot included.
193. **Car touch-ups:** stripes and a ducktail on the Feroce, aerials, lamp and gold stars on the Cruiser, sunroof on the Pico, toolbox and mud flaps on the Bison, ladder and rack on the Mule, exhausts all round.
194. **Fast cars drift properly.** The quicker you're going, the shallower and slower the slide, and it opens up as the speed comes off. Let go and she leaves where the nose is pointing instead of swinging back out.
195. **Masks.** Rubber, whole head, one each: a raccoon, a pigeon and a sea lion. Partners wear theirs when you do.
196. **Any model on the same skeleton works.** It keeps its own clips, borrows every one it hasn't got, comes out the right height, and the mask fits.

## Controls, reloading, and dying in peace

197. **○ tap rolls, ○ hold crouches.** She stays down, through rolls too, until you hold it again or sprint.
198. **□ tap reloads, □ hold opens the weapons.** Guns have magazines now: 12 in the pistol, 30 in the SMG, 6 in the shotgun, one shell at a time (pull the trigger to stop early). An empty gun reloads itself. The count shows what's in it and what's in your pockets, with a pip for every round. Works from a car as well.
199. **L says what it does.** A tab under the trigger at the top left: LOCK ON, NEXT TARGET, START THE ROBBERY, SHOUT, WHISTLE. One job at a time, and it dims while she gets her breath back. Shouts and whistles come out as words over her head, a whistle draws how far it carries, and people on the street stop and look.
200. **Radio page.** D-pad ↓ in a car. All six stations, what's playing on each, off, and the volume. You hear each one as you go over it; ○ puts back what was on.
201. **D-pad ↑ held: mask on or off.** Hats and glasses are under OUTFIT on the weapons page. D-pad ↑/↓ don't flick through guns any more.
202. **Dying or getting arrested clears everything.** Stars, your face, your clothes, the car, the calls still being made, and the gangs calm down. Before, police kept recognizing you for six minutes, starting outside the hospital.
203. **The snap gun is a game again.** All the pins go up together, it goes green, you turn it. Hammering the buttons jams it.
204. **New moves:** three reloads, pulling a gun out and working the slide, mask off, shouting, the lock biting back, slinging a bag off, shaking it off outside the hospital, an arm and a gun out of the car window (it comes in to reload, and that's where the shots start), and heads nodding to the radio.
205. **Fixed:** putting the mask on, whistling, picking things up and drawing a gun only moved her head and back. The arms do it now.

## For the road

206. **Pictures on the map.** Every icon on the minimap and the big map is a little picture instead of a letter: a basket for a 25/8, a pump, a diamond, a bank, scissors, a tram. C used to mean both the car lot and a cable car, R a shop and a race, B a bank and a barber.
207. **The minimap is truer.** Closer in on foot, icons shrink when you're moving fast instead of covering the streets, the nearest one sits on top, and anything off the edge that matters keeps its picture and points the way. Every icon was checked by walking to it.
208. **Work vehicles are always where the map says.** Somebody else's parked car could be sitting inside the fire engine. You also wake up at the hospital and the police station that are on the map, not a few streets over.
209. **Drag the big map with a finger.** Flick it, tap an icon to pick it, tap it again to go there.
210. **It saves itself.** Every couple of quiet minutes, and when you open a menu. Never while you're wanted, on a job or in the middle of a robbery. You wake up at the last place you slept with everything you had. The old save is only replaced once the new one is safely written.
211. **Sleep mode.** The radio picks up again and the speed is put back if the Vita comes round slow.
212. **Two new scratchers.** Crabs Again, $10: three crabs in a row. Double Parked, $30: match two fines and win it, times whatever's in the clamp, up to $20,000.
213. **A boot screen of its own.** The three of them in front of the sunset, the bridge and the fog, from the moment you press the bubble. The same picture carries on into a loading bar, then comes alive as a title screen with music: START, and you're out on the street. The bubble's page got the same art.
214. **Fixed:** after switching girls, a gun could be drawn at somebody's thigh instead of in her hand. Whoever pulled one out first decided where everybody's hands were.

## Christmas Eve, 3:15

215. **Save menu**, laid out the way the old handhelds did it: your saves down the left with the one you're on blown up big, the date, how far you've got, which safehouse, the day and the money on the right, the game's own art gone dark behind. Eight slots of your own. It asks before writing over one.
216. **The autosave has a slot to itself** and only ever writes over itself. The save you already had is slot 1.
217. **Saving is for safehouses only.** SQUARE in any safehouse opens the save menu; the autosave writes itself as you come in the door and again as you go out. Out on the street nothing's saved, so get it home. The map page says how long it's been.
218. **Title screen:** START carries on from whichever save is newest. TRIANGLE lists the lot, with NEW GAME at the bottom.
219. **HOW TO**, a new last page in the phone (L from the map): twelve lessons, from holding up a store and taking a hostage to losing the cops, dealing, farming, vans and side jobs. X on one pins the nearest place, puts a card in the corner that says what to press next, and hangs an arrow over whoever or whatever it means. Steps tick off as you do them. $250 each, once, and $5,000 for the set. The first-night tutorial is still there.
220. The first time you wander into something new its card turns up by itself, once. Hold SELECT to put it away.
221. **Hostages:** the prompt only shows when there's somebody close enough to grab, and says what to do next once you've got them. It used to say GRAB A HOSTAGE the whole time.
222. HOLD prompts show the button's picture like the rest.
223. **The map evens out:** the south and the west had next to nothing on them. Twelve more 25/8s, pumps and pawn shops went in wherever was furthest from anything, so hardly a corner is more than a few blocks from something to rob, and three more Spray & Prays.

224. Holding SELECT to put a lesson away no longer turns the debug numbers on. The city starts up a little quicker.
225. The loading screen, the splash and the bubble are Neato and Nyx only. Nexa is a stand-in model until the real one arrives, so she stays out of the art.
226. **Clothes and hair dye work on Neato and Nyx, every piece of them.** Before, only one of Neato's pictures was ever repainted, and Nyx paid for things that never showed. Now it's worked out from the models themselves what's top, legs and hair (`tools/wear.py`). On Nyx it's her jacket, her tights and the yellow half of her hair.
227. **The black in their hair stays black**, whatever colour the rest is. So do trims, belts, boots, skin and Neato's tattoo.
228. **A mirror.** Threadz, Clipperz and the wardrobe at home show her next to the list, wearing whatever you're pointing at before you pay for it. It moves in close for hair, hats and glasses. Right stick (or a finger) turns her round. Buying keeps you in the shop.
229. **Hats and glasses remade.** Curved bills, a rolled beanie cuff, a creased cowboy hat, a crown with points on it, aviators that are actually aviators. They're inked like everything else and the ears stick out of the sides.
230. Four new tops, four new legs and four new hair colours, including each other's.
231. Nexa's a stand-in, so the shops don't sell her clothes or dye that wouldn't show. Hats and glasses are fine.

## Christmas Eve, evening: katana, cars and a cat

232. **Running through people with a sword is a sport now.** Tap R while you're moving and she cuts without slowing down. Each one keeps a count going at the top of the screen, it pays when it ends, and it remembers your best.
233. **Thirteen new weapons.** Magnum, rifle, minigun, launcher, flamethrower, grenades, molotovs. Katana (you start with it; it sends bullets back), bat, machete, chainsaw, 9-iron and a three-day-old sourdough. Every one of them has its own swing, hold and icon.
234. **People who need handling differently:** riot shields, somebody on a roof with bottles, somebody big with a bat who winds up before he swings.
235. **WEB**, a new page in the phone. **LEMONLOT** sells cars: it turns round in front of you, you pay, it's parked round the corner with the keys in. **PEW & SONS** sells guns by drone. **SKIPLIST** sells things nobody needs.
236. **Pew & Sons shops**, five of them, one in each part of town. Walk up to the counter and save the delivery.
237. **Things to spend money on:** more garage space, a gold sword, a gold-plated car, a campaign donation that makes a star go away, a gold statue of you outside your house, and treats for Kirby.
238. **Six new cars**, and every car's about a fifth bigger. Rich streets have rich cars in them.
239. **The Moo Palace**, down in the south. An arena. No guns, waves of people, a pot that grows, and the gate's open between rounds if you want to keep it. Something big turns up every fifth round.
240. **Kirby.** She's a cat. She goes where you go. She jumps on whoever's having a go at you, takes shields off people, gets people off roofs and doesn't like helicopters. Nothing hurts her. TRIANGLE when it's quiet: pet her.
241. **Kirby rides in the car with you.** You hold the door and she goes in first. If the police are on you or she's too far off she bolts and finds you later. If the car's about to go up she's out before it does.
242. **She's got nine lives and lends them.** A little row of paws says how many are left. She gets them back when she's been home for a snack and a nap; she's got her own cat tree there.
243. **The rest of the map is as good as the good bits.** Parks have things going on in them, the gaps between buildings have yards, sheds, washing and pools, and there are new places to steer by: a castle, a rocket, a giant jar of sourdough starter called Doreen.
244. **Fixed:** your own marker and the pins going missing at the very top of the big map.

## Christmas Eve, late: the polish pass

**The sisters**

245. **D-pad → twice: the obvious order.** Nobody around: come here. In a fight: attack. In a shop: grab the loot. Off doing something: on me. In the car: you drive. The wheel says which one it'll be before you press it again.
246. **Hold L, then D-pad →: send them.** Over there, wherever you're facing or aiming. If you've got somebody in your sights, him.
247. **On the wheel:** × is her, □ is both of them, △ is play as her. You don't have to change tabs any more.
248. **You can see they've heard you.** A picture of the order over each of them, a ring where they're going, an arrow over whoever they're going for. If one's off the edge of the screen her letter sits at the edge, with how far.
249. **They keep up.** They match your pace, one each side, close enough to see at a sprint. No stopping and starting, no walking through you or each other.
250. **They fight the way you're fighting.** Sword out, theirs come out: Nyx has a bat. They leave you the one you're on and don't both go for the same one.
251. **They pick each other up** if you're busy. Kneeling down, a shake, up you get. You do the same now.
252. Called over, they're with you in about ten seconds instead of nearly thirty. Stuck in traffic, they get out and run.
253. In the car they shoot at gangs as well as police. When it's over somebody celebrates. Standing around, they get bored.
254. **Fixed:** standing next to one of them, △ opened the bags instead of getting you in the car. △ also petted Kirby when your ride was waiting.

**Menus**

255. Every screen out in the world is the same sheet of paper: dealers, garages, the car lot, Spray & Pray, the stash, trunks, houses, all of it. Pictures of the goods, green and red arrows for a good or a bad price, a car that turns round with its numbers under it, bags you can see into.
256. **The phone's tabs are pictures**, and the one you're on opens up. PROPERTY lets you point at a place and × marks it. STATS shows how much of the city's yours. CONTROLS has everything on it, the sisters included.
257. **The tattoo job has an arm in it**, a machine that buzzes, and a customer with a face, who lets you know.
258. Jobs, races, robberies, raids, turf wars and people on the street all use one kind of card at the top, with a clock hanging off it. Robberies show what's left to take. Races count you in properly.
259. Hotwiring shows you the wires.
260. The turf name only turns up when you walk into it, and stays if they're looking for you.

**Playing it**

261. **□ twice: sword. □ again: gun.** The little picture under the weapon says what you'd get.

## Going sideways

262. **Drifting works the way it does in GTA 6.** Off the gas, turn in and hold X, let go as soon as the back moves, steer the other way, and tap R. She stays sideways as long as you keep tapping. The old way (gas and stick into the corner) still works.
263. **A dab of the brake starts one too.** Turning flat out, touch L and get back on the gas. Not in a van.
264. **Donuts.** Stopped, hold R and X and the stick over. The camera stays still while you go round.
265. **Drift setup.** $5,000 at Spray & Pray, on a car that's yours. Slides start at lower speed, go further and last longer. It's saved with the car.
266. **Proper tyre smoke.** Thick and white off the back wheels, dimmer at night, dirt on grass and sand, spray in the rain.
267. **GO SIDEWAYS**, on the phone's HOW TO page: the whole thing, a step at a time. It never turns up by itself, and it pays nothing.
268. **You can see the counter-steer.** On full lock the front wheels turn right out of the arches, with a pale edge so they show up from above.
269. **She snaps straight.** Stick back to the middle and your foot down: the tail comes in quick, wags once, and she lines up with the street by herself.
270. **Alleys.** 315 of them, two thirds in the south. Each has a sprayed name, back doors with a light over them, murals, washing and bulbs overhead, a bin worth looking in, and somebody up to something. Every one goes all the way through, on foot and in a car. They're the dashed lines on the map.
271. **The camera ducks in with you.** Step or drive into an alley and it comes down close and holds there till you're out. If a roof's in the way it lifts just enough to see you.
272. **High streets.** Eight in the south, with a gate at each end, their own paving, lights across the road, shopfronts all along, café tables, fruit stalls and queues.
273. **Seventeen kinds of new place in the south, a whole block each, nineteen in all.** A motel, a drive-in with a film on, a trailer park, the School of Hard Knocks, a car wash with dudes, a skatepark, a garden that sells tomatoes, a church that's mostly parking, a wrecker's yard, a flea market, a cemetery, storage, crazy golf, a burger place, a bowling alley, the sewage works, and two empty lots to go sideways in. The cars parked at them are real: take one.
274. **Small things everywhere else down there,** so the south's as full as the north.
275. **Kirby's got her own model.** Hers, with her own bones: she walks, runs, sits, loafs, rolls over, pounces and swipes, and goes from any of those into any other. Her head follows things, she blinks, her ears twitch. The one in the car's back window matches.
276. **Busy streets are lighter to draw.** The city's cut into smaller pieces, so less of what's off the screen gets worked on, and sides of things nobody can ever see aren't built. The worst spots went from 72,000 triangles to 48,000, and the whole map's lower than before all this was added.
277. The story has started: three missions you can play, LAST CALL (fight, drive, save), STARTER STORE (hold up a 25/8) and SPECIAL BLEND (sell to a dealer, then a better one). Steps on a card, arrows over what they mean, a goal line up top, passed and failed screens, and trying again costs nothing.
278. Four new scenes and three rewritten, in pixel art: Auntie Mo and Doug, the Lucky Bowl kitchen, a 25/8, the end of the pier, the Homeli app and a box of oregano. The placeholder sister isn't in any of them.
279. A STORY page on the phone: chapter one, who gives you what, what it opens, X to be taken there. SQUARE switches the city between all open and opened by the story.
280. The Pink Pelican and Lucky Bowl are real buildings now. Home is the blue door next to Lucky Bowl, up the stairs.
281. Every map icon has a colour for what the place is for: story, earn, deal, sell, spend, fun, yours, trouble. There's a key under the map, and SELECT or a tap shows one kind at a time. The card says which kind you're on.
282. New games open on LAST CALL, at ten to three in the morning.

## People watching

283. **The police have a life of their own.** When nobody's after you, there's usually something going on: two of them round a donut box on the hood, a parking ticket and the man who's got it, a sobriety line (one of them's a yoga teacher), a foot chase with a tackle at the end, a nap in the cruiser, a dance that stops dead when you walk up, a selfie, a stroll.
284. **So do the paramedics.** A call-out with the siren on, CPR, paddles, and the bill, which cures him. A burrito while the patient waits. A stretcher rolling off down a hill with somebody on it having the time of his life.
285. **You can join in.** Floor the thief and it's $60 and a thank you. One punch does it, and it finds him, not the cop a yard behind. Stand in front of the stretcher and it's $75. △ takes a donut: one's a joke, two's a habit, three's a star. △ by a paramedic with a hand free patches you up for $40.
286. **It's real when it's real.** Somebody actually down on the street gets the ambulance, and gets up again.
287. **Get a star and they drop it.** Whatever they were doing, the police come after you from where they stand.
288. **People stop and look.** They gather, film it, and say what they think in a balloon. Seventeen new moves for all this, and a uniform for the paramedics.
289. **A gun out in front of a cop** gets a question, then an order, then a star. Put it away in time and that's the end of it. Go past one much too fast and he'll shout.

## Smarter streets

290. **Sirens clear the road.** Cars pull over to the curb for police and ambulances, and for you with your own siren going.
291. **Drivers see people coming.** They look where somebody's walking to, not just where they are, and look wider in a turn. Over 36 minutes at 12 places, cars hit people 6 times where it used to be 18, and nobody was killed.
292. **A nudge is a nudge.** A car rolling into somebody slowly makes them stumble and swear, not fly.
293. **Any cop on foot joins a chase he can see,** even one who was only out for a walk. Whoever's driving you brakes for you when you're standing in front.

## Faster

294. **It starts quicker.** The memory card's read in big pieces while the city's being laid out, where it used to be one and then the other in tiny ones. Nearly everything that was worked out twice is worked out once, and the 123 landmarks' places are worked out beforehand.
295. **New blocks are built on another core.** Driving flat out, a new block used to take up to 10 ms out of one frame on the test machine; now it's 0.2.
296. **The log doesn't stop the game.** Getting in a car, switching weapon or opening the menu wrote a line to the memory card there and then. Now something else does the writing.
297. Same city, same picture: every block, height and alley checked against the last version.

## From the play test

298. **Richie's car.** It was going a third faster than an ordinary car by the end of one block, with the same brakes and no more grip in a corner, so it needed twice the road to stop. Quick cars now have brakes and tyres to match: out of a corner, down a block flat out and back to corner speed took it 28 m of braking and now takes 17 (an ordinary car takes 14), and it corners tighter than an ordinary car, not wider. All the quick ones got this, the Ragazza and the Cruiser included.
299. **No slides you didn't ask for.** Quick cars used to swing out in the rain whenever you turned with your foot down, and any car could go into a slide because somebody ran into it. Both gone. The handbrake and a dab of the brake still do it.
300. **His car's tougher,** and he left the keys in it, so the first mission doesn't stop for a hotwire.
301. **Kirby's what the dog was going to be, and a bit more.** She runs at one of them, knocks him down with a scratch, and needs three or four seconds before the next. He gets up. She can still have a shield off somebody or a man off a roof. She doesn't kill anybody, or chain from one to the next, or fetch helicopters down. Three men used to last two seconds with you standing still; now that's your fight.
302. **She lends you one life,** not nine, and wants a nap at home before the next.
303. **Hotwiring by hand.** Wind the cover off, plug three wires into their own colors, turn it over. No clock and nothing to time. Colors have shapes on them as well. The Ragazza has something live down the middle with a gap to go through. Three mistakes and the alarm goes. Once it's wired, it's wired.
304. **The save menu is the fridge at home,** where it used to look like the console's own. Eight photos and the autosave, a pad that says what's in each, toy letters, and a magnet that looks like somebody. Saving takes a photo and waits for it to develop. There's a △ at the fridge as well.
305. **Fixed:** the weapon wheel could open in the middle of a hotwire. PET KIRBY came up in the middle of a fight.
306. **The save menu is the Vita's own,** the system's save and load screens, with the real saves kept where they were. Each one has a title, a line about it and a picture written to the system's list. If the system won't open it, or it once took the game down with it, the fridge comes up. L and R for two seconds gets you the fridge from a blank screen. Phone, CONTROLS has the choice.
307. **□ on the title screen starts a new game,** and asks first if there's something to lose.
308. **The mini map on foot** comes in close (92 m, it was 190) and has buildings, alleys and off-grid roads at a metre to the pixel, drawn a strip a frame. It backs off when you're nearly at your pin, so the pin's on it.
309. **A walking route:** pavements, crossings at the corner, alleys, parks, round benches and lamp posts. Twenty-one test walks across the city, every one of them done by somebody who only followed the arrows, none of them stuck.
310. **Arrows on the ground,** on foot from your feet, in a car round the next corner. They light up after dark. Phone, CONTROLS turns them off.
311. **A tab over the map:** the next turn as it'll look on the screen, how far, the name of the road, and how far there is to go.
312. **Your pin's the biggest thing on the map** and everything else past the edge is small.
313. **100%** counts every bar on the STATS page and the save menu agrees with it. Getting there means something.
314. **Fixed: a crash.** With time stopped (any menu), a car on the crest of a hill divided by nothing, and next time it left the ground it left the planet. Found by a test that mashes every button at random: a hundred and twenty sessions of that now, no crashes.
315. **Fixed: memory.** Every block you'd ever seen kept its room after it was gone. Ten megabytes less after an hour of driving about.
316. **Fewer messages:** OUT OF BREATH twice and then the bar's enough; nothing you didn't chase tells you it got away. A gangster you barge gives you one warning.
317. **Fixed: gangs blaming you for nothing.** A cop's stray bullet that hits a gangster isn't your fault any more, and the guards with bats in the hideouts no longer turn up "already hurt", which used to set the whole gang on you from streets away.
318. **No more arrows on the ground,** unless you ask for them in Phone, CONTROLS. An old save doesn't bring them back.
319. **The story starts over,** the way it was meant to: eleven dollars, an eviction notice with confetti in it, and a job at the Pink Pelican. Nobody gets fired. A bachelor party runs out on the tab, and Val comes home with you.
320. **Five more missions,** so chapter one's all there: PAST DUE (Barry's car, with Barry in it), AMATEUR NIGHT (Val's stage), EXTRA HOT (the noodle run), SUNDAY DRIVER (Gran's prescription), HOUSE CAT (Lionel, a jeweler's and Kirby). A scene at the end, when the rent's paid.
321. **Val's stage.** One set a night. Balance, five moves, five regulars who want different things, a bow to keep the money, a broom if you fall. Four costumes, each worse than the last.
322. **New faces and rooms** for the scenes: Gran, Lionel, Barry, the groom, Kirby, upstairs at home, the stage, Ferro Towing, Lionel's shop.
323. **Kirby** has to be asked for, if the story's opening the city: she's at home till Lionel gives her a harness. After that she wears it.
324. **The third slot is Val's.** Her name, her letter, somebody else's body for now.
325. **Texts** tell you who's got work next. The STORY page can skip to any mission while everything's open.
326. One thing at a time at the bottom of the screen: the name of the district waits till they've finished talking.
327. **Races are races now.** Two of the three used to set off the wrong way and turn up a minute later. They start pointing down the road, all three, every race.
328. You can hear the Pelican from the street, and properly from the inside.

## Polish before the first run at chapter one
329. **There's somebody there now.** Richie, Val, Auntie Mo, Gran and Lionel stand at their own spots, dressed like their pictures, and turn round and talk when you walk up. The letter hangs over their heads. (Their looks live in `cast.cpp`, CAST_.)
330. The noodle run has customers: they wave till you get there and dance when they've got their bowl. The last one's in uniform.
331. The bachelor party's dressed for it: pink shirt, blue shirt, sunglasses.
332. Barry's in the back seat while you drive, and asleep on the sidewalk once his car's sold. Gran rides up front.
333. Everybody who belongs to a spot (dealers, fences, fares) has a shadow, like the rest of the street.
334. **Under a SPRAY & PRAY the roof rolls back**, so you see the car change color and you see yourself get out.
335. Missions keep the screen clearer: no nitro tip, ARRIVED or ROBBERY OPPORTUNITY on top of a lesson, and nobody talks over the mission's name.
336. After Val's set the wipe used to stick behind MISSION PASSED. It finishes first now.
337. **The stage is a lot lighter:** the whole city was still being drawn behind it. 65 draws and 23,000 triangles down to 5 and 1,300.
338. Story pictures are unpacked as they're needed and put away after, instead of all 46 at the first scene: shorter wait, about 4 MB back.
339. L doesn't offer to shout at an empty shop. NO REFUNDS isn't hidden behind the money. A place's name card goes away when you do.
340. The letter tucks itself away when you're face to face, you can't walk through whoever you came to see, and a mission starts with a clean screen.
341. **The little map keeps to the job.** On a mission it shows where you're going, your own places and whatever that mission's about. Everything else comes back when it's over.
342. **Nobody calls the cops on your first night.** Hospitality could end with a chase nobody had explained yet, and you couldn't get in your own front door.
343. Cars you're lent for a job take about twice the beating. Barry still notices every bump.
344. Lose Gran's race and the others ease off a bit next time, up to three times.
345. NEAR MISS and the rest sit under Barry's bar and the race clock instead of on top of them. Dealers you happen to drive past don't interrupt a job.

## After the first night with chapter one
346. **The save menu.** Setting it up, the game told the console "language: not set", the console turned that down, and the fridge came up instead, every time. Now it asks the console what it's set to and hands that over. The fridge is gone: if the console still says no, our own copy asks the same things in the same order, and has the console's answer in the corner.
347. CONTINUE, LOAD GAME, NEW GAME along the bottom of the title screen. Loading says when it's done.
348. **Drifting downhill no longer freezes.** Any hill steeper than a gentle one counted as taking off, and nothing steers in the air: half a second of a car that wouldn't turn, then a jolt. She only leaves the ground now when it really drops away. If she does take off sideways she keeps turning and lands still sliding.
349. Still on the handbrake with the stick thrown over the other way: she comes round, instead of going stiff. A brush with a wall doesn't end a slide.
350. The little pause on a bump is only for proper crashes.
351. **No more speed lines** at the edges of the screen.
352. **Val's stage, repainted.** The flat cut-out is gone: she's lit and outlined, with a face, eyeliner, hoops, gloves and boots, and she bends properly in every move. Velvet curtains, a glowing PINK PELICAN sign, spotlights, a mirror ball, footlights and a shine on the floor. The front row have hats, hair and hands to throw money with, and candles.
353. The three costumes are real costumes now: the astronaut's helmet, the banker's hat and briefcase, the lobster's claws.
354. What the crowd says moved to the left, and CLIMB stops below the sign, so nothing covers her at the top of the pole. Still light: 18 draws.

## The girls have lives now
355. **They pick up bags.** Drop one, or leave one where you fell, and whoever's behind you with a hand free runs over and gets it. GRAB BAG on the crew wheel sends her for one further off. LEAVE IT if you'd rather she didn't.
356. You can see what they're carrying: a duffel across the back, a second one in the hand, and little bags on top of their names. The duffels look like duffels.
357. **GRAB LOOT works in gang hideouts.** They empty the crates and take what's on the table, one each. The safe's still yours.
358. If one of them ends up in hospital her bags stay where she fell, instead of vanishing. Two bags means pistol only for them too.
359. At home, PUT THE LOT AWAY takes what's in the girls' bags as well, and their dirty cash gets laundered with yours.
360. **Everybody's hair.** Buy the dye once and use it on all three of them from the wardrobe at home, or by talking to her: R goes to the next girl. Val's hair dyes too now, and the black streaks stay black.
361. **They do things at home.** Thirteen new animations: phone on the couch, video games, a nap, the arcade machine, two dances, a mug of something, petting Kirby, adding to the plan, yoga, the mirror, pizza on the floor, texting. They walk from one to the next, look up when you come over, and have something to say about it.
362. **They're not always in.** Each of them has her own day. They head out and come back while you're sat there, and if you go where the map says she is, she's there. Say hi and she'll come with you.
363. Start a fight round the corner from one of them and she turns up in the middle of it.
364. Switching to somebody who's out puts you where she is, not at home. Time passes indoors.

365. **Crew wheel:** ATTACK and SPLIT UP have swapped places. ATTACK's on the left now, and with nobody to fight that spot is GIVE BAG or TAKE BAG. It works in the car as well as on foot.
366. The buttons along the bottom of the crew wheel say what they do: TELL NYX, TELL BOTH, PLAY AS NYX. SLOW DOWN has its own icon.
367. **Cable cars, rebuilt at the right size.** The old ones were shorter than the people riding them. Now there's headroom, benches back to back, brass poles, and a board down each side to stand on.
368. You hang off it properly: hand round the pole, leaning out. The girls hop on with you, one up front and one on the other side, and hop off when you do. Kirby runs alongside.
369. The film camera has its own set of shots for the cable car, keeps to the side you're on, and doesn't show the see-through outline any more. There are other passengers, and they change at every stop.
370. **STEP ON IT means it now.** She goes flat out, picks a gap and goes for it: weaves lane to lane, takes the wrong side, splits the middle, slides the corners, nitro on the straights, and a handbrake turn to park. About twice as fast across town as before, even with the extra traffic.
371. There's something to cut up: while she's at it, traffic turns up on the road she's about to take. If it's completely jammed she leans on the horn and people move over.
372. The girls have plenty to say about it: close ones, slides, jumps, dents, and getting there. The film camera stays on the angles where you can see what's coming.
373. **Getaways:** same driving, and she thinks. She picks the way out with the fewest cop cars on it, takes corners to break their line of sight, and doesn't U-turn into them. In testing she used to get you busted every time.
374. **Nobody gets stranded.** Told to drive from up an alley, a back garden or the middle of a park, the girls used to push the wall for ever. Now they work out the way back to a road, in reverse if that's quicker.
375. **Traffic** keeps its distance from the bumper in front, lets whoever gets to a crossing first go first, and waits for oncoming cars before turning across them. Less than half the bumps.
376. **Cops and gang cars** slow for corners, go round people instead of through them, spread out round you instead of piling into each other, and don't get lost when they come off the pavement onto a side street.
377. The girls stop for people crossing when they're driving normally.

## Chapters two and three

378. **The rest of the story's in.** Sixteen new missions, 21 new scenes, and an ending. Chapter two's called PAID and chapter three's called OWED, and they were written in one go.
379. **New people:** Sonny Pew, Deacon, Detective Ortiz, Sage, Clay Holloway and Linda, all drawn for the scenes and standing about in the city with work for you. Doug's had six more jobs.
380. **New things to drive and do:** a getaway truck with a stove on the back, a flamingo raft on a rope, a prison van you jump out of, a sound truck that moves cars with the bass, and nine thousand gallons of something in a tanker.
381. **Homeli tower:** seven floors, somebody you know on every one of them, and one where you're the cat.
382. **The price** of the building is on the mission passed screen, and from ENCORE on it falls.
383. **The parking lot.** Once they're living in it there's a stove, string lights and four chairs across from home.
384. **Favors:** Ortiz sells one at a time at the station. The Saints, Spray & Pray, Val's stage and a morning's rent all change once you've done the job that earns it.
385. **STORY on the phone** has all three chapters. Left and right turn the page.
386. **STORY OPENS IT** covers the whole city now, not just what chapter one teaches.
387. A jump across town could leave you looking at the loading wipe for good if the place you landed was too far from where you left. Fixed.
388. The radio, the armored trucks and the turf signs keep quiet while you're on a job.
389. **The test machines, not the game.** GitHub's test computer fell over at random while handing a city block to its graphics driver. The version from before chapters two and three does it there too, it still does it with every thread of ours switched off, and the memory checkers find nothing wrong in the game. With one of the C library's shortcuts off on that machine it stopped (72 runs, none down; about one in ten before). Nothing changes on the Vita.
390. The arrows at the edge of the screen for whoever you've left behind keep off the mission card and the street name over the map.
391. KIRBY'LL CATCH YOU UP comes up less.
392. **RIDE ME**, a rideshare app on the phone. Pick a place and one of five kinds of ride, and a stranger comes for you in their own car. Twelve drivers, all with something to say: □ GO ON, ○ SHH. You rate them, they rate you, and a bad enough rating means nobody will come. Prices surge in the rain, at rush hour, late at night and when the police want you.
393. RIDE ME SIDEWAYS comes when you're wanted, and runs from the police for you. RIDE ME SLOW never does over twenty.
394. The phone has eleven pages now, and the tabs along the top are a bit narrower to fit.
395. **Six new tunes, one for each station**, each picked to be nothing like anything else on the dial: a waltz with an accordion (LOW VISIBILITY), a beat built on a reversing truck (SLAP TAX), dungeon techno (HILLTOP HARNESS), one very slow, very heavy riff (BLOWN CONE), a slow dance with three sisters going ooh (THREE WHEEL) and drum and bass (NO HEADLIGHTS).
396. **Every station has its own few seconds between tunes**: a bell buoy and a foghorn, a whistle and somebody's tires, a whip, an amp being plugged in, a car on hydraulics with a horn he's proud of, and somebody else's car being unlocked.
397. A tune goes round once and not twice, so you hear more of them on a drive. The radio's card sits under whatever you're being told to do.
398. Ran the whole story in order with everything locked. Every job can be picked up once the one before it is done, and nothing you need for a job is still locked when you're on it.
399. When the girl who'd normally text you about a job is the one you're playing as, Neato sends it instead, in Neato's own words.

## The story, locked in

400. **The heart of it.** Seven new scenes and three rewritten ones, threaded through all three chapters: three spoons of soup on a roof with no railing, nine people and one of them's a coat, Val teaching Neato to walk, and something Nyx finds while she's looking for the coupon. It starts on the first page with eleven dollars, and on the last page you find out where they came from.
401. **Nyx and Neato stop speaking** for a stretch of chapter three. You can hear it in the jobs as well as the scenes.
402. **A proper ending.** The deed gets signed, a month goes by, the three of them walk into the Pelican, and then everybody you've worked for gets a page saying how it turned out.
403. New drawings: five of the girls (Nyx with something on her mind, Neato pleased, Neato caught out, Neato in the hat) and six new pictures, including a rooftop, a bus ticket, and a door from the inside.
404. **The walk-ins.** At the bank, at Homeli tower and at the end, the three of them walk in at half speed with the music up, and it stops on each one to tell you who you're looking at. ○ skips it.
405. **THE MANAGEMENT:** a purple hat with a leopard band and a pink feather, and a white fur with it. Val gives you it in chapter two, or THREADZ sells it. People on the street call you boss while you've got it on.
406. **Run the Pink Pelican.** There's an office door to the right of the entrance. Pick who's on tonight out of six posters, pick whether the glasses get filled halfway or to the top, and empty the till in the morning. One of the girls texts you how it went. A full glass brings in regulars and the regulars are what makes it pay.
407. **The girls notice things.** Whoever's with you points out what's easy to miss and there's an arrow on it: safes, the camera, the note with the code, the tapes, the alarm box, back doors, hideouts, dumpsters, packages, ramps, loaded vans, dealers, an ATM when your pockets are full, a spray shop when the police know the car, and about twenty more. Each of the three says it her own way.
408. **They teach as well.** The first three times, the button you need is under what she says. After that she just says it, and less often.
409. **They have ideas.** Drive past a store, a jeweler's or a bank and somebody might suggest it: D-pad right, and it's on your map. If she's driving, she turns round and goes there.
410. **They talk on the way.** Twenty-five conversations between the three of them that move on as the story does, and something to say about every landmark the first time you go past it.
411. On your own with just the cat? Kirby spots things too. She's less specific.
412. CONTROLS has a switch for each: THE GIRLS POINT THINGS OUT, and THE GIRLS CHAT ON THE WAY.
413. Long captions in the scenes go onto a second row instead of off the edge.
414. **Hits land.** A flash where the punch connects, whoever it is lights up and shivers while the world holds still, the camera gets shoved the way you swung, and teeth come out. Bats, golf clubs, and people running into each other get it too.
415. **The last one goes down slow.** Put two or more down and the last of them drops in slow motion with the camera in close. After that it waits a while before it does it again.
416. Anybody thrown in the air comes down the right way up, bounces once, kicks up dust and sees stars. The thud is when they land now, not when they take off.
417. People you're fighting leave each other room, so you can see who's who and who's about to swing.
418. **Money pops.** Floor somebody and the bills go up in the air when he lands. Anything you earn flies up off the street into the counter, and the counter jumps as it lands. Swapping girls doesn't count as a payday anymore.
419. **Crashes have weight.** Sparks for a knock; glass, paint and dust for a proper one; the car rocks on its springs and the camera goes with it. Hitting a person has its own.
420. **Explosions are drawn.** One big cloud with an ink line round it that burns down to smoke, and wheels, doors and a bumper that come off, bounce down the road and stay there.
421. Getting in and out of a car: her shadow goes in with her instead of waiting in the street, she doesn't flicker on the roof on the way out, and the car dips when she sits down.
422. Knocking somebody out inside a store finally feels like you hit him.
423. The button press that finishes a job can't also open the next door along. Signing the deed outside the Pelican could put you in the office on top of the ending.
424. Punches toned down: a small spark the size of a fist that is gone in a tenth of a second, nothing flying off it, nobody lighting up white, and one tooth at most. Same for bats and for getting hit yourself. Crashes, explosions and money are as they were.
425. **No sparks on punches.** How they take it does the work now. Nothing flashes and no teeth come out, for fists, bats or golf clubs.
426. **Getting hit has a whole-body animation, and the game holds still on the moment it lands.** A jab snaps the head back and opens the chest; a right hand whips them round over their own feet; one in the stomach folds them in half; one from behind sends them stumbling forward. Two down, one to go and they stand there woozy with their guard round their knees.
427. **Four ways to go down instead of one.** Spun round on to their face, knocked clean off their feet, straight back, or nobody home: they stand there swaying for a second and go over like a tree.
428. The girls take punches the same way, and a bat puts them on their back properly.

## The big check (January 1)

Found by robots playing thousands of minutes with a checker watching every bit of memory, then by going through every mission step by step: dying, leaving, swapping girls and losing the car at each one.

429. **Menus, pop-ups, messages and the wipe ran at double speed on a real Vita**, and store guards fired twice as often as they should. They were timed by the frame on a 30 a second test machine, and the Vita does 60. Everything's timed by the clock now.
430. **Possible crashes fixed.** A roadblock with spikes at four stars or more, the gunboats in Silent Retreat, races, and starting a side job in a fire engine could all read memory that had just been thrown away. That whole kind of mistake can't happen any more: the lists of cars and people never move.
431. **Your own car isn't wrecked any more** if you've parked where a mission wants to put its car. It gets moved over, with everything in the trunk.
432. People who were shooting at you when you failed a mission go home. They used to stay, and shoot you in the next try as well.
433. A card that came up in the middle of the wipe between places could freeze the game for good.
434. Saving halfway through the bank job lost the bag. Failing Open House left whoever was with you waiting outside forever. Drift setups on your 21st car and up weren't saved.
435. Nothing sits on top of what people are saying any more: messages wait their turn, and plaques, markers and arrows keep off the speech, the cards, the money and the map. The police searchlight doesn't white everybody out.
436. **The first streets you woke up in could be missing their shop signs** on a real Vita: they were being built before the signs had come off the memory card.
437. **Saves are sealed.** If one goes bad on the memory card, the game notices and opens the one before it instead.

And then the speed, with the same city and the same pictures, dot for dot:

438. **Starting up is about three times quicker** (measured here with a pretend memory card, not on a Vita yet). The files are squeezed (25 MB to read before the title is now 7), the city's layout is worked out beforehand instead of every time, and the streets go up on another core while the girls load, and behind the title screen.
439. **No more freeze after WASTED, BUSTED or a failed mission.** The streets you're going to are built while the card's up. It used to stop dead for about a second.
440. Switching to somebody across town starts building her streets the moment you pick her, so there's less waiting behind the wipe.

## People in the cars, the road, and the menus (January 1, evening)

441. **You can tell who's in the car.** Everybody's drawn again from scratch, one window at a time: Neato's bob and ears, Nyx's spikes, Val's long hair, cops in caps, and all sorts of people in traffic. Everybody has a head the same size whatever they're driving, and a dye job or a new top shows through the glass. Daydream, Toastr and the fire engine had nobody in them at all, and now they do.
442. **Kirby's toned down.** She's smaller, tinted by the glass like everybody else, and sits low between the seats instead of filling the back window.
443. **The road feels like a road.** Going up or down a curb bumps the front and then the back, with a thud. Grass and sand fly off the back wheels. Old cars puff, fast ones pop when you lift off, and trucks beep in reverse.
444. **Hubcaps.** A hard hit can knock one off. It rolls away down the street, wobbles and falls over, and that wheel stays bare until the car's fixed.
445. **The phone and menus move.** Pages slide in the way you turned, holding a direction or L/R keeps going, the stick works on more pages, and you can tap a page's name to go to it.
446. The money page is full: what's on you, what the other two have, VENMOO, what your goods at home are worth, and your best earner.
447. Distances are in feet and miles, money has commas ($12,500), and the spelling's American all the way through. The dealership list goes cheapest to dearest.

And the speed run and bug search at the end, which every pass gets from here on:

448. **The minimap costs a fifth of what it did** when it redraws the streets round you, which was the biggest single thing going on while you drove. Same map, dot for dot. Driving costs about 7% less overall.
449. The color wash over the picture sends about a tenth of what it did to the graphics chip. Same picture, dot for dot.

Found by looking at pictures of robots playing, every few seconds:

450. **Nothing overlaps down the left side any more.** Old messages give way when there's a card above them, a girl's marker keeps off whatever's being said, and STRAIGHT AHEAD fits next to the distance. HOLD SELECT: HIDE is inside its card. Two girls' markers side by side don't run their distances together, they keep off the bar at the top, and a button to press waits for the texts to move up out of its way.
451. **WASTED and BUSTED have the screen to themselves.** Texts that come in while it's up wait until you're back on your feet.
452. A Ride Me driver talking to you makes room when one of the girls is texting at the same time.
453. Markers for the girls, races and jumps were still in meters. Commas at home, in the stash, on Val's stage and in the tattoo shop. The story page doesn't write over itself on Couch Surfing.
454. The robots that test the game had been spending most of their day in the apartment. They get out more now.
455. The girls' markers keep off the texts, the messages on the left and the name of the place you've just driven into. The dark bar in the menus keeps up when you hold a direction.

## From the play test (January 1, late)

456. The press that gets you out of the house can't put you straight back in, and next to the door the door wins over the save spot.
457. The log says more: how many frames came late in each ten seconds, and where the worst one's time went.

## The Bay (January 2, small hours)

458. Five new cars that belong here. The LeSofa, a big old sedan in candy paint on rims that never stop turning. The Virtue, a hybrid with a kayak and nine bumper stickers. The Shuttle, which says NOT A BUS on the roof. The Wayno, which drives itself. The Landlord, a van somebody lives in, with a tarp, a solar panel and tomatoes. All five are for sale on LemonLot and can be painted gold.
459. Every neighborhood has its own traffic and its own cars at the curb: lowriders and scrapers in Mission Flats, vans people live in out at Outer Nowhere, Waynos downtown, shuttles around Market South.
460. Hydraulics. Stopped in an El Suave, X makes it hop, and the stick picks which end or side goes up. Keep tapping and it goes higher. Other people's do it at red lights.
461. Sideshows. After half past nine at night there are three on the map. Cars block the junction, two scrapers go round in the middle and everybody films it. Drive in and do donuts until they lose their minds, somebody leaves you a gold LeSofa, and then the police turn up. No money in it.
462. Waynos drive slowly and now and then stop dead with their hazards on to think. Pull the door open and there's nobody to throw out.
463. Electric cars sound electric: a whine that follows the wheels, no gears, no starter.
464. The manure tanker could turn up red and the red fire engine brown, if the other one had been seen first. Each has its own paint now.
465. Cars that come in one color, or only a few, are built once each instead of ten times, which saves memory.
466. The cars and people at a sideshow turn up one at a time while you're still down the street, so it never costs a frame, and there are fewer passers-by while it's on.
467. The "holding fire on cops" label gets out of the way of the girls' messages.

## From the play test (January 2, night)

468. Sprinting: left and right always answer. Once the camera had swung round behind you, small moves of the stick were being ignored completely. Now any move of the thumb turns her by that much right then, a new direction is read straight off the screen, and holding it to one side keeps her coming round.
469. After WASTED or BUSTED she walked about without moving her legs for a couple of seconds. Same when one of the girls turned up from home. Both fixed, and hailing or picking something up no longer freezes the legs of somebody who's already walking.
470. Steering in cars is about twice as quick and works at any speed: the stick turns the car, that way, straight away. Full lock flat out scrubs off speed until the corner's makeable. X swings the back round even when you're too slow for a slide.
471. Steering against a slide turns you the other way at once. Before, the car carried on round the first way for up to half a second. Tapping the gas still holds a slide if you mean it.
472. Nose against a wall, she comes round along it instead of sitting there pushing.
473. Holding circle for nitro into a wall no longer switched the engine off and hid you under the dashboard.
474. A knock from another car never starts a slide by itself.
475. The girls stick with you. Get in a car and anybody near enough runs for it, even if she'd been told to wait, and whoever's driving holds on for her. After a swap they follow instead of standing where you left them. Told to wait and you go a long way off, they come after you.
476. Picked up by one of them, the other one comes too.
477. Front wheels on full lock stay under the car instead of sticking out on white plates.
478. The little black box next to a dollar figure was your bags. It's a picture of a bag now, it says IN YOUR BAG, and it goes away after a few seconds.
479. The boxes next to the wanted stars are police cars now, crossed out as you wreck them.

## The long night (January 2, until morning)

480. Val has a body of her own, and it's the one you picked from: Avery, in a purple dress and opera gloves, with Val's hair, face and clothes that change. On the street, at home, in the scenes and on the stage she's the same person.
481. Val's act at the Pelican is pixel art again, redrawn from scratch: her, the pole, the curtain, the lights and a front row that reacts. START asks whether to keep going or walk off. Walk off and she keeps what's in her boot, but not what's still on the floor.
482. Shadows have the right shape. People, cars, lamps, trees and buildings throw their own outline, long in the evening and short at noon. After dark, street lamps throw them too, and they swing round as you walk past.
483. Roofs get shade from the taller buildings next door.
484. Two new stations. RENT CONTROL 80.8 is rap beats: four of them, big drums, 808s, no words. SLOW LANE FM is R&B: three slow ones with a singing robot. Both have their own ads and idents.
485. The map has tabs. SELECT goes to the next one: robberies, hideouts, safehouses, businesses, shops, side jobs, drug deals, rides, things to do, sights. The cursor jumps to the nearest one, the four nearest are listed with how far they are, and X sends you there. Hold SELECT and the D-pad goes either way, or just tap one.
486. Hideouts nobody's found yet are question marks on their own tab, about where they are. Places you've robbed today say when they open again.
487. Motorcycles and bikes. The Donor 900 (very fast), the Kneecap 250 (a dirt bike that goes sideways), the Midlife (loud, wide, has a vest), the Mopey (a scooter) and the Nobrakes (a bicycle). They're parked at the curb in twos and threes, in traffic, and on LemonLot.
488. Everybody's drawn on them properly: hands on the bars, feet on the pegs, leaning into corners, a foot down at the lights. You can shoot from one, one hand on the bars.
489. Hold CIRCLE for a wheelie. It counts the feet.
490. One of the girls gets on behind you and holds on. If there's a third, she gets her own bike and follows.
491. Kirby rides in the milk crate if there is one, and on the back or the tank if there isn't.
492. Hit something hard and you go over the handlebars. So do they. You can knock people off, or pull them off at the lights.
493. Dirt bikes go about in packs, more of them after dark, and now and then one goes by on its back wheel.
494. Four new engine sounds. The bicycle hasn't got one.
495. HOW TO has a page on two wheels, and the list fits again.
496. At home, standing at the wardrobe gets you the wardrobe even if one of the girls is stood next to it.
497. When one of the girls gives you a lift, she gets out too once you're there and comes along. And after a swap there's a moment before a cop who's standing next to you can arrest you.
498. The log says what was going on when a frame came late.
499. Boats and jet skis are new. You can see into them, and whoever's on board: her at the wheel, one of the girls next to her, the other one on the back seat with her arms out. On a jet ski the second one holds on behind. The speedboat's called the Loan Shark now.
500. Getting off a boat, the girls get off onto the pier with you. Before, they could end up standing in the water.
501. The sea lions have moved to the middle of their harbor and you can't drive through them any more. The line on the map goes round piers instead of through them.
502. Boats don't have turn signals.
503. Val has her own picture on the save menu. Games saved as her showed Neato.
504. Something in the Water: a show home you've parked right up against counts when you spray it. It used to miss.

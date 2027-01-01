// Chapters two and three, written in one go: what's planted in the first half of this file gets dug up in the second.
// (Richie's list. The lamp. Who took his shoes off. "It's a journey." The eleven dollars. Rule three. The coupon.)
// ---------------------------------------------------------------- 14, FAMILY BUSINESS: Sonny Pew would like to report a theft, later
static const Panel P14[] = {
    {0, FULL, "gunshop", 0, 0, 0, {{SONNY_A, 150, 1, false}, NOBODY}},
    {1, LEFT, "gunshop", 30, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "gunshop", -50, 0, 0, {{SONNY_A, 176, 1, false}, NOBODY}},
    {2, FULL, "gunshop", 14, 0, 0, {{NYX_A, 56, 6, true}, {SONNY_A, 168, 1, false}, NOBODY}},
    {3, FULL, "gunshop", 6, 0, 0, {{SONNY_B, 120, 1, false}, NOBODY}},
    {4, FULL, "gunshop", 10, 0, 0, {{NEATO_A, 58, 6, true}, {SONNY_A, 168, 1, false}, NOBODY}}};
static const Line L14[] = {
    {0, CAP, "Pew & Sons. Guns, ammo, and a sad sort of quiet."},
    {0, SONNY, "Welcome to Pew and Sons! Buy one, get one! Buy two, get a form to fill in!"},
    {1, NEATO, "Which son are you?"},
    {2, SONNY, "Sonny. There used to be four of us."},
    {3, NYX, "What happened to the other three?"},
    {4, SONNY, "Grand opening."},
    {4, CAP, "He looked out of the window for a while."},
    {5, NEATO, "Richie said something about a truck."},
    {5, SONNY, "Right! Yes! My gun truck's been stolen."},
    {5, NEATO, "When?"},
    {5, SONNY, "In about ten minutes. By you."},
    {5, SONNY, "I claim on the truck, you keep what's in the back. Nobody gets hurt. It'd make a nice change."},
    {3, NYX, "And the driver knows?"},
    {4, SONNY, "...I KNEW there was something."}, {0, END, 0}};
// ---------------------------------------------------------------- 15, NOISE COMPLAINT: a very quiet man with very big speakers
static const Panel P15[] = {
    {0, FULL, "block", 0, 0, 0, {{DEACON_A, 120, 1, false}, NOBODY}},
    {1, LEFT, "block", 24, 0, 0, {{NYX_A, 66, 4, false}, NOBODY}},
    {1, RIGHT, "block", -60, 0, 0, {{DEACON_A, 178, 1, false}, NOBODY}},
    {2, FULL, "block", 12, 0, 0, {{NEATO_A, 56, 6, true}, {DEACON_A, 170, 1, false}, NOBODY}},
    {3, FULL, "block", 20, 0, 0, {{DEACON_B, 120, 1, false}, NOBODY}},
    {4, FULL, "block", 8, 0, 0, {{NYX_A, 66, 4, true}, {NEATO_A, 168, 6, false}, NOBODY}}};
static const Line L15[] = {
    {0, CAP, "The Mission. Deacon's block. Everybody's being careful."},
    {0, DEACON, "Thank you for coming. Phones away, please. The last man who filmed me is a garden now."},
    {1, NYX, "Wait. Are those the Mark Threes? With the BELT drive?"},
    {2, DEACON, "...You play?"},
    {1, NYX, "Every night! At the Pelican! To, like, NINE people!"},
    {3, DEACON, "Then you know. To open your whole heart to a room. And have somebody BOO."},
    {3, NEATO, "Somebody booed you?"},
    {4, DEACON, "From a moving car. I had forty minutes left."},
    {3, DEACON, "They're coming back tonight, for my speakers. I'm going to finish my set. You're going to make sure I can."},
    {3, NEATO, "How long is it?"},
    {3, DEACON, "It isn't long. It's a journey."},
    {5, NYX, "That's what people say when it's long."}, {0, END, 0}};
// ---------------------------------------------------------------- 16, ONE STAR
static const Panel P16[] = {
    {0, FULL, "block", 14, 0, 0, {{DEACON_A, 166, 1, false}, {NYX_A, 58, 5, true}, NOBODY}},
    {1, FULL, "onestar", 8, 0, 0, {NOBODY}},
    {2, FULL, "block", 20, 0, 0, {{DEACON_B, 120, 1, false}, NOBODY}},
    {3, LEFT, "block", 30, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {3, RIGHT, "block", -50, 0, 0, {{DEACON_A, 178, 1, false}, NOBODY}},
    {4, FULL, "block", 6, 0, 0, {{DEACON_A, 120, 1, false}, NOBODY}}};
static const Line L16[] = {
    {0, CAP, "Deacon put his mixtape online. It's been up for nine minutes."},
    {0, DEACON, "Read it to me again."},
    {0, NYX, "Deacon, you really don't have to--"},
    {0, DEACON, "Again."},
    {1, NYX, "\"Too loud. One star.\""},
    {2, DEACON, "ONE."},
    {3, NEATO, "Some people just don't know music."},
    {4, DEACON, "These people are about to. I've got the address. There's six of them, and they share a phone."},
    {3, NEATO, "So you want us to, what. Ask them to change it?"},
    {5, DEACON, "I want them to hear it. All of it. Take the stereo. Turn it up. Then do whatever it is you do."},
    {3, NEATO, "What is it we do?"},
    {5, DEACON, "Richie said hospitality."}, {0, END, 0}};
// ---------------------------------------------------------------- 17, OFFICER MATERIAL: corrupt, not disorganized
static const Panel P17[] = {
    {0, FULL, "squad", 0, 0, 0, {{ORTIZ_A, 150, 1, false}, NOBODY}},
    {1, LEFT, "squad", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "squad", -40, 0, 0, {{ORTIZ_A, 176, 1, false}, NOBODY}},
    {2, FULL, "receipt", 8, 0, 0, {NOBODY}},
    {3, FULL, "squad", 12, 0, 0, {{NYX_A, 56, 5, true}, {ORTIZ_A, 168, 1, false}, NOBODY}},
    {4, FULL, "squad", 6, 0, 0, {{ORTIZ_B, 120, 1, false}, NOBODY}}};
static const Line L17[] = {
    {0, CAP, "Detective Ortiz. Three weeks from retirement, for eleven years."},
    {0, ORTIZ, "You're the two with the groom's car."},
    {1, NEATO, "What groom?"},
    {2, ORTIZ, "Good answer. That's forty dollars."},
    {1, NEATO, "For WHAT?"},
    {2, ORTIZ, "For me not hearing the question. And here's your receipt."},
    {3, CAP, "It was a real receipt. It had the tax on it."},
    {4, NYX, "You give people RECEIPTS?"},
    {4, ORTIZ, "I'm corrupt. I'm not disorganized."},
    {5, ORTIZ, "Now. I've got three calls to answer, a bad knee and a crossword."},
    {5, ORTIZ, "You two answer the calls. I'll be in the back, with the crossword."},
    {4, NYX, "But we're not cops."},
    {5, ORTIZ, "Have you MET the cops? There's a car outside. Don't ask for the keys. I'd like to say you didn't."}, {0, END, 0}};
// ---------------------------------------------------------------- 18, GOOD ENERGY
static const Panel P18[] = {
    {0, FULL, "dome", 0, 0, 0, {{SAGE_A, 120, 1, false}, NOBODY}},
    {1, LEFT, "dome", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "dome", -50, 0, 0, {{SAGE_A, 178, 1, false}, NOBODY}},
    {2, FULL, "dome", 10, 0, 0, {{NYX_A, 58, 5, true}, {SAGE_A, 170, 1, false}, NOBODY}},
    {3, FULL, "dome", 16, 0, 0, {{SAGE_B, 120, 1, false}, NOBODY}},
    {4, FULL, "dome", 6, 0, 0, {{NEATO_A, 58, 6, true}, {SAGE_A, 170, 1, false}, NOBODY}}};
static const Line L18[] = {
    {0, CAP, "The Sage Collective. Breathe in. That'll be sixty dollars."},
    {0, SAGE, "I'm sensing SO much rent in your aura."},
    {1, NEATO, "Is that bad?"},
    {2, SAGE, "It's very heavy. You should give some of it to me."},
    {3, NYX, "Ooh. What do the crystals do?"},
    {3, SAGE, "These ones open your heart. These ones open your third eye."},
    {3, SAGE, "And THESE ones open your jaw, and you tell a bus about your mother for nine hours."},
    {5, NEATO, "Those ones aren't crystals."},
    {5, SAGE, "They're crystal-ADJACENT."},
    {4, SAGE, "My chemist's gone on a journey. He's on top of the bus."},
    {4, SAGE, "So I need a batch by tonight. Follow the steps. And whatever you do, don't breathe in."},
    {5, NEATO, "For how long?"},
    {4, SAGE, "Namaste!"}, {0, END, 0}};
// ---------------------------------------------------------------- 19, SILENT RETREAT. Look who's paid for the boat
static const Panel P19[] = {
    {0, FULL, "dock", 0, 0, 0, {{SAGE_A, 120, 1, false}, NOBODY}},
    {1, LEFT, "dock", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "dock", -60, 0, 0, {{SAGE_A, 178, 1, false}, NOBODY}},
    {2, FULL, "dock", 10, 0, 0, {{NYX_A, 58, 5, true}, {SAGE_A, 170, 1, false}, NOBODY}},
    {3, FULL, "dock", 24, 0, 0, {{CLAY_A, 120, 1, false}, NOBODY}},
    {4, FULL, "dock", 6, 0, 0, {{NEATO_A, 58, 6, true}, {SAGE_B, 170, 1, false}, NOBODY}}};
static const Line L19[] = {
    {0, CAP, "Pier Row, after dark. Five guests, at nine hundred dollars each."},
    {0, SAGE, "They've all taken a vow of silence. It's SO moving. It's mostly so nobody asks about the luggage."},
    {1, NEATO, "What's in the luggage?"},
    {2, SAGE, "Growth."},
    {3, NYX, "So they can't say ANYTHING?"},
    {3, SAGE, "Not a word till breakfast. No matter what. It's in the waiver."},
    {4, CAP, "One of them had no shoes on. He smiled. He had a lot of teeth."},
    {5, NEATO, "Who's that one?"},
    {5, SAGE, "That one paid for the boat."},
    {5, SAGE, "Get them over to the ashram. And drive NICELY. If anybody falls in, they won't mention it."}, {0, END, 0}};
// ---------------------------------------------------------------- 20, PRIME CUT: Richie's bought flowers
static const Panel P20[] = {
    {0, FULL, "bar", 10, "barfront", 0, {{RICHIE_A, 156, 2, false}, NOBODY}},
    {1, LEFT, "bar", 40, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "bar", -40, 0, 0, {{RICHIE_A, 176, 2, false}, NOBODY}},
    {2, FULL, "bar", 20, 0, 0, {{VAL_A, 58, 3, true}, {RICHIE_A, 168, 2, false}, NOBODY}},
    {3, FULL, "bar", 0, 0, BURST, {{RICHIE_B, 120, 3, false}, NOBODY}},
    {4, FULL, "bar", 14, 0, 0, {{NYX_A, 62, 5, true}, {NEATO_A, 172, 6, false}, NOBODY}}};
static const Line L20[] = {
    {0, CAP, "The Pink Pelican. Richie's bought flowers. That's how bad it is."},
    {0, RICHIE, "Girls! My GIRLS! Sit! Have a beer! Have the WHOLE beer!"},
    {1, NEATO, "What did you do?"},
    {2, RICHIE, "Can't a man pour a full beer?"},
    {3, VAL, "He's wearing a clean shirt. Somebody's died, or they're about to."},
    {3, RICHIE, "Okay! So! There's a little thing tonight at the Moo Palace. It's a steakhouse. It's a fight. You're in it."},
    {1, NEATO, "I'm in a FIGHT?"},
    {4, RICHIE, "And I maybe bet the club!"},
    {3, VAL, "THIS club? With my shoes in it?"},
    {4, RICHIE, "It's a sure thing! It's some housewife! Her name's LINDA!"},
    {5, NYX, "Linda. Where have I heard Linda?"},
    {5, NEATO, "It's a common name."}, {0, END, 0}};
// ---------------------------------------------------------------- 21, CLOSING COSTS: the plan, and the only man in the room with a credit score
static const Panel P21[] = {
    {0, FULL, "office", 0, 0, 0, {{RICHIE_A, 156, 2, false}, NOBODY}},
    {1, LEFT, "office", 30, 0, 0, {{NYX_A, 66, 4, false}, NOBODY}},
    {1, RIGHT, "office", -40, 0, 0, {{NEATO_B, 176, 6, false}, NOBODY}},
    {2, FULL, "office", 8, 0, 0, {{RICHIE_A, 120, 2, false}, NOBODY}},
    {3, FULL, "office", 20, 0, 0, {{VAL_A, 58, 3, true}, {NYX_A, 172, 5, false}, NOBODY}},
    {4, FULL, "office", 4, 0, 0, {{NEATO_A, 58, 6, true}, {RICHIE_A, 168, 2, false}, NOBODY}}};
static const Line L21[] = {
    {0, CAP, "Richie's office. The lamp's the only thing in it that's paid for."},
    {0, RICHIE, "So you want to buy your building. You know what it's up to?"},
    {1, NYX, "Fourteen million! I just looked!"},
    {2, NEATO, "NYX."},
    {1, NYX, "...Fourteen million, and a bit."},
    {3, RICHIE, "You need a down payment. First Fault's got one. It's just sitting there, in a vault, in the dark. It's lonely."},
    {4, VAL, "I'll work the room. Men give me their PIN if I look bored enough."},
    {4, NYX, "I'll drive! I already picked the music!"},
    {5, NEATO, "I'll do the vault. What do YOU do, Richie?"},
    {5, RICHIE, "I've got the one thing you girls haven't. A credit score."},
    {5, NEATO, "What is it?"},
    {5, RICHIE, "Two hundred and six."},
    {3, RICHIE, "Bring me the bag. It goes down in my name. By Monday that building's mine. YOURS! I said yours."}, {0, END, 0}};
// ---------------------------------------------------------------- 22, the end of chapter two: Monday
static const Panel P22[] = {
    {0, FULL, "kitchen", 0, 0, 0, {{MO_A, 166, -4, false}, {NYX_A, 56, 5, true}, NOBODY}},
    {1, LEFT, "kitchen", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "kitchen", -80, 0, 0, {{VAL_A, 178, 3, false}, NOBODY}},
    {2, FULL, "kitchen", 8, 0, BURST, {{NYX_B, 120, 5, false}, {NEATO_A, 34, 14, true}, {VAL_A, 208, 10, false}, NOBODY}},
    {3, FULL, "office_b", 0, 0, 0, {{NEATO_A, 56, 6, true}, {VAL_A, 176, 3, false}, NOBODY}},
    {4, FULL, "thelist", 8, 0, 0, {NOBODY}},
    {5, LEFT, "office_b", 24, 0, 0, {{NYX_B, 66, 5, false}, NOBODY}},
    {5, RIGHT, "office_b", -50, 0, 0, {{NEATO_B, 178, 6, true}, NOBODY}},
    {6, FULL, "newlock", 8, 0, 0, {{CLAY_A, 166, 1, false}, NOBODY}},
    {7, FULL, "newlock", 20, 0, 0, {{NYX_B, 56, 6, true}, {CLAY_A, 172, 1, false}, NOBODY}},
    {8, FULL, "street", 20, 0, TITLE, {{NYX_A, 58, 3, false}, {NEATO_A, 180, 2, false}, NOBODY}}};
static const Line L22[] = {
    {0, CAP, "Lucky Bowl. Soup's on the house. By Monday it'll be THEIR house."},
    {0, MO, "One bowl each. ...Two. It's a party. Three, you're all bones."},
    {1, NEATO, "First thing we do is fix the heat."},
    {2, VAL, "I want a door. One that locks. I've never had one from the inside."},
    {3, NYX, "To RICHIE!"},
    {4, CAP, "Monday. 9 a.m. The Pelican's dark."},
    {4, NEATO, "His cigars are gone. His good shirt's gone. That's the whole closet."},
    {4, VAL, "Neato. He took the lamp."},
    {4, NEATO, "He LOVES that lamp."},
    {5, CAP, "He'd left a list. Seven names. Every one of them crossed off."},
    {6, NYX, "Sonny. Deacon. Ortiz. Sage. That's everybody we worked for!"},
    {7, NEATO, "That's everybody he OWED. We weren't getting paid, Nyx. We were paying off his TAB."},
    {8, CAP, "And on the blue door: a new lock, and a balloon."},
    {8, CLAY, "Congratulations. You've graduated."},
    {9, NYX, "It's the guy from the BOAT!"},
    {9, CLAY, "Clay Holloway. I'm Homeli. And I never say \"evicted\". It's such an ugly word."},
    {9, CLAY, "This was a wonderful home. I could tell, so I bought it. With a bag of cash a man named Richie owed me."},
    {9, NYX, "That's OUR bag of cash!"},
    {9, CLAY, "I hear you. Thank you for your feedback."},
    {10, NYX, "So how much have we got?"},
    {10, CAP, "Neato counted it twice."},
    {10, NEATO, "Eleven dollars."},
    {10, NYX, "...And the coupon."}, {0, END, 0}};
// ================================================================ chapter three. No home, no money, no job, and seven people who can add
// ---------------------------------------------------------------- 23, COUCH SURFING: nobody touches the ladle
static const Panel P23[] = {
    {0, FULL, "kitchen", 0, 0, 0, {{MO_B, 150, -2, false}, NOBODY}},
    {1, LEFT, "kitchen", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "kitchen", -80, 0, 0, {{MO_A, 178, -4, false}, NOBODY}},
    {2, FULL, "kitchen", 12, 0, 0, {{NYX_A, 58, 5, true}, {VAL_A, 176, 3, false}, NOBODY}},
    {3, FULL, "kitchen", 6, 0, BURST, {{MO_B, 120, -2, false}, NOBODY}},
    {4, FULL, "kitchen", 14, 0, 0, {{NEATO_A, 56, 8, true}, {MO_A, 166, -4, false}, NOBODY}}};
static const Line L23[] = {
    {0, CAP, "Lucky Bowl. Ten minutes later. The Graduation Team's outside."},
    {0, MO, "They can have the lease. They can have the sign. They are NOT having the stove."},
    {1, NEATO, "Mo. It's a stove."},
    {2, MO, "My mother cooked on that stove. HER mother cooked on that stove. It has never once been off."},
    {3, NYX, "It's still got soup on it!"},
    {3, VAL, "There's six of them out there. They've got clipboards and a fruit basket."},
    {4, MO, "Stove in the truck! Cat in the truck! ME in the truck! And nobody touches my ladle!"},
    {5, NEATO, "And go WHERE?"},
    {5, MO, "You've done favors for half this town. Let's go and see if it took."}, {0, END, 0}};
// ---------------------------------------------------------------- 24, RECOGNIZABLE
static const Panel P24[] = {
    {0, FULL, "squad", 0, 0, 0, {{ORTIZ_A, 150, 1, false}, NOBODY}},
    {1, LEFT, "squad", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "squad", -40, 0, 0, {{ORTIZ_A, 176, 1, false}, NOBODY}},
    {2, FULL, "squad", 12, 0, 0, {{NYX_B, 56, 5, true}, {ORTIZ_A, 168, 1, false}, NOBODY}},
    {3, FULL, "lineup", 8, 0, 0, {{VAL_A, 120, 3, false}, NOBODY}},
    {4, FULL, "squad", 6, 0, 0, {{ORTIZ_B, 120, 1, false}, NOBODY}}};
static const Line L24[] = {
    {0, CAP, "Val went out for coffee. That was this morning."},
    {0, ORTIZ, "They've got the bank on tape. Woman in a mask. No face, no name, no prints."},
    {1, NEATO, "So how'd they get VAL?"},
    {2, ORTIZ, "Nine witnesses knew her by the walk."},
    {3, NYX, "Nine GUYS?"},
    {3, ORTIZ, "Eight guys and a nun."},
    {4, CAP, "There was a lineup. They made her walk up and down."},
    {4, ORTIZ, "She made forty dollars."},
    {1, NEATO, "Where is she now?"},
    {5, ORTIZ, "In a van, on the way to County. And the back doors on those vans are a disgrace."},
    {5, ORTIZ, "I wrote a report. Three good bumps and they're off."},
    {1, NEATO, "You want us to hit a prison van."},
    {2, ORTIZ, "I want somebody to read my report."},
    {1, NEATO, "We can't pay you."},
    {2, ORTIZ, "HE owed me. YOU paid me. I can add. You still get the receipt."}, {0, END, 0}};
// ---------------------------------------------------------------- 25, OPEN HOUSE: a guided tour of their own mattress
static const Panel P25[] = {
    {0, FULL, "pawn", 0, 0, 0, {{LIONEL_A, 120, 2, false}, NOBODY}},
    {1, FULL, "homeli_c", 8, 0, 0, {NOBODY}},
    {2, LEFT, "pawn", 20, 0, 0, {{NEATO_B, 66, 6, true}, NOBODY}},
    {2, RIGHT, "pawn", -50, 0, 0, {{LIONEL_A, 172, 2, false}, NOBODY}},
    {3, FULL, "pawn", 6, 0, 0, {{NYX_A, 56, 6, true}, {LIONEL_A, 166, 2, false}, NOBODY}},
    {4, FULL, "pawn", 12, 0, 0, {{VAL_A, 58, 3, true}, {LIONEL_A, 168, 2, false}, NOBODY}},
    {5, FULL, "pawn", 10, 0, BURST, {{LIONEL_B, 120, 2, false}, NOBODY}},
    {6, FULL, "pawn", 14, 0, 0, {{CAT_C, 120, -7, false}, NOBODY}}};
static const Line L25[] = {
    {0, CAP, "Lionel's. He's been holding the same cup of tea since noon."},
    {0, LIONEL, "I have been listening to your building. It has gone up again."},
    {1, CAP, "Twenty-four million dollars."},
    {2, NEATO, "It's got one PLUG."},
    {3, LIONEL, "They are showing it tonight. Champagne. Small fish on small toast."},
    {4, NYX, "You want us to break into our own HOUSE?"},
    {3, LIONEL, "The agent has a telephone. In it is how the price works. Stay close behind him, and copy the lot."},
    {5, VAL, "Or I hit him and we take the phone."},
    {5, LIONEL, "We are not ANIMALS, my dear. Present company-- ah-- present-- AH--"},
    {6, LIONEL, "--CHOO!"},
    {7, CAP, "Kirby had come along. Kirby always comes along."}, {0, END, 0}};
// ---------------------------------------------------------------- 26, ENCORE: nobody's ever asked him before
static const Panel P26[] = {
    {0, FULL, "block", 0, 0, 0, {{NYX_A, 58, 5, true}, {DEACON_A, 170, 1, false}, NOBODY}},
    {1, LEFT, "block", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "block", -60, 0, 0, {{DEACON_A, 178, 1, false}, NOBODY}},
    {2, FULL, "block", 14, 0, 0, {{DEACON_B, 120, 1, false}, NOBODY}},
    {3, FULL, "block", 8, 0, 0, {{NYX_A, 62, 5, true}, {DEACON_A, 172, 1, false}, NOBODY}}};
static const Line L26[] = {
    {0, CAP, "Deacon's block. Nyx has just asked him to play. On purpose."},
    {0, DEACON, "Say it again."},
    {0, NYX, "The full set. Outdoors. Four in the morning. As loud as it goes."},
    {2, DEACON, "...Who's it for?"},
    {1, NEATO, "Everybody."},
    {3, DEACON, "I have waited my whole LIFE for everybody."},
    {2, DEACON, "The speakers are on a truck. You drive. You hit the horn, I hit the bass. They'll hear it over the bay."},
    {4, NYX, "How many songs is it?"},
    {4, DEACON, "One."},
    {4, NYX, "I know. I just like hearing you say it."}, {0, END, 0}};
// ---------------------------------------------------------------- 27, SOMETHING IN THE WATER: it's going better than anybody hoped
static const Panel P27[] = {
    {0, FULL, "yard", 0, 0, 0, {{SAGE_A, 62, 1, true}, {GRAN_A, 176, -2, false}, NOBODY}},
    {1, LEFT, "yard", 10, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "yard", -40, 0, 0, {{GRAN_A, 176, -2, false}, NOBODY}},
    {2, FULL, "yard", 10, 0, 0, {{NYX_B, 120, 5, false}, NOBODY}},
    {3, FULL, "yard", 14, 0, 0, {{SAGE_B, 120, 1, false}, NOBODY}},
    {4, FULL, "yard", 6, 0, 0, {{GRAN_A, 120, -2, false}, NOBODY}}};
static const Line L27[] = {
    {0, CAP, "Ferro Towing. Gran's met Sage. They're getting along. It's worrying."},
    {0, GRAN, "So the crystals go IN the tank."},
    {0, SAGE, "And then the tank goes OUT. Into the community."},
    {1, NEATO, "What tank?"},
    {2, GRAN, "City's got a place down south called the Number Two Works. Guess what they keep there."},
    {3, NYX, "...Number twos?"},
    {2, GRAN, "Nine thousand gallons. Borrow me a tanker, sweetheart. Park it upwind."},
    {2, GRAN, "And give that Homeli lot a good rinse on the way."},
    {1, NEATO, "You want us to hose them down with SEWAGE."},
    {4, SAGE, "With an OFFERING."},
    {1, NEATO, "An offering of sewage."},
    {5, GRAN, "I did it in '83. They had to move a cathedral. That's why the bishop was so cross."}, {0, END, 0}};
// ---------------------------------------------------------------- 28, TIPS WELCOME: Val's
static const Panel P28[] = {
    {0, FULL, "lot", 0, 0, 0, {{VAL_A, 160, 3, false}, NOBODY}},
    {1, LEFT, "lot", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "lot", -50, 0, 0, {{VAL_A, 178, 3, false}, NOBODY}},
    {2, FULL, "lot", 10, 0, 0, {{NYX_A, 58, 5, true}, {VAL_A, 172, 3, false}, NOBODY}},
    {3, FULL, "lot", 24, 0, 0, {{VAL_A, 120, 3, false}, NOBODY}}};
static const Line L28[] = {
    {0, CAP, "The parking lot. Val hasn't said anything for an hour. The other two aren't talking either, but louder."},
    {0, VAL, "I found him."},
    {1, NEATO, "RICHIE?"},
    {2, VAL, "There's a motel out by the beach. Twelve rooms. One of them's got a pink light in the window."},
    {3, NYX, "Tell Neato he LOVES that lamp."},
    {1, NEATO, "Tell Nyx I KNOW he loves that lamp."},
    {2, VAL, "Tell each other. I'm busy."},
    {1, NEATO, "We could just call Ortiz."},
    {4, VAL, "Four years I paid that man to let me work. Stage fee. Pole fee. He charged me for the SMOKE, Neato."},
    {4, VAL, "I don't want the cops. I want my tips."}, {0, END, 0}};
// ---------------------------------------------------------------- 29, GRADUATION: soup for eleven
static const Panel P29[] = {
    {0, FULL, "lot_b", 0, 0, 0, {{NEATO_A, 62, 6, true}, {LIONEL_A, 172, 2, false}, NOBODY}},
    {1, LEFT, "lot_b", 20, 0, 0, {{ORTIZ_B, 66, 1, true}, NOBODY}},
    {1, RIGHT, "lot_b", -40, 0, 0, {{GRAN_A, 176, -2, false}, NOBODY}},
    {2, FULL, "lot_b", 12, 0, 0, {{NEATO_A, 58, 6, true}, {GRAN_A, 170, -2, false}, NOBODY}},
    {3, LEFT, "lot_b", 30, 0, 0, {{SONNY_A, 66, 1, false}, NOBODY}},
    {3, RIGHT, "lot_b", -30, 0, 0, {{DEACON_A, 176, 1, false}, NOBODY}},
    {4, FULL, "lot_b", 8, 0, 0, {{MO_A, 120, -4, false}, NOBODY}},
    {5, FULL, "lot_b", 4, 0, 0, {{NYX_C, 50, 5, false}, {NEATO_D, 188, 6, true}, {VAL_A, 120, 3, false}, NOBODY}},
    {6, LEFT, "lot_b", 20, 0, 0, {{ORTIZ_A, 66, 1, true}, NOBODY}},
    {6, RIGHT, "lot_b", -40, 0, 0, {{NYX_C, 178, 5, false}, NOBODY}},
    {7, FULL, "slipb", 8, 0, 0, {NOBODY}},
    {8, LEFT, "lot_b", 20, 0, 0, {{NYX_D, 66, 5, false}, NOBODY}},
    {8, RIGHT, "lot_b", -40, 0, 0, {{NEATO_D, 178, 6, true}, NOBODY}},
    {9, FULL, "lot_b", 16, 0, 0, {{GRAN_A, 66, -2, true}, {DEACON_B, 174, 1, false}, NOBODY}},
    {10, FULL, "lot_b", 16, 0, 0, {{NEATO_C, 58, 6, true}, {ORTIZ_A, 170, 1, false}, NOBODY}}};
static const Line L29[] = {
    {0, CAP, "The parking lot. Soup for eleven."},
    {0, NEATO, "Nine hundred thousand. On Tuesday it was twenty-four million."},
    {0, LIONEL, "He'll have it back up by morning. He need only find some rich people, and ask them to look."},
    {1, ORTIZ, "Then he shouldn't have an office by morning."},
    {2, GRAN, "I'll do the front door."},
    {3, NEATO, "You can open it?"},
    {3, GRAN, "Who said anything about opening it?"},
    {4, SONNY, "I brought guns! I brought ALL the guns! It's a closing-down sale!"},
    {5, DEACON, "I brought a song."},
    {4, SONNY, "Is it \"Mother\"?"},
    {5, DEACON, "It's the B-side."},
    {6, MO, "Eat first. Nobody robs a tower on an empty stomach."},
    {7, CAP, "Two of the eleven still weren't talking."},
    {7, NYX, "Tell Neato she's sitting on my coat."},
    {8, ORTIZ, "What's that you keep looking at, kid?"},
    {9, NYX, "It's her TICKET. One way. One seat. She was gonna GO."},
    {8, ORTIZ, "I've written nine thousand tickets. That's not a ticket. Turn it over."},
    {8, ORTIZ, "That's a receipt."},
    {10, CAP, "One seat, forty dollars. Less twenty-nine, for changing her mind."},
    {11, NYX, "...THAT'S the eleven dollars?"},
    {12, NEATO, "I got as far as the door of the bus. The driver said, \"Just the one?\" And I thought... no."},
    {11, NYX, "Why didn't you SAY?"},
    {12, NEATO, "Because I still bought it. And you'd have been nice about it."},
    {11, NYX, "...I'd have been SO nice about it."},
    {13, GRAN, "Are they hugging? Somebody tell me if they're hugging."},
    {13, DEACON, "They're hugging. I've got a song for this."},
    {13, CAP, "Seven people said no at the same time. So did the cat."},
    {14, NEATO, "...Why are you all doing this, anyway?"},
    {14, ORTIZ, "He owed us. You paid. We can all add, kid. It's our turn."}, {0, END, 0}};
// ---------------------------------------------------------------- 30, LAST CALL: eleven-forty
static const Panel P30[] = {
    {0, FULL, "topfloor", 0, 0, 0, {{CLAY_A, 120, 1, false}, NOBODY}},
    {1, LEFT, "topfloor", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {1, RIGHT, "topfloor", -50, 0, 0, {{CLAY_A, 178, 1, false}, NOBODY}},
    {2, FULL, "homeli_d", 8, 0, BURST, {NOBODY}},
    {3, FULL, "topfloor", 12, 0, 0, {{CLAY_B, 120, 1, false}, NOBODY}},
    {4, FULL, "topfloor", 30, 0, ALARM, {NOBODY}},
    {5, FULL, "topfloor", 8, 0, 0, {{NYX_A, 58, 5, true}, {NEATO_A, 180, 6, false}, NOBODY}},
    {5, FULL, "topfloor", 8, 0, 0, {{NYX_A, 50, 7, true}, {NEATO_A, 188, 8, false}, {VAL_A, 120, 3, false}, NOBODY}}};
static const Line L30[] = {
    {0, CAP, "The top floor. 11:40 p.m."},
    {0, CLAY, "I hear you. I really do. I don't think I've ever felt so heard."},
    {1, NEATO, "Look at the price, Clay."},
    {2, CLAY, "I don't look at the price. That's rather the trick of it."},
    {3, NYX, "I LOOKED! It went DOWN!"},
    {3, CAP, "Eleven dollars."},
    {4, CLAY, "...It isn't real until I sign it. And at midnight it all goes back to what it was."},
    {4, CLAY, "So I think I'll go for a run."},
    {5, CAP, "He had no shoes on. He had a twenty-second start."},
    {6, NYX, "I've got the car!"},
    {7, VAL, "I've got a pen."},
    {6, NEATO, "I've got eleven dollars."}, {0, END, 0}};
// ---------------------------------------------------------------- 31, the last one
static const Panel P31[] = {
    {0, FULL, "street", 10, 0, 0, {{CLAY_B, 120, 1, false}, NOBODY}},
    {1, LEFT, "street", 30, 0, 0, {{VAL_A, 66, 3, true}, NOBODY}},
    {1, RIGHT, "street", -60, 0, 0, {{CLAY_B, 176, 1, false}, NOBODY}},
    {2, FULL, "street", 20, 0, 0, {{NEATO_A, 62, 6, true}, {CLAY_A, 172, 1, false}, NOBODY}},
    {3, FULL, "deed", 8, 0, BURST, {NOBODY}},
    {4, FULL, "street", 4, 0, 0, {{NYX_D, 50, 5, false}, {NEATO_C, 190, 6, false}, {VAL_A, 120, 3, false}, NOBODY}},
    {5, FULL, "street", 12, 0, 0, {{NYX_B, 60, 5, true}, {CLAY_B, 172, 1, false}, NOBODY}}};
static const Line L31[] = {
    {0, CAP, "Out front. Closing."},
    {0, CLAY, "What do you PEOPLE want?"},
    {1, VAL, "Rule three, honey. Don't be out front at closing."},
    {3, CLAY, "Eleven dollars. For a whole street."},
    {3, NEATO, "We counted it twice."},
    {4, CAP, "He signed at 11:59. Ortiz stamped it. Everybody got a receipt."},
    {4, CAP, "There was one line for a name. They got three on it, and a paw."},
    {5, VAL, "...That's my name."},
    {5, NYX, "You LIVE here!"},
    {5, VAL, "I live in a parking lot."},
    {5, NEATO, "It's a nice one. This one's got a door."},
    {6, CLAY, "But where am I supposed to GO?"},
    {6, NYX, "Congratulations! You've GRADUATED!"}, {0, END, 0}};
// ---------------------------------------------------------------- 32, on the other side of the bay: he bought his vow out
static const Panel P32[] = {
    {0, FULL, "dock", 10, 0, 0, {{NYX_A, 58, 5, true}, {NEATO_A, 176, 6, false}, NOBODY}},
    {1, FULL, "dock", 24, 0, 0, {{CLAY_A, 120, 1, false}, NOBODY}},
    {2, LEFT, "dock", 20, 0, 0, {{NEATO_A, 66, 6, true}, NOBODY}},
    {2, RIGHT, "dock", -60, 0, 0, {{CLAY_A, 178, 1, false}, NOBODY}},
    {3, FULL, "dock", 4, 0, 0, {{NYX_A, 62, 5, true}, {NEATO_B, 176, 6, false}, NOBODY}}};
static const Line L32[] = {
    {0, CAP, "The ashram. The guests bowed. One of them was still a bit on fire."},
    {0, NYX, "Nobody said thank you!"},
    {0, NEATO, "Nobody CAN say thank you."},
    {1, CLAY, "What a beautiful view."},
    {2, NEATO, "I thought you took a vow."},
    {3, CLAY, "I bought it out. You live over the noodle place, don't you? I LOVE that building."},
    {4, NYX, "Aw! Thank you!"},
    {4, NEATO, "...Nyx. How does he know where we live?"}, {0, END, 0}};
// ---------------------------------------------------------------- 33, what was on the phone. This is the one where it all turns round
static const Panel P33[] = {
    {0, FULL, "pawn", 0, 0, 0, {{LIONEL_A, 166, 2, false}, {NYX_A, 56, 6, true}, NOBODY}},
    {1, FULL, "rules", 8, 0, 0, {NOBODY}},
    {2, LEFT, "pawn", 20, 0, 0, {{NEATO_B, 66, 6, true}, NOBODY}},
    {2, RIGHT, "pawn", -50, 0, 0, {{VAL_A, 176, 3, false}, NOBODY}},
    {3, FULL, "pawn", 8, 0, BURST, {{NYX_B, 120, 5, false}, NOBODY}}};
static const Line L33[] = {
    {0, LIONEL, "So. Every time somebody looks at it, up it goes. That much we knew."},
    {0, NYX, "What's all the red stuff?"},
    {1, CAP, "Noise. Smells. Crime. Bad reviews. A million off, every time."},
    {2, NEATO, "It goes DOWN. It can go DOWN."},
    {3, VAL, "So to buy the place, all we've got to do is make it the worst street in San Ferro."},
    {2, NEATO, "We'd have to be the worst neighbors anybody's ever had."},
    {4, NYX, "I've been TRAINING for this!"}, {0, END, 0}};
// ---------------------------------------------------------------- 34, room nine. Her and him and the lamp
static const Panel P34[] = {
    {0, FULL, "motel", 0, 0, 0, {{VAL_A, 62, 3, true}, {RICHIE_A, 168, 2, false}, NOBODY}},
    {1, FULL, "motel", 14, 0, 0, {{RICHIE_B, 120, 3, false}, NOBODY}},
    {2, LEFT, "motel", 20, 0, 0, {{VAL_A, 66, 3, true}, NOBODY}},
    {2, RIGHT, "motel", -50, 0, 0, {{RICHIE_A, 176, 2, false}, NOBODY}},
    {3, FULL, "motel", 6, 0, 0, {{VAL_A, 120, 3, false}, NOBODY}}};
static const Line L34[] = {
    {0, RICHIE, "I was gonna come back!"},
    {0, VAL, "With the money?"},
    {0, RICHIE, "With a POSTCARD!"},
    {1, RICHIE, "He said he'd put my name on a building! He put it on a BENCH!"},
    {2, VAL, "Where does he keep the deeds, Richie?"},
    {3, RICHIE, "Top floor. Behind the gratitude wall. And I bet on Linda, all right? I bet the club on LINDA! I'm sorry!"},
    {2, VAL, "Everybody bet on Linda. I want my four hundred dollars."},
    {3, RICHIE, "...I haven't got it. Take the lamp. She's worth four hundred. She's worth a MILLION."},
    {4, CAP, "Val looked at the lamp. She looked at Richie."},
    {4, VAL, "I'm not taking your lamp, Richie. Get in the car."}, {0, END, 0}};
#define SC23 {P14, L14}, {P15, L15}, {P16, L16}, {P17, L17}, {P18, L18}, {P19, L19}, {P20, L20}, {P21, L21}, {P22, L22}, {P23, L23}, {P24, L24}, {P25, L25}, {P26, L26}, {P27, L27}, {P28, L28}, {P29, L29}, {P30, L30}, {P31, L31}, {P32, L32}, {P33, L33}, {P34, L34}

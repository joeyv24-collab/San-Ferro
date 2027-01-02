// The story. Four people have work for you; their letters are on the map, in orange. Walk up, watch the scene, do the job, and whatever the job
// taught you is open all over town from then on. A mission is a table of steps (what the goal line says, what the card in the corner says to
// press, how we know it's done) plus a little setting up, so writing the next one is mostly writing. The scenes themselves are in comic.cpp.
// Playtest builds have the whole city open from the start; the switch on the phone's STORY page turns the real thing on.
#include "walkin.h"
#include "act.h"
#include "citymap.h"
#include "hud.h"
#include "audio.h"
#include "mapicons.h"
#include "town.h"
#include "texts.h"
#include "gps.h"
#include "stage.h"
#include "cast.h"
void leaveCar(); void cut(); bool wiping();   // main.cpp: out of whatever you're in; and straight to the wipe, for being somewhere else
bool toScreen(V3 p, float &sx, float &sy);

namespace story {
using act::dist; using act::rnd;
enum { NEATO, NYX, THIRD, RICHIE, VAL, MO, DOUG, GROOM, BARRY, GRAN, LIONEL, COP, KIRBY, PUNTER, SPRAYMAN, SONNY, DEACON, ORTIZ, SAGE, CLAY, LINDA, SIX, GUESTS, BANKER, TEAM, TENANT, MOM, BISHOP };   // who's talking
enum { HOSP, PAST, AMATEUR, STARTER, BLEND, HOT, SUNDAY, HOUSECAT,                     // chapter one, in the order they come
       FAMILY, NOISE, ONESTAR, OFFICER, ENERGY, RETREAT, PRIME, CLOSING,              // two (story2.inc)
       COUCH, RECOG, OPENH, ENCORE, WATER, TIPS, GRADU, LASTC, NM }; enum { CH2 = FAMILY, CH3 = COUCH };   // and three (story3.inc)
enum { BLS = 20, BRS = 21, BDOT = 22 };             // the card's own pictures: a stick, the other stick, an orange dot
static const RGB HOT_ = rgb(255, 98, 36);

// ---------------------------------------------------------------- chapter one, for the phone and the cards
struct Row { const char *name, *boss, *letter, *pic, *line; struct { int icon, key; const char *what, *how; } opens[2]; };
static const Row CH[NM] = {
    {"HOSPITALITY", "THE PINK PELICAN", "", "groom", "First night at the new job. The groom's leaving without paying. He's got a nice car.", {{MI_HOUSE, MK_YOURS, "HOME", "SAVE, SLEEP, HIDE THINGS"}, {MI_CAR, MK_YOURS, "THE GROOM'S CAR", "IT'S OUTSIDE. HE'S NOT COMING FOR IT"}}},
    {"PAST DUE", "RICHIE", "R", "barry", "Barry's bar tab is bigger than his mortgage. Take his car. Paint it. Sell it.", {{MI_KEY, MK_EARN, "LOCKED CARS", "TRIANGLE AT THE DOOR. THE NICE ONES NEED WIRING"}, {MI_SPRAY, MK_SPEND, "SPRAY & PRAY", "PAINT, REPAIRS, AND THREE HOT CARS A DAY"}}},
    {"AMATEUR NIGHT", "VAL", "V", "val", "Val pays Richie to work there. Tonight she's short, so they're getting the good set.", {{MI_STAGE, MK_FUN, "VAL'S STAGE", "ONE GOOD SET A NIGHT, AT THE PELICAN"}, {MI_SHIRT, MK_FUN, "COSTUMES", "BETTER NIGHTS, WORSE COSTUMES"}}},
    {"STARTER STORE", "VAL", "V", "val", "One store, one clerk, no guard. What's the worst he can do? Talk.", {{MI_BASKET, MK_EARN, "HOLD-UPS", "ANY STORE, ANY TIME. GOLD ON THE MAP"}, {MI_CARD, MK_SPEND, "SCRATCHERS", "OVER THE COUNTER AT ANY 25/8"}}},
    {"SPECIAL BLEND", "AUNTIE MO", "M", "mo_a", "She ordered oregano. This isn't oregano. Find it a good home.", {{MI_PILL, MK_DEAL, "DEALERS", "BUY LOW, SELL HIGH. GREEN ON THE MAP"}, {MI_PHONE, MK_DEAL, "THE TRADE PAGE", "ON YOUR PHONE: WHO'S PAYING WHAT"}}},
    {"EXTRA HOT", "AUNTIE MO", "M", "mo_b", "Do the noodle run. Some of it's noodles.", {{MI_TAXI, MK_EARN, "SIDE JOBS", "CABS, AMBULANCES, FIRE ENGINES, NOODLES"}, {MI_BADGE, MK_EARN, "COP CARS TOO", "GET IN, PRESS SELECT, KEEP A STRAIGHT FACE"}}},
    {"SUNDAY DRIVER", "GRAN", "G", "gran", "Take Gran to pick up her prescription. At a hundred and thirty.", {{MI_FLAG, MK_FUN, "RACES", "CHECKERED FLAGS. $800 TO WHOEVER'S FIRST"}, {MI_CAR, MK_YOURS, "GRAN'S CAR", "SHE CAN'T SEE IT ANYWAY"}}},
    {"HOUSE CAT", "LIONEL", "L", "lionel_a", "In the back of a jeweler's, off with the alarm, out like a rumor.", {{MI_GEM, MK_EARN, "BACK DOORS", "STORES, PAWN SHOPS AND JEWELERS, ROUND THE BACK"}, {MI_PAW, MK_YOURS, "KIRBY", "SHE'S GOT HER HARNESS. SHE'S COMING OUT WITH YOU"}}},
#include "rows2.inc"
};
static const int PAY[NM] = {212, 350, 165, 400, 300, 450, 900, 1200,   2200, 1800, 1500, 1340, 2000, 4500, 5000, 6000,   77, 40, 600, 900, 1350, 1664, 2100, -11}, SCENE[NM] = {0, 7, 8, 4, 6, 9, 10, 11, 14, 15, 16, 17, 18, 19, 20, 21, 23, 24, 25, 26, 27, 28, 29, 30};
static const char *PAYS[NM] = {"THE GROOM'S WALLET, LESS THE TAB", "YOUR HALF, LESS RICHIE'S CLEANING FEE", "VAL'S SHARE OF VAL'S SHARE", "VAL'S HALF OF HER HALF", "FROM MO, IN AN ENVELOPE, WITH SOUP ON IT", "TIPS. ONE OF THEM'S STILL IN AN EVIDENCE BAG", "GRAN'S INSURANCE COVERED THE REST", "OLD BILLS. THEY SMELL OF CAT",
    "INSURANCE. SONNY'S, NOT YOURS", "FROM THE DOOR. THERE WASN'T A DOOR", "PAID IN FULL. ONE STAR", "POLICE PAY. RECEIPT ENCLOSED", "GRATITUDE, LESS THE OXYGEN", "NINE HUNDRED EACH, FOR NOT SAYING ANYTHING", "THE PURSE. RICHIE HELD IT FOR A BIT", "YOUR SHARE. RICHIE'S LOOKING AFTER THE REST",
    "GAS MONEY, OUT OF THE TIP JAR", "THE LINEUP TIPPED", "LIONEL SOLD THE TEASPOONS", "DEACON PAID TO PLAY. HE'S NEVER BEEN HAPPIER", "NUMBER TWO RATES. TIME AND A HALF", "FOUR YEARS OF VAL'S TIPS, SO FAR", "SEVEN PEOPLE PASSED A HAT ROUND", "YOU COUNTED IT TWICE"};
static const int PRICE[NM + 1] = {1100000, 1300000, 1550000, 1800000, 2100000, 2400000, 2800000, 3300000, 4000000,   4600000, 5300000, 6200000, 7400000, 8900000, 11000000, 14000000, 18000000,   21000000, 24000000, 24010000, 15000000, 6000000, 900000, 11, 11};   // the building, by how many jobs you've done. It only goes one way, until somebody reads the small print
static const char *WHY[6] = {"SOMEBODY LOOKED", "NOISE", "SMELLS", "CRIME", "GRADUATED", "SOLD"};   // what moved it, from OPEN HOUSE on
static const uint32_t ONE = 0xFF, TWO = 0xFFFF;   // all of chapter one; all of two
static const uint32_t NEEDS[NM] = {0, 1u << HOSP, 1u << PAST, 1u << AMATEUR, 1u << HOSP, 1u << BLEND, 1u << HOT, 1u << STARTER,   // two people with work for you at a time, more or less: Richie's side and Mo's
    ONE, 1u << FAMILY, 1u << NOISE, ONE, 1u << OFFICER, 1u << ENERGY, 1u << ONESTAR | 1u << RETREAT, 1u << PRIME,   TWO, 1u << COUCH, 1u << RECOG, 1u << OPENH, 1u << OPENH, 1u << ENCORE | 1u << WATER, 1u << TIPS, 1u << GRADU};
static const struct { int who; const char *text; } NEWS[NM] = {{NYX, ""}, {NYX, "richie wants you out front of the pelican. dont bring anything nice, he'll only charge you for it"}, {THIRD, "im on in 4 min and im short on my stage fee. come hold my coat"}, {THIRD, "meet me on pier row. i had an idea. its mostly a sandwich"},
    {NYX, "auntie mo got a delivery and its NOT what she ordered. go see her downstairs"}, {NYX, "mos driver quit. guess whos the new driver. ill give you a clue its not me"}, {THIRD, "theres a lady called gran at ferro towing. she needs a lift. bring clean underwear"}, {THIRD, "go see lionel, the pawn guy. be quiet. no, quieter than that"},
    {THIRD, "richie knows a guy at pew & sons. hes sad and he pays. my two favorite things"}, {NYX, "theres a gang boss who wants to be a DJ. im gonna be SO nice about it"}, {NYX, "deacon got a review. bring the big shoes"}, {THIRD, "a detective wants to see us at the station. she asked nicely. i dont like it"}, {NYX, "theres a wellness lady by the palace. she says my aura is LOUD"}, {NYX, "sage is paying us to drive a boat full of rich people who CANT TALK. dream job"}, {THIRD, "richies bought flowers. come to the pelican. wear shoes you dont care about"}, {NYX, "richie has a plan for the building!!! a REAL one. its got a bank in it"},
    {NYX, "theyre taking the STOVE. mo has the ladle out. come now come now"}, {NYX, "val went out for coffee and shes not back. ortiz wants us"}, {NYX, "lionel wants us at the shop. he said tread lightly so im wearing 2 pairs of socks"}, {NYX, "im gonna ask deacon to play a show. on PURPOSE"}, {THIRD, "gran and sage have met. go and stop it. or go and help"}, {THIRD, "im at the lot. i found him"}, {NYX, "EVERYBODYS here. like EVERYBODY everybody. come to the parking lot"}, {THIRD, "hes running. barefoot. get down here"}};
static const char *NEWS2[NM] = {"", "Richie wants us outside the Pelican. Bring nothing you'd like to keep.", "Val's on in four minutes and short on her stage fee. You're holding the coat.", "Pier Row. Somebody's had an idea. It's mostly a sandwich.", "Mo got the wrong delivery. She isn't angry. She's past angry. Go downstairs.", "Mo's driver quit. I think we're the new driver.", "A lady called Gran wants a lift from Ferro Towing. Wear a seatbelt. Wear two.", "Lionel, at the pawn shop. Be quiet. Then be quieter.", "Richie knows a man at Pew & Sons. He's sad and he pays.", "A gang boss wants to be a DJ. Nobody laughs until we've been paid.", "Deacon got a review. Wear boots.", "A detective wants to see us. She said please. I'd feel better if she hadn't.", "There's a wellness woman by the palace. She says we've got energy. Since when?", "Sage is paying us to sail rich people who aren't allowed to talk. I'd do it for free.", "Richie's bought flowers. Nobody's died. Come to the Pelican.", "Richie's got a plan for the building. There's a bank in it. Of course there is.", "They're taking the stove. Mo's got the ladle out. Quickly.", "Val went for coffee and she's not back. Ortiz wants us at the station.", "Lionel wants us at the shop. He said tread lightly. He was looking at my shoes.", "We're asking Deacon to play a show. On purpose. Don't tell him why.", "Gran and Sage have met. I can hear it from here.", "At the lot. We know where he is.", "Everybody's at the parking lot. I mean everybody. Bring a chair.", "He's running. No shoes. Get down here."};   // the same news from Neato, for when you're whoever would have sent it
static const int UNLOCK[] = {STARTER, BLEND, AMATEUR, HOT, SUNDAY, HOUSECAT, HOUSECAT, PAST, FAMILY, NOISE, ONESTAR, OFFICER, ENERGY, RETREAT, PRIME, CLOSING};   // U_ROB and the rest

// ---------------------------------------------------------------- where we're up to
static uint32_t passed = 0; static bool byStory = false; static uint32_t fresh_ = 0; static int cur = -1, step = 0, again = -1, launching = -1;   // again: one you've done, picked off the phone to play over
static float stepT = 0, t_ = 0, titleT = 0, okT = 0, slide = 0; static int okStep = 0; enum { S_NONE, S_PASS, S_FAIL }; static int screen_ = S_NONE, shown = 0, failed = -1; static float scrT = 0; static char why[64] = "";
bool active() { return cur >= 0; }
static int count() { int n = 0; for (int i = 0; i < NM; i++) n += passed >> i & 1; return n; }
bool open(int what) { if (!byStory) return true; const int m = UNLOCK[what]; return (passed >> m & 1) || (cur == m && what != U_CAT) || (cur == HOT && what == U_SPRAY); }
bool harness() { return passed >> HOUSECAT & 1; }
// ---------------------------------------------------------------- what people do for you afterwards
static int favors = 0, rentDay = -1; static const int FAVOR = 2500, RENT = 1800;
bool saints() { return passed >> ENCORE & 1; } bool halfPrice() { return passed >> WATER & 1; } bool noFees() { return passed >> TIPS & 1; }
bool favor() { if (favors < 1) return false; favors--; return true; }   // Ortiz has lost the paperwork
static bool offered(int i) { return again == i || (!(passed >> i & 1) && (passed & NEEDS[i]) == NEEDS[i]); }

// ---------------------------------------------------------------- places. They come from the city, not from a list of numbers
struct Spot { float x = 0, z = 0, h = 0; bool ok = false; }; static void places2(); static Spot at_[NM], home_, ride_, doorway, station, desk_; static bool placed = false; static int gems = -1;
static void places() {
    if (placed) return; placed = true;
    for (auto &s : town::sites()) {   // both of these face the camera, so across is x and out is +z
        if (s.kind == town::PINKPELICAN) { const float z = s.z + s.hd + 1.6f; at_[HOSP] = {s.x, z, PI, true}; at_[PAST] = {s.x + 4.2f, z, PI, true}; at_[AMATEUR] = {s.x - 3.4f, z, PI, true}; doorway = {s.x, s.z + s.hd - 4.4f, 0, true}; ride_ = {s.x + s.hw - 5.6f, s.z + s.hd - 4.2f, 0, true}; }
        if (s.kind == town::LUCKYBOWL) { at_[BLEND] = {s.x + s.hw - 3.2f, s.z + s.hd - 5.2f, PI, true}; at_[HOT] = {s.x + s.hw - 7.0f, s.z + s.hd - 5.2f, PI, true}; }
    }
    { float x = 2950, z = 740; city::remap(x, z); float a, b; if (world::nearestCell(x, z, world::C_PIER, 400, a, b) || world::nearestCell(x, z, world::C_WALK, 300, a, b)) at_[STARTER] = {a, b, PI, true}; }
    { float x, z; if (biz::where("FERRO TOWING", x, z)) at_[SUNDAY] = {x + 2.6f, z, PI, true}; }
    { float best = 1e18f; for (int f = 0; f < 4; f++) { float x, z; if (!rob::fenceSpot(f, x, z)) break; for (int k = 0; k < rob::layoutCount(); k++) { const rob::Layout &q = rob::layout(k); if (q.type != rob::JEWEL || !q.back) continue; const float d = fabsf(dist(q.x, q.z, x, z) - 260); if (d < best) { best = d; gems = k; at_[HOUSECAT] = {x + 2.4f, z, PI, true}; } } } }   // Lionel's got two doors. The one with a jeweler's round the corner
    { float x, z; RGB c; const char *ch; for (int k = 0; jobs::depot(k, x, z, c, ch); k++) if (miOf(ch) == MI_BADGE) { station = {x, z, 0, true}; float a, b; desk_ = world::nearestCell(x, z, world::C_WALK, 24, a, b) ? Spot{a + (a - x) * 0.25f, b + (b - z) * 0.25f + 2.4f, 0, true} : Spot{x - 2.6f, z, 0, true}; break; } }
    places2();
    if (!prop::houses.empty()) home_ = {prop::houses[0].x, prop::houses[0].z, 0, true};
}
static void makeRoom(float x, float z, float r) {   // somebody's parked where a job wants a car. Yours, or one with your things in it, gets pushed along the street; anybody else's just isn't there
    for (int i = (int)cars.size() - 1; i >= 0; i--) {
        Car &c = cars[i]; if (i == P.car || dist(c.x, c.z, x, z) >= r) continue; if (c.personal < 0 && c.trunk.empty() && !c.job && c.ai != AI_CREW) { removeCar(i); continue; } bool ok = false;
        for (int k = 0; k < 96 && !ok; k++) {
            const float a = k * 2.4f, d = r + 2 + k * 0.28f, nx = x + cosf(a) * d, nz = z + sinf(a) * d, y = world::height(nx, nz); const int cell = world::cellAt(nx, nz); float px, pz; if ((cell != world::C_ROAD && cell != world::C_PLAZA && k < 64) || world::isWater(nx, nz) != isBoat(c.type) || world::collide(nx, nz, 2.3f, 0.7f, y, px, pz)) continue;
            ok = dist(nx, nz, P.x, P.z) > 3; for (auto &o : cars) ok &= &o == &c || dist(o.x, o.z, nx, nz) > 5.5f; if (ok) { c.x = nx; c.z = nz; if (!isBoat(c.type)) c.y = y; c.vx = c.vz = 0; }
        }
        if (!ok) removeCar(i);   // no room at all: it's gone home, with everything still in it
    }
}
static int kid() { return econ::who == NYX ? NEATO : NYX; }   // whichever of them you're not

// ---------------------------------------------------------------- things people say on the way: a strip along the bottom, one line after another
struct Line { int who; const char *text; }; static const Line *sub = 0; static int si = 0; static float st = 0;
static const char *nameOf(int w) { static const char *N[] = {"RICHIE", "VAL", "AUNTIE MO", "DOUG", "THE GROOM", "BARRY", "GRAN", "LIONEL", "THE POLICE", "KIRBY", "SOMEBODY", "THE SPRAY GUY", "SONNY", "DEACON", "ORTIZ", "SAGE", "CLAY", "LINDA", "ONE OF THE SIX", "THE GUESTS", "THE MANAGER", "THE GRADUATION TEAM", "A NEIGHBOR", "DEACON'S MOM", "THE BISHOP"}; return w < RICHIE ? crew::name(w) : N[w - RICHIE]; }
static RGB colorOf(int w) { static const RGB C[] = {rgb(96, 206, 180), rgb(206, 176, 255), rgb(196, 140, 226), rgb(255, 170, 70), rgb(255, 120, 164), rgb(160, 176, 206), rgb(226, 140, 92), rgb(150, 176, 226), rgb(110, 160, 255), rgb(226, 196, 150), rgb(214, 206, 190), rgb(255, 214, 60), rgb(255, 150, 60), rgb(190, 160, 250), rgb(226, 196, 120), rgb(130, 220, 206), rgb(250, 236, 206), rgb(246, 130, 176), rgb(226, 120, 110), rgb(190, 214, 220), rgb(190, 190, 206), rgb(255, 130, 50), rgb(214, 206, 190), rgb(250, 190, 220), rgb(196, 140, 226)}; return w < RICHIE ? crew::color(w) : C[w - RICHIE]; }
bool speaking() { return sub && st > -0.2f; }
static void chat(const Line *l, float wait = 0.6f) { sub = l; si = 0; st = -wait; }
static float readTime(const char *s) { return 1.5f + strlen(s) * 0.042f; }
static void updateChat(float dt) { if (!sub || (titleT > 0.35f && si == 0 && st <= 0)) return; st += dt;   // the title goes first, then people talk
    if (st > readTime(sub[si].text) + 0.45f) { st = 0; if (sub[++si].who < 0) sub = 0; } }
static const Line C_OUT[] = {{RICHIE, "Not inside! Outside! Outside's the city's problem!"}, {-1, 0}};
static const Line C_PAL[] = {{VAL, "Got my shoe back. It's been in somebody's mouth."}, {NYX, "Did he pay his tab?"}, {NEATO, "He's paying it now. Get in."}, {-1, 0}};
static const Line C_RUN[] = {{NYX, "His friends have got cars!"}, {VAL, "His friends have got DADS."}, {-1, 0}};
static const Line C_SHOOK[] = {{NYX, "We lost them! Val, where do we drop you?"}, {VAL, "Here's fine."}, {NEATO, "This is a parking lot."}, {VAL, "It's a nice one."}, {NYX, "...Yeah, no. You're coming home with us."}, {-1, 0}};
static const Line C_ASLEEP[] = {{NEATO, "There's a man asleep in the back."}, {BARRY, "Mmf. 'S not a man. 'S Barry."}, {NEATO, "Do we wake him?"}, {BARRY, "Five more minutes, Linda."}, {-1, 0}};
static const Line C_WOKE[] = {{BARRY, "THIS ISN'T MY HOUSE! HELP! POLICE!"}, {BARRY, "...Oh. It's a dream. Night, Linda."}, {-1, 0}};
static const Line C_WOKE2[] = {{BARRY, "LINDA! THE BED'S GOT WHEELS AGAIN!"}, {BARRY, "...Zzz."}, {-1, 0}};
static const Line C_PAINT[] = {{BARRY, "Ooh. New curtains."}, {-1, 0}};
static const Line C_SOLD[] = {{SPRAYMAN, "Does he come with it?"}, {NEATO, "He's an optional extra."}, {BARRY, "Tell the kids I love the big one."}, {-1, 0}};
static const Line C_DOUG0[] = {{DOUG, "Oh wow. Okay. Is this one of those? It is! It's one of those!"}, {DOUG, "I did the training. It was a poster."}, {-1, 0}};
static const Line C_DOUG1[] = {{DOUG, "Do you want a bag? It's ten cents. No. Sorry. You keep that."}, {-1, 0}};
static const Line C_DOUG2[] = {{DOUG, "Have a great night! Tell your friends!"}, {-1, 0}};
static const Line C_NOOD0[] = {{NEATO, "Which ones are the noodles?"}, {MO, "The ones that don't rattle."}, {-1, 0}};
static const Line C_NOOD1[] = {{PUNTER, "Is this noodles, or is it NOODLES?"}, {NEATO, "Yes."}, {-1, 0}};
static const Line C_NOOD2[] = {{PUNTER, "There's a bag in my soup."}, {NEATO, "That's the soup."}, {-1, 0}};
static const Line C_NOOD3[] = {{PUNTER, "I ordered this in March!"}, {COP, "NOODLE CAR! PULL OVER!"}, {-1, 0}};
static const Line C_NOOD4[] = {{NEATO, "Who's the last one for?"}, {MO, "Big building. Flags. Lots of parking."}, {NEATO, "Mo. That's the POLICE STATION."}, {MO, "He tips."}, {-1, 0}};
static const Line C_NOOD5[] = {{COP, "Extra hot?"}, {NEATO, "Extra hot."}, {COP, "You were never here. Neither was I. This is my office."}, {-1, 0}};
static const Line C_GRAN0[] = {{GRAN, "Three other people think it's their prescription. Drive like you hate them."}, {-1, 0}};
static const Line C_GRAN1[] = {{GRAN, "What color was that light?"}, {NEATO, "Red!"}, {GRAN, "Good. Those are the quick ones."}, {GRAN, "I did this corner in '84 with a bishop on the hood."}, {NEATO, "Why was there a bishop?"}, {GRAN, "Wrong place. Wrong time. Wrong church."}, {-1, 0}};
static const Line C_GRAN2[] = {{GRAN, "Got it! Go, go, go! They've followed me out!"}, {NEATO, "What IS it, anyway?"}, {GRAN, "About nine grand."}, {-1, 0}};
static const Line C_GRAN3[] = {{GRAN, "Lovely. Now home, and mind the potholes. I've had two new hips and they were both dear."}, {-1, 0}};
static const Line C_GRAN4[] = {{GRAN, "Keep the car, sweetheart. I can't see it anyway."}, {-1, 0}};
static const Line C_CAT0[] = {{NEATO, "Why's my bag moving?"}, {KIRBY, "Mrrp."}, {NEATO, "Oh, no. No no no. You LIVE at HOME."}, {-1, 0}};
static const Line C_CAT1[] = {{NEATO, "Quietly. Like Lionel said."}, {KIRBY, "..."}, {NEATO, "You're not even walking. How are you quieter than ME?"}, {-1, 0}};
static const Line C_CAT2[] = {{NEATO, "Kirby? Where are you... Get OFF that. That's two hundred thousand dollars."}, {KIRBY, "Mrrp."}, {-1, 0}};
static const Line C_CAT3[] = {{NEATO, "What have you got? Drop it. Good girl. ...Oh, my god. GOOD girl."}, {-1, 0}};
static const Line C_MO0[] = {{NYX, "So who buys four pounds of oregano?"}, {NEATO, "Somebody who's never made pizza."}, {-1, 0}};

// ---------------------------------------------------------------- the moving parts
static uint32_t ride = 0; static std::vector<uint32_t> heavies; static float awayT = 0, sx0 = 0, sz0 = 0; static bool gps = false; static int store = -1, saves0 = 0, d1 = -1, d2 = -1, base = 0, soldN = 0; static bool scenePlayed = false; static rob::Look L;
static const int BOX = 8;   // units of not-oregano
static Car *car() { return ride ? carById(ride) : 0; }
static bool inRide() { return P.car >= 0 && cars[P.car].id == ride; }
static int bouncers() { int n = 0; for (auto &p : peds::list) if (p.ev == 2 && p.state != PED_DEAD && !p.sleepy) n++; return n; }
static int onYou() { int n = 0; for (uint32_t id : heavies) if (Car *g = carById(id)) if (!g->wrecked && dist(g->x, g->z, P.x, P.z) < 105) n++; return n; }
static bool atDealer(int d) { return d >= 0 && P.car < 0 && dist(P.x, P.z, econ::dealers[d].x, econ::dealers[d].z) < 4.5f; }
static bool shut(float &, float &) { return false; }
static int col0 = 0, woke = 0, nDrop = 0; static float wake = 0, hp0 = 0, dropAt = 0; static bool soldIt = false, sceneOver = false; static int chapter = 0; static Spot barry_; static float ate[3]; static Spot spray, drops[3], chemist, back_, case_;
static bool at(const Spot &s, float &x, float &z) { if (!s.ok) return false; x = s.x; z = s.z; return true; }
static bool tHome(float &x, float &z) { x = home_.x; z = home_.z; return true; }
static bool tCar(float &x, float &z) { Car *c = car(); if (!c) return false; x = c->x; z = c->z; return true; }
static bool tDrive(float &x, float &z) { return inRide() ? tHome(x, z) : tCar(x, z); }
static bool tStore(float &x, float &z) { if (store < 0) return false; x = rob::layout(store).x; z = rob::layout(store).z; return true; }
static bool tD1(float &x, float &z) { if (d1 < 0) return false; x = econ::dealers[d1].x; z = econ::dealers[d1].z; return true; }
static bool tD2(float &x, float &z) { if (d2 < 0) return false; x = econ::dealers[d2].x; z = econ::dealers[d2].z; return true; }
static void spawnHeavies() { for (int i = 0; i < 2; i++) { Car g; if (!traffic::laneSpawn(55, 110, g)) continue; g.type = i ? CAR_BISON : CAR_CROUTON; g.color = 5; g.ai = AI_GANG; g.job = 10; g.health = 75; heavies.push_back(cars[addCar(g)].id); } awayT = 0; chat(C_RUN); }
static void letGo() { for (uint32_t id : heavies) if (Car *g = carById(id)) { g->job = 0; if (g->ai == AI_GANG) { g->ai = AI_TRAFFIC; traffic::initLane(*g); } } heavies.clear(); }
static void pal() { for (int i = 0; i < econ::CREW; i++) if (i != econ::who && !crew::partner(i)) crew::joinFromHome(i, doorway.x + (i == THIRD ? 1.4f : -1.f), doorway.z + 1.5f); chat(C_PAL); }
static void second() {   // who pays best, that isn't him, and isn't the far side of the bay
    sub = 0; d2 = -1; int best = 0; for (int pass = 0; pass < 2 && d2 < 0; pass++) for (int i = 0; i < (int)econ::dealers.size() && i < econ::NDEALERS; i++) { if (i == d1) continue; auto &q = econ::dealers[i]; const float d = dist(q.x, q.z, P.x, P.z); if (d < 120 || d > (pass ? 1600 : 620)) continue; const int v = econ::buyPrice(i, econ::G_WEED); if (v > best) { best = v; d2 = i; } }
    if (d2 < 0) return; econ::dealers[d2].found = true; char b[96]; snprintf(b, sizeof b, "my guy in %s pays way more. he puts it in actual pasta", world::districtName(econ::dealers[d2].district)); texts::send(kid(), b, 0.8f);
}

struct Step { const char *goal, *card; int key; bool (*ok)(); bool (*at)(float &, float &); int arrow; void (*enter)(); bool house; };   // house: this one happens indoors
static const Step S_LAST[] = {
    {"GET VAL'S TIPS BACK", "MOVE WITH THIS. HOLD X TO RUN", BLS, [] { return dist(P.x, P.z, sx0, sz0) > 2.5f || bouncers() < 2; }, shut, -1, 0, false},
    {"GET VAL'S TIPS BACK", "GET CLOSE AND TAP IT. THE THIRD HIT IN A ROW'S THE BIG ONE", hud::BG_R, [] { return bouncers() < 2; }, shut, -2, 0, false},
    {"ONE DOWN, ONE TO GO", "HE'S SWINGING? TAP IT TO ROLL CLEAR, THEN GO BACK IN", hud::BG_CIRC, [] { return bouncers() < 1; }, shut, -2, 0, false},
    {"TAKE THE GROOM'S CAR", "THE YELLOW ONE. HE LEFT THE KEYS IN IT. STAND NEXT TO IT AND PRESS THIS", hud::BG_TRI, [] { return P.car >= 0 && !P.passenger; }, tCar, -3, pal, false},
    {"GO!", "HOLD IT TO GO. L IS THE BRAKE", hud::BG_R, [] { return P.car >= 0 && fabsf(carSpeed(cars[P.car])) > 11 && stepT > 2.5f; }, tDrive, -1, [] { if (P.car >= 0) ride = cars[P.car].id; spawnHeavies(); }, false},
    {"SHAKE THEM OFF", "TURN IN AND HOLD IT TO SWING THE BACK ROUND. THEY CAN'T CORNER LIKE YOU", hud::BG_CROSS, [] { return awayT > 1.6f && stepT > 5; }, tDrive, -1, 0, false},
    {"DRIVE HOME", "FOLLOW THE LINE. HOME'S THE WHITE HOUSE ON YOUR MAP, OVER LUCKY BOWL", BDOT, [] { return dist(P.x, P.z, home_.x, home_.z) < 22 && police::stars() == 0; }, tDrive, -1, [] { letGo(); chat(C_SHOOK); }, false},
    {"GO INSIDE", "THE BLUE DOOR, NEXT TO LUCKY BOWL", hud::BG_TRI, [] { return home::active() && scenePlayed; }, tHome, -1, 0, false},
    {"SAVE YOUR GAME", "OPENS THE SAVE SCREEN. INDOORS IS THE ONLY PLACE YOU CAN DO IT", hud::BG_SQ, [] { return prop::written != saves0 || !home::active(); }, shut, -1, [] { saves0 = prop::written; }, true}, {0, 0, 0, 0, 0, 0, 0, false}};
static const Step S_START[] = {
    {"GET TO THE 25/8", "ANY CAR WILL DO. FOLLOW THE LINE ON THE ROAD", BDOT, [] { float x, z; return tStore(x, z) && dist(P.x, P.z, x, z) < 24; }, tStore, -1, 0, false},
    {"HOLD UP THE 25/8", "HOLD IT AND PICK A GUN, THEN WALK IN", hud::BG_SQ, [] { return L.inside && L.armed; }, tStore, rob::PT_DOOR, 0, false},
    {"HOLD UP THE 25/8", "POINT IT AT DOUG. IT'S HOW YOU SAY HELLO", BRS, [] { return L.robbing; }, shut, rob::PT_CLERK, 0, false},
    {"HOLD UP THE 25/8", "KEEP IT ON HIM WHILE HE FILLS THE BAG. L SHOUTS, AND HE HURRIES UP", hud::BG_L, [] { return L.till >= 1; }, shut, rob::PT_CLERK, [] { chat(C_DOUG0, 0.2f); }, false},
    {"HOLD UP THE 25/8", "GRAB THE CASH OFF THE COUNTER", hud::BG_TRI, [] { return L.till == 2; }, shut, rob::PT_TILL, [] { chat(C_DOUG1, 0.2f); }, false},
    {"GET OUT", "OUT THE DOOR, BEFORE THE CLOCK UP TOP HITS ZERO", BLS, [] { return !L.inside; }, shut, rob::PT_DOOR, [] { chat(C_DOUG2, 0.2f); }, false},
    {"LOSE THE COPS", "TURN CORNERS, USE ALLEYS. ONCE THEY CAN'T SEE YOU, STAY OUT OF THE RED RING", BDOT, [] { return police::stars() == 0 && stepT > 2; }, shut, -1, 0, false},
    {"TAKE IT HOME", "THAT CASH IS DIRTY. ANY SAFEHOUSE OF YOURS TURNS IT INTO MONEY", hud::BG_TRI, [] { return home::active() && scenePlayed; }, tHome, -1, 0, false}, {0, 0, 0, 0, 0, 0, 0, false}};
static const Step S_BLEND[] = {
    {"TAKE THE OREGANO TO A DEALER", "GREEN ON THE MAP IS A DEALER. THIS ONE'S THE CLOSEST", BDOT, [] { return atDealer(d1) || soldN > 0; }, tD1, -1, 0, false},
    {"SELL HIM HALF", "SAY HELLO. THEN LEFT SELLS IT, ONE AT A TIME. SELL FOUR AND KEEP FOUR", hud::BG_TRI, [] { return soldN >= BOX / 2 && !ui::active(); }, tD1, -4, 0, false},
    {"SOMEBODY PAYS MORE", "EVERY DEALER PAYS A DIFFERENT PRICE. NYX KNOWS A BETTER ONE", BDOT, [] { return atDealer(d2) || d2 < 0 || soldN >= BOX; }, tD2, -1, second, false},
    {"SELL THE REST", "HOLD R AND PRESS LEFT TO SELL THE LOT", hud::BG_TRI, [] { return soldN >= BOX && !ui::active(); }, tD2, -4, 0, false}, {0, 0, 0, 0, 0, 0, 0, false}};
static bool tSpray(float &x, float &z) { return inRide() ? at(spray, x, z) : tCar(x, z); }
static bool tDrop(float &x, float &z) { if (!inRide()) return tCar(x, z); float bd = 1e18f; for (auto &d : drops) if (d.ok) { const float q = dist(d.x, d.z, P.x, P.z); if (q < bd) { bd = q; x = d.x; z = d.z; } } return bd < 1e17f; }
static bool tStation(float &x, float &z) { return inRide() ? at(station, x, z) : tCar(x, z); }
static bool tChem(float &x, float &z) { return extras::raceEnd(x, z); }
static bool tGran(float &x, float &z) { return inRide() ? at(at_[SUNDAY], x, z) : tCar(x, z); }
static bool tBack(float &x, float &z) { return at(back_, x, z); }
static bool tCase(float &x, float &z) { return at(case_, x, z); }
static bool tLionel(float &x, float &z) { return at(at_[HOUSECAT], x, z); }
static bool said() { return !sub && stepT > 1.2f; }   // the last word's been had
static bool stopped() { return P.car >= 0 && fabsf(carSpeed(cars[P.car])) < 4; }
static const Step S_PAST[] = {
    {"FIND BARRY'S CAR", "IT'S PARKED ROUND THE CORNER. FOLLOW THE LINE", BDOT, [] { Car *c = car(); return c && dist(c->x, c->z, P.x, P.z) < 9; }, tCar, -3, 0, false},
    {"GET INTO BARRY'S CAR", "STAND AT THE DOOR AND PRESS IT. FEEL ALONG WITH THE LEFT STICK, PUSH UP WHERE IT CATCHES. THEN GIVE EACH WIRE ITS OWN COLOR", hud::BG_TRI, [] { return inRide(); }, tCar, -3, 0, false},
    {"GET IT PAINTED", "SPRAY & PRAY. FOLLOW THE LINE AND DRIVE SMOOTHLY. IF BARRY WAKES UP HE SCREAMS", hud::BG_TRI, [] { Car *c = car(); return c && c->color != col0; }, tSpray, -1, [] { chat(C_ASLEEP); if (Car *c = car()) { col0 = c->color; hp0 = c->health; } }, false},
    {"NOW SELL IT", "SAME PLACE. PRESS IT AGAIN AND PICK SELL", hud::BG_TRI, [] { return soldIt; }, tSpray, -1, [] { chat(C_PAINT); prop::soldToday = std::min(prop::soldToday, 2); }, false},
    {"", "", BDOT, said, shut, -1, [] { chat(C_SOLD, 0.3f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};
static const Step S_AMA[] = {{"", "", BDOT, [] { return false; }, shut, -1, 0, false}, {0, 0, 0, 0, 0, 0, 0, false}};   // it's all in stage.cpp
static const Step S_HOT[] = {
    {"GET IN THE NOODLE CAR", "THE LITTLE ONE OUT FRONT. IT SMELLS AMAZING", hud::BG_TRI, inRide, tCar, -3, 0, false},
    {"DROP OFF THE ORDERS", "DRIVE PAST THEM SLOWLY. THEY'LL REACH IN", BDOT, [] { return nDrop >= 3; }, tDrop, -1, [] { chat(C_NOOD0); }, false},
    {"LOSE THE COPS", "BREAK THEIR LINE OF SIGHT, THEN STAY OUT OF THE RED RING. OR GET A NEW COAT OF PAINT AT SPRAY & PRAY", BDOT, [] { return police::stars() == 0 && stepT > 3; }, shut, -1, [] { police::crime(2, 0.5f, P.x, P.z, false); }, false},
    {"ONE MORE ORDER", "IT'S THE BADGE ON YOUR MAP. ACT NATURAL", BDOT, [] { return inRide() && dist(P.x, P.z, station.x, station.z) < 26 && stopped() && police::stars() == 0; }, tStation, -1, [] { chat(C_NOOD4); }, false},
    {"", "", BDOT, said, shut, -1, [] { chat(C_NOOD5, 0.3f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};
static const Step S_SUN[] = {
    {"GET IN GRAN'S CAR", "SHE'S ALREADY IN IT. SHE'S BEEN IN IT SINCE TUESDAY", hud::BG_TRI, inRide, tCar, -3, 0, false},
    {"BEAT THEM TO THE PHARMACY", "FOLLOW THE RINGS. FIRST ONE THERE GETS THE PILLS", hud::BG_R, [] { return extras::raceResult() == 1; }, tChem, -1, [] { chat(C_GRAN0); if (!extras::raceGo()) plat_log("no race"); }, false},
    {"LOSE THEM", "THEY'RE NOT GOOD LOSERS. CORNER HARD: X SWINGS THE BACK ROUND", hud::BG_CROSS, [] { return awayT > 1.6f && stepT > 5; }, tGran, -1, [] { spawnHeavies(); chat(C_GRAN2, 0.3f); }, false},
    {"TAKE GRAN HOME", "BACK TO FERRO TOWING. PULL UP AND STOP", BDOT, [] { return inRide() && dist(P.x, P.z, at_[SUNDAY].x, at_[SUNDAY].z) < 20 && stopped() && police::stars() == 0; }, tGran, -1, [] { letGo(); chat(C_GRAN3); }, false},
    {"", "", BDOT, said, shut, -1, [] { chat(C_GRAN4, 0.3f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};
static const Step S_CAT[] = {
    {"GO ROUND THE BACK", "THE JEWELER'S IS SHUT. THERE'S A STAFF DOOR IN THE ALLEY BEHIND", BDOT, [] { return dist(P.x, P.z, back_.x, back_.z) < 11 && P.car < 0; }, tBack, rob::PT_BACK, 0, false},
    {"PICK THE LOCK", "PRESS IT AT THE DOOR. R SNAPS THE PINS UP. THE MOMENT IT GOES GREEN, L TURNS IT", hud::BG_TRI, [] { return L.backOpen; }, tBack, rob::PT_BACK, [] { chat(C_CAT0); }, false},
    {"TURN OFF THE ALARM", "HOLD CIRCLE TO KEEP LOW. HOLD THIS AT THE BOX ON THE WALL", hud::BG_TRI, [] { return L.alarmOff; }, shut, rob::PT_ALARM, [] { chat(C_CAT1); }, false},
    {"GET KIRBY OFF THE DISPLAY", "SHE'S FOUND SOMETHING. GO AND SEE", BLS, [] { return L.inside && dist(P.x, P.z, case_.x, case_.z) < 2.3f && stepT > 0.8f; }, tCase, -5, [] { chat(C_CAT2); }, false},
    {"OPEN THE SAFE", "PRESS IT AT THE SAFE, THEN TURN THE DIAL SLOWLY. BRIGHT GREEN: HOLD STILL TILL IT CLICKS. THREE CLICKS", hud::BG_TRI, [] { return L.safeOpen; }, shut, rob::PT_SAFE, [] { chat(C_CAT3, 0.2f); audio::cat(3, case_.x, case_.z); audio::item(); }, false},
    {"NOW JUST WALK AWAY", "OUT THE WAY YOU CAME. NOBODY SAW A THING", BLS, [] { return !L.inside && stepT > 1 && dist(P.x, P.z, back_.x, back_.z) > 16; }, shut, -1, 0, false},
    {"BACK TO LIONEL", "WALK. DON'T RUN. RUNNING LOOKS LIKE SOMETHING", BDOT, [] { return sceneOver; }, tLionel, -1, 0, false}, {0, 0, 0, 0, 0, 0, 0, false}};
static bool camera3(float &x, float &z, float &h); static void lose(const char *s); static void chase(float dt); static void next();
#include "story2.inc"
#include "story3.inc"
static const Step *const ST[NM] = {S_LAST, S_PAST, S_AMA, S_START, S_BLEND, S_HOT, S_SUN, S_CAT, S_FAM, S_MUS, S_STAR, S_COP, S_ENG, S_BOAT, S_PIT, S_BNK, S_STV, S_VAN, S_OPN, S_ENC, S_TNK, S_TIP, S_GRD, S_LST};
static const Job JOB[NM - CH2] = {{famStart, famTick, famGoal, famPeople, 0, 0, 0}, {musStart, musTick, musGoal, musPeople, musWorld, musHud, musOver}, {starStart, starTick, starGoal, starPeople, starWorld, 0, musOver}, {copStart, copTick, 0, copPeople, copWorld, copHud, 0}, {engStart, engTick, engGoal, engPeople, engWorld, engHud, 0}, {boatStart, boatTick, boatGoal, boatPeople, boatWorld, boatHud, 0}, {pitStart, pitTick, 0, pitPeople, 0, 0, pit::reset}, {bnkStart, bnkTick, bnkGoal, bnkPeople, 0, 0, bnkOver},
    {stvStart, stvTick, stvGoal, stvPeople, stvWorld, stvHud, 0}, {vanStart, vanTick, vanGoal, vanPeople, vanWorld, vanHud, 0}, {opnStart, opnTick, opnGoal, opnPeople, opnWorld, opnHud, 0}, {encStart, encTick, encGoal, encPeople, encWorld, encHud, encOver}, {tnkStart, tnkTick, tnkGoal, tnkPeople, tnkWorld, tnkHud, 0}, {tipStart, tipTick, tipGoal, tipPeople, tipWorld, tipHud, 0}, {grdStart, grdTick, grdGoal, grdPeople, grdWorld, grdHud, grdOver}, {lstStart, lstTick, lstGoal, lstPeople, lstWorld, lstHud, 0}};
static const Job *job() { return cur >= CH2 ? &JOB[cur - CH2] : 0; }
void horn() { if (cur >= 0) { horn2(); horn3(); } }
static int steps(int m) { int n = 0; while (ST[m][n].goal) n++; return n; }

// ---------------------------------------------------------------- starting, stopping
static void unroute() { if (gps) ui::waypoint = false; gps = false; }
static void route() { float x, z; if (cur >= 0 && ST[cur][step].at(x, z)) { if (dist(x, z, P.x, P.z) < 45) { unroute(); return; } if (!ui::waypoint || gps) { ui::waypoint = true; ui::wpX = x; ui::wpZ = z; gps = true; } } else unroute(); }
static void clean() {
    if (const Job *j = job()) if (j->over) j->over(); armed_ = false; unroute(); sub = 0; letGo(); rob::doug = false; extras::raceOff(); wake = 0; for (auto &d : drops) d.ok = false;
    for (auto &p : peds::list) if (p.ev == 2) { p.ev = 0; if (p.state != PED_DEAD) { p.alert = false; p.gone = true; } }   // the ones still standing go home
    if (Car *c = car()) c->job = 0; ride = 0; if (cur == HOSP) gangs::calm(); if (cur == OPENH) crew::hold(false);   // told to wait outside. They'd have waited all week
}
static void begin(int m) {
    places(); clean(); hud::npops = 0; cur = m; step = 0; stepT = t_ = okT = slide = 0; titleT = 4.2f; scenePlayed = false; soldN = 0; awayT = 0; again = -1; nDrop = woke = 0; soldIt = sceneOver = barry_.ok = false; ate[0] = ate[1] = ate[2] = 0; stage::result(); police::reset(); P.health = jobs::maxHealth();
    const Spot &s = at_[m]; if (dist(P.x, P.z, s.x, s.z) > 9 || P.car >= 0) { if (P.car >= 0) leaveCar(); P.x = s.x; P.z = s.z; P.y = world::height(P.x, P.z); P.h = s.h; P.speed = 0; cut(); } sx0 = P.x; sz0 = P.z;
    if (m == HOSP) {
        weapons::inv.cur = weapons::W_FISTS; if (minutes > 360) day++; minutes = 170; makeRoom(ride_.x, ride_.z, 7);   // somebody's in his space
        Car c; c.type = CAR_VELA; c.color = 9; c.x = ride_.x; c.z = ride_.z; c.y = world::height(c.x, c.z); c.h = 0; c.ai = AI_NONE; c.job = 10; c.health = 100; c.armor = 3; c.wired = true; ride = cars[addCar(c)].id;   // he had it done in case of fans
        for (int i = 0; i < 2; i++) { const float x = doorway.x + (i ? 3.4f : -3.4f), z = doorway.z + 1.2f; Ped &p = peds::spawnGang(x, z, 4, weapons::W_FISTS); p.ev = 2; p.big = 1.16f; p.look = i ? cast::GROOM : cast::BESTMAN; p.hp = p.lastHp = i ? 60 : 30; p.h = atan2f(P.x - x, P.z - z); p.post = -5; }
        for (int i = 0; i < econ::CREW; i++) if (crew::partner(i)) crew::sendOut(i); chat(C_OUT, 4.6f);
    } else if (m == STARTER) {
        if (weapons::inv.ammo[weapons::W_PISTOL] < 24) weapons::inv.ammo[weapons::W_PISTOL] = 24; rob::doug = true; float bd = 1e18f; store = -1;
        for (int k = 0; k < rob::layoutCount(); k++) { const rob::Layout &q = rob::layout(k); if (q.type != rob::MART) continue; const float d = dist(q.x, q.z, s.x, s.z); if (d < bd) { bd = d; store = k; } } rob::fresh(store);
    } else if (m == BLEND) {
        base = econ::have(econ::G_WEED); int n = 0; for (; n < BOX && econ::addGoods(econ::G_WEED); n++) {} soldN = BOX - n; chat(C_MO0, 4.6f);
        float bd = 1e18f; d1 = d2 = -1; for (int i = 0; i < (int)econ::dealers.size() && i < econ::NDEALERS; i++) { const float d = dist(econ::dealers[i].x, econ::dealers[i].z, s.x, s.z); if (d > 45 && d < bd) { bd = d; d1 = i; } } if (d1 >= 0) econ::dealers[d1].found = true;
    } else if (m == PAST) {
        ride = 0; float bd = 1e9f; int bi = -1; for (int i = 0; i < (int)cars.size(); i++) { const Car &c = cars[i]; if (c.hasDriver || c.ai != AI_NONE || c.personal >= 0 || c.job || c.wrecked || i == P.car || isBoat(c.type) || c.cop) continue; const float d = dist(c.x, c.z, s.x, s.z); if (d < 55 || d > 190) continue; const float k = fabsf(d - 110); if (k < bd) { bd = k; bi = i; } }
        Car c; if (bi >= 0) { c.x = cars[bi].x; c.z = cars[bi].z; c.h = cars[bi].h; removeCar(bi); } else { Car g; if (traffic::laneSpawn(60, 160, g)) { c.x = g.x + cosf(g.h) * 2.6f; c.z = g.z - sinf(g.h) * 2.6f; c.h = g.h; } else { c.x = ride_.x; c.z = ride_.z; } }
        c.type = CAR_VELA; c.color = 1; c.y = world::height(c.x, c.z); c.ai = AI_NONE; c.job = 10; c.health = 100; c.armor = 2.4f; c.locked = true; ride = cars[addCar(c)].id; col0 = 1; bd = 1e18f; for (auto &q : prop::sprays) { const float d = dist(q.x, q.z, c.x, c.z); if (d < bd) { bd = d; spray = {q.x, q.z, 0, true}; } }
    } else if (m == AMATEUR) { stage::open(300);
    } else if (m == HOT) {
        Car c; c.type = CAR_PICO; c.color = 0; float x = s.x, z = s.z, h = 0; { Car g; float a, b; if (world::nearestCell(s.x, s.z + 6, world::C_ROAD, 60, a, b)) { x = a; z = b; } (void)g; h = PI / 2; } makeRoom(x, z, 7);
        c.x = x; c.z = z; c.h = h; c.y = world::height(x, z); c.ai = AI_NONE; c.job = 10; c.health = 100; c.armor = 2.4f; c.wired = true; ride = cars[addCar(c)].id; float cx = x, cz = z; for (int i = 0; i < 3; i++) { drops[i].ok = false; for (int k = 0; k < 40 && !drops[i].ok; k++) { const float a = rnd() * 2 * PI, r = 110 + rnd() * 120; float ox, oz, rx, rz; if (!world::nearestCell(cx + cosf(a) * r, cz + sinf(a) * r, world::C_WALK, 30, ox, oz) || !world::nearestCell(ox, oz, world::C_ROAD, 9, rx, rz)) continue; bool far_ = true; for (int j = 0; j < i; j++) far_ &= dist(ox, oz, drops[j].x, drops[j].z) > 70; if (far_) drops[i] = {ox, oz, atan2f(rx - ox, rz - oz), true}; } if (drops[i].ok) { cx = drops[i].x; cz = drops[i].z; } else nDrop++; }
    } else if (m == SUNDAY) {
        Car c; c.type = CAR_THUNDER; c.color = 5; float x = s.x, z = s.z, h = 0; int best = -1; chemist.ok = false; float bd = 1e18f; for (int k = 0; k < rob::layoutCount(); k++) { const rob::Layout &q = rob::layout(k); if (q.type == rob::BANK || q.type == rob::JEWEL) continue; const float d = fabsf(dist(q.x, q.z, s.x, s.z) - 850); if (d < bd) { bd = d; best = k; } } if (best >= 0) { rob::frontRoad(best, chemist.x, chemist.z, chemist.h); chemist.ok = true; }
        { V3 a; float b; if (chemist.ok && extras::planRace(s.x, s.z, chemist.x, chemist.z, a, b)) { x = a.x; z = a.z; h = b; } } makeRoom(x, z, 9);
        c.x = x; c.z = z; c.h = h; c.y = world::height(x, z); c.ai = AI_NONE; c.job = 10; c.health = 100; c.armor = 3; c.wired = true; ride = cars[addCar(c)].id;
    } else if (m == HOUSECAT) {
        if (minutes < 21 * 60 + 30 && minutes > 5 * 60) minutes = 22 * 60 + 40; if (gems >= 0) { rob::fresh(gems); const rob::Layout &q = rob::layout(gems); V3 a = q.at(q.bx, -q.d - 1.2f), b = q.at(-4.0f, -2.9f); back_ = {a.x, a.z, 0, true}; case_ = {b.x, b.z, q.floorY, true}; } weapons::inv.cur = weapons::W_FISTS;
    }
    if (const Job *j = job()) { ride = 0; j->start(); }
    failed = -1; plat_log("mission %d begins", m); route();
}
static void go() { const int m = launching; launching = -1; if (m >= 0) begin(m); }
static void launch(int m, bool scene) { launching = m; if (scene) comic::play(SCENE[m], go); else go(); }
void opening() { launch(HOSP, true); }   // a new game
// ---------------------------------------------------------------- the three of them, in between (comic3.inc). Once each, the first time you get there
static int between = -1; static uint8_t told = 0;   // told: which of them you've had. A job you did before they were written plays its scene when you do it again
static int after_(int m) { const uint32_t one = passed & ONE; const int s = m < CH2 ? (__builtin_popcount(one) >= 5 ? 35 : -1) : m == ONESTAR ? 36 : m == PRIME ? 37 : m == RECOG ? 38 : (m == ENCORE || m == WATER) && (passed >> ENCORE & 1) && (passed >> WATER & 1) ? 39 : -1; return s >= 0 && !(told >> (s - 35) & 1) ? s : -1; }
static void theEnd();
static void done() {
    extras::raceKind = 0; const int m = cur; const bool first = !(passed >> m & 1); clean(); cur = -1; passed |= 1u << m; const int n = first ? PAY[m] : PAY[m] / 2; if (n < 0) wallet::charge(-PAY[m]); else wallet::earn(n); shown = m; screen_ = S_PASS; scrT = 0; fresh_ = first ? 1u << m : 0; if (first && (m < CH2 ? (passed & ONE) == ONE : m < CH3 ? (passed & TWO) == TWO : m == LASTC)) chapter = 1 + (m >= CH2) + (m >= CH3); if (m == HOUSECAT) kirby::rested(); if (m == RECOG && first) favors = 1; guide::offered |= m == STARTER ? 1u << 0 : m == BLEND ? 1u << 7 : 0u;   // that's HOLD UP A STORE and BUY LOW, SELL HIGH taught
    between = after_(m); audio::pass(); plat_log("mission %d passed", m);
}
static void lose(const char *s) { failed = cur; if (cur == SUNDAY) extras::raceKind = std::min(3, extras::raceKind + 1); if (cur == BLEND) while (econ::have(econ::G_WEED) > base && econ::takeGoods(econ::G_WEED)) {} clean(); cur = -1; snprintf(why, sizeof why, "%s", s); plat_log("mission %d failed: %s", failed, s); }   // the screen comes up once you're back on your feet

bool down(bool busted) { if (cur < 0) return false; lose(busted ? "YOU GOT BUSTED" : "YOU GOT WASTED"); return true; }   // main.cpp, as you come round
// ---------------------------------------------------------------- a frame of it
static void next() { okStep = step; step++; stepT = 0; okT = 0.7f; audio::ui(1); if (step >= steps(cur)) { okT = 0; done(); return; } if (ST[cur][step].enter) ST[cur][step].enter(); route(); }
static void chase(float dt) {
    for (size_t i = 0; i < heavies.size(); i++) { Car *g = carById(heavies[i]); if (g && !g->wrecked && g->health > 0 && dist(g->x, g->z, P.x, P.z) < 360) continue; if (g) { g->job = 0; g->ai = g->wrecked || g->health <= 0 ? AI_NONE : AI_TRAFFIC; if (g->ai == AI_TRAFFIC) traffic::initLane(*g); } heavies.erase(heavies.begin() + i--); }
    awayT = onYou() ? 0 : awayT + dt;
}
static void bumpy(float dt) {   // how close Barry is to waking up
    Car *c = car(); if (!c) return; const float hit = (hp0 - c->health) * c->armor; hp0 = c->health; if (hit > 0.4f) wake += 0.22f + 0.02f * hit; wake += dt * (c->slip > 0.24f ? 0.16f : c->y > world::height(c->x, c->z) + 0.6f ? 0.5f : -0.05f); wake = std::max(0.f, wake);
    if (wake >= 1) { wake = 0.3f; chat(woke++ ? C_WOKE2 : C_WOKE, 0); audio::honk(c->id, c->x, c->z, 1); police::crime(2, 0.4f, c->x, c->z, false); }
}
// ---------------------------------------------------------------- whoever you're here to see, standing about where you'd expect them
static void stand(float x, float z, uint32_t who, int busy, bool talks) {   // turned a bit toward the street, and all the way round to you when you come up
    if (!act::visible(x, z, 80)) return; const float d = dist(P.x, P.z, x, z); if (P.car < 0 && d < 1.15f && d > 0.01f) { P.x += (P.x - x) / d * (1.15f - d) * 0.5f; P.z += (P.z - z) / d * (1.15f - d) * 0.5f; } const float to = atan2f(P.x - x, P.z - z), k = clampf((9 - d) / 4, 0, 1); peds::drawFixture(x, z, 0.35f + wrapAngle(to - 0.35f) * smooth(k), who, 0, false, cast::CIV, d < 5.5f ? (talks ? cast::C_TALKA : cast::C_LISTEN) : busy);
}
int howFar() { return passed >> LASTC & 1 ? 3 : (passed & TWO) == TWO ? 2 : (passed & ONE) == ONE ? 1 : 0; } bool apart() { return (passed >> RECOG & 1) && !(passed >> GRADU & 1); }
bool valsOut() { return cur == TIPS || (cur < 0 && offered(TIPS)) || cur == AMATEUR || cur == STARTER || (cur < 0 && (offered(AMATEUR) || offered(STARTER))); }
static void people() {
    static const uint32_t WHO[NM] = {cast::RICHIE, cast::RICHIE, cast::VAL, cast::VAL, cast::MO, cast::MO, cast::GRAN, cast::LIONEL, cast::SONNY, cast::DEACON, cast::DEACON, cast::ORTIZ, cast::SAGE, cast::SAGE, cast::RICHIE, cast::RICHIE, cast::MO, cast::ORTIZ, cast::LIONEL, cast::DEACON, cast::GRAN, cast::VAL, cast::MO, cast::CLAY};
    static const int BUSY[NM] = {-1, cast::C_LAUGH, cast::C_TEXT, cast::C_TEXT, -1, cast::C_WAVE, -1, cast::C_PHONE, cast::C_WAVE, cast::C_DANCE, -1, cast::C_WRITE, -1, cast::C_WAVE, cast::C_WAVE, cast::C_PHONE, cast::C_WAVE, cast::C_WRITE, -1, cast::C_DANCE, cast::C_LAUGH, cast::C_TEXT, cast::C_WAVE, -1}; places();
    for (int i = 0; i < NM; i++) { if (!at_[i].ok || !(cur == i || (cur < 0 && offered(i)))) continue; if (i >= CH2 && cur == i) continue; if (i == LASTC) continue; if (cur == SUNDAY && inRide()) continue; if (cur == AMATEUR || (cur == HOSP && step > 1)) continue; stand(at_[i].x + 2.3f, at_[i].z - 1.1f, WHO[i], BUSY[i], speaking() || cur < 0); }
    if (barry_.ok && dist(barry_.x, barry_.z, P.x, P.z) < 90) peds::drawFixture(barry_.x, barry_.z, 1.2f, cast::BARRY, 0, false, cast::CIV, cast::C_LIE);   // five more minutes
    if (cur == HOT) for (int i = 0; i < 3; i++) { const Spot &d = drops[i]; if ((d.ok || ate[i] > 0) && act::visible(d.x, d.z, 90)) { const float x = d.x + cosf(d.h) * 2.4f, z = d.z - sinf(d.h) * 2.4f; peds::drawFixture(x, z, atan2f(P.x - x, P.z - z), 0x4E00D1u + i * 77, 0, false, cast::CIV, d.ok ? cast::C_WAVE : cast::C_DANCE); } }
    if (cur == HOT && step >= 3 && station.ok && act::visible(station.x, station.z, 90)) { const float x = desk_.x, z = desk_.z; peds::drawFixture(x, z, atan2f(P.x - x, P.z - z), 0xC0FFEEu, 0, false, cast::COP, step == 3 ? cast::C_WAVE : speaking() ? cast::C_TALKA : cast::C_LISTEN); }   // the last customer
    if (const Job *j = job()) { if (j->people) j->people(); return; } if (cur < 0) extras23();
    setGuest(cur == SUNDAY && step < 4 && inRide() ? 1 : cur == PAST && !soldIt && inRide() ? 2 : 0, cur == SUNDAY ? rgb(122, 62, 32) : rgb(226, 64, 52), cur == SUNDAY ? rgb(156, 84, 40) : rgb(95, 110, 136));
}
static void deliver() {   // out of the window and into their hands
    Car *c = car(); if (!c || fabsf(carSpeed(*c)) > 15) return; static const Line *const W[3] = {C_NOOD1, C_NOOD2, C_NOOD3}; for (auto &d : drops) if (d.ok && dist(d.x, d.z, P.x, P.z) < 10) { d.ok = false; ate[&d - drops] = 1; chat(W[std::min(nDrop, 2)], 0.1f); nDrop++; audio::pickup(); fx::dust({d.x, world::height(d.x, d.z) + 1, d.z}); wallet::earn(35); route(); break; }
}
void carSold(uint32_t id) { if (cur == PAST && id == ride) { soldIt = true; float x, z; if (world::nearestCell(P.x + 3, P.z + 7, world::C_WALK, 40, x, z)) barry_ = {x, z, 0, true}; } }
bool onMap(int ic) {   // on a job the little map keeps to the job: where you're going, your own places, and whatever this one's about
    if (cur < 0) return true; const bool hot = police::stars() > 0; return ic == MI_SPRAY ? hot || cur == PAST : ic == MI_PILL ? cur == BLEND : ic == MI_BADGE ? (cur == HOT && step >= 3) || cur == OFFICER : ic == MI_KEY ? cur == FAMILY : ic == MI_SKULL ? cur == ONESTAR : ic == MI_CAR || ic == MI_PHONE;
}
bool lesson() { return cur >= 0; }   // somebody's being shown how: go easy
static bool run(float dt) {   // true: something just ended
    stepT += dt; t_ += dt; if (titleT > 0) titleT -= dt; if (okT > 0) okT -= dt; slide = std::min(1.f, slide + dt * 4); updateChat(dt); const Step &s = ST[cur][step];
    if (s.ok()) { next(); return cur < 0; } return false;
}
void homeTick(float dt) {   // indoors the city's asleep, but the job isn't
    if (cur < 0) return; const Step &s = ST[cur][step]; const bool last = cur == HOSP ? step == 7 : cur == STARTER ? step == 7 : false;
    if (last && !scenePlayed) { scenePlayed = true; sub = 0; comic::play(cur == HOSP ? 3 : 5); return; } if (last || s.house) run(dt);
}
static bool atDesk() { places(); return (passed >> OFFICER & 1) && cur < 0 && at_[OFFICER].ok && act::near(at_[OFFICER].x, at_[OFFICER].z, 3); }
bool update(float dt, const Input &in, bool busy) {
    if (screen_ || walkin::on()) return false; if (failed >= 0) { if (playing()) { screen_ = S_FAIL; scrT = 0; audio::ui(2); } return false; }
    if (playing() && passed >> LASTC & 1) { if (rentDay < 0) rentDay = day; else if (rentDay != day) { rentDay = day; ledger::tag(ledger::TAKINGS); wallet::earn(RENT); char b[64]; snprintf(b, sizeof b, "RENT DAY ON YOUR STREET: +$%d. EVERYBODY PAID", RENT); showPopup(b); } }
    if (cur < 0) {
        if (busy || !playing() || P.car >= 0 || P.downT > 0 || police::stars() > 0 || !(in.pressed & B_TRIANGLE)) return false; places();
        for (int i = 0; i < NM; i++) if (at_[i].ok && offered(i) && act::near(at_[i].x, at_[i].z, 3)) { audio::ui(1); launch(i, true); return true; }
        if (atDesk()) { if (favors > 0) showPopup("\"YOU'VE GOT ONE. DON'T BE GREEDY.\""); else if (wallet::total() < FAVOR) showPopup("\"COME BACK WITH TWENTY-FIVE HUNDRED. I'LL BE HERE. I'M ALWAYS HERE.\""); else { ledger::tag(ledger::TROUBLE); wallet::pay(FAVOR); favors = 1; audio::item(); showPopup("\"NEXT TIME, YOU WEREN'T THERE. HERE'S YOUR RECEIPT.\""); } return true; }
        return false;
    }
    if (cur == AMATEUR) { if (!stage::active() && !wiping()) titleT = 0; const int r = stage::active() || wiping() ? 0 : stage::result(); if (r == 1) done(); else if (r == 2) lose("VAL CAME UP SHORT"); else if (r == 3) lose("VAL CALLED IT A NIGHT"); else if (!stage::active() && stepT > 1) stage::open(300); else stepT += dt; return false; }
    if ((cur == PAST && step < 4) || cur == HOT || cur == SUNDAY) { Car *c = car(); if (!soldIt && (!c || c->wrecked || c->health <= 0)) { lose(cur == PAST ? "BARRY'S CAR'S WORTH LESS NOW" : cur == HOT ? "THAT'S A LOT OF SOUP ON THE ROAD" : "GRAN'S FINE. THE CAR ISN'T"); return false; } if (c && P.car < 0 && dist(c->x, c->z, P.x, P.z) > 260) { lose(cur == SUNDAY ? "YOU LEFT AN OLD LADY IN THE STREET" : "YOU WALKED OFF AND LEFT IT"); return false; } }
    if (cur == PAST && soldIt && step == 2) { while (cur == PAST && step < 4) next(); return false; }   // sold it blue. Barry doesn't mind
    if (cur == PAST && (step == 2 || step == 3) && inRide()) bumpy(dt);
    if (cur == HOT && step == 1 && inRide()) deliver();
    if (cur == SUNDAY) { if (step == 1) { const int r = extras::raceResult(); if (r > 1 || r < 0) { lose(r < 0 ? "GRAN SAYS GET BACK IN THE CAR" : "SOMEBODY ELSE GOT GRAN'S PILLS"); return false; } if (stepT > 9 && !sub && woke == 0) { woke = 1; chat(C_GRAN1); } } if (step == 2) chase(dt); }
    if (cur == HOUSECAT) {
        rob::look(L); if (gems < 0 || !back_.ok) { lose("LIONEL'S LOST THE ADDRESS"); return false; } if (step >= 1 && step <= 5 && (L.robbing || police::stars() > 0)) { lose("THAT WASN'T QUIET"); return false; } if (step >= 2 && step <= 4 && !L.inside && dist(P.x, P.z, back_.x, back_.z) > 60) { lose("YOU WALKED AWAY TOO EARLY"); return false; }
        if (step == 6 && !scenePlayed && P.car < 0 && police::stars() == 0 && dist(P.x, P.z, at_[HOUSECAT].x, at_[HOUSECAT].z) < 3.2f) { scenePlayed = true; comic::play(12, [] { sceneOver = true; }); return false; }
    }
    if (const Job *j = job()) if (j->tick(dt, in)) return false;
    if (cur == STARTER) { rob::look(L); if (rob::clerkDead()) { lose("DOUG WAS BEING SO NICE ABOUT IT"); return false; } if (step >= 3 && step <= 4 && !L.robbing && !L.inside && stepT > 2) { lose("YOU LEFT WITHOUT THE MONEY"); return false; } }
    if (cur == HOSP) {
        if (step < 3 && P.health < 28) P.health = 28;   // nobody loses the first fight
        if (step < 4) { if (police::stars() > 0) police::reset(); if (peds::calling()) peds::hangUp(); gangs::calm();
            for (auto &p : peds::list) if (p.ev == 2 && !p.sleepy && p.state != PED_DEAD) { p.alert = step > 0 || t_ > 6; const bool dn = p.state == PED_DOWN; if (dn && !p.mugged) p.hp -= 30; p.mugged = dn; if (dn && p.hp <= 0 && p.air <= 0) peds::toSleep(p); } }
        if (step >= 3) { Car *c = car(); if (!c || c->wrecked || c->health <= 0) { lose("THE GROOM'S CAR GOT WRECKED"); return false; } if (step >= 4 && step < 7 && dist(c->x, c->z, P.x, P.z) > 160) { lose("YOU LEFT THE GROOM'S CAR BEHIND"); return false; } }
        if (step >= 3 && P.car >= 0 && !P.passenger && !inRide()) { if (Car *c = car()) c->job = 0; ride = cars[P.car].id; }   // or any car. We're not precious
        if (step == 4 || step == 5) chase(dt); if (step == 7 && dist(P.x, P.z, home_.x, home_.z) > 90) { step = 6; stepT = 0; route(); }
    }
    { static float re = 0; if ((re -= dt) <= 0) { re = 1; if (gps || !ui::waypoint) route(); } }   // things move
    run(dt); return false;
}
static const char *goal(char *b, int n) {
    const Step &s = ST[cur][step]; if (const Job *j = job()) { const char *g = j->goal ? j->goal(b, n) : 0; return g ? g : s.goal; }
    if (cur == HOSP && step == 5) { const int k = onYou(); if (k) { snprintf(b, n, "SHAKE THEM OFF   %d ON YOU", k); return b; } }
    if (((cur == HOSP && step >= 4 && step < 7) || (cur == PAST && (step == 2 || step == 3)) || (cur == HOT && step >= 1 && step < 4) || (cur == SUNDAY && step >= 1 && step < 4)) && !inRide()) return "GET BACK IN THE CAR"; if (cur == HOT && step == 1) { snprintf(b, n, "DROP OFF THE ORDERS   %d OF 3", nDrop); return b; } if (cur == SUNDAY && step == 2) { const int k = onYou(); if (k) { snprintf(b, n, "LOSE THEM   %d ON YOU", k); return b; } }
    if (police::stars() > 0 && ((cur == HOSP && step == 6) || (cur == STARTER && step == 7) || (cur == HOT && step == 3) || (cur == SUNDAY && step == 3) || (cur == HOUSECAT && step == 6))) return "LOSE THE COPS FIRST";
    if (cur == BLEND && soldN < BOX && econ::have(econ::G_WEED) <= base - 0 && econ::have(econ::G_WEED) + soldN < BOX) return "GO BACK FOR THE OREGANO";
    return s.goal;
}
bool hands() { return cur >= 0 && ST[cur][step].key == hud::BG_TRI; }   // TRIANGLE's spoken for
bool lawless() { return cur == HOSP || cur == OFFICER || cur == COUCH; }   // it's three in the morning: nobody calls it in. Cops are the next lesson
void sold(int n) { if (cur == BLEND) soldN += n; }
int tradeRow() { return cur == BLEND ? 4 : -1; }   // the trade screen opens on it
const char *tradeTip() { if (cur != BLEND) return 0; const int left = (step <= 1 ? BOX / 2 : BOX) - soldN; static char b[64]; if (left <= 0) return step <= 1 ? "THAT'S HALF. O TO SAY GOODBYE" : "THAT'S ALL OF IT. O TO SAY GOODBYE"; snprintf(b, sizeof b, "PRESS LEFT TO SELL IT. %d MORE TO GO", left); return b; }

// ---------------------------------------------------------------- the maps, and what's standing in the street
bool letter(int i, float &x, float &z, const char *&ch, const char *&name, const char *&sub_) {
    if (i >= NM) return false; places(); x = z = -1; if (cur >= 0 || !offered(i) || !at_[i].ok) return true; x = at_[i].x; z = at_[i].z; ch = *CH[i].letter ? CH[i].letter : mi(MI_ALERT); name = i == HOSP ? CH[i].name : CH[i].boss; sub_ = i == HOSP ? "THE FIRST NIGHT" : CH[i].name; return true;
}
bool target(float &x, float &z, const char *&g) { static char b[64]; if (cur < 0 || !ST[cur][step].at(x, z)) return false; g = goal(b, sizeof b); return true; }
int markers(float *xz, RGB *col, int max) { const char *g; if (max < 1 || !target(xz[0], xz[1], g)) return 0; col[0] = mk(MK_STORY); return 1; }
void drawWorld(float t) {
    if (playing()) people(); else setGuest(0, {}, {}); if (const Job *j = job()) { if (j->world) j->world(t); } else scenery(t);
    if (cur == HOT) if (Car *c = car()) if (!c->wrecked) {   // the bowl on the roof. It steams
        MeshBuilder &m = act::mesh(); const float y = c->y + CAR_TYPES[c->type].hgt - 0.05f, sx = sinf(c->h), cx = cosf(c->h); const V3 o = {c->x - sx * 0.1f, y, c->z - cx * 0.1f}; m.cylinder(o, 0.34f, 0.74f, 0.42f, 10, rgb(214, 50, 44)); m.cylinder({o.x, y + 0.42f, o.z}, 0.78f, 0.78f, 0.06f, 10, rgb(255, 214, 90)); m.cylinder({o.x, y + 0.46f, o.z}, 0.64f, 0.5f, 0.12f, 10, rgb(255, 226, 150));
        for (int i = 0; i < 2; i++) m.obox({o.x + cx * (0.12f + i * 0.2f) + sx * 0.3f, y + 0.68f, o.z - sx * (0.12f + i * 0.2f) + cx * 0.3f}, 0.04f, 0.04f, 0.75f, c->h + 0.12f * i, rgb(150, 84, 40)); static float puff = 0; if ((puff -= FRAME) < 0) { puff = 0.35f; fx::dust({o.x, y + 0.9f, o.z}); }
    }
    if (cur == HOUSECAT && (step == 3 || step == 4) && L.inside && (step == 3 || stepT < 1.2f)) { const M4 M = m4trans(case_.x, case_.h + 1.12f, case_.z) * m4roty(rob::layout(gems).h + PI + 0.4f); kirby::drawAt(M, kirby::SITTING, t, 1); }   // on a hundred thousand dollars' worth of glass
    float x, z; const char *a, *b, *c; const float k = 0.88f + 0.12f * sinf(t * 4);
    for (int i = 0; letter(i, x, z, a, b, c); i++) if (x > 0 && act::visible(x, z)) { act::ring(x, z, 2.6f * k, HOT_); act::column(x, z, 1.5f, 13, HOT_, 120); }
    if (cur < 0 || !target(x, z, a) || !act::visible(x, z)) return; if (cur == HOT && step == 1) for (auto &d : drops) if (d.ok && act::visible(d.x, d.z) && !(d.x == x && d.z == z)) { act::ring(d.x, d.z, 3.4f * k, HOT_); act::column(d.x, d.z, 1.4f, 13, HOT_, 100); } const bool walk = ST[cur][step].arrow != -3 && (cur >= CH2 ? P.car < 0 : cur == BLEND || cur == HOUSECAT || (cur == HOSP && step == 7)); act::ring(x, z, (walk ? 2.4f : 5) * k, HOT_); act::column(x, z, walk ? 1.4f : 2.2f, walk ? 12 : 22, HOT_, 130);
}
static void badge(float x, float y, const char *ch, float s) {   // a boss's letter, on a slanted orange tile
    hud::slant2D(x - 19 * s, y - 17 * s, 40 * s, 36 * s, 6 * s, hud::INK, 255); hud::slant2D(x - 16 * s, y - 14 * s, 34 * s, 30 * s, 5 * s, HOT_, 255); const int ic = miOf(ch);
    if (ic >= 0) { VtxVec v; miAdd(v, ic, x, y, 24 * s, rgb(255, 255, 255), 255); miDraw(v); } else hud::comicText(x - textWidth(ch, 4 * s) / 2, y - 14 * s, ch, 4 * s, rgb(255, 255, 255), 255, 0.12f, false);
}
static int wrap(const char *s, float size, float w, char out[][72], int max) { return chatWrap(s, size, w, out, max); }
static void goalBar() { char b[80]; const char *o = goal(b, sizeof b); if (!*o) return; const float w = std::max(240.f, textWidth(o, 2.2f) + 44), x = SCREEN_W / 2 - w / 2; hud::panel2D(x, 14, w, 38, 8, rgb(35, 29, 25), 225); hud::slant2D(x, 14, 8, 38, 8, HOT_, 255); text2D(x + 24, 23, o, 2.2f, rgb(255, 255, 255), 255, 0.08f); }
float stripBox[3]; int stripAge = 99;
void strip(const char *nm, RGB c, const char *text, const char *how, float in) {   // somebody talking, along the bottom; and, in small, what to press about it. Clear of the minimap
    char row[2][72]; const int n = wrap(text, 2.5f, 600, row, 2); float w = 0; for (int i = 0; i < n; i++) w = std::max(w, chatWidth(row[i], 2.5f)); const float hw = how && *how ? textWidth(how, 1.6f) : 0; w = std::max(w, hw); const float nw = textWidth(nm, 1.8f) + 14, y = SCREEN_H - 118 - (n - 1) * 23 - (hw > 0 ? 20 : 0) + (1 - in) * 14, x = 598 - w / 2; const uint8_t A = (uint8_t)(255 * in);
    stripBox[0] = x - 14; stripBox[1] = x + w + 14; stripBox[2] = y - 24; stripAge = 0;
    rect2D(x - 14, y - 6, w + 28, 32 + (n - 1) * 23 + (hw > 0 ? 21 : 0), rgb(21, 17, 15), (uint8_t)(215 * in)); rect2D(x - 14, y - 24, nw, 18, c, A); text2D(x - 7, y - 21, nm, 1.8f, hud::INK, A, 0, false); for (int i = 0; i < n; i++) chat2D(x, y + i * 23, row[i], 2.5f, rgb(255, 255, 255), A); if (hw > 0) text2D(x, y + n * 23 + 4, how, 1.6f, rgb(255, 196, 84), A, 0, false);
}
static void speech() { if (sub && st > 0 && st < readTime(sub[si].text)) strip(nameOf(sub[si].who), colorOf(sub[si].who), sub[si].text, 0, 1); }
void card() {   // what to press, in the corner
    if (cur < 0 || (!playing() && !home::active())) return; speech(); const bool ok = okT > 0; const int k = ok ? okStep : step; const Step &s = ST[cur][k]; if (*s.card) guide::card(CH[cur].name, HOT_, s.key, s.card, k, steps(cur), ok ? 1 : 0, titleT > 3 ? 0 : slide * clampf((3 - titleT) * 3, 0, 1), 0, 0); if (ok || home::active()) return;
    if (s.arrow >= 0) { V3 p; for (int i = 0; i < 4 && rob::point(s.arrow, i, p); i++) guide::arrow(p, HOT_, t_); }
    else if (s.arrow == -2) { for (auto &p : peds::list) if (p.ev == 2 && p.state != PED_DEAD && !p.sleepy && p.state != PED_DOWN) guide::arrow({p.x, p.y + 3.6f, p.z}, HOT_, t_); }
    else if (s.arrow == -3) { if (Car *c = car()) if (P.car < 0) guide::arrow({c->x, c->y + 2.8f, c->z}, HOT_, t_); }
    else if (s.arrow == -5) guide::arrow({case_.x, case_.h + 2.6f, case_.z}, HOT_, t_);
    else if (s.arrow == -4) { const int d = step <= 1 ? d1 : d2; if (d >= 0) guide::arrow({econ::dealers[d].x, world::height(econ::dealers[d].x, econ::dealers[d].z) + 3.4f, econ::dealers[d].z}, HOT_, t_); }
}
bool titled() { return cur >= 0 && titleT > 0; } const char *title() { return cur < 0 ? "" : CH[cur].name; }
void hud() {
    if (cur < 0) { float x, z; const char *a, *b, *c; if (playing()) for (int i = 0; letter(i, x, z, a, b, c); i++) if (x > 0 && dist(P.x, P.z, x, z) < 70) { float sx, sy; if (toScreen({x + 2.3f, world::height(x, z) + 5.9f, z - 1.1f}, sx, sy) && sx > -30 && sx < SCREEN_W + 30 && sy > -30 && sy < SCREEN_H + 30) { const float s = P.car < 0 ? clampf((dist(P.x, P.z, x + 2.3f, z - 1.1f) - 3.2f) / 1.6f, 0, 1) : 1.f; if (s > 0.1f) badge(sx, sy + 3 * sinf(plat_time() * 3), a, s); } }   // tucked away once you're face to face
    return; }
    if (const Job *j = job()) if (j->hud) j->hud();
    if (titleT <= 2.6f && (!rob::active() || cur == CLOSING)) goalBar();
    if (cur == PAST && (step == 2 || step == 3) && inRide()) { const float x = SCREEN_W / 2 - 130; hud::panel2D(x, 58, 260, 24, 6, rgb(35, 29, 25), 220); text2D(x + 12, 64, wake > 0.7f ? "BARRY: STIRRING" : wake > 0.3f ? "BARRY: SNORING" : "BARRY: ASLEEP", 1.6f, rgb(255, 255, 255), 255, 0, false); rect2D(x + 134, 66, 114, 8, rgb(80, 66, 58)); rect2D(x + 134, 66, 114 * clampf(wake, 0, 1), 8, wake > 0.7f ? rgb(255, 80, 60) : rgb(255, 206, 72)); }
    if (titleT > 0) {   // LAST CALL, down in the corner the way they do it
        const float in = hud::easeBack((4.2f - titleT) / 0.4f), out = clampf(titleT / 0.4f, 0, 1), s = std::min(6.4f, 6.4f * 590 / textWidth(CH[cur].name, 6.4f)), w = textWidth(CH[cur].name, s),   /* clear of the little map, however long it is */ x = SCREEN_W - 40 - w * in, y = SCREEN_H - 196; const uint8_t a = (uint8_t)(255 * out); hud::slant2D(x - 34, y - 14, w + 120, 72, 14, hud::INK, (uint8_t)(225 * out)); hud::slant2D(x - 34, y + 54, w + 120, 5, 1, HOT_, a); hud::comicText(x, y, CH[cur].name, s, HOT_, a, 0.2f); text2D(x + 4, y + 66, CH[cur].boss, 2.f, rgb(255, 255, 255), a, 0.1f);
    }
}
void homeHud() { if (cur < 0) return; begin2D(); goalBar(); card(); end2D(); }
const char *prompt() { if (cur >= 0 || !playing() || P.car >= 0 || police::stars() > 0 || jobs::active() || rob::active()) return 0; for (int i = 0; i < NM; i++) if (at_[i].ok && offered(i) && act::near(at_[i].x, at_[i].z, 3)) { static char b[48]; if (i == HOSP) return "TRIANGLE: PLAY THE FIRST NIGHT"; snprintf(b, sizeof b, "TRIANGLE: TALK TO %s", CH[i].boss); return b; } if (atDesk()) return favors > 0 ? "ORTIZ OWES YOU ONE" : "TRIANGLE: BUY A FAVOR, $2500"; return 0; }

// ---------------------------------------------------------------- how it went
static void launch(int m, bool scene);
bool talking() { return screen_ != S_NONE; }
static const char *bucks(int v) { static char b[4][24]; static int k = 0; char *o = b[k = (k + 1) & 3]; if (v >= 1000000) snprintf(o, 24, "$%d,%03d,%03d", v / 1000000, v / 1000 % 1000, v % 1000); else if (v >= 1000) snprintf(o, 24, "$%d,%03d", v / 1000, v % 1000); else snprintf(o, 24, "$%d", v); return o; }
void updateTalk(const Input &in) {
    if (screen_ == S_FAIL && failed >= 0) world::expect(at_[failed].x, at_[failed].z);   // where going again would put you
    scrT += FRAME; if (scrT < 0.5f) return;
    if (screen_ == S_PASS) { if (in.pressed & (B_CROSS | B_CIRCLE | B_START | B_TRIANGLE)) { if (scrT < 2.6f) { scrT = 2.6f; return; } audio::ui(1); screen_ = S_NONE; if (fresh_) { float w = 1.5f; for (int i = 1; i < NM; i++) if ((NEEDS[i] & fresh_) && offered(i)) { { const bool me = NEWS[i].who == econ::who; texts::send(me ? NEATO : NEWS[i].who, me ? NEWS2[i] : NEWS[i].text, w); } w += 2.5f; } fresh_ = 0; } if (chapter) { const int c = chapter; chapter = 0; if (c == 1) comic::play(13, [] { showPopup("THAT'S CHAPTER ONE. CHAPTER TWO'S CALLED \"PAID\""); }); else if (c == 2) comic::play(22, [] { showPopup("THAT'S CHAPTER TWO. CHAPTER THREE'S CALLED \"OWED\""); }); else comic::play(31, theEnd); } else if (between >= 0) { const int b = between; between = -1; told |= 1 << (b - 35); comic::play(b, b == 37 ? [] { biz::gift(); } : (void (*)())0); } else if (shown == GRADU && !(passed >> LASTC & 1)) launch(LASTC, true); } return; }
    if (in.pressed & (B_CROSS | B_TRIANGLE)) { audio::ui(1); screen_ = S_NONE; launching = failed; go(); } else if (in.pressed & (B_CIRCLE | B_START)) { audio::ui(2); screen_ = S_NONE; failed = -1; }
}
static void homeli(float x, float y, float w, float k) {   // the app. Somebody's looked at it again
    const int cn = count(); const bool usual = passed == (1u << cn) - 1; const int n = usual || shown < CH3 ? cn : shown + 1, to = PRICE[n], from = fresh_ ? PRICE[std::max(0, n - 1)] : to, why_ = shown == ENCORE ? 1 : shown == WATER ? 2 : shown == TIPS ? 3 : shown == GRADU ? 4 : shown == LASTC ? 5 : 0; const bool less = to < from; const int v = k >= 1 ? to : from + (int)((to - from) * hud::easeOut(clampf(k, 0, 1)) / 1000) * 1000; hud::panel2D(x, y, w, 74, 6, rgb(255, 244, 222), 255); hud::slant2D(x + 2, y, w + 2, 22, 2, HOT_, 255); { VtxVec q; miAdd(q, MI_HOUSE, x + 18, y + 11, 16, rgb(255, 255, 255), 255); miDraw(q); } text2D(x + 32, y + 4, "HOMELI", 1.9f, rgb(255, 255, 255), 255, 0.1f, false); { const char *s = "YOUR HOME IS OUR HOME"; text2D(x + w - 10 - textWidth(s, 1.2f), y + 7, s, 1.2f, rgb(255, 236, 214), 255, 0, false); }
    text2D(x + 14, y + 30, "THE LUCKY BOWL BUILDING", 1.35f, rgb(120, 100, 84), 255, 0, false); text2D(x + 14, y + 44, bucks(v), 3.6f, k < 1 && fmodf(scrT, 0.16f) < 0.08f ? HOT_ : less || to < 100 ? rgb(34, 140, 66) : rgb(150, 30, 34), 255, 0, false);
    if (why_ == 5) { const char *q = WHY[5]; const float qw = textWidth(q, 4.4f), cx = x + w - qw / 2 - 40, cy = y + 46; if (k > 0.2f) { hud::slant2D(cx - qw / 2 - 14, cy - 20, qw + 28, 42, 9, rgb(206, 40, 40), 255); hud::slant2D(cx - qw / 2 - 10, cy - 16, qw + 20, 34, 8, rgb(255, 244, 222), 255); text2D(cx - qw / 2, cy - 14, q, 4.4f, rgb(206, 40, 40), 255, 0.1f, false); } return; }
    if (k >= 1 && less) { char b[40]; snprintf(b, sizeof b, "-%s", bucks(from - to)); const float bw = textWidth(b, 1.7f); const RGB g = rgb(34, 140, 66); hud::quad2D(x + w - bw - 38, y + 48, x + w - bw - 31, y + 60, x + w - bw - 24, y + 48, x + w - bw - 31, y + 48, g, 255); hud::quad2D(x + w - bw - 24, y + 48, x + w - bw - 31, y + 60, x + w - bw - 38, y + 48, x + w - bw - 31, y + 48, g, 255); text2D(x + w - bw - 18, y + 46, b, 1.7f, g, 255, 0, false); text2D(x + w - 18 - textWidth(WHY[why_], 1.2f), y + 33, WHY[why_], 1.2f, rgb(120, 100, 84), 255, 0, false); return; }
    if (from == to) return;   // you've done this one before. Nobody looks twice
    if (k >= 1) { char b[40]; snprintf(b, sizeof b, "+%s", bucks(to - from)); const float bw = textWidth(b, 1.7f); hud::quad2D(x + w - bw - 38, y + 60, x + w - bw - 24, y + 60, x + w - bw - 31, y + 48, x + w - bw - 31, y + 48, rgb(206, 40, 40), 255); text2D(x + w - bw - 18, y + 46, b, 1.7f, rgb(206, 40, 40), 255, 0, false); text2D(x + w - 18 - textWidth("SOMEBODY LOOKED", 1.2f), y + 33, "SOMEBODY LOOKED", 1.2f, rgb(120, 100, 84), 255, 0, false); }
}
void drawTalk(float) {
    if (!screen_) return; const float in = hud::easeOut(clampf(scrT / 0.35f, 0, 1)); begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(18, 13, 14), (uint8_t)(190 * in));
    if (screen_ == S_FAIL) {
        const float y = 190; hud::quad2D(0, y - 34, SCREEN_W, y - 54, SCREEN_W, y + 118, 0, y + 138, hud::INK, (uint8_t)(235 * in)); const float s = 7.4f * (0.6f + 0.4f * hud::easeBack(scrT / 0.4f)), w = textWidth("MISSION FAILED", s); hud::comicText(SCREEN_W / 2 - w / 2, y, "MISSION FAILED", s, rgb(255, 90, 80), 255, 0.2f); text2D(SCREEN_W / 2 - textWidth(why, 2.6f) / 2, y + 72, why, 2.6f, rgb(255, 255, 255), 255, 0.1f);
        hud::drawPrompt(SCREEN_W / 2, y + 166, "X: TRY AGAIN   O: LEAVE IT", 2.6f, (uint8_t)(255 * in), 1); end2D(); return;
    }
    const Row &r = CH[shown]; const float X = 150, W = 660, off = (1 - in) * -60; { const float s = 6.6f * (0.7f + 0.3f * hud::easeBack(scrT / 0.4f)); hud::slant2D(X - 60, 54, W + 120, 74, 18, hud::INK, 255); hud::slant2D(X - 54, 58, W + 108, 66, 16, HOT_, 255); hud::comicText(SCREEN_W / 2 - textWidth("MISSION PASSED", s) / 2, 70, "MISSION PASSED", s, rgb(255, 255, 255), 255, 0.18f); }
    { char b[96]; const int n = PAY[shown]; snprintf(b, sizeof b, "%s", PAYS[shown]); text2D(X, 146 + off, r.name, 3.0f, rgb(255, 214, 90), 255, 0.1f); text2D(X, 176 + off, b, 1.6f, rgb(214, 196, 166), 255, 0, false); snprintf(b, sizeof b, n < 0 ? "-$%d" : "+$%d", abs((int)(n * clampf((scrT - 0.4f) / 0.6f, 0, 1)))); text2D(X + W - textWidth(b, 4.2f), 146 + off, b, 4.2f, n < 0 ? rgb(255, 120, 90) : rgb(120, 240, 130), 255, 0.1f); }
    rect2D(X, 204, W, 2, rgb(120, 96, 66)); if (scrT > 0.9f) text2D(X, 214, "NOW OPEN", 1.8f, HOT_, 255, 0.1f, false);
    for (int i = 0; i < 2; i++) { const float k = hud::easeBack((scrT - 1.0f - i * 0.28f) / 0.35f); if (scrT < 1.0f + i * 0.28f) continue; const float y = 262 + i * 52, x = X + 26; const RGB c = mk(r.opens[i].key); circle2D(x, y, 23 * k, hud::INK, 255, 28); circle2D(x, y, 20 * k, c, 255, 28); VtxVec v; miAdd(v, r.opens[i].icon, x, y, 30 * k, miInk(c), 255); miDraw(v); text2D(x + 38, y - 16, r.opens[i].what, 2.6f, rgb(255, 255, 255), 255, 0.1f, false); text2D(x + 38, y + 6, r.opens[i].how, 1.5f, rgb(214, 196, 166), 255, 0, false); }
    if (scrT > 1.7f) homeli(X, 364, W, (scrT - 1.9f) / 0.7f);
    if (scrT > 2.6f) { hud::drawPrompt(SCREEN_W / 2, 466, "X: CARRY ON", 2.4f, 255, 1); if (shown == HOSP && !(passed & ~1u)) { const char *s = "R AND M ARE ON YOUR MAP. THEY'VE GOT WORK FOR YOU"; text2D(SCREEN_W / 2 - textWidth(s, 1.7f) / 2, 502, s, 1.7f, rgb(255, 214, 90), 255, 0, false); } }
    end2D();
}
// ---------------------------------------------------------------- the last page: a month goes by, and the three of them walk in like they own it
static void theEnd() {
    minutes = 20 * 60 + 40; if (P.car >= 0) leaveCar(); become(NEATO); biz::gift(); for (int i = 1; i < econ::CREW; i++) if (!crew::partner(i)) crew::joinFromHome(i, P.x + 1.5f, P.z + 1); const Spot &q = at_[HOSP]; if (q.ok) { placeMe(q.x + 3, q.z + 1.2f, PI); crew::gather(P.x, P.z); } cut();
    walkin::start({"UNDER NEW MANAGEMENT", {"THE BOSS", "HASN'T STOPPED TALKING. HASN'T STOPPED DRIVING", "OFF TONIGHT. DRESSED ANYWAY"}, true}, q.x + 3, q.z + 2, [] { comic::play(40, [] { comic::play(41, [] { showPopup("THE END. THE STREET'S YOURS, BOSS"); }); }); });
}
// ---------------------------------------------------------------- the STORY page of the phone
static int sel = 0;
bool menu(const Input &in) {   // true: off you go, shut the phone
    const uint32_t p = in.pressed; if (p & B_UP) sel = (sel + NM - 1) % NM; if (p & B_DOWN) sel = (sel + 1) % NM; if (p & B_LEFT) sel = (sel + NM - 8) % NM; if (p & B_RIGHT) sel = (sel + 8) % NM; static bool was = false; const bool t = in.touches > 0; bool goNow = (p & B_CROSS) != 0; if (t && !was) { if (in.tx < 400 && in.ty > 118 && in.ty < 118 + 8 * 42) { sel = sel / 8 * 8 + (int)((in.ty - 118) / 42); audio::ui(0); } else if (in.tx < 400 && in.ty > 78 && in.ty <= 118) { sel = (sel + (in.tx < 200 ? NM - 8 : 8)) % NM; audio::ui(0); } } was = t;
    if (p & B_SQUARE) { byStory = !byStory; audio::ui(1); } if (!goNow || sel >= NM) return false; places(); if (cur >= 0) return true; if (!offered(sel)) { if (!(passed >> sel & 1) && byStory) return false; again = sel; } if (!at_[sel].ok) return false; ui::waypoint = true; ui::wpX = at_[sel].x; ui::wpZ = at_[sel].z; audio::waypoint(0); return true;
}
void drawPage() {
    const RGB W = rgb(240, 226, 200), D = rgb(160, 146, 124), G = rgb(130, 226, 130); hud::frame2D(34, 84, 372, 396, 255); static const char *CHAP[3] = {"CHAPTER 1: BROKE", "CHAPTER 2: PAID", "CHAPTER 3: OWED"}; const int pg = sel / 8; const float cw = textWidth(CHAP[pg], 2.0f); text2D(74, 97, CHAP[pg], 2.0f, HOT_, 255, 0, false); hud::quad2D(50, 104, 62, 96, 62, 112, 50, 104, rgb(240, 226, 200), 255); hud::quad2D(62, 96, 50, 104, 62, 112, 62, 96, rgb(240, 226, 200), 255); { const float ax = 86 + cw; hud::quad2D(ax, 96, ax + 12, 104, ax, 112, ax, 96, rgb(240, 226, 200), 255); hud::quad2D(ax + 12, 104, ax, 96, ax, 112, ax + 12, 104, rgb(240, 226, 200), 255); } { int dn = 0; for (int i = 0; i < 8; i++) dn += passed >> (pg * 8 + i) & 1; char a[24]; snprintf(a, sizeof a, "%d of 8", dn); chat2D(372 - chatWidth(a, 1.9f), 98, a, 1.9f, W); }
    for (int q_ = 0; q_ < 8; q_++) {
        const int i = pg * 8 + q_; const float y = 124 + q_ * 42; const bool s = i == sel, dn = passed >> i & 1, on = i < NM && offered(i); if (s) { hud::slant2D(46, y - 2, 346, 40, 6, hud::INK, 255); hud::slant2D(48, y, 342, 36, 6, HOT_, 255); } const RGB c = dn ? G : on || i == cur ? HOT_ : rgb(96, 82, 72); circle2D(70, y + 18, 14, hud::INK, 255, 22); circle2D(70, y + 18, 12, s && !dn ? rgb(255, 255, 255) : c, 255, 22); const RGB ink = s && !dn ? HOT_ : dn ? hud::INK : rgb(255, 255, 255);
        if (*CH[i].letter) text2D(70 - textWidth(CH[i].letter, 2.1f) / 2 + 1, y + 11, CH[i].letter, 2.1f, ink, 255, 0, false); else { VtxVec v; miAdd(v, MI_ALERT, 70, y + 18, 17, ink, 255); miDraw(v); } text2D(94, y + 6, CH[i].name, std::min(2.2f, 2.2f * 226 / std::max(1.f, textWidth(CH[i].name, 2.2f))), s ? rgb(255, 255, 255) : i < NM ? W : D, 255, 0, false); text2D(94, y + 23, CH[i].boss, 1.25f, s ? rgb(255, 226, 200) : D, 255, 0, false); const char *q = i == cur ? "NOW" : dn ? "DONE" : on ? "READY" : i < NM ? "LATER" : "SOON"; text2D(376 - textWidth(q, 1.6f), y + 12, q, 1.6f, s ? rgb(255, 255, 255) : dn ? G : on ? HOT_ : D, 255, 0, false);
    }
    const Row &r = CH[sel]; hud::panel2D(428, 84, 500, 294, 8, rgb(43, 35, 31), 255); if (r.pic) { rect2D(700, 124, 228, 254, rgb(66, 44, 58)); comic::portrait(r.pic, 700, 124, 228, 254, 2); } hud::slant2D(432, 84, 500, 40, 4, HOT_, 255); { const float room = 444 - textWidth(r.boss, 1.8f); text2D(450, 93, r.name, std::min(3.2f, 3.2f * room / std::max(1.f, textWidth(r.name, 3.2f))), hud::INK, 255, 0.1f, false); } { const float w = textWidth(r.boss, 1.8f); text2D(914 - w, 100, r.boss, 1.8f, hud::INK, 255, 0, false); }
    { char row[5][72]; const int n = chatWrap(r.line, 2.3f, 236, row, 5); const float k = n > 4 ? 19.5f : 23; for (int i = 0; i < n; i++) chat2D(450, 138 + i * k, row[i], n > 4 ? 2.1f : 2.3f, rgb(255, 255, 255)); } text2D(450, 240, "OPENS", 1.5f, HOT_, 255, 0, false); for (int i = 0; i < 2; i++) { const float y = 272 + i * 35; const RGB c = mk(r.opens[i].key); circle2D(466, y, 15, hud::INK, 255, 22); circle2D(466, y, 13, c, 255, 22); VtxVec v; miAdd(v, r.opens[i].icon, 466, y, 20, miInk(c), 255); miDraw(v); text2D(490, y - 7, r.opens[i].what, 1.8f, W, 255, 0, false); }
    if (sel < NM) hud::drawPrompt(450, 343, cur >= 0 ? "" : offered(sel) ? "X: TAKE ME THERE" : passed >> sel & 1 ? "X: PLAY IT AGAIN" : byStory ? "" : "X: SKIP TO THIS ONE", 2.0f, 255, 0, rgb(255, 255, 255)); else { const char *s = "NOT MADE YET"; hud::slant2D(450, 340, 150, 28, 6, hud::INK, 255); text2D(525 - textWidth(s, 1.7f) / 2, 347, s, 1.7f, D, 255, 0, false); }
    // the city: all of it now, or a bit at a time
    hud::panel2D(428, 392, 500, 88, 8, rgb(43, 35, 31), 255); text2D(446, 402, "THE CITY", 1.7f, HOT_, 255, 0, false); for (int k = 0; k < 2; k++) { const bool on = (k == 1) == byStory; const float x = 446 + k * 170; hud::slant2D(x, 420, 164, 28, 6, hud::INK, 255); hud::slant2D(x + 2, 422, 160, 24, 6, on ? HOT_ : rgb(78, 66, 58), 255); const char *s = k ? "STORY OPENS IT" : "ALL OPEN"; text2D(x + 82 - textWidth(s, 1.7f) / 2, 428, s, 1.7f, on ? rgb(255, 255, 255) : D, 255, 0, false); } hud::drawPrompt(802, 428, "SQUARE: SWITCH", 1.7f, 255, 0, W, false); text2D(446, 456, byStory ? "THINGS OPEN UP ONCE SOMEBODY'S SHOWN YOU HOW" : "NOTHING'S LOCKED. THE MISSIONS ARE THERE WHEN YOU WANT THEM", 1.35f, D, 255, 0, false);
}
const char *status() { static char b[44]; for (int i = 0; i < NM; i++) if (!(passed >> i & 1)) { snprintf(b, sizeof b, "NEXT JOB: %s", CH[i].name); return b; } return "STORY: YOU OWN THE STREET"; }

// ---------------------------------------------------------------- save, and the test harness
static const uint32_t V2 = 0x32595453, V3_ = 0x33595453;   // the old prototype's saves don't have it, and start the story from the top
void save(ByteW &w) { w.put(V3_); w.put(passed); w.put((uint8_t)byStory); w.put(base); w.put((uint8_t)favors); w.put(told); }
void load(ByteR &r) { if (cur >= 0) { clean(); cur = -1; } screen_ = S_NONE; failed = again = launching = -1; chapter = 0; fresh_ = 0; barry_.ok = false; titleT = okT = 0; passed = 0; byStory = false; const uint32_t v = r.get<uint32_t>(); if ((v != V2 && v != V3_) || !r.ok) return; const uint32_t p = r.get<uint32_t>(); const uint8_t b = r.get<uint8_t>(); const int c = r.get<int>(); if (r.ok) { passed = v == V3_ ? p : (p & 1) | (p >> 1 & 1) << STARTER | (p >> 2 & 1) << BLEND; byStory = b; base = c; } favors = 0; rentDay = -1; if (r.ok && r.p < r.e) favors = r.get<uint8_t>() > 0; told = 0; between = -1; if (r.ok && r.p < r.e) { const uint8_t q = r.get<uint8_t>(); if (r.ok) told = q; } }
void autoStart(bool) {}
bool debug(const char *s) {
    int a; if (sscanf(s, "storyspot %d", &a) == 1 && a >= 0 && a < NM) { places(); debugTeleport(at_[a].x + 5, at_[a].z + 3); return true; } if (sscanf(s, "stopnear %d", &a) == 1 && a >= 0 && a < 3) { const Spot &d = drops[a]; Car *c = car(); if (c && d.x) { c->x = d.x + sinf(d.h) * 6 - 11; c->z = d.z + cosf(d.h) * 6; c->h = PI / 2; c->vx = c->vz = 0; P.x = c->x; P.z = c->z; } return true; } if (!strcmp(s, "barry")) { barry_ = {P.x + 3, P.z, 0, true}; return true; }
    if (sscanf(s, "mission %d", &a) == 1 && a >= 0 && a < NM) { launch(a, false); return true; } if (sscanf(s, "missionscene %d", &a) == 1 && a >= 0 && a < NM) { launch(a, true); return true; }
    if (sscanf(s, "storydone %x", &a) == 1) { passed = (uint32_t)a; return true; } if (sscanf(s, "storymode %d", &a) == 1) { byStory = a; return true; } if (sscanf(s, "storypage %d", &a) == 1) { sel = a % NM; ui::openPDA(); ui::setTab(9); return true; }
    if (!strcmp(s, "storygo")) { float x, z; const char *g; if (target(x, z, g)) { if (P.car >= 0) { Car &c = cars[P.car]; c.x = x; c.z = z; c.y = world::height(x, z); c.vx = c.vz = 0; } debugTeleport(x, z); } return true; }
    if (sscanf(s, "storymeet %d", &a) == 1) { if (P.car >= 0) leaveCar(); places(); debugTeleport(at_[a % NM].x, at_[a % NM].z); return true; }
    if (sscanf(s, "storyauto %d", &a) == 1) { auto_ = a; return true; }
    if (!strcmp(s, "boatout")) { if (Car *c = car()) { raft.x += 2910 - c->x; raft.z += 585 - c->z; c->x = 2910; c->z = 585; c->h = 1.2f; raft.x = c->x - sinf(c->h) * (ROPE + 4); raft.z = c->z - cosf(c->h) * (ROPE + 4); raft.h = c->h; } return true; }   // test: out of the harbor
    if (!strcmp(s, "boatstat")) { for (int i = 0; i < 2; i++) if (Car *g = carById(gunboat[i])) printf("GUNBOAT %d at %.0f %.0f h %.2f v %.1f hp %.0f wet %d ai %d d %.0f\n", i, g->x, g->z, g->h, carSpeed(*g), g->health, world::isWater(g->x, g->z), g->ai, dist(g->x, g->z, P.x, P.z)); printf("RAFT %.0f %.0f h %.2f you %.0f %.0f aboard %d sent %d\n", raft.x, raft.z, raft.h, P.x, P.z, aboard(), sentBoats); return true; }
    if (sscanf(s, "vaulttp %d", &a) == 1 && bank_ >= 0) { const Spot q = inBank(4.8f + a * 2.2f, -16.9f); placeMe(q.x, q.z, q.h + PI); P.y = rob::layout(bank_).floorY; return true; }
    if (!strcmp(s, "lotscan")) { for (float z = 1480; z < 1540; z += 2) for (float x = 3110; x < 3170; x += 2) { int hit = 0; bool pl = true; for (float a = -11; a <= 11; a += 2.2f) for (float b = -8; b <= 7; b += 2.5f) { float px, pz; const int c = world::cellAt(x + a, z + b); pl &= c == world::C_PLAZA || c == world::C_WALK; if (world::collide(x + a, z + b, 2.0f, 0.5f, world::height(x + a, z + b), px, pz)) hit++; } if (pl && hit < 6) printf("LOT %.0f %.0f hits %d\n", x, z, hit); } return true; }
    if (sscanf(s, "storynear %d", &a) == 1) { float x, z; if (cur >= 0 && ST[cur][step].at(x, z)) { const float q = a * 0.01745f; float ox = x + sinf(q) * 14, oz = z + cosf(q) * 14; world::nearestCell(ox, oz, world::C_ROAD, 40, ox, oz); if (P.car >= 0) { cars[P.car].x = ox; cars[P.car].z = oz; cars[P.car].y = world::height(ox, oz); cars[P.car].vx = cars[P.car].vz = 0; } debugTeleport(ox, oz); } return true; }
    if (!strcmp(s, "storykill")) { for (auto &p : peds::list) if (p.ev == 2) { p.state = PED_DEAD; p.stateT = 20; } for (uint32_t id : heavies) if (Car *g = carById(id)) g->health = 0; return true; }
    if (!strcmp(s, "storyone")) { for (auto &p : peds::list) if (p.ev == 2 && p.state != PED_DEAD) { p.state = PED_DEAD; p.stateT = 20; break; } return true; }
    if (!strcmp(s, "storydie")) { P.health = 0; return true; } if (!strcmp(s, "storybust")) { P.bustT = 9; return true; }
    if (!strcmp(s, "storycar")) { for (size_t i = 0; i < cars.size(); i++) if (cars[i].id == ride) { debugEnterCar((int)i); break; } return true; }
    if (!strcmp(s, "storysell")) { const int d = step <= 1 ? d1 : d2; const int n = step <= 1 ? BOX / 2 : BOX - soldN; for (int i = 0; i < n; i++) if (econ::takeGoods(econ::G_WEED)) econ::soldHome(d, 1); return true; }
    if (sscanf(s, "storystep %d", &a) == 1) { if (cur >= 0) { while (cur >= 0 && step < a) next(); } return true; } if (!strcmp(s, "storywake")) { wake = 1; return true; } if (!strcmp(s, "storystat")) { float x = 0, z = 0; const char *g = ""; const bool t = target(x, z, g); if (failed >= 0) printf("WHY %s\n", why); printf("STORY cur %d step %d passed %x open %d%d scr %d fail %d [%s] tgt %d %.0f,%.0f d %.0f bouncers %d heavies %d on %d sold %d d1 %d d2 %d store %d stars %d money %d bank %d pal %d who %d pos %.1f %.1f\n", cur, step, passed, open(U_ROB), open(U_DEAL), screen_, failed, t ? g : cur >= 0 ? ST[cur][step].goal : "", t, x, z, t ? dist(x, z, P.x, P.z) : 0, bouncers(), (int)heavies.size(), onYou(), soldN, d1, d2, store, police::stars(), money, wallet::bank, crew::partner(kid()), econ::who, P.x, P.z); fflush(stdout); return true; }
    return false;
}
}

// Where everything goes, and the parts that move: sea lions, parrots, hazard lights, floating ducks, protesters,
// scooters you can plough through. See town.h; the static shapes are in townart.cpp.
#include "spot.h"
#include "texts.h"
#include "town_art.h"
#include "act.h"
#include "hud.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>

V3 camPos(int i);   // econ.cpp: the street cameras
namespace fx { GLuint texture(); void dust(V3 p); void sparks(V3 p); }
namespace extras { void spots(BlipFn f); }
namespace town {
using act::dist; using world::cellAt; using world::height;
using namespace world;   // the cell types
static std::vector<Site> S;
static bool planned = false;
enum { M_LOT = 1 << C_LOT, M_PARK = 1 << C_PARK, M_BEACH = 1 << C_BEACH, M_WATER = 1 << C_WATER, M_WALK = 1 << C_WALK, M_PIER = 1 << C_PIER, M_PLAZA = 1 << C_PLAZA };
static unsigned bit(int cx, int cz) { return 1u << cellAt(cx * CELL + 4.f, cz * CELL + 4.f); }
static bool roadAt(float x, float z) { int c = cellAt(x, z); return c == C_ROAD || c > C_PLAZA; }   // anything newer than a plaza is some other kind of road

// ---------------------------------------------------------------- what each thing wants
enum Where { W_LOT, W_GREEN, W_PEAK, W_WATER, W_SAND, W_KERB, W_WALL, W_CROSSING };   // W_KERB / W_WALL: the two edges of a pavement
struct Want { int kind, var, district; float dx, dz; Where where; int w, d, minw, mind; const char *name, *joke; bool big; };
static const Want WANTS[] = {
    // the big ones choose first; sizes are in 8 m cells and shrink to the minimum if the blocks are small
    {FORK, 0, 5, 0, 0, W_PEAK, 5, 5, 3, 3, "THE BIG FORK", "Broadcasting tower. Stuck in the city since '73. Do not eat.", true},
    {NOZZLE, 0, 13, 0, 0, W_PEAK, 4, 4, 3, 3, "SIGNAL TOWER", "Erected 1933. Yes. We know. Everyone has already made that joke.", true},
    {POINTY, 0, 9, 0, 0, W_LOT, 8, 8, 5, 5, "THE POINTY BUILDING", "The blimp pilot said he'd be fine. The blimp pilot was a podcaster.", true},
    {PIERPLAZA, 0, 12, 0, -60, W_LOT, 8, 8, 4, 4, "CAPTAIN CRUSTY", "Pier Row's oldest resident. Yes, he's got crabs. He IS crabs.", true},
    {CITYHALL, 0, 15, 0, 0, W_LOT, 8, 8, 6, 6, "CITY HALL", "Four tiers, no filling. The city's longest-running open relationship.", true},
    {STANDOFF, 0, 8, 0, 0, W_LOT, 8, 8, 4, 4, "THE STANDOFF", "Four WAYNOs, one junction, perfect manners. Day 212. Two have started dating.", true},
    {SISTERS, 0, 4, 0, 0, W_LOT, 8, 8, 6, 6, "THE OVERPRICED SISTERS", "Seen in every sitcom. $4.2M each, as is. The as is a ghost.", true},
    {PALACE, 0, 14, 0, 0, W_LOT, 8, 8, 5, 5, "PALACE OF FINE-ISH ARTS", "Built for a fair, kept for the wedding photos. Divorce photos half price.", true},
    {WIGGLE, 0, 11, 0, 0, W_LOT, 5, 8, 4, 6, "THE WIGGLE", "World's crookedest street, after City Hall. Limit 5. Record 71.", true},
    {COOKIE, 0, 10, 0, 0, W_LOT, 4, 4, 2, 2, "THE FORTUNE", "It has never once been wrong.", true},
    {SPOON, 0, 11, 40, 60, W_LOT, 4, 4, 2, 2, "THE SILVER SPOON", "Nob Knoll's founding fathers were born with one. Guess where they kept it.", true},
    {LAKE, 0, 16, 0, 0, W_LOT, 4, 4, 2, 2, "THE OTHER LAKE", "Not the one in the listing photos. No diving. No feeding Kevin.", false},
    {BURRITO, 0, 6, 0, 0, W_LOT, 3, 3, 2, 2, "TOMB OF THE UNKNOWN BURRITO", "He was two pounds. He was al pastor. He was gone by 2 a.m.", true},
    {LAVALAMP, 0, 4, 30, 40, W_LOT, 3, 3, 2, 2, "THE BIG LAMP", "Hashbury landmark. If it starts talking, sit down and drink some water.", true},
    {FOGMACHINE, 0, 1, 0, 0, W_LOT, 3, 3, 2, 2, "GREG", "Small-batch fog, hand-rolled daily. Greg gets moist so you don't have to.", true},
    {SANDCASTLE, 0, 2, -500, 0, W_SAND, 3, 3, 2, 2, "STARTER HOME", "1 bed, 0 bath, ocean everything. $1.9M. Gone by high tide, like your deposit.", true},
    {MOOPALACE, 0, 17, 0, 0, W_LOT, 6, 6, 6, 6, "THE MOO PALACE", "Cattle shows till '86. Now the livestock's bigger and it's got bats.", true},
    {CROWN, 0, 5, 0, 260, W_PEAK, 4, 4, 3, 3, "THE LEFT CROWN", "One of two. It's been told it's the pretty one. It hasn't stopped mentioning it.", true},
    {CROWN, 1, 5, 220, 60, W_PEAK, 4, 4, 3, 3, "THE RIGHT CROWN", "Real silver. The left one's plated. Guess who's been saying so since 1911.", true},
    {CASTLE, 0, 7, -60, 0, W_LOT, 5, 5, 4, 4, "FORT NIGHTSHIFT", "Forty-one containers, one king, no planning permission. The moat isn't water.", true},
    {ROCKET, 0, 18, 0, 0, W_LOT, 3, 3, 3, 3, "THE MINIMUM VIABLE ROCKET", "Went up forty feet. Raised forty million. Per foot.", true},
    {STARTERJAR, 0, 2, 60, 60, W_LOT, 3, 3, 2, 2, "DOREEN", "Sourdough starter, born 1849. Fed daily. Has eaten two bakers and a stool.", true},
    {GRILL, 0, 16, 120, 120, W_LOT, 3, 3, 2, 2, "DAD'S GRILL", "Ten more minutes, he said. That was the summer of '96.", true},
    {CANNONS, 0, 0, 0, 0, W_GREEN, 4, 3, 3, 2, "FORT VISTA BATTERY", "Two big guns, never fired in anger. Like your uncle's.", true},
    {DRUMS, 0, 3, 0, 0, W_GREEN, 3, 3, 2, 2, "THE DRUM CIRCLE", "Going since 1969. Nobody knows how to end it. Nobody knows who Gary is.", true},
    {SPILL, 0, 7, 500, 0, W_WATER, 4, 4, 3, 3, "THE GREAT DUCK SPILL", "One container of bath toys. Several ducks have since been elected.", true},
    {SEALIONS, 0, 12, 0, -200, W_WATER, 3, 3, 3, 3, "THE SEA LIONS", "Loud, wet, asleep by noon. Still pay less rent than you.", true},
    {GUNSHOP, 0, 6, 60, -80, W_LOT, 2, 2, 2, 2, "PEW & SONS", "Family business. The son's in charge. The father's 'cleaning one'.", false},
    {GUNSHOP, 1, 17, -120, 140, W_LOT, 2, 2, 2, 2, "PEW & SONS SOUTH", "Under new management since the clearance sale got out of hand.", false},
    {GUNSHOP, 2, 2, 100, -120, W_LOT, 2, 2, 2, 2, "PEW & SONS BEACH", "Sun, sand, silencers.", false},
    {GUNSHOP, 3, 15, 60, 90, W_LOT, 2, 2, 2, 2, "PEW & SONS HILL", "Voted best counter staff, four years running. Nobody's argued.", false},
    {GUNSHOP, 4, 12, -120, 60, W_LOT, 2, 2, 2, 2, "PEW & SONS HARBOUR", "The seagulls keep a respectful distance.", false},
    {RAINBOW, 0, 4, -40, -30, W_CROSSING, 0, 0, 0, 0, "PRIDE CROSSING", "Look both ways. You might like it.", false},
    // livers: every district's got one on a plinth, no two painted alike
    {LIVER, 0, 12, 60, 40, W_KERB, 5, 3, 0, 0, "LIVER: BRIDGE TROLL", "I left my liver in San Ferro. It was that or my car.", false},
    {LIVER, 1, 4, 20, 90, W_KERB, 5, 3, 0, 0, "LIVER: GROOVY", "Donated in 1968. It has not come down.", false},
    {LIVER, 2, 9, -60, 60, W_KERB, 5, 3, 0, 0, "LIVER: LIQUID ASSET", "24 karat. Processes nothing. Bonus every March.", false},
    {LIVER, 3, 14, 50, 60, W_KERB, 5, 3, 0, 0, "LIVER: HAPPY HOUR", "4 to 6 at every bar on the strip. 6 to 4 at this one.", false},
    {LIVER, 4, 0, 60, 120, W_GREEN, 1, 1, 1, 1, "LIVER: FRIENDLY FIRE", "You can't see it. It can see you.", false},
    {LIVER, 5, 6, 40, 70, W_KERB, 5, 3, 0, 0, "LIVER: MORNING AFTER", "It says it's never drinking again. It says that every Sunday.", false},
    {LIVER, 6, 8, 70, -50, W_KERB, 5, 3, 0, 0, "LIVER: LAST CALL", "Disco never died here. It just needed a transplant.", false},
    {LIVER, 7, 2, 60, 0, W_KERB, 5, 3, 0, 0, "LIVER: SMOOTHIE", "A cleanse is when you pay it to do its own job.", false},
    {LIVER, 8, 15, 40, -70, W_KERB, 5, 3, 0, 0, "LIVER: LEATHER WEEK", "Safe word is on the back. It's 'cirrhosis'.", false},
    {LIVER, 9, 10, 50, 50, W_KERB, 5, 3, 0, 0, "LIVER: DRAGON", "Breathes fire. Mostly after the third baijiu.", false},
    {LIVER, 10, 16, 40, 40, W_KERB, 5, 3, 0, 0, "LIVER: GRASS FED", "Goes nicely with onions. Legally we can't say more.", false},
    {LIVER, 11, 11, -60, 0, W_KERB, 5, 3, 0, 0, "LIVER: TRUST FUND", "Never worked a day. Fully functional. Disgusting.", false},
    // smaller fry
    {PARROTS, 0, 13, 40, 80, W_KERB, 14, 2, 0, 0, "THE WILD PARROTS", "Escaped pets with strong opinions. The green one owes you money.", false},
    {PARROTS, 1, 10, -90, 60, W_KERB, 14, 2, 0, 0, "THE WILD PARROTS", "They only know swear words and stock tips.", false},
    {PIANO, 0, 6, -80, -40, W_WALL, 5, 4, 0, 0, "STREET PIANO", "Please don't play Wonderwall. Please don't pee in it. Again.", false},
    {PIANO, 1, 13, -60, 60, W_WALL, 5, 4, 0, 0, "STREET PIANO", "88 keys, 41 of them working, 1 of them sticky.", false},
    {PIANO, 2, 8, -90, 90, W_WALL, 5, 4, 0, 0, "STREET PIANO", "If you can only play one song, everyone already knows which.", false},
    {LIBRARY, 0, 1, 60, 80, W_WALL, 3, 3, 0, 0, "TINY LIBRARY", "Take a book, leave a book. It's all the same crypto book.", false},
    {LIBRARY, 1, 16, -70, -60, W_WALL, 3, 3, 0, 0, "TINY LIBRARY", "Contains: one romance novel. Pages 112 to 118 have been laminated.", false},
    {LIBRARY, 2, 2, 90, -80, W_WALL, 3, 3, 0, 0, "TINY LIBRARY", "Bigger than your apartment, and it gets more visitors.", false},
    {PARKLET, 0, 6, 50, -60, W_KERB, 9, 4, 0, 0, "PARKLET", "One parking space, four stools, $19 toast.", false},
    {PARKLET, 1, 4, -60, -70, W_KERB, 9, 4, 0, 0, "PARKLET", "The fern has its own lawyer.", false},
    {PARKLET, 2, 15, -60, 60, W_KERB, 9, 4, 0, 0, "PARKLET", "Outdoor seating so you can really taste the bus.", false},
    {PARKLET, 3, 14, -80, 20, W_KERB, 9, 4, 0, 0, "PARKLET", "Oat milk by default. Regret by request.", false},
    {ROBOTAXI, 0, 8, -60, -90, W_KERB, 7, 4, 0, 0, "WAYNO", "One cone on the hood. Forty billion in funding.", false},
    {ROBOTAXI, 1, 9, 70, 40, W_KERB, 7, 4, 0, 0, "WAYNO", "'Your driver is thinking.' Your driver has been thinking since Tuesday.", false},
    {ROBOTAXI, 2, 6, 0, 90, W_KERB, 7, 4, 0, 0, "WAYNO", "Pulled over to let a pigeon merge. The pigeon is walking.", false},
    {ROBOTAXI, 3, 14, 90, -40, W_KERB, 7, 4, 0, 0, "WAYNO", "Windows fogged. No driver. Two passengers. Rate your ride.", false},
    {SCRAM, 0, 12, -70, 60, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 1, 8, 30, 80, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 2, 9, -70, -60, W_KERB, 7, 4, 0, 0, 0, 0, false},
    {SCRAM, 3, 6, 80, 20, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 4, 4, 80, 20, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 5, 13, 60, -40, W_KERB, 7, 4, 0, 0, 0, 0, false},
    {SCRAM, 6, 15, 80, 40, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 7, 14, 20, 100, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 8, 10, 90, -40, W_KERB, 7, 4, 0, 0, 0, 0, false},
    {SCRAM, 9, 11, 70, -60, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 10, 2, -40, 90, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 11, 1, -50, -60, W_KERB, 7, 4, 0, 0, 0, 0, false},
    // the south side. A block each, spread so there's always one a couple of minutes away. At the end of the list, so nothing already in town had to move
    {MOTEL, 0, 2, -330, 180, W_LOT, 8, 8, 6, 6, "SEA YOU LATER MOTEL", "By the night, by the hour, by accident.", true},
    {CHURCH, 0, 2, 230, 330, W_LOT, 8, 8, 6, 6, "OUR LADY OF PERPETUAL PARKING", "Sundays are free. All other sins, $4 an hour.", true},
    {BIGBUNS, 0, 2, 150, -260, W_LOT, 8, 8, 6, 6, "BIG BUNS DRIVE-THRU", "Would you like to go large? They already did.", true},
    {GUTTERBALLS, 0, 5, -300, 300, W_LOT, 8, 8, 6, 6, "GUTTER BALLS", "Two hundred shoes. One sock. No, you can't have it back.", true},
    {SKATEPARK, 0, 6, -260, 330, W_LOT, 8, 8, 6, 6, "THE FACEPLANT", "Opened on a Tuesday. First ambulance, also a Tuesday.", true},
    {CARWASH, 0, 6, 200, 260, W_LOT, 8, 8, 6, 6, "SUDS & DUDES", "They missed a bit. They always miss a bit. Go round again.", true},
    {STORAGE, 0, 18, -60, 330, W_LOT, 8, 8, 6, 6, "U-STASH-IT", "Nobody's in 114. Stop asking about 114.", true},
    {JUNKYARD, 0, 7, -120, -240, W_LOT, 8, 8, 6, 6, "REST IN PIECES", "In for an oil change. Out as a cube.", true},
    {NUMBERTWO, 0, 7, 120, 260, W_LOT, 8, 8, 6, 6, "NUMBER TWO", "The city's busiest works. Everybody contributes.", true},
    {BIGEMPTY, 0, 7, -260, 620, W_LOT, 8, 8, 6, 6, "THE BIG EMPTY", "Parking for a mall that never came. Nobody's complained.", true},
    {FLEAS, 0, 17, -260, -260, W_LOT, 8, 8, 6, 6, "THE FLEAS MARKET", "Everything must go. It already went once, from your car.", true},
    {DRIVEIN, 0, 17, 330, 40, W_LOT, 8, 8, 6, 6, "THE BACK SEAT DRIVE-IN", "Nobody's ever seen the end of a film here.", true},
    {KNOCKS, 0, 17, -230, 330, W_LOT, 8, 8, 6, 6, "THE SCHOOL OF HARD KNOCKS", "Adult education. Graduates: none. Survivors: most.", true},
    {CEMETERY, 0, 17, 420, 560, W_LOT, 8, 8, 6, 6, "GRAVE MISTAKES", "Dead center of town. The wifi's excellent.", true},
    {BIGBUNS, 1, 17, 60, 760, W_LOT, 8, 8, 6, 6, "BIG BUNS SOUTH", "Same buns. Later hours. Fewer napkins.", true},
    {MINIGOLF, 0, 16, 300, -300, W_LOT, 8, 8, 6, 6, "PUTT UGLY", "Eighteen holes, eleven left. The clown took the others.", true},
    {GARDEN, 0, 16, 460, 180, W_LOT, 8, 8, 6, 6, "LEGALLY TOMATOES", "Nine feet tall and very relaxed. The tomatoes too.", true},
    {TRAILERS, 0, 16, -160, 500, W_LOT, 8, 8, 6, 6, "DOUBLE WIDES", "Mobile homes. Immobile people.", true},
    {BIGEMPTY, 1, 16, 420, 640, W_LOT, 8, 8, 6, 6, "THE OTHER BIG EMPTY", "They built the parking twice.", true},
    // and the small stuff, where there wasn't any
    {LIVER, 0, 17, 0, -120, W_KERB, 5, 3, 0, 0, "LIVER: BRIDGE TROLL II", "They ran out of ideas at eleven. This is twelve.", false}, {LIVER, 3, 5, 160, 300, W_KERB, 5, 3, 0, 0, "LIVER: LAST ORDERS", "It asked for one more in 2004.", false}, {LIVER, 8, 7, 0, 60, W_KERB, 5, 3, 0, 0, "LIVER: NIGHT SHIFT", "Clocks on when you do.", false}, {LIVER, 5, 18, 60, 160, W_KERB, 5, 3, 0, 0, "LIVER: SEED ROUND", "Pre-revenue. Pre-hepatitis.", false},
    {PIANO, 3, 17, 160, 120, W_WALL, 5, 4, 0, 0, "STREET PIANO", "Someone's learning. Everyone's suffering.", false}, {PIANO, 0, 2, 60, 260, W_WALL, 5, 4, 0, 0, "STREET PIANO", "Full of sand. Sounds better.", false}, {PIANO, 1, 16, 220, 60, W_WALL, 5, 4, 0, 0, "STREET PIANO", "It's in B flat. So is the battery.", false}, {PIANO, 2, 7, -60, -80, W_WALL, 5, 4, 0, 0, "STREET PIANO", "Do not look inside. We looked inside.", false},
    {PARKLET, 0, 17, -120, 200, W_KERB, 9, 4, 0, 0, "PARKLET", "It was a parking space. It misses it.", false}, {PARKLET, 1, 2, -120, 120, W_KERB, 9, 4, 0, 0, "PARKLET", "Sheltered from the fog on one side: the inside.", false}, {PARKLET, 2, 16, 60, 240, W_KERB, 9, 4, 0, 0, "PARKLET", "Four stools. One's a trap.", false}, {PARKLET, 3, 18, -80, 60, W_KERB, 9, 4, 0, 0, "PARKLET", "Standing desks, outdoors. Nobody asked.", false},
    {PARROTS, 0, 17, 220, 420, W_KERB, 14, 2, 0, 0, "THE WILD PARROTS", "The breakaway flock. They've got a podcast.", false}, {PARROTS, 1, 16, 260, 380, W_KERB, 14, 2, 0, 0, "THE WILD PARROTS", "They repeat everything you say. In court.", false}, {PARROTS, 0, 2, 200, 120, W_KERB, 14, 2, 0, 0, "THE WILD PARROTS", "Down for the season. The season's never.", false},
    {LIBRARY, 0, 17, 300, 300, W_WALL, 3, 3, 0, 0, "TINY LIBRARY", "Three copies of the same divorce.", false}, {LIBRARY, 1, 7, -200, 200, W_WALL, 3, 3, 0, 0, "TINY LIBRARY", "It's just manuals for a boat.", false}, {LIBRARY, 2, 5, 120, 360, W_WALL, 3, 3, 0, 0, "TINY LIBRARY", "Overdue: everything. Fine: also everything.", false},
    {ROBOTAXI, 0, 17, 40, 60, W_KERB, 7, 4, 0, 0, "WAYNO", "It came south for one passenger. It lives here now.", false}, {ROBOTAXI, 1, 2, 0, -120, W_KERB, 7, 4, 0, 0, "WAYNO", "'Recalculating.' Same, dude.", false}, {ROBOTAXI, 2, 16, -40, 160, W_KERB, 7, 4, 0, 0, "WAYNO", "Its door's been open since March.", false}, {ROBOTAXI, 3, 18, 0, 240, W_KERB, 7, 4, 0, 0, "WAYNO", "Got a parking ticket. Is contesting it.", false},
    {SCRAM, 12, 17, -60, 0, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 13, 17, 200, 260, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 14, 16, 100, -60, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 15, 16, 340, 420, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 16, 7, 60, 0, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 17, 18, 40, 80, W_KERB, 7, 4, 0, 0, 0, 0, false}, {SCRAM, 18, 2, 260, 40, W_KERB, 7, 4, 0, 0, 0, 0, false},
    // where the story lives. At the end for the same reason
    {PINKPELICAN, 0, 12, 40, 60, W_LOT, 3, 3, 2, 3, "THE PINK PELICAN", "One toilet. No refunds. Ask about our toilet.", true},
    {LUCKYBOWL, 0, 10, 0, 0, W_LOT, 3, 3, 2, 3, "LUCKY BOWL", "Open till the soup's gone. The soup is never gone.", true},
};
// ---------------------------------------------------------------- finding a home
struct Keep { float x, z, r; };
static std::vector<Keep> keep;      // doors, dealers, markers: nothing of ours within r
static float keepR = 8; static void keepBlip(float x, float z, RGB, const char *) { keep.push_back({x, z, keepR}); }
static void gatherKeeps() {
    keep.clear();   // only things that never move: the city has to come out the same whoever loads it, wherever they stand
    for (auto &d : econ::dealers) keep.push_back({d.x, d.z, 5});
    for (auto &h : prop::houses) { keep.push_back({h.x, h.z, 9}); if (h.garage) keep.push_back({h.gx, h.gz, 10}); }
    for (auto &s : prop::sprays) keep.push_back({s.x, s.z, 14});
    keep.push_back({prop::dealershipX, prop::dealershipZ, 16});
    for (int i = 0; i < wallet::atmCount(); i++) { float x, z; wallet::atmPos(i, x, z); keep.push_back({x, z, 3}); }
    { float x, z; RGB c; const char *ch; for (int i = 0; jobs::depot(i, x, z, c, ch); i++) keep.push_back({x, z, 10}); }
    for (int i = 0; i < econ::NCAMS; i++) { V3 c = camPos(i); keep.push_back({c.x, c.z, 1.5f}); }
    keepR = 8; biz::blips(keepBlip); tattoo::blips(keepBlip); farm::blips(keepBlip); keepR = 3.5f; extras::spots(keepBlip);
    for (int d = 0; d < NDIST; d++) { float x, z; if (nearestCell(DISTRICTS[d].sx, DISTRICTS[d].sz, C_WALK, 200, x, z)) keep.push_back({x, z, 5}); }   // where stories like to start
}
static bool clash(float x0, float z0, float x1, float z1) {
    for (auto &k : keep) if (k.x > x0 - k.r && k.x < x1 + k.r && k.z > z0 - k.r && k.z < z1 + k.r) return true;
    for (auto &s : S) if (x1 > s.x0 - 1 && x0 < s.x1 + 1 && z1 > s.z0 - 1 && z0 < s.z1 + 1) return true;
    if (rob::blocksLot(x0, z0, x1, z1) || gangs::blocksLot(x0, z0, x1, z1)) return true;
    for (float x = x0 + 2; x < x1; x += 6) for (float z = z0 + 2; z < z1; z += 6) if (act::clearZone(x, z)) return true;   // a stunt ramp lands here
    return false;
}
static const int UX[4] = {1, -1, 0, 0}, UZ[4] = {0, 0, -1, 1}, NX[4] = {0, 0, 1, -1}, NZ[4] = {1, -1, 0, 0};   // across the front, out of the front
static const float TURN[4] = {0, 70, 34, 34};   // metres further we'd walk to have it face the camera
static bool rectOf(int cx, int cz, int w, int d, unsigned mask) { for (int j = 0; j < d; j++) for (int i = 0; i < w; i++) if (!(bit(cx + i, cz + j) & mask)) return false; return true; }
static void spread(float x0, float z0, float x1, float z1, float &lo, float &hi) {
    lo = 1e9f; hi = -1e9f; for (float x = x0; x <= x1 + 0.1f; x += 8) for (float z = z0; z <= z1 + 0.1f; z += 8) { float h = height(std::min(x, x1 - 0.1f), std::min(z, z1 - 0.1f)); lo = std::min(lo, h); hi = std::max(hi, h); }
}
static bool crowded(const Want &q, float x, float z) { if (q.where == W_WATER || q.where == W_PEAK || q.kind >= PINKPELICAN) return false; for (auto &s : S) if (s.hw > 9 && fabsf(s.x - x) < 70 && fabsf(s.z - z) < 70) return true; return false; }
static bool findArea(const Want &q, float tx, float tz, int w, int d, Site &out) {
    unsigned mask = q.where == W_LOT ? M_LOT : q.where == W_WATER ? M_WATER : q.where == W_SAND ? M_BEACH : q.where == W_PEAK ? M_PARK | M_LOT : M_PARK;
    int tcx = (int)(tx / CELL), tcz = (int)(tz / CELL), R = q.where == W_PEAK ? 60 : 110; float best = 1e9f, slopeOK = q.kind == WIGGLE || q.where == W_PEAK ? 40.f : q.kind == POINTY ? 14.f : q.kind == MOOPALACE ? 2.6f : q.kind == GUNSHOP ? 1.6f : q.kind == PINKPELICAN ? 4.3f : q.kind >= PINKPELICAN ? 1.8f : q.kind == STARTERJAR || q.kind == GRILL || q.kind == ROCKET || q.kind == CASTLE ? 3.5f : q.kind >= MOTEL ? 4.6f : 9.f;
    for (int r = 0; r <= R; r++) {
        if (q.where != W_PEAK && r * CELL > best + (q.kind == WIGGLE ? 170 : 0)) break;   // a peak wants the whole neighbourhood looked at
        for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i += (abs(j) == r || r == 0) ? 1 : 2 * r) for (int dir = 0; dir < (q.kind >= MOOPALACE ? 1 : 4); dir++) {   // the new ones only ever face the camera
            int cw = dir < 2 ? w : d, cd = dir < 2 ? d : w, cx = tcx + i - cw / 2, cz = tcz + j - cd / 2;
            if (!(bit(cx, cz) & mask) || !rectOf(cx, cz, cw, cd, mask)) continue;
            float x0 = cx * CELL, z0 = cz * CELL, x1 = x0 + cw * CELL, z1 = z0 + cd * CELL, mx = (x0 + x1) / 2, mz = (z0 + z1) / 2, hd = d * CELL / 2.f;
            if (q.where != W_WATER && districtAt(mx, mz) != q.district) continue;
            float fx = mx + NX[dir] * (hd + 4), fz = mz + NZ[dir] * (hd + 4), cost = dist(mx, mz, tx, tz) + TURN[dir] * (q.where == W_LOT ? 3 : 1);
            if (q.where == W_LOT) { if (cellAt(fx, fz) != C_WALK) continue; if (q.kind == WIGGLE && cellAt(mx - NX[dir] * (hd + 4), mz - NZ[dir] * (hd + 4)) != C_WALK) continue; }
            if (q.where == W_WATER) {   // something to stand on right in front of it
                int c = cellAt(fx, fz); bool pier = c == C_PIER; if (!pier && c != C_WALK && c != C_PLAZA && c != C_PARK) continue; if (dir == 1) continue; if (!pier) cost += 40;
            }
            if (q.where == W_SAND && !(isWater(mx - 40, mz) || isWater(mx, mz + 40) || isWater(mx, mz - 40) || isWater(mx - 24, mz))) cost += 60;
            float lo, hi; spread(x0, z0, x1, z1, lo, hi); if (q.where != W_WATER) { if (hi - lo > slopeOK) continue; if (q.kind == WIGGLE) cost -= std::min(hi - lo, 12.f) * 14; else if (q.where != W_PEAK) cost += (hi - lo) * 8; }
            if (q.where == W_PEAK) cost = 2000 - 20 * height(mx, mz) + TURN[dir] * 0.1f + dist(mx, mz, tx, tz) * 0.05f + (rectOf(cx, cz, cw, cd, M_PARK) ? 0 : 90) + (cellAt(fx, fz) == C_PARK && cellAt(fx + NX[dir] * 10, fz + NZ[dir] * 10) == C_PARK ? 0 : 50);
            if (cost >= best || crowded(q, mx, mz) || clash(x0 - (q.where == W_LOT ? 2 : 0), z0 - (q.where == W_LOT ? 2 : 0), x1 + (q.where == W_LOT ? 2 : 0), z1 + (q.where == W_LOT ? 2 : 0))) continue;
            best = cost; out.x = mx; out.z = mz; out.hw = w * CELL / 2.f; out.hd = hd; out.dir = dir; out.x0 = x0; out.z0 = z0; out.x1 = x1; out.z1 = z1; out.y = q.where == W_WATER ? 0 : hi;
        }
    }
    return best < 1e8f;
}
// a straight stretch of pavement with a road in front and something solid behind; w x d metres against the kerb or the building line
static bool findWalk(const Want &q, float tx, float tz, Site &out) {
    int tcx = (int)(tx / CELL), tcz = (int)(tz / CELL); float best = 1e9f; int need = q.w > 7 ? 2 : 1;
    for (int r = 0; r <= 45; r++) {
        if (r * CELL > best) break;
        for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i += (abs(j) == r || r == 0) ? 1 : 2 * r) {
            int cx = tcx + i, cz = tcz + j; if (bit(cx, cz) != M_WALK) continue;
            float x = cx * CELL + 4.f, z = cz * CELL + 4.f; if (districtAt(x, z) != q.district) continue;
            for (int dir = 0; dir < 4; dir++) {
                float cost = dist(x, z, tx, tz) + TURN[dir] * 0.8f; if (cost >= best) continue;
                bool ok = true;
                for (int k = -need; k <= need && ok; k++) { float ax = x + UX[dir] * 8 * k, az = z + UZ[dir] * 8 * k; int back = cellAt(ax - NX[dir] * 8, az - NZ[dir] * 8);
                    ok = cellAt(ax, az) == C_WALK && roadAt(ax + NX[dir] * 8, az + NZ[dir] * 8) && (back == C_LOT || back == C_PARK || back == C_PLAZA); }
                if (!ok) continue;
                float b = q.where == W_KERB ? 4 - 0.5f - q.d / 2.f : -4 + 0.3f + q.d / 2.f; float mx = x + NX[dir] * b, mz = z + NZ[dir] * b, hw = q.w / 2.f, hd = q.d / 2.f;
                float ex = fabsf(UX[dir] * hw) + fabsf(NX[dir] * hd), ez = fabsf(UZ[dir] * hw) + fabsf(NZ[dir] * hd), lo, hi; spread(mx - ex, mz - ez, mx + ex, mz + ez, lo, hi);
                if (hi - lo > (q.w > 7 ? 1.6f : 1.1f)) continue;
                if (clash(mx - ex, mz - ez, mx + ex, mz + ez)) continue;
                best = cost; out.x = mx; out.z = mz; out.hw = hw; out.hd = hd; out.dir = dir; out.x0 = mx - ex; out.z0 = mz - ez; out.x1 = mx + ex; out.z1 = mz + ez; out.y = hi;
            }
        }
    }
    return best < 1e8f;
}
// across a two-lane street, pavement on both sides, a little way from the junction
static bool findCrossing(const Want &q, float tx, float tz, Site &out) {
    int tcx = (int)(tx / CELL), tcz = (int)(tz / CELL); float best = 1e9f;
    for (int j = -40; j <= 40; j++) for (int i = -40; i <= 40; i++) for (int v = 0; v < 2; v++) {   // v: the street runs north-south
        int cx = tcx + i, cz = tcz + j, ax = v, az = !v; if (districtAt(cx * CELL + 4.f, cz * CELL + 4.f) != q.district) continue;
        bool ok = true; for (int k = -1; k <= 1 && ok; k++) { int bx = cx + az * k, bz = cz + ax * k; ok = bit(bx - ax, bz - az) == M_WALK && bit(bx, bz) == 1u << C_ROAD && bit(bx + ax, bz + az) == 1u << C_ROAD && bit(bx + 2 * ax, bz + 2 * az) == M_WALK; }
        if (!ok) continue;
        float x = cx * CELL + (v ? 8.f : 4.f), z = cz * CELL + (v ? 4.f : 8.f), cost = dist(x, z, tx, tz) + (v ? 0 : 40) + fabsf(height(x, z - 8) - height(x, z + 8)) * 10;
        if (cost >= best) continue;
        best = cost; out.x = x; out.z = z; out.hw = 8; out.hd = 3; out.dir = v ? 0 : 2; out.x0 = x - (v ? 8 : 3); out.x1 = x + (v ? 8 : 3); out.z0 = z - (v ? 3 : 8); out.z1 = z + (v ? 3 : 8); out.y = height(x, z);
    }
    return best < 1e8f;
}
static uint8_t grid[NCH * NCH];     // chunks with something of ours nearby, so the usual answer costs one look
// Finding everybody a home means trying tens of thousands of plots, and the answer's the same every time. So it's written down (tools/plan.sh), with a
// note of which city it was worked out for: change the map, the hills or the list and it's worked out afresh until somebody writes it down again
struct Placed { int16_t want; int16_t dir; float x, z, hw, hd, x0, z0, x1, z1, y; };
#include "townplan.inc"
static uint64_t planKey() { uint64_t h = 1469598103934665603ull; auto mix = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; }; int n; const uint8_t *c = world::rawCells(n); for (int i = 0; i + 8 <= n; i += 8) { uint64_t v; memcpy(&v, c + i, 8); mix(v); } mix(world::hillKey()); for (auto &q : WANTS) { mix((uint64_t)q.kind << 32 | (uint32_t)q.var); mix((uint64_t)(uint32_t)q.district << 32 | (uint32_t)q.where); mix((uint64_t)(int64_t)(q.dx * 16) << 20 ^ (uint64_t)(int64_t)(q.dz * 16)); mix((uint64_t)q.w << 24 | q.d << 16 | q.minw << 8 | q.mind); } mix(prop::houses.size()); mix(econ::dealers.size()); mix(rob::layoutCount()); mix(gangs::hideoutCount()); return h; }
static void plan() {
    planned = true; S.clear(); S.reserve(sizeof(WANTS) / sizeof(WANTS[0])); memset(grid, 0, sizeof grid);
    double t0 = plat_time(); const uint64_t key = planKey(); static const bool fresh_ = getenv("SF_PLANFRESH") != 0; const bool known = key == PLAN_KEY && !fresh_; if (!known) gatherKeeps(); const Placed *pl = PLACED, *plEnd = PLACED + sizeof PLACED / sizeof PLACED[0]; plat_log("town: %s", known ? "as written down" : "worked out from scratch");
    if (known) for (; pl < plEnd; pl++) {
        const Want &q = WANTS[pl->want]; Site s{}; s.x = pl->x; s.z = pl->z; s.hw = pl->hw; s.hd = pl->hd; s.dir = pl->dir; s.x0 = pl->x0; s.z0 = pl->z0; s.x1 = pl->x1; s.z1 = pl->z1; s.y = pl->y; s.kind = q.kind; s.var = q.var; s.name = q.name; s.joke = q.joke; s.big = q.big; s.seed = hash2(q.kind, q.var, 1973);
        if (getenv("SF_LOG")) printf("TOWN %d %s at %.0f %.0f  %.0fx%.0f dir %d (%s)\n", (int)S.size(), s.name ? s.name : "scooters", s.x, s.z, s.hw * 2, s.hd * 2, s.dir, districtName(q.district)); S.push_back(s);
        for (int j = std::max(0, (int)((s.z0 - 8) / CHUNK)); j <= std::min(NCH - 1, (int)((s.z1 + 8) / CHUNK)); j++) for (int i = std::max(0, (int)((s.x0 - 8) / CHUNK)); i <= std::min(NCH - 1, (int)((s.x1 + 8) / CHUNK)); i++) grid[j * NCH + i] = 1;
    }
    else for (auto &q : WANTS) {
        if (q.district >= NDIST) continue;
        float tx = DISTRICTS[q.district].sx + q.dx, tz = DISTRICTS[q.district].sz + q.dz; Site s{}; bool ok = false;
        if (q.where == W_KERB || q.where == W_WALL) ok = findWalk(q, tx, tz, s);
        else if (q.where == W_CROSSING) ok = findCrossing(q, tx, tz, s);
        else for (int w = q.w, d = q.d; !ok; w = std::max(q.minw, w - 1), d = std::max(q.mind, d - 1)) { ok = findArea(q, tx, tz, w, d, s); if (w == q.minw && d == q.mind) break; }
        if (!ok) { if (getenv("SF_LOG")) printf("TOWN no home for %d/%d in %s\n", q.kind, q.var, districtName(q.district)); continue; }
        s.kind = q.kind; s.var = q.var; s.name = q.name; s.joke = q.joke; s.big = q.big; s.seed = hash2(q.kind, q.var, 1973);
        if (getenv("SF_LOG")) printf("TOWN %d %s at %.0f %.0f  %.0fx%.0f dir %d (%s)\n", (int)S.size(), s.name ? s.name : "scooters", s.x, s.z, s.hw * 2, s.hd * 2, s.dir, districtName(q.district));
        S.push_back(s);
        for (int j = std::max(0, (int)((s.z0 - 8) / CHUNK)); j <= std::min(NCH - 1, (int)((s.z1 + 8) / CHUNK)); j++) for (int i = std::max(0, (int)((s.x0 - 8) / CHUNK)); i <= std::min(NCH - 1, (int)((s.x1 + 8) / CHUNK)); i++) grid[j * NCH + i] = 1;
    }
    for (auto &s : S) if (s.kind == LUCKYBOWL && !prop::houses.empty()) { auto &h = prop::houses[0]; h.x = s.x - s.hw + 2.6f; h.z = s.z + s.hd - 6.6f; float gx, gz; if (nearestCell(h.x, h.z + 14, C_ROAD, 60, gx, gz)) { h.gx = gx; h.gz = gz; } }   // home's the stairs next to the noodles
    for (auto &s : S) if (s.kind == SEALIONS) { s.x += 15; s.x0 += 15; s.x1 += 15; }   // out into the middle of the slip: the boats are moored where they used to sleep
    if (getenv("SF_LOG")) printf("TOWN %d places in %.0f ms (%s)\n", (int)S.size(), (plat_time() - t0) * 1000, known ? "written down" : "from scratch");
}
void bakePlan(const char *file) { sites(); FILE *f = fopen(file, "w"); if (!f) return; fprintf(f, "// written by tools/plan.sh: don't edit\nstatic const uint64_t PLAN_KEY = 0x%016llxull;\nstatic const Placed PLACED[] = {\n", (unsigned long long)planKey()); for (auto &s : S) { int w = 0; for (int i = 0; i < (int)(sizeof WANTS / sizeof WANTS[0]); i++) if (WANTS[i].kind == s.kind && WANTS[i].var == s.var && WANTS[i].name == s.name && WANTS[i].joke == s.joke) w = i; fprintf(f, "    {%d, %d, %a, %a, %a, %a, %a, %a, %a, %a, %a},\n", w, s.dir, s.x, s.z, s.hw, s.hd, s.x0, s.z0, s.x1, s.z1, s.y); } fprintf(f, "};\n"); fclose(f); }
bool raftBox(float b[4]) {
    static int at = -1; if (at < 0 || at >= (int)S.size() || S[at].kind != SEALIONS) { at = -1; for (size_t i = 0; i < S.size(); i++) if (S[i].kind == SEALIONS) at = (int)i; if (at < 0) return false; }
    const Site &s = S[at]; const bool turned = s.dir >= 2; const float hx = turned ? 6.9f : 10.1f, hz = turned ? 10.1f : 6.9f; b[0] = s.x - hx; b[1] = s.z - hz; b[2] = s.x + hx; b[3] = s.z + hz; return true;   // one big one: the gaps are for sea lions
}
bool rafts(float x, float z, float r, float &px, float &pz) {
    float b[4]; px = pz = 0; if (!raftBox(b)) return false; const float qx = x - clampf(x, b[0], b[2]), qz = z - clampf(z, b[1], b[3]), d2 = qx * qx + qz * qz; if (d2 >= r * r) return false;
    if (d2 > 1e-6f) { const float d = sqrtf(d2); px = qx / d * (r - d); pz = qz / d * (r - d); return true; }
    const float l = x - b[0], e = b[2] - x, n = z - b[1], f = b[3] - z, m = std::min(std::min(l, e), std::min(n, f)); if (m == l) px = -l - r; else if (m == e) px = e + r; else if (m == n) pz = -n - r; else pz = f + r; return true;
}
const std::vector<Site> &sites() { if (!planned) plan(); return S; }
bool blocks(float x0, float z0, float x1, float z1) {
    if (!planned) plan();
    int i0 = std::max(0, (int)(x0 / CHUNK)), i1 = std::min(NCH - 1, (int)(x1 / CHUNK)), j0 = std::max(0, (int)(z0 / CHUNK)), j1 = std::min(NCH - 1, (int)(z1 / CHUNK)); bool any = false;
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) any |= grid[j * NCH + i] != 0;
    if (!any) return false;
    for (auto &s : S) if (s.kind != RAINBOW && x1 > s.x0 && x0 < s.x1 && z1 > s.z0 && z0 < s.z1) return true;
    return false;
}
// ---------------------------------------------------------------- things that move
static MeshBuilder dyn, dynInk, glowMb;                       // rebuilt every frame from whatever's in view
struct Puff { V3 p; float r; RGB c; uint8_t a; }; static std::vector<Puff> puffs, lights;
static std::vector<int> nearby;
static float clk = 0;
static float bump(int i, int k) { return (hash2(i, k, 991) & 1023) / 1023.f; }
static V3 local(const Site &s, float a, float b) { V3 p = m4xform(Art::frame(s, 0), {a, 0, b}); return {p.x, height(p.x, p.z), p.z}; }
static float heading(const Site &s, float yaw) { static const float A[4] = {0, PI, PI / 2, -PI / 2}; return A[s.dir] + yaw; }   // yaw 0 looks out of the front
static void sealion(Art &a, int i, float bark, bool asleep) {
    float br = sinf(clk * 1.6f + i) * 0.04f, up = asleep ? 0 : 1, l = bark * 0.25f; RGB c1 = i % 3 == 0 ? rgb(142, 104, 78) : i % 3 == 1 ? rgb(108, 86, 80) : rgb(176, 134, 94), c2 = shade(c1, 1.3f);
    V3 p[7] = {{0, 0.16f, -2.0f}, {0, 0.36f, -1.2f}, {0, 0.55f + br, -0.2f}, {0, 0.62f + up * 0.25f, 0.6f}, {0, 0.5f + up * 1.0f, 1.05f}, {0, 0.42f + up * 1.55f + l, 1.3f + (1 - up) * 0.3f}, {0, 0.36f + up * 1.55f + l * 2.2f, 1.95f + (1 - up) * 0.35f}}; float r[7] = {0.1f, 0.44f, 0.68f + br, 0.62f, 0.45f, 0.38f, 0.17f};
    a.tube(p, r, 7, 7, [&](int k, int s2) { return k == 5 ? rgb(50, 36, 32) : (s2 == 2 || s2 == 3) ? c2 : c1; });
    for (int sd = -1; sd <= 1; sd += 2) { V3 f[2] = {{sd * 0.45f, 0.42f, 0.55f}, {sd * (1.15f + bark * 0.15f), 0.08f, 0.85f}}; float fr[2] = {0.24f, 0.12f}; a.tube(f, fr, 2, 4, [&](int, int) { return shade(c1, 0.8f); }, 0.5f, false); V3 t[2] = {{0, 0.16f, -1.9f}, {sd * 0.5f, 0.1f, -2.5f}}; float tr[2] = {0.12f, 0.2f}; a.tube(t, tr, 2, 4, [&](int, int) { return shade(c1, 0.8f); }, 0.5f, false); if (!asleep) a.blob({sd * 0.24f, 2.12f + l * 1.3f, 1.5f}, {0.07f, 0.08f, 0.07f}, 4, 3, rgb(16, 12, 18), false); }
    if (bark > 0.2f) a.blob({0, 1.78f + l * 1.4f, 1.85f}, {0.16f, 0.12f, 0.2f}, 5, 3, rgb(214, 90, 80), false);
}
static void bird(Art &a, RGB body, RGB head, RGB wing, RGB beak, float flap, bool flying, float tail) {
    a.blob({0, 0.34f, 0}, {0.2f, 0.24f, 0.3f}, 6, 4, body, false); a.blob({0, 0.66f, 0.18f}, {0.17f, 0.18f, 0.18f}, 6, 4, head, false); a.tri({-0.07f, 0.66f, 0.32f}, {0.07f, 0.66f, 0.32f}, {0, 0.58f, 0.52f}, beak, false); a.tri({-0.1f, 0.3f, -0.24f}, {0.1f, 0.3f, -0.24f}, {0, 0.18f, -0.3f - tail}, wing);
    for (int sd = -1; sd <= 1; sd += 2) { if (flying) { a.tri({sd * 0.15f, 0.44f, 0.18f}, {sd * 0.15f, 0.44f, -0.2f}, {sd * 0.85f, 0.44f + flap * 0.6f, -0.05f}, wing); a.tri({sd * 0.85f, 0.44f + flap * 0.6f, -0.05f}, {sd * 0.15f, 0.44f, -0.2f}, {sd * 0.7f, 0.42f + flap * 0.45f, -0.4f}, shade(wing, 0.8f)); } else a.tri({sd * 0.21f, 0.5f, 0.14f}, {sd * 0.23f, 0.26f, 0.1f}, {sd * 0.14f, 0.26f, -0.42f}, wing); a.box(sd * 0.14f - 0.025f, 0.68f, 0.24f, sd * 0.14f + 0.025f, 0.74f, 0.3f, rgb(16, 12, 18)); }
}
struct Flock { float fly = 0; }; static Flock flock[MAXS];
static void flockAt(int si, const M4 &base, int n, const V3 *perch, const float *yaw, bool parrots) {   // perched, or wheeling about shouting
    float f = flock[si & (MAXS - 1)].fly;
    for (int i = 0; i < n; i++) {
        float k = smooth(clampf(std::min(f * 0.8f, (9.f - f) * 1.4f) - bump(i, 3) * 0.5f, 0, 1)); if (f <= 0) k = 0; float t = clk * (1.5f + bump(i, 1) * 0.5f) + i * 1.3f, R = 5.f + bump(i, 2) * 5; V3 p = perch[i], c = {perch[0].x * 0.2f + cosf(t) * R, perch[i].y + 5 + sinf(t * 1.7f) * 1.6f, sinf(t) * R};
        V3 q = {lerpf(p.x, c.x, k), lerpf(p.y, c.y, k), lerpf(p.z, c.z, k)}; float y = k > 0.02f ? atan2f(-sinf(t), cosf(t)) : yaw[i] + (sinf(clk * 0.7f + i * 2) > 0.8f ? 0.8f : 0), bob = k > 0.02f ? 0 : fabsf(sinf(clk * 3 + i * 1.9f)) * (sinf(clk * 0.4f + i) > 0.5f ? 0.08f : 0);
        Art a(&dyn, 0, base); a.at(m4trans(q.x, q.y + bob, q.z) * m4roty(y) * m4scale(parrots ? 1.25f : 1.35f)); static const RGB GR[] = {rgb(70, 180, 60), rgb(96, 196, 70), rgb(50, 160, 80)};
        if (parrots) bird(a, GR[i % 3], rgb(226, 50, 44), shade(GR[i % 3], 0.75f), rgb(250, 226, 170), sinf(clk * 22 + i), k > 0.02f, 0.55f); else bird(a, rgb(248, 248, 244), rgb(252, 252, 250), rgb(150, 158, 172), rgb(250, 170, 40), sinf(clk * 14 + i), k > 0.02f, 0.2f);
    }
}
static void duck(Art &a, float k, bool ink) { (void)k; RGB y = rgb(255, 210, 40); a.blob({0, 0.22f, 0}, {0.42f, 0.34f, 0.55f}, 7, 5, y, ink); a.blob({0, 0.36f, -0.42f}, {0.2f, 0.22f, 0.26f}, 5, 4, y, ink); a.blob({0, 0.74f, 0.26f}, {0.3f, 0.3f, 0.3f}, 7, 5, y, ink); a.blob({0, 0.7f, 0.58f}, {0.17f, 0.07f, 0.14f}, 5, 3, rgb(244, 110, 40), ink); for (int sd = -1; sd <= 1; sd += 2) a.blob({sd * 0.16f, 0.84f, 0.47f}, {0.05f, 0.07f, 0.05f}, 4, 3, rgb(20, 16, 24), false); }
// ---- robotaxis: real cars with nobody in them and nowhere to be
struct Wayno { Car c; int site; bool cone; }; static std::vector<Wayno> cabs;
static void makeCabs() {
    cabs.clear(); for (size_t i = 0; i < S.size(); i++) {
        const Site &s = S[i]; auto add = [&](float a, float b, float yaw, bool cone) { V3 p = local(s, a, b); Wayno w; w.site = (int)i; w.cone = cone; w.c.type = CAR_WAYNO; w.c.color = 2; w.c.x = p.x; w.c.z = p.z; w.c.y = p.y; w.c.h = w.c.lastH = heading(s, yaw); w.c.id = 0x7A000000u + (uint32_t)cabs.size(); cabs.push_back(w); };
        if (s.kind == ROBOTAXI) add(0, 0.1f, PI / 2 + (s.var & 1 ? 0.16f : -0.13f), true);
        if (s.kind == STANDOFF) { float cz = s.hd * 0.18f; add(0, cz + 4.6f, PI, false); add(0, cz - 4.6f, 0, true); add(4.6f, cz, -PI / 2, false); add(-4.6f, cz, PI / 2, false); }
    }
}
static void drawCab(Wayno &w) {
    w.c.blink = 0; drawCar(w.c); Art a(&dyn, 0, m4trans(w.c.x, w.c.y, w.c.z) * m4roty(w.c.h));
    if (w.cone) { a.at(m4trans(0.05f, 0.92f, 1.28f) * m4rotx(-0.08f)); a.box(-0.3f, 0, -0.3f, 0.3f, 0.07f, 0.3f, rgb(240, 98, 40)); a.cyl({0, 0.07f, 0}, 0.24f, 0.05f, 0.8f, 7, rgb(240, 98, 40)); a.cyl({0, 0.36f, 0}, 0.185f, 0.13f, 0.18f, 7, rgb(252, 250, 242)); a.home(); }
    if (fmodf(clk + (w.c.id & 7) * 0.13f, 0.9f) < 0.46f) for (int sd = -1; sd <= 1; sd += 2) for (int e = -1; e <= 1; e += 2) { V3 p = a.w({sd * 0.72f, 0.72f, e * 1.8f}); lights.push_back({p, 0.95f, rgb(255, 150, 20), 255}); lights.push_back({p, 0.42f, rgb(255, 220, 130), 255}); }
}
// ---- SCRAM: heaps of them. Drive through one and they go everywhere
struct Scoot { V3 p, v; float yaw, roll, tilt, spin; bool loose; };
struct Heap { int site; std::vector<Scoot> s; bool hit = false; float t = 0; }; static std::vector<Heap> heaps;
static void stack(Heap &h) {
    const Site &s = S[h.site]; h.s.clear(); h.hit = false; h.t = 0; int n = 6 + (int)(bump(h.site, 1) * 3);
    for (int i = 0; i < n; i++) { float a = (bump(h.site, 10 + i) - 0.5f) * 3.6f, b = (bump(h.site, 30 + i) - 0.5f) * 1.7f; V3 p = local(s, a, b); bool stood = i == n - 1; Scoot q; q.p = {p.x, p.y + (stood ? 0 : 0.18f + i * 0.13f), p.z}; q.v = {0, 0, 0}; q.yaw = bump(h.site, 50 + i) * 6.28f; q.roll = stood ? 0.08f : (bump(h.site, 70 + i) < 0.5f ? 1.45f : -1.45f) + (bump(h.site, 90 + i) - 0.5f) * 0.4f; q.tilt = stood ? 0 : (bump(h.site, 110 + i) - 0.5f) * 0.45f; q.spin = 0; q.loose = false; h.s.push_back(q); }
}
static float cardT = 0, cardA = 0, cardX = 0, cardZ = 0; static int cardI = -1; static const char *cardN = 0, *cardJ = 0; static uint8_t shown[MAXS];
static void scatter(Heap &h, const Car &c) {
    h.hit = true; h.t = 0; float sp = sqrtf(c.vx * c.vx + c.vz * c.vz); int i = 0;
    for (auto &q : h.s) { float a = bump(i, 5) * 6.28f, k = 1.5f + bump(i, 6) * 3.5f; q.v = {c.vx * (0.5f + bump(i, 9) * 0.6f) + cosf(a) * k, 5.f + bump(i, 7) * 5 + sp * 0.14f, c.vz * (0.5f + bump(i, 9) * 0.6f) + sinf(a) * k}; q.spin = (bump(i, 8) - 0.5f) * 18; q.loose = true; i++; }
    V3 p = local(S[h.site], 0, 0); fx::dust({p.x, p.y + 0.4f, p.z}); fx::sparks({p.x, p.y + 0.6f, p.z}); audio::critter(5, p.x, p.z, 1.3f); shakeCamera(0.25f);
    static int said = 0; if (P.car >= 0 && &c == &cars[P.car]) { static const char *J[] = {"Unlock fee $1. Per minute 39c. Per femur, extra.", "Your ride has ended. So has everyone else's.", "The city thanks you. The app has questions."}; cardN = "SCRAM"; cardJ = J[said++ % 3]; cardT = 4.5f; cardI = -2; }
}
static float pianoT = 0; static int pianoN = 4; static float bongoT = 0; static int bongoN = 0;
static void setup() { makeCabs(); heaps.clear(); for (size_t i = 0; i < S.size(); i++) if (S[i].kind == SCRAM) { Heap h; h.site = (int)i; stack(h); heaps.push_back(h); } }
static float rectDist(const Site &s, float x, float z) { float dx = std::max(0.f, std::max(s.x0 - x, x - s.x1)), dz = std::max(0.f, std::max(s.z0 - z, z - s.z1)); return sqrtf(dx * dx + dz * dz); }
void update(float dt) {
    sites(); static bool ready = false; if (!ready) { ready = true; setup(); }
    clk += dt; if (clk > 3600) clk -= 3600;
    float pv = P.car >= 0 ? fabsf(carSpeed(cars[P.car])) : P.speed; if (!bannerUp() && !spot::talking()) cardT -= dt; if (cardI >= 0 && cardT > 0 && dist(P.x, P.z, cardX, cardZ) > 45) cardT = 0;
    static int rot = 0; rot = (rot + 1) % MAXS;
    for (size_t i = 0; i < S.size(); i++) {
        const Site &s = S[i]; float dx = s.x - P.x, dz = s.z - P.z, d2 = dx * dx + dz * dz;
        if ((int)i == rot && (fabsf(dx) > CHUNK * 4.5f || fabsf(dz) > CHUNK * 4.5f)) dropInk(rot);
        if (d2 > 150 * 150) { if (i < MAXS) shown[i] = 0; continue; }
        float d = sqrtf(d2), rd = rectDist(s, P.x, P.z);
        if (s.kind == PARROTS || s.kind == PIERPLAZA) { float &f = flock[i & (MAXS - 1)].fly; if (f > 0) f = std::max(0.f, f - dt); else if (d < (s.kind == PARROTS ? 9.f : 16.f) && pv > (P.car >= 0 ? 7.f : 6.4f)) { f = 9; audio::critter(1, s.x, s.z, s.kind == PARROTS ? 1.f : 0.72f); } else if (s.kind == PARROTS && d < 30 && act::rnd() < dt * 0.25f) audio::critter(1, s.x, s.z, 1.1f + act::rnd() * 0.3f); }
        if (s.kind == SEALIONS && d < 90 && act::rnd() < dt * 1.7f) audio::critter(0, s.x, s.z, 0.8f + act::rnd() * 0.45f);
        if (s.kind == SPILL && d < 60 && act::rnd() < dt * 0.35f) audio::critter(4, s.x, s.z, 0.85f + act::rnd() * 0.5f);
        if (s.kind == DRUMS && d < 60) { bongoT -= dt; if (bongoT <= 0) { static const uint8_t PAT[16] = {2, 0, 3, 3, 0, 2, 3, 0, 2, 0, 3, 0, 2, 2, 3, 3}; int k = PAT[bongoN++ & 15]; bongoT += 0.17f; if (bongoT < 0) bongoT = 0.17f; if (k && act::rnd() < 0.9f) audio::critter(k, s.x, s.z, 0.94f + act::rnd() * 0.12f); } }   // nearly in time
        if (s.kind == PIANO && P.car < 0 && P.downT <= 0) { V3 p = local(s, 0, 1.9f); if (dist(P.x, P.z, p.x, p.z) < 1.7f && P.speed < 0.4f) { pianoT -= dt; if (pianoT <= 0) { static const float SC[8] = {1, 1.125f, 1.25f, 1.5f, 1.6875f, 2, 2.25f, 2.5f}; pianoN = std::max(0, std::min(7, pianoN + (int)(act::rnd() * 5) - 2)); audio::critter(6, s.x, s.z, SC[pianoN] * (act::rnd() < 0.08f ? 1.06f : 1)); pianoT = act::rnd() < 0.25f ? 0.52f : 0.26f; } } }
        // the brass plaque
        if (s.name && i < MAXS) { bool calm = playing() && police::stars() == 0 && !rob::active() && !jobs::active() && !act::modal() && pv < (P.car >= 0 ? 5.f : 9.f); float reach = s.kind == SEALIONS || s.kind == SPILL ? 12.f : s.big ? 2.5f : 2.2f; if (rd > 30) shown[i] = 0; else if (rd < reach && !shown[i] && calm && cardT <= 0) { shown[i] = 1; cardI = (int)i; cardN = s.name; cardJ = s.joke; cardT = 7; cardX = P.x; cardZ = P.z; } if (cardI == (int)i && rd > reach + 12) cardT = std::min(cardT, 0.f); }
    }
    for (auto &h : heaps) {
        const Site &s = S[h.site]; float d = dist(s.x, s.z, P.x, P.z);
        if (d > 170) { if (h.hit) stack(h); continue; }
        if (!h.hit) { for (auto &c : cars) { if (fabsf(c.x - s.x) > 5 || fabsf(c.z - s.z) > 5) continue; if (rectDist(s, c.x, c.z) < 1.0f && c.vx * c.vx + c.vz * c.vz > 25) { scatter(h, c); break; } }
            if (P.car < 0 && !h.hit) { float r = rectDist(s, P.x, P.z); if (r < 0.01f) { V3 o = local(s, 0, -s.hd - 0.6f); float ox = o.x - s.x, oz = o.z - s.z, l = sqrtf(ox * ox + oz * oz); P.x += ox / l * dt * 9; P.z += oz / l * dt * 9; } } }
        else { h.t += dt; for (auto &q : h.s) if (q.loose) { q.v.y -= 20 * dt; q.p = q.p + q.v * dt; q.yaw += q.spin * dt; q.roll += q.spin * 0.7f * dt; float g = height(q.p.x, q.p.z) + 0.16f; if (cellAt(q.p.x, q.p.z) == C_WATER) g = -1.2f; if (q.p.y < g) { q.p.y = g; if (fabsf(q.v.y) > 4) { q.v.y *= -0.3f; q.v.x *= 0.6f; q.v.z *= 0.6f; q.spin *= 0.5f; } else { q.loose = false; q.roll = wrapAngle(q.roll) > 0 ? 1.5f : -1.5f; q.tilt = 0; } } } }
    }
}
static void puff(V3 p, float r, RGB c, float a) { puffs.push_back({p, r, c, (uint8_t)clampf(a * 255, 0, 255)}); }
static void steamFrom(V3 o, V3 wind, int n, float life, float r0, float r1, RGB c, float a) { for (int i = 0; i < n; i++) { float u = fmodf(clk / life + i / (float)n, 1.f), w = sinf(clk * 0.7f + i * 2.1f) * 0.8f * u; puff({o.x + wind.x * u + w, o.y + wind.y * u, o.z + wind.z * u + w * 0.6f}, lerpf(r0, r1, u), c, a * sinf(PI * std::min(1.f, u * 1.05f))); } }
static void placard(Art &a, float x, float y, float z, const char *l1, const char *l2, RGB c, float ph) { a.at(m4trans(x, y + fabsf(sinf(clk * 2.6f + ph)) * 0.22f, z) * m4rotz(sinf(clk * 2.6f + ph) * 0.09f) * m4rotx(-0.3f)); a.box(-0.05f, 0.8f, -0.05f, 0.05f, 3.3f, 0.05f, rgb(150, 110, 70)); a.box(-1.05f, 3.1f, -0.05f, 1.05f, 4.4f, 0.05f, c); a.text(l1, {0, l2 ? 3.78f : 3.5f, 0.06f}, {1, 0, 0}, {0, 1, 0}, 0.4f, rgb(30, 26, 36)); if (l2) a.text(l2, {0, 3.25f, 0.06f}, {1, 0, 0}, {0, 1, 0}, 0.34f, rgb(206, 40, 30)); }
void draw(float) {
    dyn.clear(); dynInk.clear(); glowMb.clear(); puffs.clear(); lights.clear(); nearby.clear();
    for (size_t i = 0; i < S.size(); i++) {
        const Site &s = S[i]; float d = dist(s.x, s.z, P.x, P.z), tall = s.kind == FORK || s.kind == POINTY || s.kind == NOZZLE ? 60.f : s.kind == CITYHALL ? 24.f : 8.f; if (d > 230 || !cull::sphere(s.x, s.y + tall * 0.8f, s.z, std::max(s.hw, s.hd) * 1.3f + tall)) continue;
        nearby.push_back((int)i); if (d > 125) continue;
        bool fine = d < 75; M4 F = Art::frame(s, s.y); Art a(&dyn, fine ? &dynInk : 0, F); a.iw = 0.06f;
        switch (s.kind) {
        case SEALIONS: { static const float PL[9][3] = {{-8.2f, -4.4f, 0.5f}, {-5.8f, -3.8f, 2.4f}, {0.4f, -4.2f, -0.6f}, {7.4f, -4.4f, 0.2f}, {-7.2f, 4.0f, -0.4f}, {-1.4f, 4.4f, 1.3f}, {1.3f, 3.8f, -0.9f}, {6.0f, 4.6f, 0.6f}, {8.2f, 3.7f, -0.7f}};
            for (int k = 0; k < 9; k++) { bool zz = k == 2 || k == 6 || k == 8; float ph = clk * (0.9f + bump(k, 1) * 0.5f) + k * 1.7f, b = zz ? 0 : clampf(sinf(ph) * 3 - 1.8f, 0, 1) * (0.6f + 0.4f * sinf(clk * 13 + k)), shuf = zz ? 0 : sinf(clk * 0.35f + k * 2.3f); a.at(m4trans(PL[k][0] + shuf * 0.5f, 0.42f + fabsf(sinf(clk * 5)) * (fabsf(cosf(clk * 0.35f + k * 2.3f)) > 0.93f && !zz ? 0.08f : 0), PL[k][1]) * m4roty(PL[k][2] + shuf * 0.35f) * m4scale(1.18f)); sealion(a, k, std::max(0.f, b), zz); } break; }
        case SPILL: { for (int k = 0; k < 15; k++) { float an = k * 2.4f, R = 0.24f * sqrtf(k + 1.f), x = cosf(an) * R * s.hw + sinf(clk * 0.21f + k) * 0.8f + 2, z = sinf(an) * R * s.hd + cosf(clk * 0.17f + k * 2) * 0.8f + 2; if (fabsf(x) > s.hw - 1 || fabsf(z) > s.hd - 1) continue; a.at(m4trans(x, sinf(clk * 1.7f + k * 1.3f) * 0.08f - 0.04f, z) * m4roty(sinf(clk * 0.2f + k) * 1.5f + k) * m4rotz(sinf(clk * 1.5f + k) * 0.1f) * m4scale(1.5f)); duck(a, 1, false); }
            a.at(m4trans(s.hw * 0.42f, -0.4f + sinf(clk * 0.9f) * 0.12f, s.hd * 0.25f) * m4roty(-0.7f + sinf(clk * 0.15f) * 0.4f) * m4rotz(sinf(clk * 0.8f) * 0.05f) * m4scale(5.2f)); a.iw = 0.03f; duck(a, 1, true); a.iw = 0.06f; break; }
        case PIERPLAZA: { float d2 = s.hd; V3 pc[6] = {{1.2f, 7.4f, -d2 * 0.12f}, {-s.hw * 0.62f + 1, 4.2f, d2 * 0.3f}, {s.hw * 0.6f - 1.6f, 3.7f, d2 * 0.42f}, {-6.6f, 2.95f, d2 - 4.5f}, {5.8f, 2.95f, d2 - 4.5f}, {3, 0.1f, d2 * 0.42f}}; for (int k = 0; k < 6; k++) { float h = local(s, pc[k].x, pc[k].z).y - s.y; pc[k].y += h; } static const float yw[6] = {0.4f, -0.8f, 0.2f, 1.2f, -0.6f, 2.2f}; flockAt((int)i, F, s.hw > 20 ? 6 : 1, pc, yw, false); if (s.hw > 20) { V3 o = local(s, -s.hw * 0.62f, d2 * 0.3f); steamFrom({o.x, o.y + 4, o.z}, {0.8f, 3.4f, 0.3f}, 4, 3.4f, 0.5f, 1.7f, rgb(250, 246, 236), 0.6f); } break; }
        case PARROTS: { float w = s.hw - 0.5f, ya = local(s, -w, 0).y - s.y + 6.95f, yb = local(s, w, 0).y - s.y + 6.95f; V3 pc[8]; float yw[8]; for (int k = 0; k < 8; k++) { float u = 0.12f + k * 0.1f + bump(k, 4) * 0.05f; pc[k] = {lerpf(-w, w, u), lerpf(ya, yb, u) - sinf(u * PI) * 0.7f, k % 3 == 1 ? -0.85f : 0.85f}; yw[k] = k & 1 ? 0.2f : 2.8f; } flockAt((int)i, F, 8, pc, yw, true); break; }
        case LAVALAMP: { Art g(&glowMb, 0, F); float y0 = -1e9f; for (int k = 0; k < 5; k++) y0 = std::max(y0, local(s, k == 1 ? -2.8f : k == 2 ? 2.8f : 0, -1 + (k == 3 ? -2.8f : k == 4 ? 2.8f : 0)).y - s.y); for (int k = 0; k < 8; k++) { float u = 0.5f - 0.5f * cosf(clk * (0.16f + bump(k, 1) * 0.12f) + k * 1.9f), y = 3.9f + u * 6.3f, th = k * PI / 4 + sinf(clk * 0.1f + k) * 0.4f, R = lerpf(1.95f, 1.2f, clampf((y - 6) / 4.5f, 0, 1)) - 0.2f, r = 0.62f + 0.2f * sinf(clk * 0.5f + k); RGB c = k & 1 ? rgb(255, 150, 40) : rgb(255, 106, 40); for (Art *q : {&a, &g}) { q->home(); q->blob({cosf(th) * R, y0 + y, -1 + sinf(th) * R}, {r, r * (1 + 0.35f * sinf(clk * 0.4f + k * 2)), r}, 7, 5, c, false); } } break; }
        case FOGMACHINE: { V3 o = local(s, 5.4f, -0.6f); steamFrom({o.x, s.y + 6.6f, o.z}, {7, 4.5f, 3}, 9, 9.f, 1.7f, 6.0f, rgb(232, 236, 242), 0.7f); V3 g = local(s, -4, -1.6f); steamFrom({g.x, s.y + 7, g.z}, {1, 3, 0}, 3, 2.2f, 0.4f, 1.2f, rgb(240, 240, 244), 0.4f); break; }
        case DRUMS: { V3 o = local(s, 0, 0); steamFrom({o.x, o.y + 1.8f, o.z}, {2.4f, 5, 1}, 6, 5.5f, 0.8f, 3.2f, rgb(196, 214, 176), 0.5f); float R = std::min(s.hw, s.hd) * 0.62f; if (d < 60) for (int k = 1; k < 8; k += 2) { float t = k * PI / 4 + 0.2f; V3 p = local(s, cosf(t) * R * 0.98f, sinf(t) * R * 0.98f); peds::drawFixture(p.x, p.z, atan2f(o.x - p.x, o.z - p.z), 0x9A31u * (k + 3) + 77, 0, false, cast::CIV, k == 5 ? cast::C_DANCE : cast::C_SIT); } break; }
        case CITYHALL: { float px = -s.hw * 0.55f, mz = 15.6f; if (d > 70) break; static const char *L[4][2] = {{"HONK IF", "CIRCLING"}, {"14 IS A", "WAY OF LIFE"}, {"MY BODY", "MY BUMPER"}, {"NO JUSTICE", "NO PARKING"}}; static const RGB C[4] = {rgb(252, 248, 236), rgb(250, 214, 80), rgb(150, 216, 206), rgb(252, 180, 120)};
            for (int k = 0; k < 4; k++) { float x = px - 4.2f + k * 2.9f, z = mz + 6.6f + (k & 1) * 1.1f; V3 p = local(s, x, z); peds::drawFixture(p.x, p.z, heading(s, sinf(clk * 0.5f + k) * 0.3f), 0x51F3u * (k + 5) + 13, 0, true); placard(a, x + 0.1f, p.y - s.y, z + 0.35f, L[k][0], L[k][1], C[k], k * 1.4f); } a.home(); break; }
        case SISTERS: { if (d > 70) break; float b0 = -s.hd + 24.2f; for (int k = 0; k < 4; k++) { float x = -7.5f + k * 4.6f + (k > 1 ? 3 : 0), z = b0 + 7.5f + (k * 7 % 3) * 1.5f; V3 p = local(s, x, z); bool snap = sinf(clk * 0.8f + k * 1.7f) > 0; peds::drawFixture(p.x, p.z, heading(s, PI + (k - 1.5f) * 0.12f), 0x3C6EF3u * (k + 2), 0, false, cast::CIV, snap && k != 2 ? cast::C_HANDSUP : -1); if (snap && k != 2) { a.at(m4trans(x, p.y - s.y + 2.7f, z - 0.55f)); a.box(-0.24f, 0, -0.04f, 0.24f, 0.34f, 0.04f, rgb(30, 30, 40)); if (fmodf(clk + k * 0.77f, 2.6f) < 0.07f) lights.push_back({a.w({0, 0.2f, -0.1f}), 2.6f, rgb(255, 255, 255), 255}); } } a.home(); break; }
        default: break;
        }
    }
    for (auto &w : cabs) { if (dist(w.c.x, w.c.z, P.x, P.z) < 110 && cull::sphere(w.c.x, w.c.y + 1, w.c.z, 4)) { float dc = dist(w.c.x, w.c.z, P.x, P.z); if (dc < 110) drawCab(w); } }
    for (auto &h : heaps) { const Site &s = S[h.site]; float d = dist(s.x, s.z, P.x, P.z); if (d > 95 || !cull::sphere(s.x, s.y + 1, s.z, h.hit ? 30.f : 4.f)) continue; for (auto &q : h.s) { Art a(&dyn, 0, m4trans(q.p.x, q.p.y, q.p.z) * m4roty(q.yaw) * m4rotz(q.roll) * m4rotx(q.tilt)); scooter(a, d < 50); } }
    drawInk(nearby);
    if (!dynInk.v.empty()) { glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); drawArrays(dynInk.v.data(), (int)dynInk.v.size()); glCullFace(GL_BACK); glDisable(GL_CULL_FACE); }
    if (!dyn.v.empty()) drawArrays(dyn.v.data(), (int)dyn.v.size());
    if (!puffs.empty()) {
        static VtxVec v; v.clear(); float cy = cameraYaw(); V3 r = {cosf(cy), 0, -sinf(cy)}, u = {-sinf(cy) * 0.75f, 0.66f, -cosf(cy) * 0.75f};
        for (auto &p : puffs) { V3 a = p.p - r * p.r - u * p.r, b = p.p + r * p.r - u * p.r, c = p.p + r * p.r + u * p.r, d = p.p - r * p.r + u * p.r; Vtx q[6] = {{a.x, a.y, a.z, 0, 0, p.c.r, p.c.g, p.c.b, p.a}, {b.x, b.y, b.z, 1, 0, p.c.r, p.c.g, p.c.b, p.a}, {c.x, c.y, c.z, 1, 1, p.c.r, p.c.g, p.c.b, p.a}, {a.x, a.y, a.z, 0, 0, p.c.r, p.c.g, p.c.b, p.a}, {c.x, c.y, c.z, 1, 1, p.c.r, p.c.g, p.c.b, p.a}, {d.x, d.y, d.z, 0, 1, p.c.r, p.c.g, p.c.b, p.a}}; v.insert(v.end(), q, q + 6); }
        glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture()); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); drawArrays(v.data(), (int)v.size()); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
    }
}
void drawNight(float night, float) {   // after the time-of-day grade: things that make their own light
    if (night > 0.2f && !glowMb.v.empty()) drawArrays(glowMb.v.data(), (int)glowMb.v.size());
    if (lights.empty()) return;
    static VtxVec v; v.clear(); float cy = cameraYaw(); V3 r = {cosf(cy), 0, -sinf(cy)}, u = {-sinf(cy) * 0.7f, 0.7f, -cosf(cy) * 0.7f};
    for (auto &p : lights) { V3 a = p.p - r * p.r - u * p.r, b = p.p + r * p.r - u * p.r, c = p.p + r * p.r + u * p.r, d = p.p - r * p.r + u * p.r; Vtx q[6] = {{a.x, a.y, a.z, 0, 0, p.c.r, p.c.g, p.c.b, p.a}, {b.x, b.y, b.z, 1, 0, p.c.r, p.c.g, p.c.b, p.a}, {c.x, c.y, c.z, 1, 1, p.c.r, p.c.g, p.c.b, p.a}, {a.x, a.y, a.z, 0, 0, p.c.r, p.c.g, p.c.b, p.a}, {c.x, c.y, c.z, 1, 1, p.c.r, p.c.g, p.c.b, p.a}, {d.x, d.y, d.z, 0, 1, p.c.r, p.c.g, p.c.b, p.a}}; v.insert(v.end(), q, q + 6); }
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture()); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE); drawArrays(v.data(), (int)v.size()); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
// ---------------------------------------------------------------- the plaque: what it is and what's wrong with it
void hud(float dt) {
    cardA = approach(cardA, cardT > 0 && playing() && !bannerUp() && !spot::talking() && !story::active() && !wires::on() && !sneak::busy() ? 1.f : 0.f, dt * 5);   // after the district's had its say
    if (cardA < 0.01f || !cardN || !cardJ) return;
    char ln[4][72]; int n = chatWrap(cardJ, 1.9f, 330, ln, 4); float tw = textWidth(cardN, 2.3f), w = tw + 48; for (int i = 0; i < n; i++) w = std::max(w, chatWidth(ln[i], 1.9f) + 34);
    float h = 40 + n * 20.f, x = SCREEN_W - 18 - w + (1 - hud::easeBack(cardA)) * 60, y = std::min(318.f, texts::showing() ? texts::top() - h - 2 : 999.f); uint8_t a = (uint8_t)(255 * cardA); begin2D();
    hud::panel2D(x, y, w, h, 6, rgb(40, 33, 29), (uint8_t)(a * 0.95f)); hud::slant2D(x, y, w, 27, 4, rgb(246, 190, 60), a); hud::slant2D(x + 1, y + 25, w - 2, 3, 1, hud::INK, a);
    for (float sx : {x + 9.f, x + w - 11.f}) circle2D(sx, y + 13, 3, rgb(150, 100, 30), a, 8);   // screws
    text2D(x + 22, y + 6, cardN, 2.3f, rgb(40, 26, 18), a, 0.1f, false); for (int i = 0; i < n; i++) chat2D(x + 16, y + 34 + i * 20, ln[i], 1.9f, rgb(250, 240, 222), a); end2D();
}
bool debug(const char *s) {   // test harness: town N = stand in front of place N; townk KIND VAR; townhit = run over the nearest heap; townfly = scare the birds
    if (!strcmp(s, "townhit")) { Heap *b = 0; float bd = 1e9f; for (auto &h : heaps) { float d = dist(S[h.site].x, S[h.site].z, P.x, P.z); if (d < bd) { bd = d; b = &h; } } if (b) { Car c; c.vx = 16; c.vz = -3; scatter(*b, c); } return true; }
    if (!strcmp(s, "sitelist")) { for (auto &q : S) printf("SITE %d.%d %s %.0f %.0f y %.1f dir %d half %.0f %.0f %s\n", q.kind, q.var, q.name, q.x, q.z, q.y, q.dir, q.hw, q.hd, world::districtName(world::districtAt(q.x, q.z))); fflush(stdout); return true; }
    { float cx, cz; if (sscanf(s, "cellmap %f %f", &cx, &cz) == 2) { for (int j = -24; j <= 24; j++) { char l[100]; int k = 0; for (int i = -40; i <= 40; i++) l[k++] = i == 0 && j == 0 ? '@' : "~.,#%b=-+:"[world::cellAt(cx + i * 8, cz + j * 8)]; l[k] = 0; printf("MAP %5.0f %s %.0f\n", cz + j * 8, l, world::height(cx, cz + j * 8)); } fflush(stdout); return true; } }
    if (!strcmp(s, "townfly")) { for (auto &f : flock) f.fly = 9; return true; }
    int n = 0, v = 0; bool k = sscanf(s, "townk %d %d", &n, &v) == 2; if (!k && sscanf(s, "town %d", &n) != 1) return false;
    sites(); for (size_t i = 0; i < S.size(); i++) if (k ? S[i].kind == n && S[i].var == v : (int)i == n) { V3 p = local(S[i], 0, S[i].hd + (S[i].hw < 6 ? 1.6f : 4.f)); debugTeleport(p.x, p.z); return true; }
    return true;
}
}

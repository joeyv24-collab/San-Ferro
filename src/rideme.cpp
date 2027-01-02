// RIDE ME. You pick where you're going and how much you're prepared to regret it, somebody turns up in their own car, and then they talk.
// Listen and they like you. Shut them up and they don't. You rate them, they rate you, and drivers can see what the last one said.
#include "rideme.h"
#include "taxi.h"
#include "hud.h"
#include "kit.h"
#include "audio.h"
#include "gps.h"
#include "web.h"
#include "texts.h"
namespace rideme {
static const RGB PINK = {255, 74, 146}, DEEP = {206, 36, 104}, PALE = {255, 222, 234};
// ---------------------------------------------------------------- what you can have
struct Tier { const char *name, *line, *line2; float mul; int least; };
static const Tier TIERS[] = {
    {"CHEAP", "SOMEBODY'S SON. SOMEBODY ELSE'S CAR.", "SEAT NOT GUARANTEED", 0.55f, 5},
    {"NORMAL", "FOUR DOORS. AN OPINION.", "MOST PEOPLE SURVIVE THIS ONE", 1.1f, 8},
    {"SLOW", "CANDLES. A ROBE. NO HURRY AT ALL.", "NEVER BEEN OVER TWENTY", 4.f, 60},
    {"SIDEWAYS", "YOU'LL ARRIVE. SO WILL THE SMOKE.", "DOESN'T STOP FOR THE POLICE EITHER", 3.f, 45},
    {"GOLD", "FOR PEOPLE WHO WANT YOU TO ASK.", "THE CAR'S FREE. YOU'RE PAYING FOR THE LOOK", 20.f, 500}};
enum { CHEAP, NORMAL, SLOW, SIDE, GOLD, NT };
// ---------------------------------------------------------------- and who you get
struct Beat { const char *say, *more; };
struct Driver { const char *name, *bio; int tier; float stars; int trips, type, color; const char *coming, *hello; Beat b[4]; const char *shh, *bye, *good, *bad; };
static const Driver D[] = {
    {"Kyle", "It's his mom's car. She needs it at two.", CHEAP, 3.1f, 12, CAR_PICO, 0, "omw. it's the red one with the laundry", "Hey. Front or back? Back's got laundry.",
        {{"It's my mom's car. I've got to have it back by two.", "It's been four for a while now. I turned my phone off."}, {"I'm not really a driver. I'm a DJ.", "I've got a gig Friday. It's a birthday. It's my mom's."}, {"Can you parallel park? I'm asking for later.", "I usually just go round until somebody leaves."}, {"There's a smell. Ignore the smell.", "It's not a body. People go quiet and I know exactly what they're thinking."}},
        "No, yeah. My mom says that.", "Can you shut it gently? She checks.", "nice. didnt ask about the smell", "asked about the smell"},
    {"Denise", "Retired twice. It didn't take.", CHEAP, 4.9f, 11204, CAR_CROUTON, 4, "Two minutes, honey. I'm at a light. I think it's a light.", "In you get, honey. Mind the urn.",
        {{"That's Frank, in the cupholder. He loved a drive.", "He didn't, actually. He hated it. This is my turn."}, {"I've had four husbands and one new hip.", "The hip's the only one I'd do again."}, {"You look like you sell something.", "I don't judge. I used to sell tires to people who'd just got a hole in one. Same street. Same night."}, {"My doctor says I can't drive after dark.", "So I don't look out of the window."}},
        "Frank used to do that with his hand. And look where he is.", "Eat something. You're all elbows.", "Lovely manners. Too thin.", "Rude. Too thin."},
    {"Chip", "New phone. New name. New Chip.", CHEAP, 2.4f, 4, CAR_PICO, 6, "I can see you. Don't look up.", "You're not a cop. You'd have to say.",
        {{"Nobody followed you, right?", "There's a gray sedan. There's always a gray sedan. It might be the same one."}, {"If anybody asks, we're cousins.", "Our grandmother was Ruth. She made a soup. Don't add anything."}, {"I used to be in witness protection.", "They asked me to leave. I kept telling people."}, {"I don't do left turns.", "Three rights is a left, and nobody can follow you through it."}},
        "Good. Say nothing. That's smart.", "You never saw me. Five stars, though.", "Never met them. Great passenger.", "I know what you are."},
    {"Tamsin", "Psychic, weekdays. Driver, when they don't come.", NORMAL, 4.6f, 2310, CAR_VIRTUE, 7, "I already left.", "I knew you'd sit there.",
        {{"I do readings. Forty dollars. Yours is free, it's very short.", "Don't get on a boat with a man called Barry."}, {"Somebody's going to rate you today.", "It's me. I've already done it."}, {"You've got a cat. She's cross with you.", "It isn't about the food. It's about what you said."}, {"I see a big round number with a minus on it.", "It could be money. It could be the weather. Wear a coat."}},
        "I knew you'd say that.", "Mind the step. Not that one. The next one.", "As foretold.", "As foretold."},
    {"Coach Dale", "State bowling semi-finals, 1994.", NORMAL, 4.4f, 5870, CAR_DAYDREAM, 5, "ON MY WAY! STAY LOOSE!", "BELT ON! Let's GO! Big day!",
        {{"I coached bowling for nineteen years!", "One ring! I wear it on the gas foot! You can feel it in the corners!"}, {"What's your goal today? Say it out loud!", "LOUDER! I want that minivan to want it for you!"}, {"I don't believe in traffic!", "It's just a lot of people who quit!"}, {"My wife left. That's a time-out. That's not the game.", "Third quarter. She's got the house, the dog and the momentum."}},
        "QUIET FOCUS! LOVE IT!", "Get out there! Hydrate!", "COACHABLE!", "All talent. No heart."},
    {"Ines", "Novelist. It's going fine.", NORMAL, 4.8f, 3400, CAR_TOASTR, 6, "'She was two minutes away,' she wrote.", "Don't mind me. I'm just going to describe you a bit.",
        {{"Would you say your eyes are 'haunted', or 'close together'?", "I've put both. It's a long book."}, {"It's about a driver who murders a passenger.", "It's a love story. He feels terrible."}, {"I've been on chapter one for eleven years.", "Somebody gets in, and they're better than whoever I had."}, {"What would you say if you knew you were about to die?", "'What?' That's good. Everybody says that."}},
        "'...they said, coldly, and looked out at the fog.' No, this is great.", "You don't make it past page forty. Sorry.", "Real character development.", "Two-dimensional."},
    {"Smooth Leonard", "Thirty minutes, or it's still thirty minutes.", SLOW, 4.9f, 812, CAR_SUAVE, 7, "No rush. I've never understood rush.", "Evening. The seat's warm. I warmed it.",
        {{"There's a robe in the back, if you want to get comfortable.", "It's been washed. It's been washed a LOT."}, {"Every red light is a chance to look at each other.", "That one was forty seconds. I always count."}, {"This song's about a woman I drove to the airport.", "It's eleven minutes long. The drive was twelve."}, {"A funeral overtook me once.", "I was driving the hearse."}},
        "Silence. Yes. Let's enjoy it at each other.", "Take your time. I did.", "We had something.", "Rushed me."},
    {"Mr. Whitlock", "Former undertaker. Very few complaints.", SLOW, 5.0f, 3, CAR_SUAVE, 3, "I'll be with you shortly. I'm with everybody, eventually.", "Do lie down, if you'd prefer. Most do.",
        {{"You're very lively. It's a nice change.", "They never ask for the radio."}, {"I used to size people up by eye. It's a hard habit to break.", "Six foot by twenty-four inches. Oak would suit you."}, {"I take the corners gently. Things slide.", "Once it was Mr. Abernathy. All the way down Nob Knoll. A beautiful service."}, {"Will anybody be meeting you at the other end?", "I meant at the curb."}},
        "Of course. I'm used to it.", "I'll be seeing you. No hurry.", "A pleasure to see one walk off.", "I have their measurements."},
    {"Tammy Turbo", "Banned in four counties. This isn't one.", SIDE, 1.9f, 88, CAR_THUNDER, 5, "THERE IN FOUR SECONDS! GET OFF THE CURB!", "Are you strapped in? With WHAT?",
        {{"Brakes are for people with somewhere to be!", "I had them taken out! It's LIGHTER!"}, {"I learned to drive in a demolition derby!", "I came second! To a wall!"}, {"If something's coming, scream the side it's on!", "That was LEFT! We agreed on SIDES!"}, {"My license is in the glovebox! DON'T open the glovebox!", "It's mostly wasps!"}},
        "WHAT? CAN'T HEAR YOU! TIRES!", "WE LIVED! AGAIN!", "Screamed on time!", "Screamed the wrong side!"},
    {"Old Pete", "Ninety-one. One speed.", SIDE, 4.7f, 1, CAR_VELA, 2, "I'm outside. I've been outside since lunch.", "Hold on to something. Not me. I bruise.",
        {{"I can't see a thing past the hood.", "It's all shapes. You go where there's fewer shapes."}, {"I raced at the speedway in fifty-eight.", "I wasn't in the race. I was just there, and then I was winning."}, {"Gas pedal's stuck. It's been stuck since Tuesday.", "Tuesday was a hell of a day."}, {"The family thinks I'm out in the garden.", "I've waved at them twice. This is lap three."}},
        "Can't hear you. That's not the engine, that's just me.", "Same time tomorrow, if there is one.", "Reminds me of my co-driver. He's dead.", "Squealer."},
    {"Chad Vantage", "Doesn't need the money. Mentions it.", GOLD, 5.0f, 9, CAR_RAGAZZA, 10, "Bringing the small one.", "Don't touch anything. Actually, touch that. That's ostrich.",
        {{"I don't do this for the money. I do it to stay humble.", "I've been humble in nine countries."}, {"I made an app that tells you if you've got the app.", "Forty million. I sold it to the app."}, {"Do you invest? You've got an investing sort of neck.", "I'm in fog. You can own a piece of it. Mornings only."}, {"I wake up at three. Then I wake up again at four, harder.", "At five I scream into an ice bath. The neighbors moved. Out of respect."}},
        "Powerful. I usually charge for silence.", "I'll have that seat replaced. It's not you. I do it every time.", "Good neck.", "Poor energy. Poor."},
    {"Princess Philippa", "An actual princess. Look it up. Don't look it up.", GOLD, 4.9f, 31, CAR_RAGAZZA, 2, "One is approaching.", "You may sit. That's the seat, yes. That's what those are.",
        {{"They sold my country. I kept the car.", "It's a parking garage now. I get in free. It's the only thing I rule."}, {"One doesn't tip royalty. One kneels, or one rounds up.", "Rounding up is fine."}, {"I was engaged to a duke. He turned out to be two smaller men.", "I'd have married either."}, {"Do you people still have soup?", "I've had it. I went out in disguise. I cried."}},
        "You're silencing a princess. That used to take an army.", "You may thank me. In the app.", "Knelt nicely.", "Sat before I'd finished."}};
static const int ND = sizeof D / sizeof D[0];
// ---------------------------------------------------------------- the state of things
static float mine = 4.2f; static int trips = 0, heard = 0;   // what they think of you; how many you've taken; who you've heard out to the end, a bit each
static int st = 0, drv = -1, tier = NORMAL, cost = 0, last_[NT] = {-1, -1, -1, -1, -1}; static float gx = 0, gz = 0; static char dest[32] = ""; enum { IDLE, COMING, WAITING, RIDING, RATING };
static int beat = 0, asked = 0, listened = 0; static bool quiet = false, bailed = false, cops = false, said_ = false, catIn = false, cont = false; static float talkT = 0, gapT = 0;
static struct { char s[120]; float t, life; int f; bool q; } bub = {"", 9, 0, 0, false}; static float t_ = 0, noteT = 0, shake = 0; static char note[64] = ""; static bool noteBad = false;
static float rnd() { return (rand() & 1023) / 1023.f; }
static void talk(const char *s, bool question = false) { snprintf(bub.s, sizeof bub.s, "%s", s); bub.t = 0; bub.life = question ? 7.5f : 2.4f + strlen(s) * 0.045f; bub.f = drv; bub.q = question; audio::item(); }
static void say(const char *s, bool bad) { snprintf(note, sizeof note, "%s", s); noteT = 2.8f; noteBad = bad; if (bad) { shake = 0.3f; audio::ui(4); } else audio::item(); }
const char *who() { return drv >= 0 ? D[drv].name : ""; } bool booked() { return st == COMING || st == WAITING; } bool riding() { return st == RIDING; } int price() { return cost; }
static int stars_() { return police::stars(); }
// ---------------------------------------------------------------- what it costs, and why
static float surge(const char **why) {
    float m = 1; const char *w = 0; const float h = minutes / 60.f; if (h >= 2 && h < 5) { m += 0.6f; w = "IT'S THE MIDDLE OF THE NIGHT"; } else if ((h >= 7.5f && h < 9.5f) || (h >= 16.5f && h < 18.5f)) { m += 0.4f; w = "EVERYBODY WANTS TO GO HOME"; }
    const float r = weather::rain(); if (r > 0.15f) { m += 0.5f + 0.7f * r; w = "IT'S RAINING AND THEY KNOW IT"; } if (stars_() > 0) { m += 0.9f * stars_(); w = "YOU APPEAR TO BE WANTED"; } if (why) *why = w; return m;
}
static float far_(float x, float z) { return hypotf(x - P.x, z - P.z) * 1.25f; }
static int fareOf(int t, float d) { float f = std::max((float)TIERS[t].least, (6 + d / 45) * TIERS[t].mul) * surge(0); if (mine >= 4.8f) f *= 0.85f; const int n = (int)(f + 0.5f); return n > 200 ? (n + 2) / 5 * 5 : n; }
// ---------------------------------------------------------------- where you can go
struct Place { char name[32]; float x, z; }; static std::vector<Place> places; static int cur = 0, first = 0, placesDay = -1;
static void gather() {
    char keep[32] = ""; if (cur < (int)places.size()) snprintf(keep, sizeof keep, "%s", places[cur].name); places.clear(); auto add = [&](const char *n, float x, float z) { if (places.size() >= 24 || hypotf(x - P.x, z - P.z) < 60) return; Place p; snprintf(p.name, sizeof p.name, "%s", n); p.x = x; p.z = z; places.push_back(p); };
    if (ui::waypoint) add("YOUR WAYPOINT", ui::wpX, ui::wpZ);
    std::vector<std::pair<float, int>> h; for (int i = 0; i < (int)prop::houses.size(); i++) if (prop::houses[i].owned) h.push_back({hypotf(prop::houses[i].x - P.x, prop::houses[i].z - P.z), i}); std::sort(h.begin(), h.end()); for (size_t i = 0; i < h.size() && i < 4; i++) add(prop::houses[h[i].second].name, prop::houses[h[i].second].x, prop::houses[h[i].second].z);
    int b = -1; float bd = 1e9f; for (int i = 0; i < (int)prop::sprays.size(); i++) { const float d = hypotf(prop::sprays[i].x - P.x, prop::sprays[i].z - P.z); if (d > 60 && d < bd) { bd = d; b = i; } } if (b >= 0) add("NEAREST SPRAY & PRAY", prop::sprays[b].x, prop::sprays[b].z);
    add("FERRO MOTORS", prop::dealershipX, prop::dealershipZ); for (int i = 0; i < city::NSIGHTS; i++) { float x, z; if (world::nearestCell(city::sights[i].x, city::sights[i].z, world::C_ROAD, 120, x, z)) add(city::sights[i].name, city::sights[i].x, city::sights[i].z); }
    cur = 0; for (size_t i = 0; i < places.size(); i++) if (!strcmp(places[i].name, keep)) cur = (int)i; placesDay = day;
}
// ---------------------------------------------------------------- booking
static int pick(int t) { int c[ND], n = 0; for (int i = 0; i < ND; i++) if (D[i].tier == t && i != last_[t]) c[n++] = i; for (int k = 0; k < n; k++) if (!(heard >> c[k] & 1)) return c[k]; return n ? c[rand() % n] : 0; }   // somebody you haven't heard from first
static void book() {
    if (places.empty()) return; const Place &p = places[cur]; if (P.car >= 0 || act::riding()) { say("YOU'RE ALREADY IN SOMETHING", true); return; } if (rob::active() || rob::inActiveRoom(P.x, P.z) || story::upHigh()) { say("GO OUTSIDE. THEY WON'T COME IN", true); return; }
    if (stars_() > 1 && tier != SIDE) { say("THEY SAW THE HELICOPTER. TRY SIDEWAYS", true); return; } if (stars_() > 4) { say("EVEN TAMMY SAID NO", true); return; }
    if (mine < 2 || (mine < 3 && tier != CHEAP)) { say(mine < 2 ? "NOBODY WILL HAVE YOU. SEND THE BASKET" : "WITH YOUR RATING IT'S CHEAP OR THE BASKET", true); return; } const int f = fareOf(tier, far_(p.x, p.z)); if (wallet::total() < f) { say("CARD DECLINED. BY ALL OF THEM", true); return; }
    const int d = pick(tier); if (!taxi::order(D[d].type, D[d].color, p.x, p.z, tier == SIDE, tier == SLOW)) { say("NO ROAD ANYWHERE NEAR YOU", true); return; }
    drv = d; last_[tier] = d; cost = f; gx = p.x; gz = p.z; snprintf(dest, sizeof dest, "%s", p.name); st = COMING; beat = asked = listened = 0; quiet = bailed = cops = said_ = catIn = cont = false; talkT = 0; gapT = 0; talk(D[d].coming); say("BOOKED. NO TAKING IT BACK", false);
}
static void cancel() { taxi::cancel(); st = IDLE; mine = std::max(1.f, mine - 0.12f); char b[64]; snprintf(b, sizeof b, "CANCELED. %s TELLS EVERYBODY", who()); for (char *q = b; *q; q++) *q = (char)toupper(*q); say(b, true); }
static void basket() { if (!ui::active()) return; if (wallet::total() < 400) { say("YOU CAN'T AFFORD TO BE SORRY", true); return; } ledger::tag(ledger::TROUBLE); wallet::pay(400); mine = 3.6f; say("FORTY DRIVERS GOT A PEAR. ALL IS FORGIVEN", false); }
// ---------------------------------------------------------------- you and them
static void judge(int mineFor) {   // what they make of you, once they've seen what you made of them
    const Driver &d = D[drv]; float s = 4.1f + 0.3f * listened - (quiet ? 1.4f : 0) - (bailed ? 1.3f : 0) - (cops && d.tier != SIDE ? 1.5f : 0) + (catIn ? 0.4f : 0); const char *why = 0; if (mineFor == 6) s += 1.2f; else if (mineFor <= 2) { s -= 1.6f; why = "I saw what you gave me."; }
    if (!why) { if (cops && d.tier != SIDE) why = "Came with police."; else if (bailed) why = "Got out at a light. Didn't say bye."; else if (quiet) why = d.bad; else if (catIn) why = "Five stars for the cat. The rest is the cat's too."; } const int g = std::max(1, std::min(5, (int)(s + 0.5f))); if (quiet && g >= 4) why = "Paid me to stop talking. Fine."; if (!why) why = g >= 4 ? d.good : d.bad; trips++; if (listened >= 3 && !(heard >> drv & 1)) { heard |= 1 << drv; if (heard == (1 << ND) - 1) { wallet::earn(5000); showPopup("TWELVE DRIVERS, TWELVE LIVES. THEY HAD A WHIP-ROUND: +$5000"); audio::win(2); } } mine = clampf(mine + (g - mine) * (trips < 6 ? 0.24f : 0.14f), 1, 5);
    char b[120]; snprintf(b, sizeof b, "Gave you %d star%s. \"%s\"", g, g == 1 ? "" : "s", why); talk(b); bub.life = 5.5f; if (g >= 4) audio::win(0); st = IDLE;
    if (getenv("SF_LOG")) { printf("RIDEME %s gave %d, you're on %.2f after %d, heard %x, money %d\n", d.name, g, mine, trips, heard, wallet::total()); fflush(stdout); }
}
static int tip_ = 0; static float askIn = -1;
static void rated(int i) { static const int V[] = {6, 5, 3, 1}; const int v = i < 0 ? 5 : V[std::min(3, i)]; if (v == 6) { ledger::tag(ledger::OTHER); wallet::charge(tip_); } if (v == 1) showPopup("ONE STAR. HARSH. FAIR"); judge(v); }
static void rate() {
    tip_ = std::max(2, cost / 5); char n[24]; snprintf(n, sizeof n, "%s", who()); for (char *q = n; *q; q++) *q = (char)toupper(*q); char t[48]; snprintf(t, sizeof t, "HOW WAS %s?", n); static const char *L[] = {"FIVE STARS, AND A TIP", "FIVE STARS", "THREE STARS. IT MOVED", "ONE STAR. REPORT THE SMELL"}; std::vector<act::Item> it;
    for (int i = 0; i < 4; i++) { act::Item a; snprintf(a.label, sizeof a.label, "%s", L[i]); if (!i) snprintf(a.right, sizeof a.right, "$%d", tip_); else a.right[0] = 0; a.enabled = i || wallet::total() >= tip_; it.push_back(a); } act::openMenu(t, it, rated, "X SEND IT   O FIVE, WHATEVER");
}
void on(Ev e) {
    if (drv < 0) return; const Driver &d = D[drv]; char b[96], n[24]; snprintf(n, sizeof n, "%s", d.name); for (char *q = n; *q; q++) *q = (char)toupper(*q);
    switch (e) {
    case HERE: st = WAITING; snprintf(b, sizeof b, "%s'S HERE", n); showPopup(b); break;
    case ABOARD: st = RIDING; gapT = 4.2f; catIn = kirby::inside() || kirby::coming(); talk(d.hello); break;
    case BORED: st = IDLE; snprintf(b, sizeof b, "%s GOT TIRED OF WAITING", n); showPopup(b); mine = std::max(1.f, mine - 0.2f); break;
    case SCARED: st = IDLE; snprintf(b, sizeof b, "%s SAW THE POLICE AND CANCELED", n); showPopup(b); break;
    case LOST: st = IDLE; snprintf(b, sizeof b, "%s WON'T BE FINISHING THIS ONE", n); showPopup(b); break;
    case COPS: if (!cops) { cops = true; talk("Is that for you? Out. Get out. I've got a rating to think about."); } break;
    case RUNFORIT: if (!cops) { cops = true; cost += cost / 2; talk(d.tier == SIDE && !strcmp(d.name, "Old Pete") ? "Sirens! Just like my wedding! That's extra, mind." : "COPS! YES! That's extra! HOLD ON!"); } break;
    case BAILED: bailed = true;   // fall through
    case DONE: if (st == RIDING) { if (!bailed && !quiet) talk(d.bye); said_ = true; st = RATING; askIn = 1.1f; } break;
    }
}
void said(int f) { char b[64]; snprintf(b, sizeof b, "RIDE ME -$%d", f); showPopup(b); }
void update(float dt) {
    t_ += dt; bub.t += dt; if (noteT > 0) noteT -= dt; if (shake > 0) shake -= dt; if (askIn > 0 && (askIn -= dt) <= 0) { if (act::modal() || ui::active() || P.downT > 0 || !playing()) askIn = 0.3f; else { askIn = -1; rate(); } } if (st != IDLE && st != RATING && !taxi::ordered()) { if (st == RIDING || st == COMING || st == WAITING) st = IDLE; } if (st != RIDING || quiet || P.car < 0 || (cops && police::stars() > 0)) return;
    if (kirby::inside()) catIn = true; if (bub.t < bub.life) return; if (cont) { cont = false; gapT = std::max(gapT, 2.2f); }   // that's that one done
    if ((gapT -= dt) > 0) return; if (beat >= 4) return; talk(D[drv].b[beat].say, true); beat++; gapT = clampf(hypotf(gx - P.x, gz - P.z) / 11.f / (5.f - beat + 1) - 8.f, 2.4f, 13.f);   // spread over the trip
}
bool keys(const Input &in) {   // true: it was ours
    if (st != RIDING || quiet || !bub.q || bub.t > bub.life || bub.t < 0.35f) return false; const Driver &d = D[drv]; if (in.pressed & B_SQUARE) { listened++; bub.q = false; talk(d.b[beat - 1].more); cont = true; return true; }
    if (in.pressed & B_CIRCLE) { quiet = true; talk(d.shh); return true; } return false;
}
// ---------------------------------------------------------------- faces
struct Face { RGB skin, hair, top; int style, extra; };
static const Face F[ND] = {{{246, 208, 176}, {122, 84, 50}, {70, 110, 190}, 0, 7}, {{232, 190, 160}, {226, 226, 236}, {190, 120, 200}, 2, 1}, {{238, 200, 168}, {70, 60, 60}, {90, 96, 92}, 4, 2}, {{196, 142, 104}, {60, 34, 80}, {120, 60, 150}, 1, 5}, {{222, 170, 132}, {190, 150, 90}, {230, 90, 50}, 0, 4}, {{166, 112, 78}, {34, 26, 30}, {210, 190, 150}, 2, 1},
    {{112, 74, 54}, {24, 20, 24}, {120, 30, 70}, 0, 3}, {{236, 220, 208}, {176, 176, 186}, {34, 32, 42}, 3, 1}, {{240, 196, 160}, {240, 120, 40}, {40, 40, 50}, 1, 6}, {{228, 186, 158}, {236, 236, 240}, {150, 130, 90}, 3, 6}, {{244, 200, 160}, {230, 196, 110}, {250, 250, 250}, 0, 2}, {{250, 218, 196}, {236, 200, 120}, {200, 40, 90}, 1, 8}};
void drawFace(int f, float x, float y, float r) {
    const Face &q = F[std::max(0, std::min(ND - 1, f))]; const float s = r / 20; static VtxVec v; v.clear();   // one go at the graphics chip, not forty
    auto O = [&](float a, float b, float k, RGB c) { hud::bCircle(v, x + a * s, y + b * s, k * s, c, 255, k > 8 ? 24 : 14); }; auto B = [&](float a, float b, float w, float h, RGB c) { const float x0 = x + a * s, y0 = y + b * s; hud::bQuad(v, x0, y0, x0 + w * s, y0, x0 + w * s, y0 + h * s, x0, y0 + h * s, c, 255); }; const RGB ink = hud::INK;
    hud::bCircle(v, x, y, r + 2.5f, ink, 255, 28); hud::bCircle(v, x, y, r, PALE, 255, 28); if (q.style == 1) { O(0, 0, 12.5f, q.hair); B(-12.5f, 0, 25, 12, q.hair); } if (q.style == 2) O(0, -13.5f, 5, q.hair);
    { for (int i = 0; i < 18; i++) { const float a0 = PI * i / 18, a1 = PI * (i + 1) / 18; auto pt = [&](float a) { const float R = r - 0.5f, cx = cosf(a) * R * 0.72f, cy = std::min(sinf(a) * R, sqrtf(std::max(0.f, R * R - cx * cx))); return std::pair<float, float>(x + cx, y + std::max(r * 0.42f, cy)); }; const auto p = pt(a0), w = pt(a1); v.push_back({x, y + r * 0.42f, 0, 0, 0, q.top.r, q.top.g, q.top.b, 255}); v.push_back({p.first, p.second, 0, 0, 0, q.top.r, q.top.g, q.top.b, 255}); v.push_back({w.first, w.second, 0, 0, 0, q.top.r, q.top.g, q.top.b, 255}); } }
    B(-3, 4, 6, 7, mix(q.skin, rgb(80, 30, 30), 0.25f)); O(0, -1, 9.6f, q.skin); O(-9.4f, 0, 2, q.skin); O(9.4f, 0, 2, q.skin);
    if (q.style == 0 || q.style == 1 || q.style == 2) { O(-4.5f, -8, 5, q.hair); O(4.5f, -8, 5, q.hair); O(0, -9, 5.4f, q.hair); B(-9.4f, -8, 18.8f, 3.4f, q.hair); } if (q.style == 3) { B(-10, -3, 2.4f, 5, q.hair); B(7.6f, -3, 2.4f, 5, q.hair); } if (q.style == 4) { O(0, -7, 8.6f, q.hair); B(-10, -7, 20, 4, q.skin); B(-10, -8, 24, 3, mix(q.hair, rgb(0, 0, 0), 0.3f)); }
    if (q.extra != 2 && q.extra != 6) { O(-3.6f, 0, 1.5f, ink); O(3.6f, 0, 1.5f, ink); } const bool open = bub.f == f && bub.t < bub.life * 0.8f && sinf(bub.t * 21) > 0; if (open) O(0, 5, 2.4f, rgb(110, 30, 40)); else B(-3, 4.4f, 6, 1.3f, rgb(120, 50, 50));
    switch (q.extra) { case 1: for (int e = -1; e <= 1; e += 2) { O(e * 3.9f, 0, 3.5f, ink); O(e * 3.9f, 0, 2.7f, rgb(226, 240, 250)); O(e * 3.9f, 0, 1.3f, ink); } B(-1, -0.6f, 2, 1.1f, ink); break; case 2: B(-8, -2.4f, 7, 4.6f, ink); B(1, -2.4f, 7, 4.6f, ink); B(-8, -2.4f, 16, 1.4f, ink); B(-6.6f, -1.6f, 2, 1.2f, rgb(150, 150, 170)); B(2.4f, -1.6f, 2, 1.2f, rgb(150, 150, 170)); break;
    case 3: B(-4.4f, 2.4f, 8.8f, 1.7f, q.hair); break; case 4: B(-5, 2.2f, 10, 2, q.hair); O(0, 11, 1.8f, rgb(230, 230, 240)); break; case 5: O(-9.6f, 4, 2, rgb(255, 206, 80)); O(9.6f, 4, 2, rgb(255, 206, 80)); O(0, -4.4f, 1.3f, rgb(90, 220, 220)); break;
    case 6: B(-9.8f, -4, 19.6f, 6.4f, ink); B(-8.2f, -2.8f, 7.4f, 4.2f, rgb(255, 196, 70)); B(0.8f, -2.8f, 7.4f, 4.2f, rgb(255, 196, 70)); break; case 7: B(-10.6f, -4, 2.6f, 7, ink); B(8, -4, 2.6f, 7, ink); B(-9, -12.6f, 18, 1.8f, ink); break; case 8: for (int i = -1; i <= 1; i++) hud::bQuad(v, x + (i * 4.6f) * s, y - 17 * s, x + (i * 4.6f) * s, y - 17 * s, x + (i * 4.6f + 2.6f) * s, y - 10 * s, x + (i * 4.6f - 2.6f) * s, y - 10 * s, rgb(255, 206, 70), 255); B(-7, -11, 14, 2.6f, rgb(255, 206, 70)); break; }
    drawArrays(v.data(), (int)v.size());
}
static void star(float x, float y, float r, RGB c, float fill = 1) {   // part-filled from the left
    static VtxVec v; v.clear(); for (int i = 0; i < 5; i++) { const float a = -PI / 2 + i * 2 * PI / 5, b = a + PI / 5, e = a - PI / 5, q = r * 0.46f; const float cx = x + cosf(a) * r; const RGB k = (cx - (x - r)) / (2 * r) <= fill + 0.001f ? c : rgb(120, 96, 104); hud::bQuad(v, x, y, x + cosf(e) * q, y + sinf(e) * q, x + cosf(a) * r, y + sinf(a) * r, x + cosf(b) * q, y + sinf(b) * q, k, 255); } drawArrays(v.data(), (int)v.size());
}
static void starRow(float x, float y, float r, float v, RGB c) { for (int i = 0; i < 5; i++) { star(x + i * r * 2.25f, y + 1.5f, r + 2, hud::INK); star(x + i * r * 2.25f, y, r, c, clampf(v - i, 0, 1)); } }
// ---------------------------------------------------------------- him talking, over the street
void hud(float) {
    const float open = clampf(bub.t / 0.18f, 0, 1), out = clampf((bub.life - bub.t) / 0.25f, 0, 1); if (bub.t > bub.life || bub.f < 0) return; char row[3][72]; const float s = 2.05f; static bool tight = false; if (bub.t < 0.05f || texts::showing()) tight = texts::showing(); const float w = tight ? 372 : 470; const int n = chatWrap(bub.s, s, w - 98, row, 3);   // (the girls' messages come up on the right: make room)
    const Driver &d = D[bub.f]; const bool q = bub.q && st == RIDING && !quiet; const float h = 34 + n * 21 + (q ? 28 : 0), x = tight ? 248 : 480 - w / 2 + 16, y = SCREEN_H - 62 - h - 8 * hud::easeBack(open) + (1 - out) * 10; const uint8_t a = (uint8_t)(255 * std::min(open, out));
    begin2D(); hud::round2D(x + 3, y + 5, w, h, 14, rgb(0, 0, 0), (uint8_t)(a * 0.35f)); hud::round2D(x - 3, y - 3, w + 6, h + 6, 16, hud::INK, a); hud::round2D(x, y, w, h, 14, rgb(255, 246, 250), a); hud::round2D(x, y, 78, h, 14, PINK, a); rect2D(x + 58, y, 20, h, PINK, a); if (a > 200) drawFace(bub.f, x + 39, y + h / 2, 27);
    chat2D(x + 90, y + 8, d.name, 1.8f, DEEP, a); { const float nx = x + 98 + chatWidth(d.name, 1.8f); star(nx + 6, y + 15, 7, rgb(255, 176, 40)); char b[8]; snprintf(b, sizeof b, "%.1f", d.stars); text2D(nx + 17, y + 10, b, 1.5f, rgb(130, 96, 110), a, 0, false); } for (int i = 0; i < n; i++) chat2D(x + 90, y + 28 + i * 21, row[i], s, hud::INK, a);
    if (q) { const float by = y + h - 17; hud::buttonGlyph(x + 102, by, hud::BG_SQ, 1.6f, a); text2D(x + 120, by - 7, "GO ON", 1.8f, rgb(40, 126, 62), a, 0, false); hud::buttonGlyph(x + 204, by, hud::BG_CIRC, 1.6f, a); text2D(x + 222, by - 7, "SHH", 1.8f, rgb(190, 50, 50), a, 0, false); const float k = clampf(1 - bub.t / bub.life, 0, 1); rect2D(x + 290, by - 2, w - 310, 4, rgb(240, 214, 224), a); rect2D(x + 290, by - 2, (w - 310) * k, 4, PINK, a); } end2D();
}
// ---------------------------------------------------------------- the app
bool menu(const Input &in) {
    const uint32_t p = in.pressed; static float rep = 0; static double was = -9; const double now = plat_time(); if (now - was > 0.4 || placesDay != day || places.empty()) { gather(); } was = now; int mv = p & B_UP ? -1 : p & B_DOWN ? 1 : 0, sd = p & B_LEFT ? -1 : p & B_RIGHT ? 1 : 0; { const bool ud = fabsf(in.ly) >= fabsf(in.lx); if (const int q = stickRep(ud ? in.ly : in.lx, rep)) (ud ? mv : sd) = q; }
    if (booked()) { if (p & B_SQUARE) { cancel(); return true; } return false; } if (st == RIDING) return false; const int n = (int)places.size(); if (!n) return false; if (mv) { cur = (cur + mv + n) % n; audio::ui(0); } if (sd) { tier = (tier + sd + NT) % NT; audio::ui(5); } if (p & B_CROSS) { book(); return true; } if ((p & B_SQUARE) && mine < 3.2f) { basket(); return true; } return false;
}
static const float X = 28, Y = 82, W = 904, H = 414;
static void mapOf(float x, float y, float w, float h, float ax, float az, float bx, float bz, bool route) {   // the city between here and there, and the way round it
    const float pad = 260, cx = (ax + bx) / 2, cz = (az + bz) / 2, span = std::min((float)world::SIZE, std::max(std::max(fabsf(ax - bx) + pad, (fabsf(az - bz) + pad) * w / h), 620.f)), K = w / span, hx = span / 2, hz = span * h / w / 2, x0 = clampf(cx, hx, world::SIZE - hx), z0 = clampf(cz, hz, world::SIZE - hz);
    rect2D(x - 4, y - 4, w + 8, h + 8, hud::INK); rect2D(x, y, w, h, rgb(122, 196, 226)); const float S = world::SIZE, u0 = (x0 - hx) / S, u1 = (x0 + hx) / S, v0 = (z0 - hz) / S, v1 = (z0 + hz) / S; glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, world::minimap()); Vtx q[6] = {{x, y, 0, u0, v0, 255, 255, 255, 255}, {x + w, y, 0, u1, v0, 255, 255, 255, 255}, {x + w, y + h, 0, u1, v1, 255, 255, 255, 255}, {x, y, 0, u0, v0, 255, 255, 255, 255}, {x + w, y + h, 0, u1, v1, 255, 255, 255, 255}, {x, y + h, 0, u0, v1, 255, 255, 255, 255}}; drawArrays(q, 6); glDisable(GL_TEXTURE_2D);
    auto at = [&](float wx, float wz, float &sx, float &sy) { sx = clampf(x + w / 2 + (wx - x0) * K, x + 8, x + w - 8); sy = clampf(y + h / 2 + (wz - z0) * K, y + 8, y + h - 8); }; float ux, uy, vx, vy; at(ax, az, ux, uy); at(bx, bz, vx, vy);
    if (route) { static std::vector<V3> path; static float was[4] = {0, 0, 0, 0}; const float now[4] = {ax, az, bx, bz}; bool same = true; for (int i = 0; i < 4; i++) if (fabsf(now[i] - was[i]) > 6) same = false; if (!same) { memcpy(was, now, sizeof was); gps::line(ax, az, bx, bz, path); } static VtxVec B; B.clear(); for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i + 1 < path.size(); i++) { float a0, b0, a1, b1; at(path[i].x, path[i].z, a0, b0); at(path[i + 1].x, path[i + 1].z, a1, b1); const float dx = a1 - a0, dy = b1 - b0, l = sqrtf(dx * dx + dy * dy); if (l < 0.01f) continue; const float r = pass ? 2.6f : 4.8f, nx = -dy / l * r, ny = dx / l * r, ex = dx / l * r * 0.6f, ey = dy / l * r * 0.6f; hud::bQuad(B, a0 + nx - ex, b0 + ny - ey, a1 + nx + ex, b1 + ny + ey, a1 - nx + ex, b1 - ny + ey, a0 - nx - ex, b0 - ny - ey, pass ? PINK : hud::INK, 255); } if (!B.empty()) drawArrays(B.data(), (int)B.size()); }
    circle2D(ux, uy, 9, hud::INK, 255, 20); circle2D(ux, uy, 6.5f, rgb(255, 255, 255), 255, 20); circle2D(ux, uy, 3.5f, hud::ORANGE, 255, 16); const float by = vy - 13 - 3 * fabsf(sinf(t_ * 4)); hud::quad2D(vx - 9, by, vx + 9, by, vx + 1, by + 15, vx - 1, by + 15, hud::INK, 255); circle2D(vx, by, 10.5f, hud::INK, 255, 22); circle2D(vx, by, 8, PINK, 255, 22); circle2D(vx, by, 3, rgb(255, 255, 255), 255, 14);
}
static void head() {
    hud::panel2D(X, Y, W, H, 0, PINK, 255); for (int i = 0; i < 9; i++) hud::slant2D(X + 20 + i * 104, Y, 40, H, 0, rgb(255, 255, 255), 14); rect2D(X, Y, W, 58, DEEP); rect2D(X, Y + 58, W, 4, hud::INK); hud::comicText(X + 18, Y + 12, "RIDE ME", 5.0f, rgb(255, 255, 255), 255, 0.2f); text2D(X + 226, Y + 30, "EVERYBODY ELSE HAS", 1.7f, rgb(255, 196, 218), 255, 0.1f, false);
    char b[32]; snprintf(b, sizeof b, "%.1f", mine); text2D(X + W - 250, Y + 12, "YOU'RE A", 1.5f, rgb(255, 196, 218), 255, 0, false); text2D(X + W - 250, Y + 28, b, 2.9f, rgb(255, 255, 255), 255, 0.1f, false); starRow(X + W - 176, Y + 36, 12, mine, rgb(255, 214, 70)); snprintf(b, sizeof b, "%d RIDE%s   HEARD OUT %d/%d", trips, trips == 1 ? "" : "S", __builtin_popcount(heard), ND); text2D(X + W - 282 - textWidth(b, 1.5f), Y + 31, b, 1.5f, rgb(255, 196, 218), 255, 0, false);
}
static void rides() {   // the one you've booked
    const Driver &d = D[drv]; Car *c = taxi::ordered(); const float cx = X + 20, cy = Y + 82, cw = 392; rect2D(cx - 4, cy - 4, cw + 8, 248, hud::INK); rect2D(cx, cy, cw, 240, rgb(255, 246, 250)); drawFace(drv, cx + 62, cy + 62, 46); char n[24]; snprintf(n, sizeof n, "%s", d.name); for (char *q = n; *q; q++) *q = (char)toupper(*q); kit::put(cx + 124, cy + 16, n, 3.8f, cw - 140, hud::INK, 0.1f); starRow(cx + 134, cy + 62, 9, d.stars, rgb(255, 176, 40)); char b[64]; snprintf(b, sizeof b, "%.1f   %s RIDES", d.stars, kit::cash(d.trips) + 1); text2D(cx + 236, cy + 56, b, 1.6f, rgb(130, 96, 110), 255, 0, false);
    { char row[3][72]; const int k = chatWrap(d.bio, 2.0f, cw - 140, row, 3); for (int i = 0; i < k; i++) chat2D(cx + 124, cy + 80 + i * 21, row[i], 2.0f, rgb(90, 66, 80)); } rect2D(cx + 16, cy + 132, cw - 32, 2, rgb(240, 214, 224)); text2D(cx + 18, cy + 146, "GOING TO", 1.4f, rgb(160, 120, 138), 255, 0, false); kit::put(cx + 18, cy + 162, dest, 2.5f, cw - 130, hud::INK); text2D(cx + cw - 96, cy + 146, "COSTING", 1.4f, rgb(160, 120, 138), 255, 0, false); kit::putR(cx + cw - 16, cy + 162, kit::cash(cost), 2.7f, 110, kit::GOOD);
    const float dd = c ? hypotf(c->x - P.x, c->z - P.z) : 0; if (st == RIDING) snprintf(b, sizeof b, "YOU'RE IN IT"); else if (st == WAITING || !c) snprintf(b, sizeof b, "OUTSIDE. WAITING. SIGHING"); else snprintf(b, sizeof b, "%d SECOND%s AWAY", std::max(1, (int)(dd / 9)), dd < 18 ? "" : "S"); rect2D(cx, cy + 200, cw, 40, hud::INK); kit::putC(cx + cw / 2, cy + 211, b, 2.5f, cw - 20, st == WAITING ? rgb(255, 214, 70) : rgb(255, 255, 255), 0.1f);
    { char row[2][72]; const int k = chatWrap(st == RIDING ? d.hello : d.coming, 2.0f, cw - 40, row, 2); const float h = 20 + k * 21, y = cy + 268; hud::round2D(cx - 3, y - 3, cw - 20 + 6, h + 6, 15, hud::INK, 255); hud::quad2D(cx + 26, y - 13, cx + 30, y - 13, cx + 52, y, cx + 22, y, hud::INK, 255); hud::round2D(cx, y, cw - 20, h, 13, rgb(255, 255, 255), 255); hud::quad2D(cx + 30, y - 7, cx + 31, y - 7, cx + 46, y + 2, cx + 27, y + 2, rgb(255, 255, 255), 255); for (int i = 0; i < k; i++) chat2D(cx + 16, y + 9 + i * 21, row[i], 2.0f, hud::INK); }   // what they said
    end2D(); drawCarCard(d.type, d.color, X + 440, Y + 82, 444, 150, t_ * 0.7f); begin2D(); snprintf(b, sizeof b, "%s", CAR_TYPES[d.type].name); for (char *q = b; *q; q++) *q = (char)toupper(*q); hud::slant2D(X + 440, Y + 82, textWidth(b, 2.0f) + 30, 26, 6, hud::INK); text2D(X + 452, Y + 88, b, 2.0f, rgb(255, 255, 255), 255, 0.1f, false); mapOf(X + 440, Y + 250, 444, 148, P.x, P.z, gx, gz, true);
    if (st != RIDING) hud::drawPrompt(936, 512, "SQUARE: CANCEL, AND LIVE WITH IT", 1.8f, 255, 2);
}
void drawPage() {
    t_ += ui::covers() ? FRAME : 0; head(); if (st == COMING || st == WAITING || st == RIDING) { rides(); return; } if (places.empty()) gather(); const int n = (int)places.size(); if (cur < first) first = cur; if (cur > first + 8) first = cur - 8; if (cur >= n) cur = 0; const float lx = X + 18, ly = Y + 80, lw = 282;
    rect2D(lx - 4, ly - 4, lw + 8, 320, hud::INK); rect2D(lx, ly, lw, 312, rgb(255, 246, 250)); text2D(lx + 12, ly + 9, "WHERE TO?", 2.2f, DEEP, 255, 0.1f, false); for (int i = first; i < n && i < first + 9; i++) { const float y = ly + 32 + (i - first) * 30.5f; const bool s = i == cur; if (s) { hud::slant2D(lx - 6, y - 3, lw + 12, 32, 5, hud::INK); hud::slant2D(lx - 3, y, lw + 6, 26, 5, PINK); } char b[16]; hud::away(b, sizeof b, far_(places[i].x, places[i].z)); kit::put(lx + 12, y + 6, places[i].name, 1.95f, lw - 90, s ? rgb(255, 255, 255) : hud::INK, s ? 0.08f : 0); kit::putR(lx + lw - 10, y + 7, b, 1.6f, 66, s ? rgb(255, 226, 236) : rgb(160, 120, 138)); } if (first > 0) kit::arrow(lx + lw - 20, ly + 20, 6, 2, DEEP); if (first + 9 < n) kit::arrow(lx + lw - 20, ly + 305, 6, 3, DEEP);
    const Place &p = places[cur]; const Tier &t = TIERS[tier]; const float mx = X + 322, mw = 250; mapOf(mx, ly, mw, 312, P.x, P.z, p.x, p.z, true); const float rx = X + 596, rw = W - 596 - 20;
    for (int i = 0; i < NT; i++) { const float w = (rw - 4 * 4) / 5, x = rx + i * (w + 4); const bool s = i == tier, no = (mine < 3 && i != CHEAP) || (stars_() > 1 && i != SIDE); rect2D(x - 2, ly - 4 - (s ? 5 : 0), w + 4, 36 + (s ? 5 : 0), hud::INK); rect2D(x, ly - 2 - (s ? 5 : 0), w, 32 + (s ? 5 : 0), s ? rgb(255, 246, 250) : no ? rgb(140, 84, 106) : DEEP); kit::putC(x + w / 2, ly + 8 - (s ? 3 : 0), TIERS[i].name, 1.7f, w - 6, s ? hud::INK : no ? rgb(200, 160, 176) : rgb(255, 255, 255)); }
    int car = -1; { int c[4], k = 0; for (int i = 0; i < ND; i++) if (D[i].tier == tier) c[k++] = i; car = c[(int)(t_ / 3.2f) % k]; } end2D(); drawCarCard(D[car].type, D[car].color, rx, ly + 34, rw, 124, t_ * 0.7f); begin2D(); rect2D(rx - 3, ly + 161, rw + 6, 110, hud::INK); rect2D(rx, ly + 161, rw, 107, rgb(255, 246, 250)); { char b[32]; snprintf(b, sizeof b, tier == NORMAL ? "RIDE ME" : "RIDE ME %s", t.name); kit::put(rx + 12, ly + 169, b, 2.9f, rw - 24, hud::INK, 0.12f); } kit::put(rx + 12, ly + 196, t.line, 1.6f, rw - 24, rgb(90, 66, 80)); kit::put(rx + 12, ly + 212, t.line2, 1.35f, rw - 24, rgb(160, 120, 138));
    const char *why; const float m = surge(&why); const int f = fareOf(tier, far_(p.x, p.z)); const bool ok = wallet::total() >= f; kit::put(rx + 12, ly + 236, kit::cash(f), 3.6f, 150, ok ? kit::GOOD : kit::BAD); if (m > 1.01f) { char b[24]; snprintf(b, sizeof b, "SURGE %.1fX", m); const float k = 0.5f + 0.5f * sinf(t_ * 6); hud::slant2D(rx + rw - 118, ly + 238, 110, 24, 6, mix(rgb(226, 40, 40), rgb(255, 120, 40), k)); kit::putC(rx + rw - 61, ly + 243, b, 1.9f, 98, rgb(255, 255, 255), 0.1f); } else if (mine >= 4.8f) { hud::slant2D(rx + rw - 118, ly + 238, 110, 24, 6, rgb(40, 140, 76)); kit::putC(rx + rw - 61, ly + 243, "15% OFF", 1.9f, 98, rgb(255, 255, 255), 0.1f); }
    { const float sx = shake > 0 ? sinf(shake * 60) * 6 * shake / 0.3f : 0, by = ly + 280; rect2D(rx - 3 + sx, by - 3, rw + 6, 38, hud::INK); rect2D(rx + sx, by, rw, 32, noteT > 0 ? noteBad ? rgb(200, 44, 44) : rgb(40, 140, 76) : rgb(255, 214, 70)); rect2D(rx + sx, by, rw, 14, rgb(255, 255, 255), 40); const char *bt = noteT > 0 ? note : mine < 2 ? "YOUR RATING'S TOO LOW" : "RIDE ME"; kit::putC(rx + rw / 2 + sx, by + 8, bt, 2.5f, rw - 16, noteT > 0 ? rgb(255, 255, 255) : hud::INK, 0.1f); }
    if (why) kit::put(mx + 4, Y + H - 16, why, 1.5f, mw, rgb(255, 255, 255)); if (mine < 3.2f) hud::drawPrompt(936, 512, "X: BOOK IT   SQUARE: SEND EVERYBODY A FRUIT BASKET, $400", 1.8f, 255, 2); else hud::drawPrompt(936, 512, "UP/DOWN: WHERE   LEFT/RIGHT: WHAT IN   X: BOOK IT", 1.8f, 255, 2);
}
// ---------------------------------------------------------------- the books
void save(std::vector<uint8_t> &d) { auto put = [&](int v) { const uint8_t *p = (const uint8_t *)&v; d.insert(d.end(), p, p + 4); }; put(0x314D4452); put((int)(mine * 1000) | std::min(trips, 9999) << 16); put(heard); }
void load(const uint8_t *&p, const uint8_t *e) { mine = 4.2f; trips = heard = 0; askIn = -1; st = IDLE; drv = -1; bub.t = 99; bub.life = 0; quiet = false; places.clear(); int m, a, b; if (p + 12 > e) return; memcpy(&m, p, 4); if (m != 0x314D4452) return; memcpy(&a, p + 4, 4); memcpy(&b, p + 8, 4); p += 12; mine = clampf((a & 0xffff) / 1000.f, 1, 5); trips = a >> 16 & 0x7fff; heard = b & ((1 << ND) - 1); }
bool debug(const char *s) {
    float a, b; if (sscanf(s, "rideapp %f %f", &a, &b) == 2) { ui::openPDA(); ui::setTab(10); gather(); cur = std::min((int)a, (int)places.size() - 1); tier = (int)b; return true; } if (sscanf(s, "ridebook %f %f", &a, &b) == 2) { gather(); cur = std::min((int)a, (int)places.size() - 1); tier = (int)b; book(); return true; }
    if (sscanf(s, "ridewith %f", &a) == 1) { const int d = (int)a; for (int i = 0; i < ND; i++) if (i != d && D[i].tier == D[d].tier) last_[D[d].tier] = i; heard |= 0xfff & ~(1 << d); tier = D[d].tier; return true; } if (sscanf(s, "ridestars %f", &a) == 1) { mine = a; return true; }
    if (!strncmp(s, "ridestat", 8)) { Car *c = taxi::ordered(); printf("RIDESTAT st %d %s cost %d you %.2f rides %d beat %d heard %d quiet %d car %d mode %d d %.0f left %.0f sp %.1f money %d\n", st, drv >= 0 ? D[drv].name : "-", cost, mine, trips, beat, listened, quiet, c ? c->type : -1, c ? c->goMode : -1, c ? hypotf(c->x - P.x, c->z - P.z) : -1.f, hypotf(gx - P.x, gz - P.z), c ? fabsf(carSpeed(*c)) : 0.f, wallet::total()); fflush(stdout); return true; } return false;
}
}

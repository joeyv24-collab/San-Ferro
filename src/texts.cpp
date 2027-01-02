#include "texts.h"
#include "hud.h"
#include "audio.h"
#include "act.h"
#include "spot.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <algorithm>

namespace texts {
enum { NEATO, NYX, THIRD };
// ---------------------------------------------------------------- how each of them writes. Two or three ways to say everything
struct Voice { const char *key; const char *line[3][3]; };
static const Voice V[] = {
    {"HANG", {{"Hey, wanna meet up?", "You around? Come hang.", "Come find me. I'm buying."}, {"wanna hang???", "come outside im bored", "where r u. come here"}, {"Free? Meet me.", "Come and find me.", "You busy? Don't be."}}},
    {"HANG BOTH", {{"Hey, let's meet up.", "Everyone free? Meet me here.", 0}, {"GROUP HANG. no excuses", "everybody come here rn", 0}, {"Both of you. Here. Please.", "Let's meet. All of us.", 0}}},
    {"PULLING UP NOW", {{"I'm down. On my way.", "Sure. Getting my keys.", "On my way."}, {"omw!!!", "im down. already in the car lol", "yesss omw"}, {"On my way.", "Leaving now.", "I'm down."}}},
    {"ALMOST THERE", {{"Almost there.", "Two minutes. Parking here is a crime.", 0}, {"almost there!! only ran ONE red", "like 2 min ok", 0}, {"Almost there.", "Around the corner.", 0}}},
    {"IS HERE", {{"I'm here.", "Look up. That's me.", 0}, {"here!!", "thats me honking", 0}, {"Here.", "Behind you.", 0}}},
    {"ON MY WAY", {{"Coming.", "On my way.", 0}, {"omw!!", "coming!!", 0}, {"Coming.", "One second.", 0}}},
    {"TURNING AROUND", {{"Turning around.", 0, 0}, {"ok ok turning around", 0, 0}, {"Turning around.", 0, 0}}},
    {"COMING TO PICK YOU UP", {{"Stay there. I'll come and get you.", "On my way. Don't wander off.", 0}, {"taxi nyx is on the way", "omw, u owe me gas money", 0}, {"Stay put. Two minutes.", "Coming to get you.", 0}}},
    {"IS BRINGING THE CAR", {{"Got a car. Hold on.", 0, 0}, {"got wheels!! dont ask whose", 0, 0}, {"I have a car now.", 0, 0}}},
    {"CATCH YOU LATER", {{"Okay. See you at home.", 0, 0}, {"byeee. eat something", 0, 0}, {"See you later.", 0, 0}}},
    {"SEE YOU AT HOME", {{"See you at home.", 0, 0}, {"race u home", 0, 0}, {"See you there.", 0, 0}}},
    {"GO SELL", {{"Okay. I'll text you when it's done.", "On it. Be careful out there.", 0}, {"on it boss", "ooh ok going now", 0}, {"Consider it sold.", "On it.", 0}}},
    {"SELL HALF", {{"Almost there. Traffic is a nightmare.", "Nearly there. Nobody's following me.", 0}, {"almost there. got distracted by a taco truck", "2 blocks away!!", 0}, {"Almost there.", "I can see him. He looks nervous.", 0}}},
    {"SELL REROUTE", {{"Fine. Turning around.", 0, 0}, {"ughhh ok changing lanes", 0, 0}, {"Better idea. Going there.", 0, 0}}},
    {"SELL NOTHING", {{"I went all that way for nothing.", 0, 0}, {"he bought NOTHING. rude", 0, 0}, {"No sale.", 0, 0}}},
    {"GO FARM", {{"Sure. I like it there. It's quiet.", "Okay. Bringing gloves this time.", 0}, {"ugh fine. im gonna smell like it for a week", "ok but im picking the music", 0}, {"Fine. I'm good with scissors.", "On it.", 0}}},
    {"FARM HALF", {{"Halfway. My hands are green.", 0, 0}, {"half done. named one of the plants kevin", 0, 0}, {"Halfway.", 0, 0}}},
    {"GET DOWN", {{"Get down! I'm going!", "Somebody's shooting! Hold on!", 0}, {"THEYRE SHOOTING AT US", "omg hold ON", 0}, {"Heads down.", "Hold on. This will be fast.", 0}}},
    {"LOST THEM", {{"I think we lost them. Breathing again.", "Okay. Normal speed. Normal people.", 0}, {"WE LOST THEM did u see that", "lost em!! ok driving normal now", 0}, {"Gone. Slowing down.", "Lost them.", 0}}},
    {"WE'RE HERE", {{"We're here.", "This is us.", 0}, {"here!! 5 stars pls", "we made it and i only hit one thing", 0}, {"Here.", "We're here.", 0}}},
    {"HERE ALREADY", {{"We're here. I need a minute.", "Here. My hands are still shaking.", "Here. We never speak of this."}, {"HERE. new record", "here!! dont look at the bumper", "we r here. my soul is 2 blocks back"}, {"Here. You're welcome.", "Told you. Quick.", "Here. Fix your hair."}}},
    {"CUT CLOSE", {{"That mirror was already loose.", "I closed my eyes for that one.", "He had his whole face out the window."}, {"THREADED IT", "did u see his FACE", "no paint no crime"}, {"Plenty of room.", "He'll move.", "I've been in tighter dresses."}}},
    {"CUT SIDEWAYS", {{"I meant to do that.", "Don't clap. Hands on the dash.", "The back came round. I let it."}, {"SIDEWAYSSS", "im a professional (im not)", "smell that? thats the tires. mostly"}, {"That's how you take a corner.", "Lean with me.", "Smooth."}}},
    {"CUT AIR", {{"We left the ground. Nobody mentioned leaving the ground.", "My stomach's still up there.", 0}, {"WE FLEW. WE ACTUALLY FLEW", "ow my ass. worth it", 0}, {"Landed it.", "This city was built for this.", 0}}},
    {"CUT HIT", {{"That'll buff out.", "Nobody saw that.", "He came out of nowhere. Very slowly."}, {"that was already there", "oopsie", "insurance is a mindset"}, {"He shouldn't have been there.", "Cosmetic.", "That's coming out of your half."}}},
    {"HOLD ON!", {{"Fine. Hold on.", "Seatbelt. I'm serious.", "Don't look at the needle."}, {"FINALLY", "say less", "omg ok hold ur tits"}, {"Gladly.", "Shoes off. Hold these.", "I was hoping you'd say that."}}},
    {"EASING OFF", {{"Thank you. Slowing down.", 0, 0}, {"boooo. ok", 0, 0}, {"As you like.", 0, 0}}},
    {"SAW THE TROUBLE", {{"I was RIGHT there. Move over.", "Can't leave you alone for a minute.", 0}, {"u started without me???", "omg wait for me im helping", 0}, {"I was on a break.", "Of course it's you.", 0}}},
    {"BUMPED INTO YOU", {{"Oh! Hi. Yeah, let's go.", "You found me. What are we doing?", 0}, {"OMG hi!! ok im coming", "are u stalking me. good. lets go", 0}, {"There you are. I was bored.", "Fine. But you're buying.", 0}}},
    {"GOT YOUR BAG", {{"Got it. What's in here, bricks?", "I've got your bag.", "You dropped this."}, {"got ur bag!!", "finders keepers jk jk", "this is SO heavy"}, {"Got it.", "Your bag. My shoulder.", "I've carried worse."}}},
    {"ON IT - FILLING MY BAG", {{"On it. Filling my bag.", "I'll get the rest.", 0}, {"ooh ooh ooh mine", "bag open. arms open", 0}, {"On it.", "Keep them busy.", 0}}},
    {"GOT THE BAG", {{"Got the bag.", "I'll carry it.", 0}, {"got it!!", "mine now", 0}, {"Got it.", "I have it.", 0}}},
    {"BOTH HANDS FULL", {{"That's both my hands.", "Okay, I'm full.", 0}, {"both hands full. no high fives", "im a pack mule now", 0}, {"That's me full.", "Two. That's my limit.", 0}}},
    {"ON THE BAG", {{"I'll get it.", 0, 0}, {"on it!!", 0, 0}, {"Getting it.", 0, 0}}},
    {"LEAVING THE BAG", {{"Okay, leaving it.", 0, 0}, {"ok its the streets bag now", 0, 0}, {"Fine. It stays.", 0, 0}}},
    {"CAN'T GET THE BAG", {{"I can't get to that bag.", 0, 0}, {"cant reach it. short", 0, 0}, {"I can't get to it.", 0, 0}}},
    {"MY HANDS ARE FULL - 2 BAGS MAX", {{"My hands are full.", 0, 0}, {"i have TWO hands", 0, 0}, {"Two's my limit.", 0, 0}}},
    {"MY BAGS ARE FULL", {{"My bags are full.", 0, 0}, {"FULL. like full full", 0, 0}, {"That's me full.", 0, 0}}},
    {"THE SAFE'S YOURS", {{"Just the safe left. That one's yours.", 0, 0}, {"i dont do safes. u do safes", 0, 0}, {"The safe's all yours.", 0, 0}}},
    {"ALL YOURS", {{"All yours.", 0, 0}, {"take it take it take it", 0, 0}, {"All yours.", 0, 0}}},
    {"NEVER MIND", {{"Never mind. I'll do it.", 0, 0}, {"nvm i got it", 0, 0}, {"Leave it. I'll handle it.", 0, 0}}},
    {"BUSY", {{"In the middle of something. I'll come right after.", 0, 0}, {"busyyy. coming straight after", 0, 0}, {"Working. I'll come after.", 0, 0}}},
};
static const char *NAME(int w) { static char n[8][16]; const char *s = crew::name(w); int i = 0; char *o = n[w & 7]; for (; s[i] && i < 15; i++) o[i] = i ? (char)(s[i] >= 'A' && s[i] <= 'Z' ? s[i] + 32 : s[i]) : s[i]; o[i] = 0; return o; }

struct Msg { int who; float wait; char text[96]; };
struct Bub { Entry e; float t, y, type, gone; };   // gone: > 0 while it leaves
static std::vector<Msg> q; static std::vector<Bub> on; static std::vector<Entry> log_; static float idle = 0; static int unseen = 0; static float hush_ = 0;   // somebody's talking out loud, or a job's name is up: messages wait till they've finished
static bool hushed() { return story::speaking() || story::titled() || spot::talking(); }
void clear() { q.clear(); on.clear(); }
int count() { return (int)log_.size(); }
const Entry &entry(int back) { return log_[log_.size() - 1 - back]; }
int unread() { return unseen; } void readAll() { unseen = 0; }
bool showing() { return !on.empty() && hush_ < 0.5f; }

void send(int who, const char *text, float wait) { Msg m; m.who = who; m.wait = wait; snprintf(m.text, sizeof m.text, "%s", text); if (q.size() < 12) q.push_back(m); }
static void sentence(const char *s, char *o, size_t n) {   // an all-caps callout as somebody would type it
    size_t i = 0; bool up = true; for (; s[i] && i + 1 < n; i++) { char c = s[i]; if (c >= 'A' && c <= 'Z') { bool lone = c == 'I' && (i == 0 || s[i - 1] == ' ') && (!s[i + 1] || s[i + 1] == ' ' || s[i + 1] == '\''); if (!up && !lone) c += 32; up = false; } if (c == '.' || c == '!' || c == '?' || c == '-') up = c != '-'; o[i] = c; }
    o[i] = 0;
}
static void note(int who, const char *key) { plat_log("text: %s: %s", crew::name(who), key); if (getenv("SF_LOG")) { printf("POPUP: %s: %s\n", crew::name(who), key); fflush(stdout); } }
void say(int who, const char *key, float wait) {
    if (who < 0 || who >= econ::CREW) return; note(who, key); static int turn = 0; turn++;
    for (auto &v : V) if (!strcmp(v.key, key)) { int n = 0; while (n < 3 && v.line[who % 3][n]) n++; send(who, v.line[who % 3][(turn * 7 + rand()) % std::max(1, n)], wait); return; }
    char b[96]; sentence(key, b, sizeof b); send(who, b, wait);
}
void fact(int who, const char *key, float wait, const char *fmt, ...) { note(who, key); char b[96]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); send(who, b, wait); }

static const float SIZE = 2.15f, LINE = 21, MAXW = 286, RIGHT = SCREEN_W - 14;   // everything sits against the right-hand edge, hers and yours: the colour says who's talking
static float BOTTOM = SCREEN_H - 20; void floor(float y) { BOTTOM = std::min((float)SCREEN_H - 20, y); }   // buttons to press go underneath
struct Shape { char row[3][72]; int n; float w, h; };
static void shape(const Entry &e, Shape &s) {
    s.n = chatWrap(e.text, SIZE, MAXW, s.row, 3); float w = chatWidth(NAME(e.who), 1.75f) + 62; for (int i = 0; i < s.n; i++) w = std::max(w, chatWidth(s.row[i], SIZE)); s.w = w + 28; s.h = 36 + s.n * LINE + 6;
}
void update(float dt) {
    for (auto &b : on) { b.t += dt; if (b.gone > 0) b.gone += dt; }
    hush_ = approach(hush_, hushed() ? 1.f : 0.f, 7 * dt); if (hush_ > 0) {   // old news by the time they've finished? Then it's on the phone, and that's all
        for (size_t i = 0; i < q.size();) { Msg &m = q[i]; if ((m.wait -= dt) < -7) { Entry e; e.who = m.who; e.day = day; e.min = minutes; memcpy(e.text, m.text, sizeof e.text); log_.push_back(e); if (log_.size() > 40) log_.erase(log_.begin()); unseen++; q.erase(q.begin() + i); } else i++; }
        on.erase(std::remove_if(on.begin(), on.end(), [](const Bub &b) { return b.gone > 0.18f; }), on.end()); return;
    }
    if (!q.empty()) {
        idle = 0; Msg &m = q.front(); if ((m.wait -= dt) <= 0) {
            Bub b; b.e.who = m.who; b.e.day = day; b.e.min = minutes; memcpy(b.e.text, m.text, sizeof b.e.text); b.t = 0; b.y = -1; b.gone = 0; b.type = m.who == econ::who ? 0 : 0.55f;
            int live = 0; for (auto &o : on) live += o.gone <= 0; for (auto &o : on) if (live >= 2 && o.gone <= 0) { o.gone = 0.001f; live--; }
            on.push_back(b); log_.push_back(b.e); if (log_.size() > 40) log_.erase(log_.begin()); unseen++; q.erase(q.begin()); audio::text(m.who == econ::who);
            if (!q.empty()) q.front().wait = std::max(q.front().wait, 1.15f + strlen(b.e.text) * 0.012f);
        }
    } else if (!on.empty()) { idle += dt; if (idle > 5.5f) for (auto &b : on) if (b.gone <= 0) b.gone = 0.001f; }
    on.erase(std::remove_if(on.begin(), on.end(), [](const Bub &b) { return b.gone > 0.18f; }), on.end());
}
static float topY = BOTTOM;
float top() { return !showing() ? (float)SCREEN_H : topY; }
void draw(float dt) {
    topY = BOTTOM; if (on.empty() || hush_ >= 1) return; const float there = 1 - hush_; float y = BOTTOM; Shape s[4]; int n = 0; float px[4], py[4], pa[4]; int first = std::max(0, (int)on.size() - 4);
    for (int i = (int)on.size() - 1; i >= first; i--) { shape(on[i].e, s[i - first]); if (on[i].gone > 0) { if (on[i].y < 0) on[i].y = y - s[i - first].h; continue; } float t = y - s[i - first].h; Bub &b = on[i]; b.y = b.y < 0 ? t + 26 : b.y + (t - b.y) * clampf(18 * dt, 0, 1); y = t - 8; }
    topY = y;
    begin2D();
    for (int i = first; i < (int)on.size(); i++) {
        Bub &b = on[i]; Shape &h = s[i - first]; bool mine = b.e.who == econ::who; float in = hud::easeBack(clampf(b.t / 0.2f, 0, 1)), out = b.gone > 0 ? 1 - b.gone / 0.18f : 1, k = clampf(b.t / 0.12f, 0, 1) * out * there; uint8_t a = (uint8_t)(255 * k);
        bool typing = b.t < b.type; float w = h.w, x = RIGHT - w, yy = b.y - (1 - out) * 14; x += (1 - in) * 40;
        RGB bg = mine ? hud::ORANGE : rgb(248, 243, 236), fg = mine ? rgb(255, 255, 255) : hud::INK;
        hud::round2D(x + 2, yy + 4, w, h.h, 13, rgb(8, 4, 20), (uint8_t)(a * 0.32f)); hud::round2D(x, yy, w, h.h, 13, bg, (uint8_t)(a * (mine ? 0.9f : 0.84f)));
        // a small tail on the bottom corner nearest whoever's writing
        if (mine) hud::quad2D(x + w - 15, yy + h.h - 1, x + w - 1, yy + h.h - 12, x + w + 5, yy + h.h + 6, x + w + 5, yy + h.h + 6, bg, (uint8_t)(a * 0.9f)); else hud::quad2D(x + 15, yy + h.h - 1, x + 1, yy + h.h - 12, x - 5, yy + h.h + 6, x - 5, yy + h.h + 6, bg, (uint8_t)(a * 0.84f));
        const char *nm = NAME(b.e.who); float nw = chatWidth(nm, 1.75f), ax = mine ? x + w - 20 : x + 20, ay = yy + 18, nx = mine ? ax - 20 - nw : ax + 20; RGB dim = mine ? rgb(255, 232, 214) : rgb(104, 92, 122);
        chat2D(nx, yy + 8, nm, 1.75f, dim, a); rect2D(mine ? x + 14 : ax + 19, yy + 26, mine ? ax - 19 - x - 14 : x + w - 14 - ax - 19, 1.6f, dim, (uint8_t)(a * 0.75f));
        if (typing) for (int d = 0; d < 3; d++) circle2D(x + 24 + d * 15, yy + 47 - 3 * std::max(0.f, sinf(b.t * 14 - d * 0.9f)), 4.2f, dim, a, 12);
        else for (int r = 0; r < h.n; r++) chat2D(x + 14, yy + 36 + r * LINE, h.row[r], SIZE, fg, a);
        px[i - first] = ax; py[i - first] = ay; pa[i - first] = k; n = i - first + 1;
    }
    end2D();
    for (int i = 0; i < n; i++) if (pa[i] > 0.5f) drawFace(on[first + i].e.who, px[i], py[i], 14, crew::color(on[first + i].e.who));
}
}

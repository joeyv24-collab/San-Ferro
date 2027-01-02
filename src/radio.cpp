#include "act.h"
#include "radio.h"
#include "audio.h"
#include "game.h"
#include "hud.h"
#include <math.h>
#include <string.h>

namespace radio {
static const RGB TINT[8] = {rgb(150, 176, 214), rgb(190, 96, 230), rgb(255, 92, 158), rgb(240, 74, 52), rgb(250, 182, 60), rgb(70, 214, 226), rgb(150, 222, 70), rgb(255, 128, 110)};   // a colour for each station
static float adT = 34, adOn = 0; static const char *ad = 0; static int adSt = 0; static float t_ = 0;
bool riding() { return P.car >= 0 && !isBoat(cars[P.car].type) && cars[P.car].type != CAR_TRAM && !isPedal(cars[P.car].type) && !P.hide && audio::stationCount() > 0; }
RGB tint(int s) { return s >= 0 && s < 8 ? TINT[s] : rgb(150, 140, 130); }
float beat(int i) { return fabsf(sinf(t_ * (5.1f + i * 1.7f) + i * 1.9f)) * (0.55f + 0.45f * sinf(t_ * 2.3f + i)); }
void update(const Input &in, float dt) {
    (void)in; if (!riding() || story::active()) { adOn = 0; return; }   // not over somebody's job
    if (audio::stationNow() < 0 || police::stars() > 0) { adOn = 0; return; }
    if (adOn > 0) adOn -= dt; else if ((adT -= dt) <= 0) { adT = 75; ad = audio::advert(adSt); adOn = ad ? 6.5f : 0; }
}
void draw(float dt) {
    static float in_ = 0, len = 0; static const char *name = "", *line = "", *by = ""; float t = 0; const bool on = audio::radioCard(name, line, by, t) && P.car >= 0; t_ += dt; in_ = clampf(in_ + (on && t > 0.25f ? dt * 5 : -dt * 5), 0, 1); const int st = audio::stationNow(); const RGB c = tint(st);
    if (in_ > 0.01f) {
        const bool hint = !(wheels::used & 4); char b[80]; snprintf(b, sizeof b, *by ? "%s - %s" : "%s", line, by); const float w = std::max(std::max(textWidth(name, 2.6f), textWidth(b, 1.5f)) + 78, 250.f), x = SCREEN_W / 2 - w / 2, y = (story::active() || events::active() || jobs::active() || heists::active() ? 104 : 52) - 140 * (1 - hud::easeOut(in_)); (void)len;
        hud::slant2D(x + 5, y + 5, w, 48, 9, rgb(0, 0, 0), 110); hud::slant2D(x - 3, y - 3, w + 6, 54, 10, hud::INK, 245); hud::slant2D(x, y, w, 48, 9, rgb(37, 30, 26), 245); hud::slant2D(x, y, 44, 48, 9, c, 255);
        for (int i = 0; i < 5; i++) { const float h = st < 0 ? 3 : 6 + 24 * beat(i); rect2D(x + 8 + i * 6, y + 40 - h, 4, h, hud::INK, 235); }   // the needle's dancing
        text2D(x + 54, y + 5, name, 2.6f, c, 255, 0, false); text2D(x + 55, y + 31, b, 1.5f, rgb(236, 224, 200), 255, 0, false); if (hint) hud::drawPrompt(SCREEN_W / 2, y + 60, "DPAD DOWN: ALL THE STATIONS", 1.4f, 255, 1);
    }
    static float ai = 0; ai = clampf(ai + (adOn > 0.3f && in_ < 0.02f ? dt * 4 : -dt * 4), 0, 1);
    if (ai > 0.01f && ad) { const float w = textWidth(ad, 1.6f) + 86, x = SCREEN_W / 2 - w / 2, y = 50 - 60 * (1 - hud::easeOut(ai)); const RGB k = TINT[adSt % 8]; hud::slant2D(x - 3, y - 3, w + 6, 32, 7, hud::INK, 235); hud::slant2D(x, y, w, 26, 6, rgb(37, 30, 26), 235); hud::slant2D(x, y, 62, 26, 6, k, 255); text2D(x + 9, y + 6, "RADIO", 1.5f, hud::INK, 255, 0, false); text2D(x + 72, y + 5, ad, 1.6f, rgb(245, 234, 212), 255, 0, false); }
}
}

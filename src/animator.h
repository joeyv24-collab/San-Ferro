#pragma once
// Turns what a character is doing (speed, aiming, punching, getting hurt, climbing into a car) into a blended skeleton pose.
// One Animator per sister. Clips come from tools/clips.py; every model carries the same list, so the indices are shared.
#include "model.h"
#include <string.h>

namespace clip {
enum { IDLE, WALK, JOG, RUN, AIMF, AIMB, AIML, AIMR, RUNSTART, RUNSTOP, PISTOL, SMG, SHOTGUN, PISTOLFIRE, SMGFIRE, SHOTGUNFIRE, DRAW, HOLSTER, GUARD,
       PUNCHL, PUNCHR, PUNCHX, HITF, HITB, FALLB, FALLF, GETUPB, GETUPF, DEATH, CARIN, CAROUT, CARJACK, CARINR, CAROUTR, CARJACKR, SURPRISED, ROLL, CROUCH, SNEAK, PICK, JIM, SMASH, CHOKE, COUNT };
static const char *NAME[COUNT] = {"Idle", "Walk", "Jog", "Run", "AimF", "AimB", "AimL", "AimR", "RunStart", "RunStop", "Pistol", "Smg", "Shotgun", "PistolFire", "SmgFire",
       "ShotgunFire", "Draw", "Holster", "Guard", "PunchL", "PunchR", "PunchX", "HitF", "HitB", "FallB", "FallF", "GetUpB", "GetUpF", "Death", "CarIn", "CarOut", "CarJack",
       "CarInR", "CarOutR", "CarJackR", "Surprised", "Roll", "Crouch", "Sneak", "Pick", "Jim", "Smash", "Choke"};
static int id[COUNT];
static void init(const Model &m) { for (int i = 0; i < COUNT; i++) id[i] = m.find(NAME[i]); }
}

struct AnimIn {
    float x = 0, z = 0, h = 0, speed = 0, idleT = 0;
    float unit = 2;            // world size of one model unit
    int weapon = 0;            // 0 fists, 1 pistol, 2 smg, 3 shotgun
    bool aiming = false, down = false, dead = false, busted = false, stagger = false, crouch = false;
    float downLeft = 0;        // seconds until she's back in control
    float cool = 0;            // weapon cooldown: a jump upward means she just fired
    int punchN = 0, punchKind = 0, hitN = 0, rollN = 0; float hitDir = 0;   // counters tick when it happens; hitDir = where it came from, relative to her facing
    int extra = -1; float extraT = 0;                             // a clip the game drives directly (emotes, car doors)
};

struct Animator {
    BonePose cur, from; float fade = 1, fadeLen = 0.1f; bool started = false;
    int full = -1; float fullT = 0, fullRate = 1; bool lying = false, onBack = true;   // one-shot clip that takes the whole body
    int part = -1; float partT = 0;                                                    // flinch on the move: chest and arms only
    int wasExtra = -1; bool wasAim = false, wasBusted = false;
    float phase = 0, crouchW = 0, sneakPh = 0, moveW = 0, aimW = 0, sprintT = 0, stillT = 1, fireT = 9, drawT = 9, holsterT = 9, guardT = 0, dir = 0, lastCool = 0, lx = 0, lz = 0;
    int gun = 1, lastRoll = 0, lastPunch = 0, lastHit = 0; float gunShow = 0, recoil = 0;

    float blinkT = 2, hurtT = 9, talkT = 0; V3 hairP = {0, 0, 0}, hairV = {0, 0, 0}; float lastH = 0;
    void cross(float len) { from = cur; fade = 0; fadeLen = len; }
    void play(int c, float rate, float blend) { cross(blend); full = c; fullT = 0; fullRate = rate; part = -1; }
    // a cycle's phase is driven by the ground covered, so feet don't skate whatever the speed or leg length
    static void add(const Model &M, BonePose &p, float &sum, int c, float ph, float w) {
        if (w <= 0.001f) return;
        int a = clip::id[c]; BonePose q; M.sample(q, a, ph * M.len(a)); sum += w;
        if (sum == w) p = q; else M.mix(p, q, w / sum);
    }
    void update(Model &M, const AnimIn &in, float dt) {
        using namespace clip;
        if (M.anims.empty()) return;
        if (!started) { started = true; lx = in.x; lz = in.z; lastPunch = in.punchN; lastRoll = in.rollN; lastHit = in.hitN; M.sample(cur, id[IDLE], in.idleT); }
        float sp = in.speed / in.unit;                                   // model units a second
        // which way is she going, relative to where she's facing
        float mx = in.x - lx, mz = in.z - lz; lx = in.x; lz = in.z; float md = mx * mx + mz * mz;
        if (dt > 0 && md > 1e-5f && md < 4 && in.speed > 0.5f) dir += wrapAngle(wrapAngle(atan2f(mx, mz) - in.h) - dir) * clampf(14 * dt, 0, 1);
        else if (in.speed < 0.5f) dir = 0;
        dir = wrapAngle(dir);
        moveW = approach(moveW, in.speed > 0.35f ? 1.f : 0.f, (in.speed > 0.35f ? 9 : 7) * dt);

        // ---- events
        bool lost = in.down || in.dead;
        if (in.hitN != lastHit) {
            lastHit = in.hitN; hurtT = 0;
            if (!lost || in.stagger) {
                int c = fabsf(wrapAngle(in.hitDir)) < PI / 2 ? HITF : HITB;
                if (in.speed > 1.f || in.aiming) { part = c; partT = 0; } else if (full < 0 || full == HITF || full == HITB) play(c, 1.f, 0.04f);
            }
        }
        bool floored = in.dead || (in.down && !in.stagger);
        if (floored && !lying) {
            lying = true;
            if (in.dead) play(DEATH, 1.f, 0.06f), onBack = false;
            else { onBack = fabsf(wrapAngle(in.hitDir)) < PI / 2; play(onBack ? FALLB : FALLF, 1.25f, 0.06f); }
        } else if (lying && !in.dead && (!floored || in.downLeft < 0.55f) && full != GETUPB && full != GETUPF) play(onBack ? GETUPB : GETUPF, 1.45f, 0.10f);
        if (lying && !floored && (full == GETUPB || full == GETUPF)) {
            float L = M.len(id[full]);
            if (fullT > L || (fullT > L * 0.72f && in.speed > 0.5f)) { cross(0.14f); full = -1; lying = false; }   // run out of it if she's already moving
        }
        if (in.punchN != lastPunch) { lastPunch = in.punchN; play(in.punchKind == 2 ? PUNCHX : in.punchKind == 1 ? PUNCHR : PUNCHL, 1.f, 0.05f); guardT = 1.1f; }
        if (in.rollN != lastRoll) { lastRoll = in.rollN; if (id[ROLL] >= 0) play(ROLL, 1.05f, 0.04f); }
        if (in.speed > 8.6f) sprintT += dt; else if (in.speed > 6.6f) sprintT = std::max(0.f, sprintT - 2 * dt);
        if (!lost && !in.aiming && full < 0 && in.extra < 0) {
            if (sprintT > 0.25f && in.speed < 6.4f) { play(RUNSTOP, 1.f, 0.05f); sprintT = 0; }
            else if (stillT > 0.15f && in.speed > 4.f) { play(RUNSTART, 1.f, 0.05f); phase = 0.02f; }
        }
        stillT = in.speed < 0.4f ? stillT + dt : 0;
        if (in.speed < 6.4f) sprintT = 0;
        if (in.aiming) { if (!wasAim && aimW < 0.3f) drawT = 0; gun = in.weapon < 1 ? 1 : in.weapon; holsterT = 9; }
        else if (wasAim) holsterT = 0;
        wasAim = in.aiming;
        if (in.cool > lastCool + 0.02f && in.aiming) { fireT = 0; drawT = 9; aimW = std::max(aimW, 0.7f); }
        lastCool = in.cool;
        if (in.extra != wasExtra) { cross(in.extra >= 0 && wasExtra >= 0 ? 0.08f : 0.12f); wasExtra = in.extra; }
        if (in.busted != wasBusted) { cross(0.18f); wasBusted = in.busted; }

        // ---- legs (and everything, when nothing else is going on)
        BonePose p; float sum = 0;
        aimW = approach(aimW, in.aiming ? 1.f : 0.f, (in.aiming ? 9 : 5) * dt); guardT = std::max(0.f, guardT - dt);
        float turnW = std::max(aimW, in.speed > 0.5f && fabsf(dir) > 0.9f ? 1.f : 0.f), stride = 1;
        {
            BonePose loco; float c = cosf(dir), s = sinf(dir), s2 = 0;
            float wRun = smooth((in.speed - 7.8f) / 1.8f), wJog = smooth((in.speed - 3.7f) / 1.8f) * (1 - wRun), wWalk = 1 - wJog - wRun;
            int C[7] = {WALK, JOG, RUN, AIMF, AIMB, AIML, AIMR};
            float W[7] = {wWalk * (1 - turnW), wJog * (1 - turnW), wRun * (1 - turnW), turnW * (c > 0 ? c * c : 0), turnW * (c < 0 ? c * c : 0), turnW * (s > 0 ? s * s : 0), turnW * (s < 0 ? s * s : 0)};
            stride = 0; for (int i = 0; i < 7; i++) { stride += W[i] * M.anims[id[C[i]]].stride; add(M, loco, s2, C[i], phase, W[i]); }
            phase += sp * dt / std::max(0.2f, stride) * (in.speed > 4 ? std::max(0.76f, 1 - (in.speed - 4) * 0.045f) : 1.f); phase -= floorf(phase);   // longer strides, not faster ones
            BonePose idle; M.sample(idle, id[IDLE], in.idleT);
            if (guardT > 0 && aimW < 0.5f) { BonePose g; M.sample(g, id[GUARD], in.idleT); M.mix(idle, g, clampf(guardT * 3, 0, 1)); }
            if (aimW > 0) { BonePose st; M.sample(st, id[PISTOL + gun - 1], in.idleT); M.mix(idle, st, aimW); }
            p = idle; M.mix(p, loco, smooth(moveW)); (void)sum;
            crouchW = approach(crouchW, in.crouch && !lost ? 1.f : 0.f, 6.5f * dt);
            if (crouchW > 0.001f && id[CROUCH] > 0) {   // down low: the same blend again with the sneaking clips, eased in over the standing ones
                BonePose low, step; M.sample(low, id[CROUCH], in.idleT); sneakPh += sp * dt / std::max(0.2f, M.anims[id[SNEAK]].stride) * (fabsf(dir) > PI / 2 ? -1 : 1); sneakPh -= floorf(sneakPh);
                M.sample(step, id[SNEAK], sneakPh * M.len(id[SNEAK])); M.mix(low, step, smooth(moveW)); M.mix(p, low, smooth(crouchW));
            }
        }
        // ---- the gun arm(s) on top
        fireT += dt; drawT += dt; holsterT += dt; gunShow = 0; recoil = 0;
        if (aimW > 0.001f) {
            BonePose u; int fc = id[PISTOLFIRE + gun - 1];
            if (fireT < M.len(fc)) M.sample(u, fc, fireT); else M.sample(u, id[PISTOL + gun - 1], in.idleT);
            float dl = M.len(id[DRAW]) / 1.6f;
            if (in.aiming && drawT < dl) { BonePose d; M.sample(d, id[DRAW], drawT * 1.6f); M.mix(u, d, 1 - smooth((drawT / dl - 0.6f) / 0.4f)); }
            M.mix(p, u, smooth(aimW), true);
            recoil = expf(-fireT * 13);
        }
        float hl = M.len(id[HOLSTER]) / 1.2f;
        if (!in.aiming && holsterT < hl) { BonePose d; M.sample(d, id[HOLSTER], holsterT * 1.2f); M.mix(p, d, 1 - smooth((holsterT / hl - 0.55f) / 0.45f), true); }
        gunShow = in.aiming ? (drawT < 0.07f ? 0.f : 1.f) : holsterT < 0.22f ? 1.f : 0.f;
        // ---- whole-body clips
        if (part >= 0) {
            float L = M.len(id[part]); partT += dt;
            if (partT < L) { BonePose d; M.sample(d, id[part], partT); M.mix(p, d, (1 - smooth(partT / L)) * 0.85f, true); } else part = -1;
        }
        if (full >= 0) {
            fullT += dt * fullRate; int a = id[full]; float L = M.len(a);
            bool hold = lying || floored; bool roll = full == ROLL, run = !roll && (full == RUNSTOP || full == HITF || full == HITB || full >= PUNCHL);
            if (!hold && (fullT >= L || (run && in.speed > 1.5f && fullT > L * 0.5f) || (in.aiming && !roll && fullT > 0.1f) || in.extra >= 0 || in.busted)) { cross(full == RUNSTART ? 0.10f : 0.14f); full = -1; }
            else M.sample(p, a, fullT);
            if (hold || roll) gunShow = 0;
        }
        if (full < 0) {
            if (in.busted) { M.sample(p, id[SURPRISED], 0.9f); gunShow = 0; }
            else if (in.extra >= 0) { M.sample(p, in.extra, in.extraT); gunShow = 0; }
        }
        fade += dt;
        if (fade < fadeLen) M.mix(p, from, 1 - smooth(fade / fadeLen));
        cur = p; expression(M, in, dt, floored); hairSway(M, in, dt, sp); M.set(cur);
    }
    // which cells of the face strips to show. eyes: 0 open 2 shut 3 smiling 4 wide 5 angry 6 soft 7 wince   mouth: 0 flat 1 smile 2 open 3 "o" 4/5 grin 6 frown 7 smirk 9 wobble 10 line 12 teeth
    void expression(Model &M, const AnimIn &in, float dt, bool floored) {
        using namespace clip;
        int e = M.restCell[0], m = M.restCell[2], b = M.restCell[3]; bool blink = true;
        hurtT += dt; talkT += dt; blinkT -= dt; if (blinkT < -0.11f) blinkT = 2.2f + fmodf(fabsf(in.x * 7.3f + in.idleT * 3.1f), 2.4f);
        auto is = [&](const char *n) { return in.extra >= 0 && M.anims[in.extra].name == n; };
        if (in.dead) { e = fullT < 0.5f ? 7 : 2; m = fullT < 0.5f ? 3 : 6; b = 3; }
        else if (floored) { e = fullT < 0.4f ? 7 : 2; m = fullT < 0.4f ? 3 : 9; b = 3; }
        else if (lying) { e = 7; m = 12; b = 2; }
        else if (hurtT < 0.4f) { e = 7; m = 12; b = 3; }
        else if (in.busted) { e = 4; m = 9; b = 3; }
        else if (full == PUNCHL || full == PUNCHR || full == PUNCHX) { e = 5; m = 12; b = 2; }
        else if (in.aiming) { e = 5; m = fireT < 0.14f ? 12 : 10; b = 2; }
        else if (full == ROLL) { e = 7; m = 12; b = 2; }
        else if (full == RUNSTOP) { e = 4; m = 3; b = 5; }
        else if (is("Laugh")) { e = 3; m = 4; }
        else if (is("Wave")) { e = 3; m = 5; }
        else if (is("Surprised")) { e = 4; m = 3; b = 5; }
        else if (is("Shrug")) { e = 6; m = 6; b = 1; }
        else if (is("Think")) { m = 10; b = 1; }
        else if (is("Power")) { e = 5; m = 5; b = 2; }
        else if (is("Flip")) { m = 7; b = 1; }
        else if (is("Talk")) m = fmodf(talkT, 0.36f) < 0.18f ? 2 : 1;
        else if (is("CarJack") || is("CarJackR")) { e = 5; m = 12; b = 2; }
        else if (sprintT > 0.6f) { m = 2; b = 1; }
        if (blink && blinkT < 0 && e != 3 && e != 7) e = 2;
        M.cell[0] = e; M.cell[2] = m; M.cell[3] = b;
    }
    // long hair on a damped spring: trails behind when she moves, swings on when she stops or turns
    void hairSway(Model &M, const AnimIn &in, float dt, float sp) {
        if (!M.longHair || dt <= 0) return;
        float turn = clampf(wrapAngle(in.h - lastH) / dt, -9, 9); lastH = in.h;
        V3 want = {-sinf(dir) * sp * 0.055f - turn * 0.035f + sinf(phase * 2 * PI) * 0.035f * moveW, 0, -cosf(dir) * sp * 0.075f};
        want.y = sinf(phase * 4 * PI) * 0.018f * moveW * clampf(sp / 3, 0, 1);
        if (lying) want = {0, 0, 0};
        want.x += sinf(in.idleT * 1.3f) * 0.008f;
        float left = std::min(dt, 0.05f);
        while (left > 0) {   // small steps keep the spring calm at 20 fps
            float h = std::min(left, 0.0125f); left -= h;
            hairV = hairV + ((want - hairP) * 70.f - hairV * 8.5f) * h; hairP = hairP + hairV * h;
        }
        hairP.z = clampf(hairP.z, -0.34f, 0.05f); hairP.x = clampf(hairP.x, -0.26f, 0.26f);
        M.sway = hairP;
    }
    void respawn() { full = -1; part = -1; lying = false; fade = 1; aimW = 0; sprintT = 0; stillT = 1; }
};

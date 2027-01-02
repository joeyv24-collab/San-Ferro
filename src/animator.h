#pragma once
// Turns what a character is doing (speed, aiming, punching, getting hurt, climbing into a car) into a blended skeleton pose.
// One Animator per sister. Clips come from tools/clips.py; every model carries the same list, so the indices are shared.
#include "model.h"
#include <string.h>

namespace clip {
enum { IDLE, WALK, JOG, RUN, AIMF, AIMB, AIML, AIMR, RUNSTART, RUNSTOP, PISTOL, SMG, SHOTGUN, PISTOLFIRE, SMGFIRE, SHOTGUNFIRE, DRAW, HOLSTER, GUARD,
       PUNCHL, PUNCHR, PUNCHX, HITF, HITB, FALLB, FALLF, GETUPB, GETUPF, DEATH, CARIN, CAROUT, CARJACK, CARINR, CAROUTR, CARJACKR, SURPRISED, ROLL, CROUCH, SNEAK, PICK, JIM, SMASH, CHOKE,
       JOGSTOP, PIVOT, STEPTURN, WINDED, GRAB, HOLD, HOLDGUN, SHOVE, FRISK, BARGE, SLIDE, PICKUP, WHISTLE, HAIL, SLEEPER, MASKON, MASKOFF, RELOADP, RELOADM, RELOADS, GUNOUT, SHOUT, JAM, SHAKEOFF, DROPBAG,
       KATHOLD, KATA, KATB, KATC, KATCARRY, BATCARRY, KATDRAW, BATHOLD, BATA, BATB, BATC, CHOPA, CHOPB, GOLF, SAWHOLD, SAWGO, RIFLE, MAGNUM, MINI, ROCKET, RIFLEFIRE, MAGNUMFIRE, MINIFIRE, ROCKETFIRE, RELOADV, RELOADX, THROWHOLD, THROW, HELPUP, SEND, BECKON, HITL, HITR, HITGUT, HITBK, FALLK, COUNT };
static const char *NAME[COUNT] = {"Idle", "Walk", "Jog", "Run", "AimF", "AimB", "AimL", "AimR", "RunStart", "RunStop", "Pistol", "Smg", "Shotgun", "PistolFire", "SmgFire",
       "ShotgunFire", "Draw", "Holster", "Guard", "PunchL", "PunchR", "PunchX", "HitF", "HitB", "FallB", "FallF", "GetUpB", "GetUpF", "Death", "CarIn", "CarOut", "CarJack",
       "CarInR", "CarOutR", "CarJackR", "Surprised", "Roll", "Crouch", "Sneak", "Pick", "Jim", "Smash", "Choke", "JogStop", "Pivot", "StepTurn", "Winded", "Grab", "Hold", "HoldGun", "Shove", "Frisk", "Barge", "Slide", "Pickup", "Whistle", "Hail", "Sleeper", "MaskOn", "MaskOff", "ReloadP", "ReloadM", "ReloadS", "GunOut", "Shout", "Jam", "ShakeOff", "DropBag",
       "KatHold", "KatA", "KatB", "KatC", "KatCarry", "BatCarry", "KatDraw", "BatHold", "BatA", "BatB", "BatC", "ChopA", "ChopB", "Golf", "SawHold", "SawGo", "Rifle", "Magnum", "Mini", "Rocket", "RifleFire", "MagnumFire", "MiniFire", "RocketFire", "ReloadV", "ReloadX", "ThrowHold", "Throw", "HelpUp", "Send", "Beckon", "HitL", "HitR", "HitGut", "HitBk", "FallK"};
static int id[COUNT];
static void init(const Model &m) { for (int i = 0; i < COUNT; i++) id[i] = m.find(NAME[i]); }
// how each gun is held, fired and filled. In the order of weapons::W_*
static const uint8_t HOLDW[weapons::NW] = {PISTOL, PISTOL, SMG, SHOTGUN, MAGNUM, RIFLE, MINI, ROCKET, MINI, THROWHOLD, THROWHOLD}, FIREW[weapons::NW] = {PISTOLFIRE, PISTOLFIRE, SMGFIRE, SHOTGUNFIRE, MAGNUMFIRE, RIFLEFIRE, MINIFIRE, ROCKETFIRE, MINI, THROWHOLD, THROWHOLD}, FILLW[weapons::NW] = {RELOADP, RELOADP, RELOADM, RELOADS, RELOADV, RELOADM, RELOADP, RELOADX, RELOADP};
static inline bool swing(int c) { return (c >= KATA && c <= KATC) || (c >= BATA && c <= GOLF); }
static inline bool took(int c) { return c == HITF || c == HITB || (c >= HITL && c <= HITBK); }   // a punch
static inline bool twoHands(int c) { return c == KATHOLD || c == BATHOLD || (c >= KATA && c <= KATC) || (c >= BATA && c <= BATC) || c == GOLF; }
}

struct AnimIn {
    float x = 0, z = 0, h = 0, speed = 0, idleT = 0;
    float unit = 2;            // world size of one model unit
    int weapon = 0;            // weapons::W_*
    int blade = 0; bool guard = false, working = false;   // something to swing in her hand: 1 trails from an arm held out, 2 over the shoulder, 3 a chainsaw. Squared up; the saw's biting
    bool aiming = false, down = false, dead = false, busted = false, stagger = false, crouch = false;
    float downLeft = 0;        // seconds until she's back in control
    float cool = 0;            // weapon cooldown: a jump upward means she just fired
    int punchN = 0, punchKind = 0, hitN = 0, rollN = 0; float hitDir = 0;   // counters tick when it happens; hitDir = where it came from, relative to her facing
    int turnN = 0;                                                // doubled back at a run
    int oneN = 0, oneClip = 0; int bitN = 0, bitClip = 0;         // the game wants a clip played: with the whole body, or just from the waist up while she carries on
    int hold = 0;                                                 // got somebody by the neck: 1 bare hands, 2 with a gun out past their ear
    float look = 0, nod = 0, lookW = 0;                           // where her eyes are: turn and dip from straight ahead, and how much she cares
    int reW = 0; float reT = 0;                                   // changing the magazine: which gun (0: no) and how far into its clip
    int extra = -1; float extraT = 0;                             // a clip the game drives directly (emotes, car doors)
    const BonePose *ride = 0; V3 step = {0, 0, 0};                // she's on a bike: exactly this (saddle.cpp). step: getting on or off has just moved her origin this far, in her own frame and units
    bool easy = false;                                            // in no hurry: she settles into it and out of it, and can look up from it
};

struct Animator {
    BonePose cur, prev; float pend = 0, dt0 = 0; Carry<MAXBONES> carry; bool started = false;
    int full = -1; float fullT = 0, fullRate = 1; bool lying = false, onBack = true;   // one-shot clip that takes the whole body
    int part = -1; float partT = 0;                                                    // flinch on the move: chest and arms only
    int wasExtra = -1; bool wasEasy = false; bool wasAim = false, wasBusted = false;
    float phase = 0, crouchW = 0, sneakPh = 0, moveW = 0, aimW = 0, sprintT = 0, stillT = 1, fireT = 9, drawT = 9, holsterT = 9, guardT = 0, dir = 0, lastCool = 0, lx = 0, lz = 0;
    int gun = 1, lastRoll = 0, lastPunch = 0, lastHit = 0, lastTurn = 0, lastOne = 0, lastBit = 0; float gunShow = 0, recoil = 0; float reW = 0, reT = 0; int reGun = 1; float bladeW = 0, bladeK = 0, two = 0, chopT = 9; int bladeS = 1;   // reW: how much of her is busy with a magazine
    float jogT = 0, tired = 0, yawR = 0, lastYaw = 0, stepW = 0, stepPh = 0, holdW = 0, headY = 0, headP = 0; bool wasStill = true; int gunHold = 1;
    V3 vel = {0, 0, 0}, lean = {0, 0, 0}, leanV = {0, 0, 0};   // lean: x to her left, z forward, y shoulders ahead of the hips

    float blinkT = 2, hurtT = 9, talkT = 0; V3 hairP = {0, 0, 0}, hairV = {0, 0, 0}; float lastH = 0;
    void cross(float len) { pend = len; }   // from here the old movement only carries over (Carry, model.h)
    // only the sword arm: the rest of her goes on running
    uint64_t armMask = 0; size_t armFor = 0;
    void armR(const Model &M, BonePose &p, const BonePose &b, float w) {
        if (armFor != M.bones.size()) { armFor = M.bones.size(); armMask = 0; for (size_t i = 0; i < M.bones.size(); i++) { const char *n = M.bones[i].name; if (!strncmp(n, "upper_arm.R", 11) || !strncmp(n, "forearm.R", 9) || !strncmp(n, "hand.R", 6) || !strncmp(n, "shoulder.R", 10)) armMask |= 1ull << i; } }
        for (size_t i = 0; i < M.bones.size(); i++) if (armMask >> i & 1) { BonePose &q = p; Quat a = q.q[i], c = b.q[i]; const float d = a.x * c.x + a.y * c.y + a.z * c.z + a.w * c.w; if (d < 0) c = {-c.x, -c.y, -c.z, -c.w}; Quat r = {a.x + (c.x - a.x) * w, a.y + (c.y - a.y) * w, a.z + (c.z - a.z) * w, a.w + (c.w - a.w) * w}; const float l = 1 / sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w); q.q[i] = {r.x * l, r.y * l, r.z * l, r.w * l}; q.o[i] = q.o[i] + (b.o[i] - q.o[i]) * w; }
    }
    static bool fresh(int n, int &last) { const bool up = n > last; last = n; return up; }   // something new has happened to her. A count that's gone down is a new body (a hospital, a swap), not an order
    void play(int c, float rate, float blend) { cross(blend); full = c; fullT = 0; fullRate = rate; part = -1; }
    // a cycle's phase is driven by the ground covered, so feet don't skate whatever the speed or leg length
    static void add(const Model &M, BonePose &p, float &sum, int c, float ph, float w) {
        if (w <= 0.001f) return;
        int a = clip::id[c]; BonePose q; M.sample(q, a, ph * M.len(a)); sum += w;
        if (sum == w) p = q; else M.mix(p, q, w / sum);
    }
    bool wasRide = false;
    void riding(Model &M, const AnimIn &in, float dt) {
        BonePose p = *in.ride; const int nb = (int)M.bones.size(); aimW = approach(aimW, in.aiming ? 1.f : 0.f, (in.aiming ? 9 : 5) * dt); gun = in.weapon < 1 ? 1 : in.weapon; gunShow = aimW > 0.3f ? 1 : 0; drawT = 9; holsterT = 9; if (in.cool > lastCool + 0.02f) fireT = 0; lastCool = in.cool; fireT += dt; recoil = expf(-fireT * 13); reW = 0;
        if (!wasRide) { wasRide = true; full = part = -1; lying = false; wasExtra = -1; moveW = crouchW = bladeW = holdW = guardT = sprintT = jogT = 0; for (BonePose *q : {&cur, &prev}) q->o[0] = q->o[0] + in.step; cross(0.30f); }   // over she goes: whatever she was doing beside it swings into the saddle
        if (pend > 0) { carry.start(nb, cur.q, cur.o, prev.q, prev.o, dt0, p.q, p.o, pend); pend = 0; } carry.apply(nb, p.q, p.o, dt); if (dt > 1e-4f) { prev = cur; cur = p; dt0 = dt; }
        lastHit = in.hitN; lastPunch = in.punchN; lastRoll = in.rollN; lastOne = in.oneN; lastBit = in.bitN; lastTurn = in.turnN; lx = in.x; lz = in.z; lastYaw = in.h; stillT = 1; vel = lean = leanV = {0, 0, 0}; expression(M, in, dt, false); hairSway(M, in, dt, in.speed / in.unit); M.set(cur);
    }
    void update(Model &M, const AnimIn &in, float dt) {
        using namespace clip;
        if (M.anims.empty()) return;
        if (!started) { started = true; lx = in.x; lz = in.z; lastPunch = in.punchN; lastRoll = in.rollN; lastHit = in.hitN; lastTurn = in.turnN; lastOne = in.oneN; lastBit = in.bitN; lastYaw = in.h; M.sample(cur, id[IDLE], in.idleT); prev = cur; }
        if (in.ride) { riding(M, in, dt); return; } if (wasRide) { wasRide = false; for (BonePose *q : {&cur, &prev}) q->o[0] = q->o[0] + in.step; cross(0.26f); aimW = 0; lx = in.x; lz = in.z; }
        float sp = in.speed / in.unit;                                   // model units a second
        // which way is she going, relative to where she's facing
        float mx = in.x - lx, mz = in.z - lz; lx = in.x; lz = in.z; float md = mx * mx + mz * mz;
        if (dt > 0 && md > 1e-5f && md < 4 && in.speed > 0.5f) dir += wrapAngle(wrapAngle(atan2f(mx, mz) - in.h) - dir) * clampf(14 * dt, 0, 1);
        else if (in.speed < 0.5f) dir = 0;
        dir = wrapAngle(dir);
        if (dt > 1e-4f) {   // how hard she's being thrown about: speeding up, stopping, cornering. She leans against it
            const bool jump = md > 16; const V3 v = {jump ? 0.f : mx / dt, 0, jump ? 0.f : mz / dt}, a = (v - vel) * std::min(12.f, 1 / dt); if (jump) vel = v; else vel = vel + (v - vel) * clampf(12 * dt, 0, 1);
            const float w = clampf(wrapAngle(in.h - lastYaw) / dt, -14, 14), c = cosf(in.h), s = sinf(in.h); lastYaw = in.h; yawR += (w - yawR) * clampf(14 * dt, 0, 1); const bool free = !in.down && !in.dead && in.extra < 0 && !in.busted && !jump;
            const float g = free ? 0.0062f * clampf(in.speed / 4, 0.25f, 1) : 0; const V3 want = {clampf((a.x * c - a.z * s) * g, -0.20f, 0.20f), free ? clampf(yawR * 0.05f, -0.30f, 0.30f) : 0, clampf((a.x * s + a.z * c) * g, -0.15f, 0.17f)};
            float left = std::min(dt, 0.06f); while (left > 0) { const float h = std::min(left, 0.0125f); left -= h; leanV = leanV + ((want - lean) * 120.f - leanV * 15.f) * h; lean = lean + leanV * h; }
        }
        moveW = approach(moveW, in.speed > 0.35f ? 1.f : 0.f, (in.speed > 0.35f ? 9 : 7) * dt);

        // ---- events
        bool lost = in.down || in.dead;
        if (fresh(in.hitN, lastHit)) {
            lastHit = in.hitN; hurtT = 0;
            if (!lost || in.stagger) {
                static const int FRONT[4] = {HITL, HITR, HITGUT, HITR}; const int c = fabsf(wrapAngle(in.hitDir)) < PI * 0.6f ? FRONT[in.hitN & 3] : HITBK;
                if (in.speed > 1.f || in.aiming) { part = c; partT = 0; cross(0.05f); } else if (full < 0 || took(full) || full == PUNCHL || full == PUNCHR || full == PUNCHX) { play(c, 1.f, 0); carry.left = 0; }   // straight in: it opens on the moment it lands
            }
        }
        bool floored = in.dead || (in.down && !in.stagger);
        if (floored && !lying) {
            lying = true;
            if (in.dead) play(DEATH, 1.f, 0.06f), onBack = false;
            else { onBack = fabsf(wrapAngle(in.hitDir)) < PI / 2; play(onBack ? FALLK : FALLF, 1.15f, onBack ? 0 : 0.06f); if (onBack) carry.left = 0; }
        } else if (lying && !in.dead && (!floored || in.downLeft < 0.55f) && full != GETUPB && full != GETUPF) play(onBack ? GETUPB : GETUPF, 1.45f, 0.10f);
        if (lying && !floored && (full == GETUPB || full == GETUPF)) {
            float L = M.len(id[full]);
            if (fullT > L || (fullT > L * 0.72f && in.speed > 0.5f)) { cross(0.14f); full = -1; lying = false; }   // run out of it if she's already moving
        }
        if (fresh(in.punchN, lastPunch)) { lastPunch = in.punchN; play(in.punchKind == 2 ? PUNCHX : in.punchKind == 1 ? PUNCHR : PUNCHL, 1.f, 0.05f); guardT = 1.1f; }
        if (fresh(in.rollN, lastRoll)) { lastRoll = in.rollN; play(ROLL, 1.05f, 0.05f); }
        if (fresh(in.oneN, lastOne)) { lastOne = in.oneN; play(in.oneClip, 1.f, swing(in.oneClip) ? 0.035f : 0.07f); if (swing(in.oneClip)) chopT = 0; }
        if (fresh(in.bitN, lastBit)) { lastBit = in.bitN; part = in.bitClip; partT = 0; if (swing(part)) { cross(0.04f); chopT = 0; if (full == RUNSTART || full == PIVOT || swing(full)) full = -1; } }
        if (fresh(in.turnN, lastTurn)) { lastTurn = in.turnN; if (!lost && !in.aiming && !in.hold && !in.crouch && in.extra < 0 && (full < 0 || full == RUNSTART || full == PIVOT)) { play(PIVOT, 1.f, 0.07f); sprintT = jogT = 0; } }
        if (in.speed > 8.6f) sprintT += dt; else if (in.speed > 6.6f) sprintT = std::max(0.f, sprintT - 2 * dt);
        if (in.speed > 5.f) jogT += dt;
        tired = clampf(tired + (in.speed > 8.6f ? dt / 7 : -dt / (in.speed < 0.5f ? 5.5f : 9.f)), 0, 1);
        const bool plain = !lost && !in.aiming && !in.hold && !in.crouch && full < 0 && in.extra < 0;
        if (plain) {
            if (sprintT > 0.25f && in.speed < 5.4f) { play(RUNSTOP, 1.f, 0.08f); sprintT = jogT = 0; }
            else if (jogT > 0.25f && in.speed < 1.7f) { play(JOGSTOP, 1.f, 0.08f); jogT = 0; }
            else if (stillT > 0.15f && in.speed > 4.f) { play(RUNSTART, 1.f, 0.07f); phase = 0.02f; }
        }
        if (wasStill && in.speed > 0.4f && full != RUNSTART) phase = dir > PI / 2 || dir < -PI / 2 ? 0.72f : 0.22f;   // first step: feet together, one coming through
        wasStill = in.speed < 0.4f; if (in.speed < 1.7f) jogT = 0;
        stillT = in.speed < 0.4f ? stillT + dt : 0;
        if (in.speed < 5.4f) sprintT = 0;
        if (in.aiming) { if (!wasAim && aimW < 0.3f) drawT = 0; gun = in.weapon < 1 ? 1 : in.weapon; holsterT = 9; }
        else if (wasAim) holsterT = 0;
        wasAim = in.aiming;
        if (in.cool > lastCool + 0.02f && in.aiming) { fireT = 0; drawT = 9; aimW = std::max(aimW, 0.7f); }
        lastCool = in.cool;
        if (in.extra != wasExtra) { cross(in.easy || wasEasy ? 0.42f : in.extra >= 0 && wasExtra >= 0 ? 0.09f : 0.13f); wasExtra = in.extra; wasEasy = in.easy; }
        if (in.busted != wasBusted) { cross(0.18f); wasBusted = in.busted; }

        // ---- legs (and everything, when nothing else is going on)
        BonePose p; float sum = 0;
        aimW = approach(aimW, in.aiming ? 1.f : 0.f, (in.aiming ? 9 : 5) * dt); guardT = std::max(0.f, guardT - dt);
        holdW = approach(holdW, in.hold && !lost ? 1.f : 0.f, 7 * dt); if (in.hold) gunHold = in.hold;
        float turnW = std::max(std::max(aimW, holdW), in.speed > 0.5f && fabsf(dir) > 0.9f ? 1.f : 0.f), stride = 1;
        {
            BonePose loco; float c = cosf(dir), s = sinf(dir), s2 = 0;
            float wRun = smooth((in.speed - 7.8f) / 1.8f), wJog = smooth((in.speed - 3.7f) / 1.8f) * (1 - wRun), wWalk = 1 - wJog - wRun;
            int C[7] = {WALK, JOG, RUN, AIMF, AIMB, AIML, AIMR};
            float W[7] = {wWalk * (1 - turnW), wJog * (1 - turnW), wRun * (1 - turnW), turnW * (c > 0 ? c * c : 0), turnW * (c < 0 ? c * c : 0), turnW * (s > 0 ? s * s : 0), turnW * (s < 0 ? s * s : 0)};
            stride = 0; for (int i = 0; i < 7; i++) { stride += W[i] * M.anims[id[C[i]]].stride; add(M, loco, s2, C[i], phase, W[i]); }
            phase += sp * dt / std::max(0.2f, stride) * (in.speed > 4 ? std::max(0.76f, 1 - (in.speed - 4) * 0.045f) : 1.f); phase -= floorf(phase);   // longer strides, not faster ones
            BonePose idle; M.sample(idle, id[IDLE], in.idleT);
            if (guardT > 0 && aimW < 0.5f) { BonePose g; M.sample(g, id[GUARD], in.idleT); M.mix(idle, g, clampf(guardT * 3, 0, 1)); }
            if (aimW > 0) { BonePose st; M.sample(st, id[HOLDW[gun]], in.idleT); M.mix(idle, st, aimW); }
            bladeW = approach(bladeW, in.blade && !in.aiming && !lost && !in.hold && !in.reW && in.extra < 0 ? 1.f : 0.f, 8 * dt); if (in.blade) bladeS = in.blade; bladeK = approach(bladeK, in.blade && in.guard ? 1.f : 0.f, (in.guard ? 12 : 4) * dt);
            if (bladeW > 0 && bladeS < 3 && bladeK > 0) { BonePose g; M.sample(g, id[bladeS == 2 ? BATHOLD : KATHOLD], in.idleT); M.mix(idle, g, smooth(bladeK) * bladeW * (1 - aimW)); }
            stepW = approach(stepW, in.speed < 0.5f && fabsf(yawR) > 1.1f && in.extra < 0 && !in.crouch ? 1.f : 0.f, (fabsf(yawR) > 1.1f ? 11 : 6) * dt);
            if (stepW > 0.001f) { stepPh += fabsf(yawR) * dt / 1.7f + 0.8f * dt; stepPh -= floorf(stepPh); BonePose st; M.sample(st, id[STEPTURN], stepPh * M.len(id[STEPTURN])); if (aimW > 0.5f || holdW > 0.5f) { BonePose keep = idle; M.mix(st, keep, 1, true); } M.mix(idle, st, smooth(stepW)); }   // feet follow round in little steps
            if (tired > 0.38f && stillT > 0.35f && aimW < 0.1f && holdW < 0.1f && !in.crouch) { BonePose w; M.sample(w, id[WINDED], in.idleT); M.mix(idle, w, smooth((tired - 0.38f) / 0.22f) * smooth((stillT - 0.35f) / 0.4f)); }
            if (holdW > 0) { BonePose h; M.sample(h, id[gunHold == 2 ? HOLDGUN : HOLD], in.idleT); M.mix(idle, h, holdW); }
            p = idle; M.mix(p, loco, smooth(moveW)); (void)sum;
            crouchW = approach(crouchW, in.crouch && !lost ? 1.f : 0.f, 6.5f * dt);
            if (crouchW > 0.001f && id[CROUCH] > 0) {   // down low: the same blend again with the sneaking clips, eased in over the standing ones
                BonePose low, step; M.sample(low, id[CROUCH], in.idleT); sneakPh += sp * dt / std::max(0.2f, M.anims[id[SNEAK]].stride) * (fabsf(dir) > PI / 2 ? -1 : 1); sneakPh -= floorf(sneakPh);
                M.sample(step, id[SNEAK], sneakPh * M.len(id[SNEAK])); M.mix(low, step, smooth(moveW)); M.mix(p, low, smooth(crouchW));
            }
        }
        if (holdW > 0.001f) { BonePose h; M.sample(h, id[gunHold == 2 ? HOLDGUN : HOLD], in.idleT); M.mix(p, h, smooth(holdW), true); }
        // ---- the sword arm, or both on the saw
        if (bladeW > 0.001f) {
            const float w = smooth(bladeW); BonePose u;
            if (bladeS == 3) { M.sample(u, id[in.working ? SAWGO : SAWHOLD], in.idleT); M.mix(p, u, w, true); }
            else { M.sample(u, id[bladeS == 2 ? BATCARRY : KATCARRY], in.idleT); armR(M, p, u, w * (1 - smooth(bladeK) * (1 - smooth(moveW)))); }
        }
        // ---- the gun arm(s) on top
        fireT += dt; drawT += dt; holsterT += dt; gunShow = 0; recoil = 0;
        if (aimW > 0.001f) {
            BonePose u; int fc = id[FIREW[gun]];
            if (fireT < M.len(fc)) M.sample(u, fc, fireT); else M.sample(u, id[HOLDW[gun]], in.idleT);
            float dl = M.len(id[DRAW]) / 1.6f;
            if (in.aiming && drawT < dl) { BonePose d; M.sample(d, id[DRAW], drawT * 1.6f); M.mix(u, d, 1 - smooth((drawT / dl - 0.6f) / 0.4f)); }
            M.mix(p, u, smooth(aimW), true);
            recoil = expf(-fireT * 13);
        }
        float hl = M.len(id[HOLSTER]) / 1.2f;
        if (!in.aiming && holsterT < hl) { BonePose d; M.sample(d, id[HOLSTER], holsterT * 1.2f); M.mix(p, d, 1 - smooth((holsterT / hl - 0.55f) / 0.45f), true); }
        chopT += dt;
        gunShow = in.hold == 2 ? 1.f : in.aiming ? (drawT < 0.07f ? 0.f : 1.f) : holsterT < 0.22f ? 1.f : 0.f;
        if (in.blade && !in.hold && in.extra < 0) { gunShow = 1; gun = in.weapon; }
        // ---- changing the magazine: both hands, whatever the legs are up to
        if (in.reW) { reGun = in.reW; reT = in.reT; } else if (reW > 0) reT += dt;
        reW = clampf(reW + dt * (in.reW ? 11.f : -7.f), 0, 1);
        if (reW > 0.001f) { BonePose r; const int c = id[FILLW[reGun]]; M.sample(r, c, std::min(reT, M.len(c) - 0.002f)); M.mix(p, r, smooth(reW), true); if (reW > 0.3f) { gunShow = 1; gun = reGun; } }
        // ---- whole-body clips
        if (part >= 0) {
            float L = M.len(id[part]); partT += dt; if (part == GUNOUT && partT > 0.11f && partT < 0.80f) gunShow = 1;
            if (partT < L) { BonePose d; M.sample(d, id[part], partT); M.mix(p, d, swing(part) || part == THROW ? smooth((L - partT) / 0.20f) : took(part) ? (1 - smooth(partT / L)) * 0.85f : smooth(partT / 0.07f) * smooth((L - partT) / std::min(0.22f, L * 0.4f)), true); } else part = -1;
        }
        if (full >= 0) {
            fullT += dt * fullRate;
            if (in.speed > 1.2f && !lying && !floored && (full == IDLE || full == PICKUP || full == WHISTLE || full == HAIL || full == SHAKEOFF || full == DROPBAG || full == HELPUP || full == SEND || full == BECKON || full == SHOUT || full == WINDED || full == MASKON || full == MASKOFF || full == JAM)) { if (full != IDLE && full != WINDED && part < 0) { part = full; partT = fullT; } cross(0.12f); full = -1; }   // walked off in the middle of it: the top half can finish, the legs are busy
        }
        if (full >= 0) {
            int a = id[full]; float L = M.len(a);
            bool hold = lying || floored; bool roll = full == ROLL || full == SLIDE || full == GRAB || full == SHOVE || full == FRISK || full == SLEEPER, run = full == RUNSTOP || took(full) || full == PUNCHL || full == PUNCHR || full == PUNCHX || (swing(full) && fullT > 0.22f), stop = full == JOGSTOP && in.speed > 2.6f;
            if (!hold && (fullT >= L || (run && in.speed > 1.5f && fullT > L * 0.5f) || stop || (in.aiming && !roll && fullT > 0.1f) || in.extra >= 0 || in.busted)) { if (full == RUNSTART || full == PIVOT || full == SLIDE) phase = 0.04f; else if (full == ROLL) phase = 0.0f; cross(full == RUNSTART || full == PIVOT ? 0.08f : 0.13f); full = -1; }
            else M.sample(p, a, fullT);
            if (hold || (roll && !(in.blade && full == ROLL))) gunShow = 0;
        }
        if (full < 0) {
            if (in.busted) { M.sample(p, id[SURPRISED], 0.9f); gunShow = 0; }
            else if (in.extra >= 0) { M.sample(p, in.extra, in.extraT); gunShow = 0; }
        }
        { const int c = full >= 0 ? full : part >= 0 ? part : bladeW > 0.5f && bladeS < 3 && bladeK > 0.4f && moveW < 0.5f ? (bladeS == 2 ? BATHOLD : KATHOLD) : -1; two = approach(two, c >= 0 && twoHands(c) && !(part >= 0 && full < 0 && partT > M.len(id[part]) - 0.10f) ? 1.f : 0.f, 14 * dt); if (swing(c) && twoHands(c)) two = 1; }   // both hands on it? then it points the way they do
        body(M, in, p, dt);
        const int nb = (int)M.bones.size(); if (pend > 0) { carry.start(nb, cur.q, cur.o, prev.q, prev.o, dt0, p.q, p.o, pend); pend = 0; }
        carry.apply(nb, p.q, p.o, dt); if (dt > 1e-4f) { prev = cur; cur = p; dt0 = dt; } expression(M, in, dt, floored); hairSway(M, in, dt, sp); M.set(cur);
    }
    // on top of whatever clip is playing: her weight going into a turn or a stop, her chest working when she's out of breath, and her eyes.
    // None of it knows anything about the model but which bones are legs, back, neck and head
    void body(Model &M, const AnimIn &in, BonePose &p, float dt) {
        const bool off = in.down || in.dead || (in.extra >= 0 && !in.easy) || full == clip::ROLL || full == clip::SLIDE || lying; const float w = lookOn = approach(lookOn, off ? 0.f : 1.f, 6 * dt);
        const float ahead = clampf(yawR * 0.085f, -0.42f, 0.42f), ly = in.lookW > 0 ? clampf(in.look, -1.15f, 1.15f) * in.lookW + ahead * (1 - in.lookW) : ahead, lp = in.nod * in.lookW, k = clampf(8.5f * dt, 0, 1);
        headY += (ly - headY) * k; headP += (lp - headP) * k; const float puff = tired * (0.030f + 0.016f * moveW) * sinf(in.idleT * lerpf(5.5f, 9.5f, tired)) * (1 - moveW * 0.4f);
        const V3 L = lean * w; const float hy = headY * w, hp = headP * w; if (fabsf(L.x) + fabsf(L.y) + fabsf(L.z) + fabsf(hy) + fabsf(hp) + fabsf(puff) < 0.002f) return;
        //                          legs  low back  back   chest  neck   head
        static const float RL[6] = {0.55f, 0.75f, 1.05f, 1.25f, 0.80f, 0.35f}, PT[6] = {0.50f, 0.80f, 1.10f, 1.35f, 0.75f, 0.25f}, YW[6] = {-0.10f, 0.20f, 0.60f, 1.00f, 0.80f, 0.60f}, LK[6] = {0, 0.03f, 0.08f, 0.16f, 0.55f, 0.92f}, PF[6] = {0, -0.3f, 0.5f, 1, 0.4f, -0.2f};
        Quat q[6]; for (int i = 0; i < 6; i++) q[i] = qmul(qexp({0, L.y * YW[i] + hy * LK[i], 0}), qexp({L.z * PT[i] + hp * LK[i] + puff * PF[i], 0, -L.x * RL[i]}));
        const V3 h = M.bones[0].head; p.o[0] = qrot(q[0], h + p.o[0]) - h; for (size_t i = 0; i < M.bones.size(); i++) p.q[i] = qmul(q[M.bones[i].part], p.q[i]);
    }
    float lookOn = 1;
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
        else if (full == PUNCHL || full == PUNCHR || full == PUNCHX || chopT < 0.45f || in.working) { e = 5; m = 12; b = 2; }
        else if (in.aiming || in.guard) { e = 5; m = in.aiming && fireT < 0.14f ? 12 : 10; b = 2; }
        else if (full == ROLL) { e = 7; m = 12; b = 2; }
        else if (full == RUNSTOP) { e = 4; m = 3; b = 5; }
        else if (is("Laugh")) { e = 3; m = 4; }
        else if (is("Wave")) { e = 3; m = 5; }
        else if (is("Surprised")) { e = 4; m = 3; b = 5; }
        else if (is("Shrug")) { e = 6; m = 6; b = 1; }
        else if (is("Think")) { m = 10; b = 1; }
        else if (is("Power")) { e = 5; m = 5; b = 2; }
        else if (is("Flip")) { m = 7; b = 1; }
        else if (is("Sleep")) { e = 2; m = 0; b = 1; blink = false; }
        else if (is("DanceA") || is("DanceB")) { e = 3; m = 4; b = 1; }
        else if (is("Pet")) { e = 3; m = 1; b = 1; }
        else if (is("Yoga")) { e = 2; m = 1; blink = false; }
        else if (is("SitGame")) { e = 5; m = fmodf(in.extraT, 3.6f) > 2.2f ? 2 : 10; b = 2; }
        else if (is("Arcade")) { e = 5; m = 12; b = 2; }
        else if (is("Primp")) { e = 6; m = 7; b = 1; }
        else if (is("FloorEat")) { const float t = fmodf(in.extraT, 3.6f); m = t > 0.35f && t < 0.75f ? 2 : t < 2.6f ? fmodf(t, 0.4f) < 0.2f ? 10 : 0 : 1; }
        else if (is("Drink")) { const float t = fmodf(in.extraT, 4.8f); m = t > 1.2f && t < 2.4f ? 3 : 1; if (t > 1.3f && t < 2.3f) e = 2; }
        else if (is("Write")) { m = fmodf(in.extraT, 4.f) > 1.3f ? 6 : 10; b = 1; }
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
    void respawn() { lastPunch = lastRoll = lastHit = lastTurn = lastOne = lastBit = 0; full = -1; part = -1; lying = false; pend = 0; carry.left = 0; tired = 0; aimW = 0; sprintT = 0; stillT = 1; }
};

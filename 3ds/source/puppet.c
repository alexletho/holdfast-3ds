#include "puppet.h"
#include <math.h>

#define TAU 6.2831853f

static uint32_t hash(uint32_t x) { x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16; return x; }
static float clamp01(float u) { return u < 0 ? 0 : u > 1 ? 1 : u; }
float ease_out_back(float u) { const float c1 = 1.70158f, c3 = c1 + 1; float v = u - 1; return 1 + c3 * v * v * v + c1 * v * v; }
float ease_out_cubic(float u) { float v = 1 - u; return 1 - v * v * v; }
static float ease_in_out(float u) { return u < 0.5f ? 2 * u * u : 1 - (-2 * u + 2) * (-2 * u + 2) / 2; }
static float wave(uint32_t frame, uint32_t seed, float period) { return sinf(TAU * (float)((frame + (seed & 1023)) % 100000) / period); }

// Eyes open, or shut for 7 frames every 2.5-5 s.
static void blink(Pose *p, uint32_t seed, uint32_t frame) {
    uint32_t period = 150 + hash(seed) % 150, off = hash(seed ^ 0x9E37u) % period;
    bool shut = (frame + off) % period < 7;
    p->role[ROLE_EYES].hidden = shut;
    p->role[ROLE_EYES_SHUT].hidden = !shut;
}

void puppet_cat(Pose *p, int tier, uint32_t seed, uint32_t frame, const PuppetTimes *t, bool fullIdle) {
    pose_rest(p);
    blink(p, seed, frame);
    (void)tier;
    if (fullIdle) {
        float b = wave(frame, seed, 160);
        p->role[ROLE_BODY].sy = 1 + 0.03f * b;
        p->role[ROLE_BODY].sx = 1 - 0.015f * b;
        p->role[ROLE_HEAD].angle = 0.035f * wave(frame, seed * 3, 220);
        p->role[ROLE_TAIL].angle = 0.22f * wave(frame, seed * 7, 90);
        p->role[ROLE_GLOW].alpha = 0.8f + 0.2f * wave(frame, seed, 120);
        // An ear twitch every few seconds.
        uint32_t period = 240 + hash(seed * 5) % 200, k = (frame + hash(seed)) % period;
        if (k < 10) p->role[(hash(seed + frame / period) & 1) ? ROLE_EAR_L : ROLE_EAR_R].angle =
            ((hash(seed + frame / period) & 1) ? -0.35f : 0.35f) * sinf((float)k / 10 * 3.14159f);
    }
    if (t->shot && frame >= t->shot && frame - t->shot < PUPPET_SWIPE_FRAMES) {
        float f = (float)(frame - t->shot), up;
        if (f < 4) up = ease_out_cubic(f / 4);
        else if (f < 6) up = 1;
        else up = 1 - ease_in_out((f - 6) / (PUPPET_SWIPE_FRAMES - 6));
        p->role[ROLE_PAW_R].angle = -2.3f * up;
        p->role[ROLE_BODY].angle = 0.08f * up;
        p->role[ROLE_HEAD].angle += -0.06f * up;
        p->role[ROLE_BODY].sy *= 1 - 0.04f * up;
    }
    if (t->pop && frame >= t->pop && frame - t->pop < PUPPET_POP_FRAMES) {
        float f = (float)(frame - t->pop);
        float u = clamp01(f / 20), s = 0.2f + 0.8f * ease_out_back(u), wob = 0.16f * sinf(TAU * u) * (1 - u);
        p->role[ROLE_BODY].sx *= s * (1 - wob);
        p->role[ROLE_BODY].sy *= s * (1 + wob);
        float c = 0.6f + 0.4f * ease_out_back(clamp01(f / 14));
        p->role[ROLE_CARD].sx = p->role[ROLE_CARD].sy = c;
        p->role[ROLE_GLOW].alpha *= clamp01(f / 20);
        for (int i = 0; i < 4; i++) {
            float start = 16 + 5 * (float)i;
            PartPose *st = &p->role[ROLE_STAR1 + i];
            if (f < start) { st->hidden = true; continue; }
            float k = 0.2f + 0.8f * ease_out_back(clamp01((f - start) / 8));
            st->sx = st->sy = k;
        }
    }
}

void puppet_yarn(Pose *p, uint32_t seed, uint32_t frame, bool fullIdle) {
    pose_rest(p);
    if (!fullIdle) return;
    p->role[ROLE_BALL].angle = 0.05f * wave(frame, seed, 200);
    p->role[ROLE_THREAD].angle = 0.18f * wave(frame, seed * 3, 110);
}

void puppet_mouse(Pose *p, int type, uint32_t seed, uint32_t frame, int flash) {
    static const float PERIOD[3] = {16, 10, 22};
    pose_rest(p);
    float ph = TAU * (float)((frame + seed * 5) % 100000) / PERIOD[type >= 0 && type < 3 ? type : 0], s = sinf(ph);
    p->role[ROLE_LEG_FL].dy = p->role[ROLE_LEG_BR].dy = -1.2f * s;
    p->role[ROLE_LEG_FR].dy = p->role[ROLE_LEG_BL].dy = 1.2f * s;
    p->role[ROLE_BODY].angle = 0.07f * s;
    p->role[ROLE_HEAD].angle = -0.05f * s;
    p->role[ROLE_TAIL].angle = 0.35f * sinf(ph + 1);
    p->role[ROLE_EAR_L].angle = 0.1f * s;
    p->role[ROLE_EAR_R].angle = -0.1f * s;
    if (flash > 0) { p->flash = 0.85f; p->role[ROLE_BODY].dy = 1.5f; }
}

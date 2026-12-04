// Host tests for the puppet maths (3ds/source/rig.c) and animations (3ds/source/puppet.c).
#include "rig.h"
#include "puppet.h"
#include <math.h>
#include <stdio.h>

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, msg); failures++; } } while (0)
static bool near(float a, float b) { return fabsf(a - b) < 0.01f; }

// body (root), head on the body, eyes on the head; drawn eyes, body, head (eyes first to check the order).
static const RigPart PARTS[] = {
    {10, -1, ROLE_BODY, 10, 20, 0, -5},
    {11, 0, ROLE_HEAD, 10, 10, 0, -3},
    {12, 1, ROLE_EYES, 10, 8, 1, 0},
};
static const uint8_t ORDER[] = {2, 0, 1};
static const Rig RIG = {PARTS, ORDER, 3};

static void test_rest(void) {
    Pose p; pose_rest(&p);
    PartDraw d[3];
    int n = rig_solve(&RIG, &p, 100, 50, 1, 1, d);
    CHECK(n == 3, "three parts drawn");
    CHECK(d[0].sprite == 12 && d[1].sprite == 10 && d[2].sprite == 11, "back-to-front order");
    CHECK(near(d[1].x, 110) && near(d[1].y, 65), "body centre = origin + pivot + centre offset");
    CHECK(near(d[2].x, 110) && near(d[2].y, 57), "head centre at rest");
    CHECK(near(d[0].x, 111) && near(d[0].y, 58), "eyes centre at rest");
    CHECK(near(d[1].angle, 0) && near(d[1].sx, 1) && near(d[1].alpha, 1), "rest: no turn, scale 1, opaque");
}

static void test_turn_and_scale(void) {
    Pose p; pose_rest(&p);
    p.role[ROLE_BODY].angle = (float)M_PI / 2;   // a quarter turn clockwise on screen
    PartDraw d[3];
    rig_solve(&RIG, &p, 0, 0, 1, 1, d);
    // The head pivot sits 10 px above the body pivot: a clockwise quarter turn puts it 10 px to the right.
    CHECK(near(d[2].x, 20 + 3) && near(d[2].y, 20), "child follows the parent's turn");
    CHECK(near(d[2].angle, (float)M_PI / 2) && near(d[0].angle, (float)M_PI / 2), "turns add down the tree");

    pose_rest(&p);
    p.role[ROLE_HEAD].dx = 2; p.role[ROLE_HEAD].sy = 0.5f;
    rig_solve(&RIG, &p, 0, 0, 2, 2, d);
    CHECK(near(d[2].x, 24) && near(d[2].y, 2 * (10 - 1.5f)), "shift, own scale and puppet scale");
    CHECK(near(d[2].sx, 2) && near(d[2].sy, 1) && near(d[0].sy, 1), "scales multiply down the tree");
}

static void test_hidden(void) {
    Pose p; pose_rest(&p);
    p.role[ROLE_HEAD].hidden = true;
    p.role[ROLE_BODY].alpha = 0.5f;
    PartDraw d[3];
    int n = rig_solve(&RIG, &p, 0, 0, 1, 1, d);
    CHECK(n == 2 && d[0].sprite == 12 && d[1].sprite == 10, "a hidden part is skipped, its child is drawn");
    CHECK(near(d[0].alpha, 0.5f), "opacity multiplies down the tree");
}

// Animations: the cat blinks now and then (eyes or shut eyes, never both), a merge pop ends at rest,
// blink-only idle keeps everything but the eyes still.
static void test_cat_anim(void) {
    Pose p;
    int shut = 0, both = 0;
    for (uint32_t f = 0; f < 600; f++) {
        puppet_cat(&p, 3, 77, f, &(PuppetTimes){0}, false);
        bool open = !p.role[ROLE_EYES].hidden, closed = !p.role[ROLE_EYES_SHUT].hidden;
        shut += closed;
        both += open == closed;
        CHECK(near(p.role[ROLE_BODY].sy, 1) && near(p.role[ROLE_TAIL].angle, 0) && near(p.role[ROLE_HEAD].angle, 0),
              "blink-only idle: nothing else moves");
    }
    CHECK(both == 0, "eyes open or shut, never both or neither");
    CHECK(shut > 5 && shut < 120, "blinks a few times in 10 s");

    int moved = 0;
    for (uint32_t f = 0; f < 300; f++) { puppet_cat(&p, 3, 77, f, &(PuppetTimes){0}, true); moved += !near(p.role[ROLE_TAIL].angle, 0); }
    CHECK(moved > 200, "full idle: the tail sways");

    PuppetTimes t = {.pop = 1000};
    puppet_cat(&p, 4, 5, 1002, &t, false);
    CHECK(p.role[ROLE_STAR4].hidden, "stars wait during the pop");
    puppet_cat(&p, 4, 5, 1000 + PUPPET_POP_FRAMES, &t, false);
    CHECK(!p.role[ROLE_STAR4].hidden && near(p.role[ROLE_BODY].sx, 1) && near(p.role[ROLE_STAR4].sx, 1), "the pop ends at rest");

    t = (PuppetTimes){.shot = 500};
    puppet_cat(&p, 1, 5, 504, &t, false);
    CHECK(p.role[ROLE_PAW_R].angle < -1.0f, "the paw is up early in a swipe");
    puppet_cat(&p, 1, 5, 500 + PUPPET_SWIPE_FRAMES, &t, false);
    CHECK(near(p.role[ROLE_PAW_R].angle, 0), "and back down when it ends");
}

static void test_mouse_anim(void) {
    Pose p;
    float lo = 0, hi = 0;
    for (uint32_t f = 0; f < 40; f++) {
        puppet_mouse(&p, 0, 9, f, 0);
        if (p.role[ROLE_LEG_FL].dy < lo) lo = p.role[ROLE_LEG_FL].dy;
        if (p.role[ROLE_LEG_FL].dy > hi) hi = p.role[ROLE_LEG_FL].dy;
        CHECK(near(p.role[ROLE_LEG_FL].dy, p.role[ROLE_LEG_BR].dy) && near(p.role[ROLE_LEG_FL].dy, -p.role[ROLE_LEG_FR].dy),
              "diagonal legs step together");
    }
    CHECK(lo < -0.5f && hi > 0.5f, "the legs scurry");
    puppet_mouse(&p, 0, 9, 3, 4);
    CHECK(p.flash > 0.5f, "a hit mouse flashes white");
}

int test_rig_run(void) {
    test_rest();
    test_turn_and_scale();
    test_hidden();
    test_cat_anim();
    test_mouse_anim();
    return failures;
}

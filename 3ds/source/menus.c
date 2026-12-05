// Plain menu screens, the GBA's wording on the 3DS screens. Reads the Session, never changes it.
#include "menus.h"
#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include "fieldview.h"
#include "texts.h"

#define Z 0.5f
#define SMALL 0.50f
#define BODY 0.56f
#define HEAD 0.68f

static C2D_Font font;
static C2D_TextBuf buf;

static const u32 INK = 0xFF553D2D, DIM = 0xFF8A7A66, CARD = 0xFFF2FBFF, ACCENT = 0xFF1C6AC0, WHITE = 0xFFFFFFFF;

void menus_init(C2D_Font f) {
    font = f;
    buf = C2D_TextBufNew(4096);
}

void menus_exit(void) {
    if (buf) C2D_TextBufDelete(buf);
    buf = NULL; font = NULL;
}

// ---- Primitives ----------------------------------------------------------------------

static void rrect(float x, float y, float w, float h, float r, u32 c) {
    C2D_DrawRectSolid(x + r, y, Z, w - 2 * r, h, c);
    C2D_DrawRectSolid(x, y + r, Z, w, h - 2 * r, c);
    C2D_DrawCircleSolid(x + r, y + r, Z, r, c);
    C2D_DrawCircleSolid(x + w - r, y + r, Z, r, c);
    C2D_DrawCircleSolid(x + r, y + h - r, Z, r, c);
    C2D_DrawCircleSolid(x + w - r, y + h - r, Z, r, c);
}

// Text with its top at y; align is 0, C2D_AlignCenter or C2D_AlignRight; wrap > 0 wraps at that width.
static void text(const char *str, float x, float y, float scale, u32 color, u32 align, float wrap) {
    C2D_Text t;
    C2D_TextFontParse(&t, font, buf, str);
    C2D_TextOptimize(&t);
    if (wrap > 0) C2D_DrawText(&t, C2D_WithColor | C2D_WordWrap | align, x, y, Z, scale, scale, color, wrap);
    else C2D_DrawText(&t, C2D_WithColor | align, x, y, Z, scale, scale, color);
}

static void light_background(void) {
    u32 top = C2D_Color32(0xFB, 0xF3, 0xE2, 255), bot = C2D_Color32(0xEF, 0xE2, 0xC8, 255);
    C2D_DrawRectangle(0, 0, Z, 320, 240, top, top, bot, bot);
}

// ---- Top screen: the title -------------------------------------------------------------

// "Scores to Beat": the rivals and the player's best runs, merged by day (the GBA's draw_title).
static void scores(const Session *s, float y) {
    text("Scores to Beat", 200, y, HEAD, 0xFF6BD3FF, C2D_AlignCenter, 0);
    int shown = 0, ri = 0, pi = 0;
    char t[32];
    while (shown < 6) {
        bool player = pi < 5 && s->runs[pi] > 0 && (ri >= 6 || s->runs[pi] >= RIVAL_DAY[ri]);
        if (!player && ri >= 6) break;
        float ly = y + 24 + shown * 17;
        u32 c = player ? 0xFF6BD3FF : WHITE;
        snprintf(t, sizeof t, "%d. %s", shown + 1, player ? "You" : RIVAL_NAME[ri]);
        text(t, 130, ly, BODY, c, 0, 0);
        snprintf(t, sizeof t, "Day %d", player ? s->runs[pi] : RIVAL_DAY[ri]);
        text(t, 270, ly, BODY, c, C2D_AlignRight, 0);
        if (player) pi++; else ri++;
        shown++;
    }
}

static void title_top(const Session *s) {
    u32 skyTop = C2D_Color32(0x2C, 0x4A, 0x8C, 255), skyBot = C2D_Color32(0x5A, 0x86, 0xC8, 255);
    C2D_DrawRectangle(0, 0, Z, 400, 240, skyTop, skyTop, skyBot, skyBot);
    text("H O L D F A S T", 200, 12, 1.0f, WHITE, C2D_AlignCenter, 0);
    text("Match-3 Tower Defense", 200, 44, BODY, WHITE, C2D_AlignCenter, 0);
    scores(s, 72);
    text("Cats vs Mice", 200, 212, BODY, WHITE, C2D_AlignCenter, 0);
    // Mascots, bobbing like the GBA's.
    float bob = (float)((s->frameCount / 20) % 2);
    fieldview_draw_tile_icon((Tile){1, K_SENTRY, 3}, 24, 120 + bob, 64);
    fieldview_draw_enemy_icon(E_BOSS, 300, 110 - bob, 80);
}

bool menus_draw_top(const Session *s) {
    if (!buf) return false;
    C2D_TextBufClear(buf);   // once a frame, here: menus_draw_bottom adds to the same buffer
    if (s->screen == SCR_TITLE || (s->screen == SCR_HELP && s->helpReturn == SCR_TITLE)) { title_top(s); return true; }
    if (s->screen == SCR_SAMPLE) { fieldview_draw_sample(s); return true; }
    return false;
}

// ---- Bottom screen -------------------------------------------------------------------

static void title_bottom(void) {
    text("Holdfast", 160, 14, 0.9f, INK, C2D_AlignCenter, 0);
    text("Cats vs Mice", 160, 46, SMALL, DIM, C2D_AlignCenter, 0);
    text("UP/DOWN, then A - or tap", 160, 196, SMALL, DIM, C2D_AlignCenter, 0);
    text("SELECT: gallery", 160, 214, SMALL, DIM, C2D_AlignCenter, 0);
}

void menus_frame_times(char *out, size_t n) {
    snprintf(out, n, "Frame: CPU %.1f ms   GPU %.1f ms", (double)C3D_GetProcessingTime(), (double)C3D_GetDrawingTime());
}

// The gallery: the page, the idle setting, and this frame's cost (citro3d's own timers, ms).
static void sample_bottom(const Session *s) {
    static const char *const PAGE[SAMPLE_PAGES] = {"Tower Cats I-IV", "Gun Cats I-IV", "Archer Cats I-IV", "Ice Cats I-IV",
                                                   "Chests I-IV and the raw tiles", "Icebergs I-IV", "Mouse, Shrew, Rat, Rat King"};
    char t[96];
    text("Gallery", 160, 10, 0.9f, INK, C2D_AlignCenter, 0);
    if (s->sampleCrowd) text("The crowd", 160, 44, BODY, INK, C2D_AlignCenter, 0);
    else {
        snprintf(t, sizeof t, "%s %d/%d %s", s->samplePage > 0 ? "<" : " ", s->samplePage + 1, SAMPLE_PAGES, s->samplePage < SAMPLE_PAGES - 1 ? ">" : " ");
        text(t, 160, 44, SMALL, DIM, C2D_AlignCenter, 0);
        text(PAGE[s->samplePage], 160, 62, BODY, INK, C2D_AlignCenter, 0);
    }
    text(s->idleFull ? "Idle: full (breathing, tail, ears)" : "Idle: blinking only", 160, 92, BODY, INK, C2D_AlignCenter, 0);
    int n = s->sampleCrowd ? MAX_ENEMIES + SAMPLE_KINGS : s->samplePage == SAMPLE_PAGE_MICE ? 8 : 0;
    snprintf(t, sizeof t, "Mice walking: %d", n);
    text(t, 160, 118, BODY, INK, C2D_AlignCenter, 0);
    menus_frame_times(t, sizeof t);
    strncat(t, "   (16.7 = 60 fps)", sizeof t - strlen(t) - 1);
    text(t, 160, 146, SMALL, INK, C2D_AlignCenter, 0);
    text("LEFT/RIGHT: page    A: pop (chests: open)", 160, 176, SMALL, DIM, C2D_AlignCenter, 0);
    text("L: idle    R: 240 mice and 2 Rat Kings", 160, 194, SMALL, DIM, C2D_AlignCenter, 0);
    text("B: back to the title", 160, 212, SMALL, DIM, C2D_AlignCenter, 0);
}

static void pause_bottom(void) {
    text("Paused", 160, 14, 0.9f, INK, C2D_AlignCenter, 0);
    text("A: resume  B: save & quit  R: how to play", 160, 192, SMALL, DIM, C2D_AlignCenter, 0);
    text("SELECT: tips  L: music  START: resume", 160, 210, SMALL, DIM, C2D_AlignCenter, 0);
}

static void help_bottom(const Session *s) {
    int page = s->helpPage < HELP_PAGES ? s->helpPage : HELP_PAGES - 1;
    rrect(6, 6, 308, 228, 10, CARD);
    text(HELP_TITLE[page], 16, 12, HEAD, INK, 0, 0);
    text(HELP_TEXT[page], 16, 40, BODY, INK, 0, 288);
    char t[48];
    snprintf(t, sizeof t, "%s %d/%d %s     B: back", page > 0 ? "<" : " ", page + 1, HELP_PAGES, page < HELP_PAGES - 1 ? ">" : " ");
    text(t, 160, 212, SMALL, DIM, C2D_AlignCenter, 0);
}

// The selected reward in full (the touch buttons below list every offer by name).
static void reward_bottom(const Session *s) {
    const Game *g = &s->g;
    char t[64];
    snprintf(t, sizeof t, "%s beaten! Choose a reward", ENEMY_NAME[E_BOSS]);
    text(t, 160, 6, BODY, INK, C2D_AlignCenter, 0);
    if (!g->nOffered) return;
    const Offer *o = &g->offered[s->perkSel < g->nOffered ? s->perkSel : 0];
    rrect(8, 28, 304, 60, 10, CARD);
    float x = 16, w = 288;
    if (o->perk == P_PLACE) {
        fieldview_draw_tile_icon((Tile){1, o->kind, o->tier}, 14, 32, 52);
        x = 74; w = 230;
    }
    const char *title = "", *body = "";
    char tb[48], bb[64];
    if (o->perk == P_PLACE && o->kind == K_ICEBERG) {
        snprintf(tb, sizeof tb, "%s %s", BLOCK_NAME, roman(o->tier)); title = tb;
        snprintf(bb, sizeof bb, "Goes in %s. Slows enemies.", WATER_THE); body = bb;
    } else if (o->perk == P_PLACE) {
        if (o->kind == K_CACHE) snprintf(tb, sizeof tb, "%s", CHEST_NAME[o->tier <= MAX_TIER ? o->tier : 0]);
        else snprintf(tb, sizeof tb, "Level %s %s", roman(o->tier), o->kind < K_COUNT ? BUILT_NAME[o->kind] : "?");
        title = tb; body = PERK_TEXT[P_PLACE];
    } else if (o->perk == P_RICH_CACHES) {
        title = PERK_TITLE[o->perk];
        snprintf(bb, sizeof bb, "Chests give %d%% more moves.", o->tier); body = bb;
    } else if (o->perk == P_HEARTS) {
        snprintf(tb, sizeof tb, "+%d %s", o->tier, o->tier == 1 ? "Heart" : "Hearts"); title = tb;
        body = PERK_TEXT[P_HEARTS];
    } else if (o->perk < P_COUNT) {
        title = PERK_TITLE[o->perk]; body = PERK_TEXT[o->perk];
    }
    text(title, x, 32, HEAD, INK, 0, 0);
    text(body, x, 56, SMALL, DIM, 0, w);
}

static void place_bottom(const Session *s) {
    const Game *g = &s->g;
    const Tile *p = &g->pending;
    text("Place your reward", 160, 10, HEAD + 0.06f, INK, C2D_AlignCenter, 0);
    rrect(8, 44, 304, 76, 10, CARD);
    fieldview_draw_tile_icon(*p, 16, 50, 64);
    char t[48];
    if (p->kind == K_CACHE) snprintf(t, sizeof t, "%s", CHEST_NAME[p->tier <= MAX_TIER ? p->tier : 0]);
    else snprintf(t, sizeof t, "%s %s", p->kind == K_ICEBERG ? BLOCK_NAME : p->kind < K_COUNT ? BUILT_NAME[p->kind] : "?", roman(p->tier));
    text(t, 90, 52, HEAD, INK, 0, 0);
    if (p->kind == K_ICEBERG) snprintf(t, sizeof t, "Goes in %s.", WATER_THE);
    text(p->kind == K_ICEBERG ? t : PERK_TEXT[P_PLACE], 90, 78, SMALL, DIM, 0, 214);
    text(p->kind == K_ICEBERG ? "LEFT/RIGHT: move   A: place here" : "D-pad: move   A: place here", 160, 132, BODY, INK,
         C2D_AlignCenter, 0);
}

// One line of the run summary: a label on the left, its value right-aligned.
static void summary_line(float y, const char *label, const char *value) {
    text(label, 14, y, SMALL, INK, 0, 0);
    text(value, 170, y, SMALL, INK, C2D_AlignRight, 0);
}

static void over_bottom(const Session *s) {
    const Game *g = &s->g;
    char t[48], v[24];
    snprintf(t, sizeof t, "The %s has fallen", BASE_NAME);
    text(t, 160, 6, HEAD, INK, C2D_AlignCenter, 0);
    snprintf(t, sizeof t, "Day %d   Rank #%d", g->day, session_rank(s, g->day));
    text(t, 160, 30, HEAD, ACCENT, C2D_AlignCenter, 0);
    rrect(6, 56, 172, 134, 10, CARD);
    snprintf(v, sizeof v, "%lu", (unsigned long)(g->miceBeaten > 999999 ? 999999 : g->miceBeaten));
    summary_line(62, "Mice beaten", v);
    snprintf(v, sizeof v, "%u", (unsigned)g->kingsBeaten); summary_line(80, "Rat Kings beaten", v);
    snprintf(v, sizeof v, "%lu", (unsigned long)(g->merges > 999999 ? 999999 : g->merges)); summary_line(98, "Merges", v);
    snprintf(v, sizeof v, "%u %s", (unsigned)g->bestCombo, g->bestCombo == 1 ? "match" : "matches"); summary_line(116, "Best combo", v);
    snprintf(v, sizeof v, "%d%s", g->heartsLost / 2, g->heartsLost & 1 ? ".5" : ""); summary_line(134, "Hearts lost", v);
    // The best cat still standing: the highest level, Tower/Gun/Archer/Ice Cats only.
    int bk = -1, bt = 0;
    for (int y = 0; y < BH; y++)
        for (int x = 0; x < BW; x++) {
            Tile tl = g->board[y][x];
            if (tl.id && tl.kind <= K_FROST && tl.tier > bt) { bt = tl.tier; bk = tl.kind; }
        }
    if (bk >= 0) snprintf(v, sizeof v, "%s %s", BUILT_NAME[bk], roman(bt));
    else snprintf(v, sizeof v, "none");
    summary_line(152, "Best cat", "");
    text(v, 170, 168, SMALL, INK, C2D_AlignRight, 0);
    // Your best runs, this one highlighted.
    rrect(184, 56, 130, 134, 10, CARD);
    text("Your best runs", 249, 62, SMALL, INK, C2D_AlignCenter, 0);
    bool marked = false;
    for (int i = 0; i < 5; i++) {
        if (s->runs[i] <= 0) { if (i == 0) text("none yet", 249, 82, SMALL, DIM, C2D_AlignCenter, 0); break; }
        bool me = !marked && s->overRecorded && s->runs[i] == g->day;
        if (me) marked = true;
        snprintf(t, sizeof t, "%d. Day %d%s", i + 1, s->runs[i], me ? "  <" : "");
        text(t, 196, 82 + i * 18, SMALL, me ? ACCENT : INK, 0, 0);
    }
    text("A: back to title", 10, 206, BODY, DIM, 0, 0);
}

bool menus_draw_bottom(const Session *s) {
    if (!buf) return false;
    if (s->screen == SCR_PLAY && (s->g.phase == PH_DAY || s->g.phase == PH_NIGHT)) return false;
    light_background();
    if (s->screen == SCR_TITLE) title_bottom();
    else if (s->screen == SCR_PAUSE) pause_bottom();
    else if (s->screen == SCR_HELP) help_bottom(s);
    else if (s->screen == SCR_SAMPLE) sample_bottom(s);
    else if (s->g.phase == PH_PERK) reward_bottom(s);
    else if (s->g.phase == PH_PLACE) place_bottom(s);
    else over_bottom(s);
    return true;
}

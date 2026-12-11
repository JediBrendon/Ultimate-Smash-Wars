/* Ultimate Smash Wars - application: screens, menus, flow, settings. Platform independent. */
#include "app.h"
#include "model.h"

enum { S_TITLE, S_MENU, S_SETUP, S_SELECT, S_STAGE, S_BATTLE, S_RESULTS, S_OPTIONS, S_HOWTO, S_DIFF, S_RUN, S_RECORDS, S_LAUNCH, S_CONTROLS };
typedef struct {
    int magic, music, sfx, stocks, shake, hitbox, last_stage, tapjump, items;
    unsigned unlock[2];                                           /* one bit per fighter */
    int matches, wins, kos, falls, fs_used, cuts, classic_clear[4], survival_best, survival_runs;
    int fighter_wins[NUM_FIGHTERS], fighter_plays[NUM_FIGHTERS];
} Settings;
#define SAVE_MAGIC 0x4C535704
static Settings set = { SAVE_MAGIC, 7, 8, 3, 1, 0, 0, 0, 2 };

static struct { int type[4], level[4], fighter[4], skin[4], stage, stocks, training; } cfg = { { 1, 2, 0, 0 }, { 5, 5, 5, 5 }, { 0, 1, 2, 3 }, { 0, 0, 0, 0 }, 0, 3, 0 };

static int state = S_LAUNCH, next_state = -1, fade = 255, tick, quit_req;
static Nav nav; static unsigned prev_held; static int prev_touch, hold_t[4];
static Match M;
/* Classic ladder / Survival run state (mode 0 = ordinary VS or training) */
static struct { int mode, diff, round, continues, score, wins, phase, p_stocks, o_stocks, carry_pct, opp[8], opp_skin[8], cur_opp, cur_skin, cur_stage, cur_lv, kos, last_gain, from_battle; unsigned rng; } run;
static int slot_of[MAX_F], pad_of[MAX_F];

/* ---- helpers ---- */
static const char *level_label(int lv) { return lv <= 0 ? "Dummy" : ai_level_name(lv); }
static const char *WEAPON_NAME[] = { "Unarmed", "Lightsaber", "Double-bladed saber", "Dual sabers", "Blaster", "Spear" };
static float stat_min[3], stat_max[3];

/* ---- records and unlockable fighters ---- */
enum { U_ALWAYS, U_MATCHES, U_WINS, U_KOS, U_CLEAR, U_CLEARHARD, U_CLEAREXP, U_FS, U_CUTS, U_SURV };
static const struct { unsigned char type; short val; } UNL[NUM_FIGHTERS] = {
    {0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},                         /* the first twelve are available from the start */
    {U_WINS,3},{U_MATCHES,6},{U_CLEAR,1},{U_KOS,40},{U_CUTS,2},{U_WINS,8},{U_KOS,80},{U_MATCHES,15},   /* mace anakin ahsoka dooku grievous mando jango jabba */
    {U_CLEARHARD,1},{U_FS,3},{U_WINS,12},{U_MATCHES,20},{U_MATCHES,10},{U_KOS,120},{U_SURV,5},{U_CLEAR,2},   /* palpatine lando quigon padme jarjar greedo bossk thrawn */
    {U_WINS,20},{U_SURV,3},{U_MATCHES,25},{U_KOS,200},{U_FS,8},{U_CLEAR,3},{U_WINS,30},{U_MATCHES,30},       /* cadbane wicket r2d2 ig88 ventress revan grogu finn */
    {U_SURV,8},{U_KOS,300},{U_CLEAREXP,1},{U_WINS,40},                                                     /* phasma ackbar fennec ezra */
    {0,0},{0,0},{0,0},{0,0} };                                                                               /* b1 b2 droideka commando: open from the start */                                                    /* phasma ackbar fennec ezra */
static int is_unlocked(int i) { return i < 0 || i >= NUM_FIGHTERS || UNL[i].type == U_ALWAYS || (set.unlock[i >> 5] >> (i & 31)) & 1u; }
static int unl_have(int type) {
    switch (type) {
    case U_MATCHES: return set.matches; case U_WINS: return set.wins; case U_KOS: return set.kos; case U_FS: return set.fs_used; case U_CUTS: return set.cuts;
    case U_CLEAR: return set.classic_clear[0] + set.classic_clear[1] + set.classic_clear[2] + set.classic_clear[3];
    case U_CLEARHARD: return set.classic_clear[2] + set.classic_clear[3]; case U_CLEAREXP: return set.classic_clear[3]; case U_SURV: return set.survival_best;
    }
    return 0;
}
static void unl_text(int i, char *b, int n) {
    int v = UNL[i].val;
    switch (UNL[i].type) {
    case U_MATCHES: snprintf(b, n, "Play %d matches", v); break; case U_WINS: snprintf(b, n, "Win %d matches", v); break; case U_KOS: snprintf(b, n, "Score %d KOs", v); break;
    case U_FS: snprintf(b, n, "Use %d Final Smashes", v); break; case U_CUTS: snprintf(b, n, "Cut a saber %d times", v); break;
    case U_CLEAR: snprintf(b, n, "Clear Classic %d time%s", v, v > 1 ? "s" : ""); break; case U_CLEARHARD: snprintf(b, n, "Clear Classic on Hard"); break;
    case U_CLEAREXP: snprintf(b, n, "Clear Classic on Expert"); break; case U_SURV: snprintf(b, n, "Survival: beat %d in a row", v); break; default: snprintf(b, n, "Unlocked"); }
}
static char toast_txt[3][44]; static int toast_t[3];
static void toast(const char *s) { for (int k = 0; k < 3; k++) if (toast_t[k] <= 0) { snprintf(toast_txt[k], sizeof toast_txt[k], "%s", s); toast_t[k] = 260; return; } }
static void save_settings(void);
static void unlock_check(void) {
    for (int i = 0; i < NUM_FIGHTERS; i++) if (!is_unlocked(i) && unl_have(UNL[i].type) >= UNL[i].val) {
        set.unlock[i >> 5] |= 1u << (i & 31); char b[44]; snprintf(b, sizeof b, "UNLOCKED: %s", PRESETS[i].name); toast(b); synth_sfx(SY_WIN);
    }
    save_settings();
}

static void sfx_ui(int id) { synth_sfx(id); }
static void apply_volume(void) { synth_volume(set.music / 10.0f, set.sfx / 10.0f); }
static void save_settings(void) { plat_save(&set, sizeof set); }
static int human_count(void) { int c = 0; for (int i = 0; i < 4; i++) c += cfg.type[i] == 1; return c; }
static int active_count(void) { int c = 0; for (int i = 0; i < 4; i++) c += cfg.type[i] != 0; return c; }
static int nth_active(int n) { for (int i = 0; i < 4; i++) if (cfg.type[i] && n-- == 0) return i; return -1; }

static int gov_level;                                                      /* 0 = as set in Options, 1 = light models forced, 2 = light models + basic lighting (set by the frame-time governor) */
static void apply_lighting(void) { render_set_lighting(((set.hitbox & 8) == 0) && gov_level < 2); }
static void go(int s) { if (next_state < 0) { next_state = s; } }
/* model detail: FULL / HD / FAST (set.hitbox bits 2 = fast, 16 = HD). n = fighters in a match (0 in menus). HD doubles the triangles, so it is used in menus everywhere but only in
   1v1 battles on the PC; 3-4 fighters always get the light models, and the 3DS never uses HD in battle. */
static void apply_detail(int n) {
    int fast = (set.hitbox & 2) != 0 || n >= 3 || gov_level >= 1, hd = !fast && (set.hitbox & 16) != 0;
#ifdef __3DS__
    if (n > 0) hd = 0;
#else
    if (n > 2) hd = 0;
#endif
    model_set_fast(fast); model_set_hd(hd);
}
static void music_for(int s) {
    switch (s) { case S_LAUNCH: break; case S_TITLE: synth_music(MUS_TITLE); break; case S_BATTLE: synth_music(synth_battle_track(cfg.stage)); break; case S_RESULTS: synth_music(MUS_RESULTS); break; default: synth_music(MUS_MENU); }
    synth_ambient(s == S_BATTLE ? cfg.stage : -1);
    if (s != S_BATTLE) apply_detail(0);                                      /* menus always show the full-detail (or HD) models */
}

/* ---- input ---- */
static void build_nav(const RawIn pads[MAX_PADS]) {
    unsigned held = 0; int touch = 0, tx = 0, ty = 0, np = plat_pad_count(); if (np > MAX_PADS) np = MAX_PADS; if (np < 1) np = 1;
    for (int i = 0; i < np; i++) {
        held |= pads[i].held;
        if (pads[i].lx < -0.55f) held |= K_LEFT; if (pads[i].lx > 0.55f) held |= K_RIGHT; if (pads[i].ly < -0.55f) held |= K_UP; if (pads[i].ly > 0.55f) held |= K_DOWN;
        if (pads[i].touch) { touch = 1; tx = pads[i].tx; ty = pads[i].ty; }
    }
    nav.pressed = held & ~prev_held; nav.repeat = nav.pressed; const unsigned dirs[4] = { K_UP, K_DOWN, K_LEFT, K_RIGHT };
    for (int d = 0; d < 4; d++) { if (held & dirs[d]) { hold_t[d]++; if (hold_t[d] > 18 && (hold_t[d] - 18) % 5 == 0) nav.repeat |= dirs[d]; } else hold_t[d] = 0; }
    nav.held = held; nav.tap = touch && !prev_touch; nav.touching = touch; if (touch) { nav.tx = tx; nav.ty = ty; }
    prev_held = held; prev_touch = touch;
}
static Pad raw_to_pad(const RawIn *r) {
    Pad p; p.held = 0; float ax = r->lx; if (r->held & K_LEFT) ax = -1.0f; if (r->held & K_RIGHT) ax = 1.0f;
    if (ax < -0.3f) p.held |= PB_LEFT; if (ax > 0.3f) p.held |= PB_RIGHT; if (fabsf(ax) < 0.3f) ax = 0;
    if ((r->held & K_DOWN) || r->ly > 0.65f) p.held |= PB_DOWN;
    if ((r->held & K_UP) || r->ly < -0.65f) p.held |= PB_UP;   /* up is only a direction (up tilt / up air / up special); X is the one jump button */
    if (r->held & K_X) p.held |= PB_JUMP;
    if (r->held & K_A) p.held |= PB_ATTACK; if (r->held & K_B) p.held |= PB_SPECIAL;
    if (r->held & K_Y) p.held |= PB_FORCE;
    if (r->held & (K_L | K_R)) p.held |= PB_SHIELD; if (r->held & (K_ZL | K_ZR)) p.held |= PB_SMASH;
    p.ax = ax; return p;
}
#define NAVP(k) (nav.pressed & (k))
#define NAVR(k) (nav.repeat & (k))

/* ---- drawing helpers ---- */
static void bottom_bg(void) {
    gfx_target(SCR_BOT); gfx_rect(0, 0, BOT_W, BOT_H, RGB(10, 14, 34));
    for (int y = 0; y < BOT_H; y += 40) gfx_rect(0, y, BOT_W, 40, RGBA(30, 50, 110, 14 + (y / 40) * 4));
    ui_stars(BOT_W, BOT_H, tick);
}
static void top_bg_title(int dim) { gfx_target(SCR_TOP); ui_bg(-1, dim); ui_stars(TOP_W, TOP_H, tick); }
static void arrows(int x, int y, int w, int h, int sel, const char *label) {                 /* a "< value >" control */
    ui_panel(x, y, w, h, sel ? RGBA(58, 74, 130, 240) : RGBA(22, 28, 56, 220), sel ? GOLD : RGBA(110, 124, 180, 255));
    ui_text(x + 5, y + (h - 12) / 2, "<", sel ? GOLD : GREY, 1); ui_text(x + w - 12, y + (h - 12) / 2, ">", sel ? GOLD : GREY, 1);
    ui_text_c(x + w / 2, y + (h - 12) / 2, label, WHITE, 1);
}

/* ---- title ---- */
static const int FEATURED[] = { 0, 1, 6, 3, 5, 12, 17, 22, 27, 30, 35, 2, 9, 14, 20, 38 };
/* ---- launch card: an original studio title card for Jedi Brendon Productions (gold on black, a light sweep across the name) ---- */
static int launch_t;
static void launch_star(int cx, int cy, int r, u32 col) {                        /* a four-point star */
    int q = r / 5 + 1;
    gfx_tri(cx, cy - r, cx - q, cy, cx + q, cy, col); gfx_tri(cx, cy + r, cx - q, cy, cx + q, cy, col);
    gfx_tri(cx - r, cy, cx, cy - q, cx, cy + q, col); gfx_tri(cx + r, cy, cx, cy - q, cx, cy + q, col);
}
static void screen_launch(void) {
    int t = ++launch_t;
    if ((NAVP(K_START | K_A) || nav.tap) && t > 20) { go(S_TITLE); return; }
    if (t > 290) { go(S_TITLE); return; }
    gfx_target(SCR_TOP); gfx_rect(0, 0, TOP_W, TOP_H, RGB(2, 3, 8)); ui_stars(TOP_W, TOP_H, tick);
    int cx = TOP_W / 2, ty = 96, a = t < 24 ? 0 : (t < 70 ? (t - 24) * 255 / 46 : 255);                     /* how much of the card is revealed */
    int half = (int)(150.0f * fminf(1.0f, t / 60.0f));
    gfx_rect(cx - half, ty - 30, half * 2, 1, RGBA(255, 214, 64, 200)); gfx_rect(cx - half, ty + 52, half * 2, 1, RGBA(255, 214, 64, 200));      /* gold rules draw outward from the centre */
    gfx_rect(cx - half / 2, ty - 28, half, 1, RGBA(255, 214, 64, 90)); gfx_rect(cx - half / 2, ty + 50, half, 1, RGBA(255, 214, 64, 90));
    float rise = t < 90 ? (90 - t) * 0.12f : 0.0f;                                                            /* the name drifts up a few pixels as it settles */
    if (a > 0) {
        launch_star(cx, ty - 14 + (int)rise, 9, RGBA(255, 236, 160, a));
        ui_text_c(cx + 1, ty + 1 + (int)rise, "JEDI BRENDON", RGBA(120, 70, 8, a), 3); ui_text_c(cx, ty + (int)rise, "JEDI BRENDON", RGBA(255, 214, 64, a), 3);
        ui_text_c(cx + 1, ty + 31 + (int)rise, "PRODUCTIONS", RGBA(120, 70, 8, a), 2); ui_text_c(cx, ty + 30 + (int)rise, "PRODUCTIONS", RGBA(255, 244, 200, a), 2);
    }
    if (t > 70 && t < 150) {                                                                                  /* the light sweep: a slanted white band crossing the name */
        int bx = cx - 130 + (t - 70) * 3, x0 = bx, x1 = bx + 22, y0 = ty - 2, y1 = ty + 24;
        if (x1 > cx - 120 && x0 < cx + 120) { int a0 = x0 < cx - 120 ? cx - 120 : x0, a1 = x1 > cx + 120 ? cx + 120 : x1; gfx_tri(a0 + 8, y0, a1 + 8, y0, a0, y1, RGBA(255, 255, 255, 60)); gfx_tri(a1 + 8, y0, a1, y1, a0, y1, RGBA(255, 255, 255, 60)); }
    }
    if (t > 110) ui_text_c(cx, ty + 62, "PRESENTS", RGBA(160, 168, 190, t < 150 ? (t - 110) * 255 / 40 : 255), 1);
    if (t > 250) { gfx_rect(0, 0, TOP_W, TOP_H, RGBA(0, 0, 0, (t - 250) * 255 / 40)); }
    gfx_target(SCR_BOT); gfx_rect(0, 0, BOT_W, BOT_H, RGB(2, 3, 8)); ui_stars(BOT_W, BOT_H, tick);
    if (t > 40) ui_text_c(BOT_W / 2, 110, "A FAN PROJECT", RGBA(160, 168, 190, t < 80 ? (t - 40) * 255 / 40 : 255), 1);
    if (t > 250) gfx_rect(0, 0, BOT_W, BOT_H, RGBA(0, 0, 0, (t - 250) * 255 / 40));
}

static void screen_title(void) {
    if (tick % 270 == 90) synth_sfx_who(SY_BREATH, 1, -45, 38);          /* Vader is on the horizon, and he is breathing */
    if (NAVP(K_START | K_A) || nav.tap) { sfx_ui(SY_OK); go(S_MENU); }
    top_bg_title(0);
    int bob = (int)(sinf(tick * 0.04f) * 2.0f); ui_logo(TOP_W / 2, 14 + bob, 384);
    int gx = (tick / 300) % 8;
    for (int k = 0; k < 5; k++) {                                          /* fighters standing on the horizon */
        int pre = FEATURED[(gx * 2 + k) % 16], x = 40 + k * 80, fr = ((tick / 30) % 2) ? FR_IDLE1 : FR_IDLE0;
        render_frame_xy(pre, 0, fr, x, 228, 96, k < 2, WHITE);
    }
    gfx_rect(0, 226, TOP_W, 14, RGBA(6, 8, 20, 190)); gfx_rect(0, 226, TOP_W, 1, RGBA(120, 160, 255, 120));
    { u32 gc = RGBA(255, 214, 64, 190); int m = 6, L = 22;                                                    /* gold corner brackets framing the screen */
      gfx_rect(m, m, L, 1, gc); gfx_rect(m, m, 1, L, gc); gfx_rect(TOP_W - m - L, m, L, 1, gc); gfx_rect(TOP_W - m - 1, m, 1, L, gc);
      gfx_rect(m, TOP_H - m - 1, L, 1, gc); gfx_rect(m, TOP_H - m - L, 1, L, gc); gfx_rect(TOP_W - m - L, TOP_H - m - 1, L, 1, gc); gfx_rect(TOP_W - m - 1, TOP_H - m - L, 1, L, gc);
      int pw = 120, pulse = 60 + (int)(40.0f * sinf(tick * 0.08f)); gfx_rect(TOP_W / 2 - pw, 148, pw * 2, 1, RGBA(255, 214, 64, pulse)); gfx_rect(TOP_W / 2 - pw, 170, pw * 2, 1, RGBA(255, 214, 64, pulse)); }
    if ((tick / 30) % 2 == 0) { ui_text_c(TOP_W / 2, 152, "PRESS START", WHITE, 2); ui_text(TOP_W / 2 - 92, 152, ">>", GOLD, 2); ui_text(TOP_W / 2 + 76, 152, "<<", GOLD, 2); }
    ui_text_c(TOP_W / 2, 228, "44 fighters  -  174 skins  -  28 arenas  -  CPU rivals", GREY, 1);
    ui_text(3, 4, "BUILD " LSW_BUILD, GREY, 1);
    bottom_bg();
    ui_text_c(BOT_W / 2, 18, "ULTIMATE SMASH WARS", GOLD, 2);
    ui_text_c(BOT_W / 2, 52, "A fan-made platform fighter", WHITE, 1);
    if ((tick / 30) % 2 == 0) ui_text_c(BOT_W / 2, 104, "Touch the screen", WHITE, 2);
    ui_text_c(BOT_W / 2, 132, "or press START", GREY, 1);
    ui_wrap(14, 176, BOT_W - 28, "Unofficial fan project. Star Wars and its characters belong to their owners. Not for sale.", DIM);
    ui_text_r(BOT_W - 6, 226, "v1.0", DIM, 1);
}

/* ---- main menu ---- */
static int menu_sel;
static const char *MENU_ITEM[] = { "VS BATTLE", "CLASSIC", "SURVIVAL", "TRAINING", "RECORDS", "OPTIONS", "CONTROLS", "HOW TO PLAY", "EXIT" };
static const char *MENU_DESC[] = { "Fight 2-4 fighters. Add CPU rivals at 9 difficulty levels. Items optional.",
    "Fight your way up an 8-round ladder to a boss. Pick Easy to Expert. Clearing it unlocks fighters.",
    "How many rivals can you beat on one set of stocks? Damage carries over between fights.",
    "Practice combos on a dummy. See hitboxes and damage numbers.",
    "Your stats and the fighters still to unlock, with how to get each one.",
    "Volume, stocks, items, screen shake and model detail.", "Pick a fighter to see every button, attack and special that fighter has.",
    "Basic controls, the Force meter, Final Smash and special rules.", "Close the game." };
static void start_run(int mode);
static void start_setup(int training);
static void screen_menu(void) {
    const int N = 9;
    if (NAVR(K_UP)) { menu_sel = (menu_sel + N - 1) % N; sfx_ui(SY_MOVE); }
    if (NAVR(K_DOWN)) { menu_sel = (menu_sel + 1) % N; sfx_ui(SY_MOVE); }
    int act = NAVP(K_A) ? menu_sel : -1;
    for (int i = 0; i < N; i++) if (ui_hit(&nav, 30, 3 + i * 26, 260, 23)) { menu_sel = i; act = i; }
    if (NAVP(K_B)) { sfx_ui(SY_BACK); go(S_TITLE); }
    if (act >= 0) {
        sfx_ui(SY_OK);
        switch (act) { case 0: start_setup(0); break; case 1: start_run(1); break; case 2: start_run(2); break; case 3: start_setup(1); break; case 4: go(S_RECORDS); break;
                       case 5: go(S_OPTIONS); break; case 6: go(S_CONTROLS); break; case 7: go(S_HOWTO); break; default: quit_req = 1; }
    }
    top_bg_title(70); ui_logo(TOP_W / 2, 10, 300);
    ui_panel(40, 104, 320, 70, RGBA(8, 12, 30, 215), RGBA(110, 124, 180, 255));
    ui_text_c(TOP_W / 2, 110, MENU_ITEM[menu_sel], GOLD, 2); ui_wrap(48, 132, 304, MENU_DESC[menu_sel], GREY);
    int a = FEATURED[(tick / 240) % 16], b = FEATURED[(tick / 240 + 7) % 16], fr = ((tick / 30) % 2) ? FR_IDLE1 : FR_IDLE0;
    render_frame_xy(a, 0, fr, 90, 226, 128, 0, WHITE); render_frame_xy(b, 1, fr, 310, 226, 128, 1, WHITE);
    gfx_rect(0, 226, TOP_W, 14, RGBA(6, 8, 20, 190));
    bottom_bg();
    for (int i = 0; i < N; i++) ui_button(30, 3 + i * 26, 260, 23, MENU_ITEM[i], i == menu_sel);
}

/* ---- VS setup ---- */
static int setup_row;
static void start_setup(int training) {
    cfg.training = training;
    if (training) { cfg.type[0] = 1; cfg.type[1] = 2; cfg.type[2] = cfg.type[3] = 0; cfg.level[1] = 0; sfx_ui(SY_OK); setup_row = 0; go(S_SELECT); }
    else { if (cfg.level[1] == 0) cfg.level[1] = 5; setup_row = 0; go(S_SETUP); }
}
static void cycle_type(int s, int d) {
    for (int tries = 0; tries < 3; tries++) {
        cfg.type[s] = (cfg.type[s] + d + 3) % 3;
        if (cfg.type[s] == 1 && human_count() > plat_pad_count()) continue;          /* not enough controllers for another human */
        break;
    }
}
static void screen_setup(void) {
    int rows = 6;
    if (NAVR(K_UP)) { setup_row = (setup_row + rows - 1) % rows; sfx_ui(SY_MOVE); }
    if (NAVR(K_DOWN)) { setup_row = (setup_row + 1) % rows; sfx_ui(SY_MOVE); }
    int dx = (NAVR(K_RIGHT) ? 1 : 0) - (NAVR(K_LEFT) ? 1 : 0), lv = (NAVR(K_R | K_Y) ? 1 : 0) - (NAVR(K_L | K_X) ? 1 : 0);
    if (setup_row < 4) {
        if (dx) { cycle_type(setup_row, dx); sfx_ui(SY_MOVE); }
        if (lv && cfg.type[setup_row] == 2) { cfg.level[setup_row] += lv; if (cfg.level[setup_row] < 1) cfg.level[setup_row] = 1; if (cfg.level[setup_row] > 9) cfg.level[setup_row] = 9; sfx_ui(SY_MOVE); }
    } else if (setup_row == 4 && dx) { cfg.stocks += dx; if (cfg.stocks < 1) cfg.stocks = 1; if (cfg.stocks > 9) cfg.stocks = 9; set.stocks = cfg.stocks; sfx_ui(SY_MOVE); }
    int go_ok = active_count() >= 2;
    for (int s = 0; s < 4; s++) {
        int y = 30 + s * 32;
        if (ui_hit(&nav, 44, y, 92, 28)) { setup_row = s; cycle_type(s, 1); sfx_ui(SY_MOVE); }
        if (cfg.type[s] == 2) {
            if (ui_hit(&nav, 142, y, 24, 28) && cfg.level[s] > 1) { cfg.level[s]--; sfx_ui(SY_MOVE); }
            if (ui_hit(&nav, 288, y, 24, 28) && cfg.level[s] < 9) { cfg.level[s]++; sfx_ui(SY_MOVE); }
        }
    }
    if (ui_hit(&nav, 120, 162, 24, 28) && cfg.stocks > 1) { cfg.stocks--; set.stocks = cfg.stocks; sfx_ui(SY_MOVE); }
    if (ui_hit(&nav, 176, 162, 24, 28) && cfg.stocks < 9) { cfg.stocks++; set.stocks = cfg.stocks; sfx_ui(SY_MOVE); }
    int start = (NAVP(K_A | K_START) && (setup_row == 5 || NAVP(K_START))) || ui_hit(&nav, 60, 196, 200, 34);
    if (start) { if (go_ok) { sfx_ui(SY_OK); setup_row = 0; go(S_SELECT); } else sfx_ui(SY_BACK); }
    if (NAVP(K_B)) { sfx_ui(SY_BACK); go(S_MENU); }

    top_bg_title(80); ui_text_c(TOP_W / 2, 10, "VS BATTLE", GOLD, 3);
    ui_panel(40, 52, 320, 120, RGBA(8, 12, 30, 210), RGBA(110, 124, 180, 255));
    ui_text(54, 62, "Players", GREY, 1);
    for (int s = 0; s < 4; s++) {
        char b[48]; const char *t = cfg.type[s] == 0 ? "-- off --" : (cfg.type[s] == 1 ? "Human" : "CPU");
        if (cfg.type[s] == 2) snprintf(b, sizeof b, "P%d  CPU  Lv%d %s", s + 1, cfg.level[s], level_label(cfg.level[s])); else snprintf(b, sizeof b, "P%d  %s", s + 1, t);
        ui_text(54, 88 + s * 18, b, cfg.type[s] ? PCOL[s] : DIM, 1);
    }
    { char b[40]; snprintf(b, sizeof b, "Stocks: %d", cfg.stocks); ui_text(54, 156, b, WHITE, 1); }
    if (!go_ok) ui_text_c(TOP_W / 2, 190, "Need at least 2 fighters!", RGB(255, 90, 90), 1);
    ui_text_c(TOP_W / 2, 208, "D-Pad: change    L/R: CPU level    A: start", GREY, 1);
    ui_text_c(TOP_W / 2, 222, "CPU levels: 1-3 Easy  4-6 Normal  7-8 Hard  9 Expert", DIM, 1);
    bottom_bg();
    ui_text_c(BOT_W / 2, 8, "WHO IS FIGHTING?", WHITE, 1);
    for (int s = 0; s < 4; s++) {
        int y = 30 + s * 32; char b[32];
        ui_text(8, y + 8, (char[3]){ 'P', (char)('1' + s), 0 }, PCOL[s], 1);
        ui_button(44, y, 92, 28, cfg.type[s] == 0 ? "OFF" : (cfg.type[s] == 1 ? "HUMAN" : "CPU"), setup_row == s);
        if (cfg.type[s] == 2) { snprintf(b, sizeof b, "Lv%d %s", cfg.level[s], level_label(cfg.level[s])); arrows(142, y, 170, 28, setup_row == s, b); }
        else if (cfg.type[s] == 1) ui_text(146, y + 8, "uses controller", DIM, 1);
    }
    { char b[16]; snprintf(b, sizeof b, "%d", cfg.stocks); ui_text(8, 170, "Stocks", WHITE, 1); arrows(120, 162, 80, 28, setup_row == 4, b); }
    ui_button(60, 196, 200, 34, go_ok ? "NEXT: PICK FIGHTERS" : "NEED 2 FIGHTERS", setup_row == 5);
}

/* ---- character select ---- */
static int sel_slot, sel_cur, sel_skin, sel_loaded_pre = -1, sel_loaded_skin = -1;
static int rand_fighter(void) { int c = 0, pick[NUM_FIGHTERS]; for (int i = 0; i < NUM_FIGHTERS; i++) if (is_unlocked(i)) pick[c++] = i; return c ? pick[(int)((tick * 2654435761u >> 8) % (unsigned)c)] : 0; }
static void select_begin(void) { sel_slot = 0; int s = nth_active(0); sel_cur = cfg.fighter[s]; sel_skin = cfg.skin[s]; sel_loaded_pre = -1; }
static void run_begin(void);
static void confirm_pick(void) {
    if (!is_unlocked(sel_cur)) { sfx_ui(SY_BACK); return; }
    int s = nth_active(sel_slot); cfg.fighter[s] = sel_cur; cfg.skin[s] = sel_skin; sfx_ui(SY_OK); synth_sfx_who(SY_V_INTRO, sel_cur, 0, 95);
    if (sel_slot + 1 < active_count()) { sel_slot++; int n = nth_active(sel_slot); sel_cur = cfg.fighter[n]; sel_skin = cfg.skin[n]; }
    else if (run.mode) { run_begin(); go(S_RUN); } else go(S_STAGE);
}
static int sel_last_voice = -1;
static void screen_select(void) {
    if (sel_cur == 1 && (sel_last_voice != 1 || tick % 270 == 0)) synth_sfx_who(SY_BREATH, 1, 0, 55);     /* hovering Vader: respirator */
    sel_last_voice = sel_cur;
    int s = nth_active(sel_slot); int col = sel_cur % 9, row = sel_cur / 9;
    if (NAVR(K_LEFT)) { col = (col + 8) % 9; sfx_ui(SY_MOVE); } if (NAVR(K_RIGHT)) { col = (col + 1) % 9; sfx_ui(SY_MOVE); }
    if (NAVR(K_UP)) { row = (row + 4) % 5; sfx_ui(SY_MOVE); } if (NAVR(K_DOWN)) { row = (row + 1) % 5; sfx_ui(SY_MOVE); }
    sel_cur = row * 9 + col; if (sel_cur >= NUM_FIGHTERS) sel_cur = NUM_FIGHTERS - 1; if (sel_skin >= skin_count(sel_cur)) sel_skin = 0;
    if (NAVP(K_R | K_X)) { sel_skin = (sel_skin + 1) % skin_count(sel_cur); sfx_ui(SY_MOVE); } if (NAVP(K_L | K_Y)) { sel_skin = (sel_skin + skin_count(sel_cur) - 1) % skin_count(sel_cur); sfx_ui(SY_MOVE); }
    if (NAVP(K_SELECT)) { sel_cur = rand_fighter(); sel_skin = (tick / 7) % skin_count(sel_cur); sfx_ui(SY_OK); }
    for (int i = 0; i < NUM_FIGHTERS; i++) if (ui_hit(&nav, 6 + (i % 9) * 34, 30 + (i / 9) * 38, 32, 36)) { if (i == sel_cur) { confirm_pick(); } else { sel_cur = i; if (sel_skin >= skin_count(i)) sel_skin = 0; sfx_ui(SY_MOVE); } }
    if (ui_hit(&nav, 4, 3, 44, 22)) { sfx_ui(SY_BACK); if (sel_slot > 0) sel_slot--; else go(run.mode ? S_DIFF : (cfg.training ? S_MENU : S_SETUP)); }
    if (ui_hit(&nav, 52, 3, 60, 22)) { sel_cur = rand_fighter(); sel_skin = (tick / 7) % skin_count(sel_cur); sfx_ui(SY_OK); }
    if (ui_hit(&nav, 116, 3, 52, 22)) { sel_skin = (sel_skin + 1) % skin_count(sel_cur); sfx_ui(SY_MOVE); }
    if (NAVP(K_A)) confirm_pick();
    if (NAVP(K_B)) { sfx_ui(SY_BACK); if (sel_slot > 0) { sel_slot--; int n = nth_active(sel_slot); sel_cur = cfg.fighter[n]; sel_skin = cfg.skin[n]; } else go(run.mode ? S_DIFF : (cfg.training ? S_MENU : S_SETUP)); }
    s = nth_active(sel_slot); if (s < 0) s = 0;
    const Preset *p = &PRESETS[sel_cur];
    if (sel_loaded_pre != sel_cur || sel_loaded_skin != sel_skin) { gfx_unload_prefix("c"); sel_loaded_pre = sel_cur; sel_loaded_skin = sel_skin; }

    top_bg_title(110);
    ui_panel(8, 8, 150, 196, RGBA(8, 12, 30, 190), PCOL[s]);
    int fr = ((tick / 30) % 2) ? FR_IDLE1 : FR_IDLE0;
    if (tick % 240 > 190) fr = FR_WINDUP + (tick % 240 - 190) / 20 % 3;      /* now and then show an attack pose */
    render_frame_xy(sel_cur, sel_skin, fr, 83, 170, 128, 0, is_unlocked(sel_cur) ? WHITE : RGB(8, 8, 14));
    gfx_rect(23, 172, 120, 2, RGBA(255, 255, 255, 40));
    { char b[40]; snprintf(b, sizeof b, "Skin %d/%d", sel_skin + 1, skin_count(sel_cur)); ui_text_c(83, 180, skin_label(sel_cur, sel_skin), GOLD, 1); ui_text_c(83, 193, b, GREY, 1);
      int nk = skin_count(sel_cur), ds = nk > 10 ? 7 : (nk > 5 ? 9 : 18), dw = nk > 10 ? 5 : (nk > 5 ? 6 : 14), x0 = 83 - (nk * ds - (ds - dw)) / 2;
      for (int k = 0; k < nk; k++) gfx_rect(x0 + k * ds, 14, dw, 6, k == sel_skin ? GOLD : DIM); }
    int ix = 166; ui_text(ix, 10, is_unlocked(sel_cur) ? p->name : "???", WHITE, 2);
    if (!is_unlocked(sel_cur)) { char b[48]; unl_text(sel_cur, b, sizeof b); ui_text(ix, 40, "LOCKED", RGB(255, 120, 90), 2); ui_wrap(ix, 66, 190, b, GOLD); ui_text(ix, 100, "Not available yet. See RECORDS.", GREY, 1); } else {
    ui_text(ix, 34, p->weapon >= 0 && p->weapon <= 5 ? WEAPON_NAME[p->weapon] : "", GREY, 1);
    if (p->arms4) ui_text(ix, 46, "Four arms", GREY, 1);
    const char *lab[3] = { "Weight", "Speed", "Air" }; float v[3] = { p->weight, p->run, p->air };
    for (int k = 0; k < 3; k++) { float fr2 = 0.15f + 0.85f * (v[k] - stat_min[k]) / (stat_max[k] - stat_min[k] + 0.001f); ui_text(ix, 62 + k * 14, lab[k], GREY, 1); ui_bar(ix + 56, 63 + k * 14, 150, 9, fr2, k == 0 ? RGB(230, 120, 80) : (k == 1 ? RGB(90, 200, 120) : RGB(110, 160, 255))); }
    { static const char *SL[4] = { "B", "Side B", "Up B", "Down B" }, *SA[4] = { "ZL+B", "ZL+Side", "ZL+Up", "ZL+Down" };
      int alt = (nav.held & (K_ZL | K_ZR)) ? 1 : 0;
      for (int k = 0; k < 4; k++) { ui_text(ix, 104 + k * 12, alt ? SA[k] : SL[k], alt ? GOLD : GREY, 1); ui_text(ix + 56, 104 + k * 12, p->spec_name[k + alt * 4], WHITE, 1); }
      ui_text(ix + 150, 34, alt ? "ALT SPECIALS" : "ZL/ZR = ALT", alt ? GOLD : DIM, 1); }
    ui_text(ix, 156, "Final", GREY, 1); ui_text(ix + 56, 156, p->fs_name, GOLD, 1); }
    for (int k = 0; k < 4; k++) {                                                          /* slot strip */
        int x = 166 + k * 56; int sl = nth_active(k); if (sl < 0) continue;
        ui_panel(x, 170, 52, 52, RGBA(8, 12, 30, 200), k == sel_slot ? GOLD : PCOL[sl]);
        ui_portrait(k <= sel_slot ? (k == sel_slot ? sel_cur : cfg.fighter[sl]) : cfg.fighter[sl], x + 8, 172, 36);
        char b[16]; if (cfg.type[sl] == 2 && cfg.level[sl] == 0) snprintf(b, sizeof b, "Dummy"); else snprintf(b, sizeof b, cfg.type[sl] == 2 ? "CPU%d" : "P%d", cfg.type[sl] == 2 ? cfg.level[sl] : sl + 1); ui_text_c(x + 26, 209, b, PCOL[sl], 1);
    }
    ui_text_c(TOP_W / 2, 224, cfg.training ? "Pick your fighter, then the dummy" : "Pick fighters for each player", GREY, 1);

    bottom_bg();
    ui_button(4, 3, 44, 22, "BACK", 0); ui_button(52, 3, 60, 22, "RANDOM", 0); ui_button(116, 3, 52, 22, "SKIN", 0);
    { char b[32]; if (cfg.type[s] == 2 && cfg.level[s] == 0) snprintf(b, sizeof b, "Dummy target"); else snprintf(b, sizeof b, cfg.type[s] == 2 ? "P%d  CPU Lv%d" : "P%d  Human", s + 1, cfg.level[s]); ui_text_r(BOT_W - 6, 8, b, PCOL[s], 1); }
    for (int i = 0; i < NUM_FIGHTERS; i++) {
        int x = 6 + (i % 9) * 34, y = 30 + (i / 9) * 38; ui_portrait(i, x, y, 32); if (!is_unlocked(i)) { gfx_rect(x, y, 32, 32, RGBA(4, 6, 16, 205)); ui_text_c(x + 16, y + 9, "?", GREY, 2); }
        for (int k = 0; k < active_count(); k++) { int sl = nth_active(k); if (k < sel_slot && cfg.fighter[sl] == i) { gfx_rect(x, y, 10, 10, PCOL[sl]); ui_text_plain(x + 2, y - 1, (char[2]){ (char)('1' + sl), 0 }, RGB(0, 0, 0), 1); } }
        if (i == sel_cur) { u32 c = (tick / 8) % 2 ? GOLD : WHITE; gfx_rect(x - 2, y - 2, 36, 2, c); gfx_rect(x - 2, y + 32, 36, 2, c); gfx_rect(x - 2, y - 2, 2, 36, c); gfx_rect(x + 32, y - 2, 2, 36, c); }
    }
    ui_text_c(BOT_W / 2, 226, "A pick  B back  X/Y skin  SELECT random", DIM, 1);
}

/* ---- stage select ---- */
static int stage_sel;
#define GRID_COLS 6
#define GRID_N (NUM_STAGES + 1)                    /* every arena plus Random */
static const char *const STAGE_SHORT[NUM_STAGES] = { "Arena", "Trench", "Theed", "Mustafar", "Hoth", "Cloud", "Tatooine", "Endor", "Geonosis", "Kamino", "Skyline", "Naboo", "Kashyyyk", "Jedha", "Dagobah", "Barge", "Yavin 4", "Scarif", "S.Base", "Takodana", "Mandalor", "Exegol", "Temple", "Order 66", "Office", "Senate", "Throne", "Reactor" };
static void grid_rect(int i, int *x, int *y, int *w, int *h) { *w = 50; *h = 31; *x = 2 + (i % GRID_COLS) * 53; *y = 16 + (i / GRID_COLS) * 44; }
static int stage_loaded = -2;
static void screen_stage(void) {
    if (NAVR(K_LEFT)) { stage_sel = (stage_sel + GRID_N - 1) % GRID_N; sfx_ui(SY_MOVE); }
    if (NAVR(K_RIGHT)) { stage_sel = (stage_sel + 1) % GRID_N; sfx_ui(SY_MOVE); }
    if (NAVR(K_DOWN)) { stage_sel = stage_sel + GRID_COLS < GRID_N ? stage_sel + GRID_COLS : stage_sel % GRID_COLS; sfx_ui(SY_MOVE); }
    if (NAVR(K_UP)) {
        int n = stage_sel - GRID_COLS; if (n < 0) { n = stage_sel + (GRID_N / GRID_COLS) * GRID_COLS; if (n >= GRID_N) n -= GRID_COLS; }
        stage_sel = n; sfx_ui(SY_MOVE);
    }
    int act = NAVP(K_A | K_START) ? 1 : 0;
    for (int i = 0; i < GRID_N; i++) { int x, y, w, h; grid_rect(i, &x, &y, &w, &h); if (ui_hit(&nav, x, y, w, h)) { if (stage_sel == i) act = 1; else sfx_ui(SY_MOVE); stage_sel = i; } }
    if (NAVP(K_B)) { sfx_ui(SY_BACK); sel_slot = active_count() - 1; go(S_SELECT); }
    if (act) { cfg.stage = stage_sel == NUM_STAGES ? (int)((tick * 2654435761u >> 12) % NUM_STAGES) : stage_sel; set.last_stage = stage_sel; sfx_ui(SY_OK); go(S_BATTLE); }
    if (stage_loaded != stage_sel) { gfx_unload_prefix("bg"); stage_loaded = stage_sel; }          /* keep texture memory low on 3DS: only the hovered backdrop stays loaded */
    gfx_target(SCR_TOP);
    if (stage_sel < NUM_STAGES) {
        ui_bg(stage_sel, 0); gfx_rect(0, 176, TOP_W, 64, RGBA(4, 6, 16, 200)); gfx_rect(0, 176, TOP_W, 1, GOLD);
        ui_text_c(TOP_W / 2, 184, STAGE_NAMES[stage_sel], GOLD, 2); ui_text_c(TOP_W / 2, 208, STAGE_BLURB[stage_sel], WHITE, 1); if (stage_next_scene(stage_sel) >= 0) { char sc[64]; snprintf(sc, sizeof sc, "Scene change: %s", STAGE_NAMES[stage_next_scene(stage_sel)]); ui_text_c(TOP_W / 2, 224, sc, RGB(120, 200, 255), 1); }
    } else { ui_bg(-1, 60); ui_text_c(TOP_W / 2, 100, "RANDOM STAGE", GOLD, 3); ui_text_c(TOP_W / 2, 140, "Let fate choose the arena.", WHITE, 1); }
    bottom_bg(); ui_text_c(BOT_W / 2, 3, "SELECT STAGE", WHITE, 1);
    for (int i = 0; i < GRID_N; i++) {
        int x, y, w, h, sel = i == stage_sel; grid_rect(i, &x, &y, &w, &h);
        if (i < NUM_STAGES) { char nm[8]; snprintf(nm, sizeof nm, "th%d", i); gfx_blit(gfx_image(nm), 0, 0, 80, 36, x, y, w, h, 0, sel ? WHITE : RGBA(170, 170, 190, 255)); }
        else { gfx_rect(x, y, w, h, RGBA(22, 28, 56, 255)); ui_text_c(x + w / 2, y + 10, "?", GOLD, 2); }
        gfx_rect(x, y + h - 13, w, 12, RGBA(4, 6, 16, 190));
        char tag[12]; snprintf(tag, sizeof tag, "%s", i < NUM_STAGES ? STAGE_SHORT[i] : "Random"); ui_text_c(x + w / 2, y + h - 13, tag, sel ? GOLD : WHITE, 1);
        gfx_rect(x, y, w, 1, sel ? GOLD : RGBA(90, 104, 160, 255)); gfx_rect(x, y + h - 1, w, 1, sel ? GOLD : RGBA(90, 104, 160, 255));
        gfx_rect(x, y, 1, h, sel ? GOLD : RGBA(90, 104, 160, 255)); gfx_rect(x + w - 1, y, 1, h, sel ? GOLD : RGBA(90, 104, 160, 255));
        if (sel) { gfx_rect(x - 1, y - 1, w + 2, 1, GOLD); gfx_rect(x - 1, y + h, w + 2, 1, GOLD); gfx_rect(x - 1, y - 1, 1, h + 2, GOLD); gfx_rect(x + w, y - 1, 1, h + 2, GOLD); }
    }
}

/* ---- battle ---- */
static int bt_count, bt_paused, bt_sel, bt_dummy, bt_hitbox, bt_last_hit, bt_combo, bt_combo_t, bt_max;
static float bt_last_pct, bt_prev_pct; static int breath_t;
static void start_battle(void) {
    int pre[4], skin[4], cpu[4], lvl[4], n = 0;
    for (int s = 0; s < 4; s++) if (cfg.type[s]) {
        pre[n] = cfg.fighter[s]; skin[n] = cfg.skin[s]; cpu[n] = cfg.type[s] == 2; lvl[n] = cfg.level[s]; slot_of[n] = s; n++; }
    int hn = 0; for (int i = 0; i < n; i++) pad_of[i] = cpu[i] ? 0 : hn++;
    match_init(&M, cfg.stage, n, pre, skin, cpu, lvl, 1000u + (unsigned)tick * 7919u);
    apply_detail(n);                                                       /* 3-4 fighters on screen: lighter models keep the frame rate (and the 3DS draw list) in check */
    for (int i = 0; i < n; i++) { M.f[i].stocks = cfg.stocks; M.f[i].is_cpu = cpu[i]; M.f[i].level = lvl[i]; }
    if (run.mode && n >= 2) { M.f[0].stocks = run.p_stocks; M.f[1].stocks = run.o_stocks; M.f[0].percent = (float)run.carry_pct; }
    M.items_level = cfg.training ? 0 : set.items; M.item_timer = 300; M.scene_on = cfg.training ? 0 : !(set.hitbox & 32);
    M.training = cfg.training; bt_count = cfg.training ? 0 : 180; bt_paused = 0; bt_sel = 0; bt_dummy = 0; bt_hitbox = set.hitbox & 1;
    bt_last_hit = 0; bt_combo = 0; bt_combo_t = 0; bt_max = 0; bt_last_pct = 0; bt_prev_pct = 0;
    render_begin(&M); music_for(S_BATTLE); breath_t = 120;
}
static const int DUMMY_LV[] = { 0, 3, 6, 9 }; static const char *DUMMY_NAME[] = { "Standing still", "CPU Easy (3)", "CPU Normal (6)", "CPU Expert (9)" };
static void screen_battle(const RawIn pads[MAX_PADS]) {
    int start_edge = 0, np = plat_pad_count() > MAX_PADS ? MAX_PADS : plat_pad_count(); for (int i = 0; i < np; i++) if (NAVP(K_START)) { start_edge = 1; break; }
    if (!bt_paused && !M.over && ui_hit(&nav, BOT_W - 74, 4, 68, 20)) start_edge = 1;
    int just_paused = 0;
    if (start_edge && !M.over && bt_count <= 0) { bt_paused = !bt_paused; bt_sel = 0; sfx_ui(SY_OK); just_paused = bt_paused; }
    if (!bt_paused) {
        for (int i = 0; i < M.n; i++) if (bt_count == 150 - i * 20) synth_sfx_who(SY_IGNITE, M.f[i].preset, (int)((M.f[i].x - 576.0f) / 576.0f * 70.0f), 70);
        for (int i = 0; i < M.n; i++) if (bt_count == 172 - i * 20) synth_sfx_who(SY_V_INTRO, M.f[i].preset, (int)((M.f[i].x - 576.0f) / 576.0f * 70.0f), 80);     /* each fighter's own call as the match starts */
        { int vader = -1; for (int i = 0; i < M.n; i++) if (M.f[i].alive && M.f[i].preset == 1) { vader = i; break; }
          if (vader >= 0 && !M.over) { if (--breath_t <= 0) { synth_sfx_who(SY_BREATH, 1, (int)((M.f[vader].x - 576.0f) / 576.0f * 70.0f), 55); breath_t = 238; } } }
        if (bt_count > 0) { bt_count--; if (bt_count == 120 || bt_count == 60) sfx_ui(SY_BEEP); if (bt_count == 0) { sfx_ui(SY_GO); bt_count = -1; } }
        else {
            if (bt_count < 0) bt_count--; if (bt_count < -45) bt_count = cfg.training ? 0 : 0;
            Pad hp[MAX_F]; memset(hp, 0, sizeof hp);
            for (int i = 0; i < M.n; i++) if (!M.f[i].is_cpu) hp[i] = raw_to_pad(&pads[pad_of[i] < MAX_PADS ? pad_of[i] : 0]);
            match_step(&M, hp);
            for (int k = 0; k < M.nsfx; k++) {                                  /* play each distinct (sound, fighter) once per frame */
                int dup = 0; for (int j = 0; j < k; j++) if (M.sfx[j] == M.sfx[k] && M.sfx_pre[j] == M.sfx_pre[k]) dup = 1;
                if (!dup) synth_sfx_who(M.sfx[k], M.sfx_pre[k] == 255 ? -1 : M.sfx_pre[k], M.sfx_pan[k], M.sfx[k] >= SFX_VATK ? 90 : 100);
            }
            if (M.training && M.n > 1) {                                       /* damage readout */
                float pc = M.f[1].percent; if (pc > bt_prev_pct + 0.01f) { bt_last_pct = pc - bt_prev_pct; bt_combo = bt_combo_t > 0 ? bt_combo + 1 : 1; bt_combo_t = 70; if (bt_combo > bt_max) bt_max = bt_combo; } bt_prev_pct = pc;
                if (bt_combo_t > 0 && --bt_combo_t == 0) bt_combo = 0;
                if (M.f[1].percent > 999) M.f[1].percent = 0;
            }
        }
        render_update(&M, set.shake);
        if (gov_level) { gfx_target(SCR_TOP); ui_text(4, TOP_H - 12, gov_level == 1 ? "AUTO LITE" : "AUTO LITE+", GREY, 1); }
        if (M.over && M.over_timer > 150) { sfx_ui(SY_WIN); run.from_battle = run.mode != 0; go(run.mode ? S_RUN : S_RESULTS); }
    } else {                                                                   /* pause menu */
        int items = cfg.training ? 6 : 3;
        if (NAVR(K_UP)) { bt_sel = (bt_sel + items - 1) % items; sfx_ui(SY_MOVE); } if (NAVR(K_DOWN)) { bt_sel = (bt_sel + 1) % items; sfx_ui(SY_MOVE); }
        int act = NAVP(K_A) ? bt_sel : -1; for (int i = 0; i < items; i++) if (ui_hit(&nav, 40, 60 + i * 28, 240, 24)) { bt_sel = i; act = i; }
        int dx = (NAVR(K_RIGHT) ? 1 : 0) - (NAVR(K_LEFT) ? 1 : 0);
        if (!just_paused && NAVP(K_B | K_START)) { bt_paused = 0; sfx_ui(SY_BACK); act = -1; }
        if (cfg.training) {
            if (bt_sel == 2 && (dx || act == 2)) { bt_dummy = (bt_dummy + (dx ? dx : 1) + 4) % 4; if (M.n > 1) { M.f[1].is_cpu = 1; M.f[1].level = DUMMY_LV[bt_dummy]; } sfx_ui(SY_MOVE); act = -1; }
            if (bt_sel == 3 && (dx || act == 3)) { bt_hitbox = !bt_hitbox; set.hitbox = (set.hitbox & ~1) | bt_hitbox; sfx_ui(SY_MOVE); act = -1; }
            if (act == 0) { bt_paused = 0; sfx_ui(SY_OK); }
            else if (act == 1) { int d = bt_dummy, hb = bt_hitbox; start_battle(); bt_dummy = d; bt_hitbox = hb; if (M.n > 1) { M.f[1].is_cpu = 1; M.f[1].level = DUMMY_LV[d]; } sfx_ui(SY_OK); }
            else if (act == 4) { if (M.n > 1) { M.f[1].percent = 0; M.f[0].percent = 0; M.f[0].force = M.f[1].force = 100; M.f[0].fs_meter = 100; } bt_paused = 0; sfx_ui(SY_OK); }
            else if (act == 5) { sfx_ui(SY_BACK); go(S_MENU); }
        } else {
            if (act == 0) { bt_paused = 0; sfx_ui(SY_OK); } else if (act == 1) { start_battle(); sfx_ui(SY_OK); } else if (act == 2) { sfx_ui(SY_BACK); run.mode = 0; go(S_MENU); }
        }
    }
    render_top(&M, bt_count > 0 ? bt_count : (bt_count < 0 ? bt_count : 0), cfg.training && bt_hitbox);
    render_bottom_hud(&M, !bt_paused);
    if (cfg.training) {
        char b[64]; snprintf(b, sizeof b, "Last hit %.1f%%   Combo %d   Best %d", bt_last_pct, bt_combo, bt_max); ui_text(8, 226, b, GOLD, 1);
    }
    if (bt_paused) {
        gfx_target(SCR_TOP); gfx_rect(0, 0, TOP_W, TOP_H, RGBA(0, 0, 10, 140)); ui_text_c(TOP_W / 2, 100, "PAUSED", WHITE, 4);
        gfx_target(SCR_BOT); gfx_rect(0, 0, BOT_W, BOT_H, RGBA(6, 8, 20, 225)); ui_text_c(BOT_W / 2, 20, "PAUSED", GOLD, 3);
        if (cfg.training) {
            char b[40]; ui_button(40, 60, 240, 24, "RESUME", bt_sel == 0); ui_button(40, 88, 240, 24, "RESET MATCH", bt_sel == 1);
            snprintf(b, sizeof b, "DUMMY: %s", DUMMY_NAME[bt_dummy]); ui_button(40, 116, 240, 24, b, bt_sel == 2);
            snprintf(b, sizeof b, "HITBOXES: %s", bt_hitbox ? "ON" : "OFF"); ui_button(40, 144, 240, 24, b, bt_sel == 3);
            ui_button(40, 172, 240, 24, "HEAL + FILL METERS", bt_sel == 4); ui_button(40, 200, 240, 24, "QUIT TO MENU", bt_sel == 5);
        } else { ui_button(40, 60, 240, 24, "RESUME", bt_sel == 0); ui_button(40, 88, 240, 24, "RESTART MATCH", bt_sel == 1); ui_button(40, 116, 240, 24, "QUIT TO MENU", bt_sel == 2); }
    }
}

/* ---- results ---- */
static int res_sel, res_order[MAX_F];
static void results_begin(void) {
    for (int i = 0; i < M.n; i++) res_order[i] = i;
    for (int a = 0; a < M.n; a++) for (int b = a + 1; b < M.n; b++) {
        const Fighter *x = &M.f[res_order[a]], *y = &M.f[res_order[b]];
        float sx = (res_order[a] == M.winner ? 1e6f : 0) + x->stocks * 1000 + x->kos * 10 - x->deaths, sy = (res_order[b] == M.winner ? 1e6f : 0) + y->stocks * 1000 + y->kos * 10 - y->deaths;
        if (sy > sx) { int t = res_order[a]; res_order[a] = res_order[b]; res_order[b] = t; }
    }
    res_sel = 0;
}
static void screen_results(void) {
    if (NAVR(K_LEFT)) { res_sel = (res_sel + 2) % 3; sfx_ui(SY_MOVE); } if (NAVR(K_RIGHT)) { res_sel = (res_sel + 1) % 3; sfx_ui(SY_MOVE); }
    int act = NAVP(K_A) ? res_sel : -1; if (NAVP(K_B)) act = 2; if (NAVP(K_X)) act = 1;
    for (int i = 0; i < 3; i++) if (ui_hit(&nav, 6 + i * 104, 194, 100, 36)) { res_sel = i; act = i; }
    if (act >= 0) { sfx_ui(SY_OK); if (act == 0) go(S_BATTLE); else if (act == 1) { sel_slot = 0; go(S_SELECT); } else go(S_MENU); }
    gfx_target(SCR_TOP); ui_bg(M.winner >= 0 ? cfg.stage : -1, 90); ui_stars(TOP_W, TOP_H, tick);
    int w = M.winner >= 0 ? M.winner : res_order[0];
    if (M.winner >= 0) {
        const Fighter *f = &M.f[w]; gfx_rect(120, 196, 160, 3, RGBA(255, 255, 255, 60));
        render_frame_xy(f->preset, f->skin, FR_VICTORY, 200, 204, 192, 0, WHITE);
        ui_text_c(TOP_W / 2, 8, "WINNER", GOLD, 3); ui_text_c(TOP_W / 2, 214, PRESETS[f->preset].name, PCOL[w], 2);
        int x = 8; for (int k = 1; k < M.n; k++) { const Fighter *o = &M.f[res_order[k]]; render_frame_xy(o->preset, o->skin, FR_HURT, x + 32, 200, 64, 0, RGBA(200, 200, 220, 255)); x += 56; }
    } else { ui_text_c(TOP_W / 2, 90, "DRAW", GOLD, 5); }
    bottom_bg(); ui_text_c(BOT_W / 2, 4, "RESULTS", WHITE, 1);
    for (int r = 0; r < M.n; r++) {
        const Fighter *f = &M.f[res_order[r]]; int y = 18 + r * 43; char b[48]; const char *ord[] = { "1st", "2nd", "3rd", "4th" };
        ui_panel(6, y, 308, 40, RGBA(10, 14, 34, 215), PCOL[res_order[r]]); ui_text(12, y + 14, ord[r], r == 0 ? GOLD : GREY, 1);
        ui_portrait(f->preset, 44, y + 2, 36); ui_text(88, y + 4, PRESETS[f->preset].name, WHITE, 1);
        snprintf(b, sizeof b, f->is_cpu ? "CPU Lv%d" : "Player %d", f->is_cpu ? f->level : res_order[r] + 1); ui_text_r(308, y + 4, b, PCOL[res_order[r]], 1);
        snprintf(b, sizeof b, "KOs %d  Falls %d  Dmg %d%%", f->kos, f->deaths, (int)f->dmg_dealt); ui_text(88, y + 22, b, GREY, 1);
    }
    ui_button(6, 194, 100, 36, "REMATCH", res_sel == 0); ui_button(110, 194, 100, 36, "FIGHTERS", res_sel == 1); ui_button(214, 194, 100, 36, "MENU", res_sel == 2);
}


/* ---- records bookkeeping ---- */
static void record_match(void) {
    if (cfg.training) return;
    int humans = 0; for (int i = 0; i < M.n; i++) if (!M.f[i].is_cpu) humans++;
    if (!humans) return;
    set.matches++;
    for (int i = 0; i < M.n; i++) if (!M.f[i].is_cpu) {
        const Fighter *f = &M.f[i]; set.kos += f->kos; set.falls += f->deaths; set.fs_used += f->fs_used; set.cuts += f->cuts_made; set.fighter_plays[f->preset]++;
        if (M.winner == i) { set.wins++; set.fighter_wins[f->preset]++; }
    }
}

/* ---- Classic ladder and Survival ---- */
static const int LADDER_STAGES[8] = { 0, 6, 8, 11, 4, 5, 2, 3 };
static const int DIFF_BASE[4] = { 1, 3, 5, 7 };
static const char *const DIFF_NAME[4] = { "EASY", "NORMAL", "HARD", "EXPERT" };
static unsigned run_rand(void) { run.rng = run.rng * 1664525u + 1013904223u; return run.rng >> 8; }
static int run_level(int idx, int boss) { int lv = DIFF_BASE[run.diff] + idx / 2 + (boss ? 1 : 0); return lv > 9 ? 9 : lv; }
static void run_prepare(void) {
    if (run.mode == 1) {
        int r = run.round; run.cur_opp = run.opp[r]; run.cur_skin = run.opp_skin[r]; run.cur_stage = LADDER_STAGES[r]; run.cur_lv = run_level(r, r == 7);
        run.o_stocks = r == 7 ? 3 : 2;
    } else {
        int p = cfg.fighter[0], o; do o = (int)(run_rand() % NUM_FIGHTERS); while (o == p);
        run.cur_opp = o; run.cur_skin = (int)(run_rand() % (unsigned)skin_count(o)); run.cur_stage = (int)(run_rand() % NUM_STAGES); run.cur_lv = run_level(run.wins, 0); run.o_stocks = 1;
    }
    cfg.type[0] = 1; cfg.type[1] = 2; cfg.type[2] = cfg.type[3] = 0; cfg.fighter[1] = run.cur_opp; cfg.skin[1] = run.cur_skin; cfg.level[1] = run.cur_lv; cfg.stage = run.cur_stage; cfg.training = 0;
}
static void run_begin(void) {
    run.round = 0; run.score = 0; run.wins = 0; run.kos = 0; run.continues = run.diff == 0 ? 3 : 2; run.p_stocks = 3; run.carry_pct = 0; run.phase = 0; run.rng = 12345u + (unsigned)tick * 977u;
    if (run.mode == 1) {
        int pool[NUM_FIGHTERS], n = 0, boss = cfg.fighter[0] == 20 ? 1 : 20;
        for (int i = 0; i < NUM_FIGHTERS; i++) if (i != cfg.fighter[0] && i != boss) pool[n++] = i;
        for (int i = n - 1; i > 0; i--) { int j = (int)(run_rand() % (unsigned)(i + 1)), t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
        for (int r = 0; r < 7; r++) { run.opp[r] = pool[r]; run.opp_skin[r] = (int)(run_rand() % (unsigned)skin_count(pool[r])); }
        run.opp[7] = boss; run.opp_skin[7] = 0;
    } else set.survival_runs++;
    run_prepare();
}
static void run_after_match(void) {
    int won = M.winner == 0; int bonus = (int)fmaxf(0.0f, 1500.0f - M.t * 10.0f);
    if (run.mode == 1) {
        if (won) {
            run.last_gain = 1000 + 250 * M.f[0].stocks + 80 * M.f[0].kos + bonus; run.score += run.last_gain; run.wins++;
            if (run.round >= 7) { run.phase = 3; set.classic_clear[run.diff]++; run.score += 5000 * (run.diff + 1); } else run.phase = 1;
        } else run.phase = run.continues > 0 ? 2 : 4;
    } else {
        if (won) {
            run.last_gain = 1000 + 150 * M.f[0].kos + bonus / 2; run.score += run.last_gain; run.wins++; run.p_stocks = M.f[0].stocks; run.carry_pct = (int)fmaxf(0.0f, M.f[0].percent - 25.0f);
            run.phase = 1; if (run.wins > set.survival_best) set.survival_best = run.wins;
        } else run.phase = 4;
    }
    run.kos += M.f[0].kos; unlock_check();
}
static int diff_sel = 1;
static void start_run(int mode) { run.mode = mode; cfg.training = 0; cfg.type[0] = 1; cfg.type[1] = cfg.type[2] = cfg.type[3] = 0; go(S_DIFF); }
static void screen_diff(void) {
    if (NAVR(K_UP)) { diff_sel = (diff_sel + 3) % 4; sfx_ui(SY_MOVE); } if (NAVR(K_DOWN)) { diff_sel = (diff_sel + 1) % 4; sfx_ui(SY_MOVE); }
    int act = NAVP(K_A) ? diff_sel : -1;
    for (int i = 0; i < 4; i++) if (ui_hit(&nav, 30, 36 + i * 38, 260, 32)) { diff_sel = i; act = i; }
    if (NAVP(K_B) || ui_hit(&nav, 4, 214, 60, 22)) { sfx_ui(SY_BACK); run.mode = 0; go(S_MENU); }
    if (act >= 0) { run.diff = diff_sel; sfx_ui(SY_OK); setup_row = 0; go(S_SELECT); }
    top_bg_title(80); ui_text_c(TOP_W / 2, 12, run.mode == 1 ? "CLASSIC" : "SURVIVAL", GOLD, 4);
    ui_wrap(40, 62, 320, run.mode == 1 ? "Eight fights, each on a new arena with a tougher rival. The last one is a boss. You get a few continues. Clear it to unlock fighters." :
        "One set of three stocks for the whole run. Every win heals a little, but damage and lost stocks carry over. How long can you last?", WHITE);
    { char b[64]; int lo = DIFF_BASE[diff_sel], hi = run.mode == 1 ? (DIFF_BASE[diff_sel] + 4 > 9 ? 9 : DIFF_BASE[diff_sel] + 4) : 9;
      snprintf(b, sizeof b, "CPU levels %d to %d", lo, hi); ui_text_c(TOP_W / 2, 150, b, GOLD, 2); }
    ui_text_c(TOP_W / 2, 186, DIFF_NAME[diff_sel], RGB(255, 200, 90), 3);
    bottom_bg(); ui_text_c(BOT_W / 2, 8, "CHOOSE DIFFICULTY", WHITE, 1);
    for (int i = 0; i < 4; i++) ui_button(30, 36 + i * 38, 260, 32, DIFF_NAME[i], i == diff_sel);
    ui_button(4, 214, 60, 22, "BACK", 0);
}
static int run_sel;
static void screen_run(void) {
    const char *l0 = "FIGHT!", *l1 = "QUIT";
    switch (run.phase) { case 1: l0 = run.mode == 1 ? "NEXT ROUND" : "NEXT RIVAL"; l1 = NULL; break; case 2: l0 = "CONTINUE"; l1 = "QUIT"; break; case 3: case 4: l0 = "PLAY AGAIN"; l1 = "MENU"; break; }
    int nb = l1 ? 2 : 1; if (NAVR(K_LEFT | K_RIGHT) && nb == 2) { run_sel ^= 1; sfx_ui(SY_MOVE); } if (nb == 1) run_sel = 0;
    int act = NAVP(K_A) ? run_sel : -1; if (NAVP(K_B) && nb == 2) act = 1;
    if (nb == 2) { for (int i = 0; i < 2; i++) if (ui_hit(&nav, 10 + i * 156, 190, 144, 40)) { run_sel = i; act = i; } } else if (ui_hit(&nav, 60, 190, 200, 40)) act = 0;
    if (act >= 0) {
        sfx_ui(SY_OK);
        if (act == 1) { run.mode = 0; go(S_MENU); }
        else if (run.phase == 0) go(S_BATTLE);
        else if (run.phase == 1) { if (run.mode == 1) run.round++; run_prepare(); run.phase = 0; }
        else if (run.phase == 2) { run.continues--; run.p_stocks = 3; run.carry_pct = 0; run_prepare(); run.phase = 0; }
        else { run_begin(); }
    }
    gfx_target(SCR_TOP); ui_bg(cfg.stage, 100); ui_stars(TOP_W, TOP_H, tick);
    const Preset *pp = &PRESETS[cfg.fighter[0]], *op = &PRESETS[run.cur_opp]; char b[96]; int fr = ((tick / 30) % 2) ? FR_IDLE1 : FR_IDLE0;
    if (run.phase == 0) {
        if (run.mode == 1) snprintf(b, sizeof b, run.round == 7 ? "FINAL ROUND  -  BOSS" : "ROUND %d / 8", run.round + 1); else snprintf(b, sizeof b, "SURVIVAL  -  RIVAL %d", run.wins + 1);
        ui_text_c(TOP_W / 2, 8, b, GOLD, 3);
        render_frame_xy(cfg.fighter[0], cfg.skin[0], fr, 100, 196, 150, 0, WHITE); render_frame_xy(run.cur_opp, run.cur_skin, fr, 300, 196, 150, 1, WHITE);
        ui_text_c(100, 204, pp->name, PCOL[0], 1); ui_text_c(300, 204, op->name, PCOL[1], 1); ui_text_c(TOP_W / 2, 100, "VS", WHITE, 4);
        snprintf(b, sizeof b, "%s   CPU Lv%d %s", STAGE_NAMES[run.cur_stage], run.cur_lv, level_label(run.cur_lv)); ui_text_c(TOP_W / 2, 34, b, WHITE, 1);
    } else if (run.phase == 1) {
        ui_text_c(TOP_W / 2, 20, run.mode == 1 ? "ROUND CLEARED" : "RIVAL DEFEATED", GOLD, 3);
        render_frame_xy(cfg.fighter[0], cfg.skin[0], FR_VICTORY, 200, 196, 160, 0, WHITE);
        snprintf(b, sizeof b, "+%d   Score %d", run.last_gain, run.score); ui_text_c(TOP_W / 2, 64, b, WHITE, 2);
    } else if (run.phase == 2) {
        ui_text_c(TOP_W / 2, 30, "DEFEATED", RGB(255, 90, 90), 4); render_frame_xy(cfg.fighter[0], cfg.skin[0], FR_HURT, 200, 196, 150, 0, RGB(180, 180, 200));
        snprintf(b, sizeof b, "Continues left: %d", run.continues); ui_text_c(TOP_W / 2, 84, b, WHITE, 2);
    } else if (run.phase == 3) {
        ui_text_c(TOP_W / 2, 16, "CLASSIC CLEARED!", GOLD, 3); render_frame_xy(cfg.fighter[0], cfg.skin[0], FR_VICTORY, 200, 200, 168, 0, WHITE);
        snprintf(b, sizeof b, "%s   Final score %d", DIFF_NAME[run.diff], run.score); ui_text_c(TOP_W / 2, 56, b, WHITE, 2);
    } else {
        ui_text_c(TOP_W / 2, 20, "GAME OVER", RGB(255, 90, 90), 4); render_frame_xy(cfg.fighter[0], cfg.skin[0], FR_HURT, 200, 196, 140, 0, RGB(160, 160, 180));
        if (run.mode == 2) snprintf(b, sizeof b, "Rivals beaten: %d   Score %d", run.wins, run.score); else snprintf(b, sizeof b, "Score %d  (rounds cleared %d/8)", run.score, run.wins);
        ui_text_c(TOP_W / 2, 70, b, WHITE, 2);
    }
    bottom_bg(); ui_text_c(BOT_W / 2, 6, run.mode == 1 ? "CLASSIC" : "SURVIVAL", WHITE, 1);
    if (run.phase == 0) {
        int y = 30;
        ui_panel(10, y, 300, 56, RGBA(10, 14, 34, 215), PCOL[1]); ui_portrait(run.cur_opp, 16, y + 10, 36); ui_text(60, y + 8, op->name, WHITE, 1);
        snprintf(b, sizeof b, "CPU level %d (%s)", run.cur_lv, level_label(run.cur_lv)); ui_text(60, y + 24, b, GREY, 1); snprintf(b, sizeof b, "Rival stocks: %d", run.o_stocks); ui_text(60, y + 38, b, GREY, 1);
        snprintf(b, sizeof b, "Your stocks: %d   Damage: %d%%", run.p_stocks, run.carry_pct); ui_text(14, 100, b, WHITE, 1);
        if (run.mode == 1) { snprintf(b, sizeof b, "Continues: %d   Score: %d   %s", run.continues, run.score, DIFF_NAME[run.diff]); ui_text(14, 116, b, GREY, 1); }
        else { snprintf(b, sizeof b, "Score: %d   Best streak: %d", run.score, set.survival_best); ui_text(14, 116, b, GREY, 1); }
        if (run.mode == 1) { ui_text(14, 140, "Ladder", GREY, 1); for (int r = 0; r < 8; r++) { int x = 14 + r * 37; ui_portrait(run.opp[r], x, 154, 32); if (r < run.round) gfx_rect(x, 154, 32, 32, RGBA(0, 0, 0, 150)); if (r == run.round) { gfx_rect(x - 1, 153, 34, 1, GOLD); gfx_rect(x - 1, 186, 34, 1, GOLD); } } }
    } else if (run.phase == 1 || run.phase == 3 || run.phase == 4) {
        snprintf(b, sizeof b, "Fights won: %d    KOs: %d", run.wins, run.kos); ui_text(14, 40, b, WHITE, 1);
        snprintf(b, sizeof b, "Score: %d", run.score); ui_text(14, 60, b, GOLD, 2);
        if (run.mode == 2) { snprintf(b, sizeof b, "Best streak: %d", set.survival_best); ui_text(14, 90, b, GREY, 1); snprintf(b, sizeof b, "Stocks left: %d   Damage carried: %d%%", run.p_stocks, run.carry_pct); ui_text(14, 106, b, GREY, 1); }
        if (run.phase == 3) ui_wrap(14, 130, 292, "Higher difficulties unlock more fighters. See RECORDS for what is left.", GREY);
    } else { ui_text(14, 50, "Retry this round with full stocks?", WHITE, 1); }
    if (nb == 2) { ui_button(10, 190, 144, 40, l0, run_sel == 0); ui_button(166, 190, 144, 40, l1, run_sel == 1); } else ui_button(60, 190, 200, 40, l0, 1);
}

/* ---- records ---- */
static int rec_scroll, rec_unlock_armed;
static void screen_records(void) {
    int locked[NUM_FIGHTERS], nl = 0; for (int i = 0; i < NUM_FIGHTERS; i++) if (!is_unlocked(i)) locked[nl++] = i;
    if (NAVR(K_UP) && rec_scroll > 0) { rec_scroll--; sfx_ui(SY_MOVE); } if (NAVR(K_DOWN) && rec_scroll < nl - 5) { rec_scroll++; sfx_ui(SY_MOVE); }
    if (NAVP(K_B) || ui_hit(&nav, 4, 214, 60, 22)) { sfx_ui(SY_BACK); rec_unlock_armed = 0; go(S_MENU); }
    if (nl > 0 && (NAVP(K_X) || ui_hit(&nav, 190, 214, 126, 22))) {
        if (!rec_unlock_armed) { rec_unlock_armed = 240; sfx_ui(SY_MOVE); }
        else { for (int i = 0; i < NUM_FIGHTERS; i++) set.unlock[i >> 5] |= 1u << (i & 31); rec_unlock_armed = 0; save_settings(); sfx_ui(SY_WIN); toast("ALL FIGHTERS UNLOCKED"); }
    }
    if (rec_unlock_armed > 0) rec_unlock_armed--;
    top_bg_title(90); ui_text_c(TOP_W / 2, 8, "RECORDS", GOLD, 3);
    char b[80]; int y = 44;
    snprintf(b, sizeof b, "Matches %d    Wins %d    Win rate %d%%", set.matches, set.wins, set.matches ? set.wins * 100 / set.matches : 0); ui_text(30, y, b, WHITE, 1); y += 16;
    snprintf(b, sizeof b, "KOs %d    Falls %d    Final Smashes %d    Saber cuts %d", set.kos, set.falls, set.fs_used, set.cuts); ui_text(30, y, b, WHITE, 1); y += 16;
    snprintf(b, sizeof b, "Classic clears:  Easy %d  Normal %d  Hard %d  Expert %d", set.classic_clear[0], set.classic_clear[1], set.classic_clear[2], set.classic_clear[3]); ui_text(30, y, b, WHITE, 1); y += 16;
    snprintf(b, sizeof b, "Survival best streak %d    runs %d", set.survival_best, set.survival_runs); ui_text(30, y, b, WHITE, 1); y += 22;
    { int fav = -1, bp = 0; for (int i = 0; i < NUM_FIGHTERS; i++) if (set.fighter_plays[i] > bp) { bp = set.fighter_plays[i]; fav = i; }
      if (fav >= 0) { snprintf(b, sizeof b, "Most played: %s (%d matches, %d wins)", PRESETS[fav].name, bp, set.fighter_wins[fav]); ui_text(30, y, b, GOLD, 1); } else ui_text(30, y, "Play some matches to fill this in.", GREY, 1); }
    { int have = NUM_FIGHTERS - nl; snprintf(b, sizeof b, "Fighters unlocked: %d / %d", have, NUM_FIGHTERS); ui_text_c(TOP_W / 2, 176, b, GOLD, 2); ui_bar(60, 200, 280, 10, (float)have / NUM_FIGHTERS, GOLD); }
    bottom_bg(); ui_text_c(BOT_W / 2, 6, nl ? "STILL LOCKED" : "EVERYONE IS UNLOCKED", WHITE, 1);
    for (int r = 0; r < 5 && rec_scroll + r < nl; r++) {
        int i = locked[rec_scroll + r], yy = 22 + r * 37; char h[48]; unl_text(i, h, sizeof h);
        ui_panel(6, yy, 308, 34, RGBA(10, 14, 34, 215), RGBA(110, 124, 180, 255)); ui_portrait(i, 10, yy + 1, 32); gfx_rect(10, yy + 1, 32, 32, RGBA(4, 6, 16, 200)); ui_text_c(26, yy + 9, "?", GREY, 2);
        ui_text(48, yy + 5, h, GOLD, 1);
        int have = unl_have(UNL[i].type), need = UNL[i].val; if (have > need) have = need; snprintf(h, sizeof h, "%d / %d", have, need); ui_text(48, yy + 20, h, GREY, 1);
        ui_bar(120, yy + 22, 180, 6, (float)have / (need ? need : 1), RGB(120, 200, 140));
    }
    ui_button(4, 214, 60, 22, "BACK", 0);
    if (nl) ui_button(190, 214, 126, 22, rec_unlock_armed ? "PRESS AGAIN" : "UNLOCK ALL", rec_unlock_armed > 0);
}

/* ---- options ---- */
static int opt_sel;
static void screen_options(void) {
    int rows = 10; if (NAVR(K_UP)) { opt_sel = (opt_sel + rows - 1) % rows; sfx_ui(SY_MOVE); } if (NAVR(K_DOWN)) { opt_sel = (opt_sel + 1) % rows; sfx_ui(SY_MOVE); }
    int dx = (NAVR(K_RIGHT) ? 1 : 0) - (NAVR(K_LEFT) ? 1 : 0);
    for (int i = 0; i < rows; i++) {
        int y = 22 + i * 21;
        if (ui_hit(&nav, 8, y, 304, 19)) { opt_sel = i; if (i == 9) dx = 0; }
        if (ui_hit(&nav, 150, y, 26, 19)) { opt_sel = i; dx = -1; } if (ui_hit(&nav, 286, y, 26, 19)) { opt_sel = i; dx = 1; }
    }
    if (dx) {
        switch (opt_sel) {
        case 0: set.music = set.music + dx; if (set.music < 0) set.music = 0; if (set.music > 10) set.music = 10; break;
        case 1: set.sfx = set.sfx + dx; if (set.sfx < 0) set.sfx = 0; if (set.sfx > 10) set.sfx = 10; break;
        case 2: set.stocks = set.stocks + dx; if (set.stocks < 1) set.stocks = 1; if (set.stocks > 9) set.stocks = 9; cfg.stocks = set.stocks; break;
        case 3: set.shake = !set.shake; break; case 4: set.items = (set.items + dx + 4) % 4; break; case 5: { int cur = (set.hitbox & 2) ? 1 : ((set.hitbox & 16) ? 2 : 0); cur = (cur + (dx > 0 ? 1 : 2)) % 3; set.hitbox &= ~(2 | 16); if (cur == 1) set.hitbox |= 2; else if (cur == 2) set.hitbox |= 16; apply_detail(0); } break;
        case 6: set.hitbox ^= 4; render_set_camera((set.hitbox & 4) != 0); break;
        case 7: set.hitbox ^= 8; apply_lighting(); break;
        case 8: set.hitbox ^= 32; break;
        }
        apply_volume(); sfx_ui(opt_sel == 0 ? SY_OK : SY_MOVE);
    }
    if (NAVP(K_B) || (NAVP(K_A) && opt_sel == 9) || ui_hit(&nav, 8, 22 + 9 * 21, 304, 19)) { save_settings(); sfx_ui(SY_BACK); go(S_MENU); }
    top_bg_title(90); ui_text_c(TOP_W / 2, 20, "OPTIONS", GOLD, 3);
    ui_wrap(60, 80, 280, "Left/Right changes a value. Settings are saved when you leave this screen.", GREY);
    ui_wrap(60, 150, 280, "Scene changes: some arenas switch to a linked scene from the same film every 30 seconds.", GREY);
    ui_wrap(60, 120, 280, "Items: Bacta, stim, shield, crystal, thermal detonator, blaster, practice saber, mines. Press attack to use a held item.", GREY);
    bottom_bg(); ui_text_c(BOT_W / 2, 8, "OPTIONS", WHITE, 1);
    const char *names[] = { "Music volume", "Sound volume", "Starting stocks", "Screen shake", "Items", "Model detail", "Camera", "Lighting", "Scene changes", "BACK" };
    for (int i = 0; i < rows; i++) {
        int y = 22 + i * 21; char b[16];
        if (i == 9) { ui_button(8, y, 304, 19, "BACK", opt_sel == i); continue; }
        ui_panel(8, y, 304, 19, opt_sel == i ? RGBA(58, 74, 130, 240) : RGBA(22, 28, 56, 220), opt_sel == i ? GOLD : RGBA(110, 124, 180, 255));
        ui_text(16, y + 4, names[i], opt_sel == i ? GOLD : WHITE, 1);
        int v = i == 0 ? set.music : (i == 1 ? set.sfx : (i == 2 ? set.stocks : (i == 3 ? set.shake : (i == 4 ? set.items : (i == 5 ? ((set.hitbox & 2) ? 1 : ((set.hitbox & 16) ? 2 : 0)) : (i == 6 ? ((set.hitbox & 4) ? 1 : 0) : (i == 7 ? ((set.hitbox & 8) ? 1 : 0) : ((set.hitbox & 32) ? 0 : 1))))))));
        if (i <= 2) snprintf(b, sizeof b, "%d", v); else if (i == 4) snprintf(b, sizeof b, "%s", v == 0 ? "OFF" : (v == 1 ? "LOW" : (v == 2 ? "MEDIUM" : "HIGH"))); else if (i == 5) snprintf(b, sizeof b, "%s", v == 1 ? "FAST" : (v == 2 ? "HD" : "FULL")); else if (i == 6) snprintf(b, sizeof b, "%s", v ? "WIDE" : "TRACK"); else if (i == 7) snprintf(b, sizeof b, "%s", v ? "BASIC" : "FULL"); else snprintf(b, sizeof b, "%s", v ? "ON" : "OFF");
        arrows(150, y, 162, 19, opt_sel == i, b);
    }
}

/* ---- how to play ---- */
static int how_page;
static const char *HOW_TITLE[] = { "CONTROLS", "MOVES", "FIGHTING", "FORCE + FINAL SMASH", "SPECIAL RULES" };
static const char *HOW_TEXT[] = {
    "Circle Pad / D-Pad : move, run\nX : jump (press again in the air)\nA : attack      B : special\nL / R : shield      ZL / ZR : smash\nShield + A : grab, then A to pummel\nShield + left/right : roll\nShield + down : spot dodge\nShield in the air : air dodge\nShield + B, gold bar full : FINAL SMASH\nY : Force power (Jedi and Sith)\nSTART : pause",
    "Ground: A = jab (tap again for a combo). Left/right + A = forward tilt, Up + A = up tilt, Down + A = down tilt. Run, then left/right + A = dash attack.\nHold ZL/ZR + direction + A = SMASH attack (slow, very strong).\nAir: A and any direction = aerial.\nB = neutral special; left/right + B = side; Up + B = up (recovery); Down + B = down.\nZL/ZR + B (and a direction) = your 4 ALT specials. They cost more Force. See both sets on the select screen.",
    "Damage is a percent. The higher it is, the farther you fly when hit. Light fighters fly farther.\nHits wear down a shield. At zero it breaks and you are stunned. Grabs beat shields but miss dodges.\nFall near a ledge to grab it. Press toward the stage to climb, jump to hop up, or down to drop.\nLaunch rivals off screen to take a stock.",
    "FORCE POWERS (Jedi, Sith and other Force users): Y = Push, which shoves rivals, crates and blaster bolts. Down + Y = Pull. Up + Y = grab a crate or stone block, then Y throws it (Up + Y lobs it, Down + Y slams it). Sabers cut props in half, and props stop blaster bolts.\nBlue bar = Force. Specials spend it and it refills over time. Down + B (Meditate) on some fighters refills it fast, but leaves you open.\nGold bar = Final Smash. Hitting and being hit fills it. When it flashes, hold shield and press B.\nEvery fighter has their own Final Smash: ships flying across the stage, bombardments, lightning storms, a vortex that drags rivals in, a rush-in combo, a rage form, or a heal wave. Jar Jar picks at random.",
    "Darth Maul's double blade can be cut in half if a blade hits him while his own attack is active. He fights on with one blade.\nObi-Wan counters with down + B. Time it as a foe attacks to hit back harder. Costs Force.\nItems (turn on in Options): walk over one to grab it. Bacta heals, stim speeds you up, shield armors you, crystal fills Force. Thermal detonator, blaster, practice saber and mine are held: press attack to use.\nHazards: trench lasers, Theed laser gates, rising lava, Hoth blizzards, Cloud City carbon freeze and more on every arena." };
static void draw_controller(void) {
    ui_panel(30, 30, 340, 150, RGBA(8, 12, 30, 200), RGBA(110, 124, 180, 255));
    gfx_circle(90, 120, 22, RGB(40, 50, 90)); gfx_circle(90, 120, 10, RGB(100, 120, 190)); ui_text_c(90, 150, "MOVE", WHITE, 1);
    gfx_rect(100, 62, 12, 36, RGB(60, 70, 120)); gfx_rect(88, 74, 36, 12, RGB(60, 70, 120)); ui_text_c(106, 100, "D-PAD", GREY, 1);
    const char *lab[4] = { "X", "Y", "A", "B" }; int bx[4] = { 310, 280, 340, 310 }, by[4] = { 80, 105, 105, 130 };
    for (int k = 0; k < 4; k++) { gfx_circle(bx[k], by[k], 13, k == 2 ? RGB(200, 70, 70) : (k == 3 ? RGB(230, 190, 60) : RGB(70, 110, 200))); ui_text_c(bx[k], by[k] - 6, lab[k], RGB(10, 10, 20), 1); }
    ui_text(238, 56, "X jump", WHITE, 1); ui_text(214, 112, "Y Force", WHITE, 1); ui_text(150, 60, "Up = up moves", GREY, 1); ui_text(300, 150, "A attack", WHITE, 1); ui_text(300, 164, "B special", WHITE, 1);
    ui_panel(34, 34, 130, 14, RGB(60, 70, 120), GREY); ui_text_c(99, 36, "L shield / ZL smash", WHITE, 1); ui_panel(236, 34, 130, 14, RGB(60, 70, 120), GREY); ui_text_c(301, 36, "R shield / ZR smash", WHITE, 1);
    ui_text_c(200, 190, "PC: WASD F G H, R = smash  |  arrows , . / and ' = smash", DIM, 1);
}
static void screen_howto(void) {
    if (NAVR(K_RIGHT | K_R)) { how_page = (how_page + 1) % 5; sfx_ui(SY_MOVE); } if (NAVR(K_LEFT | K_L)) { how_page = (how_page + 4) % 5; sfx_ui(SY_MOVE); }
    if (ui_hit(&nav, 6, 200, 60, 30)) { how_page = (how_page + 4) % 5; sfx_ui(SY_MOVE); } if (ui_hit(&nav, 254, 200, 60, 30)) { how_page = (how_page + 1) % 5; sfx_ui(SY_MOVE); }
    if (NAVP(K_B) || ui_hit(&nav, 116, 200, 88, 30)) { sfx_ui(SY_BACK); go(S_MENU); }
    top_bg_title(100); if (how_page == 0) draw_controller();
    else { ui_text_c(TOP_W / 2, 20, HOW_TITLE[how_page], GOLD, strlen(HOW_TITLE[how_page]) > 12 ? 2 : 3); int fr = ((tick / 30) % 2) ? FR_IDLE1 : FR_IDLE0; int pre[5] = { 0, 0, 0, 1, 7 };
           render_frame_xy(pre[how_page], 0, how_page == 3 ? FR_CAST : (how_page == 4 ? FR_SPINA + (tick / 6) % 2 : fr), 200, 200, 128, 0, WHITE); }
    bottom_bg(); { char b[40]; snprintf(b, sizeof b, "%s  (%d/5)", HOW_TITLE[how_page], how_page + 1); ui_text_c(BOT_W / 2, 6, b, GOLD, 1); }
    ui_wrap(8, 24, BOT_W - 12, HOW_TEXT[how_page], WHITE);
    ui_button(6, 200, 60, 30, "<", 0); ui_button(116, 200, 88, 30, "BACK", 0); ui_button(254, 200, 60, 30, ">", 0);
}

/* ---- controls: pick a fighter, then read every button, attack and special that fighter has ---- */
static int ctl_sel, ctl_detail, ctl_page;
static int fighter_has_jet_preset(int i) { const char *d = PRESETS[i].id; return !strcmp(d, "jango") || !strcmp(d, "boba") || !strcmp(d, "mando") || !strcmp(d, "cadbane") || !strcmp(d, "r2d2"); }
static const char *mv_info(const Preset *p, int m, char *out, int n) {          /* "6 dmg, fast" style summary of one move slot, from the real attack data */
    int a = p->kit[m]; if (a < 0 || a >= NUM_ATTACKS) { snprintf(out, (size_t)n, "-"); return out; }
    const Attack *k = &ATTACKS[a]; const char *sp = k->startup <= 6 ? "fast" : (k->startup <= 13 ? "medium" : "slow");
    snprintf(out, (size_t)n, "%d dmg, %s%s%s%s", (int)(k->damage + 0.5f), sp, k->has_proj ? ", shot" : "", k->grab ? ", grab" : "", k->reflect ? ", reflect" : "");
    return out;
}
static const char *CTL_PAGE[] = { "BUTTONS", "GROUND ATTACKS", "AIR ATTACKS", "SPECIALS" };
static void ctl_text(int i, int page, char *b, int n);
static void ctl_text(int i, int page, char *b, int n) {
    const Preset *p = &PRESETS[i]; int o = 0; char t[8][40];
    #define LINE(...) o += snprintf(b + o, (size_t)(n - o > 0 ? n - o : 0), __VA_ARGS__)
    #define MV(k, m) mv_info(p, (m), t[(k)], 40)
    if (page == 0) {
        LINE("Move: Circle Pad / D-Pad (hold to run)\nJump: X (again in the air)\nAttack: A      Special: B\nShield: L / R      Smash: ZL / ZR + A\nGrab: Shield + A   Roll: Shield + left/right\nSpot dodge: Shield + down\nAlt specials: ZL / ZR + B (+ direction)\nFinal Smash: Shield + B (gold bar full)\nForce: Y (Push; down Pull; up grab)\n");
        if (fighter_has_jet_preset(i)) LINE("Jet: hold X after the double jump\n");
    } else if (page == 1) {
        LINE("Jab (A, tap again): %s\nForward tilt (side+A): %s\nUp tilt (up+A): %s\nDown tilt (down+A): %s\nForward smash (ZL/ZR+side+A): %s\nUp smash (ZL/ZR+up+A): %s\nDown smash (ZL/ZR+down+A): %s\nDash attack (run + A): %s",
             MV(0, M_JAB), MV(1, M_FTILT), MV(2, M_UTILT), MV(3, M_DTILT), MV(4, M_FSMASH), MV(5, M_USMASH), MV(6, M_DSMASH), MV(7, M_DASH));
    } else if (page == 2) {
        LINE("Neutral air (A): %s\nForward air (side+A): %s\nBack air (back+A): %s\nUp air (up+A): %s\nDown air (down+A): %s",
             MV(0, M_NAIR), MV(1, M_FAIR), MV(2, M_BAIR), MV(3, M_UAIR), MV(4, M_DAIR));
    } else {
        static const char *KEY[8] = { "B", "Side+B", "Up+B", "Down+B", "ZL/ZR+B", "ZL/ZR+side+B", "ZL/ZR+up+B", "ZL/ZR+down+B" };
        for (int q = 0; q < 8; q++) LINE("%s: %s\n", KEY[q], p->spec_name[q] ? p->spec_name[q] : "-");
        LINE("FINAL SMASH: %s", p->fs_name ? p->fs_name : "-");
    }
    #undef MV
    #undef LINE
}
static void screen_controls(void) {
    const int CT_COLS = 9, CT_CELL = 34, CT_GX = 7, CT_GY = 26;
    if (!ctl_detail) {
        if (NAVR(K_LEFT)) { ctl_sel = (ctl_sel + NUM_FIGHTERS - 1) % NUM_FIGHTERS; sfx_ui(SY_MOVE); }
        if (NAVR(K_RIGHT)) { ctl_sel = (ctl_sel + 1) % NUM_FIGHTERS; sfx_ui(SY_MOVE); }
        if (NAVR(K_UP)) { ctl_sel = ctl_sel - CT_COLS >= 0 ? ctl_sel - CT_COLS : ctl_sel; sfx_ui(SY_MOVE); }
        if (NAVR(K_DOWN)) { ctl_sel = ctl_sel + CT_COLS < NUM_FIGHTERS ? ctl_sel + CT_COLS : ctl_sel; sfx_ui(SY_MOVE); }
        int open = NAVP(K_A);
        for (int i = 0; i < NUM_FIGHTERS; i++) if (ui_hit(&nav, CT_GX + (i % CT_COLS) * CT_CELL, CT_GY + (i / CT_COLS) * CT_CELL, CT_CELL - 2, CT_CELL - 2)) { if (ctl_sel == i) open = 1; ctl_sel = i; }
        if (open) { sfx_ui(SY_OK); ctl_detail = 1; ctl_page = 0; }
        if (NAVP(K_B)) { sfx_ui(SY_BACK); go(S_MENU); }
    } else {
        if (NAVR(K_RIGHT | K_R)) { ctl_page = (ctl_page + 1) % 4; sfx_ui(SY_MOVE); } if (NAVR(K_LEFT | K_L)) { ctl_page = (ctl_page + 3) % 4; sfx_ui(SY_MOVE); }
        if (ui_hit(&nav, 6, 200, 60, 30)) { ctl_page = (ctl_page + 3) % 4; sfx_ui(SY_MOVE); } if (ui_hit(&nav, 254, 200, 60, 30)) { ctl_page = (ctl_page + 1) % 4; sfx_ui(SY_MOVE); }
        if (NAVP(K_UP) && ctl_sel > 0) { ctl_sel--; sfx_ui(SY_MOVE); } if (NAVP(K_DOWN) && ctl_sel < NUM_FIGHTERS - 1) { ctl_sel++; sfx_ui(SY_MOVE); }
        if (NAVP(K_B) || ui_hit(&nav, 116, 200, 88, 30)) { sfx_ui(SY_BACK); ctl_detail = 0; }
    }
    const Preset *p = &PRESETS[ctl_sel];
    top_bg_title(80); ui_text_c(TOP_W / 2, 8, "CONTROLS", GOLD, 2);
    int fr = ((tick / 30) % 2) ? FR_IDLE1 : FR_IDLE0; render_frame_xy(ctl_sel, 0, fr, 120, 214, 150, 0, WHITE);
    ui_panel(214, 40, 176, 120, RGBA(8, 12, 30, 215), RGBA(110, 124, 180, 255));
    ui_text_c(302, 48, p->name, GOLD, 1);
    { char t[64]; snprintf(t, sizeof t, "Weight %d  Speed %d  Air %d", (int)p->weight, (int)p->run, (int)p->air); ui_text_c(302, 66, t, GREY, 1); }
    ui_text(222, 88, "Final Smash:", WHITE, 1); ui_wrap(222, 100, 160, p->fs_name ? p->fs_name : "-", GOLD);
    ui_text(222, 128, ctl_detail ? "L/R or < > : change page" : "A : see this fighter's moves", GREY, 1);
    ui_text(222, 142, ctl_detail ? "Up/Down : next fighter" : "D-Pad / touch : choose", GREY, 1);
    gfx_rect(0, 226, TOP_W, 14, RGBA(6, 8, 20, 190));
    bottom_bg();
    if (!ctl_detail) {
        ui_text_c(BOT_W / 2, 6, "CHOOSE A FIGHTER", GOLD, 1); ui_text_c(BOT_W / 2, 16, p->name, WHITE, 1);
        for (int i = 0; i < NUM_FIGHTERS; i++) { int x = CT_GX + (i % CT_COLS) * CT_CELL, y = CT_GY + (i / CT_COLS) * CT_CELL;
            if (i == ctl_sel) { gfx_rect(x - 1, y - 1, CT_CELL, CT_CELL, GOLD); gfx_rect(x, y, CT_CELL - 2, CT_CELL - 2, RGB(20, 26, 60)); }
            ui_portrait(i, x + 1, y + 1, CT_CELL - 4); }
        ui_button(116, 208, 88, 26, "BACK", 0);
    } else {
        char hdr[64]; snprintf(hdr, sizeof hdr, "%s  -  %s  (%d/4)", p->name, CTL_PAGE[ctl_page], ctl_page + 1); ui_text_c(BOT_W / 2, 6, hdr, GOLD, 1);
        static char tb[900]; ctl_text(ctl_sel, ctl_page, tb, (int)sizeof tb); ui_wrap(8, 22, BOT_W - 14, tb, WHITE);
        ui_button(6, 200, 60, 30, "<", 0); ui_button(116, 200, 88, 30, "BACK", 0); ui_button(254, 200, 60, 30, ">", 0);
    }
}

/* ---- entry points ---- */
static void enter(int s) {
    gfx_unload_prefix("c"); if (s != S_BATTLE) { gfx_unload_prefix("bg"); stage_loaded = -2; } music_for(s);
    switch (s) {
    case S_SELECT: select_begin(); break;
    case S_CONTROLS: ctl_detail = 0; break;
    case S_STAGE: stage_sel = set.last_stage; if (stage_sel < 0 || stage_sel > NUM_STAGES) stage_sel = 0; break;
    case S_BATTLE: start_battle(); break;
    case S_RUN: if (run.from_battle) { render_end(); record_match(); run_after_match(); run.from_battle = 0; if (run.phase == 1 || run.phase == 3) synth_sfx(SY_WIN); } run_sel = 0; break;
    case S_RECORDS: rec_scroll = 0; rec_unlock_armed = 0; break;
    case S_DIFF: break;
    case S_RESULTS: render_end(); record_match(); unlock_check(); results_begin(); if (M.winner >= 0 && M.winner < M.n) synth_sfx_who(SY_V_WIN, M.f[M.winner].preset, 0, 100); break;
    case S_MENU: menu_sel = menu_sel < 0 ? 0 : menu_sel; run.mode = 0; break;
    }
}
void app_init(void) {
    Settings tmp; if (plat_load(&tmp, sizeof tmp) && tmp.magic == SAVE_MAGIC) set = tmp;
    cfg.stocks = set.stocks; if (set.last_stage < 0 || set.last_stage > NUM_STAGES) set.last_stage = 0; cfg.stage = set.last_stage < NUM_STAGES ? set.last_stage : 0;
    ui_init(); apply_volume(); apply_detail(0); render_set_camera((set.hitbox & 4) != 0); apply_lighting();
    for (int k = 0; k < 3; k++) { stat_min[k] = 1e9f; stat_max[k] = -1e9f; }
    for (int i = 0; i < NUM_FIGHTERS; i++) { float v[3] = { PRESETS[i].weight, PRESETS[i].run, PRESETS[i].air }; for (int k = 0; k < 3; k++) { if (v[k] < stat_min[k]) stat_min[k] = v[k]; if (v[k] > stat_max[k]) stat_max[k] = v[k]; } }
    state = S_LAUNCH; fade = 255; next_state = -1; quit_req = 0; launch_t = 0; music_for(S_LAUNCH);
}
static float gov_acc; static int gov_n;
void app_report_frame_ms(float ms) {                                      /* average over 90 battle frames; above ~21.5 ms (under 46 fps) the game steps its own detail down */
    if (state != S_BATTLE || bt_paused || bt_count > 0 || ms > 200.0f) { gov_acc = 0; gov_n = 0; return; }
    gov_acc += ms;
    if (++gov_n >= 90) { float avg = gov_acc / gov_n; gov_acc = 0; gov_n = 0;
        if (avg > 21.5f && gov_level < 2) { gov_level++; apply_detail(M.n); apply_lighting(); } }
}
int app_frame(const RawIn pads[MAX_PADS]) {
    tick++;
    build_nav(pads);
    if (fade > 0 && next_state >= 0) memset(&nav, 0, sizeof nav);        /* ignore input while fading out */
    switch (state) {
    case S_LAUNCH: screen_launch(); break; case S_CONTROLS: screen_controls(); break; case S_TITLE: screen_title(); break; case S_MENU: screen_menu(); break; case S_SETUP: screen_setup(); break; case S_SELECT: screen_select(); break;
    case S_STAGE: screen_stage(); break; case S_BATTLE: screen_battle(pads); break; case S_RESULTS: screen_results(); break;
    case S_OPTIONS: screen_options(); break; case S_HOWTO: screen_howto(); break;
    case S_DIFF: screen_diff(); break; case S_RUN: screen_run(); break; case S_RECORDS: screen_records(); break;
    }
    for (int k = 0; k < 3; k++) if (toast_t[k] > 0) {                                  /* unlock notices slide in over any screen */
        toast_t[k]--; int w = ui_text_w(toast_txt[k], 1) + 20, y = 2 + k * 18; gfx_target(SCR_TOP); gfx_rect(TOP_W - w - 4, y, w, 16, RGBA(8, 12, 30, 230)); gfx_rect(TOP_W - w - 4, y, w, 1, GOLD); gfx_rect(TOP_W - w - 4, y + 15, w, 1, GOLD); ui_text(TOP_W - w + 6, y + 3, toast_txt[k], GOLD, 1); }
    if (next_state >= 0) { fade += 64; if (fade >= 255) { fade = 255; state = next_state; next_state = -1; enter(state); } }
    else if (fade > 0) { fade -= 40; if (fade < 0) fade = 0; }
    if (fade > 0) { gfx_target(SCR_TOP); gfx_rect(0, 0, TOP_W, TOP_H, RGBA(0, 0, 0, fade)); gfx_target(SCR_BOT); gfx_rect(0, 0, BOT_W, BOT_H, RGBA(0, 0, 0, fade)); }
    return !quit_req;
}

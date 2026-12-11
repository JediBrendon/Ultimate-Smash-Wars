/* Ultimate Smash Wars - match simulation. Faithful C port of the fighter rules designed earlier:
 * percent/knockback, hitstop, shield, rolls and dodges, ledges, grabs/throws/choke, counter, saber cut,
 * Force meter, Final Smash, projectiles and the five stage hazards. */
#define HEALTH_SCALE 0.62f
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"

#define KB_TO_VEL 7.0f
#define FORCE_MAX 100.0f
#define FS_MAX 100.0f
#define RECHARGE_RATE 0.8f
#define SHIELD_MAX 100.0f
#define SHIELD_DRAIN 0.5f
#define SHIELD_REGEN 0.3f
#define ROLL_SPEED 380.0f
#define AIR_DODGE_SPEED 350.0f
#define LEDGE_MAX_FRAMES 240
#define LEDGE_INVULN_FRAMES 60
#define COUNTER_FRAMES 34
#define COUNTER_START 4
#define COUNTER_END 20
#define COUNTER_COST 20.0f
#define FLICK_FRAMES 7          /* a stick tap this recent + attack = smash attack */
#define DASH_AGE 22             /* run this long, then attack = dash attack */
#define MAXF(a, b) ((a) > (b) ? (a) : (b))
#define MINF(a, b) ((a) < (b) ? (a) : (b))

const char *const STAGE_NAMES[NUM_STAGES] = {
    "Battlefield", "Death Star Trench", "Theed Generator", "Mustafar", "Hoth", "Cloud City", "Tatooine", "Endor Forest", "Geonosis Arena", "Kamino", "Coruscant Skyline", "Naboo Palace", "Kashyyyk", "Jedha", "Dagobah Swamp", "Sail Barge", "Yavin 4 Temple", "Scarif Beach", "Starkiller Base", "Takodana Castle", "Mandalore", "Exegol", "Jedi Temple", "Order 66", "Chancellor's Office", "Senate Chamber", "Throne Room", "Reactor Shaft" };
const char *const STAGE_BLURB[NUM_STAGES] = {
    "A calm floating arena.",
    "Turbolaser blasts sweep the trench.",
    "Laser gates guard the central pit.",
    "Rising lava burns the floor.",
    "Icy floor and blizzard gusts.",
    "Carbon freeze in the shaft.",
    "Sandy floor, slower footing.",
    "Bobbing logs in the treetops.",
    "Droid cannons fire across the arena.",
    "Rainy platforms drift over the sea.",
    "Speeder traffic carries you across.",
    "A clean tournament stage.",
    "Wide treetop village, lots of room.",
    "Lifts rise and sink in the ruins.",
    "Muddy swamp with sinking islands.",
    "Moving decks above the pit.",
    "Stone temple, high ground wins.",
    "A wide beach with shield decks.",
    "Superweapon blasts and spinning decks.",
    "Ruined castle, many levels.",
    "Floating domes over the city.",
    "Sith lightning strikes the floor.",
    "The Council Chamber above Coruscant.",
    "The fallen Temple. Clones fire from the dark.",
    "Palpatine's office above the Senate.",
    "Hover-pods drift across the great chamber.",
    "The Emperor's throne room. Death Star II.",
    "A catwalk above the Cloud City reactor." };

/* ---- attacks that are not part of the roster data ---------------------------------------------------------- */
static Attack mk(float dmg, float base, float scale, float angle) {
    Attack a; memset(&a, 0, sizeof a); a.damage = dmg; a.base = base; a.scale = scale; a.angle = angle; return a;
}
static void force_input(Match *m, int i);
static void props_setup(Match *m);
static void prop_hit_melee(Match *m, int i, float cx, float cy, float aw, float ah, const Attack *a);
static Attack PROP_HIT, FORCE_PUSH;
static Attack THROW_F, THROW_B, THROW_D, THROW_U, COUNTER_HIT, LASER_HIT, LAVA_HIT, FREEZE_HIT, HAZARD_SHOT, FIRE_TICK;
static int tables_ready, atk_grab;

static void init_tables(void) {
    if (tables_ready) return;
    tables_ready = 1;
    THROW_F = mk(8, 60, .8f, 40); THROW_B = mk(10, 55, .9f, 40); THROW_D = mk(6, 50, .6f, 80); THROW_U = mk(7, 55, .8f, 88);
    COUNTER_HIT = mk(9, 55, 1.0f, 40); COUNTER_HIT.blade = 1;
    LASER_HIT = mk(14, 60, 1.0f, 60); LAVA_HIT = mk(4, 55, .3f, 80);
    FREEZE_HIT = mk(0, 0, 0, 0); FREEZE_HIT.stun = 120;
    HAZARD_SHOT = mk(12, 50, .9f, 40); HAZARD_SHOT.has_proj = 1; HAZARD_SHOT.p_speed = 900; HAZARD_SHOT.p_life = 120;
    HAZARD_SHOT.p_w = 44; HAZARD_SHOT.p_h = 14; HAZARD_SHOT.p_r = 255; HAZARD_SHOT.p_g = 64; HAZARD_SHOT.p_b = 38;
    PROP_HIT = mk(9, 40, .5f, 35); FORCE_PUSH = mk(3, 34, .16f, 26);
    FIRE_TICK = mk(1.6f, 26, .3f, 78);                                                                                        /* burning oil: a hit every few frames to anyone standing in the flames */
    atk_grab = ATK_GRAB;
}

/* ---- small helpers ----------------------------------------------------------------------------------------- */
static unsigned rnd(Match *m) { unsigned x = m->rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; m->rng = x ? x : 2463534242u; return m->rng; }
static float rr(Match *m, float a, float b) { return a + (b - a) * ((rnd(m) & 0xFFFFFF) / 16777216.0f); }
static int ri(Match *m, int n) { return (int)(rnd(m) % (unsigned)n); }
static void sfx(Match *m, int k) { if (m->nsfx < 24) { m->sfx_pre[m->nsfx] = 255; m->sfx_pan[m->nsfx] = 0; m->sfx[m->nsfx++] = (unsigned char)k; } }
/* a sound that belongs to one fighter: carries their roster id (for their own voice and weapon sounds) and a left/right pan from their position */
static void sfxw(Match *m, int k, int fi) {
    if (fi < 0 || fi >= m->n) { sfx(m, k); return; }
    if (m->nsfx >= 24) return;
    float pan = (m->f[fi].x - 576.0f) / 576.0f * 70.0f; if (pan < -70) pan = -70; if (pan > 70) pan = 70;
    m->sfx_pre[m->nsfx] = (unsigned char)m->f[fi].preset; m->sfx_pan[m->nsfx] = (signed char)pan; m->sfx[m->nsfx++] = (unsigned char)k;
}
static const Preset *PR(const Fighter *f) { return &PRESETS[f->preset]; }
float fighter_hw(const Fighter *f) { return 16.0f * PR(f)->scale; }
float fighter_hh(const Fighter *f) { return 32.0f * PR(f)->scale; }
int skin_count(int preset) { if (preset < 0 || preset >= NUM_FIGHTERS) return 3; if (SKIN_COUNT_GEN[preset]) return SKIN_COUNT_GEN[preset]; if (!strcmp(PRESETS[preset].id, "vader")) return 4; if (!strcmp(PRESETS[preset].id, "clone")) return 16; return 3; }
static const char *const CLONE_SKINS[13] = { "Shock Trooper", "Gree 41st Elite", "Boil Ghost Co.", "Sinker", "Sergeant", "Lieutenant", "Ordnance Spec.", "Wolfpack 104th", "Bly 327th", "ARC Trooper", "91st Recon", "Medic", "Night Ops" };
const char *skin_label(int preset, int skin) {
    if (preset < 0 || preset >= NUM_FIGHTERS) return "";
    if (SKIN_COUNT_GEN[preset] && skin >= 0 && skin < SKIN_COUNT_GEN[preset] && SKIN_NAMES_GEN[preset][skin]) return SKIN_NAMES_GEN[preset][skin];
    if (skin == 3 && skin_count(preset) == 4) return "Battle Damaged";
    if (skin >= 3 && skin < 16 && skin_count(preset) == 16) return CLONE_SKINS[skin - 3];
    return PRESETS[preset].skin_name[skin >= 0 && skin < 3 ? skin : 0];
}
int starts_cut(int preset, int skin) { return PRESETS[preset].weapon == W_DSABER && skin == 1 && !strcmp(PRESETS[preset].id, "maul"); }
void fighter_blade(const Fighter *f, unsigned char out[3]) {
    const unsigned char *o = SKIN_BLADE[f->preset][f->skin >= 0 && f->skin < 3 ? f->skin : 0]; const unsigned char *d = PRESETS[f->preset].blade;
    if (o[0] || o[1] || o[2]) { out[0] = o[0]; out[1] = o[1]; out[2] = o[2]; } else { out[0] = d[0]; out[1] = d[1]; out[2] = d[2]; }
}
int weapon_type(const Fighter *f) { int w = PR(f)->weapon; return (f->saber_cut && w == W_DSABER) ? W_SABER : w; }
float fighter_run(const Fighter *f) { return f->run_speed * (((f->buff_kind == 1 || f->buff_kind == 4) && f->buff_t > 0) ? 1.35f : 1.0f); }
int attack_is_blade_weapon(const Fighter *f) { int w = weapon_type(f); return w == W_SABER || w == W_DSABER || w == W_DUAL; }
int fighter_has_jet(const Fighter *f) { return f->preset == 4 || f->preset == 17 || f->preset == 18 || f->preset == 28 || f->preset == 30; }
#define JET_FUEL 100.0f
static int pressed(const Fighter *f, unsigned bit) { return (f->pad.held & bit) && !(f->prev.held & bit); }
static int held(const Fighter *f, unsigned bit) { return (f->pad.held & bit) != 0; }
/* a smash attack is: the smash modifier (ZL/ZR) held, or - for people - a fresh tap of the stick right before attack */
static int smash_in(const Fighter *f, int axis, float mag) {
    if (f->pad.held & PB_SMASH) return 1;
    return !f->is_cpu && mag >= 0.7f && f->dir_age[axis] <= FLICK_FRAMES;
}
static int hitstop_for(const Attack *a) { int v = (int)(a->damage / 3.0f) + 2; return v < 2 ? 2 : (v > 12 ? 12 : v); }
static int counter_window(const Fighter *f) {
    int el = COUNTER_FRAMES - f->state_frames;
    return f->state == ST_COUNTER && el >= COUNTER_START && el <= COUNTER_END;
}
static int boxes_overlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) {
    return fabsf(ax - bx) < aw + bw && fabsf(ay - by) < ah + bh;     /* half extents */
}

/* ---- stages ------------------------------------------------------------------------------------------------ */
static int add_plat(Match *m, float cx, float cy, float w, float h, int oneway) {
    if (m->nplat >= MAX_PLAT) return -1;
    Plat *p = &m->plat[m->nplat]; memset(p, 0, sizeof *p);
    p->cx = cx; p->cy = cy; p->w = w; p->h = h; p->oneway = oneway; p->x = cx; p->y = cy; p->ox = cx; p->oy = cy;
    return m->nplat++;
}
static int add_mover(Match *m, float cx, float cy, float w, float h, float axx, float axy, float amp, float speed, float phase) {
    int i = add_plat(m, cx, cy, w, h, 1);
    Plat *p = &m->plat[i]; p->mover = 1; p->axx = axx; p->axy = axy; p->amp = amp; p->speed = speed; p->phase = phase;
    return i;
}
static void add_ledge(Match *m, float x, float y, int side) {
    if (m->nledge < MAX_LEDGE) { Ledge *l = &m->ledge[m->nledge++]; l->x = x; l->y = y; l->side = side; l->occupant = -1; }
}
static float stage_spawn(const Match *m, int i) {
    static const float two[4] = { 230, 420, 730, 920 };
    int st = m->stage;
    if (st == 2) return two[i];
    if (st == 5 || st == 9 || st == 14) { static const float cl[4] = { 230, 400, 750, 920 }; return cl[i]; }
    const Plat *p = &m->plat[0];                    /* single main floor: spread fighters across it */
    float half = p->w / 2 - 50.0f; if (half > 300.0f) half = 300.0f;
    static const float k[4] = { -1.0f, -0.34f, 0.34f, 1.0f };
    return p->x + k[i] * half;
}
float stage_gate_x(int stage, int idx) { return stage == 21 ? (idx ? 732.0f : 420.0f) : (idx ? 816.0f : 336.0f); }
int stage_hazard_kind(int stage) {      /* 0 none, 1 cannon shots, 2 laser gates, 3 lava, 4 wind, 5 carbon freeze */
    switch (stage) { case 1: case 8: case 18: case 23: return 1; case 2: case 21: return 2; case 3: return 3; case 4: return 4; case 5: return 5; default: return 0; }
}
static void auto_ledges(Match *m) {          /* a ledge on both sides of every solid platform */
    for (int k = 0; k < m->nplat; k++) {
        const Plat *p = &m->plat[k]; if (p->oneway) continue;
        add_ledge(m, p->cx - p->w / 2, p->cy - p->h / 2, -1); add_ledge(m, p->cx + p->w / 2, p->cy - p->h / 2, 1);
    }
}
static const short STAGE_EXT[NUM_STAGES] = { 100, 80, 80, 70, 90, 70, 100, 80, 100, 0, 80, 80, 100, 0, 0, 100, 90, 100, 80, 90, 70, 80, 80, 100, 80, 0, 90, 60 };
static const signed char NEXT_SCENE[NUM_STAGES] = { -1, 16, 11, -1, -1, 27, 15, 26, -1, -1, 24, 2, -1, -1, -1, 6, 1, -1, -1, -1, -1, -1, 23, 22, 25, 10, 7, 5 };
int stage_ext(int stage) { return stage >= 0 && stage < NUM_STAGES ? STAGE_EXT[stage] : 0; }
int stage_next_scene(int stage) { return stage >= 0 && stage < NUM_STAGES ? NEXT_SCENE[stage] : -1; }
static void stage_setup(Match *m) {
    m->nplat = 0; m->nledge = 0; m->ground_accel = 3000.0f; m->cloud_plat = -1; m->ext = STAGE_EXT[m->stage];
    const float PI = 3.14159265f;
    switch (m->stage) {
    case 0: add_plat(m, 576, 450, 800, 40, 0); add_plat(m, 400, 340, 160, 12, 1); add_plat(m, 750, 340, 160, 12, 1); break;
    case 1: add_plat(m, 576, 450, 640, 40, 0); add_mover(m, 576, 340, 120, 12, 1, 0, 160, 1.2f, 0); add_mover(m, 576, 250, 120, 12, 1, 0, 100, 0.9f, PI); break;
    case 2: add_plat(m, 336, 450, 320, 40, 0); add_plat(m, 816, 450, 320, 40, 0); add_plat(m, 576, 330, 100, 12, 1); break;
    case 3: add_plat(m, 576, 450, 700, 40, 0); add_plat(m, 400, 340, 140, 12, 1); add_plat(m, 750, 340, 140, 12, 1); add_plat(m, 576, 250, 100, 12, 1); break;
    case 4: add_plat(m, 576, 450, 800, 40, 0); add_plat(m, 400, 340, 160, 12, 1); add_plat(m, 750, 340, 160, 12, 1); m->ground_accel = 450.0f; break;
    case 5: add_plat(m, 316, 450, 280, 40, 0); add_plat(m, 836, 450, 280, 40, 0); add_plat(m, 300, 340, 120, 12, 1); add_plat(m, 852, 340, 120, 12, 1);
            m->cloud_plat = add_mover(m, 576, 505, 140, 12, 0, 1, 55, 0.8f, 0); break;
    case 6:  /* Tatooine */ add_plat(m, 576, 450, 760, 40, 0); add_plat(m, 576, 320, 200, 12, 1); add_plat(m, 320, 370, 100, 12, 1); add_plat(m, 832, 370, 100, 12, 1); m->ground_accel = 2200.0f; break;
    case 7:  /* Endor */ add_plat(m, 576, 450, 560, 40, 0); add_mover(m, 330, 350, 120, 12, 0, 1, 30, 1.0f, 0); add_mover(m, 822, 350, 120, 12, 0, 1, 30, 1.0f, PI); add_plat(m, 576, 250, 140, 12, 1); break;
    case 8:  /* Geonosis */ add_plat(m, 576, 450, 640, 40, 0); add_mover(m, 576, 330, 140, 12, 1, 0, 140, 1.0f, 0); add_plat(m, 330, 380, 100, 12, 1); add_plat(m, 822, 380, 100, 12, 1); break;
    case 9:  /* Kamino */ add_plat(m, 330, 450, 300, 40, 0); add_plat(m, 822, 450, 300, 40, 0); add_mover(m, 576, 400, 120, 12, 1, 0, 70, 0.9f, 0); add_plat(m, 576, 280, 100, 12, 1); m->ground_accel = 2000.0f; break;
    case 10: /* Coruscant */ add_plat(m, 576, 450, 520, 40, 0); add_mover(m, 576, 330, 120, 12, 1, 0, 200, 1.5f, 0); add_mover(m, 576, 270, 120, 12, 1, 0, 160, 1.1f, 2.0f); add_plat(m, 576, 210, 100, 12, 1); break;
    case 11: /* Naboo */ add_plat(m, 576, 450, 700, 40, 0); add_plat(m, 576, 320, 220, 12, 1); break;
    case 12: /* Kashyyyk */ add_plat(m, 576, 450, 900, 40, 0); add_plat(m, 300, 350, 120, 12, 1); add_plat(m, 852, 350, 120, 12, 1); add_plat(m, 576, 290, 160, 12, 1); add_plat(m, 576, 190, 100, 12, 1); break;
    case 13: /* Jedha */ add_plat(m, 576, 450, 360, 40, 0); add_mover(m, 300, 430, 160, 12, 0, 1, 120, 0.7f, 0); add_mover(m, 852, 430, 160, 12, 0, 1, 120, 0.7f, PI); add_plat(m, 576, 260, 120, 12, 1); m->ground_accel = 2200.0f; break;
    case 14: /* Dagobah */ add_plat(m, 320, 450, 300, 40, 0); add_plat(m, 832, 450, 300, 40, 0); add_mover(m, 576, 400, 100, 12, 0, 1, 40, 0.6f, 0); add_plat(m, 576, 290, 100, 12, 1); m->ground_accel = 1500.0f; break;
    case 15: /* Sail Barge */ add_plat(m, 576, 450, 620, 40, 0); add_mover(m, 400, 330, 120, 12, 1, 0, 60, 0.8f, 0); add_mover(m, 752, 330, 120, 12, 1, 0, 60, 0.8f, PI); add_plat(m, 576, 230, 100, 12, 1); break;
    case 16: /* Yavin 4 */ add_plat(m, 576, 450, 760, 40, 0); add_plat(m, 330, 350, 120, 12, 1); add_plat(m, 822, 350, 120, 12, 1); add_plat(m, 576, 260, 160, 12, 1); break;
    case 17: /* Scarif */ add_plat(m, 576, 450, 900, 40, 0); add_plat(m, 350, 340, 100, 12, 1); add_plat(m, 802, 340, 100, 12, 1); add_plat(m, 576, 300, 200, 12, 1); break;
    case 18: /* Starkiller */ add_plat(m, 576, 450, 560, 40, 0); add_mover(m, 330, 330, 120, 12, 0, 1, 90, 1.2f, 0); add_mover(m, 822, 330, 120, 12, 0, 1, 90, 1.2f, PI); add_mover(m, 576, 250, 120, 12, 1, 0, 100, 1.0f, 0); break;
    case 19: /* Takodana */ add_plat(m, 576, 450, 520, 40, 0); add_plat(m, 300, 350, 160, 12, 1); add_plat(m, 852, 350, 160, 12, 1); add_plat(m, 450, 260, 120, 12, 1); add_plat(m, 702, 260, 120, 12, 1); break;
    case 20: /* Mandalore */ add_plat(m, 576, 450, 420, 40, 0); add_mover(m, 300, 390, 140, 12, 1, 0, 50, 0.9f, 0); add_mover(m, 852, 390, 140, 12, 1, 0, 50, 0.9f, PI); add_mover(m, 576, 300, 140, 12, 0, 1, 60, 1.0f, 0); add_mover(m, 576, 200, 100, 12, 1, 0, 160, 0.8f, 0); break;
    case 22: /* Jedi Temple: the Council Chamber, hovering council seats */ add_plat(m, 576, 450, 720, 40, 0); add_plat(m, 330, 350, 120, 12, 1); add_plat(m, 822, 350, 120, 12, 1); add_plat(m, 576, 280, 140, 12, 1); break;
    case 23: /* Order 66: the fallen Temple hall */ add_plat(m, 576, 450, 800, 40, 0); add_plat(m, 380, 340, 150, 12, 1); add_plat(m, 772, 340, 150, 12, 1); add_plat(m, 576, 240, 110, 12, 1); break;
    case 24: /* Chancellor's Office: red carpet, a dais, lamp discs */ add_plat(m, 576, 450, 640, 40, 0); add_plat(m, 576, 414, 240, 32, 0); add_plat(m, 290, 340, 130, 12, 1); add_plat(m, 862, 340, 130, 12, 1); add_plat(m, 576, 270, 120, 12, 1); break;
    case 25: /* Senate Chamber: the Chancellor's pod and drifting hover-discs */ add_plat(m, 576, 450, 380, 40, 0);
        add_mover(m, 400, 340, 130, 12, 1, 0, 150, 0.8f, 0); add_mover(m, 752, 340, 130, 12, 1, 0, 150, 0.8f, PI); add_mover(m, 576, 235, 120, 12, 0, 1, 55, 1.1f, 0);
        add_mover(m, 200, 395, 110, 12, 0, 1, 70, 0.9f, 1.5f); add_mover(m, 952, 395, 110, 12, 0, 1, 70, 0.9f, 1.5f + PI); break;
    case 26: /* Throne Room: the Emperor's chamber, a raised dais and bridges */ add_plat(m, 576, 450, 700, 40, 0); add_plat(m, 576, 404, 190, 52, 0); add_plat(m, 320, 345, 130, 12, 1); add_plat(m, 832, 345, 130, 12, 1); add_plat(m, 576, 250, 110, 12, 1); break;
    case 27: /* Reactor Shaft: a gantry over the bottomless shaft and two lifts */ add_plat(m, 576, 450, 400, 32, 0);
        add_mover(m, 330, 360, 110, 12, 0, 1, 75, 0.9f, 0); add_mover(m, 822, 360, 110, 12, 0, 1, 75, 0.9f, PI); add_plat(m, 576, 300, 110, 12, 1); break;
    case 21: /* Exegol */ add_plat(m, 576, 450, 620, 40, 0); add_mover(m, 330, 330, 110, 12, 0, 1, 50, 0.9f, 0); add_mover(m, 822, 330, 110, 12, 0, 1, 50, 0.9f, PI); add_plat(m, 576, 260, 100, 12, 1); break;
    }
    if (m->ext > 0 && m->nplat > 0 && !m->plat[0].oneway && !m->plat[0].mover && m->plat[0].w >= 360 && m->plat[0].cy > 420) {
        Plat *fl = &m->plat[0]; fl->w += m->ext * 1.2f; float half = fl->w / 2;
        add_plat(m, 576 - half + 85, 352, 130, 12, 1); add_plat(m, 576 + half - 85, 352, 130, 12, 1);                  /* outer decks at the new edges */
    }
    auto_ledges(m);
}

/* ---- init -------------------------------------------------------------------------------------------------- */

void match_init(Match *m, int stage, int n, const int preset[], const int skin[], const int is_cpu[], const int level[], unsigned seed) {
    init_tables();
    memset(m, 0, sizeof *m);
    m->stage = stage; m->n = n; m->rng = seed ? seed : 1; m->winner = -1; m->hz_timer = 240; m->hz_side = 1; m->hz_y = 398; m->lava_y = 640;
    m->stage0 = stage; m->scene_on = 1; m->scene_clock = 300; stage_setup(m); props_setup(m);
    for (int i = 0; i < n; i++) {
        Fighter *f = &m->f[i]; const Preset *p = &PRESETS[preset[i]];
        f->alive = 1; f->preset = preset[i]; f->skin = skin ? skin[i] : 0; f->saber_cut = starts_cut(f->preset, f->skin); f->is_cpu = is_cpu ? is_cpu[i] : 0; f->level = level ? level[i] : 5;
        f->weight = p->weight; f->run_speed = p->run; f->air_speed = p->air; f->gravity = p->gravity; f->max_fall = p->max_fall;
        f->jump_v = p->jump; f->force_regen = p->force_regen;
        f->stocks = 3; f->fuel = JET_FUEL; f->force = FORCE_MAX; f->shield_hp = SHIELD_MAX; f->facing = (i % 2 == 0) ? 1 : -1;
        f->spawn_x = stage_spawn(m, i); f->spawn_y = 380; f->x = f->spawn_x; f->y = f->spawn_y;
        f->jumps_left = 2; f->floor_plat = -1; f->ledge_node = -1; f->grab_target = f->grabber = -1; f->ai_tgt = -1;
        f->ai_rng = seed * 2654435761u + (unsigned)i * 40503u + 7; f->last_attacker = -1;
        f->fs_name = p->fs_name;
        for (int k = 0; k < m->n; k++) m->freeze_cd[k] = -1.0f;
    }
}

int match_alive_count(const Match *m) { int c = 0; for (int i = 0; i < m->n; i++) c += m->f[i].alive; return c; }

/* ---- movement and collision ------------------------------------------------------------------------------- */
static void move_fighter(Match *m, Fighter *f) {
    float w = fighter_hw(f), h = fighter_hh(f);
    if (f->on_floor && f->floor_plat >= 0) { f->x += m->plat[f->floor_plat].dx; f->y += m->plat[f->floor_plat].dy; }
    f->x += f->vx * DT;
    for (int k = 0; k < m->nplat; k++) {
        Plat *p = &m->plat[k]; if (p->oneway) continue;
        float pw = p->w / 2, ph = p->h / 2;
        if (boxes_overlap(f->x, f->y, w, h, p->x, p->y, pw, ph)) {
            if (f->vx > 0) f->x = p->x - pw - w; else if (f->vx < 0) f->x = p->x + pw + w;
            else f->x += (f->x < p->x) ? -1.0f : 1.0f;
            f->vx = 0;
        }
    }
    float prev_bottom = f->y + h;
    f->y += f->vy * DT;
    f->on_floor = 0; f->floor_plat = -1;
    for (int k = 0; k < m->nplat; k++) {
        Plat *p = &m->plat[k]; float pw = p->w / 2, ph = p->h / 2, top = p->y - ph;
        if (!boxes_overlap(f->x, f->y, w, h, p->x, p->y, pw, ph)) continue;
        if (!p->oneway) {
            if (f->vy >= 0) { f->y = top - h; f->vy = 0; f->on_floor = 1; f->floor_plat = k; }
            else { f->y = p->y + ph + h; f->vy = 0; }
        } else if (f->vy >= 0 && prev_bottom <= top + 1.0f) {
            f->y = top - h; f->vy = 0; f->on_floor = 1; f->floor_plat = k;
        }
    }
    if (!f->on_floor && f->vy >= 0) {            /* standing exactly on a surface */
        for (int k = 0; k < m->nplat; k++) {
            Plat *p = &m->plat[k]; float pw = p->w / 2, top = p->y - p->h / 2;
            if (fabsf(f->x - p->x) < pw + w && fabsf((f->y + h) - top) <= 1.0f) { f->y = top - h; f->on_floor = 1; f->floor_plat = k; f->vy = 0; break; }
        }
    }
}

static void separate(Match *m, int i) {
    Fighter *f = &m->f[i];
    if (f->state == ST_GRAB_HOLD || f->state == ST_GRABBED || f->state == ST_LEDGE) return;
    for (int k = 0; k < m->n; k++) {
        if (k == i) continue;
        Fighter *o = &m->f[k];
        if (!o->alive || o->state == ST_GRAB_HOLD || o->state == ST_GRABBED || o->state == ST_LEDGE) continue;
        float d = f->x - o->x;
        if (fabsf(d) < 26.0f && fabsf(f->y - o->y) < 44.0f) f->x += (d > 0 ? 1.0f : (d < 0 ? -1.0f : (i > k ? 1.0f : -1.0f))) * 1.2f;
    }
}

/* ---- combat ------------------------------------------------------------------------------------------------ */
static void cancel_attack(Fighter *f) { f->has_atk = 0; f->hit_active = 0; f->cine_t = 0; }
static int take_hit(Match *m, int vi, const Attack *a, int dir, int by, int freeze);

static void riposte(Match *m, int vi, int by) {
    Fighter *f = &m->f[vi];
    sfxw(m, SFX_COUNTER, vi); m->stat_counters++;
    f->state = ST_NORMAL; f->invuln = 12; f->hitstop = 8; f->force = MINF(FORCE_MAX, f->force + 10);
    if (by >= 0 && m->f[by].alive) {
        int d = m->f[by].x >= f->x ? 1 : -1; f->facing = d;
        take_hit(m, by, &COUNTER_HIT, d, -1, 0);
    }
}

static void spawn_debris(Match *m, Fighter *f, int dir) {
    for (int i = 0; i < MAX_DEBRIS; i++) if (!m->debris[i].alive) {
        Debris *d = &m->debris[i]; d->alive = 1; d->x = f->x + f->facing * 14; d->y = f->y - 10; d->vx = dir * 240; d->vy = -320;
        d->rot = 0; d->spin = dir > 0 ? 14.0f : -14.0f; d->life = 100; { unsigned char bc[3]; fighter_blade(f, bc); d->r = bc[0]; d->g = bc[1]; d->b = bc[2]; } return;
    }
}

static void cut_saber(Match *m, int vi, const Attack *a, int dir) {
    Fighter *f = &m->f[vi];
    f->saber_cut = 1; f->cut_flash = 90; f->percent += a->damage * 0.5f; f->run_speed = PR(f)->run * 1.1f;
    spawn_debris(m, f, dir); sfxw(m, SFX_CUT, vi); sfxw(m, SFX_VKO, vi); m->stat_cuts++;
    f->vx = dir * 180.0f; f->vy = -140.0f; f->hitstun = 14; f->hitstop = 10; cancel_attack(f);
}

static void break_shield(Fighter *f) { f->state = ST_BROKEN; f->state_frames = 150; f->vy = -300; f->vx = 0; f->shield_hp = 0; }

/* ---- saber guard: parry, block, clash, bolt deflect, and the marks they leave ---- */
#define PARRY_WIN 8          /* a guard raised this recently parries: the hit is negated and the attacker recoils */
#define BOLT_PARRY_WIN 12
static void add_spark(Match *m, float x, float y, int kind, int dir) {
    if (m->nspark >= MAX_SPARK) return; int s = m->nspark++; m->spark_x[s] = x; m->spark_y[s] = y; m->spark_kind[s] = (unsigned char)kind; m->spark_dir[s] = (signed char)dir;
}
static int plat_at(const Match *m, float x, float y) {         /* the platform whose top surface is under (x, y), as index+1 (0 = none) */
    for (int j = 0; j < m->nplat; j++) { const Plat *pl = &m->plat[j]; if (fabsf(x - pl->x) <= pl->w / 2 + 2 && fabsf(y - (pl->y - pl->h / 2)) <= 8.0f) return j + 1; }
    return 0;
}
static void add_mark(Match *m, int kind, float x, float y, float size, float rot, const unsigned char c[3], int life, int plat, int prop) {
    Mark *k = &m->mark[m->mark_head]; m->mark_head = (m->mark_head + 1) % MAX_MARK; memset(k, 0, sizeof *k);
    k->alive = 1; k->kind = kind; k->x = x; k->y = y; k->size = size; k->rot = rot; k->r = c[0]; k->g = c[1]; k->b = c[2]; k->life = life; k->plat = plat; k->prop = prop;
    if (plat > 0) { k->ox = x - m->plat[plat - 1].x; k->oy = y - m->plat[plat - 1].y; } else if (prop > 0) { k->ox = x - m->prop[prop - 1].x; k->oy = y - m->prop[prop - 1].y; }
    m->stat_marks++;
}
static void marks_step(Match *m) {
    for (int k = 0; k < MAX_MARK; k++) { Mark *q = &m->mark[k]; if (!q->alive) continue;
        if (++q->age >= q->life) { q->alive = 0; continue; }
        if (q->plat > 0) { const Plat *pl = &m->plat[q->plat - 1]; q->x = pl->x + q->ox; q->y = pl->y + q->oy; }
        else if (q->prop > 0) { const Prop *pr = &m->prop[q->prop - 1]; if (!pr->alive || pr->state == 3) { q->alive = 0; continue; } q->x = pr->x + q->ox; q->y = pr->y + q->oy; } }
}
static int is_bolt(const Proj *p) { return p->owner >= 0 && !p->data.blade && !p->data.oil && !p->data.p_boom && !p->data.mine && !p->stuck; }
/* the saber turns a bolt: a perfect parry sends it straight back at the shooter, faster and stronger; a sloppy one throws it off at a random angle */
static void deflect_bolt(Match *m, Proj *p, int i, int perfect) {
    Fighter *f = &m->f[i]; int sh = p->owner; float sp = sqrtf(p->vx * p->vx + p->vy * p->vy) + 1.0f;
    if (perfect && sh >= 0 && sh < m->n && m->f[sh].alive && sh != i) {
        float dx = m->f[sh].x - p->x, dy = (m->f[sh].y - 8.0f) - p->y, L = sqrtf(dx * dx + dy * dy) + 0.01f, ns = (sp > 520.0f ? sp : 520.0f) * 1.25f;
        p->vx = dx / L * ns; p->vy = dy / L * ns; p->data.damage *= 1.25f; p->hit_cd[sh] = 0;
    } else {
        float ang = ((ri(m, 1000) / 1000.0f) - 0.5f) * 1.2f, ns = sp * 0.95f, dirx = p->vx >= 0 ? -1.0f : 1.0f;
        p->vx = dirx * ns * cosf(ang); p->vy = ns * sinf(ang) - 40.0f; if (sh >= 0 && sh < m->n) p->hit_cd[sh] = 0;
    }
    p->owner = i; p->age = 0; if (p->life < 70) p->life = 70; p->hit_cd[i] = 30;
    add_spark(m, p->x, p->y, 3, p->vx >= 0 ? 1 : -1); sfxw(m, SFX_CLASH, i); m->stat_deflects++;
    f->fs_meter = MINF(FS_MAX, f->fs_meter + (perfect ? 2.5f : 1.0f)); f->force = MINF(FORCE_MAX, f->force + (perfect ? 4.0f : 1.0f)); f->parry_t = 10;
}
/* two blades swing into each other: the heavier attack wins, an even match throws both fighters back */
static void resolve_clash(Match *m, int i, int k) {
    Fighter *a = &m->f[i], *b = &m->f[k]; float r = (a->cur.damage + 1.0f) / (b->cur.damage + 1.0f); int dir = b->x >= a->x ? 1 : -1;
    a->clash_cd = b->clash_cd = 24; add_spark(m, (a->x + b->x) * 0.5f, (a->y + b->y) * 0.5f - 6.0f, 2, dir); sfxw(m, SFX_CLASH, i); m->stat_clashes++;
    a->fs_meter = MINF(FS_MAX, a->fs_meter + 1.5f); b->fs_meter = MINF(FS_MAX, b->fs_meter + 1.5f);
    if (r > 1.25f) { cancel_attack(b); b->hitstun = 16; b->vx = dir * 240.0f; b->vy = -50.0f; b->hitstop = 8; a->hitstop = 6; a->hit_mask |= 1 << k; }
    else if (r < 0.8f) { cancel_attack(a); a->hitstun = 16; a->vx = -dir * 240.0f; a->vy = -50.0f; a->hitstop = 8; b->hitstop = 6; b->hit_mask |= 1 << i; }
    else { cancel_attack(a); cancel_attack(b); a->hitstun = b->hitstun = 10; a->vx = -dir * 170.0f; b->vx = dir * 170.0f; a->hitstop = b->hitstop = 8; }
}

static int take_hit(Match *m, int vi, const Attack *a, int dir, int by, int freeze) {
    Fighter *f = &m->f[vi];
    if (f->invuln > 0 || f->state == ST_DODGE || f->state == ST_LEDGE) return 0;
    if (counter_window(f)) { riposte(m, vi, by); return 1; }
    if (a->blade && f->hit_active && !f->saber_cut && PR(f)->weapon == W_DSABER) { if (by >= 0 && by != vi) m->f[by].cuts_made++; cut_saber(m, vi, a, dir); return 1; }
    if (f->state == ST_SHIELD) {
        int saber = attack_is_blade_weapon(f) && !a->grab && by >= 0 && by != vi;                 /* a saber guard parries and blocks instead of just soaking the hit */
        if (saber && f->shield_age <= PARRY_WIN && a->damage > 0 && !a->fs) {                     /* perfect parry: no damage, the attacker recoils wide open */
            Fighter *at = &m->f[by]; cancel_attack(at); at->hitstun = 22; at->hitstop = 8; at->vx = -dir * 260.0f; at->vy = -60.0f;
            f->hitstop = 8; f->parry_t = 14; f->vx = 0; f->shield_hp = MINF(SHIELD_MAX, f->shield_hp + 6.0f); f->fs_meter = MINF(FS_MAX, f->fs_meter + 5.0f); f->force = MINF(FORCE_MAX, f->force + 8.0f);
            add_spark(m, f->x - dir * 22.0f, f->y - 6.0f, 1, dir); sfxw(m, SFX_CLASH, vi); m->stat_parries++;
            return 1;
        }
        if (saber) add_spark(m, f->x - dir * 22.0f, f->y - 6.0f, 0, dir);
        f->shield_hp -= a->damage * (saber ? 1.3f : 2.0f); f->vx = dir * (saber ? 90.0f : 120.0f); f->hitstop = 3; sfxw(m, SFX_SHIELD, vi); if (saber) f->parry_t = 6;
        if (f->shield_hp <= 0) break_shield(f);
        return 1;
    }
    if (a->stun > 0) {
        if (a->fs && a->damage > 0) { f->percent += a->damage; f->dmg_taken += a->damage; if (by >= 0 && by != vi) { m->f[by].dmg_dealt += a->damage; f->last_attacker = by; f->last_attacker_t = 360; } f->hurt_flash = 6; }
        f->hitstun = a->stun; f->vx = f->vy = 0; f->hitstop = 4; f->frozen = freeze; cancel_attack(f);
        if (f->state == ST_BROKEN || f->state == ST_RECHARGE || f->state == ST_GRAB_HOLD || f->state == ST_GRABBED || f->state == ST_COUNTER) f->state = ST_NORMAL;
        sfxw(m, SFX_CLASH, by >= 0 ? by : vi); m->stat_stuns++;
        return 1;
    }
    f->percent += a->damage; f->fs_meter = MINF(FS_MAX, f->fs_meter + a->damage * 0.4f); f->dmg_taken += a->damage;
    if (by >= 0 && by != vi) { m->f[by].dmg_dealt += a->damage; f->last_attacker = by; f->last_attacker_t = 360; }
    sfxw(m, SFX_HIT, by >= 0 ? by : vi); if (a->damage >= 5.0f || (f->percent > 90.0f && a->damage >= 3.0f)) sfxw(m, SFX_VHURT, vi); f->hurt_flash = 6;
    if ((f->has_atk && f->cur.armor) || ((f->buff_kind == 3 || f->buff_kind == 4) && f->buff_t > 0)) { f->hitstop = hitstop_for(a); return 1; }
    float p = f->percent * HEALTH_SCALE;                                   /* effective percent for knockback: fighters last about 1.6x longer than before */
    float kb = ((p / 10.0f + p * a->damage / 20.0f) * (200.0f / (f->weight + 100.0f)) * 1.4f + 18.0f) * a->scale + a->base;
    float rad = a->angle * 3.14159265f / 180.0f;
    f->vx = dir * cosf(rad) * kb * KB_TO_VEL; f->vy = -sinf(rad) * kb * KB_TO_VEL;
    f->hitstun = (int)(kb * 0.4f); f->hitstop = hitstop_for(a);
    cancel_attack(f);
    if (f->state == ST_BROKEN || f->state == ST_RECHARGE || f->state == ST_GRAB_HOLD || f->state == ST_GRABBED || f->state == ST_COUNTER) f->state = ST_NORMAL;
    return 1;
}

static int grab_valid(Match *m, Fighter *f) {
    if (f->grab_target < 0) return 0;
    Fighter *t = &m->f[f->grab_target];
    return t->alive && t->state == ST_GRABBED && t->grabber >= 0 && &m->f[t->grabber] == f;
}
static int get_grabbed(Match *m, int vi, int by) {
    Fighter *f = &m->f[vi];
    if (f->invuln > 0 || f->state == ST_DODGE || f->state == ST_LEDGE || f->state == ST_GRABBED) return 0;
    cancel_attack(f); f->state = ST_GRABBED; f->grabber = by; f->state_frames = (int)(60 + f->percent); f->vx = f->vy = 0; f->hitstun = 0;
    return 1;
}

static void start_dodge(Fighter *f, float vx, float vy, int frames, int inv, int air) {
    f->state = ST_DODGE; f->state_frames = frames; f->invuln = inv; f->dodge_vx = vx; f->dodge_vy = vy; f->dodge_air = air;
}

static void start_attack_idx(Match *m, Fighter *f, int idx) {
    if (f->saber_cut && ATTACKS[idx].cut_to) idx = ATTACKS[idx].cut_to - 1;
    Attack a = ATTACKS[idx];
    int fi = (int)(f - m->f);
    if (a.special_kind == SK_RECHARGE) { if (f->on_floor && f->force < FORCE_MAX - 1) { f->state = ST_RECHARGE; f->vx = 0; m->stat_atk_used[idx]++; } return; }
    if (a.special_kind == SK_COUNTER) { if (f->on_floor && f->force >= COUNTER_COST) { f->force -= COUNTER_COST; f->state = ST_COUNTER; f->state_frames = COUNTER_FRAMES; f->vx = 0; m->stat_atk_used[idx]++; } return; }
    if (f->force < a.force) return;
    if (a.recovery && !f->on_floor) { if (f->recov_used) return; f->recov_used = 1; }
    f->force -= a.force;
    if (a.random_dmg) { static const float d[3] = { 3, 8, 16 }; a.damage = d[ri(m, 3)]; a.angle = rr(m, 20, 80); }
    if (f->buff_t > 0 && (f->buff_kind == 2 || f->buff_kind == 4)) { float pm = f->buff_kind == 4 ? 1.5f : 1.3f; a.damage *= pm; a.base *= 1.1f; }
    a.blade = (a.blade && attack_is_blade_weapon(f)) ? 1 : 0;
    f->cur = a; f->cur_idx = idx; f->has_atk = 1; f->attack_frames = 0; f->hit_mask = 0; f->chain_buf = 0;
    m->stat_atk_used[idx]++;
    if (a.fx == FX_FLAME) sfxw(m, SFX_FLAME, fi); else if (a.fx == FX_LIGHTNING || a.fx == FX_ZAP) sfxw(m, SFX_ZAP, fi); else if (!a.has_proj && !a.grab && !a.nohit) sfxw(m, SFX_SWING, fi);
    if (a.damage >= 9.0f || a.spin) sfxw(m, SFX_VATK, fi);                       /* effort shout on the big moves */
}

static void fire_final_smash(Match *m, Fighter *f) {
    const Preset *p = PR(f); int pick = p->fs_n > 1 ? ri(m, p->fs_n) : 0, idx = p->fs_atk[pick];
    Attack a = ATTACKS[idx];
    f->state = ST_NORMAL; f->fs_meter = 0; f->fs_flash = 120; f->invuln = 30; f->cine_t = 0; f->cine_target = -1;
    f->cur = a; f->cur_idx = idx; f->has_atk = 1; f->attack_frames = 0; f->hit_mask = 0;
    m->stat_atk_used[idx]++; f->fs_used++; m->fs_banner_t = 150; m->fs_banner_who = (int)(f - m->f); m->fs_banner_idx = idx;
    sfxw(m, SFX_CUT, (int)(f - m->f)); sfxw(m, SFX_VATK, (int)(f - m->f)); m->stat_fs++;
}

static void spawn_proj(Match *m, int owner, const Attack *a, float x, float y, float vx, float vy, int pierce) {
    for (int i = 0; i < MAX_PROJ; i++) if (!m->proj[i].alive) {
        Proj *p = &m->proj[i]; memset(p, 0, sizeof *p); p->alive = 1; p->owner = owner; p->x = x; p->y = y; p->vx = vx; p->vy = vy;
        p->w = a->p_w; p->h = a->p_h; p->life = a->p_life; p->r = a->p_r; p->g = a->p_g; p->b = a->p_b; p->data = *a; p->pierce = pierce || a->pierce || a->boomerang; p->grav = a->p_grav;
        m->stat_proj++; return;
    }
}

static void apply_self_effects(Match *m, int i) {
    Fighter *f = &m->f[i]; const Attack *a = &f->cur;
    if (a->lunge != 0) f->vx = f->facing * a->lunge;
    if (a->lift != 0) f->vy = -a->lift;
    if (a->rise != 0) { f->vy = -a->rise; f->on_floor = 0; }
    if (a->inv > f->invuln) f->invuln = a->inv;
    if (a->tele_x != 0 || a->tele_y != 0) {
        f->x += f->facing * a->tele_x; f->y += a->tele_y; f->vx = 0; if (a->tele_y < 0) f->vy = 0;
        if (f->x < 40 - m->ext * 0.6f) f->x = 40 - m->ext * 0.6f; if (f->x > 1112 + m->ext * 0.6f) f->x = 1112 + m->ext * 0.6f; if (f->y < -100) f->y = -100;
        m->boom_x[m->nboom & 7] = f->x; m->boom_y[m->nboom & 7] = f->y; m->boom_r[m->nboom & 7] = 30; m->boom_c[m->nboom & 7][0] = 190; m->boom_c[m->nboom & 7][1] = 110; m->boom_c[m->nboom & 7][2] = 255; m->nboom++;
    }
    if (a->buff_kind) { f->buff_kind = a->buff_kind; f->buff_t = a->buff_frames; }
    if (a->heal != 0) f->percent = MAXF(0, f->percent - a->heal);
    if (a->refill != 0) f->force = MINF(FORCE_MAX, f->force + a->refill);
    if (a->gamble) { int k = ri(m, 3); if (k == 0) f->percent = MAXF(0, f->percent - 8); else if (k == 1) f->force = MINF(FORCE_MAX, f->force + 50); else f->percent += 4; }
    if (a->drain != 0) for (int k = 0; k < m->n; k++) if (k != i && m->f[k].alive) {
        float dx = m->f[k].x - f->x, dy = m->f[k].y - f->y;
        if (sqrtf(dx * dx + dy * dy) < a->drain) m->f[k].force = 0;
    }
}

static void begin_grab(Fighter *f, int victim, const Attack *a) {
    cancel_attack(f); f->state = ST_GRAB_HOLD; f->grab_target = victim; f->grab_choke = a->choke; f->state_frames = a->choke ? 150 : 100; f->vx = 0;
}

/* Rush-in Final Smash: once the first hit lands the victim is held in front of the attacker for a flurry of hits, then launched. */
#define CINE_FRAMES 84
static void cine_step(Match *m, int i) {
    Fighter *f = &m->f[i]; Attack *a = &f->cur; Fighter *b = &m->f[f->cine_target];
    f->hit_active = 0; f->cine_t++; f->invuln = 3; f->vx = f->vy = 0;
    if (!b->alive) { f->cine_t = -1; f->attack_frames = a->startup + a->active + 1; return; }
    b->x = f->x + f->facing * 38.0f; b->y = f->y; b->vx = b->vy = 0; b->hitstun = 3; b->hitstop = 0;
    if (f->cine_t % 6 == 0 && f->cine_t < CINE_FRAMES) {
        b->percent += 1.7f; b->hurt_flash = 7; b->dmg_taken += 1.7f; f->dmg_dealt += 1.7f;
        sfxw(m, SFX_HIT, f->cine_target);
    }
    if (f->cine_t >= CINE_FRAMES) {
        Attack fin = *a; fin.damage = 15; fin.base = 64; fin.scale = 1.95f; fin.angle = 38; fin.stun = 0; fin.fs = 1;
        b->hitstun = 0; b->invuln = 0; take_hit(m, f->cine_target, &fin, f->facing, i, 0);
        f->cine_t = -1; f->attack_frames = a->startup + a->active + 1; f->hitstop = 10;
    }
}

static void update_attack(Match *m, int i) {
    Fighter *f = &m->f[i]; Attack *a = &f->cur;
    if (a->fs_kind == FSK_CINE && f->cine_t > 0) { cine_step(m, i); return; }
    f->attack_frames++;
    if (a->fs_kind == FSK_VORTEX && f->attack_frames <= a->startup) {            /* everyone is dragged toward the caster */
        for (int k = 0; k < m->n; k++) if (k != i && m->f[k].alive) {
            Fighter *b = &m->f[k]; float dx = f->x - b->x, dy = (f->y - 8) - b->y, d = sqrtf(dx * dx + dy * dy);
            if (d < 24.0f || b->state == ST_GRAB_HOLD || b->state == ST_GRABBED || b->state == ST_LEDGE) continue;
            if (b->state == ST_SHIELD || b->state == ST_DODGE) b->state = ST_NORMAL;
            cancel_attack(b); float sp = 260.0f + f->attack_frames * 7.0f; b->vx = dx / d * sp; b->vy = dy / d * sp; b->hitstun = 3;
        }
    }
    int active_end = a->startup + a->active;
    f->hit_active = !a->has_proj && !a->nohit && f->attack_frames > a->startup && f->attack_frames <= active_end;
    if (a->has_proj) {
        int fire = 0;
        if (a->repeat > 0) fire = f->attack_frames >= a->startup && f->attack_frames <= active_end && (f->attack_frames - a->startup) % a->repeat == 0;
        else fire = f->attack_frames == a->startup;
        if (fire) {
            float yoff = a->spread > 0 ? rr(m, -a->spread, a->spread) : 0; int cnt = a->p_count > 1 ? a->p_count : 1;
            if (a->fs_kind == FSK_FLYBY) {                                    /* a ship crosses the whole stage along the caster's lane */
                float ly = f->y - 10.0f; if (ly < 120) ly = 120; if (ly > 520) ly = 520;
                spawn_proj(m, i, a, f->facing > 0 ? -190.0f : 1340.0f, ly, f->facing * a->p_speed, 0, 1);
            } else if (a->fs_kind == FSK_RAIN) {                              /* a bombardment from above */
                for (int c = 0; c < cnt; c++) spawn_proj(m, i, a, rr(m, 110, 1040), -70.0f, rr(m, -50, 50), a->p_vy, 0);
            } else if (a->fs_kind == FSK_SWARM) {                             /* allies sweep in from both sides */
                for (int c = 0; c < cnt; c++) { int side = ri(m, 2); spawn_proj(m, i, a, side ? 1260.0f : -110.0f, rr(m, 130, 500), side ? -a->p_speed : a->p_speed, 0, 0); }
            } else
            for (int c = 0; c < cnt; c++) {
                float ang = a->p_angle + (cnt > 1 ? ((float)c - (cnt - 1) * 0.5f) * a->p_fan : 0.0f), rad = ang * 3.14159265f / 180.0f;
                float pvx = f->facing * a->p_speed * cosf(rad), pvy = -a->p_speed * sinf(rad) + a->p_vy;
                spawn_proj(m, i, a, f->x + f->facing * 28, f->y - 6 + yoff, pvx, pvy, 0);
            }
            sfxw(m, SFX_BLASTER, i);
        }
    }
    if (f->attack_frames == a->startup) apply_self_effects(m, i);
    if (f->hit_active) {
        if (a->rehit > 0 && (f->attack_frames - a->startup) % a->rehit == 0) f->hit_mask = 0;
        float cx = f->x + a->offx * f->facing, cy = f->y + a->offy;
        if (a->reflect) for (int k = 0; k < MAX_PROJ; k++) {
            Proj *p = &m->proj[k];
            if (p->alive && p->owner != i && boxes_overlap(cx, cy, a->w / 2, a->h / 2, p->x, p->y, p->w / 2, p->h / 2)) { p->owner = i; p->vx = f->facing * fabsf(p->vx) * 1.3f; p->life = 60; }
        }
        if (a->blade && attack_is_blade_weapon(f)) for (int k = 0; k < MAX_PROJ; k++) {          /* a swing bats incoming bolts away */
            Proj *p = &m->proj[k];
            if (p->alive && p->owner != i && is_bolt(p) && boxes_overlap(cx, cy, a->w / 2, a->h / 2, p->x, p->y, p->w / 2, p->h / 2)) deflect_bolt(m, p, i, 1);
        }
        if (a->blade && attack_is_blade_weapon(f) && f->on_floor && ((f->attack_frames - a->startup) & 1) == 0) {      /* a low swing scorches the floor in the blade's colour */
            float fy = f->y + fighter_hh(f);
            if (cy + a->h / 2 >= fy - 6.0f) { unsigned char bc[3]; fighter_blade(f, bc); float sx = cx + f->facing * a->w * 0.2f; add_mark(m, 1, sx, fy - 1.0f, 14.0f + a->w * 0.14f, f->facing * 0.12f, bc, 330, plat_at(m, sx, fy), 0); }
        }
        prop_hit_melee(m, i, cx, cy, a->w / 2, a->h / 2, a);
        for (int k = 0; k < m->n; k++) {
            if (k == i || !m->f[k].alive || (f->hit_mask & (1 << k))) continue;
            Fighter *b = &m->f[k];
            if (a->blade && !a->grab && b->has_atk && b->hit_active && b->cur.blade && f->clash_cd == 0 && b->clash_cd == 0 && attack_is_blade_weapon(f) && attack_is_blade_weapon(b)       /* blade meets blade */
                && boxes_overlap(cx, cy, a->w / 2, a->h / 2, b->x + b->cur.offx * b->facing, b->y + b->cur.offy, b->cur.w / 2, b->cur.h / 2)) { resolve_clash(m, i, k); if (!f->has_atk) return; continue; }
            if (!boxes_overlap(cx, cy, a->w / 2, a->h / 2, b->x, b->y, fighter_hw(b), fighter_hh(b))) continue;
            if (a->grab) {
                if (get_grabbed(m, k, i)) { f->hit_mask |= 1 << k; begin_grab(f, k, a); m->stat_grabs++; return; }
            } else if (take_hit(m, k, a, f->facing, i, 0)) {
                f->hit_mask |= 1 << k; f->hitstop = hitstop_for(a);
                if (a->fs_kind == FSK_CINE) { f->cine_t = 1; f->cine_target = k; f->hit_active = 0; b->hitstun = 3; return; }
                if (!a->fs) f->fs_meter = MINF(FS_MAX, f->fs_meter + a->damage * 0.9f + 1.0f);
                if (b->cut_flash >= 89) f->hitstop = 10;
            }
        }
    }
    if (a->fs_kind == FSK_STORM && f->attack_frames == active_end) {                 /* the storm ends with a heavy strike on everyone */
        Attack fin = *a; fin.stun = 0; fin.damage = 12; fin.base = 58; fin.scale = 1.8f; fin.angle = 52; fin.rehit = 0;
        for (int k = 0; k < m->n; k++) if (k != i && m->f[k].alive) take_hit(m, k, &fin, m->f[k].x >= f->x ? 1 : -1, i, 0);
    }
    if (a->chain && f->attack_frames > active_end && f->attack_frames <= active_end + a->endlag && (!a->chain_input || f->chain_buf)) {
        int nxt = a->chain - 1; start_attack_idx(m, f, nxt); return;                 /* combo continues: jab 2, jab 3 ... */
    }
    if (f->attack_frames > active_end + a->endlag) cancel_attack(f);
}


/* ---- items ------------------------------------------------------------------------------------------------- */
static void item_spawn(Match *m) {
    int live = 0; for (int k = 0; k < MAX_ITEMS; k++) live += m->item[k].alive;
    if (live >= 3 || m->nplat <= 0) return;
    static const int W[IT_COUNT] = { 0, 14, 12, 10, 12, 18, 14, 10, 10 }; int tot = 0; for (int k = 1; k < IT_COUNT; k++) tot += W[k];
    int r = ri(m, tot), kind = 1; for (int k = 1; k < IT_COUNT; k++) { if (r < W[k]) { kind = k; break; } r -= W[k]; }
    int pick = ri(m, m->nplat); for (int t = 0; t < 6 && m->plat[pick].mover; t++) pick = ri(m, m->nplat);       /* prefer a platform that stays put */
    const Plat *pl = &m->plat[pick]; float ix = pl->x + rr(m, -pl->w * 0.35f, pl->w * 0.35f), iy = pl->y - pl->h / 2 - 14;
    for (int k = 0; k < MAX_ITEMS; k++) if (!m->item[k].alive) { m->item[k] = (Item){ 1, kind, 1560, 0, ix, iy - 460.0f, iy, 0 }; sfx(m, SFX_SHIELD); return; }
}
static void item_pickup(Match *m, int i, Item *it) {
    Fighter *f = &m->f[i];
    switch (it->kind) {
    case IT_BACTA: f->percent = MAXF(0, f->percent - 30.0f); break;
    case IT_STIM: f->buff_kind = 1; f->buff_t = 720; break;
    case IT_SHIELD: f->buff_kind = 3; f->buff_t = 600; break;
    case IT_CRYSTAL: f->force = FORCE_MAX; f->fs_meter = MINF(FS_MAX, f->fs_meter + 45.0f); break;
    default: f->held_item = it->kind; f->item_ammo = it->kind == IT_BLASTER ? 10 : (it->kind == IT_BAT ? 3 : 1); f->item_cd = 12; break;
    }
    it->alive = 0; m->stat_items++; sfxw(m, SFX_SHIELD, i);
    if (m->nboom < 8) { int b = m->nboom++; m->boom_x[b] = f->x; m->boom_y[b] = f->y; m->boom_r[b] = 26; m->boom_c[b][0] = 120; m->boom_c[b][1] = 255; m->boom_c[b][2] = 200; }
}
static void item_step(Match *m) {
    if (m->items_level <= 0 || m->training) return;
    static const int EVERY[4] = { 0, 1100, 700, 420 };
    if (--m->item_timer <= 0) { m->item_timer = EVERY[m->items_level] + ri(m, 120); item_spawn(m); }
    for (int k = 0; k < MAX_ITEMS; k++) {
        Item *it = &m->item[k]; if (!it->alive) continue;
        it->age++; if (--it->life <= 0) { it->alive = 0; continue; }
        if (it->y < it->ty) {                                                  /* still falling in: speeds up, then lands with a small burst; can't be picked up in the air */
            it->vy = MINF(it->vy + 0.34f, 9.0f); it->y += it->vy;
            if (it->y >= it->ty) { it->y = it->ty; it->vy = 0; sfx(m, SFX_CLASH); if (m->nboom < 8) { int b = m->nboom++; m->boom_x[b] = it->x; m->boom_y[b] = it->y; m->boom_r[b] = 20; m->boom_c[b][0] = 255; m->boom_c[b][1] = 230; m->boom_c[b][2] = 150; } }
            continue;
        }
        for (int i = 0; i < m->n; i++) {
            Fighter *f = &m->f[i]; if (!f->alive || f->state == ST_GRABBED || f->frozen) continue;
            if (it->kind >= IT_DETONATOR && f->held_item) continue;
            if (boxes_overlap(it->x, it->y, 14, 14, f->x, f->y, fighter_hw(f), fighter_hh(f))) { item_pickup(m, i, it); break; }
        }
    }
}
static int use_item(Match *m, int i) {
    Fighter *f = &m->f[i]; int k = f->held_item; if (!k) return 0;
    if (f->item_cd > 0) return 1;
    switch (k) {
    case IT_DETONATOR: m->stat_atk_used[ATK_ITEM[0]]++; spawn_proj(m, i, &ATTACKS[ATK_ITEM[0]], f->x + f->facing * 20, f->y - 14, f->facing * 440.0f, -430.0f, 0); f->held_item = 0; sfxw(m, SFX_SWING, i); break;
    case IT_BLASTER: { const Attack *a = &ATTACKS[ATK_ITEM[1]]; m->stat_atk_used[ATK_ITEM[1]]++; spawn_proj(m, i, a, f->x + f->facing * 26, f->y - 6, f->facing * a->p_speed, 0, 0); sfxw(m, SFX_BLASTER, i);
        f->item_cd = 9; if (--f->item_ammo <= 0) f->held_item = 0; break; }
    case IT_BAT: start_attack_idx(m, f, ATK_ITEM[2]); if (--f->item_ammo <= 0) f->held_item = 0; f->item_cd = 10; break;
    case IT_MINE: m->stat_atk_used[ATK_ITEM[3]]++; spawn_proj(m, i, &ATTACKS[ATK_ITEM[3]], f->x + f->facing * 22, f->y + 2, f->facing * 140.0f, -80.0f, 0); f->held_item = 0; sfxw(m, SFX_CLASH, i); break;
    }
    return 1;
}

/* ---- fighter state machine --------------------------------------------------------------------------------- */
static void try_grab_ledge(Match *m, int i) {
    Fighter *f = &m->f[i];
    for (int k = 0; k < m->nledge; k++) {
        Ledge *l = &m->ledge[k];
        if (l->occupant >= 0 && l->occupant != i && m->f[l->occupant].alive && m->f[l->occupant].state == ST_LEDGE) continue;
        float rx = f->x - l->x, ry = f->y - l->y;
        if (fabsf(rx) < 40 && ry > 0 && ry < 60) {
            f->state = ST_LEDGE; f->state_frames = LEDGE_MAX_FRAMES; f->ledge_side = l->side; f->ledge_x = l->x; f->ledge_y = l->y; f->ledge_node = k;
            l->occupant = i; f->vx = f->vy = 0; f->facing = -l->side; f->jumps_left = 2; f->air_dodge_used = 0; f->recov_used = 0; m->stat_ledge++;
            return;
        }
    }
}
static void leave_ledge(Match *m, Fighter *f, int cd) {
    if (f->ledge_node >= 0) m->ledge[f->ledge_node].occupant = -1;
    f->ledge_node = -1; f->state = ST_NORMAL; f->ledge_cd = cd;
}

static float move_toward(float v, float t, float d) { if (v < t) return MINF(v + d, t); return MAXF(v - d, t); }

static void state_normal(Match *m, int i) {
    Fighter *f = &m->f[i]; float dir = f->pad.ax; int attacking = f->has_atk;
    if (f->buf_jump) f->buf_jump--; if (f->buf_atk) f->buf_atk--; if (f->buf_spec) f->buf_spec--;
    if (f->hitstun > 0) { f->buf_jump = f->buf_atk = f->buf_spec = 0; f->hitstun--; if (f->hitstun == 0) f->frozen = 0; }
    else {
        if (attacking) { if (pressed(f, PB_JUMP)) f->buf_jump = 8; if (pressed(f, PB_ATTACK)) f->buf_atk = 8; if (pressed(f, PB_SPECIAL)) f->buf_spec = 8; }   /* buffered: acted on the moment the move ends */
        int pj = pressed(f, PB_JUMP) || f->buf_jump, pa = pressed(f, PB_ATTACK) || f->buf_atk, ps = pressed(f, PB_SPECIAL) || f->buf_spec;
        int old_face = f->facing, air_attack = !f->on_floor && pa && !attacking;
        if (!attacking && dir != 0 && !air_attack) f->facing = dir > 0 ? 1 : -1;
        int lunging = attacking && f->cur.lunge != 0 && f->attack_frames >= f->cur.startup && f->attack_frames <= f->cur.startup + f->cur.active;
        if (f->on_floor) { if (!lunging) f->vx = move_toward(f->vx, attacking ? 0 : dir * fighter_run(f), m->ground_accel * DT); }
        else if (!lunging) f->vx = move_toward(f->vx, dir * f->air_speed * (((f->buff_kind == 1 || f->buff_kind == 4) && f->buff_t > 0) ? 1.25f : 1.0f), 1200.0f * DT);
        if (!attacking) {
            force_input(m, i);
            if (held(f, PB_SHIELD) && f->on_floor) { f->state = ST_SHIELD; f->vx = 0; f->shield_age = 0; return; }
            if (pressed(f, PB_SHIELD) && !f->on_floor && !f->air_dodge_used) {
                f->air_dodge_used = 1; float dx = dir, dy = held(f, PB_DOWN) ? 1.0f : 0.0f; float L = sqrtf(dx * dx + dy * dy);
                if (L > 0) { dx = dx / L * AIR_DODGE_SPEED; dy = dy / L * AIR_DODGE_SPEED; }
                start_dodge(f, dx, dy, 24, 20, 1); return;
            }
            if (fighter_has_jet(f) && !f->on_floor && f->jumps_left == 0 && held(f, PB_JUMP) && !pressed(f, PB_JUMP) && f->fuel >= 1.0f && f->hitstun == 0) {   /* jetpack: hold jump in the air */
                float want = held(f, PB_DOWN) ? 0.0f : (f->preset == 30 ? -80.0f : -125.0f);
                if (f->preset == 30 && !held(f, PB_UP)) {                                                                  /* R2: settle ~85 px above his own oil so the flame reaches it */
                    for (int k = 0; k < MAX_PROJ; k++) { const Proj *q = &m->proj[k];
                        if (!q->alive || !q->data.oil || !q->stuck || q->owner != i) continue;
                        float dx = q->x - f->x, dh = q->y - f->y; if (dx < 0) dx = -dx;
                        if (dx > q->w / 2 + 260.0f || dh < 0) continue;
                        want = dh > 100.0f ? 85.0f : (dh < 55.0f ? -95.0f : 0.0f); break; } } if (f->vy > want) f->vy = MAXF(want, f->vy - f->gravity * 2.0f * DT);      /* up to ~125 px/s; hold down to hover */
                f->fuel = MAXF(0, f->fuel - (f->preset == 28 ? 1.5f : (f->preset == 30 ? 1.2f : 1.15f))); f->jet = 2;
            }
            const Preset *p = PR(f);
            int up = held(f, PB_UP), down = held(f, PB_DOWN), side = dir != 0;
            if (pj && f->jumps_left > 0) { f->vy = f->jump_v; f->jumps_left--; f->buf_jump = 0; }
            else if (pa && f->held_item && use_item(m, i)) { f->buf_atk = 0; }
            else if (pa) {
                int slot; f->buf_atk = 0;
                if (!f->on_floor) {                                              /* aerials: direction relative to where you face */
                    if (up) slot = M_UAIR; else if (down) slot = M_DAIR;
                    else if (side && ((dir > 0) != (old_face > 0))) { slot = M_BAIR; f->facing = old_face; }
                    else if (side) { slot = M_FAIR; f->facing = dir > 0 ? 1 : -1; } else slot = M_NAIR;
                } else if (up) slot = smash_in(f, 1, 1.0f) ? M_USMASH : M_UTILT;
                else if (down) slot = smash_in(f, 2, 1.0f) ? M_DSMASH : M_DTILT;
                else if (side) {
                    float mag = fabsf(dir);
                    if (smash_in(f, 0, mag)) slot = M_FSMASH;
                    else if (fabsf(f->vx) >= fighter_run(f) * 0.85f && f->dir_age[0] >= DASH_AGE) slot = M_DASH;
                    else slot = M_FTILT;
                } else slot = M_JAB;
                start_attack_idx(m, f, p->kit[slot]);
            }
            else if (ps) {
                f->buf_spec = 0; int slot = up ? M_USPEC : down ? M_DSPEC : side ? M_SSPEC : M_NSPEC;
                if (held(f, PB_SMASH)) slot += M_NSPEC2 - M_NSPEC;                  /* smash modifier (ZL/ZR) + special = the four alt specials */
                start_attack_idx(m, f, p->kit[slot]);
            }
            if (!f->on_floor && f->vy > 0 && f->ledge_cd == 0) try_grab_ledge(m, i);
        }
    }
    if (attacking && pressed(f, PB_ATTACK)) f->chain_buf = 1;
    if (f->has_atk) update_attack(m, i);
}

static void state_shield(Match *m, int i) {
    Fighter *f = &m->f[i];
    f->vx = move_toward(f->vx, 0, m->ground_accel * DT);
    f->shield_hp -= SHIELD_DRAIN; f->shield_age++;
    if (f->shield_hp <= 0) { break_shield(f); return; }
    if (!held(f, PB_SHIELD) || !f->on_floor) { f->state = ST_NORMAL; return; }
    if (pressed(f, PB_SPECIAL) && f->fs_meter >= FS_MAX) { fire_final_smash(m, f); return; }
    if (pressed(f, PB_ATTACK)) { f->state = ST_NORMAL; start_attack_idx(m, f, atk_grab); }
    else if (pressed(f, PB_JUMP)) { f->state = ST_NORMAL; f->vy = f->jump_v; f->jumps_left = 1; }
    else if (pressed(f, PB_LEFT)) start_dodge(f, -ROLL_SPEED, 0, 24, 20, 0);
    else if (pressed(f, PB_RIGHT)) start_dodge(f, ROLL_SPEED, 0, 24, 20, 0);
    else if (pressed(f, PB_DOWN)) start_dodge(f, 0, 0, 20, 16, 0);
}

static void state_dodge(Fighter *f) {
    f->state_frames--;
    if (f->dodge_air) { f->vx = f->dodge_vx; f->vy = f->dodge_vy; } else f->vx = f->dodge_vx;
    f->dodge_vx *= 0.94f; f->dodge_vy *= 0.94f;
    if (f->state_frames <= 0) { f->state = ST_NORMAL; if (f->dodge_air) { f->vx *= 0.3f; f->vy *= 0.3f; } }
}

static void state_ledge(Match *m, int i) {
    Fighter *f = &m->f[i]; f->state_frames--;
    f->x = f->ledge_x + f->ledge_side * 16; f->y = f->ledge_y + 22; f->vx = f->vy = 0;
    if (f->state_frames > LEDGE_MAX_FRAMES - LEDGE_INVULN_FRAMES) f->invuln = 2;
    int inward = f->ledge_side == -1 ? PB_RIGHT : PB_LEFT;
    if (pressed(f, PB_JUMP)) { leave_ledge(m, f, 30); f->vy = f->jump_v; f->jumps_left = 1; }
    else if ((f->pad.held & inward) && !(f->prev.held & inward)) {
        f->x = f->ledge_x - f->ledge_side * 24; f->y = f->ledge_y - 34; leave_ledge(m, f, 20); f->invuln = 15;
    } else if (held(f, PB_DOWN) || f->state_frames <= 0) leave_ledge(m, f, 30);
}

static void state_grab_hold(Match *m, int i) {
    Fighter *f = &m->f[i];
    f->vx = move_toward(f->vx, 0, m->ground_accel * DT); f->state_frames--;
    if (!grab_valid(m, f) || f->state_frames <= 0) {
        if (grab_valid(m, f)) m->f[f->grab_target].state = ST_NORMAL;
        f->grab_target = -1; f->state = ST_NORMAL; return;
    }
    Fighter *t = &m->f[f->grab_target];
    if (f->grab_choke && f->state_frames % 12 == 0) t->percent += 1.0f;
    if (pressed(f, PB_ATTACK) && f->pummel_cd == 0) { t->percent += 2.0f; f->pummel_cd = 12; t->hitstop = 2; }
    const Attack *th = NULL; int tdir = f->facing;
    if (pressed(f, PB_LEFT) || pressed(f, PB_RIGHT)) {
        int d = pressed(f, PB_LEFT) ? -1 : 1;
        if (d == f->facing) th = &THROW_F; else { th = &THROW_B; tdir = -f->facing; }
    } else if (pressed(f, PB_UP)) th = &THROW_U;
    else if (pressed(f, PB_DOWN)) th = &THROW_D;
    if (th) {
        int v = f->grab_target; f->grab_target = -1; f->state = ST_NORMAL;
        if (th == &THROW_B) f->facing = tdir;
        f->hitstop = 6; t->state = ST_NORMAL; take_hit(m, v, th, tdir, i, 0); m->stat_throws++;
    }
}

static void state_grabbed(Match *m, int i) {
    Fighter *f = &m->f[i]; f->state_frames--;
    if (f->grabber < 0 || !m->f[f->grabber].alive || m->f[f->grabber].state != ST_GRAB_HOLD || m->f[f->grabber].grab_target != i) { f->state = ST_NORMAL; return; }
    Fighter *g = &m->f[f->grabber];
    f->x = g->x + g->facing * 34; f->y = g->y + (g->grab_choke ? -14 : 0); f->vx = f->vy = 0;
    unsigned mash = PB_ATTACK | PB_SPECIAL | PB_JUMP | PB_SHIELD;
    for (unsigned b = 1; b <= PB_SHIELD; b <<= 1) if ((mash & b) && pressed(f, b)) f->state_frames -= 8;
    if (f->state_frames <= 0) { f->state = ST_NORMAL; f->invuln = 20; f->vx = -g->facing * 150.0f; }
}

static void ko(Match *m, int i) {
    Fighter *f = &m->f[i];
    if (f->last_attacker >= 0 && f->last_attacker_t > 0 && f->last_attacker != i) m->f[f->last_attacker].kos++; else m->stat_selfko++;
    f->deaths++; f->last_attacker = -1;
    if (!m->training) f->stocks--;
    sfxw(m, SFX_KO, i); sfxw(m, SFX_VKO, i); m->stat_kos++;
    if (f->ledge_node >= 0) m->ledge[f->ledge_node].occupant = -1;
    f->buf_jump = f->buf_atk = f->buf_spec = 0; f->oil_t = f->burn_cd = f->ign_t = f->held_prop = f->force_cd = f->force_fx = 0; f->ledge_node = -1; f->percent = 0; f->fuel = JET_FUEL; f->force = FORCE_MAX; f->shield_hp = SHIELD_MAX; f->vx = f->vy = 0; f->hitstun = 0; f->hitstop = 0;
    f->state = ST_NORMAL; f->invuln = 90; f->frozen = 0; f->fs_meter = 0; f->held_item = 0; f->buff_t = 0; f->buff_kind = 0; f->recov_used = 0; f->saber_cut = starts_cut(f->preset, f->skin); f->run_speed = PR(f)->run * (f->saber_cut ? 1.1f : 1.0f); f->grab_target = f->grabber = -1;
    cancel_attack(f); f->x = f->spawn_x; f->y = f->spawn_y; f->on_floor = 0;
    if (f->stocks <= 0) f->alive = 0;
}

static void fighter_step(Match *m, int i) {
    Fighter *f = &m->f[i]; if (!f->alive) return;
    if (f->hitstop > 0) { f->hitstop--; return; }
    f->anim_t += 1; if (f->cut_flash > 0) f->cut_flash--; if (f->fs_flash > 0) f->fs_flash--; if (f->hurt_flash > 0) f->hurt_flash--; if (f->oil_t > 0) f->oil_t--; if (f->burn_cd > 0) f->burn_cd--; if (f->ign_t > 0) f->ign_t--; if (f->force_cd > 0) f->force_cd--; if (f->force_fx > 0) f->force_fx--;
    if (f->ledge_cd > 0) f->ledge_cd--;
    if (f->invuln > 0) f->invuln--;
    if (f->pummel_cd > 0) f->pummel_cd--;
    {   /* stick flick tracking: how long since the stick (side / up / down) was last pushed */
        int sd = f->pad.ax > 0.25f ? 1 : (f->pad.ax < -0.25f ? -1 : 0);
        if (sd != f->last_dir) f->dir_age[0] = 0; else if (f->dir_age[0] < 250) f->dir_age[0]++;
        f->last_dir = sd;
        int upn = held(f, PB_UP), upp = (f->prev.held & PB_UP) != 0, dn = held(f, PB_DOWN), dp = (f->prev.held & PB_DOWN) != 0;
        if (upn != upp) f->dir_age[1] = 0; else if (f->dir_age[1] < 250) f->dir_age[1]++;
        if (dn != dp) f->dir_age[2] = 0; else if (f->dir_age[2] < 250) f->dir_age[2]++;
    }
    if (f->buff_t > 0 && --f->buff_t == 0) f->buff_kind = 0;
    if (f->item_cd > 0) f->item_cd--;
    if (f->buff_kind == 4 && f->buff_t > 0) f->force = FORCE_MAX;            /* super form: unlimited Force */
    if (f->last_attacker_t > 0) f->last_attacker_t--;
    f->force = MINF(FORCE_MAX, f->force + f->force_regen);
    if (fighter_has_jet(f)) {
        f->jet = f->on_floor ? 0 : 1; if (!f->on_floor && f->vy < -140.0f) f->jet = 2;                          /* flame follows the climb, even from a Jetpack special */
        if (f->on_floor || f->state == ST_LEDGE) f->fuel = MINF(JET_FUEL, f->fuel + 1.7f);                 /* refuels on the ground or hanging on a ledge */
    } else f->jet = 0;
    if (f->clash_cd > 0) f->clash_cd--; if (f->parry_t > 0) f->parry_t--;
    if (f->state != ST_SHIELD) f->shield_hp = MINF(SHIELD_MAX, f->shield_hp + SHIELD_REGEN);
    if (f->on_floor && f->vy >= 0) { f->jumps_left = 2; f->air_dodge_used = 0; f->recov_used = 0; }
    int no_grav = f->state == ST_LEDGE || f->state == ST_GRABBED || (f->state == ST_DODGE && f->dodge_air);
    if (!no_grav && !f->on_floor) f->vy = MINF(f->vy + f->gravity * DT, f->max_fall);
    switch (f->state) {
    case ST_NORMAL: state_normal(m, i); break;
    case ST_SHIELD: state_shield(m, i); break;
    case ST_DODGE: state_dodge(f); break;
    case ST_LEDGE: state_ledge(m, i); break;
    case ST_BROKEN:
        f->state_frames--; f->vx = move_toward(f->vx, 0, m->ground_accel * 0.66f * DT);
        if (f->state_frames <= 0) { f->state = ST_NORMAL; f->shield_hp = 50; }
        break;
    case ST_RECHARGE:
        f->vx = move_toward(f->vx, 0, m->ground_accel * DT); f->force = MINF(FORCE_MAX, f->force + RECHARGE_RATE);
        if (!held(f, PB_SPECIAL) || f->force >= FORCE_MAX || !f->on_floor) f->state = ST_NORMAL;
        break;
    case ST_GRAB_HOLD: state_grab_hold(m, i); break;
    case ST_GRABBED: state_grabbed(m, i); break;
    case ST_COUNTER:
        f->state_frames--; f->vx = move_toward(f->vx, 0, m->ground_accel * DT);
        if (f->state_frames <= 0) f->state = ST_NORMAL;
        break;
    }
    if (f->state != ST_LEDGE && f->state != ST_GRABBED) { move_fighter(m, f); separate(m, i); }
    if (f->x < -150 - m->ext * 0.6f || f->x > 1302 + m->ext * 0.6f || f->y < -250 || f->y > 850) ko(m, i);
}

/* ---- projectiles, debris, hazards -------------------------------------------------------------------------- */
static void explode(Match *m, Proj *p) {
    if (m->nboom < 8) { int b = m->nboom++; m->boom_x[b] = p->x; m->boom_y[b] = p->y; m->boom_r[b] = 70; m->boom_c[b][0] = p->r; m->boom_c[b][1] = p->g; m->boom_c[b][2] = p->b; }
    sfx(m, SFX_CLASH);
    for (int j = 0; j < m->nplat; j++) { const Plat *pl = &m->plat[j]; float top = pl->y - pl->h / 2; if (fabsf(p->x - pl->x) < pl->w / 2 + 30 && fabsf(p->y - top) < 44.0f) { unsigned char pc[3] = { p->r, p->g, p->b }; add_mark(m, 2, p->x < pl->x - pl->w / 2 ? pl->x - pl->w / 2 : (p->x > pl->x + pl->w / 2 ? pl->x + pl->w / 2 : p->x), top, 30.0f, 0, pc, 600, j + 1, 0); break; } }
    for (int i = 0; i < m->n; i++) {
        Fighter *f = &m->f[i]; if (!f->alive || i == p->owner) continue;
        float dx = f->x - p->x, dy = f->y - p->y;
        if (dx * dx + dy * dy < 80.0f * 80.0f) take_hit(m, i, &p->data, dx >= 0 ? 1 : -1, p->owner, 0);
    }
    p->alive = 0;
}

/* R2's rockets: the flame under him (while he is thrusting) lights any of his oil puddles it reaches and sets oiled fighters alight. */
static int rocket_flame_over(const Fighter *o, float x, float y, float hw) {
    if (!o || !o->alive || o->preset != 30 || o->jet != 2) return 0;
    float dx = x - o->x, dy = y - o->y; if (dx < 0) dx = -dx;
    return dx < 44.0f + hw && dy > -6.0f && dy < 260.0f;
}
/* An oil puddle: it oils anyone who stands in it; R2's rocket flame sets it alight (and the fire creeps along connected oil); burning oil hurts, and hurts oiled fighters far more. */
static void oil_puddle_step(Match *m, Proj *p) {
    float hw = p->w / 2 + 4;
    if (p->burn <= 0) {
        if (p->owner >= 0 && p->owner < m->n && rocket_flame_over(&m->f[p->owner], p->x, p->y, p->w / 2)) { p->burn = 110; m->f[p->owner].ign_t = 90; sfx(m, SFX_FLAME); }
        else for (int i = 0; i < m->n; i++) { Fighter *f = &m->f[i]; if (!f->alive || i == p->owner) continue;
            if (boxes_overlap(p->x, p->y - 6, hw, 12, f->x, f->y, fighter_hw(f), fighter_hh(f))) f->oil_t = 240; }
    } else {
        p->burn--; if (p->life < p->burn + 2) p->life = p->burn + 2;
        if (p->owner >= 0 && p->owner < m->n && rocket_flame_over(&m->f[p->owner], p->x, p->y, p->w / 2) && m->f[p->owner].ign_t < 30) m->f[p->owner].ign_t = 30;   /* keeps the rockets roaring while he flies over burning oil */
        if (p->burn % 6 == 0) for (int k = 0; k < MAX_PROJ; k++) { Proj *q = &m->proj[k];                                   /* the fire creeps along connected oil */
            if (q == p || !q->alive || !q->data.oil || !q->stuck || q->burn > 0 || q->owner != p->owner) continue;
            float dx = q->x - p->x, dy = q->y - p->y; if (dx < 0) dx = -dx; if (dy < 0) dy = -dy;
            if (dy < 12.0f && dx < p->w / 2 + q->w / 2 + 16.0f) q->burn = p->burn > 20 ? p->burn - 8 : 12; }
        for (int i = 0; i < m->n; i++) { Fighter *f = &m->f[i]; if (!f->alive || i == p->owner || f->burn_cd > 0) continue;
            if (boxes_overlap(p->x, p->y - 30, hw + 2, 42, f->x, f->y, fighter_hw(f), fighter_hh(f))) {
                Attack t = FIRE_TICK; if (f->oil_t > 0) { t.damage *= 1.7f; f->oil_t = 0; }
                if (take_hit(m, i, &t, f->x >= p->x ? 1 : -1, p->owner, 0)) f->burn_cd = 9;
            } }
    }
}
/* an oiled fighter under R2's thrusting rockets goes up in flames */
static void rocket_ignite_fighters(Match *m) {
    for (int o = 0; o < m->n; o++) { const Fighter *r = &m->f[o]; if (!r->alive || r->preset != 30 || r->jet != 2) continue;
        for (int i = 0; i < m->n; i++) { Fighter *f = &m->f[i]; if (i == o || !f->alive || f->oil_t <= 0) continue;
            if (rocket_flame_over(r, f->x, f->y, fighter_hw(f))) { Attack t = FIRE_TICK; t.damage = 4.5f; t.base = 32; t.scale = .4f; if (take_hit(m, i, &t, f->x >= r->x ? 1 : -1, o, 0)) { m->f[o].ign_t = 90; f->oil_t = 0; f->burn_cd = 9; sfx(m, SFX_FLAME); } } } }
}


/* ---- Props: crates, barrels and stone blocks. The Force lifts and throws them, a saber cuts them in half, and they stop blaster bolts ---------------- */
static const float PROP_W[4] = { 34, 26, 42, 30 }, PROP_H[4] = { 34, 38, 40, 62 }, PROP_DMG[4] = { 9, 8, 12, 14 };
static const int PROP_HP[4] = { 3, 3, 4, 5 };
int is_force_user(int preset) {
    switch (preset) { case 0: case 1: case 2: case 7: case 8: case 10: case 11: case 12: case 13: case 14: case 15: case 20: case 22: case 32: case 33: case 34: case 39: return 1; }
    return 0;
}
static int stone_stage(int st) { return st == 24 || st == 25 || st == 26 || st == 0 || st == 2 || st == 11 || st == 16 || st == 19 || st == 22 || st == 23; }
static void prop_init_slot(Prop *p, int kind, float x, float y) {
    memset(p, 0, sizeof *p); p->alive = 1; p->kind = kind; p->w = PROP_W[kind]; p->h = PROP_H[kind]; p->hp = PROP_HP[kind]; p->x = p->homex = x; p->y = y;
}
static void props_setup(Match *m) {
    m->nprop_base = 0; int stone = stone_stage(m->stage), k = 0;
    for (int j = 0; j < m->nplat && m->nprop_base < 5; j++) { const Plat *pl = &m->plat[j]; if (pl->oneway || pl->mover) continue;
        int cnt = pl->w >= 500 ? 2 : 1;
        for (int c = 0; c < cnt && m->nprop_base < 5; c++, k++) {
            int kind = (stone ? 2 : 0) + (k & 1); float x = cnt == 2 ? pl->cx + (c ? 1 : -1) * pl->w * 0.3f : pl->cx + ((k & 1) ? 1 : -1) * pl->w * 0.18f;
            prop_init_slot(&m->prop[m->nprop_base++], kind, x, pl->y - pl->h / 2 - PROP_H[kind] / 2); } }
}
static void prop_chunk(Match *m, const Prop *p, float vx, float vy, int half, int clean) {
    for (int k = m->nprop_base; k < MAX_PROP; k++) if (!m->prop[k].alive) {
        Prop *c = &m->prop[k]; memset(c, 0, sizeof *c); c->alive = 1; c->state = 3; c->kind = p->kind; c->x = p->x + half * p->w * 0.25f; c->y = p->y; c->vx = vx; c->vy = vy;
        c->w = p->w * 0.5f; c->h = p->h; c->rot = p->rot; c->spin = half * 5.0f; c->timer = 55; c->hp = clean ? half : 0; return; }
}
static void prop_break(Match *m, int j, int cut, float dir) {
    Prop *p = &m->prop[j]; if (!p->alive || p->state == 3) return;
    if (cut) { unsigned char sc3[3] = { 255, 170, 90 }; add_mark(m, 3, p->x, p->y, p->h * 0.7f, 1.5708f, sc3, 260, 0, 0); prop_chunk(m, p, -130 + dir * 50, -220, -1, 1); prop_chunk(m, p, 130 + dir * 50, -220, 1, 1); sfx(m, SFX_CUT); m->stat_cuts++; }
    else { for (int k = 0; k < 4; k++) prop_chunk(m, p, rr(m, -220, 220), rr(m, -320, -90), (k & 1) ? 1 : -1, 0); sfx(m, SFX_HIT); }
    if (p->state == 1 && p->owner >= 0 && p->owner < m->n) m->f[p->owner].held_prop = 0;
    p->alive = 0; p->timer = 600; p->state = 0;
}
static int prop_phys(Match *m, Prop *p, float g) {
    float oy = p->y; p->vy += g * DT; p->x += p->vx * DT; p->y += p->vy * DT;
    if (p->vy >= 0) for (int j = 0; j < m->nplat; j++) { const Plat *pl = &m->plat[j]; float top = pl->y - pl->h / 2;
        if (p->x > pl->x - pl->w / 2 - p->w * 0.25f && p->x < pl->x + pl->w / 2 + p->w * 0.25f && oy + p->h / 2 <= top + 6 && p->y + p->h / 2 >= top) { p->y = top - p->h / 2; p->vy = 0; return 1; } }
    return 0;
}
static void prop_step(Match *m) {
    for (int j = 0; j < MAX_PROP; j++) {
        Prop *p = &m->prop[j];
        if (j < m->nprop_base && !p->alive) { if (--p->timer <= 0) { prop_init_slot(p, p->kind, p->homex, 40.0f); } continue; }
        if (!p->alive) continue;
        if (p->state == 3) { p->vy += 1200 * DT; p->x += p->vx * DT; p->y += p->vy * DT; p->rot += p->spin * DT; if (--p->timer <= 0) p->alive = 0; continue; }
        if (p->state == 1) {
            Fighter *o = &m->f[p->owner];
            if (!o->alive || o->hitstun > 0 || o->frozen || o->force < 0.5f || o->state == ST_BROKEN) { o->held_prop = 0; p->state = 0; p->vx = p->vy = 0; continue; }
            float tx = o->x, ty = o->y - fighter_hh(o) - p->h / 2 - 14.0f + 3.0f * sinf(m->frame * 0.11f);
            p->x += (tx - p->x) * 0.25f; p->y += (ty - p->y) * 0.25f; p->rot = 0.07f * sinf(m->frame * 0.09f); o->force = MAXF(0, o->force - 0.12f); continue; }
        if (p->state == 0) {
            int on = prop_phys(m, p, 1500.0f); if (on) { p->vx *= 0.86f; if (fabsf(p->vx) < 6) p->vx = 0; }
        } else {                                                                                       /* thrown */
            int on = prop_phys(m, p, 420.0f); p->rot += (p->vx >= 0 ? 1 : -1) * 6.0f * DT;
            int hit = 0;
            for (int k = 0; k < m->n && !hit; k++) { Fighter *b = &m->f[k]; if (!b->alive || k == p->owner) continue;
                if (boxes_overlap(p->x, p->y, p->w / 2, p->h / 2, b->x, b->y, fighter_hw(b), fighter_hh(b))) {
                    Attack t = PROP_HIT; t.damage = PROP_DMG[p->kind]; take_hit(m, k, &t, p->vx >= 0 ? 1 : -1, p->owner, 0); hit = 1; } }
            if (hit) { prop_break(m, j, 0, 0); continue; }
            if (on) { p->state = 0; if (--p->hp <= 0) { prop_break(m, j, 0, 0); continue; } }
        }
        if (p->y > 900 || p->x < -250 - m->ext * 0.6f || p->x > 1400 + m->ext * 0.6f) { if (j < m->nprop_base) { p->alive = 0; p->timer = 600; if (p->state == 1) m->f[p->owner].held_prop = 0; } else p->alive = 0; }
    }
}
/* a melee attack that overlaps a prop: a saber cuts it in half, anything else knocks it along and chips it */
static void prop_hit_melee(Match *m, int i, float cx, float cy, float aw, float ah, const Attack *a) {
    Fighter *f = &m->f[i];
    for (int j = 0; j < m->nprop_base; j++) { Prop *p = &m->prop[j];
        if (!p->alive || p->state == 1 || (f->hit_mask & (1 << (16 + j)))) continue;
        if (!boxes_overlap(cx, cy, aw, ah, p->x, p->y, p->w / 2, p->h / 2)) continue;
        f->hit_mask |= 1 << (16 + j);
        if (a->blade) { prop_break(m, j, 1, (float)f->facing); if (f->cuts_made < 99) f->cuts_made++; }
        else { p->vx = f->facing * (170.0f + a->damage * 16.0f); p->vy = -150.0f; p->state = 0; sfx(m, SFX_HIT); if (--p->hp <= 0) prop_break(m, j, 0, 0); }
    }
}
/* Y button: Push (neutral/side), Pull (down), Grab (up); with a prop held, any Y press throws it (up = lob, down = slam) */
static void force_input(Match *m, int i) {
    Fighter *f = &m->f[i]; if (!is_force_user(f->preset) || f->force_cd > 0 || f->hitstun > 0 || !pressed(f, PB_FORCE)) return;
    int up = held(f, PB_UP), down = held(f, PB_DOWN);
    if (f->held_prop) {
        Prop *p = &m->prop[f->held_prop - 1]; p->state = 2; p->owner = i; p->vx = f->facing * (up ? 90.0f : 650.0f); p->vy = up ? -560.0f : (down ? 420.0f : -90.0f);
        if (!up && !down) {                                                                              /* a little aim assist: lead the arc onto the nearest enemy in front */
            int tk = -1; float td = 800;
            for (int k = 0; k < m->n; k++) { const Fighter *b = &m->f[k]; if (k == i || !b->alive) continue; float dx = (b->x - f->x) * f->facing; if (dx > 40 && dx < td) { td = dx; tk = k; } }
            if (tk >= 0) { float t = td / 650.0f; if (t < 0.12f) t = 0.12f; float vy = (m->f[tk].y - p->y - 0.5f * 420.0f * t * t) / t; if (vy < -500) vy = -500; if (vy > 300) vy = 300; p->vy = vy; } }
        f->held_prop = 0; f->force_cd = 16; f->force_fx = 12; f->force_k = 2; sfxw(m, SFX_SWING, i); return; }
    if (up) {
        int best = -1; float bd = 1e9f;
        for (int j = 0; j < m->nprop_base; j++) { const Prop *p = &m->prop[j]; if (!p->alive || p->state == 1 || p->state == 3) continue;
            float dx = p->x - f->x, dy = p->y - f->y, d = fabsf(dx) + fabsf(dy); if (fabsf(dx) < 280 && fabsf(dy) < 220 && d < bd) { bd = d; best = j; } }
        if (best >= 0 && f->force >= 12) { Prop *p = &m->prop[best]; f->force -= 12; p->state = 1; p->owner = i; f->held_prop = best + 1; f->force_cd = 10; f->force_fx = 14; f->force_k = 2; sfxw(m, SFX_SHIELD, i); }
        return; }
    if (f->force < 26) return;
    f->force -= 26; f->force_cd = 40; f->force_fx = 16; sfxw(m, SFX_COUNTER, i);
    if (down) {                                                                                       /* Pull: drag enemies and props to you */
        f->force_k = 1;
        for (int k = 0; k < m->n; k++) { Fighter *b = &m->f[k]; if (k == i || !b->alive) continue;
            if (fabsf(b->x - f->x) < 320 && fabsf(b->y - f->y) < 200) { b->vx = (b->x > f->x ? -1 : 1) * 640.0f; b->vy = -120.0f; b->hitstun = b->hitstun > 8 ? b->hitstun : 8; } }
        for (int j = 0; j < m->nprop_base; j++) { Prop *p = &m->prop[j]; if (!p->alive || p->state == 1 || p->state == 3) continue;
            if (fabsf(p->x - f->x) < 340 && fabsf(p->y - f->y) < 220) { p->state = 0; p->vx = (p->x > f->x ? -1 : 1) * 620.0f; p->vy = -120.0f; } }
    } else {                                                                                          /* Push: a blast in front that shoves enemies, props and bolts */
        f->force_k = 0; float cx = f->x + f->facing * 120.0f;
        for (int k = 0; k < m->n; k++) { Fighter *b = &m->f[k]; if (k == i || !b->alive) continue;
            if (boxes_overlap(cx, f->y, 120, 95, b->x, b->y, fighter_hw(b), fighter_hh(b))) take_hit(m, k, &FORCE_PUSH, f->facing, i, 0); }
        for (int j = 0; j < m->nprop_base; j++) { Prop *p = &m->prop[j]; if (!p->alive || p->state == 1 || p->state == 3) continue;
            if (boxes_overlap(cx, f->y, 120, 95, p->x, p->y, p->w / 2, p->h / 2)) { p->state = 2; p->owner = i; p->vx = f->facing * 640.0f; p->vy = -90.0f; } }
        for (int k = 0; k < MAX_PROJ; k++) { Proj *q = &m->proj[k];
            if (q->alive && !q->stuck && q->owner != i && boxes_overlap(cx, f->y, 120, 95, q->x, q->y, q->w / 2, q->h / 2)) { q->owner = i; q->vx = f->facing * fabsf(q->vx) * 1.2f; q->life = 60; } }
    }
}

static void proj_step(Match *m) {
    for (int k = 0; k < MAX_PROJ; k++) {
        Proj *p = &m->proj[k]; if (!p->alive) continue;
        p->age++;
        for (int i = 0; i < MAX_F; i++) if (p->hit_cd[i] > 0) p->hit_cd[i]--;
        if (p->data.boomerang && p->owner >= 0 && p->owner < m->n && p->age > 22) {          /* comes back to its owner */
            const Fighter *o = &m->f[p->owner]; float dx = o->x - p->x, dy = (o->y - 10) - p->y, L = sqrtf(dx * dx + dy * dy) + 0.001f;
            p->vx += dx / L * 2600.0f * DT; p->vy += dy / L * 2600.0f * DT;
            float sp = sqrtf(p->vx * p->vx + p->vy * p->vy), mx = p->data.p_speed * 1.2f; if (sp > mx) { p->vx *= mx / sp; p->vy *= mx / sp; }
            if (L < 26.0f && p->age > 26) { p->alive = 0; continue; }
        } else if (!p->stuck) p->vy += p->grav * DT;
        if (p->stuck && p->data.oil) { oil_puddle_step(m, p); if (--p->life <= 0) p->alive = 0; continue; }
        if (p->stuck) { p->vx = p->vy = 0; if (p->age > 40) for (int i = 0; i < m->n; i++) {      /* armed mine */
            const Fighter *f = &m->f[i]; if (!f->alive || i == p->owner) continue;
            if (boxes_overlap(p->x, p->y - 8, p->w * 1.4f, p->h * 2.0f, f->x, f->y, fighter_hw(f), fighter_hh(f))) { explode(m, p); break; }
        } if (!p->alive) continue; }
        p->x += p->vx * DT; p->y += p->vy * DT; p->life--;
        if (p->life <= 0) { if (p->data.p_boom && !p->data.mine) explode(m, p); else p->alive = 0; continue; }
        if (p->x < -200 - m->ext * 0.6f || p->x > 1350 + m->ext * 0.6f || p->y < -300 || p->y > 900) { p->alive = 0; continue; }
        if (!p->stuck && (!p->pierce || p->data.mine)) for (int j = 0; j < m->nplat; j++) {
            Plat *pl = &m->plat[j];
            if (boxes_overlap(p->x, p->y, p->w / 2, p->h / 2, pl->x, pl->y, pl->w / 2, pl->h / 2)) {
                if (pl->oneway && p->vy <= 0 && !p->data.mine) continue;
                if (is_bolt(p) || p->data.p_boom) {                                                      /* the bolt burns the surface it hit */
                    float ddx = (p->x - pl->x) / (pl->w / 2 + 0.01f), ddy = (p->y - pl->y) / (pl->h / 2 + 0.01f), mx = p->x, my = p->y; float rot = 0;
                    if (fabsf(ddy) >= fabsf(ddx)) my = pl->y + (ddy < 0 ? -1 : 1) * pl->h / 2; else { mx = pl->x + (ddx < 0 ? -1 : 1) * pl->w / 2; rot = 1.5708f; }
                    unsigned char pc[3] = { p->r, p->g, p->b }; add_mark(m, p->data.p_boom ? 2 : 0, mx, my, p->data.p_boom ? 26.0f : 9.0f, rot, pc, p->data.p_boom ? 520 : 420, (int)(pl - m->plat) + 1, 0); }
                if (p->data.oil) { p->stuck = 1; p->w = 56; p->h = 8; p->y = pl->y - pl->h / 2 - 4; p->vx = p->vy = 0; p->age = 0; p->life = 360; }
                else if (p->data.mine) { p->stuck = 1; p->y = pl->y - pl->h / 2 - p->h / 2; p->vx = p->vy = 0; p->age = 0; }
                else if (p->data.p_boom) explode(m, p); else p->alive = 0;
                break;
            }
        }
        if (!p->alive || p->stuck) continue;
        if (!p->data.oil && !p->pierce && p->age >= 10) for (int j = 0; j < m->nprop_base; j++) { Prop *q = &m->prop[j];      /* props are cover: bolts stop on them */
            if (!q->alive || q->state == 3 || (q->state == 1 && q->owner == p->owner)) continue;
            if (!boxes_overlap(p->x, p->y, p->w / 2, p->h / 2, q->x, q->y, q->w / 2, q->h / 2)) continue;
            sfx(m, SFX_CLASH); { unsigned char pc[3] = { p->r, p->g, p->b }; if (q->hp > 1 && j >= 0) add_mark(m, 0, p->x, p->y, 8.0f, 0, pc, 360, 0, j + 1); }
            if (p->data.p_boom) explode(m, p); else p->alive = 0;
            if (--q->hp <= 0) prop_break(m, j, 0, 0);
            break; }
        if (!p->alive) continue;
        for (int i = 0; i < m->n; i++) {
            Fighter *f = &m->f[i]; if (!f->alive || i == p->owner || p->hit_cd[i] > 0) continue;
            if (boxes_overlap(p->x, p->y, p->w / 2, p->h / 2, f->x, f->y, fighter_hw(f), fighter_hh(f))) {
                if (is_bolt(p) && f->state == ST_SHIELD && attack_is_blade_weapon(f) && f->facing == (p->vx >= 0 ? -1 : 1)) {          /* a saber guard turns the bolt */
                    int perfect = f->shield_age <= BOLT_PARRY_WIN;
                    if (!perfect) { f->shield_hp -= p->data.damage * 0.6f; if (f->shield_hp <= 0) break_shield(f); }
                    deflect_bolt(m, p, i, perfect); break; }
                if (p->data.oil) { f->oil_t = 240; p->alive = 0; break; }                         /* oil blob: no damage, but you are now slick and flammable */
                if (p->data.p_boom) { explode(m, p); break; }
                if (take_hit(m, i, &p->data, p->vx >= 0 ? 1 : -1, p->owner, 0)) {
                    if (p->owner >= 0 && !p->data.blade) sfx(m, SFX_BOLT);                      /* the sizzle of a bolt landing (its own sound, on top of the hit thump) */
                    if (p->pierce) p->hit_cd[i] = 22; else p->alive = 0;
                    if (p->owner < 0) m->stat_hazard_hits++;
                    if (!p->pierce) break;
                }
            }
        }
    }
    for (int k = 0; k < MAX_DEBRIS; k++) {
        Debris *d = &m->debris[k]; if (!d->alive) continue;
        d->vy += 1200 * DT; d->x += d->vx * DT; d->y += d->vy * DT; d->rot += d->spin * DT; if (--d->life <= 0) d->alive = 0;
    }
}

static void hazards(Match *m) {
    switch (stage_hazard_kind(m->stage)) {
    case 1:
        m->hz_timer--;
        if (m->hz_timer == 60) { m->hz_side = ri(m, 2) ? 1 : -1; m->hz_y = ri(m, 2) ? 398.0f : 300.0f; }
        if (m->hz_timer <= 0) {
            spawn_proj(m, -1, &HAZARD_SHOT, m->hz_side == -1 ? -40.0f : 1192.0f, m->hz_y, -m->hz_side * 900.0f, 0.0f, 1);
            sfx(m, SFX_ZAP); m->hz_timer = 200 + ri(m, 120);
        }
        break;
    case 2:
        m->lz_timer++;
        if (m->lz_timer >= 300) { m->lz_timer = 0; m->lz_idx = 1 - m->lz_idx; m->lz_hit = 0; }
        if (m->lz_timer == 225) sfx(m, SFX_ZAP);
        if (m->lz_timer >= 225 && m->lz_timer < 275) {
            float gx = stage_gate_x(m->stage, m->lz_idx);
            for (int i = 0; i < m->n; i++) {
                Fighter *f = &m->f[i];
                if (f->alive && fabsf(f->x - gx) < 16 && f->y > 150 && !(m->lz_hit & (1 << i))) {
                    m->lz_hit |= 1 << i; if (take_hit(m, i, &LASER_HIT, f->x >= gx ? 1 : -1, -1, 0)) m->stat_hazard_hits++;
                }
            }
        }
        break;
    case 3:
        m->lava_y = 522.0f + sinf(m->t * 0.6f) * 117.0f;
        if (--m->lava_tick <= 0) {
            m->lava_tick = 30;
            for (int i = 0; i < m->n; i++) { Fighter *f = &m->f[i]; if (f->alive && f->y + 30 > m->lava_y && f->y < 480) if (take_hit(m, i, &LAVA_HIT, 0, -1, 0)) m->stat_hazard_hits++; }
        }
        break;
    case 4:
        m->hoth_timer++;
        if (m->hoth_timer == 360) m->wind_dir = ri(m, 2) ? 1 : -1;
        if (m->hoth_timer >= 600) m->hoth_timer = 0;
        m->wind_on = m->hoth_timer >= 360;
        if (m->wind_on) for (int i = 0; i < m->n; i++) { Fighter *f = &m->f[i]; if (f->alive && f->state != ST_LEDGE && f->state != ST_GRABBED) f->vx += m->wind_dir * 500.0f * DT; }
        break;
    case 5:
        if (m->cloud_plat >= 0 && m->plat[m->cloud_plat].y >= 520.0f) {
            Plat *pl = &m->plat[m->cloud_plat];
            for (int i = 0; i < m->n; i++) {
                Fighter *f = &m->f[i];
                if (f->alive && f->on_floor && fabsf(f->x - pl->x) < 66 && f->y > 470 && m->t > m->freeze_cd[i]) {
                    m->freeze_cd[i] = m->t + 6.0f;
                    if (take_hit(m, i, &FREEZE_HIT, 0, -1, 1)) { m->stat_freezes++; sfx(m, SFX_ZAP); }
                }
            }
        }
        break;
    }
}

/* ---- connected scenes: every 30 s a scene linked to this arena (same planet or film) fades in and everyone is moved onto it --------------------- */
#define SCENE_PERIOD 1800
#define SCENE_FADE 60
static void scene_swap(Match *m) {
    int nx = NEXT_SCENE[m->stage]; if (nx < 0) return;
    m->stage = nx; stage_setup(m);
    memset(m->proj, 0, sizeof m->proj); memset(m->debris, 0, sizeof m->debris); memset(m->item, 0, sizeof m->item); memset(m->prop, 0, sizeof m->prop);
    props_setup(m);
    m->hz_timer = 240; m->hz_side = 1; m->hz_y = 398; m->lava_y = 640; m->lz_timer = 0; m->lz_idx = 0; m->lz_hit = 0; m->item_timer = 300;
    for (int i = 0; i < m->n; i++) {
        Fighter *f = &m->f[i]; if (!f->alive) continue;
        cancel_attack(f); f->state = ST_NORMAL; f->state_frames = 0; f->hitstun = 0; f->hitstop = 0; f->frozen = 0; f->grab_target = f->grabber = -1; f->grab_choke = 0;
        f->ledge_node = -1; f->floor_plat = -1; f->on_floor = 0; f->held_prop = 0; f->held_item = f->held_item; f->jet = 0; f->oil_t = f->burn_cd = f->ign_t = 0; f->force_fx = 0;
        f->spawn_x = stage_spawn(m, i); f->x = f->spawn_x; f->y = f->spawn_y; f->vx = f->vy = 0; f->jumps_left = 2; f->invuln = 60;
    }
    m->scene_serial++;
}
static void scene_step(Match *m) {
    if (!m->scene_on || m->training || m->over || NEXT_SCENE[m->stage] < 0) { m->fade = 0; return; }
    int ph = m->scene_clock % SCENE_PERIOD;
    if (ph == SCENE_PERIOD - SCENE_FADE - 1) for (int i = 0; i < m->n; i++) if (m->f[i].alive && m->f[i].cine_t > 0) return;     /* wait for a Final Smash to finish */
    m->scene_clock++; ph = m->scene_clock % SCENE_PERIOD;
    if (ph == 0) scene_swap(m);
    int a = 0;
    if (ph >= SCENE_PERIOD - SCENE_FADE) a = (ph - (SCENE_PERIOD - SCENE_FADE)) * 255 / SCENE_FADE; else if (ph < SCENE_FADE) a = 255 - ph * 255 / SCENE_FADE;
    m->fade = a;
    if (ph >= SCENE_PERIOD - 20 || ph < 20) for (int i = 0; i < m->n; i++) if (m->f[i].alive && m->f[i].invuln < 2) m->f[i].invuln = 2;
}

void match_step(Match *m, const Pad human[MAX_F]) {
    m->nsfx = 0; m->nboom = 0; m->nspark = 0; marks_step(m); m->frame++; m->t += DT; if (m->fs_banner_t > 0) m->fs_banner_t--;
    scene_step(m);
    for (int k = 0; k < m->nplat; k++) {
        Plat *p = &m->plat[k]; float nx = p->cx, ny = p->cy;
        if (p->mover) { float s = sinf(m->t * p->speed + p->phase) * p->amp; nx = p->ox + p->axx * s; ny = p->oy + p->axy * s; }
        p->dx = nx - p->x; p->dy = ny - p->y; p->x = nx; p->y = ny;
    }
    if (!m->over) hazards(m);
    for (int i = 0; i < m->n; i++) {
        Fighter *f = &m->f[i]; Pad p = human[i];
        if (f->alive && f->is_cpu) ai_think(m, i, &p);
        f->prev = f->pad; f->pad = p;
    }
    for (int i = 0; i < m->n; i++) fighter_step(m, i);
    rocket_ignite_fighters(m); prop_step(m); proj_step(m); item_step(m);
    if (!m->over && !m->training && match_alive_count(m) <= 1) {
        m->over = 1; m->winner = -1;
        for (int i = 0; i < m->n; i++) if (m->f[i].alive) m->winner = i;
    }
    if (m->over) m->over_timer++;
}

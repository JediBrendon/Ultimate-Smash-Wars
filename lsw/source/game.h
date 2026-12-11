#ifndef GAME_H
#define GAME_H
/* Ultimate Smash Wars - portable match simulation (no platform code in here). 60 updates per second. */
#include "data_gen.h"

#define MAX_F 4
#define MAX_PROJ 96
#define MAX_DEBRIS 8
#define MAX_ITEMS 6
enum { IT_NONE, IT_BACTA, IT_STIM, IT_SHIELD, IT_CRYSTAL, IT_DETONATOR, IT_BLASTER, IT_BAT, IT_MINE, IT_COUNT };
typedef struct { int alive, kind, life, age; float x, y, ty, vy; } Item;     /* ty = where it lands, vy = fall speed: items drop in from above the arena */
#define MAX_PLAT 10
#define MAX_LEDGE 8
#define NUM_STAGES 28
#define DT (1.0f / 60.0f)

enum { PB_LEFT = 1, PB_RIGHT = 2, PB_DOWN = 4, PB_JUMP = 8, PB_ATTACK = 16, PB_SPECIAL = 32, PB_SHIELD = 64, PB_UP = 128, PB_SMASH = 256, PB_FORCE = 512 };
typedef struct { unsigned held; float ax; } Pad;     /* ax = analog move -1..1 */

enum { ST_NORMAL, ST_SHIELD, ST_DODGE, ST_LEDGE, ST_BROKEN, ST_RECHARGE, ST_GRAB_HOLD, ST_GRABBED, ST_COUNTER };

enum { SFX_SWING, SFX_HIT, SFX_BLASTER, SFX_CLASH, SFX_CUT, SFX_SHIELD, SFX_KO, SFX_ZAP, SFX_FLAME, SFX_COUNTER, SFX_COUNT, SFX_VATK = 16, SFX_VHURT, SFX_VKO, SFX_BOLT = 29 };      /* 16.. match SY_V_* in synth.h */

typedef struct {
    int alive, preset, skin, is_cpu, level;       /* level 1..9 for CPUs */
    float x, y, vx, vy;
    float percent; int stocks;
    float weight, run_speed, air_speed, gravity, max_fall, jump_v, force_regen;
    float force, shield_hp, fs_meter;
    int state, state_frames, facing;
    float fuel; int jet, oil_t, burn_cd, ign_t, held_prop, force_cd, force_fx, force_k;     /* held_prop = prop index + 1 (0 none); force_fx/force_k drive the Force ripple (0 push, 1 pull, 2 grab/throw) */                                                       /* jetpack (Boba, Jango, Mando): fuel 0..100, jet = flame state 0 off / 1 idle / 2 thrusting */
    int jumps_left, hitstun, hitstop, invuln, ledge_cd, ledge_side, ledge_node;
    float ledge_x, ledge_y;
    int pummel_cd, air_dodge_used, dodge_air, on_floor, floor_plat;
    int dir_age[3], last_dir, buff_t, buff_kind, recov_used, chain_buf;     /* stick flick ages (side, up, down), power-up timer, once-per-air recovery, buffered combo press */
    float dodge_vx, dodge_vy;
    int grab_target, grabber, grab_choke;
    int saber_cut, cut_flash, fs_flash, frozen, cine_t, cine_target, held_item, item_ammo, item_cd, fs_used, cuts_made;
    const char *fs_name;
    int shield_age, clash_cd, parry_t;      /* frames since the guard went up (a parry needs the first few), clash cooldown, parry flash */
    int has_atk; Attack cur; int cur_idx; int attack_frames; int hit_mask; int hit_active;
    float spawn_x, spawn_y; float anim_t; int hurt_flash;
    Pad pad, prev;
    /* AI state */
    int ai_timer, ai_tgt, ai_pulse, ai_hold, ai_shield_t, ai_fs_stage, ai_recharge, ai_wait;
    unsigned char ai_uses[32]; unsigned char buf_jump, buf_atk, buf_spec;                /* input buffers: a press during the end of a move still counts for a few frames */                    /* how often this CPU has picked each move slot: unused moves get a bonus (variety) */
    unsigned ai_rng;
    /* results-screen stats */
    int kos, deaths, last_attacker, last_attacker_t; float dmg_dealt, dmg_taken;
} Fighter;

typedef struct { int alive, owner; float x, y, vx, vy, w, h; int life; unsigned char r, g, b; Attack data; int pierce;
                 float grav; int age, stuck, hit_cd[MAX_F]; int burn; } Proj;     /* burn: frames an oil puddle has left on fire */
typedef struct { int alive; float x, y, vx, vy, rot, spin; int life; unsigned char r, g, b; } Debris;
#define MAX_PROP 14
/* Props: crates, barrels and stone blocks that rest on the arena. The Force lifts and throws them, a saber cuts them in half, and they stop blaster bolts.
   state 0 resting, 1 held by a Force user, 2 thrown, 3 a chunk of a broken prop. Slots below nprop_base are the arena's own props (they come back after a while). */
typedef struct { int alive, kind, state, owner, hp, timer; float x, y, vx, vy, w, h, rot, spin, homex; } Prop;

typedef struct {
    float cx, cy, w, h; int oneway, mover;
    float ox, oy, axx, axy, amp, speed, phase;
    float x, y, dx, dy;
} Plat;
typedef struct { float x, y; int side, occupant; } Ledge;

#define MAX_MARK 56
#define MAX_SPARK 12
/* Scorch marks: blaster burns and soot, saber burn trails and slash lines. They fade with age, and ride on a moving platform or prop if they hit one. kind 0 blaster scorch, 1 saber trail, 2 explosion soot, 3 saber slash */
typedef struct { int alive, kind, age, life, plat, prop; float x, y, ox, oy, size, rot; unsigned char r, g, b; } Mark;
typedef struct {
    int stage, n, frame, over, over_timer, winner;
    float t;
    Fighter f[MAX_F];
    Proj proj[MAX_PROJ];
    Debris debris[MAX_DEBRIS];
    Prop prop[MAX_PROP]; int nprop_base;
    int ext, scene_on, scene_clock, scene_serial, fade, stage0;     /* ext: extra half-width of a big arena; scenes: the arena changes to a linked scene every so often (fade = black overlay 0..255) */
    Item item[MAX_ITEMS]; int items_level, item_timer, stat_items;
    Plat plat[MAX_PLAT]; int nplat;
    Ledge ledge[MAX_LEDGE]; int nledge;
    float ground_accel;
    unsigned rng;
    /* hazards */
    int hz_timer, hz_side; float hz_y;
    int lz_timer, lz_idx, lz_hit;
    float lava_y; int lava_tick;
    int hoth_timer, wind_on, wind_dir;
    float freeze_cd[MAX_F];
    int cloud_plat;
    /* sound events produced this frame (the front end plays them) */
    unsigned char sfx[24], sfx_pre[24]; signed char sfx_pan[24]; int nsfx;     /* sound events: id, roster id of the source (255 = none), pan -70..70 */
    /* stats for tests */
    int stat_kos, stat_cuts, stat_counters, stat_grabs, stat_throws, stat_stuns, stat_fs, stat_ledge, stat_hazard_hits, stat_freezes, stat_proj;
    int stat_atk_used[NUM_ATTACKS];
    int fs_banner_t, fs_banner_who, fs_banner_idx; int nboom; float boom_x[8], boom_y[8], boom_r[8]; unsigned char boom_c[8][3];      /* explosions this frame (render shows them) */
    Mark mark[MAX_MARK]; int mark_head;
    int nspark; float spark_x[MAX_SPARK], spark_y[MAX_SPARK]; signed char spark_dir[MAX_SPARK]; unsigned char spark_kind[MAX_SPARK];     /* clash / parry / block / deflect sparks this frame (kind 0 block, 1 parry, 2 clash, 3 deflect) */
    int stat_parries, stat_clashes, stat_deflects, stat_marks;
    int stat_selfko, training;     /* training: stocks never run out, match never ends */
} Match;

extern const char *const STAGE_NAMES[NUM_STAGES];
extern const char *const STAGE_BLURB[NUM_STAGES];

void match_init(Match *m, int stage, int nfighters, const int preset[], const int skin[], const int is_cpu[], const int level[], unsigned seed);
void match_step(Match *m, const Pad human[MAX_F]);
int  match_alive_count(const Match *m);
float stage_gate_x(int stage, int idx);   /* laser/lightning gate positions */
int  stage_next_scene(int stage);         /* the linked scene a stage changes into, or -1 */
int  stage_ext(int stage);                /* how much wider than the classic 1152 px world an arena is, per side */
int  stage_hazard_kind(int stage);        /* 0 none, 1 cannon shots, 2 gates, 3 lava, 4 wind, 5 carbon freeze */

/* ai.c */
void ai_think(Match *m, int i, Pad *out);
const char *ai_level_name(int level);

/* helpers shared with render / ui */
float fighter_hw(const Fighter *f);
float fighter_hh(const Fighter *f);
int   attack_is_blade_weapon(const Fighter *f);
int   weapon_type(const Fighter *f);
float fighter_run(const Fighter *f);                          /* run speed including power-up buffs */
int   is_force_user(int preset);                           /* Jedi, Sith and the other Force users: they get Push / Pull / Grab-and-throw on the Y button */
int   fighter_has_jet(const Fighter *f);                 /* Boba Fett, Jango Fett, the Mandalorian, Cad Bane (rocket boots) and R2-D2 (leg rockets) carry a working jetpack: hold jump in the air */
int   skin_count(int preset);                          /* 3 skins for everyone, 4 for Vader (Battle Damaged) */
const char *skin_label(int preset, int skin);          /* skin name, including the 4th skin that data_gen's 3-entry table can't hold */
int   starts_cut(int preset, int skin);                  /* Maul's Cyborg skin begins with a single blade */
void  fighter_blade(const Fighter *f, unsigned char out[3]);   /* blade colour for this fighter's skin */

#endif

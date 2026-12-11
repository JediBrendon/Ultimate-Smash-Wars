/* CPU opponents. Nine difficulty levels (1 = Easy ... 9 = Expert) scale how often the CPU thinks, how often it
 * attacks, defends, recovers and uses its specials / Final Smash, and how often it simply makes a mistake. */
#include <math.h>
#include <stdlib.h>
#include "game.h"

static unsigned arnd(Fighter *f) { unsigned x = f->ai_rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; f->ai_rng = x ? x : 88172645u; return f->ai_rng; }
static float af(Fighter *f) { return (arnd(f) & 0xFFFFFF) / 16777216.0f; }
static int chance(Fighter *f, float p) { return af(f) < p; }
static float lerp_(float a, float b, float t) { return a + (b - a) * t; }

const char *ai_level_name(int l) { return l <= 3 ? "Easy" : (l <= 6 ? "Normal" : (l <= 8 ? "Hard" : "Expert")); }

/* the solid floor piece closest to a point (recovery target) */
static int nearest_solid(const Match *m, float x, float y) {
    int best = -1; float bd = 1e9f;
    for (int k = 0; k < m->nplat; k++) {
        const Plat *p = &m->plat[k]; if (p->oneway) continue;
        float dx = fmaxf(0, fabsf(x - p->x) - p->w / 2), dy = fabsf(y - (p->y - 40));
        float d = dx * 2 + dy; if (d < bd) { bd = d; best = k; }
    }
    return best;
}

static int target_of(Match *m, int i) {
    Fighter *f = &m->f[i]; int best = -1; float bd = 1e9f;
    for (int k = 0; k < m->n; k++) {
        if (k == i || !m->f[k].alive) continue;
        float d = fabsf(m->f[k].x - f->x) + fabsf(m->f[k].y - f->y) * 0.7f + m->f[k].percent * -0.2f;   /* prefers damaged enemies */
        if (d < bd) { bd = d; best = k; }
    }
    return best;
}

static int reach_of(const Attack *a, const Fighter *f) { return (int)(a->offx + a->w / 2 + 10 * PRESETS[f->preset].scale); }

/* ---- move choice: score every move of the kit against where the enemy is right now ---- */
typedef struct { int slot; unsigned bits; float score; } Pick;

static int kit_find(const Preset *P, int kind) {                    /* first special slot with this special_kind, or -1 */
    for (int s = M_NSPEC; s <= M_DSPEC; s++) if (ATTACKS[P->kit[s]].special_kind == kind) return s;
    return -1;
}
static int kit_recovery(const Preset *P, const Fighter *f) {       /* least-used recovery special that is usable right now */
    static const int order[8] = { M_USPEC, M_USPEC2, M_SSPEC, M_SSPEC2, M_NSPEC, M_NSPEC2, M_DSPEC, M_DSPEC2 };
    int best = -1, bu = 1 << 20;
    for (int k = 0; k < 8; k++) {
        const Attack *a = &ATTACKS[P->kit[order[k]]];
        if (!a->recovery || f->force < a->force) continue;
        int u = (int)f->ai_uses[order[k]] * 2 + (k >= 2 ? 3 : 0);       /* prefer rarely used moves, and the straight-up ones when equal */
        if (u < bu) { bu = u; best = order[k]; }
    }
    return best;
}
static unsigned slot_bits(int slot, int toward, int facing_dir) {
    switch (slot) {
    case M_JAB: case M_NAIR: return PB_ATTACK;
    case M_FTILT: case M_DASH: case M_FAIR: return toward | PB_ATTACK;
    case M_BAIR: return (facing_dir > 0 ? PB_LEFT : PB_RIGHT) | PB_ATTACK;
    case M_UTILT: case M_UAIR: return PB_UP | PB_ATTACK;
    case M_DTILT: case M_DAIR: return PB_DOWN | PB_ATTACK;
    case M_FSMASH: return toward | PB_SMASH | PB_ATTACK;
    case M_USMASH: return PB_UP | PB_SMASH | PB_ATTACK;
    case M_DSMASH: return PB_DOWN | PB_SMASH | PB_ATTACK;
    case M_NSPEC: return PB_SPECIAL;
    case M_SSPEC: return toward | PB_SPECIAL;
    case M_USPEC: return PB_UP | PB_SPECIAL;
    case M_DSPEC: return PB_DOWN | PB_SPECIAL;
    case M_NSPEC2: return PB_SMASH | PB_SPECIAL;
    case M_SSPEC2: return toward | PB_SMASH | PB_SPECIAL;
    case M_USPEC2: return PB_UP | PB_SMASH | PB_SPECIAL;
    case M_DSPEC2: return PB_DOWN | PB_SMASH | PB_SPECIAL;
    }
    return PB_ATTACK;
}
/* can this move (probably) connect with enemy e? returns 0 if not, else a 0..1 fit */
static float fits(const Match *m, const Fighter *f, const Fighter *e, const Attack *a, int slot, float dx, float dy, float aim) {
    float adx = fabsf(dx), ehw = 16.0f * PRESETS[e->preset].scale + 4.0f, ehh = 32.0f * PRESETS[e->preset].scale + 4.0f;
    int tw = dx >= 0 ? 1 : -1;
    (void)m;
    if (a->special_kind) return 0;
    if (a->has_proj) {
        if (a->mine) return (f->on_floor && e->on_floor && adx > 110 && adx < 340) ? 0.5f : 0;
        float range = a->p_speed * a->p_life / 60.0f * 0.85f; if (a->p_grav > 0) range = 460.0f;
        if (a->p_angle > 55.0f && a->p_grav <= 0) return (adx < 70 && dy < -30 && dy > -260) ? 0.9f : 0;     /* a near-vertical shot (up-tilt, up-air): only for an enemy overhead */
        if (a->p_angle < -55.0f && a->p_grav <= 0) return (adx < 80 && dy > 30 && dy < 300 && !f->on_floor) ? 0.9f : 0;   /* a near-vertical shot downward: only for an enemy below us in the air */
        if (adx < 70 || adx > range) return 0;
        if (a->p_grav > 0) return fabsf(dy) < 90 && adx > 120 ? 0.8f : 0;
        float ang = a->p_angle * 3.14159265f / 180.0f, want = -tanf(ang) * adx;     /* +angle = up */
        if (a->p_count > 1) aim += adx * 0.25f;
        return fabsf(dy - want) < aim ? 1.0f : 0;
    }
    if (a->nohit || a->w <= 1.0f) return 0;
    if (a->rise != 0) return (adx < 70 && dy < -30 && dy > -170) ? 0.6f : 0;
    float cx = (slot == M_BAIR ? f->facing : tw) * a->offx, cy = a->offy, w = a->w, extra = 0;
    if (a->lunge != 0) { extra = fabsf(a->lunge) * a->active / 60.0f + 20; cx += tw * extra / 2; w += extra; }
    if (a->w >= 100 && a->offx == 0) cx = 0;                                       /* both-sides sweeps */
    if (fabsf(dx - cx) < w / 2 + ehw && fabsf(dy - cy) < a->h / 2 + ehh) return 1.0f;
    return 0;
}
static float move_value(const Fighter *e, const Attack *a) {
    float hits = 1.0f + (a->rehit > 0 ? (float)a->active / a->rehit : 0.0f); if (a->has_proj && a->repeat > 0) hits = (float)a->active / a->repeat + 1;
    if (a->has_proj && a->p_count > 1) hits = a->p_count * 0.7f;
    float dmg = a->damage * hits + (a->stun > 0 ? 7.0f : 0.0f) + (a->grab ? 8.0f : 0.0f);
    float kill = 1.0f + e->percent / 100.0f * (a->scale + a->base / 80.0f) * 0.9f;
    float frames = (float)(a->startup + a->active + a->endlag) + 4.0f;
    return (dmg * kill + 1.0f) / frames * 10.0f;
}

static void decide(Match *m, int i) {
    Fighter *f = &m->f[i]; const Preset *P = &PRESETS[f->preset];
    float t = (f->level - 1) / 8.0f;
    float p_attack = lerp_(0.18f, 0.92f, t), p_def = lerp_(0.0f, 0.75f, t), p_spec = lerp_(0.05f, 0.55f, t);
    float p_mistake = lerp_(0.40f, 0.02f, t), p_recover = lerp_(0.35f, 1.0f, t), aim = lerp_(90, 24, t);
    f->ai_hold = 0; f->ai_pulse = 0;
    f->ai_tgt = target_of(m, i);
    if (f->ai_tgt < 0) return;
    Fighter *e = &m->f[f->ai_tgt];
    float dx = e->x - f->x, dy = e->y - f->y, adx = fabsf(dx); int toward = dx > 0 ? PB_RIGHT : PB_LEFT, away = dx > 0 ? PB_LEFT : PB_RIGHT;

    /* ---- off the stage: recover ---- */
    int sp = nearest_solid(m, f->x, f->y); const Plat *pl = sp >= 0 ? &m->plat[sp] : NULL;
    int offstage = 0;
    if (pl) { float L = pl->x - pl->w / 2, R = pl->x + pl->w / 2, top = pl->y - pl->h / 2; offstage = !f->on_floor && (f->y > top + 30 || f->x < L - 10 || f->x > R + 10) && (f->y > 400 || f->x < L - 5 || f->x > R + 5); }
    if (offstage) {
        int to_stage = (pl->x > f->x) ? PB_RIGHT : PB_LEFT;
        f->ai_hold |= to_stage;
        if (f->state == ST_LEDGE) return;
        if (f->vy > 0 && f->jumps_left > 0 && f->y > pl->y - 80 && chance(f, p_recover)) f->ai_pulse |= PB_JUMP;
        else if (f->jumps_left == 0 && fighter_has_jet(f) && f->fuel > 6 && f->y > pl->y - 70 && !chance(f, 0.04f)) f->ai_hold |= PB_JUMP;     /* jetpack recovery */
        else if (f->jumps_left == 0 && f->y > pl->y - 20) {
            int rs = kit_recovery(P, f);
            if (rs >= 0 && !f->recov_used && chance(f, p_recover)) { f->ai_pulse |= slot_bits(rs, to_stage, f->facing); if (f->ai_uses[rs] < 250) f->ai_uses[rs]++; }
            else if (!f->air_dodge_used && f->y > pl->y + 40 && chance(f, p_recover * 0.4f)) { f->ai_hold |= PB_SHIELD; }
        }
        return;
    }
    if (chance(f, p_mistake)) return;                                   /* idle: a deliberate mistake */

    /* ---- defence ---- */
    int enemy_attacking = e->has_atk && !e->cur.nohit;
    int cs = kit_find(P, SK_COUNTER);
    if (enemy_attacking && adx < 110 && fabsf(dy) < 70 && chance(f, p_def + (cs >= 0 && f->level >= 2 ? 0.22f : 0.0f))) {
        if (cs >= 0 && f->on_floor && f->force >= 20 && chance(f, 0.6f)) { f->ai_pulse |= slot_bits(cs, toward, f->facing); return; }
        f->ai_shield_t = 14 + (int)(af(f) * 12); f->ai_hold |= PB_SHIELD;
        if (f->level >= 6 && chance(f, 0.4f)) f->ai_wait = -1;          /* roll away once shielding */
        return;
    }
    /* incoming shots: hop over turbolaser lanes; reflect or sidestep other projectiles */
    if (f->level >= 4)
        for (int k = 0; k < MAX_PROJ; k++) {
            const Proj *p = &m->proj[k];
            if (!p->alive || p->stuck || fabsf(p->y - f->y) > 40 || fabsf(p->x - f->x) > 230 || ((p->vx > 0) != (p->x < f->x))) continue;
            if (p->owner < 0 && f->on_floor) { f->ai_pulse |= PB_JUMP; return; }
            if (p->owner >= 0 && p->owner != i && chance(f, p_def * 0.7f)) {
                for (int s = M_NSPEC; s <= M_DSPEC; s++) if (ATTACKS[P->kit[s]].reflect && f->force >= ATTACKS[P->kit[s]].force) { f->ai_pulse |= slot_bits(s, p->x > f->x ? PB_RIGHT : PB_LEFT, f->facing); return; }
                if (attack_is_blade_weapon(f) && f->on_floor && !f->has_atk && fabsf(p->x - f->x) < 120 && chance(f, 0.3f + 0.07f * f->level)) {      /* saber users raise the guard to deflect the bolt */
                    f->facing = p->vx > 0 ? -1 : 1; f->ai_shield_t = 10 + (int)(af(f) * 8); f->ai_hold |= PB_SHIELD; return; }
                if (f->on_floor && chance(f, 0.5f)) { f->ai_pulse |= PB_JUMP; return; }
            }
        }

    /* ---- recharge when safe and low ---- */
    int rcs = kit_find(P, SK_RECHARGE);
    if (rcs >= 0 && f->on_floor && f->force < 62 && adx > 180 && f->ai_recharge == 0) { f->ai_recharge = 1; f->ai_pulse |= slot_bits(rcs, toward, f->facing); return; }

    /* ---- items: use what we hold, walk to what we can see ---- */
    if (f->level >= 2 && m->items_level > 0) {
        if (f->held_item) {
            int use = 0;
            switch (f->held_item) {
            case IT_DETONATOR: use = adx > 110 && adx < 430; break;
            case IT_BLASTER: use = fabsf(dy) < 80 && adx < 650 && adx > 90; break;
            case IT_BAT: use = adx < 100 && fabsf(dy) < 70; break;
            case IT_MINE: use = adx < 280; break;
            }
            if (use && chance(f, 0.55f + t * 0.4f)) { f->ai_pulse |= PB_ATTACK | toward; f->ai_hold |= toward; return; }
        } else if (adx > 140) {
            float best = 1e9f; const Item *bi = NULL;
            for (int k = 0; k < MAX_ITEMS; k++) { const Item *it = &m->item[k]; if (!it->alive || it->y < it->ty - 0.5f) continue; float d = fabsf(it->x - f->x); if (d < best && fabsf(it->y - f->y) < 260) { best = d; bi = it; } }
            if (bi && best < 420 && chance(f, 0.35f + t * 0.4f)) { f->ai_hold |= (bi->x > f->x) ? PB_RIGHT : PB_LEFT; if (bi->y < f->y - 70 && f->on_floor) f->ai_pulse |= PB_JUMP; return; }
        }
    }
    /* ---- positioning ---- */
    int ranged = ATTACKS[P->kit[M_NSPEC]].has_proj && ATTACKS[P->kit[M_NSPEC]].p_speed >= 600 && !ATTACKS[P->kit[M_NSPEC]].mine && ATTACKS[P->kit[M_NSPEC]].p_grav == 0;
    float melee_reach = (float)reach_of(&ATTACKS[P->kit[f->on_floor ? M_FTILT : M_FAIR]], f);
    if (ATTACKS[P->kit[M_FTILT]].has_proj) melee_reach = (float)reach_of(&ATTACKS[P->kit[M_JAB]], f) + 30;
    float want = ranged ? 190.0f + af(f) * 120.0f : melee_reach * 0.8f;
    int under = f->level >= 2 && dy < -45 && dy > -190 && adx < 140;       /* enemy overhead: get right under it so up-tilts, up-smashes and up-airs can connect */
    int over = f->level >= 3 && !f->on_floor && dy > 40 && dy < 200 && adx < 140;   /* we are above it: line up for a down-air */
    if (under || over) want = 6.0f + 6.0f * af(f);
    int running = f->on_floor && f->level >= 3 && fabsf(f->vx) >= fighter_run(f) * 0.85f && f->dir_age[0] >= 14 && adx > 40 && adx < 260;   /* already at a run: carry on into a dash attack */
    if (adx > want + (under || over ? 8.0f : 20.0f) || (running && chance(f, 0.55f))) f->ai_hold |= toward;
    else if ((under || over) && adx < want - 10) f->ai_hold |= away;
    else if (ranged && adx < want - 80) f->ai_hold |= away;
    if (dy < -45 && f->on_floor && adx < 60 && f->level >= 3 && chance(f, 0.16f)) f->ai_pulse |= PB_JUMP;       /* hop up into an up-air */
    else if (dy < -70 && f->on_floor && chance(f, 0.5f)) f->ai_pulse |= PB_JUMP;
    else if (dy < -90 && !f->on_floor && f->jumps_left > 0 && f->vy > -50 && chance(f, p_recover * 0.5f)) f->ai_pulse |= PB_JUMP;
    /* don't walk off the edge on purpose */
    if (f->on_floor && f->floor_plat >= 0 && f->level >= 3) {
        const Plat *fp = &m->plat[f->floor_plat]; float L = fp->x - fp->w / 2, R = fp->x + fp->w / 2;
        if ((f->ai_hold & PB_LEFT) && f->x < L + 22 && e->y > f->y - 20) f->ai_hold &= ~PB_LEFT;
        if ((f->ai_hold & PB_RIGHT) && f->x > R - 22 && e->y > f->y - 20) f->ai_hold &= ~PB_RIGHT;
    }

    /* ---- offence ---- */
    if (e->state == ST_SHIELD && adx < 55 && f->on_floor && chance(f, p_attack * 0.6f)) { f->ai_hold |= PB_SHIELD; f->ai_wait = 1; return; }   /* grab */
    if (f->fs_meter >= 100.0f && adx < 420 && f->level >= 2) { f->ai_fs_stage = 1; return; }
    if (!chance(f, p_attack)) return;
    static const unsigned char GROUND[] = { M_JAB, M_FTILT, M_UTILT, M_DTILT, M_FSMASH, M_USMASH, M_DSMASH, M_DASH, M_NSPEC, M_SSPEC, M_USPEC, M_DSPEC, M_NSPEC2, M_SSPEC2, M_USPEC2, M_DSPEC2 };
    static const unsigned char AIR[] = { M_NAIR, M_FAIR, M_BAIR, M_UAIR, M_DAIR, M_NSPEC, M_SSPEC, M_USPEC, M_DSPEC, M_NSPEC2, M_SSPEC2, M_USPEC2, M_DSPEC2 };
    const unsigned char *list = f->on_floor ? GROUND : AIR; int n = f->on_floor ? (int)sizeof GROUND : (int)sizeof AIR;
    Pick best = { -1, 0, 0 }; float noise = lerp_(1.0f, 0.15f, t);
    for (int k = 0; k < n; k++) {
        int slot = list[k]; const Attack *a = &ATTACKS[P->kit[slot]];
        if (slot >= M_NSPEC && !chance(f, 0.45f + p_spec)) continue;       /* specials are used less eagerly on low levels */
        if (slot >= M_NSPEC2 && (f->level < 2 || !chance(f, 0.65f))) continue;   /* alt specials: only from level 3, and less often */
        if (a->force > f->force + 0.01f) continue;
        if (a->recovery && !f->on_floor && f->recov_used) continue;
        float fit = 0;
        if (slot == M_DASH && !(fabsf(f->vx) >= fighter_run(f) * 0.8f && f->dir_age[0] >= 14)) continue;
        if (slot == M_FSMASH || slot == M_USMASH || slot == M_DSMASH) { if (f->level < 3) continue; }
        if (a->nohit && !a->special_kind) {                                 /* buffs, heals, drains, gambles */
            if (a->buff_kind && f->buff_t <= 0 && adx < 520 && chance(f, 0.5f)) fit = 0.7f;
            else if (a->heal > 0 && f->percent > 30 && adx > 160) fit = 0.7f;
            else if (a->drain > 0 && adx < a->drain && e->force > 25) fit = 0.8f;
            else if (a->gamble && adx > 220 && chance(f, 0.3f)) fit = 0.5f;
            if (fit > 0) { float sc = fit * lerp_(3.5f, 5.5f, af(f)); if (sc > best.score) { best.slot = slot; best.score = sc; best.bits = slot_bits(slot, toward, f->facing); } }
            continue;
        }
        fit = fits(m, f, e, a, slot, dx, dy, aim);
        if (fit <= 0) continue;
        float sc = fit * move_value(e, a) * (1.0f + (af(f) - 0.5f) * noise * 1.6f);
        sc *= 1.0f + 1.6f / (1.0f + (float)f->ai_uses[slot]);                  /* variety: a move this CPU has hardly used yet is worth more */
        if (slot >= M_FSMASH && slot <= M_DSMASH) sc *= 0.8f;                 /* smashes are risky */
        if (sc > best.score) { best.slot = slot; best.score = sc; best.bits = slot_bits(slot, toward, f->facing); }
    }
    if (best.slot >= 0) {
        if (best.slot < 32 && f->ai_uses[best.slot] < 250) f->ai_uses[best.slot]++;
        if (best.slot == M_BAIR) {}                                         /* turns around by pressing away from facing */
        else if (best.bits & (PB_LEFT | PB_RIGHT)) f->ai_hold |= toward;
        f->ai_pulse |= best.bits;
    }
}

void ai_think(Match *m, int i, Pad *out) {
    Fighter *f = &m->f[i];
    out->held = 0; out->ax = 0;
    if (f->level <= 0) return;                         /* level 0 = training dummy: stands still */
    if (f->ai_timer <= 0) { decide(m, i); f->ai_timer = 28 - (int)((f->level - 1) * 3.0f); if (f->ai_timer < 4) f->ai_timer = 4; }
    f->ai_timer--;
    if (f->has_atk && f->cur.chain && f->level >= 2 && f->ai_tgt >= 0 && chance(f, 0.18f)) {            /* keep a jab chain going while the enemy is still in front of us */
        const Fighter *e = &m->f[f->ai_tgt]; if (fabsf(e->x - f->x) < 110.0f && fabsf(e->y - f->y) < 80.0f) f->ai_pulse |= PB_ATTACK; }
    unsigned h = f->ai_hold, pulse = f->ai_pulse; f->ai_pulse = 0;
    /* shield timer */
    if (f->ai_shield_t > 0) { f->ai_shield_t--; h |= PB_SHIELD; if (f->ai_shield_t == 0 && f->state == ST_SHIELD) f->ai_hold &= ~PB_SHIELD; }
    if (f->state == ST_SHIELD && f->ai_wait == -1) { pulse |= (f->ai_tgt >= 0 && m->f[f->ai_tgt].x > f->x) ? PB_LEFT : PB_RIGHT; f->ai_wait = 0; }
    if (f->state == ST_SHIELD && f->ai_wait == 1) { pulse |= PB_ATTACK; f->ai_wait = 0; }
    /* Final Smash: shield, then special */
    if (f->ai_fs_stage == 1) {
        if (f->fs_meter < 100.0f) f->ai_fs_stage = 0;
        else if (f->state == ST_SHIELD) { pulse |= PB_SPECIAL; f->ai_fs_stage = 0; }
        else h |= PB_SHIELD;
    }
    /* recharge: keep special held until topped up */
    if (f->ai_recharge) {
        if (f->state == ST_RECHARGE && f->force < 75) h |= PB_SPECIAL;
        else if (f->state != ST_RECHARGE && f->state != ST_NORMAL) f->ai_recharge = 0;
        else if (f->force >= 75 || (f->state == ST_NORMAL && f->ai_timer < 20)) f->ai_recharge = 0;
    }
    /* holding someone: throw toward the nearer blast zone */
    if (f->state == ST_GRAB_HOLD && f->state_frames < 120 && f->state_frames > 1 && (f->state_frames % 10 == 0 || f->state_frames < 100)) {
        if (f->state_frames < 100 - (int)(af(f) * 50)) pulse |= (f->x < 576) ? PB_LEFT : PB_RIGHT;
        else if (f->state_frames % 20 == 0) pulse |= PB_ATTACK;
    }
    /* grabbed: struggle */
    if (f->state == ST_GRABBED && chance(f, 0.25f + f->level * 0.07f)) pulse |= (arnd(f) & 1) ? PB_ATTACK : PB_JUMP;
    /* hanging on a ledge: climb after a short wait */
    if (f->state == ST_LEDGE && f->state_frames < 200 && chance(f, 0.05f + f->level * 0.01f)) pulse |= (arnd(f) & 1) ? PB_JUMP : (f->ledge_side < 0 ? PB_RIGHT : PB_LEFT);
    /* Force users: shove enemies who crowd them, grab a prop and throw it, drag distant enemies in */
    if (is_force_user(f->preset) && f->level >= 5 && f->state == ST_NORMAL && !f->has_atk && f->force_cd == 0 && f->hitstun == 0 && f->ai_tgt >= 0) {
        const Fighter *e = &m->f[f->ai_tgt]; float dx = e->x - f->x, dy = e->y - f->y; int ahead = dx * f->facing > 0;
        if (f->held_prop) { if (ahead && fabsf(dx) < 520 && fabsf(dy) < 160 && chance(f, 0.08f + f->level * 0.02f)) pulse |= PB_FORCE; }
        else if (f->force >= 30) {
            int near_prop = 0; for (int j = 0; j < m->nprop_base; j++) { const Prop *p = &m->prop[j]; if (p->alive && p->state == 0 && fabsf(p->x - f->x) < 260 && fabsf(p->y - f->y) < 200) near_prop = 1; }
            if (near_prop && fabsf(dx) < 700 && chance(f, 0.004f + f->level * 0.0015f)) pulse |= PB_FORCE | PB_UP;
            else if (ahead && fabsf(dx) < 150 && fabsf(dy) < 90 && chance(f, 0.014f + f->level * 0.002f)) pulse |= PB_FORCE;
            else if (fabsf(dx) > 220 && fabsf(dx) < 320 && fabsf(dy) < 120 && f->force >= 50 && chance(f, 0.003f)) pulse |= PB_FORCE | PB_DOWN;
        }
    }
    out->held = h | pulse;
    out->ax = (out->held & PB_RIGHT ? 1.0f : 0.0f) - (out->held & PB_LEFT ? 1.0f : 0.0f);
}

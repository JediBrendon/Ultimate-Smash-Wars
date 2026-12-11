/* Battle renderer: camera, stage drawing, fighter sprites, effects and the in-battle HUD. */
#include "app.h"
#include "model.h"
#include "synth.h"

#define MAXP 340
typedef struct { float x, y, vx, vy; int life, max; u32 col; int kind; float size; } Part;     /* kind 0 spark(line) 1 square 2 ring 3 glow 4 smoke 5 star flash */
static Part parts[MAXP];
static int cam_wide; void render_set_camera(int wide) { cam_wide = wide; }
static int g_light_full = 1;                                   /* Options -> Lighting: also switches the surface textures and screen effects */
#define MODEL_VIS 1.16f   /* fighters are drawn 16% larger than their hitboxes on screen, to make room for model detail */
static int last_scene = 0; static float cam_x = 576, cam_y = 380, zoom = 0.45f; static int shake_t, shx, shy;
static Pose cur_pose[MAX_F]; static int g_frame;
/* ---- lifelike motion: joint angles follow the pose table through a spring-damper (small overshoot and follow-through, like captured animation) ---- */
#define NPJ 14
static float pose_f[MAX_F][NPJ], pose_v[MAX_F][NPJ], stride_ph[MAX_F];
static void pose_to_floats(const Pose *p, float *o) {
    o[0] = p->lean; o[1] = p->htilt; o[2] = p->hx; o[3] = p->hy; o[4] = p->wang; o[5] = p->wind; o[6] = p->armF[0]; o[7] = p->armF[1]; o[8] = p->armB[0]; o[9] = p->armB[1];
    o[10] = p->legF[0]; o[11] = p->legF[1]; o[12] = p->legB[0]; o[13] = p->legB[1];
}
static void floats_to_pose(const float *o, Pose *p, const Pose *t) {
    p->lean = o[0]; p->htilt = o[1]; p->hx = o[2]; p->hy = o[3]; p->wang = o[4]; p->wind = o[5]; p->armF[0] = (short)lroundf(o[6]); p->armF[1] = (short)lroundf(o[7]); p->armB[0] = (short)lroundf(o[8]); p->armB[1] = (short)lroundf(o[9]);
    p->legF[0] = (short)lroundf(o[10]); p->legF[1] = (short)lroundf(o[11]); p->legB[0] = (short)lroundf(o[12]); p->legB[1] = (short)lroundf(o[13]); p->hasw = t->hasw; p->whand = t->whand;
}
static void pose_spring(int i, const Pose *t, float K, float D) {
    float tv[NPJ]; pose_to_floats(t, tv);
    for (int k = 0; k < NPJ; k++) { pose_v[i][k] = (pose_v[i][k] + (tv[k] - pose_f[i][k]) * K) * D; pose_f[i][k] += pose_v[i][k]; }
}
static int step_mat(int st);
static float prev_x[MAX_F], prev_y[MAX_F], prev_vx[MAX_F], prev_vy[MAX_F], acc_x[MAX_F], land_t[MAX_F];
static int prev_hurt[MAX_F], prev_deaths[MAX_F], prev_fs[MAX_F], prev_cut[MAX_F], prev_floor[MAX_F], prev_over;
static unsigned rs = 12345;
static float frnd(void) { rs = rs * 1664525u + 1013904223u; return ((rs >> 8) & 0xFFFF) / 32768.0f - 1.0f; }   /* -1..1 */

#define SX(wx) ((int)lroundf(((wx) - cam_x) * zoom + TOP_W / 2 + shx))
#define SY(wy) ((int)lroundf(((wy) - cam_y) * zoom + TOP_H / 2 + shy))
#define SL(l)  ((int)lroundf((l) * zoom))
static int slm(float l) { int v = SL(l); return v < 1 ? 1 : v; }

static void spawn(float x, float y, float vx, float vy, int life, u32 col, int kind, float size) {
    for (int i = 0; i < MAXP; i++) if (parts[i].life <= 0) { parts[i] = (Part){ x, y, vx, vy, life, life, col, kind, size }; return; }
}
static void burst(float x, float y, int n, float speed, u32 col, float dirx, float diry, float spread) {
    float base = (dirx == 0 && diry == 0) ? 0 : atan2f(diry, dirx);
    for (int i = 0; i < n; i++) {
        float a = (dirx == 0 && diry == 0) ? frnd() * 3.14159f : base + frnd() * spread, s = speed * (0.4f + 0.6f * (frnd() * 0.5f + 0.5f));
        spawn(x, y, cosf(a) * s, sinf(a) * s, 14 + (int)(8 * (frnd() * 0.5f + 0.5f)), col, 0, 1);
    }
}

void render_frame_xy(int preset, int skin, int frame, int x, int foot_y, int px, int flip, u32 tint) {
    model_draw_frame(preset, skin, starts_cut(preset, skin) ? 2 : 0, frame, x, foot_y, px / 64.0f, flip, tint, g_frame);
}

void render_begin(Match *m) {
    last_scene = m->scene_serial; memset(parts, 0, sizeof parts); shake_t = 0; cam_x = 576; cam_y = 380; zoom = 0.45f; prev_over = 0;
    for (int i = 0; i < m->n; i++) {
        Fighter *f = &m->f[i];
        cur_pose[i] = *model_pose(f->preset, FR_IDLE0); pose_to_floats(&cur_pose[i], pose_f[i]); memset(pose_v[i], 0, sizeof pose_v[i]); stride_ph[i] = 0;
        prev_x[i] = f->x; prev_y[i] = f->y; prev_hurt[i] = 0; prev_deaths[i] = 0; prev_fs[i] = 0; prev_cut[i] = 0; prev_floor[i] = 1;
    }
}
void render_end(void) { }

/* ---- which animation frame a fighter is showing ---- */
int render_frame_for(const Match *m, int i) {
    const Fighter *f = &m->f[i]; int t = (int)f->anim_t;
    if (m->over && m->winner == i) return FR_VICTORY;
    if (f->frozen || f->hitstun > 0) return FR_HURT;
    switch (f->state) {
    case ST_SHIELD: return FR_SHIELD; case ST_DODGE: return FR_DODGE; case ST_LEDGE: return FR_LEDGE; case ST_BROKEN: return FR_HURT;
    case ST_RECHARGE: return FR_RECHARGE; case ST_GRAB_HOLD: return FR_GRAB; case ST_GRABBED: return FR_HURT; case ST_COUNTER: return FR_COUNTER;
    }
    if (f->has_atk) {
        const Attack *a = &f->cur; int tt = f->attack_frames;
        int phase = tt < a->startup ? 0 : (tt < a->startup + a->active ? 1 : 2);
        if (a->grab) return phase == 2 ? FR_RECOVER : FR_GRAB;
        switch (a->pose) {                                               /* per-move poses (windup, active, recovery) */
        case PO_UP:     return phase == 0 ? FR_WINDUPU : (phase == 1 ? FR_STRIKEU : FR_RECOVER);
        case PO_DOWN:   return phase == 0 ? FR_WINDUPD : (phase == 1 ? FR_STRIKED : FR_RECOVER);
        case PO_SMASH:  return phase == 0 ? FR_SMASHW : (phase == 1 ? FR_SMASHS : FR_RECOVER);
        case PO_USMASH: return phase == 0 ? FR_USMASHW : (phase == 1 ? FR_USMASHS : FR_RECOVER);
        case PO_DSMASH: return phase == 0 ? FR_WINDUPD : (phase == 1 ? FR_DSMASHS : FR_RECOVER);
        case PO_STAB:   return phase == 0 ? FR_WINDUP : (phase == 1 ? FR_STAB : FR_RECOVER);
        case PO_KICK:   return phase == 0 ? FR_CROUCH : (phase == 1 ? FR_KICK : FR_RECOVER);
        case PO_SHOOT:  return phase == 2 ? FR_RECOVER : FR_SHOOT;
        case PO_SHOOTU: return phase == 2 ? FR_RECOVER : FR_SHOOTU;
        case PO_SHOOTD: return phase == 2 ? FR_RECOVER : FR_SHOOTD;
        case PO_AIRF:   return phase == 0 ? FR_AERIAL : FR_AIRF;
        case PO_AIRB:   return phase == 0 ? FR_AERIAL : FR_AIRB;
        case PO_AIRU:   return phase == 0 ? FR_AERIAL : FR_AIRU;
        case PO_AIRD:   return phase == 0 ? FR_AERIAL : FR_AIRD;
        case PO_RISE:   return FR_RISE;
        case PO_DASH:   return phase == 0 ? FR_WINDUP : (phase == 1 ? FR_DASHA : FR_RECOVER);
        case PO_THROW:  return phase == 2 ? FR_RECOVER : FR_THROW;
        default: break; }
        if (a->spin) return phase == 0 ? FR_WINDUP : (phase == 1 ? ((tt / 4) % 2 ? FR_SPINB : FR_SPINA) : FR_RECOVER);
        if (a->lunge != 0.0f && phase == 1) return FR_LUNGE;
        if (a->has_proj || a->fx == FX_LIGHTNING || a->fx == FX_ZAP || a->nohit || (a->force > 0 && !attack_is_blade_weapon(f) && phase < 2)) return phase == 2 ? FR_RECOVER : FR_CAST;
        if (phase == 0) return FR_WINDUP;
        if (phase == 1) return !f->on_floor ? FR_AERIAL : FR_STRIKE;
        return FR_RECOVER;
    }
    if (!f->on_floor) return f->vy < 0 ? FR_JUMP : FR_FALL;
    if ((f->pad.held & PB_DOWN) && fabsf(f->vx) < 30.0f) return FR_CROUCH;
    if (fabsf(f->vx) > 30.0f) return FR_RUN0 + (t / 5) % 4;
    return (t / 30) % 2 ? FR_IDLE1 : FR_IDLE0;
}

/* ---- effects + camera, advanced once per match tick ---- */
void render_update(Match *m, int shake_on) {
    for (int sp = 0; sp < m->nspark && sp < MAX_SPARK; sp++) {                                       /* saber guard events: block, parry, clash, deflect */
        float x = m->spark_x[sp], y = m->spark_y[sp]; int kd = m->spark_kind[sp], dr = m->spark_dir[sp] ? m->spark_dir[sp] : 1; u32 c = kd == 0 ? RGB(150, 220, 255) : (kd == 1 ? RGB(255, 240, 160) : (kd == 2 ? RGB(255, 190, 120) : RGB(190, 255, 190)));
        spawn(x, y, 0, 0, 7, WHITE, 5, kd == 1 ? 34.0f : 26.0f); spawn(x, y, 0, 0, 12, c, 3, kd == 2 ? 36.0f : 28.0f);
        burst(x, y, kd == 0 ? 8 : 18, kd == 0 ? 170 : 300, c, -dr, -0.35f, 1.9f); burst(x, y, 6, 220, WHITE, dr, -0.4f, 1.3f);
        if (shake_on && kd != 0 && shake_t < 3) shake_t = 3;
    }
    for (int b = 0; b < m->nboom && b < 8; b++) {
        u32 bc = RGB(m->boom_c[b][0], m->boom_c[b][1], m->boom_c[b][2]);
        spawn(m->boom_x[b], m->boom_y[b], 0, 0, 16, bc, 2, m->boom_r[b] * 1.6f); spawn(m->boom_x[b], m->boom_y[b], 0, 0, 8, WHITE, 2, m->boom_r[b] * 0.8f);
        burst(m->boom_x[b], m->boom_y[b], 14, 120 + m->boom_r[b] * 4, bc, 0, 0, 3.14f);
        if (shake_on && m->boom_r[b] >= 60 && shake_t < 6) shake_t = 6;
    }
    float minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f; int any = 0;
    for (int i = 0; i < m->n; i++) {
        Fighter *f = &m->f[i];
        if (f->alive) { any = 1; if (f->x < minx) minx = f->x; if (f->x > maxx) maxx = f->x; if (f->y < miny) miny = f->y; if (f->y > maxy) maxy = f->y; }
        /* hit sparks */
        if (f->hurt_flash > prev_hurt[i] && f->alive) {
            float sp = 150 + f->hitstop * 30, dx = f->vx, dy = f->vy; if (fabsf(dx) + fabsf(dy) < 1) { dx = 1; dy = 0; }
            burst(f->x, f->y, 8 + f->hitstop, sp, RGB(255, 240, 160), dx, dy, 0.8f); burst(f->x, f->y, 4 + f->hitstop / 2, sp * 0.6f, RGB(255, 150, 60), dx, dy, 1.2f);
            spawn(f->x, f->y, 0, 0, 7, RGB(255, 255, 255), 5, 22 + f->hitstop * 4); spawn(f->x, f->y, 0, 0, 10, RGB(255, 230, 150), 3, 18 + f->hitstop * 3);
            spawn(f->x, f->y, 0, 0, 10, RGB(255, 255, 255), 2, 10 + f->hitstop * 3);
            if (f->hitstop >= 5) for (int k = 0; k < 3; k++) spawn(f->x + frnd() * 8, f->y + frnd() * 8, frnd() * 40, -30, 22, RGBA(200, 200, 210, 180), 4, 14);
            if (shake_on && f->hitstop >= 6) shake_t = shake_t > 5 ? shake_t : 5;
        }
        if (f->preset == 30 && f->ign_t > 0 && f->jet > 0 && f->alive) {                      /* R2 over burning oil: flames and embers pour from both rockets */
            for (int sd = -1; sd <= 1; sd += 2) { float nx = f->x + sd * 15.0f, ny = f->y + 24.0f;
                spawn(nx + frnd() * 3, ny, frnd() * 30, 150 + 60 * frnd(), 14, RGB(255, 170, 50), 2, 7 + 3 * frnd());
                spawn(nx, ny, frnd() * 20, 190, 9, RGB(170, 205, 255), 2, 5); }
            if (f->ign_t > 80 && shake_on && shake_t < 4) shake_t = 4;
            if (m->frame % 3 == 0) burst(f->x, f->y + 60, 2, 140, RGB(255, 190, 70), 0, -1, 1.2f);
        }
        if (f->deaths > prev_deaths[i]) {                                  /* KO: burst where they left the arena */
            float ex = prev_x[i], ey = prev_y[i]; float sxp = (ex - cam_x) * zoom + TOP_W / 2, syp = (ey - cam_y) * zoom + TOP_H / 2;
            if (sxp < 6) ex = cam_x + (6 - TOP_W / 2) / zoom; if (sxp > TOP_W - 6) ex = cam_x + (TOP_W - 6 - TOP_W / 2) / zoom;
            if (syp < 6) ey = cam_y + (6 - TOP_H / 2) / zoom; if (syp > TOP_H - 40) ey = cam_y + (TOP_H - 40 - TOP_H / 2) / zoom;
            burst(ex, ey, 40, 520, PCOL[i], 0, 0, 3.14f); burst(ex, ey, 20, 320, RGB(255, 255, 255), 0, 0, 3.14f);
            spawn(ex, ey, 0, 0, 22, PCOL[i], 2, 70); if (shake_on) shake_t = 16;
        }
        if (f->fs_flash > prev_fs[i] && f->fs_flash >= 119) { spawn(f->x, f->y, 0, 0, 30, GOLD, 2, 160); burst(f->x, f->y, 30, 400, GOLD, 0, 0, 3.14f); if (shake_on) shake_t = 12; }
        if (f->cut_flash > prev_cut[i] && f->cut_flash >= 89) { burst(f->x, f->y - 10, 30, 450, RGB(255, 255, 255), 0, 0, 3.14f); if (shake_on) shake_t = 10; }
        if (f->on_floor && !prev_floor[i] && f->alive) { float imp = fminf(fabsf(prev_vy[i]) / 700.0f, 1.0f); land_t[i] = 3.0f + 5.0f * imp; for (int k = 0; k < 3 + (int)(4 * imp); k++) spawn(f->x + frnd() * 12, f->y + fighter_hh(f), frnd() * (60 + 90 * imp), -8 - 16 * (frnd() * .5f + .5f), 20, RGBA(220, 214, 200, 200), 4, 9 + 7 * imp); if (imp > 0.55f) spawn(f->x, f->y + fighter_hh(f), 0, 0, 12, RGBA(230, 225, 210, 150), 2, 30 + 30 * imp); }
        if (f->on_floor && !prev_floor[i] && f->alive) synth_sfx_who(SY_STEP0 + step_mat(m->stage), -1, (int)((f->x - 576.0f) / 576.0f * 70.0f), 45 + (int)(70.0f * fminf(fabsf(prev_vy[i]) / 700.0f, 1.0f)));
        if (f->on_floor && f->alive && fabsf(f->vx) > 230.0f && (m->frame % 11) == 0) synth_sfx_who(SY_STEP0 + step_mat(m->stage), -1, (int)((f->x - 576.0f) / 576.0f * 70.0f), 26);
        if (land_t[i] > 0) land_t[i] -= 1.0f;
        if (!f->on_floor && prev_floor[i] && f->alive && f->vy < -100) for (int k = 0; k < 3; k++) spawn(f->x + frnd() * 8, f->y + fighter_hh(f), frnd() * 50, -4, 16, RGBA(220, 214, 200, 170), 4, 8);
        if (f->on_floor && f->alive && fabsf(f->vx) > 230.0f && (m->frame % 5) == 0) spawn(f->x - f->facing * 10 + frnd() * 4, f->y + fighter_hh(f) - 1, -f->vx * 0.12f, -10, 16, RGBA(220, 214, 200, 130), 4, 7);
        if (f->on_floor && fabsf(f->vx) > 30.0f) stride_ph[i] += fabsf(f->vx) * 0.0105f;          /* stride phase follows distance travelled, so the legs never skate */
        acc_x[i] = acc_x[i] * 0.7f + (f->vx - prev_vx[i]) * 0.3f; prev_vx[i] = f->vx; prev_vy[i] = f->vy;
        if (f->state == ST_RECHARGE && (m->frame % 3) == 0) spawn(f->x + frnd() * 14, f->y + fighter_hh(f) - 4, 0, -90, 20, RGB(120, 170, 255), 1, 2);
        if (f->has_atk && f->hit_active && f->cur.fx == FX_FLAME) {
            for (int k = 0; k < 2; k++) spawn(f->x + f->facing * 24, f->y - 2, f->facing * (220 + 120 * frnd()), frnd() * 50, 14, (k ? RGB(255, 200, 60) : RGB(255, 100, 30)), 1, 3 + (int)(2 * (frnd() * .5f + .5f)));
        }
        prev_hurt[i] = f->hurt_flash; prev_deaths[i] = f->deaths; prev_fs[i] = f->fs_flash; prev_cut[i] = f->cut_flash; prev_floor[i] = f->on_floor; prev_x[i] = f->x; prev_y[i] = f->y;
    }
    /* camera */
    float tz, tx, ty;
    if (!any) { tx = 576; ty = 380; tz = 0.42f; }
    else if (!cam_wide) {                                   /* tracking camera: close on the player, pulled back only as far as needed to keep the others in view */
        int fi = -1; for (int i = 0; i < m->n; i++) if (m->f[i].alive && !m->f[i].is_cpu) { fi = i; break; }
        if (fi < 0) for (int i = 0; i < m->n; i++) if (m->f[i].alive) { fi = i; break; }
        float fx = m->f[fi].x, fy = m->f[fi].y, cx = (minx + maxx) * 0.5f, cy = (miny + maxy) * 0.5f;
        tx = fx * 0.6f + cx * 0.4f; ty = fy * 0.6f + cy * 0.4f;
        float dxm = 1.0f, dym = 1.0f;
        for (int i = 0; i < m->n; i++) if (m->f[i].alive) { float ax = fabsf(m->f[i].x - tx), ay = fabsf(m->f[i].y - ty); if (ax > dxm) dxm = ax; if (ay > dym) dym = ay; }
        float z1 = (TOP_W * 0.5f - 62.0f) / dxm, z2 = (TOP_H * 0.5f - 74.0f) / dym; tz = z1 < z2 ? z1 : z2;
        if (tz > 1.25f) tz = 1.25f; if (tz < 0.40f) tz = 0.40f;
        ty += 24.0f / tz; if (ty < 170) ty = 170; if (ty > 540) ty = 540; if (tx < 230 - m->ext * 0.6f) tx = 230 - m->ext * 0.6f; if (tx > 922 + m->ext * 0.6f) tx = 922 + m->ext * 0.6f;
    } else {
        float bw = maxx - minx + 360.0f, bh = maxy - miny + 280.0f, z1 = TOP_W / bw, z2 = (TOP_H - 40.0f) / bh;
        tz = z1 < z2 ? z1 : z2; if (tz > 0.5f) tz = 0.5f; if (tz < 0.34f) tz = 0.34f;
        tx = (minx + maxx) * 0.5f; ty = (miny + maxy) * 0.5f + 22.0f / tz * 0.5f;
        if (ty < 190) ty = 190; if (ty > 520) ty = 520; if (tx < 260 - m->ext * 0.6f) tx = 260 - m->ext * 0.6f; if (tx > 892 + m->ext * 0.6f) tx = 892 + m->ext * 0.6f;
    }
    int scene_cut = m->scene_serial != last_scene; if (scene_cut) { last_scene = m->scene_serial; memset(parts, 0, sizeof parts); gfx_unload_prefix("bg"); for (int i = 0; i < m->n; i++) { prev_x[i] = m->f[i].x; prev_y[i] = m->f[i].y; } }
    if (m->frame <= 1 || scene_cut) { cam_x = tx; cam_y = ty; zoom = tz; } else { cam_x += (tx - cam_x) * 0.12f; cam_y += (ty - cam_y) * 0.12f; zoom += (tz - zoom) * 0.07f; }
    if (shake_t > 0) { shx = (int)(frnd() * shake_t * 0.4f); shy = (int)(frnd() * shake_t * 0.4f); shake_t--; } else shx = shy = 0;
    for (int i = 0; i < MAXP; i++) {
        Part *p = &parts[i]; if (p->life <= 0) continue;
        p->life--; p->x += p->vx * DT; p->y += p->vy * DT; if (p->kind == 0) { p->vx *= 0.955f; p->vy = p->vy * 0.955f + 520.0f * DT; } else if (p->kind == 4) { p->vx *= 0.93f; p->vy = p->vy * 0.93f - 26.0f * DT; } else if (p->kind == 3 || p->kind == 5) { p->vx = p->vy = 0; } else if (p->kind != 2) { p->vx *= 0.96f; p->vy *= 0.96f; if (p->kind == 1) p->vy -= 10 * DT; }
    }
}

/* ---- stage drawing ---- */
typedef struct { u32 body, top, dark; } Theme;
static const Theme THEMES[NUM_STAGES] = {
    { RGB(78, 88, 126), RGB(160, 180, 235), RGB(44, 50, 78) },
    { RGB(92, 96, 108), RGB(176, 182, 198), RGB(52, 54, 64) },
    { RGB(172, 150, 108), RGB(236, 216, 168), RGB(108, 92, 66) },
    { RGB(58, 44, 44), RGB(210, 96, 44), RGB(30, 22, 24) },
    { RGB(166, 204, 232), RGB(244, 252, 255), RGB(104, 140, 172) },
    { RGB(226, 214, 202), RGB(255, 246, 232), RGB(150, 120, 100) },
    { RGB(214, 176, 112), RGB(246, 222, 160), RGB(150, 112, 66) },
    { RGB(96, 70, 44), RGB(70, 130, 60), RGB(52, 38, 26) },
    { RGB(150, 76, 48), RGB(220, 140, 90), RGB(100, 46, 32) },
    { RGB(190, 206, 224), RGB(240, 248, 255), RGB(110, 128, 150) },
    { RGB(60, 52, 86), RGB(150, 120, 200), RGB(30, 24, 48) },
    { RGB(232, 224, 196), RGB(255, 250, 228), RGB(170, 150, 120) },
    { RGB(120, 86, 52), RGB(90, 150, 70), RGB(70, 50, 32) },
    { RGB(176, 140, 104), RGB(228, 196, 150), RGB(120, 90, 66) },
    { RGB(70, 60, 44), RGB(90, 130, 70), RGB(40, 34, 26) },
    { RGB(110, 80, 56), RGB(190, 150, 100), RGB(70, 50, 36) },
    { RGB(112, 124, 96), RGB(170, 190, 140), RGB(70, 80, 62) },
    { RGB(236, 220, 176), RGB(255, 248, 214), RGB(176, 156, 118) },
    { RGB(84, 92, 112), RGB(210, 220, 236), RGB(48, 54, 70) },
    { RGB(148, 142, 126), RGB(200, 196, 176), RGB(96, 92, 80) },
    { RGB(120, 126, 160), RGB(200, 210, 240), RGB(70, 74, 104) },
    { RGB(46, 24, 60), RGB(170, 80, 220), RGB(22, 10, 30) },
    { RGB(176, 150, 104), RGB(236, 206, 150), RGB(98, 78, 54) },
    { RGB(70, 52, 50), RGB(150, 96, 76), RGB(34, 24, 24) } ,
    { RGB(110, 30, 42), RGB(196, 78, 90), RGB(52, 14, 24) },
    { RGB(72, 78, 98), RGB(156, 168, 198), RGB(32, 36, 50) },
    { RGB(54, 48, 62), RGB(128, 116, 148), RGB(24, 22, 32) },
    { RGB(92, 86, 104), RGB(222, 156, 124), RGB(42, 38, 52) }};

static unsigned hash2(int a, int b) { unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static u32 mixu(u32 a, u32 b, int t256) { return RGB((COL_R(a) * (256 - t256) + COL_R(b) * t256) >> 8, (COL_G(a) * (256 - t256) + COL_G(b) * t256) >> 8, (COL_B(a) * (256 - t256) + COL_B(b) * t256) >> 8); }

/* ---- procedural surface texture: every arena floor and slab face gets a material (stone, metal, sand, ice, cracked rock, earth/wood) built from small
   marks laid out in the floor's own perspective, so the surfaces read as detailed and textured and the marks stay glued to moving platforms ---- */
enum { MAT_STONE, MAT_METAL, MAT_SAND, MAT_ICE, MAT_ROCK, MAT_EARTH };      /* the order matches SY_STEP0.. in synth.h */
static const unsigned char STAGE_MAT[NUM_STAGES] = { MAT_STONE, MAT_METAL, MAT_STONE, MAT_ROCK, MAT_ICE, MAT_METAL, MAT_SAND, MAT_EARTH, MAT_SAND, MAT_ICE, MAT_METAL,
                                                     MAT_STONE, MAT_EARTH, MAT_SAND, MAT_EARTH, MAT_EARTH, MAT_STONE, MAT_SAND, MAT_METAL, MAT_STONE, MAT_METAL, MAT_ROCK, MAT_STONE, MAT_STONE, MAT_STONE, MAT_METAL, MAT_METAL, MAT_METAL };

static int step_mat(int st) { return STAGE_MAT[(st < 0 || st >= NUM_STAGES) ? 0 : st]; }
static void plat_texture(const Match *m, const Plat *p, int x0, int x1, int bl, int br, int yb, int yf, int h, int fr) {
    int st = m->stage, mat = STAGE_MAT[st]; unsigned seed = (unsigned)(p->w * 3.0f) + (unsigned)(p->h * 5.0f) + (unsigned)st * 977u; int w = x1 - x0; if (w < 8) return;
    int n = w / 5; if (n < 14) n = 14; if (n > 150) n = 150; if (p->oneway && n > 22) n = 22;
    u32 glow = st == 3 ? RGBA(255, 130, 40, 120) : RGBA(190, 110, 255, 100);
    for (int k = 0; k < n; k++) {
        unsigned hh = hash2(k + (int)seed, mat * 31 + st); float u = (float)(hh & 1023) / 1023.0f, v = (float)((hh >> 10) & 1023) / 1023.0f; unsigned r2 = hh >> 20;
        int lx = bl - (int)((bl - x0) * v), rx = br + (int)((x1 - br) * v), x = lx + (int)((rx - lx) * u), y = yb + (int)((yf - yb) * v), sz = 1 + (int)(v * 2.2f);
        switch (mat) {
        case MAT_STONE:
            if (r2 % 10 < 5) gfx_rect(x, y, sz + 1, sz, RGBA(0, 0, 0, 44)); else if (r2 % 10 < 8) gfx_rect(x, y, sz, 1, RGBA(255, 255, 255, 40));
            else { int dx = 3 + (int)(v * 6), dy = (int)(r2 % 3) - 1; gfx_line(x, y, x + dx, y + dy, RGBA(0, 0, 0, 70)); gfx_line(x + dx, y + dy, x + dx + 2, y + dy + 1 + (int)(r2 & 1), RGBA(0, 0, 0, 40)); }  /* hairline crack */
            break;
        case MAT_METAL:
            if (r2 % 10 < 4) gfx_line(x, y, x + 3 + (int)(v * 7), y, RGBA(255, 255, 255, 34 + (int)(r2 % 20)));           /* scratch */
            else if (r2 % 10 < 7) gfx_rect(x, y, sz + 2, sz, RGBA(10, 8, 6, 46));                                          /* oil stain */
            else { gfx_rect(x, y, 2, 2, RGBA(0, 0, 0, 90)); gfx_rect(x, y, 1, 1, RGBA(255, 255, 255, 80)); }                /* rivet */
            break;
        case MAT_SAND:
            if (r2 % 10 < 6) { int len = 6 + (int)(v * 12); gfx_line(x, y, x + len / 2, y - 1, RGBA(0, 0, 0, 30)); gfx_line(x + len / 2, y - 1, x + len, y, RGBA(0, 0, 0, 30)); gfx_line(x, y + 1, x + len, y + 1, RGBA(255, 240, 200, 26)); }   /* wind ripple */
            else gfx_rect(x, y, sz, 1, r2 & 1 ? RGBA(255, 245, 210, 60) : RGBA(80, 50, 20, 56));
            break;
        case MAT_ICE:
            if (r2 % 10 < 3) { int px = x, py = y; for (int s = 0; s < 4; s++) { int nx = px + 2 + (int)(v * 5) * ((r2 >> s) & 1 ? 1 : -1), ny = py + 1 + (int)(v * 2); gfx_line(px, py, nx, ny, RGBA(255, 255, 255, 110)); gfx_line(px, py + 1, nx, ny + 1, RGBA(60, 100, 160, 60)); px = nx; py = ny; } }  /* crack */
            else if (r2 % 10 < 6) gfx_rect(x, y, sz, 1, RGBA(120, 160, 210, 60));
            else if (((fr / 10) + (int)(hh >> 4)) % 7 == 0) { gfx_rect(x, y, 1, 1, RGBA(255, 255, 255, 230)); gfx_rect(x - 1, y, 3, 1, RGBA(255, 255, 255, 90)); }   /* sparkle */
            break;
        case MAT_ROCK:
            if (r2 % 10 < 2) { int px = x, py = y; for (int s = 0; s < 4; s++) { int nx = px + ((r2 >> s) & 1 ? 2 : -2) + (int)(v * 2), ny = py + 1; gfx_line(px, py + 1, nx, ny + 1, glow); gfx_line(px, py, nx, ny, RGBA(0, 0, 0, 105)); px = nx; py = ny; } }  /* glowing crack */
            else gfx_rect(x, y, sz + 1, sz, r2 & 1 ? RGBA(0, 0, 0, 56) : RGBA(255, 220, 190, 22));
            break;
        default:                                                                                                          /* MAT_EARTH: grain, pebbles, moss */
            if (r2 % 10 < 5) gfx_line(x, y, x + 5 + (int)(v * 14), y, RGBA(0, 0, 0, 36));
            else if (r2 % 10 < 7) gfx_rect(x, y, sz + 1, sz, RGBA(0, 0, 0, 50));
            else gfx_rect(x, y, sz + 2, sz, (st == 7 || st == 12 || st == 14) ? RGBA(70, 130, 60, 70) : RGBA(255, 240, 220, 32));
        }
    }
    if (mat == MAT_METAL) for (int q = 1; q < 3; q++) { float tq = q / 3.0f; tq = tq * tq * 0.5f + tq * 0.5f; int yy = yb + (int)((yf - yb) * tq), lx = bl - (int)((bl - x0) * tq), rx = br + (int)((x1 - br) * tq);
        for (int rv = lx + 24; rv < rx - 6; rv += 48) { gfx_rect(rv, yy - 1, 2, 2, RGBA(0, 0, 0, 80)); gfx_rect(rv, yy - 1, 1, 1, RGBA(255, 255, 255, 70)); } }                /* bolts where seams cross */
}
static void face_texture(const Match *m, const Plat *p, int x0, int w, int yf, int h) {
    int st = m->stage, mat = STAGE_MAT[st]; unsigned seed = (unsigned)(p->w * 3.0f) + (unsigned)st * 613u; if (h < 6 || w < 12) return;
    for (int i = 1; i < 3; i++) gfx_rect(x0, yf + h * i / 3, w, 1, RGBA(0, 0, 0, 34));                                                                      /* strata / panel lines */
    int n = w / 7; if (n > 60) n = 60;
    for (int k = 0; k < n; k++) {
        unsigned hh = hash2(k + (int)seed, 4001 + st); int x = x0 + (int)(hh % (unsigned)w), y = yf + 2 + (int)((hh >> 12) % (unsigned)(h - 3 > 0 ? h - 3 : 1)); unsigned r2 = hh >> 22;
        if (mat == MAT_METAL) { if (r2 & 1) gfx_rect(x, y, 2, 2, RGBA(0, 0, 0, 70)); else gfx_rect(x, yf + 2, 1, 3 + (int)(r2 % 6), RGBA(120, 70, 30, 60)); }              /* rivets, rust streaks */
        else if (mat == MAT_ICE) { if (r2 & 1) gfx_line(x, y, x + 1, y + 3, RGBA(255, 255, 255, 80)); else gfx_rect(x, y, 2, 1, RGBA(30, 60, 110, 70)); }
        else if (mat == MAT_ROCK) { if (r2 & 1) gfx_rect(x, y, 3, 1, st == 3 ? RGBA(255, 120, 40, 120) : RGBA(180, 100, 240, 100)); else gfx_rect(x, y, 2, 2, RGBA(0, 0, 0, 60)); }
        else { if (r2 & 1) gfx_rect(x, y, 2 + (int)(r2 % 3), 1, RGBA(0, 0, 0, 44)); else gfx_rect(x, y, 1, 2 + (int)(r2 % 4), RGBA(255, 255, 255, 26)); }
    }
}
/* A platform is a slab with a visible floor: the top surface runs from a back edge (behind the fighters) to a front edge (toward the camera),
   drawn in perspective with tile lines and speckle, so fighters stand IN the arena instead of on a line. */
static void ell_fill(int cx, int cy, int rx, int ry, u32 c) {
    if (rx < 1 || ry < 1) return; int px = cx + rx, py = cy;
    for (int k = 1; k <= 20; k++) { float a = k * 6.2831853f / 20.0f; int nx = cx + (int)lroundf(cosf(a) * rx), ny = cy + (int)lroundf(sinf(a) * ry); gfx_tri(cx, cy, px, py, nx, ny, c); px = nx; py = ny; }
}
static void ell_ring(int cx, int cy, int rx, int ry, u32 c) {
    int px = cx + rx, py = cy;
    for (int k = 1; k <= 28; k++) { float a = k * 6.2831853f / 28.0f; int nx = cx + (int)lroundf(cosf(a) * rx), ny = cy + (int)lroundf(sinf(a) * ry); gfx_line(px, py, nx, ny, c); px = nx; py = ny; }
}
/* the Senate's hover-pods: a round disc with a glowing rim, a seat and a tapering underside, so the moving platforms read as the pods of the great chamber */
static void draw_disc(const Match *m, const Plat *p) {
    const Theme *th = &THEMES[m->stage]; int cx = SX(p->x), cy = SY(p->y - p->h / 2), rw = SL(p->w) / 2, rh = rw * 30 / 100; if (rh < 3) rh = 3; int th_px = slm(9) + 2;
    int pulse = 150 + (int)(70.0f * sinf(m->frame * 0.08f + p->phase));
    gfx_tri(cx - rw * 55 / 100, cy + th_px, cx + rw * 55 / 100, cy + th_px, cx, cy + th_px + rw * 70 / 100, th->dark);
    gfx_tri(cx - rw * 20 / 100, cy + th_px + rw * 40 / 100, cx + rw * 20 / 100, cy + th_px + rw * 40 / 100, cx, cy + th_px + rw, RGBA(0, 0, 0, 90));
    ell_fill(cx, cy + th_px, rw, rh, th->dark);
    gfx_rect(cx - rw, cy, rw * 2, th_px, th->body); gfx_rect(cx - rw, cy + th_px / 2, rw * 2, th_px - th_px / 2, mixu(th->body, th->dark, 120));
    gfx_rect(cx - rw, cy + th_px - 1, rw * 2, 2, RGBA(150, 200, 255, pulse));
    ell_fill(cx, cy, rw, rh, mixu(th->top, WHITE, 40)); ell_fill(cx, cy, rw * 86 / 100, rh * 84 / 100, th->top);
    ell_ring(cx, cy, rw * 92 / 100, rh * 90 / 100, RGBA(190, 225, 255, pulse));
    ell_fill(cx, cy, rw * 38 / 100, rh * 46 / 100, mixu(th->dark, th->body, 140));
    gfx_rect(cx - rw * 18 / 100, cy - rh * 80 / 100, rw * 36 / 100, rh * 70 / 100, mixu(th->body, th->dark, 90));
    gfx_rect(cx - rw * 18 / 100, cy - rh * 80 / 100, rw * 36 / 100, 1, RGBA(255, 255, 255, 80));
}
static void draw_plat(const Match *m, const Plat *p) {
    if (m->stage == 25 && p->mover) { draw_disc(m, p); return; }
    const Theme *th = &THEMES[m->stage]; float l = p->x - p->w / 2, r = p->x + p->w / 2, t = p->y - p->h / 2, b = p->y + p->h / 2;
    int x0 = SX(l), x1 = SX(r), y0 = SY(t), y1 = SY(b); int w = x1 - x0, h = y1 - y0; if (h < 2) h = 2;
    int fd = p->oneway ? slm(13) : slm(40); int yb = y0 - fd * 55 / 100, yf = y0 + fd * 45 / 100; int inset = w / (p->oneway ? 36 : 12); if (inset < 2) inset = 2;
    int bl = x0 + inset, br = x1 - inset, cxm = (x0 + x1) / 2; int by1 = yf + h;
    if (!p->oneway) {
        int depth = SL(70.0f);                                       /* tapered underside so the arena reads as a floating island */
        gfx_tri(x0 + w / 10, by1, x1 - w / 10, by1, cxm, by1 + depth, th->dark);
        gfx_tri(x0 + w / 10, by1, x0 + w / 3, by1, cxm, by1 + depth, RGBA(0, 0, 0, 50));
    }
    gfx_rect(x0, yf, w, h, th->body); gfx_rect(x0, yf + h / 2, w, h - h / 2, th->dark);                       /* front face of the slab */
    if (g_light_full) face_texture(m, p, x0, w, yf, h);
    for (float sx = l + 40.0f; sx < r - 4.0f; sx += 40.0f) gfx_rect(SX(sx), yf + 2, 1, h - 2, RGBA(0, 0, 0, 50));
    u32 far_c = mixu(th->top, th->dark, 150), near_c = mixu(th->top, WHITE, 50);                              /* top surface: darker far away, brighter near */
    for (int q = 0; q < 4; q++) {
        int ya = yb + (yf - yb) * q / 4, yc = yb + (yf - yb) * (q + 1) / 4; if (yc <= ya) yc = ya + 1;
        int la = bl - (bl - x0) * q / 4, ra = br + (x1 - br) * q / 4, lc = bl - (bl - x0) * (q + 1) / 4, rc = br + (x1 - br) * (q + 1) / 4;
        u32 c = mixu(far_c, near_c, q * 256 / 3);
        gfx_tri(la, ya, ra, ya, rc, yc, c); gfx_tri(la, ya, rc, yc, lc, yc, c);
    }
    for (float sx = l + 48.0f; sx < r - 6.0f; sx += 48.0f) { int fx = SX(sx); int bx = cxm + (fx - cxm) * (br - bl) / (w > 0 ? w : 1); gfx_line(fx, yf, bx, yb, RGBA(0, 0, 0, 52)); }       /* tile seams run to the vanishing point */
    for (int q = 1; q < 3; q++) { float tq = q / 3.0f; tq = tq * tq * 0.5f + tq * 0.5f; int yy = yb + (int)((yf - yb) * tq); int lx = bl - (int)((bl - x0) * tq), rx = br + (int)((x1 - br) * tq); gfx_line(lx, yy, rx, yy, RGBA(0, 0, 0, 42)); }
    if (!p->oneway) for (int j = 0; j < 2; j++) { int yy = yb + (yf - yb) * (2 * j + 1) / 4;
        for (int x = x0 + 5; x < x1 - 8; x += 9) { unsigned hh = hash2((x - x0) / 9 + j * 131, m->stage * 17 + (int)l); if (hh % 3 == 0) gfx_rect(x + (int)((hh >> 8) % 4), yy + (int)((hh >> 12) % 3), 2, 1, (hh >> 4) & 1 ? RGBA(255, 255, 255, 34) : RGBA(0, 0, 0, 40)); } }
    if (g_light_full) plat_texture(m, p, x0, x1, bl, br, yb, yf, h, m->frame);
    gfx_line(bl, yb, br, yb, RGBA(255, 255, 255, 36)); gfx_rect(x0, yf, w, 2, th->top); gfx_rect(x0, yf, w, 1, RGBA(255, 255, 255, 90));        /* back edge, front lip */
    if (stage_hazard_kind(m->stage) == 1 && m->stage == 1 && p->oneway) for (int k = x0; k < x1 - 3; k += 6) gfx_rect(k, yf + 2, 3, h - 2, RGBA(240, 200, 40, 160));
    if (m->stage == 5 && !p->oneway) gfx_rect(x0, yf + 3, w, 2, RGBA(255, 150, 60, 200));
}

static void world_line(float x0, float y0, float x1, float y1, u32 c) { gfx_line(SX(x0), SY(y0), SX(x1), SY(y1), c); }

static void draw_hazards_back(const Match *m) {
    int fr = m->frame;
    if (m->stage == 5) {                                              /* carbon freeze shaft */
        const Plat *pl = &m->plat[m->cloud_plat]; int active = pl->y >= 520.0f;
        gfx_rect(SX(576 - 72), SY(440), SL(144), SL(260), RGBA(255, 120, 30, active ? 90 + (fr / 4 % 2) * 40 : 36));
        for (int k = 0; k < 5; k++) gfx_rect(SX(576 - 72), SY(470 + k * 40), SL(144), 1, RGBA(255, 190, 90, active ? 160 : 70));
    }
    if (stage_hazard_kind(m->stage) == 2) {
        for (int g = 0; g < 2; g++) {
            float gx = stage_gate_x(m->stage, g); int on = (m->lz_idx == g);
            gfx_rect(SX(gx) - 3, SY(150) - 4, 7, 6, RGB(60, 52, 40)); gfx_rect(SX(gx) - 3, SY(430) - 1, 7, 4, RGB(60, 52, 40));
            gfx_rect(SX(gx) - 1, SY(150) + 1, 3, 2, on && m->lz_timer >= 150 ? RGB(255, 60, 60) : RGB(110, 100, 80));
            if (on && m->lz_timer >= 150 && m->lz_timer < 225 && (fr / 6) % 2) world_line(gx, 150, gx, 430, RGBA(255, 70, 70, 130));
            if (on && m->lz_timer >= 225 && m->lz_timer < 275) {
                int bw = slm(10); gfx_rect(SX(gx) - bw - 1, SY(150), bw * 2 + 3, SY(430) - SY(150), RGBA(255, 40, 40, 90));
                gfx_rect(SX(gx) - bw / 2, SY(150), bw + 1, SY(430) - SY(150), RGBA(255, 160, 150, 230)); gfx_rect(SX(gx), SY(150), 1, SY(430) - SY(150), RGB(255, 255, 255));
            }
        }
    }
}

static void draw_lava(const Match *m) {
    int top = SY(m->lava_y), bot = TOP_H; if (top >= bot) return;
    for (int x = 0; x < TOP_W; x += 4) {
        int wy = top + (int)(sinf((x + m->frame * 2) * 0.06f) * 2.0f); int hh = bot - wy; if (hh <= 0) continue;
        gfx_rect(x, wy, 4, hh, RGB(214, 70, 16)); gfx_rect(x, wy, 4, 2, RGB(255, 196, 60)); gfx_rect(x, wy + 2, 4, 3, RGB(246, 120, 30));
    }
    gfx_rect(0, top - 10, TOP_W, 10, RGBA(255, 110, 30, 40));
}

/* extra life in the arenas that had none: drifting pollen, leaves, cloud wisps, air traffic, turbolaser fire (Lighting FULL only) */
static void mote_field(int fr, int n, unsigned seed, float vx, float vy, int sway, int ymin, int ymax, int w, int h, u32 col, int twinkle) {
    unsigned s = seed;
    for (int i = 0; i < n; i++) { s = s * 1664525u + 1013904223u; int x0 = (int)((s >> 8) % 440), y0 = (int)((s >> 18) % (unsigned)(ymax - ymin + 1));
        float sp = 0.6f + 0.8f * (float)(i % 4) / 3.0f; int x = (int)(x0 + fr * vx * sp + sinf(fr * 0.03f + i) * sway); int y = ymin + (int)(y0 + fr * vy * sp);
        x = ((x % 440) + 440) % 440 - 20; y = ymin + (((y - ymin) % (ymax - ymin + 1)) + (ymax - ymin + 1)) % (ymax - ymin + 1);
        if (twinkle && ((fr / 7 + i * 3) % 6) < 2) continue; gfx_rect(x, y, w, h, col); }
}
static void ambient_detail(const Match *m) {
    int fr = m->frame, st = m->stage;
    switch (st) {
    case 2:  mote_field(fr, 14, 11, 0.0f, -0.5f, 3, 40, 220, 1, 1, RGBA(120, 200, 255, 190), 1); break;                         /* Theed: energy sparks rising from the pit */
    case 5:  for (int i = 0; i < 5; i++) { int x = ((i * 131 + fr * (1 + i % 3) / 2) % 560) - 80; gfx_rect(x, 40 + i * 34, 80 + i * 16, 2, RGBA(255, 235, 215, 34)); } break;   /* Cloud City: wind-torn cloud wisps */
    case 1:  for (int i = 0; i < 3; i++) { int ph = (fr + i * 57) % 170; if (ph < 12) { int y = 30 + i * 52; gfx_line(0, y + ph * 2, TOP_W, y + 24 + ph, i == 1 ? RGBA(120, 255, 140, 200) : RGBA(255, 90, 70, 200)); } } break;   /* the Trench: turbolaser fire */
    case 8:  mote_field(fr, 22, 5, 1.6f, 0.15f, 2, 150, 235, 2, 1, RGBA(230, 150, 100, 110), 0); break;                          /* Geonosis: red dust */
    case 10: for (int i = 0; i < 6; i++) { int dir = i % 2 ? -1 : 1, x = ((i * 173 + fr * (2 + i % 3) * dir) % 480 + 480) % 480 - 40, y = 28 + i * 20;
                 gfx_rect(x, y, 5, 1, RGBA(255, 215, 150, 230)); gfx_rect(x + (dir > 0 ? -7 : 5), y, 7, 1, RGBA(255, 170, 90, 90)); } break;    /* Coruscant: air traffic */
    case 11: mote_field(fr, 16, 29, 0.25f, -0.25f, 6, 60, 200, 1, 1, RGBA(255, 255, 235, 200), 1); break;                       /* Naboo: pollen in the light */
    case 12: mote_field(fr, 10, 41, 0.8f, 0.55f, 9, 0, 200, 3, 2, RGBA(110, 160, 60, 190), 0); break;                           /* Kashyyyk: falling leaves */
    case 16: mote_field(fr, 14, 53, 0.1f, -0.18f, 7, 60, 215, 1, 1, RGBA(190, 255, 170, 200), 1); break;                        /* Yavin 4: jungle fireflies */
    case 17: mote_field(fr, 8, 67, 0.9f, 0.5f, 8, 0, 190, 3, 1, RGBA(120, 180, 70, 190), 0); mote_field(fr, 10, 91, 0.0f, 0.0f, 0, 190, 235, 1, 1, RGBA(255, 255, 255, 190), 1); break;   /* Scarif: palm leaves and water glints */
    case 18: mote_field(fr, 28, 71, -0.6f, 1.2f, 3, 0, 235, 1, 1, RGBA(255, 220, 220, 200), 0); break;                          /* Starkiller Base: snow, lit red by the weapon */
    case 19: mote_field(fr, 12, 83, 0.15f, -0.2f, 8, 80, 215, 1, 1, RGBA(255, 240, 150, 210), 1); break;                        /* Takodana: fireflies */
    case 20: mote_field(fr, 14, 97, 0.5f, -0.35f, 4, 120, 235, 1, 1, RGBA(255, 150, 70, 180), 0); break;                        /* Mandalore: embers on the wind */
    case 22: mote_field(fr, 14, 31, 0.15f, -0.2f, 6, 60, 200, 1, 1, RGBA(255, 226, 160, 180), 1); break;                         /* Jedi Temple: golden dust in the window light */
    case 23: mote_field(fr, 22, 37, -0.2f, 0.7f, 5, 0, 235, 1, 1, RGBA(255, 150, 80, 190), 0); mote_field(fr, 10, 53, 0.1f, 0.5f, 7, 0, 235, 2, 1, RGBA(90, 80, 80, 150), 0); break;   /* Order 66: embers and ash */
    case 24: mote_field(fr, 12, 41, 0.1f, -0.15f, 6, 60, 200, 1, 1, RGBA(255, 220, 200, 170), 1); break;
    case 25: mote_field(fr, 16, 43, 0.2f, -0.1f, 7, 40, 180, 1, 1, RGBA(170, 200, 255, 180), 1); break;
    case 26: mote_field(fr, 14, 47, 0.05f, -0.5f, 5, 120, 235, 1, 1, RGBA(255, 90, 90, 190), 0); break;
    case 27: mote_field(fr, 20, 59, 0.0f, -0.9f, 4, 120, 235, 1, 1, RGBA(255, 170, 90, 200), 0); break;
    default: break;
    }
}
static void draw_ambient(const Match *m) {
    int fr = m->frame; unsigned s = 77;
    if (g_light_full) ambient_detail(m);
    if (stage_hazard_kind(m->stage) == 4) {
        for (int i = 0; i < 36; i++) { s = s * 1664525u + 1013904223u; int x = (int)((s >> 8) % 400), y0 = (int)((s >> 18) % 240);
            int wy = (y0 + fr * (1 + i % 3) / 2) % 240, wx = (x + (m->wind_on ? m->wind_dir * fr * 6 : fr / 3) + (int)(sinf(fr * 0.03f + i) * 6)) % 400; if (wx < 0) wx += 400;
            gfx_rect(wx, wy, 1 + (i % 4 == 0), 1 + (i % 4 == 0), RGBA(255, 255, 255, 170)); }
        if (m->wind_on) {
            for (int i = 0; i < 26; i++) { s = s * 1664525u + 1013904223u; int y = (int)((s >> 8) % 240); int x = (int)(((s >> 16) % 400) + m->wind_dir * fr * 14) % 400; if (x < 0) x += 400;
                gfx_rect(x, y, 16 * (m->wind_dir > 0 ? 1 : 1), 1, RGBA(255, 255, 255, 120)); }
            gfx_rect(0, 0, TOP_W, TOP_H, RGBA(230, 240, 255, 28));
            if (m->hoth_timer - 360 < 90 && (fr / 8) % 2 == 0) ui_text_c(200, 16, m->wind_dir > 0 ? "BLIZZARD  >>>" : "<<<  BLIZZARD", RGB(220, 240, 255), 1);
        } else if (m->hoth_timer >= 330 && (fr / 6) % 2) ui_text_c(200, 16, "~ wind rising ~", RGB(190, 215, 240), 1);
    }
    if (m->stage == 9) {                                                /* Kamino rain */
        for (int i = 0; i < 70; i++) { s = s * 1664525u + 1013904223u; int x = (int)((s >> 8) % 440), y0 = (int)((s >> 18) % 240);
            int y = (y0 + fr * (6 + i % 4)) % 260 - 10, xx = (x - fr * 2 + 440 * 4) % 440 - 20; gfx_line(xx, y, xx - 2, y + 6, RGBA(190, 210, 240, 150)); }
        gfx_rect(0, 0, TOP_W, TOP_H, RGBA(20, 30, 60, 30));
    }
    if (m->stage == 14 || m->stage == 7) {                              /* swamp / forest mist */
        for (int i = 0; i < 6; i++) { int x = ((i * 97 + fr / 2 * (1 + i % 2)) % 520) - 60; gfx_rect(x, 150 + i * 12, 120, 10, RGBA(190, 220, 190, 22)); }
        for (int i = 0; i < 14; i++) { s = s * 1664525u + 1013904223u; int x = (int)((s >> 8) % 400), y = (int)((s >> 18) % 200);
            if ((fr / 10 + i) % 5 < 3) gfx_rect(x + (int)(sinf(fr * 0.04f + i) * 8), y, 1, 1, RGBA(220, 255, 150, 200)); }
    }
    if (m->stage == 21) {                                               /* Exegol lightning */
        int ph = (fr / 4) % 40; if (ph < 3) { int x = 40 + (int)((fr / 4 / 40 * 137) % 320); int y = 0;
            for (int k = 0; k < 8; k++) { int nx = x + ((k * 53 + fr) % 21) - 10; gfx_line(x, y, nx, y + 26, RGBA(210, 150, 255, 230)); x = nx; y += 26; }
            gfx_rect(0, 0, TOP_W, TOP_H, RGBA(170, 110, 255, 26)); }
    }
    if (m->stage == 6 || m->stage == 13) for (int i = 0; i < 18; i++) { s = s * 1664525u + 1013904223u; int y = 170 + (int)((s >> 8) % 60), x = ((int)((s >> 16) % 520) + fr * (2 + i % 3)) % 520 - 60; gfx_rect(x, y, 3, 1, RGBA(240, 210, 150, 110)); }
    if (m->stage == 18) { int ph = fr % 480; if (ph > 400) gfx_rect(0, 0, TOP_W, TOP_H, RGBA(255, 80, 50, (ph - 400) / 3)); }
    if (stage_hazard_kind(m->stage) == 3) for (int i = 0; i < 22; i++) { s = s * 1664525u + 1013904223u; int x = (int)((s >> 8) % 400); int y = 240 - (int)((fr * (1 + i % 3) + (s >> 18) % 240) % 240);
        gfx_rect(x + (int)(sinf(fr * 0.05f + i) * 4), y, 1, 1, RGBA(255, 150 + i * 4, 40, 200)); }
    if (stage_hazard_kind(m->stage) == 1 && m->hz_timer <= 60 && m->hz_timer > 0 && (fr / 5) % 2) {
        int y = SY(m->hz_y); int x = m->hz_side == 1 ? TOP_W - 22 : 8; ui_text(x, y - 6, "!!", RGB(255, 70, 50), 2);
        gfx_rect(m->hz_side == 1 ? 0 : 0, y, TOP_W, 1, RGBA(255, 60, 40, 60));
    }
}


/* ---- per-arena lighting ("shaders"): key light colour and direction, hemisphere ambient, back-rim, plus a ground haze --------------------------------
   Every fighter model is lit per vertex from this environment, so each arena has its own mood; moving lights (sabers, bolts, hits, jetpacks) are added on top. */
#define LE(kx, ky, kz, kr, kg, kb, sr, sg, sb, gr, gg, gb, rr, rg, rb) { kx, ky, kz, { kr, kg, kb }, { sr, sg, sb }, { gr, gg, gb }, { rr, rg, rb } }
static const LightEnv STAGE_ENV[NUM_STAGES] = {
    /* 0 Battlefield   */ LE(-0.42f, -0.58f, 0.70f, 1.00f, 0.96f, 0.88f,  0.50f, 0.55f, 0.62f,  0.34f, 0.30f, 0.28f,  0.18f, 0.22f, 0.35f),
    /* 1 Trench        */ LE(-0.20f, -0.80f, 0.56f, 0.86f, 0.93f, 1.06f,  0.30f, 0.34f, 0.43f,  0.22f, 0.24f, 0.30f,  0.10f, 0.28f, 0.36f),
    /* 2 Theed         */ LE(-0.40f, -0.62f, 0.68f, 1.02f, 0.94f, 0.82f,  0.40f, 0.48f, 0.50f,  0.32f, 0.24f, 0.20f,  0.38f, 0.12f, 0.10f),
    /* 3 Mustafar      */ LE(-0.30f, -0.50f, 0.80f, 1.06f, 0.58f, 0.36f,  0.30f, 0.18f, 0.17f,  0.98f, 0.38f, 0.12f,  0.90f, 0.35f, 0.10f),
    /* 4 Hoth          */ LE(-0.30f, -0.70f, 0.64f, 0.92f, 0.98f, 1.10f,  0.58f, 0.64f, 0.74f,  0.52f, 0.58f, 0.68f,  0.20f, 0.28f, 0.42f),
    /* 5 Cloud City    */ LE(-0.80f, -0.30f, 0.52f, 1.16f, 0.78f, 0.52f,  0.52f, 0.42f, 0.50f,  0.42f, 0.30f, 0.28f,  0.55f, 0.30f, 0.20f),
    /* 6 Tatooine      */ LE(-0.50f, -0.70f, 0.50f, 1.16f, 0.98f, 0.72f,  0.52f, 0.48f, 0.40f,  0.50f, 0.38f, 0.26f,  0.30f, 0.20f, 0.10f),
    /* 7 Endor         */ LE(-0.30f, -0.70f, 0.64f, 0.86f, 1.00f, 0.70f,  0.28f, 0.40f, 0.28f,  0.22f, 0.20f, 0.14f,  0.20f, 0.30f, 0.15f),
    /* 8 Geonosis      */ LE(-0.55f, -0.55f, 0.62f, 1.16f, 0.80f, 0.60f,  0.46f, 0.34f, 0.28f,  0.52f, 0.30f, 0.22f,  0.40f, 0.20f, 0.10f),
    /* 9 Kamino        */ LE(-0.25f, -0.70f, 0.66f, 0.78f, 0.90f, 1.16f,  0.28f, 0.36f, 0.50f,  0.20f, 0.26f, 0.36f,  0.30f, 0.50f, 0.80f),
    /* 10 Coruscant    */ LE(-0.60f, -0.40f, 0.70f, 1.00f, 0.85f, 0.70f,  0.34f, 0.34f, 0.46f,  0.42f, 0.30f, 0.22f,  0.50f, 0.30f, 0.55f),
    /* 11 Naboo        */ LE(-0.42f, -0.58f, 0.70f, 1.06f, 1.00f, 0.90f,  0.54f, 0.58f, 0.62f,  0.38f, 0.34f, 0.30f,  0.25f, 0.30f, 0.40f),
    /* 12 Kashyyyk     */ LE(-0.30f, -0.72f, 0.62f, 0.95f, 1.05f, 0.75f,  0.36f, 0.46f, 0.32f,  0.26f, 0.24f, 0.16f,  0.25f, 0.40f, 0.20f),
    /* 13 Jedha        */ LE(-0.55f, -0.62f, 0.56f, 1.12f, 0.95f, 0.70f,  0.48f, 0.44f, 0.38f,  0.46f, 0.36f, 0.26f,  0.30f, 0.22f, 0.12f),
    /* 14 Dagobah      */ LE(-0.20f, -0.80f, 0.56f, 0.70f, 0.90f, 0.70f,  0.26f, 0.34f, 0.26f,  0.18f, 0.20f, 0.14f,  0.20f, 0.30f, 0.20f),
    /* 15 Sail Barge   */ LE(-0.55f, -0.68f, 0.48f, 1.20f, 1.00f, 0.72f,  0.50f, 0.46f, 0.38f,  0.50f, 0.38f, 0.26f,  0.30f, 0.20f, 0.10f),
    /* 16 Yavin 4      */ LE(-0.62f, -0.40f, 0.68f, 1.00f, 0.90f, 0.78f,  0.34f, 0.42f, 0.34f,  0.28f, 0.24f, 0.18f,  0.50f, 0.30f, 0.15f),
    /* 17 Scarif       */ LE(-0.42f, -0.62f, 0.66f, 1.10f, 1.04f, 0.90f,  0.52f, 0.60f, 0.64f,  0.50f, 0.44f, 0.34f,  0.20f, 0.30f, 0.35f),
    /* 18 Starkiller   */ LE(-0.30f, -0.70f, 0.64f, 0.86f, 0.90f, 1.10f,  0.34f, 0.36f, 0.46f,  0.28f, 0.20f, 0.20f,  0.90f, 0.20f, 0.15f),
    /* 19 Takodana     */ LE(-0.45f, -0.58f, 0.68f, 1.05f, 1.00f, 0.82f,  0.44f, 0.52f, 0.46f,  0.34f, 0.30f, 0.22f,  0.25f, 0.30f, 0.20f),
    /* 20 Mandalore    */ LE(-0.35f, -0.65f, 0.68f, 0.95f, 1.00f, 1.08f,  0.44f, 0.50f, 0.60f,  0.32f, 0.34f, 0.40f,  0.20f, 0.30f, 0.50f),
    /* 21 Exegol       */ LE(-0.30f, -0.70f, 0.64f, 1.18f, 0.96f, 1.30f,  0.44f, 0.36f, 0.56f,  0.34f, 0.26f, 0.42f,  0.85f, 0.45f, 1.00f),
    /* 22 Jedi Temple */ LE(-0.45f, -0.55f, 0.70f, 1.10f, 0.90f, 0.68f,  0.46f, 0.44f, 0.50f,  0.40f, 0.32f, 0.24f,  0.50f, 0.32f, 0.20f),
    /* 23 Order 66     */ LE(-0.30f, -0.65f, 0.70f, 0.80f, 0.58f, 0.48f,  0.34f, 0.28f, 0.32f,  0.36f, 0.20f, 0.12f,  0.85f, 0.30f, 0.12f),
    /* 24 Chancellor's Office */ LE(-0.20f, -0.60f, 0.75f, 0.92f, 0.96f, 1.06f,  0.46f, 0.40f, 0.46f,  0.38f, 0.14f, 0.16f,  0.20f, 0.32f, 0.55f),
    /* 25 Senate Chamber */ LE(-0.25f, -0.70f, 0.65f, 0.80f, 0.88f, 1.08f,  0.32f, 0.36f, 0.46f,  0.22f, 0.24f, 0.32f,  0.26f, 0.42f, 0.74f),
    /* 26 Throne Room */ LE(-0.30f, -0.65f, 0.70f, 0.64f, 0.60f, 0.78f,  0.26f, 0.24f, 0.34f,  0.26f, 0.18f, 0.24f,  0.58f, 0.16f, 0.22f),
    /* 27 Reactor Shaft */ LE(-0.20f, -0.60f, 0.70f, 1.06f, 0.80f, 0.64f,  0.40f, 0.36f, 0.46f,  0.58f, 0.36f, 0.22f,  0.88f, 0.42f, 0.30f),
};
/* ground haze colour + strength at the bottom of the screen (a soft gradient) */
static const unsigned char STAGE_HAZE[NUM_STAGES][4] = {
    {120,140,170,18}, {70,90,130,30}, {200,120,90,16}, {255,90,30,46}, {220,235,255,40}, {255,170,110,24}, {255,210,150,26}, {60,110,60,34}, {230,120,70,26},
    {90,130,190,28}, {160,120,170,22}, {200,215,230,14}, {70,120,60,30}, {240,200,140,24}, {80,120,80,44}, {240,200,140,28}, {110,140,90,22}, {200,230,230,14}, {170,70,70,22}, {120,150,110,18}, {130,160,200,18}, {110,60,160,40},
    {255,196,130,18}, {130,66,50,40}, {170,40,50,22}, {90,110,160,26}, {90,40,60,30}, {255,150,100,34}
};
static LightEnv cur_env;
void render_set_lighting(int full) { g_light_full = full; model_set_lighting(full); }
static void fx_vignette(int a) {
    const int ix = 44, iy = 34; u32 o = RGBA(0, 0, 8, a), z = RGBA(0, 0, 8, 0);
    gfx_trig(0, 0, o, TOP_W, 0, o, TOP_W - ix, iy, z); gfx_trig(0, 0, o, TOP_W - ix, iy, z, ix, iy, z);                                   /* top */
    gfx_trig(0, TOP_H, o, TOP_W, TOP_H, o, TOP_W - ix, TOP_H - iy, z); gfx_trig(0, TOP_H, o, TOP_W - ix, TOP_H - iy, z, ix, TOP_H - iy, z); /* bottom */
    gfx_trig(0, 0, o, ix, iy, z, ix, TOP_H - iy, z); gfx_trig(0, 0, o, ix, TOP_H - iy, z, 0, TOP_H, o);                                      /* left */
    gfx_trig(TOP_W, 0, o, TOP_W - ix, iy, z, TOP_W - ix, TOP_H - iy, z); gfx_trig(TOP_W, 0, o, TOP_W - ix, TOP_H - iy, z, TOP_W, TOP_H, o); /* right */
}
static void fx_haze(const unsigned char *h, float pulse) {
    int a = (int)(h[3] * pulse); if (a < 1) return; u32 c0 = RGBA(h[0], h[1], h[2], a), c1 = RGBA(h[0], h[1], h[2], 0); int y0 = TOP_H * 52 / 100;
    gfx_trig(0, TOP_H, c0, TOP_W, TOP_H, c0, TOP_W, y0, c1); gfx_trig(0, TOP_H, c0, TOP_W, y0, c1, 0, y0, c1);
}
/* this frame's lighting environment (the arena's, nudged by what is happening in it) and the moving point lights */
static void setup_lighting(const Match *m) {
    model_lights_clear(); model_set_lighting(g_light_full);
    if (!g_light_full) { model_set_env(NULL); return; }
    int st = m->stage; if (st < 0 || st >= NUM_STAGES) st = 0; cur_env = STAGE_ENV[st]; int fr = m->frame;
    for (int c = 0; c < 3; c++) { cur_env.key[c] *= 1.10f; cur_env.rim[c] = cur_env.rim[c] * 1.35f + 0.02f; cur_env.sky[c] *= 0.94f; cur_env.ground[c] *= 0.90f; }       /* dramatic look: hotter key, stronger rim, deeper shadows */
    if (st == 3) { float p = 0.86f + 0.14f * sinf(fr * 0.07f) + 0.05f * sinf(fr * 0.19f); for (int c = 0; c < 3; c++) cur_env.ground[c] *= p; for (int c = 0; c < 3; c++) cur_env.rim[c] *= p; }                 /* lava glow breathes */
    if (st == 21 && (fr / 4) % 40 < 3) { for (int c = 0; c < 3; c++) { cur_env.sky[c] += 0.45f; cur_env.key[c] += 0.35f; cur_env.rim[c] += 0.5f; } }                                                    /* lightning flash */
    if (st == 18 && fr % 480 > 400) { cur_env.sky[0] += 0.22f; cur_env.rim[0] += 0.5f; cur_env.key[0] += 0.12f; }                                                                                /* red alert */
    if (st == 9 && (fr / 5) % 97 < 2) { for (int c = 0; c < 3; c++) { cur_env.sky[c] += 0.22f; cur_env.key[c] += 0.15f; } }                                                                       /* distant lightning */
    model_set_env(&cur_env);
    for (int i = 0; i < m->n; i++) {                                                                       /* sabers, jetpacks, final smashes light the fighters near them */
        const Fighter *f = &m->f[i]; if (!f->alive) continue; int cx = SX(f->x), cy = SY(f->y); u32 bc;
        if (model_blade_color(f->preset, f->skin, &bc) && f->state != ST_BROKEN) model_light_add(cx + f->facing * slm(16), cy - slm(4), slm(60), bc, f->has_atk ? 1.15f : 0.62f);
        if (f->jet > 0) { int big = f->preset == 30 && f->ign_t > 0; model_light_add(cx - f->facing * slm(8), cy + slm(big ? 40 : 18), slm(big ? 110 : 44), RGB(255, big ? 130 : 150, big ? 40 : 50), big ? 1.3f : (f->jet == 2 ? 0.85f : 0.4f)); }
        if (f->fs_flash > 0) model_light_add(cx, cy, slm(120), RGB(255, 210, 90), 1.1f);
    }
    for (int k = 0; k < MAX_PROJ; k++) { const Proj *p = &m->proj[k]; if (!p->alive || p->data.ship || p->data.mine) continue; model_light_add(SX(p->x), SY(p->y), slm(52), RGB(p->r, p->g, p->b), 1.05f); }
    int added = 0; for (int i = 0; i < MAXP && added < 3; i++) { const Part *p = &parts[i]; if (p->life <= 0 || (p->kind != 5 && p->kind != 3) || p->life * 3 < p->max) continue;
        float u = (float)p->life / p->max; model_light_add((float)SX(p->x), (float)SY(p->y), slm(52) * (0.5f + 0.5f * u), p->col, 0.95f * u); added++; }
}

/* ---- 3D arena props: every stage gets a set dressing built from the model primitives (see props.h) ---- */
typedef struct { signed char kind, var, pal; short x; unsigned char z, s10; } PropDef;      /* x: -1000..1000 spans the main floor; z: depth behind the fighters; s10: scale x10 */
static const u32 PAL[20][2] = {
    { RGB(200, 180, 140), RGB(150, 120, 80) }, { RGB(110, 116, 130), RGB(200, 205, 220) }, { RGB(110, 76, 46), RGB(70, 120, 56) }, { RGB(100, 68, 42), RGB(54, 112, 54) },
    { RGB(70, 60, 60), RGB(110, 90, 80) }, { RGB(210, 230, 245), RGB(150, 190, 230) }, { RGB(214, 176, 112), RGB(170, 130, 80) }, { RGB(160, 82, 52), RGB(110, 56, 38) },
    { RGB(232, 224, 196), RGB(70, 140, 110) }, { RGB(66, 70, 84), RGB(220, 60, 50) }, { RGB(70, 40, 90), RGB(190, 90, 230) }, { RGB(92, 64, 40), RGB(40, 100, 60) },
    { RGB(54, 42, 42), RGB(255, 120, 40) }, { RGB(240, 232, 220), RGB(220, 120, 60) }, { RGB(74, 60, 44), RGB(90, 124, 70) }, { RGB(150, 160, 190), RGB(90, 150, 220) },
    { RGB(236, 240, 244), RGB(120, 200, 255) }, { RGB(170, 40, 44), RGB(230, 200, 90) }, { RGB(120, 190, 240), RGB(190, 230, 255) }, { RGB(200, 60, 70), RGB(255, 120, 120) } };
#define PD(k, v, p, x, z, s) { k, v, p, x, z, s }
static const PropDef PROPS[NUM_STAGES][8] = {
    /* 0 Battlefield */ { PD(PR_PILLAR, 0, 0, -1080, 54, 11), PD(PR_PILLAR, 1, 0, 1080, 54, 11), PD(PR_TORCH, 0, 0, -640, 38, 10), PD(PR_TORCH, 0, 0, 640, 38, 10), PD(PR_ROCK, 0, 4, -1400, 80, 12), PD(PR_ROCK, 1, 4, 1400, 84, 11), PD(-1, 0, 0, 0, 0, 0) },
    /* 1 Death Star Trench */ { PD(PR_TURRET, 0, 1, -760, 52, 11), PD(PR_TURRET, 1, 1, 760, 52, 11), PD(PR_PIPE, 0, 9, -280, 64, 11), PD(PR_PIPE, 0, 1, 360, 70, 12), PD(PR_CONSOLE, 0, 9, 0, 40, 10), PD(PR_PIPE, 0, 9, -1180, 74, 12), PD(PR_PIPE, 0, 1, 1180, 74, 12), PD(-1, 0, 0, 0, 0, 0) },
    /* 2 Theed Generator */ { PD(PR_PILLAR, 1, 8, -900, 60, 12), PD(PR_PILLAR, 1, 8, 900, 60, 12), PD(PR_PILLAR, 1, 8, -280, 82, 11), PD(PR_PILLAR, 1, 8, 280, 82, 11), PD(PR_BANNER, 0, 8, -560, 52, 10), PD(PR_BANNER, 0, 8, 560, 52, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 3 Mustafar */ { PD(PR_ROCK, 1, 4, -900, 64, 13), PD(PR_SPIRE, 1, 9, 880, 90, 12), PD(PR_PIPE, 0, 12, 380, 66, 11), PD(PR_ROCK, 0, 12, -300, 54, 11), PD(PR_CRYSTAL, 0, 19, 140, 70, 10), PD(PR_ROCK, 1, 12, 1300, 70, 12), PD(-1, 0, 0, 0, 0, 0) },
    /* 4 Hoth */ { PD(PR_WALKER, 0, 1, -350, 112, 9), PD(PR_CRYSTAL, 0, 5, -980, 56, 11), PD(PR_CRYSTAL, 0, 5, 960, 58, 12), PD(PR_ROCK, 1, 5, 420, 78, 12), PD(PR_TURRET, 0, 1, 800, 46, 10), PD(PR_ROCK, 0, 5, -1300, 72, 11), PD(-1, 0, 0, 0, 0, 0) },
    /* 5 Cloud City */ { PD(PR_LAMP, 0, 13, -900, 44, 11), PD(PR_LAMP, 0, 13, 900, 44, 11), PD(PR_SPIRE, 0, 13, -420, 96, 11), PD(PR_SPIRE, 1, 13, 480, 100, 12), PD(PR_BANNER, 0, 13, 0, 58, 10), PD(PR_PIPE, 0, 13, -1250, 70, 11), PD(-1, 0, 0, 0, 0, 0) },
    /* 6 Tatooine */ { PD(PR_VAPOR, 0, 6, -860, 50, 11), PD(PR_DOME, 1, 6, -240, 92, 11), PD(PR_VAPOR, 0, 6, 520, 46, 12), PD(PR_TENT, 0, 6, 960, 56, 11), PD(PR_ROCK, 1, 6, 1380, 80, 12), PD(PR_ROCK, 0, 6, -1300, 70, 11), PD(-1, 0, 0, 0, 0, 0) },
    /* 7 Endor Forest */ { PD(PR_TREE, 2, 11, -980, 76, 12), PD(PR_TREE, 2, 11, 1000, 80, 13), PD(PR_TENT, 1, 3, -260, 64, 10), PD(PR_TORCH, 0, 2, 420, 40, 10), PD(PR_TORCH, 0, 2, -620, 40, 10), PD(PR_ROCK, 0, 2, 720, 56, 11), PD(PR_TREE, 0, 3, 130, 106, 11), PD(-1, 0, 0, 0, 0, 0) },
    /* 8 Geonosis Arena */ { PD(PR_ROCK, 1, 7, -1000, 66, 14), PD(PR_ROCK, 1, 7, 1020, 70, 13), PD(PR_PILLAR, 1, 7, -420, 58, 11), PD(PR_PILLAR, 0, 7, 460, 58, 11), PD(PR_TURRET, 0, 9, 0, 44, 10), PD(PR_CONSOLE, 0, 7, 800, 42, 10), PD(PR_ROCK, 0, 7, -1380, 84, 12), PD(-1, 0, 0, 0, 0, 0) },
    /* 9 Kamino */ { PD(PR_SPIRE, 1, 16, -880, 80, 12), PD(PR_SPIRE, 0, 16, -120, 104, 12), PD(PR_SPIRE, 1, 16, 760, 86, 12), PD(PR_LAMP, 0, 16, -520, 40, 10), PD(PR_LAMP, 0, 16, 480, 40, 10), PD(PR_CONSOLE, 0, 16, 1180, 56, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 10 Coruscant Skyline */ { PD(PR_SPIRE, 1, 1, -900, 96, 12), PD(PR_SPIRE, 1, 15, -300, 108, 13), PD(PR_SPIRE, 0, 1, 360, 90, 12), PD(PR_SPIRE, 1, 15, 960, 100, 12), PD(PR_LAMP, 0, 15, -620, 40, 10), PD(PR_LAMP, 0, 15, 640, 40, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 11 Naboo Palace */ { PD(PR_PILLAR, 1, 8, -1000, 56, 12), PD(PR_PILLAR, 1, 8, 1000, 56, 12), PD(PR_DOME, 1, 8, -420, 100, 12), PD(PR_DOME, 0, 8, 520, 104, 12), PD(PR_BANNER, 0, 8, -560, 50, 10), PD(PR_BANNER, 0, 8, 620, 50, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 12 Kashyyyk */ { PD(PR_TREE, 2, 3, -960, 70, 14), PD(PR_TREE, 2, 3, 980, 74, 14), PD(PR_TREE, 2, 11, 20, 110, 13), PD(PR_TENT, 1, 2, -420, 56, 10), PD(PR_TORCH, 0, 2, 430, 40, 10), PD(PR_ROCK, 0, 2, 780, 54, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 13 Jedha */ { PD(PR_ARCH, 0, 6, -420, 70, 11), PD(PR_ARCH, 1, 6, 760, 62, 11), PD(PR_CRYSTAL, 0, 18, -1000, 56, 10), PD(PR_TORCH, 0, 6, 120, 38, 10), PD(PR_TORCH, 0, 6, -1180, 40, 10), PD(PR_ROCK, 1, 6, 1300, 78, 12), PD(-1, 0, 0, 0, 0, 0) },
    /* 14 Dagobah */ { PD(PR_DEADTREE, 0, 14, -980, 62, 12), PD(PR_DEADTREE, 1, 14, 960, 66, 12), PD(PR_DEADTREE, 1, 14, -380, 92, 13), PD(PR_DEADTREE, 0, 14, 420, 96, 12), PD(PR_TENT, 0, 14, 40, 66, 10), PD(PR_ROCK, 0, 14, -1300, 60, 11), PD(PR_ROCK, 0, 14, 1280, 64, 11) },
    /* 15 Sail Barge */ { PD(PR_MAST, 0, 6, -80, 56, 11), PD(PR_CRATE, 1, 2, -700, 38, 10), PD(PR_CRATE, 0, 2, 640, 38, 10), PD(PR_TURRET, 1, 2, 1000, 44, 10), PD(PR_LAMP, 0, 2, -1000, 40, 10), PD(PR_CRATE, 0, 2, 1260, 54, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 16 Yavin 4 */ { PD(PR_PYRAMID, 0, 11, -280, 104, 13), PD(PR_TREE, 0, 3, -1020, 66, 12), PD(PR_TREE, 0, 3, 1000, 70, 12), PD(PR_TREE, 1, 11, 560, 96, 11), PD(PR_TORCH, 0, 0, -640, 40, 10), PD(PR_TORCH, 0, 0, 380, 40, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 17 Scarif */ { PD(PR_TREE, 3, 6, -940, 60, 12), PD(PR_TREE, 3, 6, 980, 64, 12), PD(PR_TREE, 3, 6, 320, 96, 11), PD(PR_CONSOLE, 0, 1, -320, 44, 10), PD(PR_TURRET, 0, 9, 700, 50, 10), PD(PR_ROCK, 0, 6, -1300, 70, 11), PD(-1, 0, 0, 0, 0, 0) },
    /* 18 Starkiller Base */ { PD(PR_SPIRE, 1, 9, -900, 92, 12), PD(PR_SPIRE, 1, 9, 880, 96, 12), PD(PR_TURRET, 0, 9, -420, 48, 11), PD(PR_TURRET, 1, 9, 420, 48, 11), PD(PR_CONSOLE, 0, 9, 0, 40, 10), PD(PR_PIPE, 0, 1, -1250, 72, 11), PD(-1, 0, 0, 0, 0, 0) },
    /* 19 Takodana */ { PD(PR_ARCH, 0, 0, -300, 72, 11), PD(PR_PILLAR, 1, 0, 700, 52, 11), PD(PR_ARCH, 1, 0, 1100, 60, 11), PD(PR_TREE, 0, 3, -1000, 76, 12), PD(PR_TREE, 1, 11, 400, 100, 12), PD(PR_TORCH, 0, 0, -640, 38, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 20 Mandalore */ { PD(PR_DOME, 1, 15, -760, 96, 12), PD(PR_DOME, 0, 15, 640, 100, 12), PD(PR_SPIRE, 0, 15, 0, 108, 12), PD(PR_BANNER, 0, 17, -480, 50, 10), PD(PR_BANNER, 0, 17, 420, 50, 10), PD(PR_LAMP, 0, 15, 980, 42, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 21 Exegol */ { PD(PR_CRYSTAL, 0, 19, -980, 62, 12), PD(PR_CRYSTAL, 0, 10, 960, 64, 13), PD(PR_ARCH, 1, 10, -80, 86, 11), PD(PR_SPIRE, 0, 10, 520, 100, 12), PD(PR_TORCH, 0, 10, -480, 40, 10), PD(PR_TORCH, 0, 10, 700, 40, 10), PD(PR_ROCK, 1, 10, -1350, 74, 12) },
    /* 22 Jedi Temple */ { PD(PR_PILLAR, 1, 8, -900, 60, 12), PD(PR_PILLAR, 1, 8, 900, 60, 12), PD(PR_PILLAR, 1, 8, -300, 84, 11), PD(PR_PILLAR, 1, 8, 300, 84, 11), PD(PR_BANNER, 0, 8, -600, 50, 10), PD(PR_BANNER, 0, 8, 600, 50, 10), PD(PR_LAMP, 0, 8, 0, 46, 9), PD(-1, 0, 0, 0, 0, 0) },
    /* 23 Order 66 */ { PD(PR_PILLAR, 1, 4, -900, 58, 12), PD(PR_PILLAR, 1, 4, 900, 58, 12), PD(PR_PILLAR, 1, 4, -300, 80, 11), PD(PR_PILLAR, 1, 4, 300, 80, 11), PD(PR_TORCH, 0, 12, -640, 42, 10), PD(PR_TORCH, 0, 12, 640, 42, 10), PD(PR_ROCK, 1, 4, -1400, 84, 11), PD(-1, 0, 0, 0, 0, 0) },
    /* 24 Chancellor's Office */ { PD(PR_PILLAR, 1, 17, -900, 56, 12), PD(PR_PILLAR, 1, 17, 900, 56, 12), PD(PR_LAMP, 0, 17, -520, 40, 11), PD(PR_LAMP, 0, 17, 520, 40, 11), PD(PR_CONSOLE, 0, 17, 0, 44, 10), PD(PR_BANNER, 0, 17, -260, 50, 10), PD(PR_BANNER, 0, 17, 260, 50, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 25 Senate Chamber */ { PD(PR_SPIRE, 1, 15, -900, 88, 12), PD(PR_SPIRE, 1, 15, 900, 88, 12), PD(PR_CONSOLE, 0, 15, 0, 44, 11), PD(PR_LAMP, 0, 16, -520, 40, 10), PD(PR_LAMP, 0, 16, 520, 40, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 26 Throne Room */ { PD(PR_PILLAR, 1, 9, -900, 62, 12), PD(PR_PILLAR, 1, 9, 900, 62, 12), PD(PR_PILLAR, 1, 9, -420, 82, 11), PD(PR_PILLAR, 1, 9, 420, 82, 11), PD(PR_CONSOLE, 0, 9, 0, 40, 10), PD(PR_TORCH, 0, 12, -660, 40, 10), PD(PR_TORCH, 0, 12, 660, 40, 10), PD(-1, 0, 0, 0, 0, 0) },
    /* 27 Reactor Shaft */ { PD(PR_PIPE, 0, 13, -900, 66, 12), PD(PR_PIPE, 0, 13, 900, 66, 12), PD(PR_SPIRE, 0, 13, -360, 96, 11), PD(PR_SPIRE, 1, 13, 380, 100, 12), PD(PR_LAMP, 0, 13, -560, 42, 10), PD(PR_LAMP, 0, 13, 560, 42, 10), PD(-1, 0, 0, 0, 0, 0) } };
static void draw_props(const Match *m) {
    if (m->nplat < 1) return; const Plat *pl = &m->plat[0]; const PropDef *tab = PROPS[m->stage]; float k = zoom / 0.5f; int fast = model_is_fast(); int ground = SY(pl->y - pl->h / 2);
    for (int i = 0; i < 8; i++) {
        const PropDef *d = &tab[i]; if (d->kind < 0) break; if (fast && i >= 3) break;
        int x = SX(pl->x + d->x * 0.001f * pl->w * 0.5f); if (x < -130 || x > TOP_W + 130) continue;
        model_prop(d->kind, d->var, x, ground, k, m->frame, PAL[(int)d->pal][0], PAL[(int)d->pal][1], d->s10 * 0.062f, (float)d->z * 0.62f);
    }
}

/* ---- fighters ---- */
static u32 blade_col(const Fighter *f) { unsigned char b[3]; fighter_blade(f, b); return RGB(b[0], b[1], b[2]); }


/* ---- interactive props (crates, barrels, stone blocks) and the Force ---------------------------------------------------------------------------- */
__attribute__((unused)) static void rquad(int cx, int cy, float hw, float hh, float rot, float u0, float v0, float u1, float v1, u32 c) {   /* a rectangle in the prop's own (rotated) space, u/v in -1..1 */
    float cs = cosf(rot), sn = sinf(rot); float us[4] = { u0, u1, u1, u0 }, vs[4] = { v0, v0, v1, v1 }; int x[4], y[4];
    for (int k = 0; k < 4; k++) { float a = us[k] * hw, b = vs[k] * hh; x[k] = cx + (int)lroundf(a * cs - b * sn); y[k] = cy + (int)lroundf(a * sn + b * cs); }
    gfx_tri(x[0], y[0], x[1], y[1], x[2], y[2], c); gfx_tri(x[0], y[0], x[2], y[2], x[3], y[3], c);
}
static void draw_one_prop(const Prop *p, int frame) {
    model_prop_obj(p->kind, (float)SX(p->x), (float)SY(p->y), zoom, p->rot, p->w, p->h, p->state == 3, p->hp, frame);
}
/* ---- scorch marks: blaster burns, soot, saber trails and slash lines ---- */
static void soot_blob(int cx, int cy, int rx, int ry, u32 col) {
    if (rx < 1) rx = 1; if (ry < 1) ry = 1;
    for (int dy = -ry; dy <= ry; dy++) { float t = (float)dy / ry; int hw = (int)(rx * sqrtf(1.0f - t * t) + 0.5f); if (hw > 0) gfx_rect(cx - hw, cy + dy, hw * 2, 1, col); }
}
static void draw_marks(const Match *m) {
    for (int k = 0; k < MAX_MARK; k++) { const Mark *q = &m->mark[k]; if (!q->alive) continue;
        float t = (float)q->age / q->life, fade = t > 0.7f ? 1.0f - (t - 0.7f) / 0.3f : 1.0f; float heat = 1.0f - q->age / 40.0f; if (heat < 0) heat = 0;
        int cx = SX(q->x), cy = SY(q->y), a = (int)(170 * fade); int wall = q->rot > 1.0f; u32 hot = RGB(q->r, q->g, q->b);
        if (cx < -60 || cx > TOP_W + 60) continue;
        int rx = slm(q->size * 0.5f), ry = slm(q->size * 0.5f * (wall ? 1.0f : 0.42f)); if (wall) { int tt = rx; rx = ry; ry = tt; }
        switch (q->kind) {
        case 0: soot_blob(cx, cy, rx, ry, RGBA(16, 14, 14, a * 3 / 4)); soot_blob(cx, cy, (rx * 2) / 3, (ry * 2) / 3, RGBA(0, 0, 0, a));
                for (int s2 = 0; s2 < 5; s2++) { float an = s2 * 1.2566f + q->x; gfx_line(cx, cy, cx + (int)(cosf(an) * rx * 1.5f), cy + (int)(sinf(an) * ry * 1.5f), RGBA(20, 16, 16, a / 2)); }
                if (heat > 0) model_glow((float)cx, (float)cy, (float)slm(q->size * 0.9f), hot, (int)(190 * heat)); break;
        case 1: { int hl = slm(q->size); u32 ch = RGBA(10, 8, 8, a * 3 / 4); gfx_rect(cx - hl, cy - 1, hl * 2, 2, ch);
                if (heat > 0) { u32 gl = RGBA((int)(q->r * heat + 40 * (1 - heat)), (int)(q->g * heat + 30 * (1 - heat)), (int)(q->b * heat + 30 * (1 - heat)), (int)(230 * heat)); gfx_rect(cx - hl, cy - 1, hl * 2, 2, gl); model_glow((float)cx, (float)cy, (float)(hl + 3), hot, (int)(130 * heat)); } } break;
        case 2: soot_blob(cx, cy, slm(q->size * 0.9f) * (wall ? 1 : 1), (int)(slm(q->size * 0.9f) * (wall ? 1.0f : 0.3f)), RGBA(12, 10, 10, a * 3 / 4));
                for (int s2 = -2; s2 <= 2; s2++) gfx_line(cx + s2 * slm(q->size * 0.3f), cy, cx + s2 * slm(q->size * 0.5f), cy - slm(q->size * (0.5f - 0.08f * (s2 < 0 ? -s2 : s2))), RGBA(20, 16, 16, a / 2));
                if (heat > 0) model_glow((float)cx, (float)cy, (float)slm(q->size * 1.3f), RGB(255, 150, 60), (int)(150 * heat)); break;
        default: { int hl = slm(q->size * 0.5f); gfx_line(cx, cy - hl, cx, cy + hl, RGBA(16, 12, 10, a)); if (heat > 0) { gfx_line(cx, cy - hl, cx, cy + hl, RGBA(255, 190, 90, (int)(220 * heat))); model_glow((float)cx, (float)cy, (float)hl, RGB(255, 170, 70), (int)(110 * heat)); } } break;
        }
    }
}
static void draw_arena_props(const Match *m) {
    for (int j = 0; j < MAX_PROP; j++) { const Prop *p = &m->prop[j]; if (!p->alive) continue;
        if (p->state == 2) for (int t = 3; t >= 1; t--) { Prop q = *p; q.x -= p->vx * 0.012f * t; q.y -= p->vy * 0.012f * t; int cx = SX(q.x), cy = SY(q.y); gfx_circle(cx, cy, slm(q.w * 0.4f), RGBA(150, 200, 255, 26 * (4 - t))); }
        draw_one_prop(p, m->frame);
        if (p->state == 1 || p->state == 2) { int cx = SX(p->x), cy = SY(p->y); float pu = 0.5f + 0.5f * sinf(m->frame * 0.3f);
            gfx_circle(cx, cy, slm(p->w * 0.75f + 3 * pu), RGBA(120, 190, 255, 40)); gfx_circle(cx, cy, slm(p->w * 0.55f), RGBA(190, 230, 255, 28)); }
    }
}
static void draw_force_fx(const Match *m) {
    for (int i = 0; i < m->n; i++) { const Fighter *f = &m->f[i]; if (!f->alive) continue;
        int cx = SX(f->x), cy = SY(f->y - 8);
        if (f->held_prop) { const Prop *p = &m->prop[f->held_prop - 1]; int px = SX(p->x), py = SY(p->y);
            gfx_line(cx, cy - slm(10), px, py, RGBA(150, 210, 255, 150)); gfx_line(cx + 1, cy - slm(10), px + 1, py, RGBA(220, 240, 255, 90));
            gfx_circle(cx, cy - slm(10), slm(5), RGBA(170, 220, 255, 120)); }
        if (f->force_fx > 0) { float t = 1.0f - f->force_fx / 16.0f; if (t < 0) t = 0; int fc = f->facing;
            if (f->force_k == 2) { gfx_circle(cx + fc * slm(16), cy - slm(6), slm(10 + 26 * t), RGBA(150, 210, 255, (int)(110 * (1 - t)))); continue; }
            for (int w = 0; w < 3; w++) { float rad = f->force_k == 0 ? 26 + 190 * t + w * 22 : 230 - 200 * t - w * 22; if (rad < 10) continue; int a = (int)(190 * (1 - t) * (1 - w * 0.25f)); if (a < 8) continue;
                int px0 = 0, py0 = 0, have = 0;
                for (int s = -3; s <= 3; s++) { float an = s * 0.22f; int px1, py1;
                    if (f->force_k == 0) { px1 = cx + fc * (int)(cosf(an) * rad * zoom) + fc * slm(12); py1 = cy + (int)(sinf(an) * rad * zoom * 0.9f); }
                    else { px1 = cx + (int)(cosf(an * 2.4f) * rad * zoom) * (s & 1 ? 1 : 1) * fc + 0; py1 = cy + (int)(sinf(an * 2.4f) * rad * zoom * 0.9f); }
                    if (have) { gfx_line(px0, py0, px1, py1, RGBA(170, 220, 255, a)); gfx_line(px0, py0 + 1, px1, py1 + 1, RGBA(230, 245, 255, a / 2)); }
                    px0 = px1; py0 = py1; have = 1; } } }
    }
}

static void draw_fighter(const Match *m, int i) {
    const Fighter *f = &m->f[i]; if (!f->alive) return;
    int fr = render_frame_for(m, i); float k = zoom / 0.5f * MODEL_VIS; if (k < 0.2f) k = 0.2f;
    int cut = starts_cut(f->preset, f->skin) ? 2 : f->saber_cut;
    { const Pose *tp = model_pose(f->preset, fr); int calm = (fr == FR_IDLE0 || fr == FR_IDLE1);
      if (m->frame <= 1) { pose_to_floats(tp, pose_f[i]); memset(pose_v[i], 0, sizeof pose_v[i]); }
      pose_spring(i, tp, calm ? 0.12f : 0.34f, calm ? 0.50f : 0.52f); floats_to_pose(pose_f[i], &cur_pose[i], tp); }
    Pose pp = cur_pose[i];
    { float tt = (float)m->frame + i * 37.0f; int idle = (fr == FR_IDLE0 || fr == FR_IDLE1) && f->on_floor && !f->frozen; float br = sinf(tt * 0.078f);
      if (idle) { pp.hy += br * 0.6f; pp.lean += br * 0.6f + sinf(tt * 0.021f) * 0.8f; pp.htilt += sinf(tt * 0.033f) * 1.4f; pp.hx += sinf(tt * 0.017f) * 0.5f; pp.armF[0] += (short)lroundf(br * 2.4f); pp.armB[0] -= (short)lroundf(br * 2.0f); pp.armF[1] += (short)lroundf(br * 1.6f); }
      else if (f->on_floor && fabsf(f->vx) > 30.0f) {                                              /* run cycle: pelvis bobs twice per stride, arms counter-swing the legs, the head stays level */
          float ph = stride_ph[i], sp = fminf(fabsf(f->vx) / 400.0f, 1.0f);
          pp.hy += -fabsf(cosf(ph)) * 1.5f * sp + 0.6f * sp; pp.armF[0] += (short)lroundf(sinf(ph) * 9.0f * sp); pp.armF[1] -= (short)lroundf(sinf(ph) * 9.0f * sp);
          pp.armB[0] += (short)lroundf(sinf(ph) * 5.0f * sp); pp.armB[1] -= (short)lroundf(sinf(ph) * 5.0f * sp); pp.lean += sinf(ph * 2.0f) * 0.8f * sp; pp.htilt -= (pp.lean - cur_pose[i].lean) * 0.6f; }
      if (f->has_atk && f->attack_frames < f->cur.startup && f->cur.startup > 0) {                  /* anticipation: the body coils back before a strike */
          float u = (float)f->attack_frames / f->cur.startup, w = sinf(u * 3.14159f); pp.lean -= w * 4.0f; pp.hx -= w * 1.6f; pp.hy += w * 0.5f; }
      float dv = acc_x[i] * f->facing * 0.05f; if (dv > 5) dv = 5; if (dv < -5) dv = -5; pp.htilt -= dv;
      float vl = f->vx * f->facing / 520.0f; if (vl > 1) vl = 1; if (vl < -1) vl = -1; pp.lean += vl * 2.6f;
      if (!f->on_floor) { float vv = f->vy / 800.0f; if (vv > 1) vv = 1; if (vv < -1) vv = -1; pp.lean += vv * 3.0f; pp.htilt -= vv * 2.0f; }
      if (land_t[i] > 0) { float u = land_t[i] / 8.0f; pp.hy += u * 2.4f; pp.lean += u * 6.0f; pp.htilt -= u * 4.0f; }
      if (f->hurt_flash > 0) { float u = f->hurt_flash / 10.0f; if (u > 1) u = 1; pp.htilt += frnd() * 3.0f * u; pp.lean += (f->vx * f->facing > 0 ? 5.0f : -8.0f) * u; pp.hy += 1.0f * u; } }                  /* hit snap: thrown back or pitched forward, then the spring settles it */
    int foot_y = SY(f->y + fighter_hh(f)), cx = SX(f->x);
    u32 tint = WHITE;
    if (f->oil_t > 0) tint = RGB(118, 104, 94);                                     /* slick with oil */
    if (f->invuln > 0 && f->state != ST_DODGE && (m->frame / 3) % 2) tint = RGBA(255, 255, 255, 110);
    if (f->state == ST_DODGE) tint = RGBA(255, 255, 255, 130);
    if (f->hurt_flash > 3) tint = RGB(255, 120, 120);
    if (f->hitstop > 0 && f->hurt_flash == 0 && f->has_atk) tint = RGB(255, 255, 220);
    if (f->frozen) tint = RGB(190, 170, 150);
    model_set_shadow(f->on_floor && f->state != ST_LEDGE);
    { int jet = f->jet, arm = 0; if (f->preset == 30 && f->ign_t > 0 && jet > 0) jet = 3;                                            /* R2 roaring over burning oil */
      if (f->has_atk && (f->cur.fx == FX_ZAP || f->cur.fx == FX_LIGHTNING || f->cur.stun > 0)) {                                                                  /* the tool arm only exists during shock attacks */
          int t = f->attack_frames, su = f->cur.startup > 4 ? f->cur.startup : 4, end = f->cur.startup + f->cur.active + f->cur.endlag; float e = t / (su * 0.7f); if (e > 1) e = 1; if (end - t < 8) e = e < (end - t) / 8.0f ? e : (end - t) / 8.0f; if (e > 0) arm = (int)(e * 100.0f) + 1; }
      model_set_jet(jet); model_set_arm(arm);
      model_set_roll(f->preset == 42 && f->on_floor && fabsf(f->vx) > 150.0f);                                                 /* Droideka rolls in wheel form when it runs */
      model_draw(f->preset, f->skin, cut, &pp, cx, foot_y, k, f->facing < 0, tint, m->frame);
      model_set_jet(0); model_set_arm(0); model_set_roll(0); }
    model_set_shadow(0);
    float hw = fighter_hw(f), hh = fighter_hh(f);
    if (f->frozen) { gfx_rect(SX(f->x - hw - 4), SY(f->y - hh - 2), SL(hw * 2 + 8), SL(hh * 2 + 4), RGBA(255, 150, 60, 110)); gfx_rect(SX(f->x - hw - 4), SY(f->y - hh - 2), SL(hw * 2 + 8), 1, RGB(255, 210, 120)); }
    if (f->state == ST_SHIELD && attack_is_blade_weapon(f)) {                                       /* a saber guard: the blade sweeps an arc in front instead of a bubble */
        u32 bc = blade_col(f); int ccx = SX(f->x), ccy = SY(f->y - 4), rr = slm(hw * 1.7f), al = 90 + (int)(110 * f->shield_hp / 100.0f); int ready = f->shield_age <= 8, fl = f->parry_t > 0;
        for (int a = -9; a < 9; a++) { float t0 = a * 0.11f, t1 = (a + 1) * 0.11f;
            int x0 = ccx + (int)(f->facing * cosf(t0) * rr), y0 = ccy + (int)(sinf(t0) * rr), x1 = ccx + (int)(f->facing * cosf(t1) * rr), y1 = ccy + (int)(sinf(t1) * rr);
            gfx_line(x0, y0, x1, y1, RGBA(COL_R(bc), COL_G(bc), COL_B(bc), al)); gfx_line(x0 + f->facing, y0, x1 + f->facing, y1, RGBA(COL_R(bc), COL_G(bc), COL_B(bc), al / 2));
            if (ready || fl) gfx_line(x0 + f->facing * 2, y0, x1 + f->facing * 2, y1, RGBA(255, 255, 255, fl ? 230 : 150)); }
        model_glow((float)(ccx + f->facing * rr), (float)ccy, (float)slm(hw * 0.9f), bc, fl ? 200 : 90);
    } else if (f->state == ST_SHIELD || f->state == ST_COUNTER) {
        float r = f->state == ST_SHIELD ? hw * 1.9f * (0.45f + 0.55f * f->shield_hp / 100.0f) : hw * 2.0f;
        u32 c = f->state == ST_SHIELD ? RGB(90, 200, 255) : RGB(255, 210, 90); int rr = slm(r), ccx = SX(f->x), ccy = SY(f->y);
        gfx_circle(ccx, ccy, rr, RGBA(COL_R(c), COL_G(c), COL_B(c), 60));
        int pts = 20; for (int a = 0; a < pts; a++) { float t0 = a * 6.2831853f / pts, t1 = (a + 1) * 6.2831853f / pts;
            gfx_line(ccx + (int)(cosf(t0) * rr), ccy + (int)(sinf(t0) * rr), ccx + (int)(cosf(t1) * rr), ccy + (int)(sinf(t1) * rr), RGBA(COL_R(c), COL_G(c), COL_B(c), 200)); }
    }
    if (fighter_has_jet(f) && f->fuel < 99.0f && f->stocks > 0) {                                  /* jetpack fuel bar */
        int bw = 22, bx0 = cx - bw / 2, by0 = SY(f->y - hh) - 9; gfx_rect(bx0 - 1, by0 - 1, bw + 2, 4, RGBA(0, 0, 0, 150));
        gfx_rect(bx0, by0, (int)(bw * f->fuel / 100.0f), 2, f->fuel < 25.0f ? RGB(255, 80, 60) : RGB(255, 170, 50));
    }
    if (f->state == ST_BROKEN) for (int a = 0; a < 3; a++) { float t = m->frame * 0.15f + a * 2.09f; gfx_rect(cx + (int)(cosf(t) * 8), SY(f->y - hh) - 6 + (int)(sinf(t) * 2), 3, 3, GOLD); }
    if (f->invuln > 40 && f->stocks > 0 && f->hitstun == 0 && f->state == ST_NORMAL && f->y < 480)     /* respawn halo + platform */
        gfx_rect(SX(f->x - 34), SY(f->y + hh + 3), SL(68), 2, RGBA(160, 220, 255, 190));
    /* name tag */
    char tag[8]; if (f->is_cpu) snprintf(tag, sizeof tag, "CP%d", i + 1); else snprintf(tag, sizeof tag, "P%d", i + 1);
    int ty = SY(f->y - hh) - 14; ui_text_c(cx, ty - 2, tag, PCOL[i], 1); gfx_tri(cx - 3, ty + 11, cx + 3, ty + 11, cx, ty + 15, PCOL[i]);
}


/* ---- Final Smash ships and cinematic extras ---------------------------------------------------------------- */
#define PX(dx) SX(wx + dir * (dx))
#define PY(dy) SY(wy + (dy))
static void draw_ship(int kind, float wx, float wy, int dir, int fr) {
    int fl = (fr / 2) % 2;
    switch (kind) {
    case SH_FALCON: {
        gfx_circle(PX(0), PY(0), slm(38), RGB(150, 152, 150)); gfx_circle(PX(-2), PY(-2), slm(33), RGB(205, 205, 196)); gfx_circle(PX(-6), PY(-4), slm(14), RGB(168, 168, 160));
        gfx_tri(PX(24), PY(-15), PX(78), PY(-9), PX(24), PY(-3), RGB(190, 190, 182)); gfx_tri(PX(24), PY(15), PX(78), PY(9), PX(24), PY(3), RGB(190, 190, 182));
        gfx_circle(PX(14), PY(22), slm(8), RGB(120, 120, 126)); gfx_circle(PX(14), PY(22), slm(4), RGB(150, 210, 255));
        gfx_rect(PX(-44) - (dir > 0 ? slm(8) : 0), PY(-12), slm(8), slm(24), fl ? RGB(120, 190, 255) : RGB(70, 140, 255)); break; }
    case SH_GUNSHIP: {
        gfx_tri(PX(-60), PY(-18), PX(62), PY(2), PX(-60), PY(20), RGB(214, 216, 224)); gfx_tri(PX(-60), PY(-18), PX(-10), PY(-6), PX(-60), PY(-6), RGB(196, 60, 60));
        gfx_tri(PX(-30), PY(-18), PX(-8), PY(-44), PX(6), PY(-18), RGB(180, 184, 196)); gfx_tri(PX(-30), PY(20), PX(-8), PY(42), PX(6), PY(20), RGB(160, 164, 176));
        gfx_rect(PX(40) - (dir > 0 ? 0 : slm(14)), PY(-6), slm(14), slm(5), RGB(90, 150, 220)); gfx_circle(PX(-64), PY(0), slm(7), fl ? RGB(255, 180, 90) : RGB(255, 120, 50)); break; }
    case SH_SLAVE1: {
        gfx_rect(PX(-16) - slm(0), PY(-34), slm(34), slm(68), RGB(86, 98, 80)); gfx_rect(PX(-6), PY(-34), slm(10), slm(68), RGB(120, 134, 108));
        gfx_circle(PX(0), PY(-14), slm(10), RGB(30, 40, 60)); gfx_circle(PX(0), PY(-14), slm(5), RGB(120, 200, 255));
        gfx_tri(PX(-18), PY(-10), PX(-44), PY(8), PX(-18), PY(26), RGB(70, 82, 66)); gfx_circle(PX(0), PY(40), slm(7), fl ? RGB(255, 170, 70) : RGB(255, 110, 40)); break; }
    case SH_N1: {
        gfx_tri(PX(-56), PY(-9), PX(84), PY(0), PX(-56), PY(9), RGB(255, 226, 120)); gfx_circle(PX(-50), PY(0), slm(9), RGB(210, 214, 220));
        gfx_circle(PX(22), PY(-2), slm(6), RGB(40, 60, 90)); gfx_tri(PX(-46), PY(-8), PX(-70), PY(-26), PX(-30), PY(-8), RGB(230, 200, 100)); gfx_tri(PX(-46), PY(8), PX(-70), PY(26), PX(-30), PY(8), RGB(230, 200, 100));
        gfx_circle(PX(-62), PY(0), slm(5), fl ? RGB(255, 190, 90) : RGB(255, 130, 60)); break; }
    case SH_CRUISER: {
        gfx_rect(PX(-130) + (dir > 0 ? 0 : slm(0)), PY(-24), slm(260) * 1, slm(48), RGB(170, 176, 190)); gfx_rect(PX(-130), PY(-24), slm(260), slm(8), RGB(204, 208, 222));
        gfx_tri(PX(130), PY(-24), PX(190), PY(0), PX(130), PY(24), RGB(150, 156, 172)); gfx_rect(PX(-30), PY(-46), slm(60), slm(24), RGB(150, 156, 172)); gfx_rect(PX(-20), PY(-40), slm(10), slm(6), RGB(120, 210, 255));
        for (int k = 0; k < 6; k++) gfx_rect(PX(-110 + k * 36), PY(2), slm(6), slm(5), RGB(240, 220, 120));
        gfx_rect(PX(-146), PY(-16), slm(16), slm(32), fl ? RGB(120, 190, 255) : RGB(70, 130, 255)); break; }
    case SH_XWING: {
        gfx_tri(PX(-32), PY(-4), PX(40), PY(0), PX(-32), PY(4), RGB(214, 214, 220)); for (int s = -1; s <= 1; s += 2) { gfx_line(PX(-26), PY(s * 3), PX(-6), PY(s * 22), RGB(190, 190, 200)); gfx_line(PX(-26), PY(s * 3 + 1), PX(-6), PY(s * 22 + 1), RGB(190, 190, 200)); gfx_rect(PX(-10), PY(s * 22), slm(24), slm(3), RGB(196, 70, 60)); }
        gfx_circle(PX(-34), PY(0), slm(4), fl ? RGB(255, 190, 90) : RGB(255, 130, 60)); break; }
    case SH_TIE: {
        gfx_circle(PX(0), PY(0), slm(10), RGB(70, 74, 84)); gfx_circle(PX(0), PY(0), slm(5), RGB(40, 120, 150)); gfx_rect(PX(-3), PY(-24), slm(6), slm(48), RGB(60, 64, 74)); gfx_rect(PX(-22), PY(-26), slm(4), slm(52), RGB(50, 54, 64)); gfx_rect(PX(18), PY(-26), slm(4), slm(52), RGB(50, 54, 64)); break; }
    case SH_SPEEDER: {
        gfx_tri(PX(-24), PY(-5), PX(34), PY(0), PX(-24), PY(7), RGB(200, 170, 110)); gfx_rect(PX(-26), PY(-8), slm(14), slm(3), RGB(120, 90, 60)); gfx_circle(PX(-14), PY(-10), slm(6), RGB(150, 110, 70)); gfx_circle(PX(-28), PY(1), slm(3), fl ? RGB(255, 220, 140) : RGB(255, 150, 80)); break; }
    default: break;
    }
}
#undef PX
#undef PY

static void draw_final_extras(const Match *m) {
    int cine = 0; float cx = 0, cy = 0;
    for (int i = 0; i < m->n; i++) {
        const Fighter *f = &m->f[i]; if (!f->alive) continue;
        if (f->has_atk && f->cur.fs_kind == FSK_CINE && f->cine_t > 0) { cine = f->cine_t; cx = f->x + f->facing * 19.0f; cy = f->y; }
    }
    if (cine > 0) {                                                       /* rush-in cutscene: dim the arena, speed lines, flashes */
        int sxp = SX(cx), syp = SY(cy);
        gfx_rect(0, 0, TOP_W, TOP_H, RGBA(0, 0, 10, 150));
        for (int k = 0; k < 18; k++) { float ang = (k + (m->frame % 3) * 0.33f) * 0.349f + (cine / 7) * 0.2f; int len = 40 + (k * 37 + m->frame * 13) % 120;
            gfx_line(sxp + (int)(cosf(ang) * 30), syp + (int)(sinf(ang) * 30), sxp + (int)(cosf(ang) * (30 + len)), syp + (int)(sinf(ang) * (30 + len)), (k & 1) ? WHITE : RGBA(255, 230, 140, 200)); }
        if (cine % 6 < 2) gfx_circle(sxp, syp, 22 + (cine % 6) * 9, RGBA(255, 255, 255, 120));
    }
    for (int i = 0; i < m->n; i++) {
        const Fighter *f = &m->f[i]; if (!f->alive) continue;
        if (f->buff_kind == 4 && f->buff_t > 0) {                         /* super form aura */
            int r = slm(34 + 6 * sinf(m->frame * 0.3f)); const Preset *p = &PRESETS[f->preset]; u32 c = RGBA(p->blade[0] * 255 / 255, p->blade[1] * 255 / 255, p->blade[2] * 255 / 255, 70);
            c = RGBA(255, 120 + (m->frame * 5) % 100, 60, 80); gfx_circle(SX(f->x), SY(f->y - 4), r, c); gfx_circle(SX(f->x), SY(f->y - 4), r * 2 / 3, RGBA(255, 230, 160, 70));
        }
        if (!f->has_atk) continue; const Attack *a = &f->cur; int t = f->attack_frames;
        if (!a->fs) continue;
        if (a->fs_kind == FSK_VORTEX && t <= a->startup) {                 /* swirling rings that close in on the caster */
            for (int k = 0; k < 4; k++) { float u = 1.0f - fmodf((t + k * 11) / 44.0f, 1.0f); int r = slm(40 + 240 * u); u32 c = RGBA(255, 255, 255, (int)(40 + 120 * (1 - u)));
                for (int q = 0; q < 28; q++) { float ang = q * 0.2244f + t * 0.25f; gfx_rect(SX(f->x) + (int)(cosf(ang) * r), SY(f->y) + (int)(sinf(ang) * r * 0.7f), 2, 2, c); } }
            gfx_circle(SX(f->x), SY(f->y), slm(30), RGBA(0, 0, 0, 120));
        }
        if (a->fs_kind == FSK_STORM && t > a->startup && t <= a->startup + a->active) { if ((m->frame / 2) % 3 == 0) gfx_rect(0, 0, TOP_W, TOP_H, RGBA(190, 210, 255, 50)); }
        if (a->fs_kind == FSK_RAIN && a->ship && t < a->startup + a->active + 20) draw_ship(a->ship, 576 + sinf(m->frame * 0.05f) * 260, 30, 1, m->frame);
        if (a->fs_kind == FSK_SWARM && t >= a->startup && t < a->startup + a->active) for (int k = 0; k < 2; k++) draw_ship(a->ship, k ? 1180.0f - (t % 48) * 3.0f : -30.0f + (t % 48) * 3.0f, 160.0f + k * 220, k ? -1 : 1, m->frame);
        if (t < a->startup) { gfx_circle(SX(f->x), SY(f->y - 4), slm(20 + (a->startup - t) * 2), RGBA(255, 220, 120, 40 + (t % 4) * 10)); }
    }
}


#define tick_phase() g_frame
/* ---- items ---- */
void render_item_icon(int kind, int cx, int cy, int r) {
    if (r < 4) r = 4; int fl = 0;
    switch (kind) {
    case IT_BACTA: gfx_rect(cx - r * 2 / 3, cy - r, r * 4 / 3, r * 2, RGB(225, 240, 250)); gfx_rect(cx - r * 2 / 3, cy - r, r * 4 / 3, r / 3, RGB(130, 170, 200)); gfx_rect(cx - r / 5, cy - r / 2, r * 2 / 5, r, RGB(60, 200, 90)); gfx_rect(cx - r / 2, cy - r / 5, r, r * 2 / 5, RGB(60, 200, 90)); break;
    case IT_STIM: gfx_rect(cx - r, cy - r / 6, r * 2, r / 3 + 1, RGB(200, 205, 215)); gfx_rect(cx - r / 2, cy - r / 2, r, r, RGB(255, 220, 70)); gfx_rect(cx - r / 2, cy - r / 2, r, 2, WHITE); gfx_rect(cx + r, cy - r / 8, r / 2, 2, RGB(230, 230, 240)); break;
    case IT_SHIELD: gfx_circle(cx, cy, r, RGB(70, 150, 255)); gfx_circle(cx, cy, r * 2 / 3, RGB(20, 40, 110)); gfx_circle(cx, cy, r / 3, RGB(160, 220, 255)); break;
    case IT_CRYSTAL: gfx_tri(cx, cy - r, cx + r * 2 / 3, cy, cx, cy + r, RGB(90, 230, 255)); gfx_tri(cx, cy - r, cx - r * 2 / 3, cy, cx, cy + r, RGB(40, 150, 220)); gfx_line(cx, cy - r, cx, cy + r, WHITE); break;
    case IT_DETONATOR: gfx_circle(cx, cy, r, RGB(120, 124, 136)); gfx_circle(cx - r / 4, cy - r / 4, r / 2, RGB(170, 174, 186)); fl = (tick_phase() / 6) % 2; gfx_circle(cx + r / 4, cy + r / 6, r / 4 + 1, fl ? RGB(255, 80, 60) : RGB(140, 30, 30)); break;
    case IT_BLASTER: gfx_rect(cx - r, cy - r / 3, r * 2, r * 2 / 3, RGB(60, 62, 72)); gfx_rect(cx - r / 2, cy, r / 2, r, RGB(46, 48, 58)); gfx_rect(cx + r - 2, cy - r / 5, r / 3, r / 3, RGB(210, 214, 224)); gfx_rect(cx - r, cy - r / 3, r * 2, 1, RGB(150, 152, 165)); break;
    case IT_BAT: gfx_rect(cx - r, cy - r / 4, r / 2, r / 2 + 1, RGB(190, 194, 205)); gfx_rect(cx - r / 2, cy - r / 4 - 1, r * 3 / 2, r / 2 + 3, RGBA(255, 255, 140, 120)); gfx_rect(cx - r / 2, cy - r / 6, r * 3 / 2, r / 3 + 1, RGB(255, 250, 170)); break;
    case IT_MINE: gfx_circle(cx, cy, r, RGB(54, 58, 70)); gfx_circle(cx, cy, r * 2 / 3, RGB(80, 84, 98)); fl = (tick_phase() / 8) % 2; gfx_circle(cx, cy, r / 3 + 1, fl ? RGB(255, 70, 50) : RGB(120, 36, 30)); break;
    default: break;
    }
}
static void draw_items(const Match *m) {
    for (int k = 0; k < MAX_ITEMS; k++) {
        const Item *it = &m->item[k]; if (!it->alive) continue;
        if (it->life < 240 && (it->life / 6) % 2) continue;                       /* blinks before it vanishes */
        int falling = it->y < it->ty - 0.5f; float bob = falling ? 0.0f : sinf(it->age * 0.12f) * 4.0f; int cx = SX(it->x), cy = SY(it->y + bob), r = slm(13);
        if (falling) {                                                          /* a streak of light from the top of the screen, and a ring where it will land */
            gfx_rect(cx - 1, 0, 2, cy, RGBA(255, 232, 150, 90)); gfx_rect(cx - 2, cy - slm(44), 4, slm(44), RGBA(255, 255, 220, 120));
            int pr = slm(9) + (it->age / 3) % 6; gfx_circle(cx, SY(it->ty + 14), pr, RGBA(255, 232, 150, 70)); gfx_circle(cx, SY(it->ty + 14), pr / 2, RGBA(255, 255, 255, 60));
        }
        gfx_circle(cx, SY(it->ty + 14), slm(11), RGBA(0, 0, 0, falling ? 30 : 60));
        int sp = (it->age / 4) % 8; gfx_circle(cx, cy, r + 4, RGBA(255, 255, 255, 30 + sp * 4)); render_item_icon(it->kind, cx, cy, r);
    }
}

static void draw_attack_fx(const Match *m, int i) {
    const Fighter *f = &m->f[i]; if (!f->alive || !f->has_atk) return;
    const Attack *a = &f->cur; int t = f->attack_frames;
    if (!f->hit_active && !(t >= a->startup && t < a->startup + a->active)) return;
    float cxw = f->x + a->offx * f->facing, cyw = f->y + a->offy;
    if (a->fs && !a->has_proj && a->fs_kind != FSK_CINE && a->fs_kind != FSK_RAGE && a->fs_kind != FSK_STORM) {   /* Final Smash: pulsing field over the whole hit area */
        gfx_rect(SX(cxw - a->w / 2), SY(cyw - a->h / 2), SL(a->w), SL(a->h), RGBA(255, 210, 80, 60 + (m->frame / 3 % 2) * 40));
        gfx_rect(SX(cxw - a->w / 2), SY(cyw - a->h / 2), SL(a->w), 1, GOLD); gfx_rect(SX(cxw - a->w / 2), SY(cyw + a->h / 2), SL(a->w), 1, GOLD);
    }
    if (a->fs_kind == FSK_STORM) {
        for (int k = 0; k < m->n; k++) if (k != i && m->f[k].alive) {
            float tx = m->f[k].x, ty = m->f[k].y, sx0 = tx + frnd() * 30, sy0 = f->y - 460; float px = sx0, py = sy0;
            for (int s = 1; s <= 7; s++) { float u = s / 7.0f, nx = sx0 + (tx - sx0) * u + (s < 7 ? frnd() * 26 : 0), ny = sy0 + (ty - sy0) * u; world_line(px, py, nx, ny, WHITE); world_line(px + 2, py, nx + 2, ny, RGBA(COL_R(RGB(a->p_r, a->p_g, a->p_b)), COL_G(RGB(a->p_r, a->p_g, a->p_b)), COL_B(RGB(a->p_r, a->p_g, a->p_b)), 160)); px = nx; py = ny; }
            gfx_circle(SX(tx), SY(ty), slm(14), RGBA(a->p_r, a->p_g, a->p_b, 120));
        }
        return;
    }
    if (a->fx == FX_LIGHTNING || a->fx == FX_ZAP) {
        u32 c = a->fx == FX_LIGHTNING ? RGB(170, 200, 255) : RGB(255, 240, 120);
        float x0 = f->x + f->facing * 16, y0 = f->y - 6, x1 = cxw + f->facing * a->w / 2, y1 = cyw;
        for (int bolt = 0; bolt < 3; bolt++) {
            float px = x0, py = y0;
            for (int s = 1; s <= 5; s++) { float u = s / 5.0f, nx = x0 + (x1 - x0) * u, ny = y0 + (y1 - y0) * u + (s < 5 ? frnd() * 22 : 0);
                world_line(px, py, nx, ny, bolt == 0 ? WHITE : c); px = nx; py = ny; }
        }
        return;
    }
    if (a->fx == FX_FLAME || a->has_proj || a->nohit || a->grab) return;
    /* melee swing: a sweep of lines around the fighter, bright core on the leading edge */
    int blade = attack_is_blade_weapon(f); u32 col = blade ? blade_col(f) : RGB(255, 255, 255);
    float R = sqrtf(a->offx * a->offx + a->offy * a->offy) + a->w * 0.35f; if (R < 26) R = 26;
    float c0 = atan2f(a->offy, a->offx * f->facing); if (a->offx == 0.0f && a->offy == 0.0f) c0 = 0; float p = (float)(t - a->startup) / (a->active > 0 ? a->active : 1); if (p < 0) p = 0; if (p > 1) p = 1;
    float tipx[7], tipy[7]; int nt = 0;
    for (int tr = 6; tr >= 0; tr--) {
        float pp = p - tr * 0.085f; if (pp < 0) continue; float ang = a->spin ? pp * 12.566f : c0 + f->facing * (-1.1f + 2.2f * pp);
        float ex = f->x + cosf(ang) * R, ey = f->y - 4 + sinf(ang) * R * (a->spin ? 0.6f : 0.9f); tipx[nt] = ex; tipy[nt] = ey; nt++;
    }
    for (int q = 1; q < nt; q++) { float u = (float)q / (nt - 1); int al = (int)(150 * u * u);
        float mx0 = f->x + (tipx[q - 1] - f->x) * 0.62f, my0 = f->y - 4 + (tipy[q - 1] - f->y + 4) * 0.62f, mx1 = f->x + (tipx[q] - f->x) * 0.62f, my1 = f->y - 4 + (tipy[q] - f->y + 4) * 0.62f;
        gfx_tri(SX(mx0), SY(my0), SX(tipx[q - 1]), SY(tipy[q - 1]), SX(tipx[q]), SY(tipy[q]), RGBA(COL_R(col), COL_G(col), COL_B(col), al));
        gfx_tri(SX(mx0), SY(my0), SX(tipx[q]), SY(tipy[q]), SX(mx1), SY(my1), RGBA(COL_R(col), COL_G(col), COL_B(col), al));
        world_line(tipx[q - 1], tipy[q - 1], tipx[q], tipy[q], RGBA(255, 255, 255, 60 + (int)(190 * u))); }
    if (nt > 0 && blade) { world_line(f->x + f->facing * 6, f->y - 4, tipx[nt - 1], tipy[nt - 1], WHITE); world_line(f->x + f->facing * 6, f->y - 5, tipx[nt - 1], tipy[nt - 1] - 1, RGBA(COL_R(col), COL_G(col), COL_B(col), 150)); gfx_circle(SX(tipx[nt - 1]), SY(tipy[nt - 1]), slm(3), RGBA(255, 255, 255, 190)); }
    else if (nt > 0) gfx_circle(SX(tipx[nt - 1]), SY(tipy[nt - 1]), slm(2), RGBA(255, 255, 255, 170));
}

static void draw_debug_boxes(const Match *m) {
    for (int i = 0; i < m->n; i++) {
        const Fighter *f = &m->f[i]; if (!f->alive) continue; float hw = fighter_hw(f), hh = fighter_hh(f);
        int x0 = SX(f->x - hw), y0 = SY(f->y - hh), w = SL(hw * 2), h = SL(hh * 2); u32 c = RGB(80, 255, 120);
        gfx_rect(x0, y0, w, 1, c); gfx_rect(x0, y0 + h, w, 1, c); gfx_rect(x0, y0, 1, h, c); gfx_rect(x0 + w, y0, 1, h, c);
        if (f->has_atk && f->hit_active) { const Attack *a = &f->cur; float cx = f->x + a->offx * f->facing, cy = f->y + a->offy;
            int bx = SX(cx - a->w / 2), by = SY(cy - a->h / 2), bw = SL(a->w), bh = SL(a->h); u32 r = RGB(255, 60, 60);
            gfx_rect(bx, by, bw, 1, r); gfx_rect(bx, by + bh, bw, 1, r); gfx_rect(bx, by, 1, bh, r); gfx_rect(bx + bw, by, 1, bh, r); }
    }
}

void render_top(const Match *m, int countdown, int show_hitboxes) {
    gfx_target(SCR_TOP); g_frame = m->frame;
    /* background with a little parallax */
    char nm[8]; snprintf(nm, sizeof nm, "bg%d", m->stage); int bg = gfx_image(nm);
    int px = -8 - (int)((cam_x - 576) * 0.025f), py = -5 - (int)((cam_y - 380) * 0.02f);
    gfx_blit(bg, 0, 0, 400, 240, px, py, 416, 250, 0, WHITE);
    if (stage_hazard_kind(m->stage) == 3) draw_lava(m);
    draw_hazards_back(m);
    if (m->nplat > 0) draw_plat(m, &m->plat[0]);
    draw_props(m);
    for (int k = 1; k < m->nplat; k++) draw_plat(m, &m->plat[k]);
    draw_ambient(m);
    draw_items(m);
    draw_marks(m);
    draw_final_extras(m);
    setup_lighting(m);
    draw_arena_props(m);
    for (int i = 0; i < m->n; i++) draw_fighter(m, i);
    model_lights_clear(); model_set_env(NULL);
    for (int i = 0; i < m->n; i++) draw_attack_fx(m, i);
    draw_force_fx(m);
    for (int i = 0; i < m->n; i++) { const Fighter *f = &m->f[i]; if (f->alive && f->held_item) { int cx = SX(f->x), cy = SY(f->y - fighter_hh(f) - 14); gfx_circle(cx, cy, slm(9) + 2, RGBA(0, 0, 0, 120)); render_item_icon(f->held_item, cx, cy, slm(8)); } }
    for (int k = 0; k < MAX_PROJ; k++) {                                   /* projectiles */
        const Proj *p = &m->proj[k]; if (!p->alive) continue;
        u32 c = RGB(p->r, p->g, p->b); int w = slm(p->w), h = slm(p->h); int cx = SX(p->x), cy = SY(p->y);
        if (p->data.ship && p->data.fs_kind == FSK_FLYBY) { draw_ship(p->data.ship, p->x, p->y, p->vx >= 0 ? 1 : -1, m->frame); gfx_rect(cx - w / 2, cy - 1, w, 2, RGBA(p->r, p->g, p->b, 70)); continue; }
        if (p->data.oil) {
            if (p->stuck) {                                                                   /* an oil puddle, or a pool of fire */
                int pw = slm(p->w), ph = slm(8); gfx_rect(cx - pw / 2, cy - ph / 2, pw, ph, RGB(26, 21, 17)); gfx_rect(cx - pw / 2 + 3, cy - ph / 2 - 1, pw - 6, ph + 2, RGB(36, 29, 22));
                gfx_rect(cx - pw / 2 + 4 + (m->frame / 5) % (pw / 2), cy - ph / 2, pw / 4, 1, RGBA(160, 140, 110, 160));
                if (p->burn > 0) for (int q = 0; q < 10; q++) {
                    float ph0 = m->frame * 0.5f + q * 1.9f, bst = p->burn > 80 ? 1.0f + (p->burn - 80) / 30.0f * 1.4f : 1.0f; int fx0 = cx - pw / 2 + (q * pw) / 9, hgt = slm((34 + 18 * (0.5f + 0.5f * sinf(ph0))) * bst), fw = slm(11), sway = (int)(sinf(ph0 * 1.3f) * slm(4));
                    gfx_tri(fx0 - fw / 2, cy, fx0 + fw / 2, cy, fx0 + sway, cy - hgt, RGBA(255, 105, 25, 165));
                    gfx_tri(fx0 - fw / 3, cy, fx0 + fw / 3, cy, fx0 + sway / 2, cy - hgt * 3 / 4, RGBA(255, 190, 60, 205));
                    gfx_tri(fx0 - fw / 6, cy, fx0 + fw / 6, cy, fx0 + sway / 3, cy - hgt / 2, RGBA(255, 250, 215, 230));
                    gfx_circle(fx0 + sway, cy - hgt, slm(3), RGBA(255, 140, 40, 80)); }
            } else { int r = slm(8); gfx_circle(cx, cy, r + 1, RGB(18, 14, 10)); gfx_circle(cx, cy, r, RGB(44, 34, 26)); gfx_circle(cx - r / 3, cy - r / 3, r / 3 + 1, RGB(120, 100, 80)); }
            continue; }
        if (p->data.mine) { int armed = p->age > 40, bl = armed && (m->frame / 6) % 2; int rr = slm(9); gfx_circle(cx, cy, rr, RGB(60, 64, 80)); gfx_circle(cx, cy, rr / 2, bl ? RGB(255, 70, 50) : (armed ? RGB(120, 40, 30) : RGB(90, 90, 110))); continue; }
        if (p->data.boomerang) { int ph = (m->frame / 2) % 4; int L = slm(10); int dx[4] = { L, L * 7 / 10, 0, -L * 7 / 10 }, dy[4] = { 0, L * 7 / 10, L, L * 7 / 10 };
            gfx_line(cx - dx[ph], cy - dy[ph], cx + dx[ph], cy + dy[ph], c); gfx_line(cx - dy[ph], cy + dx[ph], cx + dy[ph], cy - dx[ph], c); gfx_circle(cx, cy, 2, WHITE); continue; }
        gfx_rect(cx - w / 2 - 1, cy - h / 2 - 1, w + 2, h + 2, RGBA(p->r, p->g, p->b, 90));
        gfx_rect(cx - w / 2, cy - h / 2, w, h, c); gfx_rect(cx - w / 2, cy, w, 1, WHITE);
        float tl = 0.025f; if (p->vx != 0 || p->vy != 0) gfx_line(cx, cy, SX(p->x - p->vx * tl), SY(p->y - p->vy * tl), RGBA(p->r, p->g, p->b, 130));
    }
    for (int k = 0; k < MAX_DEBRIS; k++) {                                  /* cut saber pieces */
        const Debris *d = &m->debris[k]; if (!d->alive) continue; float L = 11.0f; int cx = SX(d->x), cy = SY(d->y);
        int ex = (int)(cosf(d->rot) * L * zoom), ey = (int)(sinf(d->rot) * L * zoom); u32 c = RGB(d->r, d->g, d->b);
        gfx_line(cx - ex, cy - ey, cx + ex, cy + ey, c); gfx_line(cx - ex, cy - ey + 1, cx + ex, cy + ey + 1, RGBA(d->r, d->g, d->b, 120)); gfx_line(cx, cy, cx + ex / 2, cy + ey / 2, WHITE);
    }
    for (int i = 0; i < MAXP; i++) {                                         /* particles */
        const Part *p = &parts[i]; if (p->life <= 0) continue; float u = (float)p->life / p->max; int a = (int)(255 * u); int x = SX(p->x), y = SY(p->y);
        int pr = COL_R(p->col), pg = COL_G(p->col), pb = COL_B(p->col);
        if (p->kind == 0) { int x1 = SX(p->x - p->vx * 0.035f), y1 = SY(p->y - p->vy * 0.035f), x2 = SX(p->x - p->vx * 0.075f), y2 = SY(p->y - p->vy * 0.075f);
            gfx_line(x1, y1, x2, y2, RGBA(pr, pg, pb, a / 2)); gfx_line(x, y, x1, y1, RGBA(pr, pg, pb, a)); gfx_rect(x, y, 1, 1, RGBA(255, 255, 255, a)); }
        else if (p->kind == 1) { int sz = (int)p->size; gfx_rect(x, y, sz, sz, RGBA(pr, pg, pb, (COL_A(p->col) * a) / 255)); }
        else if (p->kind == 3) { float r = p->size * zoom * (0.55f + 0.45f * u); int rr = (int)r + 1; gfx_circle(x, y, rr + 2, RGBA(pr, pg, pb, a / 9)); gfx_circle(x, y, rr + 1, RGBA(pr, pg, pb, a / 6)); gfx_circle(x, y, rr, RGBA(pr, pg, pb, a / 4)); gfx_circle(x, y, rr / 2 + 1, RGBA(255, 255, 255, a / 3)); }
        else if (p->kind == 4) { float r = (p->size * (1.0f + 1.6f * (1.0f - u))) * zoom * 0.5f; int rr = (int)r + 1; gfx_circle(x, y, rr, RGBA(pr, pg, pb, (COL_A(p->col) * a) / 400)); }
        else if (p->kind == 5) { float L = p->size * zoom * (0.4f + 0.6f * u); for (int q = 0; q < 8; q++) { float t = q * 0.7854f + p->size * 0.1f; float ll = (q & 1) ? L * 0.55f : L; gfx_line(x, y, x + (int)(cosf(t) * ll), y + (int)(sinf(t) * ll), RGBA(pr, pg, pb, a)); } gfx_circle(x, y, (int)(L * 0.22f) + 1, RGBA(255, 255, 255, a)); }
        else { float r = p->size * (1.0f - u) * zoom + 2; int rr = (int)r; for (int q = 0; q < 20; q++) { float t = q * 0.3142f; gfx_rect(x + (int)(cosf(t) * rr), y + (int)(sinf(t) * rr), 2, 2, RGBA(pr, pg, pb, a)); } if (rr > 4) for (int q = 0; q < 20; q++) { float t = q * 0.3142f + 0.15f; gfx_rect(x + (int)(cosf(t) * (rr - 3)), y + (int)(sinf(t) * (rr - 3)), 1, 1, RGBA(pr, pg, pb, a / 2)); } }
    }
    if (g_light_full) { int st = m->stage < NUM_STAGES ? m->stage : 0; fx_haze(STAGE_HAZE[st], st == 3 ? 0.8f + 0.2f * sinf(m->frame * 0.07f) : 1.0f); fx_vignette(136); }
    if (show_hitboxes) draw_debug_boxes(m);
    /* off-screen indicators */
    for (int i = 0; i < m->n; i++) {
        const Fighter *f = &m->f[i]; if (!f->alive) continue; int x = SX(f->x), y = SY(f->y);
        if (x >= 0 && x < TOP_W && y >= 0 && y < TOP_H - 36) continue;
        int ax = x < 12 ? 12 : (x > TOP_W - 12 ? TOP_W - 12 : x), ay = y < 12 ? 12 : (y > TOP_H - 48 ? TOP_H - 48 : y);
        gfx_circle(ax, ay, 9, RGBA(0, 0, 0, 150)); gfx_circle(ax, ay, 7, PCOL[i]);
        float dx = (float)(x - ax), dy = (float)(y - ay), l = sqrtf(dx * dx + dy * dy); if (l < 1) l = 1; dx /= l; dy /= l;
        gfx_tri(ax + (int)(dx * 14), ay + (int)(dy * 14), ax - (int)(dy * 5) + (int)(dx * 8), ay + (int)(dx * 5) + (int)(dy * 8), ax + (int)(dy * 5) + (int)(dx * 8), ay - (int)(dx * 5) + (int)(dy * 8), PCOL[i]);
        char t[8]; snprintf(t, sizeof t, "%d", i + 1); ui_text_c(ax, ay - 6, t, RGB(0, 0, 0), 1);
    }
    /* Final Smash banner */
    for (int i = 0; i < m->n; i++) { const Fighter *f = &m->f[i]; if (!f->alive || f->fs_flash <= 0) continue;
        gfx_rect(0, 0, TOP_W, TOP_H, RGBA(255, 200, 60, (f->fs_flash / 4 % 2) ? 26 : 12));
        if (f->fs_flash > 60) { int w = ui_text_w(f->fs_name, 2) + 24; gfx_rect(0, 36, TOP_W, 30, RGBA(0, 0, 0, 170)); gfx_rect(0, 36, TOP_W, 1, GOLD); gfx_rect(0, 65, TOP_W, 1, GOLD);
            (void)w; ui_text_c(TOP_W / 2, 42, f->fs_name, GOLD, 2); ui_text_c(TOP_W / 2, 56, PRESETS[f->preset].name, WHITE, 1); } }
    for (int i = 0; i < m->n; i++) { const Fighter *f = &m->f[i]; if (f->cut_flash > 70) ui_text_c(TOP_W / 2, 90, "SABER CUT!", RGB(255, 240, 200), 2); }
    /* player cards */
    int n = m->n, x0 = (TOP_W - n * 100) / 2;
    for (int i = 0; i < n; i++) {
        const Fighter *f = &m->f[i]; int x = x0 + i * 100, y = TOP_H - 34;
        ui_panel(x + 2, y, 96, 32, RGBA(8, 10, 24, 175), f->alive ? PCOL[i] : DIM);
        gfx_rect(x + 3, y + 1, 94, 2, PCOL[i]);
        ui_portrait(f->preset, x + 6, y + 5, 24);
        if (!f->alive) { ui_text(x + 36, y + 10, "OUT", DIM, 2); continue; }
        int pc = (int)f->percent; char buf[16]; snprintf(buf, sizeof buf, "%d%%", pc);
        u32 c = pc < 50 ? WHITE : (pc < 100 ? RGB(255, 226, 90) : (pc < 150 ? RGB(255, 150, 50) : RGB(255, 70, 60)));
        ui_text(x + 34, y + 6, buf, c, 2);
        { float fr = f->percent / 250.0f; if (fr > 1) fr = 1; int gw = 58;                                                 /* damage gauge: fills toward the danger zone */
          gfx_rect(x + 34, y + 21, gw, 3, RGBA(4, 6, 16, 220)); gfx_rect(x + 34, y + 21, (int)(gw * fr), 3, c); gfx_rect(x + 34, y + 21, (int)(gw * fr), 1, RGBA(255, 255, 255, 110));
          gfx_rect(x + 34 + gw * 3 / 5, y + 20, 1, 5, RGBA(255, 214, 64, 150)); }
        if (!m->training) for (int s = 0; s < f->stocks && s < 5; s++) { gfx_rect(x + 34 + s * 8, y + 26, 6, 4, PCOL[i]); gfx_rect(x + 34 + s * 8, y + 26, 6, 1, RGBA(255, 255, 255, 120)); }
        { char tg[16]; snprintf(tg, sizeof tg, f->is_cpu ? "CPU" : "P%d", i + 1); ui_text(x + 76, y + 23, tg, PCOL[i], 1); }
        if (f->fs_meter >= 100.0f && (m->frame / 8) % 2) ui_text_r(x + 94, y + 5, "FS", GOLD, 1);
    }
    if (m->fade > 0) {
        gfx_rect(0, 0, TOP_W, TOP_H, RGBA(0, 0, 0, m->fade > 255 ? 255 : m->fade));
        if (m->fade > 110) { int out = (m->scene_clock % 1800) >= 1740, nx = stage_next_scene(m->stage); ui_text_c(TOP_W / 2, 98, STAGE_NAMES[out && nx >= 0 ? nx : m->stage], GOLD, 3); ui_text_c(TOP_W / 2, 132, "NEXT SCENE", GREY, 1); }
    }
    if (countdown > 0) {
        const char *t = countdown > 120 ? "3" : (countdown > 60 ? "2" : "1"); ui_text_c(TOP_W / 2, 40, t, GOLD, 8);
    } else if (countdown < 0 && countdown > -45) ui_text_c(TOP_W / 2, 44, "GO!", RGB(255, 255, 255), 6);
    if (m->over && !m->training) ui_text_c(TOP_W / 2, 50, "GAME!", GOLD, 6);
}

/* ---- bottom screen: detailed meters ---- */
void render_bottom_hud(const Match *m, int show_pause) {
    gfx_target(SCR_BOT);
    gfx_rect(0, 0, BOT_W, BOT_H, RGB(14, 18, 38)); ui_stars(BOT_W, BOT_H, m->frame);
    char buf[48]; ui_text(8, 6, STAGE_NAMES[m->stage], WHITE, 1);
    int sec = m->frame / 60; snprintf(buf, sizeof buf, "%d:%02d", sec / 60, sec % 60); ui_text(8, 20, buf, GREY, 1);
    if (show_pause) ui_button(BOT_W - 74, 4, 68, 20, "PAUSE", 0);
    int n = m->n; int rh = n <= 2 ? 96 : 52; int y0 = 32;
    for (int i = 0; i < n; i++) {
        const Fighter *f = &m->f[i]; int y = y0 + i * rh; int big = rh > 60;
        ui_panel(6, y, BOT_W - 12, rh - 4, RGBA(10, 14, 34, 210), f->alive ? PCOL[i] : DIM);
        ui_portrait(f->preset, 12, y + 6, big ? 48 : 36);
        int tx = big ? 68 : 54; ui_text(tx, y + 5, PRESETS[f->preset].name, WHITE, 1);
        snprintf(buf, sizeof buf, f->is_cpu ? "CPU Lv%d" : "Player %d", f->is_cpu ? f->level : i + 1); ui_text_r(BOT_W - 12, y + 5, buf, PCOL[i], 1);
        int by = y + (big ? 22 : 17), bw = BOT_W - tx - 24, step = big ? 16 : 10;
        ui_text(tx, by - 1, "F", RGB(120, 170, 255), 1); ui_bar(tx + 12, by, bw - 12, 7, f->force / 100.0f, RGB(80, 150, 255));
        ui_text(tx, by + step - 1, "S", RGB(100, 230, 150), 1); ui_bar(tx + 12, by + step, bw - 12, 7, f->shield_hp / 100.0f, f->state == ST_BROKEN ? RGB(255, 70, 70) : RGB(90, 220, 140));
        ui_text(tx, by + 2 * step - 1, "X", GOLD, 1); ui_bar(tx + 12, by + 2 * step, bw - 12, 7, f->fs_meter / 100.0f, f->fs_meter >= 100 && (m->frame / 8) % 2 ? WHITE : GOLD);
        if (big) { snprintf(buf, sizeof buf, "KO %d   Falls %d", f->kos, f->deaths); ui_text(tx, y + 72, buf, GREY, 1); }
        else if (f->fs_meter >= 100.0f) ui_text_r(BOT_W - 12, y + 34, "SHIELD+SPECIAL", GOLD, 1);
        if (!f->alive) ui_text_c(BOT_W / 2, y + rh / 2 - 12, "KO'd", RGB(255, 90, 90), 2);
    }
}

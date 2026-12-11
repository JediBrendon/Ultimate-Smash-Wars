/* Ultimate Smash Wars synthesizer.
 * Everything you hear is generated from code at start-up or on the fly: UI sounds, weapon effects, a voice for every
 * fighter (formant synthesis), Vader's breathing, arena atmospheres and the music (a small orchestral tracker with a
 * reverb).  No recordings are used and no existing melodies are reproduced; the music is original, written in a
 * heroic-orchestral style (see tools/compose.py). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "synth.h"

#define TAU 6.28318530718f
#define PI_F 3.14159265f
#define FSR ((float)SYNTH_RATE)
#define CLAMP(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))

/* ------------------------------------------------------------------ small DSP helpers */
static float frand(unsigned *s) { *s = *s * 1664525u + 1013904223u; return ((*s >> 8) & 0xFFFF) / 32768.0f - 1.0f; }
static float fsin(float ph) {                      /* sine of a phase in turns, parabolic approximation (error < 0.1%) */
    ph -= floorf(ph); float x = ph * 2.0f; if (x > 1.0f) x -= 2.0f;
    float y = 4.0f * x * (1.0f - fabsf(x)); return 0.225f * (y * fabsf(y) - y) + y;
}
static float blep(float t, float dt) {             /* PolyBLEP step correction: removes the harsh aliasing of naive saw/square waves */
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
static float saw_bl(float ph, float dt) { return 2.0f * ph - 1.0f - blep(ph, dt); }
static float sqr_bl(float ph, float dt, float duty) {
    float v = ph < duty ? 1.0f : -1.0f; v += blep(ph, dt); float p2 = ph + 1.0f - duty; p2 -= floorf(p2); v -= blep(p2, dt); return v;
}
static float tri_w(float ph) { return 4.0f * fabsf(ph - 0.5f) - 1.0f; }
static float softclip(float x) { x = CLAMP(x, -3.0f, 3.0f); return x * (27.0f + x * x) / (27.0f + 9.0f * x * x); }
static float fexp(float x) { return expf(x); }

typedef struct { float b, c, g, y1, y2; } Res;     /* two-pole resonator (formant / band-pass) */
static void res_set(Res *r, float f, float bw) {
    float rr = fexp(-PI_F * bw / FSR), th = TAU * f / FSR; r->b = 2.0f * rr * cosf(th); r->c = -rr * rr; r->g = 1.0f - rr; r->y1 = r->y2 = 0;
}
static void res_tune(Res *r, float f, float bw) { float rr = fexp(-PI_F * bw / FSR), th = TAU * f / FSR; r->b = 2.0f * rr * cosf(th); r->c = -rr * rr; r->g = 1.0f - rr; }   /* keeps filter state */
static float res_run(Res *r, float x) { float y = r->g * x + r->b * r->y1 + r->c * r->y2; r->y2 = r->y1; r->y1 = y; return y; }

/* ------------------------------------------------------------------ reverb (stereo, 4 combs + 2 all-passes per side) */
#define NCOMB 4
static const int COMB_L[NCOMB] = { 1051, 1117, 1213, 1277 }, COMB_R[NCOMB] = { 1087, 1153, 1249, 1319 };
static const int AP_L[2] = { 347, 113 }, AP_R[2] = { 359, 127 };
static float cbuf[2][NCOMB][1400], abuf[2][2][400]; static int cpos[2][NCOMB], apos[2][2]; static float clp[2][NCOMB];
static void reverb(float in, float *ol, float *or_) {
    float out[2];
    for (int s = 0; s < 2; s++) {
        const int *cl = s ? COMB_R : COMB_L, *al = s ? AP_R : AP_L; float acc = 0;
        for (int k = 0; k < NCOMB; k++) {
            float y = cbuf[s][k][cpos[s][k]]; clp[s][k] = y * 0.62f + clp[s][k] * 0.38f;      /* damping: tail gets darker as it fades */
            cbuf[s][k][cpos[s][k]] = in + clp[s][k] * 0.84f; if (++cpos[s][k] >= cl[k]) cpos[s][k] = 0; acc += y;
        }
        acc *= 0.25f;
        for (int k = 0; k < 2; k++) { float y = abuf[s][k][apos[s][k]]; abuf[s][k][apos[s][k]] = acc + y * 0.5f; if (++apos[s][k] >= al[k]) apos[s][k] = 0; acc = y - acc; }
        out[s] = acc;
    }
    *ol = out[0]; *or_ = out[1];
}

/* ------------------------------------------------------------------ fighter voice / weapon profiles (index = roster order) */
enum { VK_MALE, VK_FEM, VK_DEEP, VK_YODA, VK_WOOK, VK_HUTT, VK_R2, VK_BOT, VK_MASK, VK_GROGU, VK_JAR, VK_EWOK, VK_ALIEN, VK_FISH, VK_SITH, VK_PALP };
enum { WK_NONE, WK_SABER, WK_DSABER, WK_DUAL, WK_CROSS, WK_PISTOL, WK_RIFLE, WK_BOW, WK_ROCKET, WK_CHAIN, WK_SLING, WK_ZAPPER, WK_BLUNT };
typedef struct { signed char vk, pitch, wk; short hz; } Profile;
static const Profile PROF[44] = {
    { VK_MALE, 0, WK_SABER, 150 },  /* 0 luke */          { VK_DEEP, 0, WK_SABER, 92 },   /* 1 vader */        { VK_YODA, 0, WK_SABER, 190 },  /* 2 yoda */
    { VK_MALE, -1, WK_PISTOL, 0 },  /* 3 han */           { VK_MASK, -3, WK_ROCKET, 0 },  /* 4 boba */        { VK_WOOK, 0, WK_BOW, 0 },      /* 5 chewbacca */
    { VK_MASK, 0, WK_RIFLE, 0 },    /* 6 clone */         { VK_SITH, -2, WK_DSABER, 108 },/* 7 maul */        { VK_MALE, -2, WK_SABER, 138 }, /* 8 obi-wan */
    { VK_FEM, 0, WK_PISTOL, 0 },    /* 9 leia */          { VK_FEM, 1, WK_SABER, 165 },   /* 10 rey */        { VK_SITH, -1, WK_CROSS, 98 },  /* 11 kylo */
    { VK_MALE, -3, WK_SABER, 118 }, /* 12 mace */         { VK_MALE, 1, WK_SABER, 132 },  /* 13 anakin */     { VK_FEM, -1, WK_DUAL, 172 },   /* 14 ahsoka */
    { VK_SITH, -1, WK_SABER, 124 }, /* 15 dooku */        { VK_BOT, 0, WK_DUAL, 142 },    /* 16 grievous */   { VK_MASK, -2, WK_RIFLE, 0 },   /* 17 mando */
    { VK_MASK, -1, WK_PISTOL, 0 },  /* 18 jango */        { VK_HUTT, 0, WK_BLUNT, 0 },    /* 19 jabba */      { VK_PALP, 2, WK_NONE, 0 },     /* 20 palpatine */
    { VK_MALE, 0, WK_PISTOL, 0 },   /* 21 lando */        { VK_MALE, -2, WK_SABER, 128 }, /* 22 qui-gon */    { VK_FEM, 1, WK_PISTOL, 0 },    /* 23 padme */
    { VK_JAR, 0, WK_BLUNT, 0 },     /* 24 jar jar */      { VK_ALIEN, 2, WK_PISTOL, 0 },  /* 25 greedo */     { VK_ALIEN, -3, WK_RIFLE, 0 },  /* 26 bossk */
    { VK_MALE, -1, WK_PISTOL, 0 },  /* 27 thrawn */       { VK_ALIEN, -2, WK_PISTOL, 0 }, /* 28 cad bane */   { VK_EWOK, 0, WK_SLING, 0 },    /* 29 wicket */
    { VK_R2, 0, WK_ZAPPER, 0 },     /* 30 r2-d2 */        { VK_BOT, -4, WK_CHAIN, 0 },    /* 31 ig-88 */      { VK_FEM, -1, WK_DUAL, 150 },   /* 32 ventress */
    { VK_MALE, -3, WK_SABER, 112 }, /* 33 revan */        { VK_GROGU, 0, WK_NONE, 0 },    /* 34 grogu */      { VK_MALE, 1, WK_RIFLE, 0 },    /* 35 finn */
    { VK_MASK, 1, WK_RIFLE, 0 },    /* 36 phasma */       { VK_FISH, -1, WK_PISTOL, 0 },  /* 37 ackbar */     { VK_FEM, -1, WK_RIFLE, 0 },    /* 38 fennec */
    { VK_MALE, 2, WK_PISTOL, 0 },   /* 39 ezra */
    { VK_BOT, 3, WK_RIFLE, 0 },     /* 40 b1 */          { VK_BOT, -4, WK_CHAIN, 0 },    /* 41 b2 */         { VK_BOT, -6, WK_CHAIN, 0 },    /* 42 droideka */
    { VK_MASK, -1, WK_RIFLE, 0 },   /* 43 commando */
};

/* ------------------------------------------------------------------ sound-effect voices */
enum { K_RECIPE, K_SWING, K_SABERHIT, K_BLAST, K_VOCAL, K_BEEP, K_BREATH };
enum { W_SIN, W_SQR, W_SAW, W_TRI, W_NOI };
enum { E_DECAY, E_PEAK, E_FLAT };
typedef struct { int wave; float f0, f1, amp, dur, delay, lp; int env; } Layer;
typedef struct { int n; Layer l[5]; } Recipe;

static const Recipe RECIPES[SY_COUNT] = {
    /* 0 swing   */ { 2, { { W_NOI, 0, 0, .45f, .16f, 0, .22f, E_PEAK }, { W_SIN, 420, 180, .12f, .16f, 0, 0, E_PEAK } } },
    /* 1 hit     */ { 3, { { W_SIN, 190, 52, .85f, .22f, 0, 0, E_DECAY }, { W_NOI, 0, 0, .45f, .09f, 0, .40f, E_DECAY }, { W_TRI, 320, 90, .25f, .10f, 0, 0, E_DECAY } } },
    /* 2 blaster */ { 2, { { W_SAW, 1400, 240, .22f, .20f, 0, 0, E_DECAY }, { W_SIN, 700, 120, .22f, .20f, 0, 0, E_DECAY } } },
    /* 3 clash   */ { 4, { { W_SIN, 880, 880, .28f, .45f, 0, 0, E_DECAY }, { W_SIN, 1320, 1320, .20f, .40f, 0, 0, E_DECAY }, { W_SAW, 440, 430, .10f, .30f, 0, 0, E_DECAY }, { W_NOI, 0, 0, .28f, .06f, 0, .55f, E_DECAY } } },
    /* 4 cut     */ { 3, { { W_NOI, 0, 0, .45f, .14f, 0, .45f, E_DECAY }, { W_SIN, 2200, 200, .26f, .45f, 0, 0, E_DECAY }, { W_SIN, 1250, 1250, .16f, .55f, 0.05f, 0, E_DECAY } } },
    /* 5 shield  */ { 3, { { W_TRI, 230, 170, .50f, .16f, 0, 0, E_DECAY }, { W_NOI, 0, 0, .25f, .10f, 0, .12f, E_DECAY }, { W_SIN, 880, 700, .12f, .25f, 0, 0, E_DECAY } } },
    /* 6 ko      */ { 3, { { W_SAW, 600, 45, .32f, .90f, 0, 0, E_DECAY }, { W_NOI, 0, 0, .40f, .70f, 0.04f, .10f, E_DECAY }, { W_SIN, 62, 36, .55f, .70f, 0, 0, E_DECAY } } },
    /* 7 zap     */ { 3, { { W_SAW, 110, 100, .26f, .40f, 0, 0, E_FLAT }, { W_NOI, 0, 0, .28f, .40f, 0, .70f, E_FLAT }, { W_SQR, 1800, 400, .10f, .30f, 0, 0, E_DECAY } } },
    /* 8 flame   */ { 2, { { W_NOI, 0, 0, .50f, .30f, 0, .16f, E_FLAT }, { W_SAW, 70, 60, .12f, .30f, 0, 0, E_FLAT } } },
    /* 9 counter */ { 3, { { W_SIN, 600, 1800, .30f, .24f, 0, 0, E_DECAY }, { W_SIN, 900, 2700, .18f, .24f, 0.08f, 0, E_DECAY }, { W_NOI, 0, 0, .15f, .04f, 0, .6f, E_DECAY } } },
    /* 10 move   */ { 2, { { W_TRI, 880, 940, .30f, .06f, 0, 0, E_DECAY }, { W_SIN, 1760, 1760, .08f, .05f, 0, 0, E_DECAY } } },
    /* 11 ok     */ { 2, { { W_TRI, 660, 1320, .32f, .12f, 0, 0, E_DECAY }, { W_SIN, 1320, 1980, .12f, .14f, 0.03f, 0, E_DECAY } } },
    /* 12 back   */ { 1, { { W_TRI, 620, 330, .30f, .10f, 0, 0, E_DECAY } } },
    /* 13 beep   */ { 1, { { W_SIN, 880, 880, .30f, .13f, 0, 0, E_DECAY } } },
    /* 14 go     */ { 3, { { W_SIN, 1320, 1320, .32f, .38f, 0, 0, E_DECAY }, { W_TRI, 660, 660, .14f, .34f, 0, 0, E_DECAY }, { W_SIN, 1980, 1980, .12f, .30f, 0, 0, E_DECAY } } },
    /* 15 win    */ { 4, { { W_TRI, 523, 523, .22f, .20f, 0, 0, E_DECAY }, { W_TRI, 659, 659, .22f, .20f, 0.12f, 0, E_DECAY }, { W_TRI, 784, 784, .22f, .20f, 0.24f, 0, E_DECAY }, { W_TRI, 1046, 1046, .24f, .55f, 0.36f, 0, E_DECAY } } },
    /* 16..21 are the per-fighter voice events and the respirator: handled by their own voices, not by recipes */
    { 0, { { 0 } } }, { 0, { { 0 } } }, { 0, { { 0 } } }, { 0, { { 0 } } }, { 0, { { 0 } } }, { 0, { { 0 } } },
    /* 22 step stone  */ { 3, { { W_NOI, 0, 0, .50f, .05f, 0, .38f, E_DECAY }, { W_SIN, 150, 90, .38f, .07f, 0, 0, E_DECAY }, { W_NOI, 0, 0, .16f, .03f, .012f, .70f, E_DECAY } } },
    /* 23 step metal  */ { 4, { { W_NOI, 0, 0, .40f, .03f, 0, .65f, E_DECAY }, { W_SIN, 520, 490, .26f, .13f, 0, 0, E_DECAY }, { W_SIN, 1140, 1100, .15f, .10f, 0, 0, E_DECAY }, { W_TRI, 210, 170, .24f, .08f, 0, 0, E_DECAY } } },
    /* 24 step sand   */ { 2, { { W_NOI, 0, 0, .46f, .13f, 0, .12f, E_PEAK }, { W_NOI, 0, 0, .14f, .05f, 0, .32f, E_DECAY } } },
    /* 25 step ice    */ { 3, { { W_NOI, 0, 0, .34f, .05f, 0, .72f, E_DECAY }, { W_SIN, 1900, 1500, .13f, .06f, 0, 0, E_DECAY }, { W_NOI, 0, 0, .24f, .09f, .02f, .15f, E_DECAY } } },
    /* 26 step rock   */ { 3, { { W_SIN, 110, 70, .50f, .08f, 0, 0, E_DECAY }, { W_NOI, 0, 0, .44f, .05f, 0, .26f, E_DECAY }, { W_NOI, 0, 0, .22f, .03f, .03f, .52f, E_DECAY } } },
    /* 27 step earth  */ { 2, { { W_NOI, 0, 0, .54f, .11f, 0, .08f, E_PEAK }, { W_SIN, 90, 60, .30f, .09f, 0, 0, E_DECAY } } },
    /* 28 ignite      */ { 5, { { W_SAW, 80, 150, .26f, .45f, 0, 0, E_PEAK }, { W_NOI, 0, 0, .30f, .25f, 0, .20f, E_PEAK }, { W_SIN, 60, 55, .50f, .15f, 0, 0, E_DECAY }, { W_SIN, 900, 1800, .10f, .08f, 0, 0, E_DECAY }, { W_SAW, 150, 150, .12f, .40f, .12f, 0, E_FLAT } } },
    /* 29 bolt hit    */ { 4, { { W_NOI, 0, 0, .46f, .05f, 0, .52f, E_DECAY }, { W_SIN, 1500, 280, .28f, .12f, 0, 0, E_DECAY }, { W_SAW, 320, 70, .22f, .09f, 0, 0, E_DECAY }, { W_NOI, 0, 0, .20f, .16f, .02f, .30f, E_DECAY } } },
};

typedef struct {
    int kind, n, dur, rec; unsigned rng;
    float a[12]; Res r[3]; float lp[4], ph[5], fc[5], fm[5], gl, gr;
} Voice;
#define NVOICE 16
static Voice voices[NVOICE]; static int nextv; static unsigned noise_seed = 12345u;
static float mvol = 0.7f, svol = 0.9f;

static Voice *alloc_voice(int kind, float dur_s, int pan, int vol) {
    Voice *v = &voices[nextv]; nextv = (nextv + 1) % NVOICE; memset(v, 0, sizeof *v);
    v->kind = kind; v->dur = (int)(dur_s * FSR); v->rng = (noise_seed += 7919u);
    float g = CLAMP(vol, 0, 200) / 100.0f, p = (CLAMP(pan, -100, 100) / 100.0f + 1.0f) * 0.25f * PI_F;
    v->gl = g * cosf(p); v->gr = g * sinf(p); return v;
}

static void start_recipe(Voice *v, int id, float pitch, float gain) {
    const Recipe *r = &RECIPES[id]; float longest = 0;
    for (int k = 0; k < r->n; k++) { float e = r->l[k].delay + r->l[k].dur; if (e > longest) longest = e; v->fc[k] = r->l[k].f0 * pitch;
        v->fm[k] = (r->l[k].f0 > 0 && r->l[k].f1 > 0) ? powf(r->l[k].f1 / r->l[k].f0, 1.0f / (r->l[k].dur * FSR)) : 1.0f; }
    v->rec = id; v->a[0] = gain; v->dur = (int)((longest + 0.02f) * FSR);
}
static float v_recipe(Voice *v) {
    const Recipe *r = &RECIPES[v->rec]; float s = 0, t = (float)v->n / FSR;
    for (int k = 0; k < r->n; k++) {
        const Layer *L = &r->l[k]; float lt = t - L->delay; if (lt < 0 || lt >= L->dur) continue;
        float x = lt / L->dur, env;
        switch (L->env) { case E_PEAK: env = x < 0.3f ? x / 0.3f : (1.0f - x) / 0.7f; break;
                          case E_FLAT: env = x > 0.8f ? (1.0f - x) / 0.2f : (x < 0.05f ? x / 0.05f : 1.0f); break; default: env = (1.0f - x) * (1.0f - x); }
        if (lt < 0.002f) env *= lt / 0.002f;                                       /* 2 ms fade-in: no clicks */
        float o;
        if (L->wave == W_NOI) { float nz = frand(&v->rng); float c = L->lp > 0 ? L->lp : 1.0f; v->lp[k & 3] += (nz - v->lp[k & 3]) * c; o = v->lp[k & 3] * (c < 0.5f ? 1.0f + (0.5f - c) * 3.0f : 1.0f); }
        else {
            float f = v->fc[k], dt = f / FSR; v->fc[k] *= v->fm[k]; v->ph[k] += dt; v->ph[k] -= floorf(v->ph[k]);
            switch (L->wave) { case W_SIN: o = fsin(v->ph[k]); break; case W_SQR: o = sqr_bl(v->ph[k], dt, 0.5f) * 0.7f; break;
                               case W_SAW: o = saw_bl(v->ph[k], dt) * 0.8f; break; default: o = tri_w(v->ph[k]); }
        }
        s += o * L->amp * env;
    }
    return s * v->a[0];
}

/* lightsaber swish: noise whoosh plus a doppler-bent blade hum (a[0] = hum Hz, a[1] = 0 single, 1 dual, 2 double-bladed, 3 unstable crossguard) */
static float v_swing(Voice *v) {
    float t = (float)v->n / FSR, x = t / ((float)v->dur / FSR), env = sinf(PI_F * x); env *= env * sqrtf(env + 0.001f);
    float nz = frand(&v->rng); v->lp[0] += (nz - v->lp[0]) * (0.06f + 0.16f * x); float whoosh = v->lp[0] * 3.2f * env;
    float hz = v->a[0]; if (hz <= 0) return whoosh * 0.7f;
    float f = hz * (1.0f + 0.35f * (0.5f - x)), dt = f / FSR; v->ph[0] += dt; v->ph[0] -= floorf(v->ph[0]);
    float h = (saw_bl(v->ph[0], dt) * 0.5f + fsin(v->ph[0] * 2.0f) * 0.2f) * (0.85f + 0.15f * fsin(t * 46.0f));
    int kind = (int)v->a[1];
    if (kind == 1 || kind == 2) { float f2 = f * (kind == 1 ? 1.5f : 1.0f) * (kind == 2 ? 1.0f + 0.35f * (x - 0.5f) * 2.0f : 1.0f), d2 = f2 / FSR; v->ph[1] += d2; v->ph[1] -= floorf(v->ph[1]); h += saw_bl(v->ph[1], d2) * 0.4f; }
    if (kind == 3) h += frand(&v->rng) * 0.35f * (fsin(x * 37.0f) > 0 ? 1.0f : 0.3f);       /* crackling, unstable blade */
    v->lp[1] += (h - v->lp[1]) * 0.18f;
    return (whoosh * 0.6f + v->lp[1] * 0.55f * env) * 0.9f;
}

/* saber / blunt impact: a[0] = blade Hz (0 = blunt) */
static float v_saberhit(Voice *v) {
    float t = (float)v->n / FSR, e = fexp(-t * 22.0f), nz = frand(&v->rng);
    v->lp[0] += (nz - v->lp[0]) * 0.55f; float crackle = (nz - v->lp[0]) * e * (fsin(t * 140.0f) > -0.2f ? 1.0f : 0.2f);
    float thump = fsin(130.0f * t * fexp(-t * 6.0f) / 1.0f) * fexp(-t * 24.0f);
    float hz = v->a[0], ring = 0;
    if (hz > 0) ring = (fsin(hz * 6.0f * t) * 0.5f + fsin(hz * 9.3f * t) * 0.35f + fsin(hz * 16.6f * t) * 0.22f + fsin(hz * 24.1f * t) * 0.12f) * fexp(-t * 11.0f);
    v->lp[1] += ((hz > 0 ? nz * fexp(-t * 40.0f) * (fsin(t * 410.0f) > 0 ? 0.5f : 0.1f) : 0.0f) - v->lp[1]) * 0.35f; float sizzle = v->lp[1];
    int wk = (int)v->a[1]; float extra = 0;                                   /* what the blow is made of, for fighters without a blade */
    if (hz <= 0) switch (wk) {
        case 1: extra = (fsin(t * 2800.0f) * 0.5f + fsin(t * 1900.0f) * 0.3f) * fexp(-t * 70.0f) + nz * fexp(-t * 120.0f) * 0.4f; break;                          /* gun butt: a dry clack and a metal tick */
        case 2: extra = fsin(70.0f * t * fexp(-t * 5.0f)) * fexp(-t * 13.0f) * 0.9f + v->lp[0] * fexp(-t * 18.0f) * 0.5f; break;                                    /* heavy slap / thud: long low body */
        case 3: extra = (fsin(t * 3700.0f) * 0.4f + fsin(t * 5300.0f) * 0.28f + fsin(t * 2150.0f) * 0.32f) * fexp(-t * 17.0f); break;                              /* droid / chain: metal clang that rings */
        case 4: extra = fsin(t * 1300.0f * (1.0f - t * 1.5f)) * fexp(-t * 48.0f) * 0.7f; break;                                                                      /* wooden knock (spear, staff) */
        case 5: extra = (fsin(t * 160.0f) * 0.5f + (nz - v->lp[0]) * 0.6f * (fsin(t * 55.0f) > 0 ? 1.0f : 0.2f)) * fexp(-t * 9.0f); break;                          /* force whump with a little crackle */
        default: break; }
    v->lp[3] += (extra - v->lp[3]) * 0.30f; extra = v->lp[3];                  /* soften: no clicks from the added layer */
    return (crackle * 0.55f + thump * 0.9f + ring * 0.34f + sizzle * 0.22f + extra * 0.55f) * (t < (hz <= 0 ? 0.003f : 0.002f) ? t / (hz <= 0 ? 0.003f : 0.002f) : 1.0f);
}

/* blaster family: a[0] style 0 pistol 1 rifle 2 bowcaster 3 rocket 4 chain 5 sling 6 zapper */
static float v_blast(Voice *v) {
    float t = (float)v->n / FSR, x = t / ((float)v->dur / FSR); int st = (int)v->a[0]; float s = 0, nz = frand(&v->rng);
    float f = v->fc[0]; v->fc[0] *= v->fm[0]; float dt = f / FSR; v->ph[0] += dt; v->ph[0] -= floorf(v->ph[0]);
    float env = (1.0f - x) * (1.0f - x) * (t < 0.002f ? t / 0.002f : 1.0f);
    switch (st) {
    case 0: s = (saw_bl(v->ph[0], dt) * 0.6f + fsin(v->ph[0]) * 0.5f) * env * 0.38f; break;
    case 1: v->ph[1] += 80.0f / FSR; s = (saw_bl(v->ph[0], dt) * 0.55f + fsin(v->ph[1]) * 0.6f * (1.0f - x)) * env * 0.42f; break;
    case 2: s = (fsin(v->ph[0]) * 0.8f + tri_w(v->ph[0] * 3.0f) * 0.3f * (1.0f - x)) * env * 0.55f; break;
    case 3: v->lp[0] += (nz - v->lp[0]) * (0.03f + 0.12f * x); s = v->lp[0] * 4.0f * sinf(PI_F * x) + fsin(v->ph[0]) * 0.2f * env; break;
    case 4: s = (saw_bl(v->ph[0], dt) * 0.5f + nz * 0.2f) * env * 0.35f; break;
    case 5: s = fsin(v->ph[0] + 0.15f * fsin(t * 18.0f)) * env * 0.5f; break;
    default: s = sqr_bl(v->ph[0], dt, 0.35f) * env * 0.22f; break;
    }
    if (t < 0.006f) s += nz * 0.25f * (1.0f - t / 0.006f);        /* tiny click of the trigger */
    return s * 0.7f;
}

/* formant voice. a[]: 0 f0 start, 1 breath, 2 growl Hz, 3 growl depth, 4 vibrato depth, 5 pulse Hz (laugh/chirp gating, 0 = none), 6 shape 0 hurt 1 shout 2 cry, 7 gain */
static float v_vocal(Voice *v) {
    float x = (float)v->n / (float)v->dur, t = (float)v->n / FSR;
    float f = v->a[8]; v->a[8] *= v->fm[0]; float vib = 1.0f + v->a[4] * fsin(t * 5.8f); float fi = f * vib, dt = fi / FSR;
    v->ph[0] += dt; v->ph[0] -= floorf(v->ph[0]);
    float env; int sh = (int)v->a[6];
    if (sh == 0) env = (t < 0.015f ? t / 0.015f : 1.0f) * (1.0f - x) * (1.0f - x);
    else if (sh == 1) env = (x < 0.12f ? x / 0.12f : 1.0f) * (x > 0.6f ? (1.0f - x) / 0.4f : 1.0f);
    else env = (x < 0.06f ? x / 0.06f : 1.0f) * (1.0f - x * x);
    float am = 1.0f; if (v->a[3] > 0) am -= v->a[3] * (0.5f + 0.5f * fsin(t * v->a[2]));
    if (v->a[5] > 0) { float g = CLAMP(fsin(t * v->a[5]) * 2.5f + 0.4f, 0.0f, 1.0f); am *= g; }
    float nz = frand(&v->rng), src = saw_bl(v->ph[0], dt) * (1.0f - v->a[1]) + nz * v->a[1];
    float y = res_run(&v->r[0], src) * 1.0f + res_run(&v->r[1], src) * 0.75f + res_run(&v->r[2], src) * 0.45f;
    return y * env * am * v->a[7];
}

/* droid chatter: random FM chirps (a[0] = count, a[1] = base Hz, a[2] = direction: 1 up, -1 down, 0 mixed) */
static float v_beep(Voice *v) {
    float t = (float)v->n / FSR; int cnt = (int)v->a[0]; float per = ((float)v->dur / FSR) / cnt; int k = (int)(t / per); if (k >= cnt) return 0;
    float lt = t - k * per, x = lt / per; unsigned r = (unsigned)(k * 2654435761u + (unsigned)v->a[3]); float base = v->a[1] * (0.6f + 1.1f * ((r >> 8) & 255) / 255.0f);
    float dir = v->a[2] != 0 ? v->a[2] : (((r >> 16) & 1) ? 1.0f : -1.0f), f = base * (1.0f + dir * 0.4f * x);
    v->ph[0] += f / FSR; v->ph[1] += f * 2.01f / FSR; float env = x < 0.1f ? x / 0.1f : (x > 0.7f ? (1.0f - x) / 0.3f : 1.0f);
    return ((fsin(v->ph[0] + 0.12f * fsin(v->ph[1])) * 0.6f + fsin(v->ph[0] * 2.0f) * 0.1f)) * env * 0.8f;
}

/* Vader's respirator: a[0] = loudness. 4 s cycle: rasping inhale, pause, valve-pulsed exhale */
static float v_breath(Voice *v) {                                                              /* Vader's respirator: a rasping inhale, a valve clack, a deeper pumped exhale */
    if (v->n == 0) { res_set(&v->r[0], 900.0f, 520.0f); res_set(&v->r[1], 220.0f, 140.0f); res_set(&v->r[2], 2600.0f, 900.0f); }
    float t = (float)v->n / FSR, nz = frand(&v->rng), env = 0, ctr = 900.0f, low = 0, clack = 0;
    if (t < 1.45f) { float x = t / 1.45f; env = powf(sinf(PI_F * powf(x, 0.8f)), 1.6f); ctr = 780.0f + 1250.0f * x; env *= 0.82f + 0.18f * fsin(t * 17.0f); low = 0.25f * env; }                 /* inhale: bright, rising */
    else if (t < 1.62f) { float x = t - 1.50f; if (x > 0 && x < 0.075f) clack = nz * fexp(-x * 70.0f) * (x < 0.004f ? x / 0.004f : 1.0f) * 0.32f; }                                                                       /* valve */
    else if (t < 3.62f) { float x = (t - 1.62f) / 2.0f; env = (x < 0.06f ? x / 0.06f : 1.0f) * fexp(-x * 2.0f) * (1.0f - x * x); ctr = 720.0f - 360.0f * x; env *= 0.78f + 0.22f * fsin(t * 31.0f); low = 0.9f * env; }  /* exhale: lower, pumped */
    v->lp[0] += (nz - v->lp[0]) * 0.22f; float hiss = nz - v->lp[0];                           /* high-passed noise: the sizzle on top of the band */
    if ((v->n & 31) == 0) res_tune(&v->r[0], ctr, 520.0f);
    float band = res_run(&v->r[0], nz) * 2.1f, body = res_run(&v->r[1], nz) * 1.6f * low, tick = res_run(&v->r[2], nz) * clack * 4.0f;
    float pump = (fsin(t * 58.0f) * 0.6f + fsin(t * 116.0f) * 0.25f) * 0.09f * (env > 0 ? 0.35f + 0.65f * env : 0.0f);
    float out = (band * env + hiss * 0.16f * env + body + pump + tick * 0.7f + clack * 0.25f) * v->a[0] * 0.78f;
    v->lp[2] += (out - v->lp[2]) * 0.40f; return v->lp[2];
}

static float voice_sample(Voice *v) {
    float s;
    switch (v->kind) { case K_RECIPE: s = v_recipe(v); break; case K_SWING: s = v_swing(v); break; case K_SABERHIT: s = v_saberhit(v); break;
                       case K_BLAST: s = v_blast(v); break; case K_VOCAL: s = v_vocal(v); break; case K_BEEP: s = v_beep(v); break; default: s = v_breath(v); }
    int left = v->dur - v->n; float fade = left < 160 ? left / 160.0f : 1.0f;                  /* 5 ms fade-out: no clicks at the end */
    v->n++; return s * fade;
}

/* start a formant voice: vowel formants F1..F3, f0 glides from f0a to f0b over dur seconds */
static Voice *vocal(float f0a, float f0b, float dur, float F1, float F2, float F3, float bw, float breath, float growl_hz, float growl_d, float vib, float pulse, int shape, float gain, int pan, int vol) {
    Voice *v = alloc_voice(K_VOCAL, dur, pan, vol);
    v->a[0] = f0a; v->a[1] = breath; v->a[2] = growl_hz; v->a[3] = growl_d; v->a[4] = vib; v->a[5] = pulse; v->a[6] = (float)shape; v->a[7] = gain * 0.52f; v->a[8] = f0a;
    v->fm[0] = powf(f0b / f0a, 1.0f / (dur * FSR));
    res_set(&v->r[0], F1, bw); res_set(&v->r[1], F2, bw * 1.3f); res_set(&v->r[2], F3, bw * 1.8f); return v;
}
static Voice *beeps(int count, float dur, float base, float dir, int seed, int pan, int vol) {
    Voice *v = alloc_voice(K_BEEP, dur, pan, vol); v->a[0] = (float)count; v->a[1] = base; v->a[2] = dir; v->a[3] = (float)seed; return v;
}

/* vowels */
#define V_AH 730, 1090, 2440
#define V_OH 570, 840, 2410
#define V_UH 640, 1190, 2390
#define V_EH 530, 1840, 2480
#define V_EE 270, 2290, 3010
#define V_OO 330, 870, 2240

enum { EV_ATK, EV_HURT, EV_KO, EV_INTRO, EV_WIN };
#include "voice_trim.h"        /* static const unsigned short VOICE_TRIM[44][5], percent */
static void fighter_voice(int pre, int ev, int pan, int vol) {
    vol = vol * VOICE_TRIM[pre][ev] / 100;                                           /* per-voice loudness trim measured by pc/test_audio --trim */
    const Profile *P = &PROF[pre]; float k = powf(2.0f, P->pitch / 12.0f); unsigned sd = (unsigned)(pre * 131 + ev * 17);
    switch (P->vk) {
    case VK_MALE:  { float f = 118 * k;
        if (ev == EV_ATK) vocal(f * 1.0f, f * 1.28f, 0.22f, V_AH, 90, 0.10f, 0, 0, 0.01f, 0, 1, 1.0f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.25f, f * 0.85f, 0.24f, V_OH, 100, 0.12f, 0, 0, 0.01f, 0, 0, 1.0f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.35f, f * 0.55f, 1.15f, V_AH, 90, 0.08f, 0, 0, 0.02f, 0, 2, 1.0f, pan, vol);
        else vocal(f * 0.9f, f * 1.2f, 0.34f, V_AH, 90, 0.10f, 0, 0, 0.012f, 0, 1, 0.9f, pan, vol); } break;
    case VK_FEM:   { float f = 215 * k;
        if (ev == EV_ATK) vocal(f, f * 1.25f, 0.2f, V_AH, 100, 0.08f, 0, 0, 0.012f, 0, 1, 0.9f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.3f, f * 0.9f, 0.22f, V_EH, 110, 0.10f, 0, 0, 0.012f, 0, 0, 0.9f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.4f, f * 0.6f, 1.1f, V_AH, 100, 0.06f, 0, 0, 0.025f, 0, 2, 0.9f, pan, vol);
        else vocal(f * 0.95f, f * 1.25f, 0.3f, V_AH, 100, 0.08f, 0, 0, 0.012f, 0, 1, 0.85f, pan, vol); } break;
    case VK_DEEP:  { float f = 72 * k;                                         /* Vader: low, resonant, a touch of helmet rasp */
        if (ev == EV_ATK) vocal(f, f * 1.2f, 0.3f, 380, 900, 2100, 70, 0.14f, 38, 0.3f, 0.004f, 0, 1, 1.15f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.3f, f * 0.8f, 0.3f, 380, 800, 2000, 70, 0.14f, 38, 0.3f, 0, 0, 0, 1.15f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.3f, f * 0.45f, 1.5f, 400, 850, 2100, 70, 0.16f, 38, 0.35f, 0.01f, 0, 2, 1.15f, pan, vol);
        else vocal(f * 0.9f, f * 0.8f, 0.7f, 360, 800, 2000, 65, 0.16f, 40, 0.3f, 0.004f, 0, 1, 1.15f, pan, vol); } break;
    case VK_YODA:  { float f = 250 * k;
        if (ev == EV_ATK) vocal(f * 0.9f, f * 1.4f, 0.2f, V_AH, 110, 0.15f, 22, 0.25f, 0.015f, 0, 1, 0.9f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.4f, f * 0.8f, 0.3f, V_EE, 110, 0.15f, 24, 0.25f, 0.02f, 0, 0, 0.9f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.2f, f * 0.5f, 1.2f, V_AH, 100, 0.12f, 20, 0.3f, 0.03f, 0, 2, 0.9f, pan, vol);
        else vocal(f * 0.8f, f * 0.95f, 0.55f, V_UH, 100, 0.12f, 18, 0.25f, 0.02f, 0, 1, 0.85f, pan, vol); } break;   /* "hmmm" */
    case VK_WOOK:  { float f = 82 * k;
        if (ev == EV_ATK) vocal(f * 1.3f, f * 1.0f, 0.45f, 650, 1000, 2200, 140, 0.32f, 42, 0.5f, 0.03f, 0, 1, 1.0f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.6f, f * 0.9f, 0.4f, 600, 1000, 2100, 130, 0.25f, 36, 0.5f, 0.03f, 0, 0, 1.0f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.5f, f * 0.6f, 1.5f, 650, 950, 2100, 140, 0.30f, 36, 0.55f, 0.04f, 0, 2, 1.0f, pan, vol);
        else vocal(f * 1.1f, f * 1.7f, 0.9f, 700, 1050, 2200, 140, 0.30f, 40, 0.5f, 0.05f, 0, 1, 1.0f, pan, vol); } break;    /* roar */
    case VK_HUTT:  { float f = 52 * k;
        if (ev == EV_ATK) vocal(f * 1.2f, f, 0.4f, 420, 800, 1800, 100, 0.2f, 28, 0.4f, 0.01f, 0, 1, 1.15f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.5f, f * 0.9f, 0.4f, 450, 800, 1800, 100, 0.2f, 28, 0.4f, 0.01f, 0, 0, 1.15f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.6f, f * 0.6f, 1.6f, 450, 850, 1900, 100, 0.2f, 24, 0.4f, 0.02f, 0, 2, 1.15f, pan, vol);
        else vocal(f * 1.3f, f * 1.0f, 1.2f, 480, 900, 2000, 100, 0.15f, 28, 0.35f, 0.02f, 5.5f, 1, 1.15f, pan, vol); } break;  /* "ho-ho-ho" */
    case VK_R2:    { if (ev == EV_ATK) beeps(3, 0.28f, 900, 1, (int)sd, pan, vol); else if (ev == EV_HURT) beeps(2, 0.25f, 1500, -1, (int)sd, pan, vol);
                     else if (ev == EV_KO) beeps(5, 1.0f, 1400, -1, (int)sd, pan, vol); else beeps(7, 0.9f, 800, 0, (int)sd, pan, vol); } break;
    case VK_BOT:   { float f = 98 * k;                                         /* droids: buzzy, metallic, no vibrato */
        if (ev == EV_ATK) vocal(f, f * 1.2f, 0.25f, 600, 1400, 2900, 160, 0.30f, 70, 0.6f, 0, 0, 1, 0.9f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.4f, f * 0.7f, 0.25f, 500, 1500, 3000, 160, 0.35f, 80, 0.7f, 0, 0, 0, 0.9f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.2f, f * 0.3f, 1.2f, 500, 1300, 2800, 160, 0.30f, 60, 0.8f, 0, 0, 2, 0.9f, pan, vol);
        else vocal(f, f * 1.1f, 0.5f, 600, 1400, 2900, 160, 0.25f, 66, 0.6f, 0, 0, 1, 0.9f, pan, vol); } break;
    case VK_MASK:  { float f = 112 * k;                                        /* helmet voices: narrow, band-limited, noisy */
        if (ev == EV_ATK) vocal(f, f * 1.2f, 0.2f, 500, 1500, 2600, 120, 0.22f, 0, 0, 0.004f, 0, 1, 1.0f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.3f, f * 0.8f, 0.22f, 450, 1400, 2500, 120, 0.25f, 0, 0, 0, 0, 0, 1.0f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.3f, f * 0.5f, 1.0f, 500, 1450, 2600, 120, 0.22f, 0, 0, 0.01f, 0, 2, 1.0f, pan, vol);
        else vocal(f * 0.9f, f * 1.1f, 0.3f, 500, 1500, 2600, 120, 0.2f, 0, 0, 0.004f, 0, 1, 0.9f, pan, vol); } break;
    case VK_GROGU: { float f = 560 * k;
        if (ev == EV_ATK) vocal(f, f * 1.3f, 0.18f, V_EE, 120, 0.1f, 0, 0, 0.02f, 0, 1, 0.8f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.4f, f * 0.9f, 0.25f, V_EE, 120, 0.1f, 0, 0, 0.02f, 0, 0, 0.8f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.3f, f * 0.6f, 0.9f, V_EH, 120, 0.1f, 0, 0, 0.04f, 0, 2, 0.8f, pan, vol);
        else vocal(f * 0.9f, f * 1.2f, 0.5f, V_EH, 120, 0.1f, 0, 0, 0.03f, 6.0f, 1, 0.8f, pan, vol); } break;      /* coo */
    case VK_JAR:   { float f = 190 * k;
        if (ev == EV_ATK) vocal(f, f * 1.6f, 0.3f, V_OO, 100, 0.05f, 0, 0, 0.05f, 0, 1, 0.9f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.7f, f * 0.8f, 0.4f, V_OH, 100, 0.05f, 0, 0, 0.06f, 0, 0, 0.9f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.8f, f * 0.5f, 1.3f, V_OO, 100, 0.05f, 0, 0, 0.07f, 0, 2, 0.9f, pan, vol);
        else vocal(f * 0.9f, f * 1.5f, 0.8f, V_OO, 100, 0.05f, 0, 0, 0.07f, 4.5f, 1, 0.9f, pan, vol); } break;      /* "yoy-yoy" */
    case VK_EWOK:  { float f = 380 * k;
        if (ev == EV_ATK) vocal(f, f * 1.4f, 0.2f, V_EE, 110, 0.12f, 0, 0, 0.03f, 11.0f, 1, 0.8f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.5f, f * 0.9f, 0.22f, V_EH, 110, 0.12f, 0, 0, 0.03f, 0, 0, 0.8f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.4f, f * 0.6f, 0.9f, V_EH, 110, 0.12f, 0, 0, 0.04f, 7.0f, 2, 0.8f, pan, vol);
        else vocal(f, f * 1.2f, 0.6f, V_EE, 110, 0.12f, 0, 0, 0.03f, 9.0f, 1, 0.8f, pan, vol); } break;
    case VK_ALIEN: { float f = 140 * k;                                        /* raspy hiss */
        if (ev == EV_ATK) vocal(f, f * 1.2f, 0.25f, 520, 1700, 2700, 130, 0.45f, 0, 0, 0.01f, 0, 1, 0.9f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.3f, f * 0.8f, 0.25f, 500, 1600, 2700, 130, 0.45f, 0, 0, 0, 0, 0, 0.9f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.3f, f * 0.5f, 1.1f, 520, 1700, 2700, 130, 0.45f, 0, 0, 0.02f, 0, 2, 0.9f, pan, vol);
        else vocal(f, f * 1.1f, 0.5f, 520, 1700, 2700, 130, 0.5f, 0, 0, 0.01f, 0, 1, 0.85f, pan, vol); } break;
    case VK_FISH:  { float f = 105 * k;                                        /* gulpy */
        if (ev == EV_ATK) vocal(f, f * 1.3f, 0.25f, 450, 1100, 2400, 110, 0.12f, 33, 0.7f, 0.01f, 0, 1, 1.0f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.3f, f * 0.8f, 0.25f, 450, 1000, 2300, 110, 0.12f, 33, 0.7f, 0, 0, 0, 1.0f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.3f, f * 0.5f, 1.1f, 450, 1000, 2300, 110, 0.12f, 33, 0.7f, 0.02f, 0, 2, 1.0f, pan, vol);
        else vocal(f, f * 1.1f, 0.5f, 450, 1100, 2400, 110, 0.12f, 30, 0.7f, 0.01f, 0, 1, 0.95f, pan, vol); } break;
    case VK_PALP:  { float f = 108 * k;                                        /* the cackle */
        if (ev == EV_ATK) vocal(f, f * 1.2f, 0.3f, 500, 1250, 2500, 90, 0.35f, 0, 0, 0.02f, 0, 1, 0.95f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.4f, f * 0.8f, 0.3f, 480, 1200, 2400, 90, 0.35f, 0, 0, 0.01f, 0, 0, 0.95f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.5f, f * 0.5f, 1.4f, 500, 1250, 2500, 90, 0.35f, 0, 0, 0.03f, 0, 2, 0.95f, pan, vol);
        else vocal(f * 1.2f, f * 1.0f, 1.3f, V_AH, 90, 0.30f, 0, 0, 0.03f, 6.5f, 1, 0.95f, pan, vol); } break;
    default:       { float f = 100 * k;                                        /* VK_SITH: low and grainy */
        if (ev == EV_ATK) vocal(f, f * 1.3f, 0.26f, V_AH, 85, 0.22f, 0, 0, 0.01f, 0, 1, 1.0f, pan, vol);
        else if (ev == EV_HURT) vocal(f * 1.3f, f * 0.8f, 0.26f, V_OH, 90, 0.2f, 0, 0, 0.01f, 0, 0, 1.0f, pan, vol);
        else if (ev == EV_KO) vocal(f * 1.4f, f * 0.5f, 1.2f, V_AH, 90, 0.2f, 0, 0, 0.02f, 0, 2, 1.0f, pan, vol);
        else vocal(f * 0.9f, f * 1.2f, 0.4f, V_AH, 85, 0.22f, 0, 0, 0.012f, 0, 1, 0.95f, pan, vol); } break;
    }
}

static void weapon_swing(const Profile *P, int pan, int vol) {
    Voice *v;
    switch (P->wk) {
    case WK_SABER: v = alloc_voice(K_SWING, 0.30f, pan, vol); v->a[0] = (float)P->hz; v->a[1] = 0; break;
    case WK_DUAL:  v = alloc_voice(K_SWING, 0.30f, pan, vol); v->a[0] = (float)P->hz; v->a[1] = 1; break;
    case WK_DSABER: v = alloc_voice(K_SWING, 0.34f, pan, vol); v->a[0] = (float)P->hz; v->a[1] = 2; break;
    case WK_CROSS: v = alloc_voice(K_SWING, 0.32f, pan, vol); v->a[0] = (float)P->hz; v->a[1] = 3; break;
    case WK_NONE: case WK_BLUNT: v = alloc_voice(K_SWING, 0.24f, pan, (int)(vol * 0.9f)); v->a[0] = 0; break;
    default: v = alloc_voice(K_SWING, 0.20f, pan, (int)(vol * 0.8f)); v->a[0] = 0; break;     /* gun-butt / claw swipe: just air */
    }
}
static void weapon_blast(const Profile *P, int pan, int vol) {
    static const int style[] = { 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 0 };          /* by WK_* */
    static const float durs[] = { 0, .2f, .2f, .2f, .2f, .17f, .24f, .34f, .55f, .11f, .15f, .14f, .1f };
    static const float f0s[] = { 0, 0, 0, 0, 0, 2200, 1500, 200, 380, 1900, 280, 1200, 0 }, f1s[] = { 0, 0, 0, 0, 0, 320, 210, 52, 1700, 420, 900, 2600, 0 };
    int w = P->wk;
    if (w < WK_PISTOL || w == WK_BLUNT) {                                   /* force push / throw: a swelling whoosh with a low thump */
        Voice *f = alloc_voice(K_BLAST, 0.38f, pan, vol); f->a[0] = 3; f->fc[0] = 95; f->fm[0] = powf(60.0f / 95.0f, 1.0f / (0.38f * FSR)); return;
    }
    Voice *v = alloc_voice(K_BLAST, durs[w], pan, vol); v->a[0] = (float)style[w]; float k = powf(2.0f, P->pitch / 36.0f);
    v->fc[0] = f0s[w] * k; v->fm[0] = powf(f1s[w] / f0s[w], 1.0f / (durs[w] * FSR));
}

void synth_sfx_who(int id, int pre, int pan, int vol) {
    if (id < 0 || id >= SY_COUNT) return;
    const Profile *P = (pre >= 0 && pre < 44) ? &PROF[pre] : NULL; Voice *v;
    float sabre = P && (P->wk >= WK_SABER && P->wk <= WK_CROSS) ? (float)P->hz : 0.0f;
    switch (id) {
    case 0: if (P) weapon_swing(P, pan, vol); else { v = alloc_voice(K_RECIPE, 0.2f, pan, vol); start_recipe(v, 0, 1.0f, 1.0f); } break;
    case 1: v = alloc_voice(K_SABERHIT, 0.34f, pan, vol); v->a[0] = sabre;
        if (P && sabre <= 0) { switch (P->wk) { case WK_PISTOL: case WK_RIFLE: case WK_ROCKET: v->a[1] = 1; break; case WK_BLUNT: case WK_BOW: v->a[1] = 2; break;
                                  case WK_CHAIN: case WK_ZAPPER: v->a[1] = 3; break; case WK_SLING: v->a[1] = 4; break; case WK_NONE: v->a[1] = 5; break; default: break; } }
        break;
    case 2: if (P) weapon_blast(P, pan, vol); else { v = alloc_voice(K_RECIPE, 0.3f, pan, vol); start_recipe(v, 2, 1.0f, 1.0f); } break;
    case 3: case 9: v = alloc_voice(K_RECIPE, 0.6f, pan, vol); start_recipe(v, id, sabre > 0 ? sabre / 150.0f : 1.0f, 1.0f); break;
    case 7: v = alloc_voice(K_RECIPE, 0.6f, pan, vol); start_recipe(v, 7, P && (P->vk == VK_SITH || P->vk == VK_PALP) ? 0.8f : 1.0f, 1.0f); break;
    case SY_V_ATK: if (P) fighter_voice(pre, EV_ATK, pan, vol); break;
    case SY_V_HURT: if (P) fighter_voice(pre, EV_HURT, pan, vol); break;
    case SY_V_KO: if (P) fighter_voice(pre, EV_KO, pan, vol); break;
    case SY_V_INTRO: if (P) fighter_voice(pre, EV_INTRO, pan, vol); break;
    case SY_V_WIN: if (P) fighter_voice(pre, EV_WIN, pan, vol); break;
    case SY_BREATH: v = alloc_voice(K_BREATH, 3.95f, pan, vol); v->a[0] = 1.0f; break;
    case SY_STEP0: case SY_STEP1: case SY_STEP2: case SY_STEP3: case SY_STEP4: case SY_STEP5:
        v = alloc_voice(K_RECIPE, 0.3f, pan, vol); start_recipe(v, id, vol >= 90 ? 0.62f : 1.0f, 1.0f); break;       /* heavy landings sound lower */
    case SY_IGNITE: if (sabre > 0) { v = alloc_voice(K_RECIPE, 0.8f, pan, vol); start_recipe(v, id, sabre / 130.0f, 1.0f); } break;
    default: v = alloc_voice(K_RECIPE, 0.8f, pan, vol); start_recipe(v, id, 1.0f, 1.0f); break;
    }
}
void synth_sfx(int id) { synth_sfx_who(id, -1, 0, 100); }

/* ------------------------------------------------------------------ arena atmospheres */
typedef struct { float wlp, wlfo, wdep, wlvl, hiss, tone, tlvl, tlfo, crick, rumble; } Amb;
static const Amb AMB[28] = {
    /* 0 arena     */ { .03f, .10f, .5f, .10f, 0, 0, 0, 0, 0, 0 },     /* 1 trench   */ { .05f, .20f, .2f, .05f, .02f, 55, .10f, .3f, 0, 0 },
    /* 2 theed     */ { .02f, .08f, .3f, .05f, 0, 82, .06f, .2f, 0, 0 }, /* 3 mustafar */ { .012f, .15f, .6f, .22f, .03f, 0, 0, 0, 0, .30f },
    /* 4 hoth      */ { .08f, .12f, .8f, .34f, .03f, 0, 0, 0, 0, 0 },    /* 5 cloud    */ { .04f, .10f, .5f, .14f, 0, 96, .04f, .1f, 0, 0 },
    /* 6 tatooine  */ { .05f, .09f, .7f, .16f, .01f, 0, 0, 0, 0, 0 },    /* 7 endor    */ { .03f, .12f, .6f, .10f, 0, 0, 0, 0, .05f, 0 },
    /* 8 geonosis  */ { .05f, .08f, .6f, .14f, .01f, 60, .05f, .15f, 0, 0 }, /* 9 kamino  */ { .06f, .10f, .4f, .06f, .26f, 0, 0, 0, 0, .05f },
    /* 10 coruscant*/ { .03f, .30f, .3f, .08f, .01f, 90, .06f, .5f, 0, .05f }, /* 11 naboo  */ { .03f, .10f, .5f, .08f, 0, 0, 0, 0, .03f, 0 },
    /* 12 kashyyyk */ { .03f, .10f, .5f, .10f, 0, 0, 0, 0, .05f, 0 },    /* 13 jedha   */ { .05f, .08f, .7f, .16f, 0, 0, 0, 0, 0, 0 },
    /* 14 dagobah  */ { .02f, .15f, .4f, .08f, .02f, 48, .04f, .12f, .07f, .04f }, /* 15 barge */ { .05f, .10f, .6f, .16f, .01f, 70, .05f, .6f, 0, 0 },
    /* 16 yavin    */ { .03f, .10f, .5f, .09f, 0, 0, 0, 0, .06f, 0 },    /* 17 scarif  */ { .035f, .13f, .9f, .22f, .02f, 0, 0, 0, 0, 0 },
    /* 18 starkiller*/{ .07f, .12f, .7f, .20f, .02f, 45, .08f, .2f, 0, 0 }, /* 19 takodana*/ { .035f, .12f, .8f, .18f, .01f, 0, 0, 0, .02f, 0 },
    /* 20 mandalore*/ { .03f, .10f, .4f, .06f, 0, 110, .04f, .3f, 0, 0 }, /* 21 exegol  */ { .015f, .10f, .6f, .16f, .02f, 41, .10f, .07f, 0, .18f },
    /* 22 temple   */ { .02f, .08f, .4f, .05f, 0, 72, .05f, .1f, 0, 0 }, /* 23 order66 */ { .06f, .14f, .8f, .20f, .03f, 38, .07f, .06f, 0, .22f },
    /* 24 office  */ { .02f, .06f, .3f, .04f, 0, 60, .04f, .05f, 0, .08f }, /* 25 senate  */ { .05f, .20f, .9f, .16f, .01f, 0, 0, 0, 0, .06f },
    /* 26 throne  */ { .02f, .06f, .5f, .06f, 0, 55, .09f, .05f, 0, .25f }, /* 27 reactor */ { .05f, .10f, .7f, .14f, .03f, 48, .10f, .10f, 0, .30f },
};
static int amb_cur = -1; static float amb_fade, amb_t, amb_lp1, amb_lp2, amb_hp; static unsigned amb_rng = 4242;
void synth_ambient(int stage) { if (stage < -1 || stage >= 28) stage = -1; if (stage != amb_cur) { amb_cur = stage; amb_lp1 = amb_lp2 = amb_hp = 0; amb_fade = 0; } }
static float ambient_sample(void) {
    if (amb_cur < 0) { amb_fade = 0; return 0; }
    const Amb *A = &AMB[amb_cur]; amb_t += 1.0f / FSR; if (amb_fade < 1) amb_fade += 1.0f / (FSR * 1.5f);
    float nz = frand(&amb_rng); amb_lp1 += (nz - amb_lp1) * A->wlp; amb_lp2 += (amb_lp1 - amb_lp2) * 0.5f; amb_hp += (nz - amb_hp) * 0.25f;
    float o = amb_lp2 * A->wlvl * 9.0f * (1.0f - A->wdep * 0.5f + A->wdep * 0.5f * fsin(amb_t * A->wlfo));
    o += (nz - amb_hp) * A->hiss * (0.8f + 0.2f * fsin(amb_t * 0.7f));
    if (A->tone > 0) o += (fsin(amb_t * A->tone) * 0.7f + fsin(amb_t * A->tone * 1.505f) * 0.3f) * A->tlvl * (0.7f + 0.3f * fsin(amb_t * A->tlfo));
    if (A->crick > 0) { float g = fsin(amb_t * 7.3f) > 0.3f ? 1.0f : 0.0f; o += fsin(amb_t * 4300.0f) * g * A->crick * (0.5f + 0.5f * fsin(amb_t * 0.4f)) * 0.4f; }
    if (A->rumble > 0) o += amb_lp2 * A->rumble * 14.0f * (0.5f + 0.5f * fsin(amb_t * 0.23f)) + fsin(amb_t * 38.0f) * A->rumble * 0.12f;
    return o * amb_fade * 0.55f;
}

/* ------------------------------------------------------------------ music: orchestral tracker */
enum { I_BRASS, I_HORN, I_STR, I_STAC, I_BASS, I_HARP, I_FLUTE, I_CHOIR, I_BELL, I_TRUMP, I_COUNT };
enum { O_SAW3, O_SAW2, O_SAWSUB, O_PLUCK, O_FLUTE, O_CHOIR, O_BELL };
typedef struct { float att, dec, sus, rel, cut, cenv, det, vib; int osc; } Inst;
static const Inst INST[I_COUNT] = {
    /* brass  */ { 0.050f, 0.30f, 0.78f, 0.16f, 650, 3300, 0.0035f, 0.0030f, O_SAW3 },
    /* horn   */ { 0.100f, 0.30f, 0.80f, 0.22f, 520, 1700, 0.0030f, 0.0040f, O_SAW3 },
    /* strings*/ { 0.220f, 0.20f, 0.85f, 0.40f, 1300, 2400, 0.0060f, 0.0040f, O_SAW3 },
    /* staccato*/{ 0.008f, 0.14f, 0.00f, 0.07f, 1700, 3000, 0.0040f, 0.0000f, O_SAW2 },
    /* bass   */ { 0.030f, 0.18f, 0.85f, 0.14f, 420, 800, 0.0000f, 0.0020f, O_SAWSUB },
    /* harp   */ { 0.002f, 0.60f, 0.00f, 0.25f, 5000, 0, 0.0000f, 0.0000f, O_PLUCK },
    /* flute  */ { 0.070f, 0.10f, 0.85f, 0.14f, 4000, 0, 0.0000f, 0.0060f, O_FLUTE },
    /* choir  */ { 0.280f, 0.20f, 0.85f, 0.45f, 3500, 0, 0.0040f, 0.0040f, O_CHOIR },
    /* bell   */ { 0.002f, 1.00f, 0.00f, 0.60f, 6000, 0, 0.0000f, 0.0000f, O_BELL },
    /* trumpet*/ { 0.035f, 0.20f, 0.80f, 0.12f, 900, 4200, 0.0030f, 0.0035f, O_SAW2 },
};
typedef struct { int inst; float vol, pan; const char *notes; } Part;
#define MAXPARTS 11
#define MAXSTEPS 512
typedef struct { const char *name; int bpm, tpb, nparts; Part part[MAXPARTS]; const char *drums; } Song;

#include "music_data.h"          /* generated by tools/compose.py: static const Song SONGS[MUS_COUNT] */

typedef struct { signed char note[MAXSTEPS]; } Line;
typedef struct { Line part[MAXPARTS]; char drum[MAXSTEPS]; int steps, ready; } Pattern;
static Pattern pats[MUS_COUNT];

static int note_midi(const char *s, const char **end) {
    static const int base[7] = { 9, 11, 0, 2, 4, 5, 7 };
    if (*s < 'A' || *s > 'G') return -1;
    int n = base[*s - 'A']; s++; if (*s == '#') { n++; s++; } else if (*s == 'b') { n--; s++; }
    if (*s < '0' || *s > '9') return -1; int oct = *s - '0'; s++; *end = s; return 12 * (oct + 1) + n;
}
static int parse_notes(const char *str, signed char *out, int max) {
    int n = 0;
    while (*str) {
        while (*str == ' ') str++; if (!*str) break;
        int midi, len = 1; const char *e;
        if (*str == 'r') { midi = 0; e = str + 1; } else { midi = note_midi(str, &e); if (midi < 0) return -1; }
        if (*e == ':') { len = 0; e++; while (*e >= '0' && *e <= '9') len = len * 10 + (*e++ - '0'); }
        if (len < 1 || n + len > max) return -1;
        out[n++] = (signed char)midi; for (int k = 1; k < len; k++) out[n++] = -1;
        str = e;
    }
    return n;
}
static void build(int t) {
    Pattern *p = &pats[t]; const Song *s = &SONGS[t]; p->ready = 1; p->steps = 0; if (!s->bpm) return;
    int steps = -1;
    for (int k = 0; k < s->nparts; k++) { int n = parse_notes(s->part[k].notes, p->part[k].note, MAXSTEPS); if (n < 0) return; if (steps < 0 || n < steps) steps = n; }
    int d = (int)strlen(s->drums); if (d > MAXSTEPS) d = MAXSTEPS; memcpy(p->drum, s->drums, (size_t)d); if (d < steps) steps = d;
    p->steps = steps;
}
int synth_selftest(char *rep, int cap) {
    int bad = 0, off = 0;
    for (int t = 1; t < MUS_COUNT; t++) {
        const Song *s = &SONGS[t]; static signed char tmp[MAXSTEPS]; int first = -1, ok = s->bpm > 0 && s->nparts > 0;
        for (int k = 0; k < s->nparts && ok; k++) { int n = parse_notes(s->part[k].notes, tmp, MAXSTEPS); if (n <= 0 || (first >= 0 && n != first)) ok = 0; if (first < 0) first = n; }
        if (ok && (int)strlen(s->drums) != first) ok = 0;
        if (!ok) bad++;
        off += snprintf(rep + off, off < cap ? cap - off : 0, "track %d %-12s bpm %3d tpb %d parts %2d steps %3d %s\n", t, s->name, s->bpm, s->tpb, s->nparts, first, ok ? "ok" : "MISMATCH");
    }
    return bad;
}
static const int STAGE_TRACK[28] = {      /* arena -> battle track */
    /* 0 arena */ 0, /* 1 trench */ 1, /* 2 theed */ 3, /* 3 mustafar */ 3, /* 4 hoth */ 5, /* 5 cloud */ 5, /* 6 tatooine */ 4, /* 7 endor */ 5, /* 8 geonosis */ 2,
    /* 9 kamino */ 1, /* 10 coruscant */ 2, /* 11 naboo */ 0, /* 12 kashyyyk */ 5, /* 13 jedha */ 4, /* 14 dagobah */ 5, /* 15 barge */ 4, /* 16 yavin */ 0, /* 17 scarif */ 2,
    /* 18 starkiller */ 3, /* 19 takodana */ 4, /* 20 mandalore */ 1, /* 21 exegol */ 3, /* 22 temple */ 2, /* 23 order 66 */ 3, /* 24 office */ 2, /* 25 senate */ 0, /* 26 throne */ 3, /* 27 reactor */ 5 };
int synth_battle_track(int stage) { return MUS_BATTLE0 + STAGE_TRACK[(stage < 0 || stage >= 28) ? 0 : stage]; }

typedef struct { int on, stage, note, inst; float f, env, kA, kD, kR, sus, ph[3], lp1, lp2, vph, age, vol, pan, gl, gr; Res r[2]; unsigned rng; } MV;
typedef struct { MV v[2]; int cur; } PartState;
static PartState ps[MAXPARTS];
typedef struct { float t, ph, f; int kind; float pan; } Drum;
static Drum drum[8]; static int ndrum;
static int cur_track = MUS_NONE, mstep, mstep_pos; static float mfade; static unsigned mrng = 99;

void synth_volume(float m, float s) { mvol = CLAMP(m, 0.0f, 1.0f); svol = CLAMP(s, 0.0f, 1.0f); }
void synth_init(void) { }
void synth_music(int t) {
    if (t == cur_track) return;
    if (t < 0 || t >= MUS_COUNT) t = MUS_NONE;
    cur_track = t; mstep = 0; mstep_pos = 0; mfade = 0; memset(ps, 0, sizeof ps); memset(drum, 0, sizeof drum);
    if (t && !pats[t].ready) build(t);
}
static float midi_hz(int n) { return 440.0f * powf(2.0f, (n - 69) / 12.0f); }

static void mv_start(MV *m, int inst, int note, float vol, float pan, unsigned seed) {
    const Inst *I = &INST[inst]; memset(m, 0, sizeof *m);
    m->on = 1; m->inst = inst; m->note = note; m->f = midi_hz(note); m->vol = vol; m->pan = pan; m->rng = seed; m->gl = cosf((pan + 1.0f) * 0.25f * PI_F); m->gr = sinf((pan + 1.0f) * 0.25f * PI_F);
    m->kA = 1.0f / (I->att * FSR); m->kD = 1.0f - fexp(-3.0f / (I->dec * FSR)); m->kR = fexp(-6.0f / (I->rel * FSR)); m->sus = I->sus;
    m->ph[0] = (seed & 255) / 255.0f; m->ph[1] = ((seed >> 8) & 255) / 255.0f; m->ph[2] = ((seed >> 16) & 255) / 255.0f;
    if (I->osc == O_CHOIR) { res_set(&m->r[0], 700.0f + (note % 5) * 25.0f, 110.0f); res_set(&m->r[1], 1100.0f, 140.0f); }
}
static float mv_sample(MV *m) {
    const Inst *I = &INST[m->inst];
    if (m->stage == 0) { m->env += m->kA; if (m->env >= 1.0f) { m->env = 1.0f; m->stage = 1; } }
    else if (m->stage == 1) { m->env += (m->sus - m->env) * m->kD; if (m->sus == 0 && m->env < 0.002f) { m->on = 0; return 0; } }
    else { m->env *= m->kR; if (m->env < 0.0008f) { m->on = 0; return 0; } }
    m->age += 1.0f / FSR; m->vph += 5.4f / FSR;
    float vib = 1.0f + I->vib * fsin(m->vph) * (m->age > 0.25f ? 1.0f : m->age * 4.0f), f = m->f * vib, o = 0;
    switch (I->osc) {
    case O_SAW3: for (int k = 0; k < 3; k++) { float ff = f * (1.0f + I->det * (k - 1)), dt = ff / FSR; m->ph[k] += dt; m->ph[k] -= floorf(m->ph[k]); o += saw_bl(m->ph[k], dt); } o *= 0.34f; break;
    case O_SAW2: for (int k = 0; k < 2; k++) { float ff = f * (1.0f + I->det * (2 * k - 1)), dt = ff / FSR; m->ph[k] += dt; m->ph[k] -= floorf(m->ph[k]); o += saw_bl(m->ph[k], dt); } o *= 0.5f; break;
    case O_SAWSUB: { float dt = f / FSR; m->ph[0] += dt; m->ph[0] -= floorf(m->ph[0]); m->ph[1] += dt * 0.5f; m->ph[1] -= floorf(m->ph[1]); o = saw_bl(m->ph[0], dt) * 0.55f + fsin(m->ph[1]) * 0.6f; } break;
    case O_PLUCK: { float dt = f / FSR; m->ph[0] += dt; m->ph[0] -= floorf(m->ph[0]); o = tri_w(m->ph[0]) * 0.6f + fsin(m->ph[0] * 2.0f) * 0.25f * m->env; } break;
    case O_FLUTE: { float dt = f / FSR; m->ph[0] += dt; m->ph[0] -= floorf(m->ph[0]); float br = frand(&m->rng) * 0.05f; o = fsin(m->ph[0]) * 0.7f + fsin(m->ph[0] * 2.0f) * 0.14f + fsin(m->ph[0] * 3.0f) * 0.05f + br; } break;
    case O_CHOIR: { float dt = f / FSR; m->ph[0] += dt; m->ph[0] -= floorf(m->ph[0]); float s = saw_bl(m->ph[0], dt) * 0.6f + frand(&m->rng) * 0.03f; o = (res_run(&m->r[0], s) + res_run(&m->r[1], s) * 0.6f) * 2.2f; } break;
    default: { float dt = f / FSR; m->ph[0] += dt; m->ph[0] -= floorf(m->ph[0]); m->ph[1] += dt * 2.76f; m->ph[1] -= floorf(m->ph[1]); o = fsin(m->ph[0]) * 0.6f + fsin(m->ph[1]) * 0.35f * m->env; } break;
    }
    if (I->cenv > 0) {                                                       /* low-pass whose cutoff opens as the note swells (brassy) */
        float c = (I->cut + I->cenv * m->env) * (1.0f + (m->f - 200.0f) / 800.0f * 0.6f); if (c > 9000) c = 9000; float k = TAU * c / FSR; k = k / (1.0f + k);
        m->lp1 += (o - m->lp1) * k; m->lp2 += (m->lp1 - m->lp2) * k; o = m->lp2;
    }
    return o * m->env * m->vol;
}

static void drum_hit(int kind, float pan) { Drum *d = &drum[ndrum]; ndrum = (ndrum + 1) & 7; d->t = 0; d->ph = 0; d->kind = kind; d->pan = pan; d->f = 1; }
static void drum_sample(float *l, float *r, unsigned *rng) {
    for (int i = 0; i < 8; i++) {
        Drum *d = &drum[i]; if (d->f <= 0) continue; float t = d->t, o = 0, nz = frand(rng); d->t += 1.0f / FSR;
        switch (d->kind) {
        case 'k': { float fr = 48.0f + 90.0f * fexp(-t * 40.0f); d->ph += fr / FSR; o = fsin(d->ph) * 0.65f * fexp(-t * 9.0f) + nz * 0.15f * fexp(-t * 120.0f); if (t > 0.45f) d->f = 0; } break;
        case 's': { d->ph += 190.0f / FSR; float bp = nz; o = (bp * 0.45f + fsin(d->ph) * 0.25f) * fexp(-t * 20.0f); if (t > 0.25f) d->f = 0; } break;
        case 'g': { o = nz * 0.2f * fexp(-t * 40.0f); if (t > 0.12f) d->f = 0; } break;
        case 'h': { o = nz * 0.12f * fexp(-t * 85.0f); if (t > 0.07f) d->f = 0; } break;
        case 'c': { o = nz * 0.22f * fexp(-t * 2.8f); if (t > 1.6f) d->f = 0; } break;
        case 't': { float fr = 80.0f + 80.0f * fexp(-t * 18.0f); d->ph += fr / FSR; o = fsin(d->ph) * 0.55f * fexp(-t * 8.0f); if (t > 0.5f) d->f = 0; } break;
        default:  { float fr = 98.0f * (1.0f + 0.2f * fexp(-t * 25.0f)); d->ph += fr / FSR; o = (fsin(d->ph) * 0.7f + fsin(d->ph * 1.5f) * 0.12f) * fexp(-t * 3.2f) + nz * 0.08f * fexp(-t * 60.0f); if (t > 1.2f) d->f = 0; } break;   /* 'T' timpani */
        }
        float gl = cosf((d->pan + 1.0f) * 0.25f * PI_F), gr = sinf((d->pan + 1.0f) * 0.25f * PI_F); *l += o * gl; *r += o * gr;
    }
}

static void music_sample(float *outl, float *outr) {
    *outl = *outr = 0; if (cur_track == MUS_NONE) return;
    const Song *s = &SONGS[cur_track]; Pattern *p = &pats[cur_track]; if (p->steps <= 0) return;
    int step_len = (int)(FSR * 60.0f / (s->bpm * (float)s->tpb));
    if (mstep_pos == 0) {
        int i = mstep % p->steps;
        for (int k = 0; k < s->nparts; k++) {
            int n = p->part[k].note[i]; PartState *q = &ps[k];
            if (n > 0) { MV *cur = &q->v[q->cur]; if (cur->on) cur->stage = 2; q->cur ^= 1; mv_start(&q->v[q->cur], s->part[k].inst, n, s->part[k].vol, s->part[k].pan, (unsigned)(mstep * 2654435761u + k * 7919u + 17u)); }
            else if (n == 0) { MV *cur = &q->v[q->cur]; if (cur->on) cur->stage = 2; }
        }
        char d = p->drum[i]; if (d != '.' && d) drum_hit(d, d == 't' ? -0.35f : (d == 'h' ? 0.25f : 0.0f));
    }
    if (++mstep_pos >= step_len) { mstep_pos = 0; mstep++; }
    float l = 0, r = 0;
    for (int k = 0; k < s->nparts; k++) for (int j = 0; j < 2; j++) {
        MV *m = &ps[k].v[j]; if (!m->on) continue; float o = mv_sample(m);
        l += o * m->gl; r += o * m->gr;
    }
    drum_sample(&l, &r, &mrng);
    if (mfade < 1.0f) { mfade += 1.0f / (FSR * 0.6f); l *= mfade; r *= mfade; }
    *outl = l; *outr = r;
}

/* ------------------------------------------------------------------ mixer */
static float dcx_l, dcy_l, dcx_r, dcy_r;
void synth_mix(short *out, int frames) {
    for (int i = 0; i < frames; i++) {
        float ml, mr; music_sample(&ml, &mr); ml *= mvol; mr *= mvol;
        float sl = 0, sr = 0;
        for (int v = 0; v < NVOICE; v++) if (voices[v].kind >= 0 && voices[v].n < voices[v].dur) { Voice *q = &voices[v]; float x = voice_sample(q); sl += x * q->gl; sr += x * q->gr; }
        sl *= svol; sr *= svol;
        float am = ambient_sample() * svol; sl += am; sr += am * 0.97f;
        float rl, rr; reverb((ml + mr) * 0.5f * 0.30f + (sl + sr) * 0.5f * 0.13f, &rl, &rr);
        float L = ml + sl + rl * 0.55f, R = mr + sr + rr * 0.55f;
        float yl = L - dcx_l + 0.995f * dcy_l; dcx_l = L; dcy_l = yl; float yr = R - dcx_r + 0.995f * dcy_r; dcx_r = R; dcy_r = yr;     /* DC blocker */
        yl = softclip(yl * 0.95f); yr = softclip(yr * 0.95f);
        out[2 * i] = (short)(yl * 30000.0f); out[2 * i + 1] = (short)(yr * 30000.0f);
    }
}

/* Ultimate Smash Wars - PS1-style 3D character models.
   Every fighter is a low-poly mesh built each frame from the posed skeleton (tapered prisms for limbs, low-poly ellipsoids for heads,
   boxes for armour and boots, flat cloth quads for robes and capes). The mesh is turned about 25 degrees toward the camera, lit with
   continuous (un-banded) shading in full 24-bit colour, back faces are culled, polygons are depth-sorted (painter's algorithm) and
   drawn with sub-pixel vertices (no PS1-style wobble; the supersampled edge smoothing does the rest). Only gfx_trif()/gfx_trig() are
   needed from the platform, so the PC, test and 3DS backends all share this code. */
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "model.h"
#include "assets_gen.h"
#include "model_data.h"

#define PI_F 3.14159265f
#define WHITEC RGB(255, 255, 255)
#define YAW 0.62f                                   /* how far the fighter is turned toward the camera (radians) */
typedef struct { float x, y; } V;
typedef struct { float x, y, z; } V3;               /* x forward (the way the fighter faces), y down, z toward the camera */
static V v2(float x, float y) { V v = { x, y }; return v; }
static V3 v3(float x, float y, float z) { V3 v = { x, y, z }; return v; }
static V3 add3(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static V3 sub3(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static V3 mul3(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static V3 lerp3(V3 a, V3 b, float t) { return v3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t); }
static float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 cross3(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static float len3(V3 a) { return sqrtf(dot3(a, a)); }
static V3 nrm3(V3 a) { float l = len3(a); return l > 1e-6f ? mul3(a, 1.0f / l) : v3(0, 0, 1); }
static V fk(V o, float a, float l) { float r = a * PI_F / 180.0f; return v2(o.x + cosf(r) * l, o.y + sinf(r) * l); }
static u32 clamp8(float v) { return v < 0 ? 0 : (v > 255 ? 255 : (u32)v); }
static u32 shade(u32 c, float f) { return RGB(clamp8(COL_R(c) * f), clamp8(COL_G(c) * f), clamp8(COL_B(c) * f)); }
static u32 mixc(u32 a, u32 b, float t) { return RGB(clamp8(COL_R(a) * (1 - t) + COL_R(b) * t), clamp8(COL_G(a) * (1 - t) + COL_G(b) * t), clamp8(COL_B(a) * (1 - t) + COL_B(b) * t)); }
static u32 hexc(unsigned h) { return RGB((h >> 16) & 255, (h >> 8) & 255, h & 255); }

/* ---------------------------------------------------------------- the triangle list */
enum { TK_SOLID, TK_TWO, TK_FLAT };                 /* solid: lit, back-face culled | two-sided: lit | flat: unlit decal */
typedef struct { V3 p[3]; V3 n[3]; V3 ref; u32 c; unsigned char kind, smooth, shine, ao[3]; float bias; } Tr;   /* shine: specular strength; ao: per-corner brightness (ambient occlusion baked into the mesh) */       /* smooth: n[] are per-vertex normals (Gouraud shading) */
#define MAX_TR 7000
#define MAX_GRP 12
typedef struct { V3 a, b; u32 c; float w; } Bl;
static float g_bias;                                /* extra depth bias for everything emitted next (hair shells that must draw over the skull) */
static unsigned char g_shine;                       /* material shininess for the triangles emitted next (0 matte .. 255 polished armour) */
static Tr tr[MAX_TR]; static int ntr, gstart[MAX_GRP], ngrp, g_maxtr;
static Bl bl[16]; static int nbl; static float g_dy; static int g_fast, g_hd;                 /* g_fast: fewer sides on every prism (cheaper on a slow machine) */
static void group(void) { if (ngrp < MAX_GRP) gstart[ngrp++] = ntr; }
static void T(V3 a, V3 b, V3 c, V3 ref, u32 col, int kind, float bias) {
    if (ntr >= MAX_TR) return; Tr *t = &tr[ntr++]; t->p[0] = a; t->p[1] = b; t->p[2] = c; t->ref = ref; t->c = col; t->kind = (unsigned char)kind; t->bias = bias + g_bias; t->smooth = 0; t->shine = g_shine; t->ao[0] = t->ao[1] = t->ao[2] = 255;
}
static void Ts(V3 a, V3 b, V3 c, V3 na, V3 nb, V3 nc, V3 ref, u32 col, float bias) {
    if (ntr >= MAX_TR) return; Tr *t = &tr[ntr++]; t->p[0] = a; t->p[1] = b; t->p[2] = c; t->n[0] = na; t->n[1] = nb; t->n[2] = nc; t->ref = ref; t->c = col; t->kind = TK_SOLID; t->bias = bias + g_bias; t->smooth = 1; t->shine = g_shine; t->ao[0] = t->ao[1] = t->ao[2] = 255;
}
static void Tsa(V3 a, V3 b, V3 c, V3 na, V3 nb, V3 nc, V3 ref, u32 col, float bias, float a0, float a1, float a2) {
    Ts(a, b, c, na, nb, nc, ref, col, bias); if (ntr > 0) { Tr *t = &tr[ntr - 1]; t->ao[0] = (unsigned char)(a0 * 255); t->ao[1] = (unsigned char)(a1 * 255); t->ao[2] = (unsigned char)(a2 * 255); }
}
static void quad2(V3 a, V3 b, V3 c, V3 d, u32 col, int kind, float bias) { T(a, b, c, a, col, kind, bias); T(a, c, d, a, col, kind, bias); }
static void blade3(V3 a, V3 b, u32 col, float thick) { if (nbl < 16) { bl[nbl].a = a; bl[nbl].b = b; bl[nbl].c = col; bl[nbl].w = thick; nbl++; } }

/* a tapered prism between two points: ru is the radius across the figure's depth (x/y plane), rv the radius sideways (z) */
static void tube(V3 a, V3 b, float ru0, float rv0, float ru1, float rv1, int n, u32 col, int capa, int capb) {
    if (g_fast && n > 5) n = 5; else if (g_hd && n > 4) n = n * 3 / 2;
    V3 d = sub3(b, a); float L = len3(d); if (L < 1e-4f || n > 16) return;
    V3 dn = mul3(d, 1.0f / L); V3 u = cross3(dn, v3(0, 0, 1)); if (len3(u) < 0.2f) u = cross3(dn, v3(1, 0, 0)); u = nrm3(u); V3 v = nrm3(cross3(dn, u));
    V3 r0[16], r1[16], N[16]; float off = PI_F / n;
    for (int i = 0; i < n; i++) {
        float an = 2 * PI_F * i / n + off, cs = cosf(an), sn = sinf(an);
        r0[i] = add3(a, add3(mul3(u, cs * ru0), mul3(v, sn * rv0))); r1[i] = add3(b, add3(mul3(u, cs * ru1), mul3(v, sn * rv1))); N[i] = add3(mul3(u, cs), mul3(v, sn));
    }
    V3 m1 = lerp3(a, b, 0.33f), m2 = lerp3(a, b, 0.67f);
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n; Ts(r0[i], r0[j], r1[j], N[i], N[j], N[j], m1, col, 0); Ts(r0[i], r1[j], r1[i], N[i], N[j], N[i], m2, col, 0);
        if (capa) T(a, r0[i], r0[j], b, col, TK_SOLID, 0);
        if (capb) T(b, r1[i], r1[j], a, col, TK_SOLID, 0);
    }
}
/* a low-poly ellipsoid: X forward, Y toward the top pole, Z sideways half-vectors. part filters triangles (see below). */
static void ell(V3 c, V3 X, V3 Y, V3 Z, int n, float lat, u32 col, int part, float bias) {
    if (g_fast && n > 6) n = 6; else if (g_hd && n > 4) n = n * 3 / 2; if (n > 16) return;
    V3 A[16], B[16], NA[16], NB[16]; float cl = cosf(lat), sl = sinf(lat), off = PI_F / n;
    float lx2 = dot3(X, X), ly2 = dot3(Y, Y), lz2 = dot3(Z, Z); V3 top = add3(c, Y), bot = sub3(c, Y), nt = nrm3(Y), nb = mul3(nt, -1.0f);
    for (int i = 0; i < n; i++) {
        float an = 2 * PI_F * i / n + off, cs = cosf(an) * cl, sn = sinf(an) * cl; V3 ring = add3(mul3(X, cs), mul3(Z, sn));
        A[i] = add3(c, add3(ring, mul3(Y, sl))); B[i] = add3(c, sub3(ring, mul3(Y, sl)));
        V3 nr = add3(mul3(X, cs / lx2), mul3(Z, sn / lz2)); NA[i] = nrm3(add3(nr, mul3(Y, sl / ly2))); NB[i] = nrm3(sub3(nr, mul3(Y, sl / ly2)));
    }
    (void)lz2;
    #define EL(p, q, r, np, nq, nr_) { V3 cen = mul3(add3(add3(p, q), r), 1.0f / 3); V3 rel = sub3(cen, c); float lx = dot3(rel, X) / lx2, ly = dot3(rel, Y) / ly2; int keep = 1; \
        if (part == 1) keep = ly > 0.34f || lx < -0.3f; else if (part == 2) keep = ly < -0.2f && lx > -0.15f; else if (part == 3) keep = lx < 0.12f || ly > 0.55f; \
        else if (part == 4) keep = ly > -0.05f; else if (part == 5) keep = lx > 0.22f && ly < 0.25f; \
        if (keep) Ts(p, q, r, np, nq, nr_, c, col, bias); }
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; EL(top, A[j], A[i], nt, NA[j], NA[i]); EL(A[i], A[j], B[j], NA[i], NA[j], NB[j]); EL(A[i], B[j], B[i], NA[i], NB[j], NB[i]); EL(bot, B[i], B[j], nb, NB[i], NB[j]); }
    #undef EL
}
static void box(V3 c, V3 hx, V3 hy, V3 hz, u32 col, float bias) {
    V3 q[8]; for (int i = 0; i < 8; i++) q[i] = add3(c, add3(mul3(hx, (i & 1) ? 1.0f : -1.0f), add3(mul3(hy, (i & 2) ? 1.0f : -1.0f), mul3(hz, (i & 4) ? 1.0f : -1.0f))));
    static const unsigned char F[6][4] = { { 1, 3, 7, 5 }, { 0, 4, 6, 2 }, { 2, 3, 7, 6 }, { 0, 1, 5, 4 }, { 4, 5, 7, 6 }, { 0, 1, 3, 2 } };
    for (int f = 0; f < 6; f++) { T(q[F[f][0]], q[F[f][1]], q[F[f][2]], c, col, TK_SOLID, bias); T(q[F[f][0]], q[F[f][2]], q[F[f][3]], c, col, TK_SOLID, bias); }
}
static void cone(V3 base, V3 tip, float r, int n, u32 col) { tube(base, tip, r, r, 0.0f, 0.0f, n, col, 0, 0); }
static V3 bx(float x, float y, float z) { return v3(x, y, z); }

/* a lathed solid: rings along a->b with elliptical cross-sections (ru across the figure's depth, rv sideways), per-ring forward offsets,
   smooth normals that follow the profile slope, and baked ambient occlusion. This is what limbs, torsos, necks and heads are made of. */
static void lathe(V3 a, V3 b, int nr, const float *tt, const float *ru, const float *rv, const float *fo, V3 fwd, int n, u32 col, int capa, int capb) {
    float T_[16], U_[16], W_[16], F_[16]; int m = 0;
    if (nr > 8) nr = 8; if (g_hd && !g_fast) n = n * 5 / 4 + 1; else if (!g_fast && n >= 10) n += 2; if (n > 20) n = 20; if (n < 3) n = 3;     /* FULL: two extra facets round limbs, torso and head */
    if (g_fast) { if (n > 6) n = 6; if (nr > 3) { int pick[3] = { 0, nr / 2, nr - 1 }; for (int i = 0; i < 3; i++) { T_[i] = tt[pick[i]]; U_[i] = ru[pick[i]]; W_[i] = rv[pick[i]]; F_[i] = fo ? fo[pick[i]] : 0; } m = 3; } }
    if (!m) { for (int i = 0; i < nr; i++) { T_[i] = tt[i]; U_[i] = ru[i]; W_[i] = rv[i]; F_[i] = fo ? fo[i] : 0; } m = nr;
        if (g_hd && !g_fast && nr >= 3) {                       /* HD: a smoothed (Catmull-Rom) ring between every pair of rings, so profiles curve instead of kinking */
            float T2[16], U2[16], W2[16], F2[16]; int k2 = 0;
            for (int i = 0; i < nr; i++) { T2[k2] = T_[i]; U2[k2] = U_[i]; W2[k2] = W_[i]; F2[k2] = F_[i]; k2++;
                if (i + 1 < nr) { int a0 = i > 0 ? i - 1 : i, a3 = i + 2 < nr ? i + 2 : i + 1;
                    T2[k2] = (T_[i] + T_[i + 1]) * 0.5f; U2[k2] = (-U_[a0] + 9 * U_[i] + 9 * U_[i + 1] - U_[a3]) / 16.0f; W2[k2] = (-W_[a0] + 9 * W_[i] + 9 * W_[i + 1] - W_[a3]) / 16.0f; F2[k2] = (-F_[a0] + 9 * F_[i] + 9 * F_[i + 1] - F_[a3]) / 16.0f; k2++; } }
            for (int i = 0; i < k2; i++) { T_[i] = T2[i]; U_[i] = U2[i]; W_[i] = W2[i]; F_[i] = F2[i]; } m = k2; } }
    V3 d = sub3(b, a); float L = len3(d); if (L < 1e-4f) return;
    V3 dn = mul3(d, 1.0f / L); V3 u = cross3(dn, v3(0, 0, 1)); if (len3(u) < 0.2f) u = cross3(dn, v3(1, 0, 0)); u = nrm3(u); V3 v = nrm3(cross3(dn, u));
    V3 C[16], R[16][20], N[16][20]; float AO[16];
    for (int i = 0; i < m; i++) {
        C[i] = add3(lerp3(a, b, T_[i]), mul3(fwd, F_[i])); int i0 = i > 0 ? i - 1 : i, i1 = i < m - 1 ? i + 1 : i;
        float dr = 0.5f * (U_[i1] + W_[i1] - U_[i0] - W_[i0]) / (L * (T_[i1] - T_[i0]) + 1e-5f); float off = PI_F / n;
        for (int j = 0; j < n; j++) {
            float an = 2 * PI_F * j / n + off, cs = cosf(an), sn = sinf(an);
            R[i][j] = add3(C[i], add3(mul3(u, cs * U_[i]), mul3(v, sn * W_[i])));
            V3 nr_ = nrm3(add3(mul3(u, cs / (U_[i] + 1e-4f)), mul3(v, sn / (W_[i] + 1e-4f)))); N[i][j] = nrm3(sub3(nr_, mul3(dn, dr)));
        }
        AO[i] = 0.86f + 0.14f * sinf(PI_F * T_[i]); if (i == 0 || i == m - 1) AO[i] -= 0.04f;
    }
    for (int i = 0; i + 1 < m; i++) {
        V3 rf = lerp3(C[i], C[i + 1], 0.5f);
        for (int j = 0; j < n; j++) { int k = (j + 1) % n;
            Tsa(R[i][j], R[i][k], R[i + 1][k], N[i][j], N[i][k], N[i + 1][k], rf, col, 0, AO[i], AO[i], AO[i + 1]);
            Tsa(R[i][j], R[i + 1][k], R[i + 1][j], N[i][j], N[i + 1][k], N[i + 1][j], rf, col, 0, AO[i], AO[i + 1], AO[i + 1]); }
    }
    for (int j = 0; j < n; j++) { int k = (j + 1) % n;
        if (capa) T(C[0], R[0][j], R[0][k], C[m - 1], col, TK_SOLID, 0);
        if (capb) T(C[m - 1], R[m - 1][j], R[m - 1][k], C[0], col, TK_SOLID, 0); }
}

enum { P_LUKE, P_VADER, P_YODA, P_HAN, P_BOBA, P_CHEWIE, P_CLONE, P_MAUL, P_OBIWAN, P_LEIA, P_REY, P_KYLO, P_MACE, P_ANAKIN, P_AHSOKA, P_DOOKU, P_GRIEVOUS, P_MANDO, P_JANGO, P_JABBA,
       P_PALPATINE, P_LANDO, P_QUIGON, P_PADME, P_JARJAR, P_GREEDO, P_BOSSK, P_THRAWN, P_CADBANE, P_WICKET, P_R2D2, P_IG88, P_VENTRESS, P_REVAN, P_GROGU, P_FINN, P_PHASMA, P_ACKBAR, P_FENNEC, P_EZRA, P_B1, P_B2, P_DEKA, P_COMMANDO };
static int g_id, g_jet, g_tickg, g_arm, g_roll;
void model_set_arm(int ext) { g_arm = ext; }          /* g_id: roster index being drawn; g_jet: jetpack flame (0 off, 1 idling, 2 thrusting) */

static V3 perp2(V3 d) { return v3(-d.y, d.x, 0); }
static void joint(V3 c, float r, u32 col) { ell(c, v3(r, 0, 0), v3(0, -r, 0), v3(0, 0, r), 6, 0.6f, col, 0, 0); }
static void limb(V3 a, V3 b, float r0, float r1, u32 col, int n) { tube(a, b, r0, r0, r1, r1, n, col, 0, 0); }
static void ring3(V3 c, V3 d, float len, float r, u32 col) { tube(sub3(c, mul3(d, len * 0.5f)), add3(c, mul3(d, len * 0.5f)), r, r, r, r, 7, col, 0, 0); }

/* an ellipsoid with several rings of latitude (smoother than ell): used for heads, helmets, shoulders and plates */
static void el_tri(V3 c, V3 X, V3 Y, float lx2, float ly2, int part, u32 col, float bias, V3 p, V3 q, V3 r, V3 np, V3 nq, V3 nr) {
    V3 cen = mul3(add3(add3(p, q), r), 1.0f / 3); V3 rel = sub3(cen, c); float lx = dot3(rel, X) / lx2, ly = dot3(rel, Y) / ly2; int keep = 1;
    if (part == 1) keep = ly > 0.34f || lx < -0.3f; else if (part == 2) keep = ly < -0.2f && lx > -0.15f; else if (part == 3) keep = lx < 0.12f || ly > 0.55f;
    else if (part == 4) keep = ly > -0.05f; else if (part == 5) keep = lx > 0.22f && ly < 0.25f; else if (part == 6) keep = ly > 0.15f; else if (part == 7) keep = lx > 0.25f;
    if (keep) Ts(p, q, r, np, nq, nr, c, col, bias);
}
static void ellm(V3 c, V3 X, V3 Y, V3 Z, int n, int m, u32 col, int part, float bias) {
    if (g_fast) { if (n > 8) n = 8; if (m > 2) m = 2; } else if (g_hd) { n = n * 3 / 2; m = m * 3 / 2 + 1; }
    if (n > 18) n = 18; if (m > 8) m = 8; if (m < 1) m = 1;
    V3 R[8][18], NR[8][18]; float off = PI_F / n, lx2 = dot3(X, X), ly2 = dot3(Y, Y), lz2 = dot3(Z, Z);
    for (int j = 0; j < m; j++) {
        float phi = PI_F * 0.5f - PI_F * (j + 1) / (m + 1), cl = cosf(phi), sl = sinf(phi);
        for (int i = 0; i < n; i++) {
            float an = 2 * PI_F * i / n + off, cs = cosf(an) * cl, sn = sinf(an) * cl; V3 ring = add3(mul3(X, cs), mul3(Z, sn));
            R[j][i] = add3(c, add3(ring, mul3(Y, sl))); NR[j][i] = nrm3(add3(add3(mul3(X, cs / lx2), mul3(Z, sn / lz2)), mul3(Y, sl / ly2)));
        }
    }
    V3 top = add3(c, Y), bot = sub3(c, Y), nt = nrm3(Y), nb = mul3(nt, -1.0f);
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        el_tri(c, X, Y, lx2, ly2, part, col, bias, top, R[0][j], R[0][i], nt, NR[0][j], NR[0][i]);
        for (int q = 0; q + 1 < m; q++) {
            el_tri(c, X, Y, lx2, ly2, part, col, bias, R[q][i], R[q][j], R[q + 1][j], NR[q][i], NR[q][j], NR[q + 1][j]);
            el_tri(c, X, Y, lx2, ly2, part, col, bias, R[q][i], R[q + 1][j], R[q + 1][i], NR[q][i], NR[q + 1][j], NR[q + 1][i]);
        }
        el_tri(c, X, Y, lx2, ly2, part, col, bias, bot, R[m - 1][i], R[m - 1][j], nb, NR[m - 1][i], NR[m - 1][j]);
    }
}


/* a head-shaped surface that decals and trims are laid onto */
typedef struct { V3 c, X, Y, Z; } Hd;
static V3 surf(const Hd *h, float az, float lt, float s) {
    float ca = cosf(az), sa = sinf(az), cl = cosf(lt), sl = sinf(lt);
    return v3(h->c.x + s * (h->X.x * ca * cl + h->Z.x * sa * cl + h->Y.x * sl), h->c.y + s * (h->X.y * ca * cl + h->Z.y * sa * cl + h->Y.y * sl), h->c.z + s * (h->X.z * ca * cl + h->Z.z * sa * cl + h->Y.z * sl));
}
static void patch(const Hd *h, float az0, float az1, float lt0, float lt1, int seg, u32 col, float s, float bias, int kind) {
    for (int i = 0; i < seg; i++) {
        float a0 = az0 + (az1 - az0) * i / seg, a1 = az0 + (az1 - az0) * (i + 1) / seg;
        quad2(surf(h, a0, lt0, s), surf(h, a1, lt0, s), surf(h, a1, lt1, s), surf(h, a0, lt1, s), col, kind, bias);
    }
}

/* ---------------------------------------------------------------- skeleton */
typedef struct { V hip, sh, head, knee[2], foot[2], shp[2], elbow[2], hand[2]; float headr, torso, sc, dy, pr[8], arm; } Sk;   /* [0] = near side, [1] = far side */
static void skeleton(const ModelSpec *sp, const Pose *p, Sk *k) {
    float sc = sp->scale; memcpy(k->pr, sp->prop, sizeof k->pr); k->sc = sc;
    k->pr[0] *= 1.15f; k->pr[1] *= 1.12f; k->pr[2] *= 1.4f; k->pr[3] *= 0.77f; k->pr[4] *= 1.22f; k->pr[5] *= 0.94f; k->pr[6] *= 0.90f; k->pr[7] *= 1.0f;       /* heroic proportions: longer limbs and torso, smaller head */
    float leg = k->pr[0] * sc, torso = k->pr[1] * sc, neck = k->pr[2] * sc, headr = k->pr[3] * sc, arm = k->pr[4] * sc;
    k->headr = headr; k->torso = torso; k->arm = arm;
    k->hip = v2(p->hx * sc, -leg + p->hy * sc);
    float lean = p->lean * PI_F / 180.0f, tilt = (p->lean + p->htilt) * PI_F / 180.0f;
    k->sh = v2(k->hip.x + sinf(lean) * torso, k->hip.y - cosf(lean) * torso);
    k->head = v2(k->sh.x + sinf(tilt) * (neck + headr), k->sh.y - cosf(tilt) * (neck + headr));
    for (int s = 0; s < 2; s++) {
        float ox = s == 0 ? 0.9f : -0.9f; const short *lg = s == 0 ? p->legF : p->legB, *am = s == 0 ? p->armF : p->armB;
        k->knee[s] = fk(v2(k->hip.x + ox * 0.5f, k->hip.y), (float)lg[0], leg / 2); k->foot[s] = fk(k->knee[s], (float)lg[1], leg / 2);
        k->shp[s] = v2(k->sh.x, k->sh.y + 0.6f * sc); k->elbow[s] = fk(k->shp[s], (float)am[0], arm / 2); k->hand[s] = fk(k->elbow[s], (float)am[1], arm / 2);
    }
    k->dy = -fmaxf(k->foot[0].y, k->foot[1].y);
}
#define P3(v, z) v3((v).x, (v).y, (z))


/* ---------------------------------------------------------------- hair
   Real hair volume built from lathed shells over the skull: a crown cap, a back/side mass, then a style (fringe, locks, buns, braids,
   ponytail, curls), plus darker and lighter strand ridges so it reads as hair and not a flat colour. Head-local axes: f forward,
   u toward the chin (so the crown is u = -1.1 r), z to the side. */
/* ---------------------------------------------------------------- skull profile and face decals
   One profile drives both the lathed skull and every feature laid on it (eyes, brows, lips, tattoos, hair locks), so nothing floats off the surface.
   az: 0 = straight ahead, +/- toward either side; t: 0 = chin .. 1 = crown; s: 1.0 = on the skin, >1 pushes outward. */
static const float HT_[8] = { 0, 0.10f, 0.26f, 0.46f, 0.64f, 0.80f, 0.93f, 1.0f };
static const float HU_[8] = { 0.42f, 0.72f, 0.92f, 0.98f, 0.99f, 0.95f, 0.79f, 0.34f };
static const float HV_[8] = { 0.28f, 0.56f, 0.76f, 0.84f, 0.89f, 0.89f, 0.77f, 0.32f };
static const float HF_[8] = { 0.16f, 0.10f, 0.05f, 0.01f, -0.01f, -0.05f, -0.09f, -0.11f };
typedef struct { V hc, fw, ch; float r; V3 ref; } HG;
static float pf_(const float *a, float t) {
    if (t <= 0) return a[0]; if (t >= 1) return a[7]; int i = 0; while (i < 6 && t > HT_[i + 1]) i++;
    return a[i] + (a[i + 1] - a[i]) * ((t - HT_[i]) / (HT_[i + 1] - HT_[i]));
}
static const float *g_hU, *g_hV, *g_hF;   /* optional helmet-hull profile: decals then follow the helmet instead of the skull */
static V3 hsf(const HG *g, float az, float t, float s) {
    float ru = pf_(g_hU ? g_hU : HU_, t) * g->r * s, rv = pf_(g_hV ? g_hV : HV_, t) * g->r * s, fo = pf_(g_hF ? g_hF : HF_, t) * g->r, u = g->r * (1.06f - 2.14f * t), f = fo + cosf(az) * ru;
    return v3(g->hc.x + g->ch.x * u + g->fw.x * f, g->hc.y + g->ch.y * u + g->fw.y * f, sinf(az) * rv);
}
/* a small polygon fan around (az,t) with radii (raz,rt) - eyes, spots, sockets */
static void fpoly(const HG *g, float az, float t, float raz, float rt, float rot, int n, u32 col, float s, float bias) {
    V3 c = hsf(g, az, t, s);
    for (int i = 0; i < n; i++) { float a0 = rot + 6.2832f * i / n, a1 = rot + 6.2832f * (i + 1) / n;
        T(c, hsf(g, az + raz * cosf(a0), t + rt * sinf(a0), s), hsf(g, az + raz * cosf(a1), t + rt * sinf(a1), s), g->ref, col, TK_TWO, bias); }
}
/* a ribbon from (az0,t0) to (az1,t1); waz/wt = half width across/up (so a vertical stripe uses waz, a horizontal one wt) */
static void fstroke(const HG *g, float az0, float t0, float az1, float t1, float waz, float wt, int seg, u32 col, float s, float bias) {
    if (g_fast) seg = 1; if (seg < 1) seg = 1;
    for (int i = 0; i < seg; i++) { float u0 = (float)i / seg, u1 = (float)(i + 1) / seg; float a0 = az0 + (az1 - az0) * u0, a1 = az0 + (az1 - az0) * u1, b0 = t0 + (t1 - t0) * u0, b1 = t0 + (t1 - t0) * u1;
        quad2(hsf(g, a0 - waz, b0 - wt, s), hsf(g, a1 - waz, b1 - wt, s), hsf(g, a1 + waz, b1 + wt, s), hsf(g, a0 + waz, b0 + wt, s), col, TK_TWO, bias); }
}
/* a row of hair locks falling from a hairline to tips over the forehead */
static void locks(const HG *g, int n, float span, float t_hair, float t_tip, float var, float sweep, u32 col, float s0, float s1, float bias) {
    for (int i = 0; i < n; i++) { float u = n > 1 ? (float)i / (n - 1) : 0.5f, az = (u - 0.5f) * span, w = span / n * 0.62f;
        T(hsf(g, az - w, t_hair, s0), hsf(g, az + w, t_hair, s0), hsf(g, az + sweep + (u - 0.5f) * 0.10f, t_tip + var * ((i & 1) ? 1.0f : -0.6f), s1), g->ref, col, TK_TWO, bias); }
}

/* a smooth-shaded quad on the skull (beards: lit like the skin around them, no streaks) */
static V3 fn_(const HG *g, float az, float t) { return nrm3(sub3(hsf(g, az, t, 1.25f), hsf(g, az, t, 1.0f))); }
static void fq_s(const HG *g, float a0, float t0, float a1, float t1, float a2, float t2, float a3, float t3, u32 col, float s, float bias) {
    V3 p0 = hsf(g, a0, t0, s), p1 = hsf(g, a1, t1, s), p2 = hsf(g, a2, t2, s), p3 = hsf(g, a3, t3, s), n0 = fn_(g, a0, t0), n1 = fn_(g, a1, t1), n2 = fn_(g, a2, t2), n3 = fn_(g, a3, t3);
    Ts(p0, p1, p2, n0, n1, n2, g->ref, col, bias); Ts(p0, p2, p3, n0, n2, n3, g->ref, col, bias);
}

static void build_hair(V hc, V fw, V ch, float r, u32 hair, int hs, int sheet) {
    #define HQ(f, u, z) v3(hc.x + fw.x * (f) + ch.x * (u), hc.y + fw.y * (f) + ch.y * (u), (z))
    #define HAX(a, b, c) v3(fw.x * (a), fw.y * (a), 0), v3(-ch.x * (b), -ch.y * (b), 0), v3(0, 0, (c))
    HG g = { hc, fw, ch, r, v3(hc.x, hc.y, 0) }; V3 fwd = v3(fw.x, fw.y, 0); u32 hd = shade(hair, 0.82f); unsigned char sv = g_shine; g_shine = 0; (void)sheet;
    if (hs == 11) {                                                                          /* a few wisps on an otherwise bare head (Yoda, Grogu) */
        for (int q = -1; q <= 1; q++) cone(hsf(&g, q * 0.55f, 0.96f, 1.0f), HQ(-r * 0.15f + q * r * 0.1f, -r * 1.62f, q * r * 0.45f), r * 0.06f, 3, hair);
        g_shine = sv; return; }
    float vol = (hs == 9) ? 1.12f : (hs == 5 ? 0.98f : (hs == 10 ? 1.06f : 1.0f));
    /* crown cap, from the hairline to the top of the skull */
    { static const float tt[6] = { 0, 0.18f, 0.40f, 0.62f, 0.84f, 1.0f };
      float ru[6] = { 1.06f * vol, 1.09f * vol, 1.08f * vol, 1.01f * vol, 0.80f * vol, 0.30f }, rv[6] = { 0.95f * vol, 0.97f * vol, 0.96f * vol, 0.89f * vol, 0.70f * vol, 0.28f }, fo[6] = { -0.02f, -0.03f, -0.05f, -0.07f, -0.07f, -0.07f };
      for (int i = 0; i < 6; i++) { ru[i] *= r; rv[i] *= r; fo[i] *= r; }
      g_bias = 2.2f; lathe(HQ(0, -r * 0.50f, 0), HQ(0, -r * 1.16f, 0), 6, tt, ru, rv, fo, fwd, 14, hair, 0, 1); g_bias = 0; }
    /* back and side mass (leaves the ears and face free) */
    { static const float tt[5] = { 0, 0.25f, 0.55f, 0.8f, 1.0f };
      float ru[5] = { 0.50f, 0.58f, 0.58f, 0.50f, 0.32f }, rv[5] = { 0.70f, 0.90f, 0.95f, 0.86f, 0.55f }, fo[5] = { -0.78f, -0.76f, -0.76f, -0.78f, -0.8f };
      for (int i = 0; i < 5; i++) { ru[i] *= r * vol; rv[i] *= r * vol; fo[i] *= r; }
      lathe(HQ(0, r * ((hs == 2 || hs == 6 || hs == 8) ? 0.75f : 0.40f), 0), HQ(0, -r * 0.95f, 0), 5, tt, ru, rv, fo, fwd, 12, hd, 0, 1); }
    g_bias = 2.2f;
    switch (hs) {
    case 1: locks(&g, 6, 1.6f, 0.84f, 0.68f, 0.03f, 0.14f, hair, 1.075f, 1.045f, 0.5f); break;                  /* short, swept */
    case 4: locks(&g, 5, 1.5f, 0.84f, 0.70f, 0.03f, 0.10f, hair, 1.075f, 1.045f, 0.5f); break;
    case 6: case 7: case 8: locks(&g, 3, 1.2f, 0.84f, 0.75f, 0.02f, 0.0f, hair, 1.075f, 1.045f, 0.5f); break;
    default: break;
    }
    g_bias = 0;
    switch (hs) {
    case 2: {                                                                                /* long: a curtain down the back and locks over the shoulders */
        g_bias = 2.2f; locks(&g, 4, 1.5f, 0.85f, 0.66f, 0.02f, 0.0f, hair, 1.075f, 1.04f, 0.5f); g_bias = 0;
        static const float tt[5] = { 0, 0.3f, 0.6f, 0.85f, 1.0f }; float ru[5] = { 0.46f, 0.46f, 0.42f, 0.32f, 0.14f }, rv[5] = { 1.00f, 1.02f, 0.92f, 0.66f, 0.34f }, fo[5] = { -0.82f, -0.90f, -0.98f, -1.04f, -1.1f };
        for (int i = 0; i < 5; i++) { ru[i] *= r; rv[i] *= r; fo[i] *= r; }
        lathe(HQ(0, r * 0.3f, 0), HQ(0, r * 3.1f, 0), 5, tt, ru, rv, fo, fwd, 10, hd, 0, 1);
                break; }
    case 3: case 6: {                                                                        /* Leia: two big side buns, a braid at the back */
        for (int sd = -1; sd <= 1; sd += 2) { V3 c = HQ(-r * 0.45f, -r * 0.05f, sd * r * 1.42f); ellm(c, HAX(r * 0.62f, r * 0.62f, r * 0.55f), 10, 4, hair, 0, 0.3f);
            ellm(add3(c, v3(0, 0, sd * r * 0.2f)), HAX(r * 0.46f, r * 0.46f, r * 0.30f), 8, 3, hd, 0, 0.4f);
            tube(add3(c, v3(0, 0, -sd * r * 0.3f)), HQ(-r * 0.7f, r * 0.55f, sd * r * 1.2f), r * 0.3f, r * 0.3f, r * 0.2f, r * 0.2f, 6, hd, 0, 1); }
        if (hs == 6) for (int j = 0; j < 4; j++) ellm(HQ(-r * (1.02f + 0.05f * j), r * (0.5f + 0.62f * j), 0), HAX(r * 0.24f, r * 0.34f, r * 0.30f), 8, 3, (j & 1) ? hair : hd, 0, 0.4f);
        break; }
    case 7: {                                                                                /* Rey: three stacked buns on the back of the head and a short tail */
        for (int j = 0; j < 3; j++) { V3 c = HQ(-r * 1.05f, -r * 0.62f + r * 0.62f * j, 0); ellm(c, HAX(r * 0.46f, r * 0.34f, r * 0.50f), 9, 4, hair, 0, 0.3f); }
        tube(HQ(-r * 1.2f, r * 0.9f, 0), HQ(-r * 1.9f, r * 2.2f, 0), r * 0.3f, r * 0.3f, r * 0.12f, r * 0.12f, 6, hd, 0, 1); break; }
    case 8: {                                                                                /* Padme: coiled nape bun, braided loops at the sides */
        ellm(HQ(-r * 1.0f, r * 0.55f, 0), HAX(r * 0.62f, r * 0.55f, r * 0.8f), 10, 4, hair, 0, 0.3f);
        for (int sd = -1; sd <= 1; sd += 2) for (int j = 0; j < 5; j++) ellm(HQ(r * (0.10f + 0.05f * j), r * (0.3f + 0.55f * j), sd * r * (1.0f + 0.04f * j)), HAX(r * 0.2f, r * 0.3f, r * 0.2f), 7, 3, (j & 1) ? hair : hd, 0, 0.4f);
        break; }
    case 4: {                                                                                /* ponytail: a tied bunch and a long swinging tail */
        ellm(HQ(-r * 1.05f, -r * 0.45f, 0), HAX(r * 0.32f, r * 0.32f, r * 0.32f), 8, 3, hd, 0, 0.5f);
        V3 p0 = HQ(-r * 1.2f, -r * 0.4f, 0), p1 = HQ(-r * 1.9f, r * 0.8f, 0), p2 = HQ(-r * 2.3f, r * 2.0f, 0), p3 = HQ(-r * 2.2f, r * 3.2f, 0);
        tube(p0, p1, r * 0.34f, r * 0.34f, r * 0.30f, r * 0.30f, 7, hair, 0, 0); tube(p1, p2, r * 0.30f, r * 0.30f, r * 0.24f, r * 0.24f, 7, hair, 0, 0); tube(p2, p3, r * 0.24f, r * 0.24f, r * 0.06f, r * 0.06f, 7, hair, 0, 1); break; }
    case 9: {                                                                                /* tight curls: overlapping clumps in one colour over the crown */
        for (int q = 0; q < 16; q++) { float th = q * 2.399f, e = 0.25f + 0.75f * ((q * 7 % 16) / 16.0f); float f = cosf(th) * 0.85f * r * (1.0f - 0.4f * e) - r * 0.1f, z = sinf(th) * 0.85f * r * (1.0f - 0.2f * e), u = -r * (0.65f + 0.5f * e);
            ellm(HQ(f, u, z), HAX(r * 0.27f, r * 0.27f, r * 0.27f), 7, 3, hair, 0, 0.5f); } break; }
    case 10: {                                                                               /* shaggy: a tousled fall of locks over the brow, longer at the back */
        g_bias = 2.2f; locks(&g, 7, 1.8f, 0.87f, 0.62f, 0.05f, 0.12f, hair, 1.075f, 1.05f, 0.5f);
        locks(&g, 5, 1.3f, 0.98f, 0.78f, 0.03f, 0.12f, hair, 1.11f, 1.10f, 0.55f); g_bias = 0;
        for (int sd = -1; sd <= 1; sd += 2) cone(HQ(-r * 0.7f, r * 0.2f, sd * r * 0.78f), HQ(-r * 1.0f, r * 1.2f, sd * r * 0.7f), r * 0.3f, 5, hd);
        cone(HQ(-r * 1.0f, r * 0.2f, 0), HQ(-r * 1.4f, r * 1.1f, 0), r * 0.42f, 6, hair); break; }
    default: break;
    }
    g_shine = sv;
    #undef HQ
    #undef HAX
}

/* ---------------------------------------------------------------- the face: eyes, brows, nose, lips, marks, facial hair */
static void build_face(const ModelSpec *sp, const HG *g, u32 skin, u32 hair, int has_hair, int id) {
    float r = g->r; unsigned have = sp->have, fl = sp->flags; int F = !g_fast;
    int female = (id == P_LEIA || id == P_REY || id == P_AHSOKA || id == P_PADME || id == P_VENTRESS || id == P_FENNEC);
    u32 eyec = ((have >> MC_EYE) & 1) ? hexc(sp->col[MC_EYE]) : RGB(70, 46, 30), scl = RGB(238, 236, 230);
    float eyeS = 1.0f, eyeAz = 0.46f, eyeT = 0.54f, noseS = 1.0f, mouthW = 0.20f; int brows = 1, slit = 0, ridge = !female, cheeks = 1, mouth = 1;
    switch (id) {
    case P_YODA:    eyeS = 1.3f; noseS = 0.45f; mouthW = 0.14f; ridge = 0; cheeks = 0; break;
    case P_GROGU:   eyeS = 1.3f; eyeAz = 0.62f; scl = RGB(48, 32, 24); eyec = RGB(26, 16, 12); noseS = 0.3f; mouthW = 0.10f; brows = 0; ridge = 0; cheeks = 0; break;
    case P_ACKBAR:  eyeAz = 0.95f; eyeS = 1.4f; scl = RGB(236, 222, 160); eyec = RGB(16, 14, 12); noseS = 0; brows = 0; ridge = 0; cheeks = 0; mouthW = 0.30f; break;
    case P_JARJAR:  eyeAz = 0.62f; eyeT = 0.60f; eyeS = 1.2f; slit = 1; scl = RGB(238, 220, 150); noseS = 0; brows = 0; ridge = 0; cheeks = 0; mouth = 0; break;
    case P_GREEDO:  eyeS = 1.45f; scl = RGB(10, 10, 24); eyec = RGB(30, 30, 70); noseS = 0; brows = 0; ridge = 0; cheeks = 0; mouth = 0; break;
    case P_BOSSK:   scl = RGB(232, 172, 60); slit = 1; noseS = 0.4f; brows = 0; mouth = 0; break;
    case P_WICKET:  scl = RGB(30, 20, 14); eyec = RGB(12, 8, 6); noseS = 0.8f; brows = 0; ridge = 0; cheeks = 0; break;
    case P_THRAWN: case P_CADBANE: scl = RGB(176, 28, 22); eyec = RGB(244, 70, 44); break;
    case P_MAUL:    scl = RGB(240, 226, 170); brows = 0; break;
    case P_PALPATINE: scl = RGB(224, 214, 172); break;
    case P_VENTRESS: case P_AHSOKA: brows = 0; break;
    default: break;
    }
    u32 browc = shade(has_hair ? hair : skin, has_hair ? 0.70f : 0.58f), rim = shade(eyec, 0.55f), pup = RGB(12, 10, 12);
    u32 lipc = female ? mixc(skin, RGB(176, 64, 76), 0.58f) : mixc(skin, RGB(150, 84, 78), 0.30f), mouthc = shade(skin, 0.34f);
    if (id == P_VENTRESS) lipc = RGB(70, 40, 74);
    V3 fwd3 = v3(g->fw.x, g->fw.y, 0), zz = v3(0, 0, 1), up3 = v3(-g->ch.x, -g->ch.y, 0);
    int maul = (fl & MF_TATTOO) != 0, vent = (fl & MF_TATTOO2) != 0, togr = (fl & MF_MARKINGS) != 0;

    /* --- markings first (the eyes draw over them) --- */
    if (maul) {                                                                              /* Zabrak pattern: black eye bands, forehead stripes, striped crown */
        u32 bk = mixc(RGB(14, 10, 12), shade(skin, 0.18f), 0.5f);
        for (int sd = -1; sd <= 1; sd += 2) {
            fpoly(g, sd * 0.46f, 0.545f, 0.40f, 0.135f, 0, 8, bk, 1.025f, 1.3f);
            fstroke(g, sd * 0.62f, 0.50f, sd * 1.00f, 0.36f, 0.0f, 0.052f, 3, bk, 1.025f, 1.3f);
            fstroke(g, sd * 0.40f, 0.46f, sd * 0.34f, 0.26f, 0.048f, 0.0f, 2, bk, 1.025f, 1.3f);
            fstroke(g, sd * 0.30f, 0.64f, sd * 0.30f, 0.88f, 0.046f, 0.0f, 2, bk, 1.025f, 1.3f);
            fstroke(g, sd * 0.17f, 0.22f, sd * 0.17f, 0.03f, 0.042f, 0.0f, 2, bk, 1.025f, 1.3f); }
        fstroke(g, 0, 0.62f, 0, 0.90f, 0.052f, 0.0f, 3, bk, 1.025f, 1.3f);
        for (int i = 0; i < 16; i++) { float a0 = -3.14159f + 6.2832f * i / 16, a1 = -3.14159f + 6.2832f * (i + 1) / 16;
            for (int j = 0; j < 2; j++) { float t0 = 0.84f + 0.08f * j, t1 = t0 + 0.08f;
                quad2(hsf(g, a0, t0, 1.025f), hsf(g, a1, t0, 1.025f), hsf(g, a1, t1, 1.025f), hsf(g, a0, t1, 1.025f), bk, TK_TWO, 1.3f); } }
        for (int i = 0; i < 7; i++) { float a = -3.14159f + 6.2832f * (i + 0.5f) / 7; fstroke(g, a, 0.855f, a, 0.985f, 0.045f, 0.0f, 2, skin, 1.03f, 1.4f); }
    }
    if (vent) {                                                                              /* Dathomirian lines over the scalp and cheeks */
        u32 vc = RGB(58, 38, 84);
        fstroke(g, 0, 0.64f, 0, 1.0f, 0.042f, 0.0f, 4, vc, 1.025f, 1.3f);
        for (int sd = -1; sd <= 1; sd += 2) { fstroke(g, sd * 0.34f, 0.66f, sd * 0.40f, 0.98f, 0.034f, 0.0f, 4, vc, 1.025f, 1.3f);
            fstroke(g, sd * 0.50f, 0.47f, sd * 0.46f, 0.33f, 0.022f, 0.0f, 2, vc, 1.025f, 1.3f);
            fstroke(g, sd * 0.78f, 0.46f, sd * 0.96f, 0.36f, 0.0f, 0.016f, 2, vc, 1.025f, 1.3f); }
    }
    if (togr) {                                                                              /* Togruta white face markings */
        u32 wm = RGB(238, 236, 228);
        for (int sd = -1; sd <= 1; sd += 2) { fstroke(g, 0.0f, 0.60f, sd * 0.34f, 0.80f, 0.0f, 0.020f, 3, wm, 1.025f, 1.3f);
            fstroke(g, sd * 0.30f, 0.45f, sd * 0.70f, 0.38f, 0.0f, 0.016f, 3, wm, 1.025f, 1.3f);
            fpoly(g, sd * 0.76f, 0.40f, 0.05f, 0.025f, 0, 5, wm, 1.025f, 1.3f); }
        fpoly(g, 0, 0.62f, 0.07f, 0.04f, 0.78f, 4, wm, 1.025f, 1.3f);
    }

    /* --- eyes --- */
    for (int sd = -1; sd <= 1; sd += 2) {
        float az = sd * eyeAz, ew = 0.21f * eyeS, eh = 0.048f * eyeS;
        if (F && !maul) fpoly(g, az, eyeT + 0.004f, ew * 1.45f, eh * 1.9f, 0, 8, shade(skin, 0.82f), 1.02f, 1.2f);                    /* socket */
        fpoly(g, az, eyeT, ew, eh, 0, 8, scl, 1.03f, 1.6f);                                                                         /* white */
        float ir = (id == P_GROGU || id == P_GREEDO ? 0.30f : 0.10f) * eyeS;
        if (slit) { fpoly(g, az, eyeT, ew * 0.55f, eh * 0.95f, 0, 6, eyec, 1.034f, 1.7f); fpoly(g, az, eyeT, ew * 0.10f, eh * 0.92f, 0, 4, pup, 1.036f, 1.8f); }
        else { if (F) fpoly(g, az, eyeT - 0.003f, ir, eh * 0.97f, 0, 8, rim, 1.034f, 1.7f);
               fpoly(g, az, eyeT - 0.003f, ir * 0.80f, eh * 0.80f, 0, 8, eyec, 1.036f, 1.75f);
               fpoly(g, az, eyeT - 0.003f, ir * 0.40f, eh * 0.45f, 0, 6, pup, 1.038f, 1.8f);
               if (F) fpoly(g, az + sd * -0.02f * eyeS, eyeT + 0.016f * eyeS, 0.020f * eyeS, 0.012f * eyeS, 0, 4, RGB(255, 255, 255), 1.04f, 1.9f); }
        if (F && brows) { fstroke(g, az - ew, eyeT + eh * 0.55f, az + ew, eyeT + eh * 0.9f, 0, 0.0075f, 3, shade(skin, female ? 0.28f : 0.38f), 1.04f, 1.95f);   /* upper lid / lashes */
                          fstroke(g, az - ew * 0.9f, eyeT - eh * 0.95f, az + ew * 0.9f, eyeT - eh * 0.95f, 0, 0.005f, 2, shade(skin, 0.74f), 1.035f, 1.9f); }
        if (brows) { float t0 = 0.625f, t1 = female ? 0.672f : 0.652f; fstroke(g, sd * (eyeAz - 0.23f), t0, sd * (eyeAz + 0.30f), t1, 0, female ? 0.008f : 0.015f, 3, browc, 1.04f, 2.0f); }
    }
    /* --- brow ridge and cheekbones --- */
    /* --- nose --- */
    if (noseS > 0.01f) {
        u32 nc = shade(skin, 0.90f); V3 tip = add3(hsf(g, 0, 0.415f, 1.0f), mul3(fwd3, r * 0.24f * noseS)), root = add3(hsf(g, 0, 0.57f, 1.0f), mul3(fwd3, r * 0.05f * noseS)), base = add3(hsf(g, 0, 0.375f, 1.0f), mul3(fwd3, r * 0.10f * noseS));
        if (id == P_WICKET || id == P_CHEWIE) nc = RGB(24, 18, 16);
        for (int sd = -1; sd <= 1; sd += 2) {
            V3 al = add3(hsf(g, sd * 0.17f * (0.5f + 0.5f * noseS), 0.40f, 1.0f), mul3(fwd3, r * 0.06f * noseS)), sh = hsf(g, sd * 0.21f, 0.53f, 1.0f);
            T(root, tip, al, g->ref, nc, TK_SOLID, 1.5f); T(tip, base, al, g->ref, shade(nc, 0.78f), TK_SOLID, 1.5f); T(root, al, sh, g->ref, nc, TK_SOLID, 1.5f);
            if (F) T(base, al, add3(hsf(g, sd * 0.09f, 0.372f, 1.0f), mul3(fwd3, r * 0.04f * noseS)), g->ref, shade(skin, 0.38f), TK_TWO, 1.7f);
        }
    }
    /* --- mouth --- */
    if (mouth) {
        float w = mouthW; fstroke(g, -w * 0.85f, 0.300f, w * 0.85f, 0.300f, 0, 0.013f, 4, lipc, 1.035f, 1.7f);
        fstroke(g, -w * 0.78f, 0.264f, w * 0.78f, 0.264f, 0, 0.017f, 4, shade(lipc, 1.08f), 1.035f, 1.7f);
        fstroke(g, -w, 0.2845f, w, 0.2845f, 0, 0.0055f, 4, mouthc, 1.04f, 1.8f);
        if (F && id == P_ACKBAR) fstroke(g, -w, 0.2845f, w, 0.2845f, 0, 0.011f, 4, RGB(150, 60, 56), 1.036f, 1.75f);
    }
    if (id == P_CHEWIE && F) {                                                               /* Wookiee: a heavy brow shelf, a furred muzzle with a big dark nose pad, bared lower teeth */
        u32 fur = shade(skin, 0.92f), dk = RGB(30, 22, 18);
        ellm(add3(hsf(g, 0, 0.31f, 1.0f), mul3(fwd3, r * 0.20f)), mul3(fwd3, r * 0.46f), mul3(up3, r * 0.30f), v3(0, 0, r * 0.48f), 6, 3, fur, 0, 1.7f);
        ellm(add3(hsf(g, 0, 0.395f, 1.0f), mul3(fwd3, r * 0.38f)), mul3(fwd3, r * 0.13f), mul3(up3, r * 0.10f), v3(0, 0, r * 0.19f), 5, 2, dk, 0, 1.9f);
        for (int q = 0; q < 6; q++) { float a0 = -1.05f + 0.35f * q, a1 = a0 + 0.35f; tube(add3(hsf(g, a0, 0.665f, 1.0f), mul3(fwd3, r * 0.06f)), add3(hsf(g, a1, 0.665f, 1.0f), mul3(fwd3, r * 0.06f)), r * 0.10f, r * 0.10f, r * 0.10f, r * 0.10f, 4, shade(hair, 0.85f), 0, 0); }
        for (int q = 0; q < 5; q++) fstroke(g, -0.20f + 0.10f * q, 0.255f, -0.17f + 0.10f * q, 0.235f, 0.012f, 0, 2, RGB(226, 218, 200), 1.045f, 1.9f);
    }
    /* --- age lines --- */
    if (F && (fl & MF_WRINKLES)) { u32 wk = shade(skin, 0.60f);
        for (int q = 0; q < 3; q++) fstroke(g, -0.42f, 0.70f + 0.045f * q, 0.42f, 0.70f + 0.045f * q, 0, 0.0045f, 3, wk, 1.035f, 1.7f);
        for (int sd = -1; sd <= 1; sd += 2) { fstroke(g, sd * 0.24f, 0.40f, sd * 0.34f, 0.27f, 0.006f, 0, 2, wk, 1.035f, 1.7f);
            fstroke(g, sd * (eyeAz + 0.22f), 0.545f, sd * (eyeAz + 0.40f), 0.57f, 0, 0.004f, 2, wk, 1.035f, 1.7f);
            fstroke(g, sd * (eyeAz + 0.20f), 0.53f, sd * (eyeAz + 0.38f), 0.51f, 0, 0.004f, 2, wk, 1.035f, 1.7f); } }
    if (fl & MF_DAMAGED) {                                                                   /* Vader Battle Damaged: burnt, scarred bald head */
        u32 bn = mixc(skin, RGB(150, 52, 60), 0.55f), pl = mixc(skin, RGB(248, 230, 226), 0.55f), dk = shade(skin, 0.52f);
        fpoly(g, -0.35f, 0.84f, 0.26f, 0.08f, 0.4f, 7, bn, 1.03f, 1.5f);  fpoly(g, 0.50f, 0.74f, 0.18f, 0.06f, -0.5f, 7, pl, 1.03f, 1.5f);
        fpoly(g, -0.62f, 0.46f, 0.15f, 0.10f, 0.2f, 7, bn, 1.03f, 1.5f);  fpoly(g, 0.62f, 0.38f, 0.12f, 0.08f, 0.1f, 7, pl, 1.03f, 1.5f);
        fstroke(g, 0.05f, 0.92f, -0.30f, 0.56f, 0, 0.010f, 4, dk, 1.04f, 2.0f);  fstroke(g, -0.15f, 0.88f, 0.28f, 0.62f, 0, 0.008f, 4, pl, 1.04f, 2.0f);
    }
    if (fl & MF_SCAR) fstroke(g, 0.30f, 0.72f, 0.64f, 0.45f, 0, 0.011f, 4, mixc(skin, RGB(236, 170, 160), 0.55f), 1.04f, 2.05f);   /* Anakin: diagonal scar through the near eye */
    /* --- facial hair --- */
    if (has_hair) {
        if (fl & MF_STACHE) for (int sd = -1; sd <= 1; sd += 2) fstroke(g, 0.0f, 0.338f, sd * 0.27f, 0.318f, 0, 0.032f, 3, hair, 1.04f, 1.85f);
        if (fl & MF_BEARD) for (int i = 0; i < 10; i++) { float a0 = -1.55f + 3.1f * i / 10, a1 = -1.55f + 3.1f * (i + 1) / 10, e0 = fabsf(a0) / 1.55f, e1 = fabsf(a1) / 1.55f;
            fq_s(g, a0, 0.0f, a1, 0.0f, a1, 0.235f + 0.29f * e1 * e1, a0, 0.235f + 0.29f * e0 * e0, hair, 1.045f, 1.5f); }
        if (fl & MF_GOATEE) for (int i = 0; i < 6; i++) { float a0 = -0.30f + 0.60f * i / 6, a1 = -0.30f + 0.60f * (i + 1) / 6, e0 = fabsf(a0 + 0.05f) / 0.30f, e1 = fabsf(a1 - 0.05f) / 0.30f;
            fq_s(g, a0, 0.07f * e0, a1, 0.07f * e1, a1, 0.235f, a0, 0.235f, hair, 1.05f, 1.5f); }
    }
    if (fl & MF_TUBES) for (int sd = -1; sd <= 1; sd += 2) {                                                                  /* Cad Bane's breathing tubes */
        V3 a = hsf(g, sd * 0.14f, 0.40f, 1.04f), b = hsf(g, sd * 0.95f, 0.30f, 1.06f), c = hsf(g, sd * 1.45f, 0.20f, 1.08f), d = add3(hsf(g, sd * 1.6f, 0.0f, 1.0f), mul3(fwd3, -r * 0.5f));
        tube(a, b, r * 0.04f, r * 0.04f, r * 0.04f, r * 0.04f, 4, RGB(34, 30, 28), 0, 0); tube(b, c, r * 0.04f, r * 0.04f, r * 0.04f, r * 0.04f, 4, RGB(34, 30, 28), 0, 0); tube(c, d, r * 0.04f, r * 0.04f, r * 0.04f, r * 0.04f, 4, RGB(34, 30, 28), 0, 1); }
}

/* ---------------------------------------------------------------- head */
static void build_head(const ModelSpec *sp, const Sk *k, const Pose *p) {
    V hc = k->head; float r = k->headr, sc = k->sc; unsigned have = sp->have; int hs = sp->hair;
    u32 skin = hexc(sp->col[MC_SKIN]), hair = hexc(sp->col[MC_HAIR]), helm = hexc(sp->col[MC_HELMET]);
    int has_hair = (have >> MC_HAIR) & 1, helm_on = (have >> MC_HELMET) & 1, hst = sp->helm;
    float tilt = (p->lean + p->htilt) * PI_F / 180.0f; V fw = v2(cosf(tilt), sinf(tilt)), ch = v2(-sinf(tilt), cosf(tilt));          /* ch = toward the chin */
    #define HP(f, u, z) v3(hc.x + fw.x * (f) + ch.x * (u), hc.y + fw.y * (f) + ch.y * (u), (z))
    Hd H; H.c = HP(0, 0, 0); H.X = v3(fw.x * r * 0.96f, fw.y * r * 0.96f, 0); H.Y = v3(-ch.x * r * 1.06f, -ch.y * r * 1.06f, 0); H.Z = v3(0, 0, r * 0.92f);
    int face = !helm_on;
    /* things behind the head */
    if (sp->flags & MF_LEKKU) for (int q = 0; q < 2; q++) for (int sd = -1; sd <= 1; sd += 2) {
        V3 a = HP(-r * 0.4f, r * 0.1f, sd * r * 0.8f), b = HP(-r * 1.3f, r * 1.3f + q * 0.6f, sd * (r * 0.95f + q * r * 0.25f)), c2 = HP(-r * 1.4f, r * 3.6f + q * 1.4f, sd * (r * 1.05f + q * r * 0.3f));
        tube(a, b, r * 0.42f, r * 0.42f, r * 0.34f, r * 0.34f, 5, shade(skin, 0.92f), 0, 0); tube(b, c2, r * 0.34f, r * 0.34f, r * 0.24f, r * 0.24f, 5, shade(skin, 0.86f), 0, 1);
    }
    if (sp->ears) for (int sd = -1; sd <= 1; sd += 2) {
        V3 a, b, c2; u32 ec = sd < 0 ? shade(skin, 0.9f) : skin;
        if (sp->ears == 1) { a = HP(-r * 0.6f, -r * 0.1f, sd * r * 0.85f); b = HP(-r * 3.0f, r * 2.3f, sd * r * 1.7f); c2 = HP(-r * 0.5f, r * 0.8f, sd * r * 0.9f); }   /* a Gungan's long ears hang back and down */
        else if (sp->ears == 2) { a = HP(-r * 0.5f, -r * 0.1f, sd * r * 0.85f); b = HP(-r * 2.3f, -r * 0.3f, sd * r * 1.5f); c2 = HP(-r * 0.6f, r * 0.5f, sd * r * 0.9f); }
        else { a = HP(-r * 0.7f, -r * 0.2f, sd * r * 0.85f); b = HP(-r * 2.4f, -r * 0.8f, sd * r * 1.4f); c2 = HP(-r * 0.6f, r * 0.5f, sd * r * 0.9f); }
        T(a, b, c2, a, ec, TK_TWO, 0.2f);
    }
    if (sp->flags & MF_FINS) for (int sd = -1; sd <= 1; sd += 2) quad2(HP(-r * 0.2f, -r * 0.4f, sd * r * 0.85f), HP(-r * 1.7f, -r * 1.0f, sd * r * 1.5f), HP(-r * 1.9f, r * 0.9f, sd * r * 1.5f), HP(-r * 0.3f, r * 0.5f, sd * r * 0.85f), shade(skin, 0.85f), TK_TWO, 0.2f);

    /* the head itself (a helmet hides it, except Grievous whose mask leaves the skull): a lathed solid from chin to crown whose profile (HU_/HV_/HF_) also places every face feature */
    HG hg = { hc, fw, ch, r, v3(hc.x, hc.y, 0) }; g_hU = g_hV = g_hF = 0;
    if (!helm_on || hst == 7) {
        float hu[8], hv[8], hf[8]; for (int q = 0; q < 8; q++) { hu[q] = HU_[q] * r; hv[q] = HV_[q] * r; hf[q] = HF_[q] * r; }
        lathe(HP(0, r * 1.06f, 0), HP(0, -r * 1.08f, 0), 8, HT_, hu, hv, hf, v3(fw.x, fw.y, 0), 16, hst == 7 ? helm : skin, 1, 1);
        if (!helm_on) for (int sd = -1; sd <= 1; sd += 2) ellm(HP(-r * 0.12f, r * 0.02f, sd * r * 0.9f), v3(r * 0.16f, 0, 0), v3(-ch.x * r * 0.3f, -ch.y * r * 0.3f, 0), v3(0, 0, r * 0.1f), 7, 3, shade(skin, 0.96f), 0, 0.3f);
    }
    if (sp->flags & MF_SNOUT) {
        if (g_id == P_JARJAR) tube(HP(r * 0.75f, r * 0.14f, 0), HP(r * 2.05f, r * 0.30f, 0), r * 0.30f, r * 0.56f, r * 0.24f, r * 0.50f, 8, shade(skin, 1.12f), 0, 1);
        else if (g_id == P_GREEDO) {                                          /* Rodian: long drooping tapered snout with a blunt tip, nostrils, brow ridges, head cones, dark mottling */
            V3 fwd = v3(fw.x, fw.y, 0), upv = v3(-ch.x, -ch.y, 0); u32 sk = shade(skin, 1.06f), dk = shade(skin, 0.62f);
            tube(HP(r * 0.60f, r * 0.02f, 0), HP(r * 1.95f, r * 0.50f, 0), r * 0.46f, r * 0.50f, r * 0.27f, r * 0.31f, 8, sk, 0, 1);
            ellm(HP(r * 2.00f, r * 0.53f, 0), mul3(fwd, r * 0.20f), mul3(upv, r * 0.17f), v3(0, 0, r * 0.27f), 7, 3, shade(skin, 1.12f), 0, 1.3f);
            for (int sd = -1; sd <= 1; sd += 2) {
                ellm(HP(r * 2.10f, r * 0.46f, sd * r * 0.11f), mul3(fwd, r * 0.05f), mul3(upv, r * 0.05f), v3(0, 0, r * 0.05f), 4, 2, RGB(20, 40, 24), 0, 1.6f);
                tube(HP(r * 0.50f, -r * 0.20f, sd * r * 0.20f), HP(r * 0.34f, -r * 0.14f, sd * r * 0.82f), r * 0.10f, r * 0.10f, r * 0.09f, r * 0.09f, 4, dk, 0, 1.4f);
                cone(HP(-r * 0.15f, -r * 0.90f, sd * r * 0.32f), HP(-r * 0.62f, -r * 1.34f, sd * r * 0.46f), r * 0.15f, 5, shade(skin, 0.88f));
                tube(HP(r * 0.80f, r * 0.22f, sd * r * 0.30f), HP(r * 1.70f, r * 0.50f, sd * r * 0.20f), r * 0.07f, r * 0.07f, r * 0.05f, r * 0.05f, 3, dk, 0, 1.5f); }
            tube(HP(r * 0.70f, -r * 0.30f, 0), HP(r * 1.80f, r * 0.14f, 0), r * 0.07f, r * 0.07f, r * 0.05f, r * 0.05f, 3, dk, 0, 1.5f);
            tube(HP(r * 0.50f, r * 0.62f, 0), HP(r * 1.55f, r * 0.74f, 0), r * 0.20f, r * 0.20f, r * 0.12f, r * 0.12f, 5, shade(skin, 0.94f), 0, 1);
        }
        else tube(HP(r * 0.7f, r * 0.1f, 0), HP(r * 2.0f, r * 0.4f, 0), r * 0.5f, r * 0.55f, r * 0.34f, r * 0.4f, 6, shade(skin, 1.08f), 0, 1);
    }
    if (sp->flags & MF_JAWTUSKS) for (int sd = -1; sd <= 1; sd += 2) cone(HP(r * 0.55f, r * 0.55f, sd * r * 0.4f), HP(r * 1.4f, r * 0.2f, sd * r * 0.45f), r * 0.16f, 4, shade(skin, 1.15f));

    if (helm_on) {
        u32 visor = ((have >> MC_VISOR) & 1) ? hexc(sp->col[MC_VISOR]) : RGB(14, 14, 20); V3 fwd = v3(fw.x, fw.y, 0);
        if (hst == 7) {                                                      /* Grievous: bone mask over the lathed skull, yellow eyes */
            float hb = 1.13f; Hd HH; HH.c = H.c; HH.X = mul3(H.X, hb); HH.Y = mul3(H.Y, hb); HH.Z = mul3(H.Z, hb);
            ell(H.c, mul3(H.X, 1.06f), mul3(H.Y, 1.06f), mul3(H.Z, 1.06f), 8, 0.56f, helm, 3, 0.4f);
            for (int sd = -1; sd <= 1; sd += 2) { patch(&HH, sd * 0.44f - 0.2f, sd * 0.44f + 0.2f, 0.0f, 0.24f, 1, RGB(210, 52, 34), 1.02f, 1.8f, TK_FLAT);                                       /* red eyes with a hot yellow core */
                patch(&HH, sd * 0.44f - 0.07f, sd * 0.44f + 0.07f, 0.06f, 0.18f, 1, RGB(255, 196, 60), 1.03f, 1.9f, TK_FLAT);
                patch(&HH, sd * 0.44f - 0.24f, sd * 0.44f + 0.24f, 0.24f, 0.31f, 1, RGB(40, 30, 28), 1.03f, 1.9f, TK_FLAT);                                    /* dark brow */
                patch(&HH, sd * 0.20f - 0.02f, sd * 0.20f + 0.02f, -0.35f, 0.5f, 1, RGB(48, 46, 44), 1.025f, 1.7f, TK_FLAT);                                    /* the skull's dark grooves */
                patch(&HH, sd * 0.30f - 0.015f, sd * 0.30f + 0.015f, -0.5f, 0.1f, 1, RGB(48, 46, 44), 1.025f, 1.7f, TK_FLAT);
                cone(HP(-r * 0.9f, -r * 0.3f, sd * r * 0.5f), HP(-r * 1.5f, -r * 0.9f, sd * r * 0.6f), r * 0.24f, 4, shade(helm, 0.85f)); }
            patch(&HH, -0.1f, 0.1f, -0.6f, 0.0f, 1, shade(helm, 0.55f), 1.02f, 1.7f, TK_FLAT);
        } else {
            const float S = 1.12f, S2 = 1.125f, S3 = 1.135f; HG hh = hg;
            float hu[8], hv[8], hf[8]; static const float RU[8] = { 0.42f, 0.72f, 0.92f, 0.98f, 0.99f, 0.93f, 0.72f, 0.20f }, RV[8] = { 0.28f, 0.56f, 0.76f, 0.84f, 0.89f, 0.86f, 0.70f, 0.18f };
            static const float RUM[8] = { 0.66f, 0.90f, 0.99f, 1.0f, 1.0f, 0.96f, 0.84f, 0.52f }, RVM[8] = { 0.56f, 0.78f, 0.88f, 0.90f, 0.90f, 0.86f, 0.76f, 0.50f };
            static const float RUC[8] = { 0.60f, 0.86f, 0.98f, 1.0f, 0.98f, 0.95f, 0.88f, 0.64f }, RVC[8] = { 0.52f, 0.82f, 0.95f, 0.97f, 0.94f, 0.90f, 0.82f, 0.55f };
            static const float RUV[8] = { 0.54f, 0.88f, 1.0f, 1.0f, 0.97f, 0.90f, 0.76f, 0.46f }, RVV[8] = { 0.48f, 0.82f, 0.95f, 0.97f, 0.94f, 0.88f, 0.74f, 0.44f }, HFV[8] = { 0.08f, 0.06f, 0.05f, 0.07f, 0.10f, 0.13f, 0.15f, 0.14f };   /* Vader: tall domed helmet, mask tapering to a narrow chin */
            static const float RUK[8] = { 0.62f, 0.92f, 1.0f, 0.99f, 0.95f, 0.86f, 0.70f, 0.46f }, RVK[8] = { 0.54f, 0.84f, 0.94f, 0.95f, 0.92f, 0.84f, 0.70f, 0.44f }, HFK[8] = { 0.05f, 0.04f, 0.05f, 0.07f, 0.10f, 0.12f, 0.12f, 0.10f };   /* Kylo: angular, flared at the cheeks */
            static const float RUR[8] = { 0.56f, 0.86f, 0.97f, 0.98f, 0.92f, 0.80f, 0.60f, 0.34f }, RVR[8] = { 0.50f, 0.80f, 0.92f, 0.93f, 0.88f, 0.78f, 0.60f, 0.32f }, HFR[8] = { 0.08f, 0.06f, 0.05f, 0.07f, 0.11f, 0.15f, 0.17f, 0.15f };   /* Revan: a narrow, beaked mask */
            static const float RUI[8] = { 0.46f, 0.74f, 0.86f, 0.88f, 0.88f, 0.86f, 0.78f, 0.58f }, RVI[8] = { 0.44f, 0.72f, 0.84f, 0.86f, 0.86f, 0.84f, 0.76f, 0.56f }, HFI[8] = { 0.04f, 0.03f, 0.02f, 0.02f, 0.03f, 0.04f, 0.05f, 0.05f };    /* IG-88: a plain tall dome */
            static const float HFC[8] = { 0.06f, 0.05f, 0.04f, 0.05f, 0.09f, 0.15f, 0.20f, 0.22f }, HFM[8] = { 0.08f, 0.06f, 0.05f, 0.05f, 0.07f, 0.11f, 0.15f, 0.16f };   /* jaw and chin pushed forward: a bucket, not an egg */      /* bucket: wider jaw and cheeks */
            const int mand = (hst == 3 || hst == 5), clo = (hst == 4);   /* every trooper-style helmet (clone, Phasma) gets the bucket profile */ const int vad = (hst == 1), kyl = (hst == 2), rev = (hst != 1 && hst != 2 && hst != 3 && hst != 4 && hst != 5 && g_id == P_REVAN), igh = (hst != 1 && hst != 2 && hst != 3 && hst != 4 && hst != 5 && g_id == P_IG88);
            const float *RUp = vad ? RUV : kyl ? RUK : rev ? RUR : igh ? RUI : (clo ? RUC : (mand ? RUM : RU)), *RVp = vad ? RVV : kyl ? RVK : rev ? RVR : igh ? RVI : (clo ? RVC : (mand ? RVM : RV));
            const float *HFp = vad ? HFV : kyl ? HFK : rev ? HFR : igh ? HFI : (clo ? HFC : (mand ? HFM : HF_));
            for (int q = 0; q < 8; q++) { hu[q] = RUp[q] * r * S; hv[q] = RVp[q] * r * S; hf[q] = HFp[q] * r; }
            if (clo || mand || vad || kyl || rev || igh) { g_hU = RUp; g_hV = RVp; g_hF = HFp; }
            lathe(HP(0, r * 1.06f, 0), HP(0, -r * 1.08f, 0), 8, HT_, hu, hv, hf, fwd, 16, helm, 1, 1);                  /* helmet hull on the same profile as the skull */
            u32 blk = RGB(8, 8, 10), gun = mixc(helm, RGB(128, 130, 140), 0.40f);
            if (hst == 1) {                                                  /* Vader: gunmetal faceplate, slanted red lenses, nose, grille, cheek vents, flared rear guard */
                tube(HP(-r * 0.15f, r * 0.4f, 0), HP(-r * 0.5f, r * 1.5f, 0), r * 1.0f, r * 1.05f, r * 1.25f, r * 1.35f, 10, helm, 0, 0);
                for (int b = 0; b < 5; b++) { float tm = 0.105f + 0.11f * b, w = 0.34f + 0.66f * tm; fstroke(&hh, -w, tm, w, tm, 0, 0.056f, 3, gun, S2, 1.2f); }
                fstroke(&hh, -0.78f, 0.69f, 0.78f, 0.69f, 0, 0.034f, 4, blk, S2, 1.3f);                                                                  /* brow band */
                for (int sd = -1; sd <= 1; sd += 2) {
                    quad2(hsf(&hh, sd * 0.12f, 0.625f, S3), hsf(&hh, sd * 0.70f, 0.60f, S3), hsf(&hh, sd * 0.74f, 0.485f, S3), hsf(&hh, sd * 0.18f, 0.50f, S3), blk, TK_TWO, 1.5f);
                    quad2(hsf(&hh, sd * 0.19f, 0.60f, S3), hsf(&hh, sd * 0.63f, 0.58f, S3), hsf(&hh, sd * 0.66f, 0.505f, S3), hsf(&hh, sd * 0.23f, 0.515f, S3), RGB(196, 24, 24), TK_FLAT, 1.7f);
                    quad2(hsf(&hh, sd * 0.26f, 0.592f, S3), hsf(&hh, sd * 0.40f, 0.588f, S3), hsf(&hh, sd * 0.41f, 0.57f, S3), hsf(&hh, sd * 0.27f, 0.572f, S3), RGB(255, 150, 130), TK_FLAT, 1.8f);
                    tube(hsf(&hh, sd * 0.74f, 0.36f, S), hsf(&hh, sd * 0.84f, 0.27f, S + 0.06f), r * 0.07f, r * 0.07f, r * 0.07f, r * 0.07f, 5, blk, 0, 1); }
                T(hsf(&hh, 0, 0.585f, S3), hsf(&hh, -0.11f, 0.37f, S3), hsf(&hh, 0.11f, 0.37f, S3), hh.ref, RGB(20, 20, 26), TK_TWO, 1.6f);               /* nose */
                fstroke(&hh, -0.30f, 0.325f, 0.30f, 0.325f, 0, 0.012f, 3, RGB(150, 152, 160), S3, 1.6f);                                                  /* grille frame */
                for (int q = -2; q <= 2; q++) fstroke(&hh, q * 0.11f, 0.30f, q * 0.11f, 0.13f, 0.018f, 0, 2, blk, S3, 1.7f);
            } else if (hst == 2) {                                           /* Kylo: dark mask, eye slit, chrome ridges */
                tube(HP(-r * 0.15f, r * 0.4f, 0), HP(-r * 0.5f, r * 1.5f, 0), r * 1.0f, r * 1.05f, r * 1.2f, r * 1.3f, 10, helm, 0, 0);
                fstroke(&hh, -0.58f, 0.545f, 0.58f, 0.545f, 0, 0.042f, 4, visor, S2, 1.5f);
                u32 chr = RGB(196, 198, 208); fstroke(&hh, -0.62f, 0.60f, 0.62f, 0.60f, 0, 0.007f, 4, chr, S3, 1.7f); fstroke(&hh, -0.62f, 0.49f, 0.62f, 0.49f, 0, 0.007f, 4, chr, S3, 1.7f);
                for (int sd = -1; sd <= 1; sd += 2) for (int q = 0; q < 3; q++) fstroke(&hh, sd * (0.28f + 0.17f * q), 0.47f, sd * (0.34f + 0.20f * q), 0.28f - 0.02f * q, 0.012f, 0, 2, chr, S3, 1.7f);
                fstroke(&hh, 0, 0.60f, 0, 0.30f, 0.02f, 0, 3, shade(helm, 0.6f), S2, 1.4f);
            } else if (hst == 3 || hst == 5) {                               /* Mandalorian / Boba Fett: T visor, brow frame, ear caps */
                fstroke(&hh, -0.70f, 0.56f, 0.70f, 0.56f, 0, 0.085f, 4, visor, S2, 1.5f);
                fstroke(&hh, 0, 0.50f, 0, 0.24f, 0.11f, 0, 3, visor, S2, 1.5f);
                fstroke(&hh, -0.70f, 0.625f, 0.70f, 0.625f, 0, 0.012f, 4, mixc(helm, RGB(255, 255, 255), 0.28f), S3, 1.6f);
                for (int q = 0; q < 3; q++) fstroke(&hh, -0.34f, 0.20f - 0.045f * q, 0.34f, 0.20f - 0.045f * q, 0, 0.010f, 3, shade(helm, 0.45f), S2, 1.5f);
                for (int sd = -1; sd <= 1; sd += 2) fstroke(&hh, sd * 0.46f, 0.44f, sd * 0.40f, 0.12f, 0.012f, 0, 3, shade(helm, 0.5f), S2, 1.5f);
                if (hst == 5) { fstroke(&hh, 0, 0.66f, 0, 0.98f, 0.045f, 0, 4, RGB(176, 52, 38), S2, 1.4f); fstroke(&hh, -0.76f, 0.52f, -0.9f, 0.34f, 0.02f, 0, 2, shade(helm, 0.6f), S3, 1.6f); fstroke(&hh, 0.76f, 0.52f, 0.9f, 0.34f, 0.02f, 0, 2, shade(helm, 0.6f), S3, 1.6f); }
                for (int sd = -1; sd <= 1; sd += 2) tube(hsf(&hh, sd * 1.50f, 0.50f, S - 0.04f), hsf(&hh, sd * 1.50f, 0.50f, S + 0.10f), r * 0.17f, r * 0.17f, r * 0.17f, r * 0.17f, 8, shade(helm, 0.74f), 1, 1);
                if (g_id == P_COMMANDO) {                                                                                      /* Republic commando: crest stripe, cheek aerators, frown vocoder, right-ear spotlight */
                    u32 pm = ((have >> MC_PAINT2) & 1) ? hexc(sp->col[MC_PAINT2]) : shade(helm, 0.6f);
                    fstroke(&hh, 0, 0.66f, 0, 0.99f, 0.06f, 0, 4, pm, S2, 1.4f); fstroke(&hh, -0.66f, 0.50f, -0.50f, 0.64f, 0.02f, 0, 3, pm, S2, 1.5f); fstroke(&hh, 0.66f, 0.50f, 0.50f, 0.64f, 0.02f, 0, 3, pm, S2, 1.5f);
                    for (int sd = -1; sd <= 1; sd += 2) for (int q = 0; q < 3; q++) fstroke(&hh, sd * 0.64f, 0.28f - 0.05f * q, sd * 0.40f, 0.30f - 0.05f * q, 0, 0.012f, 3, RGB(14, 14, 18), S2, 1.6f);
                    fstroke(&hh, -0.34f, 0.17f, 0.0f, 0.12f, 0, 0.018f, 3, RGB(14, 14, 18), S2, 1.6f); fstroke(&hh, 0.0f, 0.12f, 0.34f, 0.17f, 0, 0.018f, 3, RGB(14, 14, 18), S2, 1.6f);
                    tube(hsf(&hh, 1.52f, 0.66f, S), hsf(&hh, 1.52f, 0.66f, S + 0.20f), r * 0.11f, r * 0.11f, r * 0.11f, r * 0.11f, 6, RGB(244, 244, 214), 1, 1); }
            } else if (hst == 4 && g_id == P_CLONE) {                        /* clone trooper (Phase II): bucket helmet, wide T visor, brow ridge, vocoder cheeks, painted markings */
                u32 mk = ((have >> MC_VEST) & 1) ? hexc(sp->col[MC_VEST]) : 0, lens = RGB(10, 12, 18), brow = mixc(helm, RGB(255, 255, 255), 0.22f), shine = RGB(58, 70, 96);
                for (int sd = -1; sd <= 1; sd += 2) {                                                                                                  /* the big black T: a wide band across the eyes... */
                    quad2(hsf(&hh, sd * 0.03f, 0.67f, S2), hsf(&hh, sd * 0.93f, 0.65f, S2), hsf(&hh, sd * 0.86f, 0.455f, S2), hsf(&hh, sd * 0.07f, 0.455f, S2), lens, TK_TWO, 1.5f);
                    fstroke(&hh, sd * 0.10f, 0.635f, sd * 0.80f, 0.625f, 0, 0.010f, 3, shine, S3, 1.7f); }                                          /* glassy highlight */
                fstroke(&hh, 0, 0.46f, 0, 0.22f, 0.075f, 0, 3, lens, S2, 1.5f);                                                                         /* ...and the nose stem of the T */
                for (int q = 0; q < 6; q++) { float a0 = -0.90f + 0.36f * q, a1 = a0 + 0.36f;                                                          /* raised brow ridge */
                    tube(hsf(&hh, a0, 0.715f, S + 0.04f), hsf(&hh, a1, 0.715f, S + 0.04f), r * 0.065f, r * 0.065f, r * 0.065f, r * 0.065f, 4, brow, 0, 0); }
                for (int sd = -1; sd <= 1; sd += 2) { fstroke(&hh, sd * 0.90f, 0.62f, sd * 0.82f, 0.26f, 0.020f, 0, 3, shade(helm, 0.58f), S3, 1.6f);                                    /* cheek-plate seam */
                    for (int q = 0; q < 3; q++) fstroke(&hh, sd * 0.28f, 0.24f - 0.045f * q, sd * 0.56f, 0.22f - 0.045f * q, 0, 0.011f, 3, RGB(34, 36, 46), S2, 1.5f);               /* vocoder slats */
                    fstroke(&hh, sd * 0.62f, 0.44f, sd * 0.66f, 0.30f, 0.014f, 0, 3, shade(helm, 0.70f), S3, 1.6f); }
                for (int q = 0; q < 4; q++) fstroke(&hh, -0.17f, 0.22f - 0.038f * q, 0.17f, 0.22f - 0.038f * q, 0, 0.010f, 3, RGB(34, 36, 46), S2, 1.5f);                                 /* mouth grille */
                if (mk) { fstroke(&hh, 0, 0.74f, 0, 1.0f, 0.085f, 0, 4, mk, S2, 1.4f); for (int sd = -1; sd <= 1; sd += 2) fstroke(&hh, sd * 0.44f, 0.76f, sd * 0.34f, 0.98f, 0.050f, 0, 3, mk, S2, 1.45f); }
                if (((have >> MC_PAINT3) & 1)) { u32 p3 = hexc(sp->col[MC_PAINT3]); for (int sd = -1; sd <= 1; sd += 2) { fstroke(&hh, sd * 0.90f, 0.58f, sd * 0.84f, 0.32f, 0.045f, 0, 3, p3, S3, 1.6f); fstroke(&hh, sd * 0.62f, 0.80f, sd * 0.84f, 0.70f, 0.035f, 0, 3, p3, S3, 1.6f); } }
                for (int sd = -1; sd <= 1; sd += 2) tube(hsf(&hh, sd * 1.50f, 0.50f, S - 0.04f), hsf(&hh, sd * 1.50f, 0.50f, S + 0.10f), r * 0.17f, r * 0.17f, r * 0.17f, r * 0.17f, 8, mk ? mk : shade(helm, 0.78f), 1, 1);
            } else if (hst == 4) {                                           /* trooper: two slanted black lenses, nose, mouth vents, ear caps */
                for (int sd = -1; sd <= 1; sd += 2) quad2(hsf(&hh, sd * 0.10f, 0.61f, S2), hsf(&hh, sd * 0.68f, 0.59f, S2), hsf(&hh, sd * 0.70f, 0.50f, S2), hsf(&hh, sd * 0.14f, 0.50f, S2), blk, TK_TWO, 1.5f);
                fstroke(&hh, 0, 0.58f, 0, 0.34f, 0.045f, 0, 3, blk, S2, 1.5f);
                for (int q = 0; q < 3; q++) fstroke(&hh, -0.20f, 0.26f - 0.05f * q, 0.20f, 0.26f - 0.05f * q, 0, 0.012f, 3, RGB(50, 50, 60), S2, 1.5f);
                for (int sd = -1; sd <= 1; sd += 2) tube(hsf(&hh, sd * 1.50f, 0.50f, S - 0.04f), hsf(&hh, sd * 1.50f, 0.50f, S + 0.10f), r * 0.17f, r * 0.17f, r * 0.17f, r * 0.17f, 8, shade(helm, 0.78f), 1, 1);
            } else {                                                         /* slit masks (Revan, IG-88): narrow visor, sharp cheeks, nose ridge */
                fstroke(&hh, -0.62f, 0.55f, 0.62f, 0.55f, 0, 0.05f, 4, visor, S2, 1.5f);
                fstroke(&hh, 0, 0.66f, 0, 0.30f, 0.022f, 0, 3, shade(helm, 0.55f), S2, 1.4f);
                for (int sd = -1; sd <= 1; sd += 2) { T(hsf(&hh, sd * 0.40f, 0.50f, S2), hsf(&hh, sd * 0.78f, 0.47f, S2), hsf(&hh, sd * 0.52f, 0.22f, S2), hh.ref, shade(helm, 0.62f), TK_TWO, 1.4f);
                    fstroke(&hh, sd * 0.18f, 0.68f, sd * 0.74f, 0.64f, 0, 0.016f, 3, shade(helm, 0.55f), S3, 1.5f); }
                fstroke(&hh, -0.22f, 0.22f, 0.22f, 0.22f, 0, 0.010f, 3, blk, S2, 1.5f);
            }
            if (hst >= 1 && hst <= 5 || rev || igh) {                          /* panel lines: a seam over the crown, ear-plate seams, a dark rim at the neck */
                u32 sm = shade(helm, 0.58f), hi = mixc(helm, RGB(255, 255, 255), 0.18f);
                { u32 pn = shade(helm, 0.60f), pl = mixc(helm, RGB(255, 255, 255), 0.34f);              /* painted panels: filled ear plates, a brow band, a rangefinder block, a vocoder block */
                  for (int sd = -1; sd <= 1; sd += 2) {
                      fstroke(&hh, sd * 1.22f, 0.54f, sd * 1.22f, 0.54f, 0.125f, 0.17f, 2, pn, S2, 1.52f);
                      fstroke(&hh, sd * 0.90f, 0.66f, sd * 0.84f, 0.40f, 0.080f, 0, 3, pl, S2, 1.52f); }
                  fstroke(&hh, 0, 0.60f, 0, 0.60f, 0.62f, 0.032f, 3, pl, S2, 1.52f);
                  fstroke(&hh, 0, 0.12f, 0, 0.12f, 0.34f, 0.070f, 3, shade(helm, 0.52f), S2, 1.52f); }
                fstroke(&hh, 0, 0.64f, 0, 0.03f, 0.011f, 0, 4, sm, S2, 1.45f);
                for (int sd = -1; sd <= 1; sd += 2) { fstroke(&hh, sd * 1.22f, 0.26f, sd * 1.22f, 0.82f, 0.013f, 0, 3, sm, S2, 1.45f);
                    fstroke(&hh, sd * 0.66f, 0.80f, sd * 1.22f, 0.60f, 0.010f, 0, 3, sm, S2, 1.45f);
                    fstroke(&hh, sd * 1.30f, 0.26f, sd * 1.30f, 0.82f, 0.006f, 0, 3, hi, S3, 1.55f); }
                for (int q = 0; q < 12; q++) { float a0 = 6.2832f * q / 12, a1 = 6.2832f * (q + 1) / 12; fstroke(&hh, a0, 0.955f, a1, 0.955f, 0, 0.012f, 2, shade(helm, 0.5f), S2, 1.4f); } }
        }
    } else {
        if (has_hair && hs != 0) build_hair(hc, fw, ch, r, hair, hs, 0);
        if ((have >> MC_HAT) & 1) {                                         /* wide drooping brim, tapered crown, dark band */
            u32 h = hexc(sp->col[MC_HAT]); V3 fwd = v3(fw.x, fw.y, 0);
            { static const float tb[3] = { 0, 0.45f, 1.0f }; float ub[3] = { 2.05f, 1.50f, 1.08f }, vb[3] = { 1.85f, 1.38f, 1.0f }, fb[3] = { 0.16f, 0.05f, -0.02f };
              for (int q = 0; q < 3; q++) { ub[q] *= r; vb[q] *= r; fb[q] *= r; }
              g_bias = 2.4f; lathe(HP(0, -r * 0.40f, 0), HP(0, -r * 0.92f, 0), 3, tb, ub, vb, fb, fwd, 16, shade(h, 0.92f), 0, 1);
              static const float tc[4] = { 0, 0.35f, 0.8f, 1.0f }; float uc[4] = { 1.08f, 1.02f, 0.92f, 0.78f }, vc[4] = { 1.0f, 0.95f, 0.86f, 0.72f }, fc[4] = { -0.02f, -0.02f, -0.04f, -0.06f };
              for (int q = 0; q < 4; q++) { uc[q] *= r; vc[q] *= r; fc[q] *= r; }
              lathe(HP(0, -r * 0.92f, 0), HP(0, -r * 1.62f, 0), 4, tc, uc, vc, fc, fwd, 16, h, 0, 1);
              lathe(HP(0, -r * 0.92f, 0), HP(0, -r * 1.14f, 0), 2, tb, uc, vc, fc, fwd, 16, shade(h, 0.55f), 0, 0); g_bias = 0; }
        }
        if ((have >> MC_HOOD) & 1) {                                        /* a pulled-up cowl: a shell over the crown that leaves the face open, a drape down the back */
            u32 hc_ = hexc(sp->col[MC_HOOD]); V3 fwd = v3(fw.x, fw.y, 0); static const float tt[6] = { 0, 0.18f, 0.40f, 0.62f, 0.84f, 1.0f };
            float ru[6] = { 1.30f, 1.36f, 1.26f, 1.00f, 0.60f, 0.14f }, rv[6] = { 1.16f, 1.22f, 1.14f, 0.94f, 0.56f, 0.12f }, fo[6] = { -0.18f, -0.22f, -0.34f, -0.54f, -0.80f, -1.02f };
            for (int q = 0; q < 6; q++) { ru[q] *= r; rv[q] *= r; fo[q] *= r; }
            fstroke(&hg, -0.95f, 0.70f, 0.95f, 0.70f, 0, 0.10f, 6, shade(skin, 0.38f), 1.012f, 1.3f);
            g_bias = 2.4f; lathe(HP(0, -r * 0.10f, 0), HP(0, -r * 1.8f, 0), 6, tt, ru, rv, fo, fwd, 14, hc_, 0, 1);
            for (int sd = -1; sd <= 1; sd += 2) tube(HP(r * 0.05f, -r * 0.05f, sd * r * 1.06f), HP(-r * 0.15f, r * 1.7f, sd * r * 1.12f), r * 0.34f, r * 0.30f, r * 0.30f, r * 0.26f, 7, shade(hc_, 0.94f), 0, 1); g_bias = 0;
            { static const float t4[4] = { 0, 0.35f, 0.7f, 1.0f }; float u4[4] = { 0.95f, 0.88f, 0.76f, 0.55f }, v4[4] = { 1.12f, 1.06f, 0.96f, 0.78f }, f4[4] = { -0.72f, -0.86f, -1.0f, -1.14f };
              for (int q = 0; q < 4; q++) { u4[q] *= r; v4[q] *= r; f4[q] *= r; }
              lathe(HP(0, r * 0.1f, 0), HP(0, r * 1.9f, 0), 4, t4, u4, v4, f4, fwd, 12, shade(hc_, 0.88f), 0, 1); }
        }
        if (sp->flags & MF_HORNS) {
            u32 h = ((have >> MC_HORNCOL) & 1) ? hexc(sp->col[MC_HORNCOL]) : RGB(30, 18, 18);
            int nh = (sp->flags & MF_HORNS9) ? 9 : 5; float sp0 = (sp->flags & MF_HORNS9) ? 45.0f : 70.0f, st0 = (sp->flags & MF_HORNS9) ? 33.0f : 55.0f;
            for (int q = 0; q < nh; q++) { float a = (sp0 + q * st0) * PI_F / 180.0f; V3 rad = add3(mul3(H.X, cosf(a)), mul3(H.Z, sinf(a)));
                V3 bs = add3(H.c, add3(mul3(H.Y, 0.86f), mul3(rad, 0.5f))), tp = add3(H.c, add3(mul3(H.Y, 1.95f + (q == nh / 2 ? 0.2f : 0.0f)), add3(mul3(rad, 0.78f), mul3(H.X, -0.18f)))); cone(bs, tp, r * 0.27f, 4, h); }
        }
        if (sp->flags & MF_MONTRALS) for (int sd = -1; sd <= 1; sd += 2) cone(HP(-r * 0.1f, -r * 0.8f, sd * r * 0.5f), HP(-r * 0.7f, -r * 1.9f, sd * r * 0.7f), r * 0.32f, 5, shade(skin, 1.12f));
    }
    /* the face */
    if (face) build_face(sp, &hg, skin, hair, has_hair, g_id);
    if ((g_id == P_CLONE || g_id == P_COMMANDO) && helm_on) {                                                       /* the black neck seal under the bucket */
        V3 n0 = HP(r * 0.02f, r * 0.80f, 0), n1 = HP(-r * 0.02f, r * 1.40f, 0); float cr[3] = { r * 0.60f, r * 0.64f, r * 0.70f }; static const float CT[3] = { 0, 0.5f, 1 };
        lathe(n0, n1, 3, CT, cr, cr, NULL, v3(fw.x, fw.y, 0), 10, RGB(22, 22, 28), 1, 1);
    }
    if (sp->flags & MF_DAMAGED) {                                                           /* Vader without the helmet: the black neck collar ring stays on */
        V3 n0 = HP(r * 0.0f, r * 0.90f, 0), n1 = HP(-r * 0.02f, r * 1.55f, 0); float cr[3] = { r * 0.64f, r * 0.70f, r * 0.78f }; static const float CT[3] = { 0, 0.5f, 1 };
        lathe(n0, n1, 3, CT, cr, cr, NULL, v3(fw.x, fw.y, 0), 10, RGB(24, 24, 30), 1, 1);
        float rr[2] = { r * 0.80f, r * 0.82f }; static const float RT[2] = { 0, 1 };
        lathe(lerp3(n0, n1, 0.78f), lerp3(n0, n1, 0.96f), 2, RT, rr, rr, NULL, v3(fw.x, fw.y, 0), 10, RGB(118, 120, 132), 0, 0);
    }
    if (sp->flags & MF_BRAID) {                                                             /* padawan braid: a thin plait behind the ear, thread-wrapped, with a loose tuft */
        u32 bh = has_hair ? hair : RGB(112, 78, 46), th0 = RGB(60, 112, 218), th1 = RGB(204, 70, 44), bead = RGB(232, 200, 74);
        V3 a = HP(-r * 0.28f, r * 0.12f, r * 0.90f), e = HP(-r * 0.62f, r * 3.5f, r * 1.10f); V3 dv = sub3(e, a); float dl = sqrtf(dv.x * dv.x + dv.y * dv.y + dv.z * dv.z); if (dl > 0.01f) dv = mul3(dv, 1.0f / dl);
        const int NB = g_fast ? 5 : 9;
        for (int i = 0; i < NB; i++) { float t = (i + 0.5f) / NB; V3 c = lerp3(a, e, t); float rr0 = r * 0.19f * (1.0f - 0.32f * t), zz = (i & 1 ? 1 : -1) * rr0 * 0.30f;
            ell(add3(c, v3(0, 0, zz)), v3(rr0 * 0.92f, 0, 0), v3(0, -rr0 * 1.25f, 0), v3(0, 0, rr0), 6, 0.6f, (i & 1) ? shade(bh, 1.14f) : shade(bh, 0.80f), 0, 0.1f); }
        ring3(lerp3(a, e, 0.30f), dv, 0.45f * sc, r * 0.23f, th0); ring3(lerp3(a, e, 0.36f), dv, 0.45f * sc, r * 0.22f, th1);
        ring3(lerp3(a, e, 0.80f), dv, 0.55f * sc, r * 0.18f, th0); ring3(lerp3(a, e, 0.88f), dv, 0.45f * sc, r * 0.17f, th1);
        ell(e, v3(r * 0.13f, 0, 0), v3(0, -r * 0.13f, 0), v3(0, 0, r * 0.13f), 6, 0.6f, bead, 0, 0.2f);
        cone(e, add3(e, mul3(dv, r * 0.55f)), r * 0.13f, 4, shade(bh, 0.9f));
    }
    (void)sc;
    #undef HP
}

/* ---------------------------------------------------------------- humanoid (weapon assets, jetpack, body) lives in model_body.h */
#include "model_body.h"

/* ---------------------------------------------------------------- astromech droid */
/* R2-D2, rebuilt from the reference photos: silver dome with blue panels, camera eye and red logic display; a white drum body with the blue
   slot bars, the blue vent panel, fan and port; shoulder drums on the side legs; wedge feet with ankle cables; and (Revenge of the Sith) a rocket
   nozzle bolted to the outside of each shoulder. */
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static V3 cylp(float cx, float R, float az, float y) { return v3(cx + R * cosf(az), y, R * sinf(az)); }
static void cpanel(float cx, float R, float a0, float a1, float y0, float y1, u32 col, float bias) {
    for (int i = 0; i < 3; i++) { float p0 = a0 + (a1 - a0) * i / 3, p1 = a0 + (a1 - a0) * (i + 1) / 3;
        quad2(cylp(cx, R, p0, y0), cylp(cx, R, p1, y0), cylp(cx, R, p1, y1), cylp(cx, R, p0, y1), col, TK_FLAT, bias); }
}
static void r2_wedge(float fx, float yb, float zc, float sc, u32 col) {                    /* sloped foot: wide flat sole, narrower top */
    float L0 = 2.5f * sc, L1 = 1.1f * sc, W0 = 1.25f * sc, W1 = 0.85f * sc, H = 1.25f * sc;
    V3 b0 = v3(fx - L0 * 0.8f, yb, zc - W0), b1 = v3(fx + L0, yb, zc - W0), b2 = v3(fx + L0, yb, zc + W0), b3 = v3(fx - L0 * 0.8f, yb, zc + W0);
    V3 t0 = v3(fx - L1, yb - H, zc - W1), t1 = v3(fx + L1 * 0.55f, yb - H, zc - W1), t2 = v3(fx + L1 * 0.55f, yb - H, zc + W1), t3 = v3(fx - L1, yb - H, zc + W1);
    T(t0, t1, t2, t0, shade(col, 1.05f), TK_TWO, 0); T(t0, t2, t3, t0, shade(col, 1.05f), TK_TWO, 0);                      /* top */
    quad2(b1, b2, t2, t1, shade(col, 0.9f), TK_TWO, 0); quad2(b3, b0, t0, t3, shade(col, 0.78f), TK_TWO, 0);             /* toe and heel slopes */
    quad2(b2, b3, t3, t2, col, TK_TWO, 0); quad2(b0, b1, t1, t0, shade(col, 0.85f), TK_TWO, 0);                           /* sides */
}
static void r2_leg(int s, float sc, float R, float cx, float ysh, float base_y, const Pose *p, u32 body, u32 blue, u32 gm) {
        float dx = s ? 5.0f : -5.0f, ang = (s ? p->legF[0] : p->legB[0]) - 90.0f, fx = cx + dx * 0.5f * sc + ang * 0.05f, zc = (s ? 1 : -1) * (R + 0.95f * sc);
        V3 dr0 = v3(cx - 0.2f * sc, ysh, zc - 0.75f * sc), dr1 = v3(cx - 0.2f * sc, ysh, zc + 0.75f * sc);
        tube(dr0, dr1, 2.5f * sc, 2.5f * sc, 2.5f * sc, 2.5f * sc, 10, shade(body, 0.96f), 1, 1);                                              /* shoulder drum */
        tube(add3(dr0, v3(0, 0, (s ? 0.9f : -0.9f) * sc)), add3(dr1, v3(0, 0, (s ? 0.9f : -0.9f) * sc)), 1.2f * sc, 1.2f * sc, 1.2f * sc, 1.2f * sc, 8, gm, 1, 1);   /* hub */
        V3 top = v3(cx, ysh + 1.4f * sc, zc), knee = v3(lerpf(cx, fx, 0.55f), lerpf(ysh + 1.4f * sc, base_y - 1.4f * sc, 0.6f), zc), ank = v3(fx, base_y - 1.5f * sc, zc);
        tube(top, knee, 1.2f * sc, 0.9f * sc, 1.15f * sc, 0.85f * sc, 6, shade(body, 0.92f), 0, 0);                                          /* upper strut */
        tube(lerp3(top, knee, 0.25f), lerp3(top, knee, 0.8f), 1.3f * sc, 0.95f * sc, 1.3f * sc, 0.95f * sc, 6, blue, 0, 0);                  /* blue leg panel */
        tube(knee, ank, 1.15f * sc, 0.85f * sc, 1.35f * sc, 1.0f * sc, 6, shade(body, 0.88f), 0, 0);                                          /* lower strut */
        ellm(knee, v3(1.4f * sc, 0, 0), v3(0, -1.2f * sc, 0), v3(0, 0, 1.2f * sc), 6, 2, shade(body, 0.78f), 0, 0);                            /* knee joint */
        r2_wedge(fx, base_y + 0.6f * sc, zc, sc, shade(body, 0.92f));
        { float zo = (s ? 1 : -1) * 0.95f * sc; V3 a1 = v3(fx - 0.9f * sc, base_y - 1.5f * sc, zc + zo * 0.6f), a2 = v3(fx + 1.3f * sc, base_y + 0.2f * sc, zc + zo * 1.1f);
          tube(a1, a2, 0.22f * sc, 0.22f * sc, 0.22f * sc, 0.22f * sc, 4, RGB(20, 20, 24), 0, 0); }                                           /* ankle cable */
        /* Revenge of the Sith rocket: a nozzle bolted to the outside of the shoulder, flame straight down */
        { float zo = zc + (s ? 1 : -1) * 1.9f * sc, nx = cx - 0.3f * sc;
          box(v3(nx, ysh - 0.2f * sc, (zc + zo) * 0.5f), v3(0.9f * sc, 0, 0), v3(0, 0.6f * sc, 0), v3(0, 0, fabsf(zo - zc) * 0.5f + 0.2f * sc), gm, 0.2f);                  /* bracket */
          tube(v3(nx, ysh - 1.7f * sc, zo), v3(nx, ysh + 2.6f * sc, zo), 1.05f * sc, 1.05f * sc, 1.05f * sc, 1.05f * sc, 8, shade(body, 0.95f), 1, 1);                     /* rocket tube */
          ring3(v3(nx, ysh - 0.9f * sc, zo), v3(0, 1, 0), 0.6f * sc, 1.2f * sc, blue); ring3(v3(nx, ysh + 1.5f * sc, zo), v3(0, 1, 0), 0.5f * sc, 1.2f * sc, gm);
          V3 nz = v3(nx, ysh + 4.0f * sc, zo);
          tube(v3(nx, ysh + 2.6f * sc, zo), nz, 0.95f * sc, 0.95f * sc, 1.65f * sc, 1.65f * sc, 8, RGB(70, 74, 84), 0, 1);                                              /* bell nozzle */
          if (g_jet == 3) flame_big(add3(nz, v3(0, 0.2f, 0)), 2.3f * sc, 52.0f * sc, g_tickg, s);
          else if (g_jet) { float fl = (g_jet == 2 ? 16.0f : 3.4f) * sc * (0.88f + 0.24f * (0.5f + 0.5f * sinf(g_tickg * 0.9f + s * 2.0f)));
              flame_cone(add3(nz, v3(0, 0.2f, 0)), 1.55f * sc, fl, RGB(96, 150, 255), RGB(228, 242, 255)); } }
    }
static void build_droid(const ModelSpec *sp, const Pose *p) {
    float sc = sp->scale, lean = p->lean * 0.4f; g_dy = 0;
    u32 body = hexc(sp->col[MC_OUTFIT]), blue = hexc(sp->col[MC_ACCENT]); float bob = p->hy * 0.5f, base_y = -3.5f * sc;
    u32 dome = mixc(body, RGB(150, 158, 172), 0.38f), grime = shade(body, 0.80f), dk = RGB(34, 36, 46), gm = RGB(96, 100, 110), lens = RGB(18, 22, 40);
    float R = 5.2f * sc, tilt = lean * PI_F / 180.0f, cx = sinf(tilt) * 8 * sc, cy = base_y - 12 * sc + bob;
    float yt = cy - 3.4f * sc, yb = cy + 6.0f * sc;                                              /* body cylinder top and bottom */
    float ysh = cy - 0.4f * sc;                                                                    /* shoulder-drum height */
    g_shine = 40;
    group();
    r2_leg(0, sc, R, cx, ysh, base_y, p, body, blue, gm);                                          /* far side leg first (drawn behind the body) */
    { float fx = cx + 3.6f * sc, zc = 0.0f;                                                       /* the retractable centre leg */
      tube(v3(cx + 3.0f * sc, yb - 0.5f * sc, zc), v3(fx, base_y - 1.2f * sc, zc), 1.0f * sc, 0.8f * sc, 1.1f * sc, 0.9f * sc, 6, shade(body, 0.82f), 0, 0);
      r2_wedge(fx + 0.4f * sc, base_y + 0.6f * sc, zc, sc, shade(body, 0.86f)); }
    group();
    /* body: main drum, slightly narrower lower skirt, blue ring where the dome sits */
    tube(v3(cx, yb, 0), v3(cx, yt, 0), R, R, R, R, 12, body, 1, 0);
    tube(v3(cx, yb + 2.2f * sc, 0), v3(cx, yb, 0), R * 0.86f, R * 0.86f, R, R, 12, shade(body, 0.86f), 1, 0);                                  /* tapered lower skirt */
    ring3(v3(cx, yb - 0.1f * sc, 0), v3(0, 1, 0), 0.5f * sc, R * 1.015f, shade(body, 0.7f));                                                       /* seam */
    ring3(v3(cx, yt + 0.4f * sc, 0), v3(0, 1, 0), 0.9f * sc, R * 1.02f, shade(body, 0.74f));                                                       /* collar under the dome */
    /* dome: silver hemisphere, blue rim ring, blue radial panels, camera eye, red logic display, holoprojector, top plate */
    { Hd D; D.c = v3(cx, yt, 0); D.X = v3(R * 0.99f, 0, 0); D.Y = v3(0, -R * 0.97f, 0); D.Z = v3(0, 0, R * 0.99f);
      ellm(D.c, D.X, D.Y, D.Z, 14, 5, dome, 4, 0);
      ring3(v3(cx, yt - 0.35f * sc, 0), v3(0, 1, 0), 0.5f * sc, R * 1.03f, blue);                                                                    /* blue rim around the dome base */
      for (int i = 0; i < 6; i++) { float a0 = -1.25f + 0.5f * i; if (i == 3 || i == 4) continue; patch(&D, a0, a0 + 0.3f, 0.18f, 0.95f, 1, blue, 1.012f, 1.5f, TK_FLAT); }
      patch(&D, -1.5f, 1.5f, 0.10f, 0.16f, 6, blue, 1.012f, 1.4f, TK_FLAT);                                                                           /* blue band low on the dome */
      patch(&D, -0.34f, 0.34f, 1.18f, 1.42f, 2, blue, 1.012f, 1.6f, TK_FLAT);                                                                         /* top plate */
      patch(&D, -0.1f, 0.12f, 1.22f, 1.38f, 1, shade(dome, 1.1f), 1.014f, 1.7f, TK_FLAT);
      ellm(surf(&D, 0.5f, 0.80f, 1.0f), v3(1.5f * sc, 0, 0), v3(0, -1.5f * sc, 0), v3(0, 0, 1.5f * sc), 8, 2, blue, 5, 0.6f);                         /* camera eye housing */
      ellm(surf(&D, 0.5f, 0.80f, 1.0f), v3(1.65f * sc, 0, 0), v3(0, -1.15f * sc, 0), v3(0, 0, 1.15f * sc), 8, 2, lens, 5, 0.8f);                       /* dark lens */
      patch(&D, 1.00f, 1.26f, 0.40f, 0.62f, 1, RGB(226, 96, 96), 1.013f, 1.8f, TK_FLAT);                                                              /* red/pink logic display */
      patch(&D, 1.06f, 1.20f, 0.46f, 0.56f, 1, RGB(255, 190, 180), 1.014f, 1.9f, TK_FLAT);
      V3 hp = surf(&D, 1.7f, 0.50f, 1.0f); tube(hp, add3(hp, v3(0.4f * sc, -0.1f * sc, 0.5f * sc)), 0.55f * sc, 0.55f * sc, 0.5f * sc, 0.5f * sc, 6, gm, 0, 1);   /* holoprojector */
      patch(&D, -0.6f, -0.2f, 0.38f, 0.58f, 1, dk, 1.012f, 1.7f, TK_FLAT); }
    float Rf = R * 1.006f;                                                                         /* front-of-body panelling */
    cpanel(cx, Rf, -1.00f, 0.28f, yt + 1.25f * sc, yt + 1.95f * sc, blue, 1.5f); cpanel(cx, Rf, -0.82f, 0.12f, yt + 2.35f * sc, yt + 2.95f * sc, blue, 1.5f);   /* the two blue slot bars */
    cpanel(cx, Rf, -0.04f, 0.34f, yt + 3.40f * sc, yt + 7.00f * sc, blue, 1.5f);                                                                                    /* blue vent panel */
    for (int v = 0; v < 2; v++) { float y0 = yt + (3.7f + v * 1.7f) * sc; cpanel(cx, Rf * 1.002f, 0.02f, 0.28f, y0, y0 + 1.3f * sc, dk, 1.7f);
        for (int g = 0; g < 3; g++) cpanel(cx, Rf * 1.004f, 0.03f, 0.27f, y0 + (0.2f + g * 0.38f) * sc, y0 + (0.38f + g * 0.38f) * sc, gm, 1.8f); }                  /* vent grilles */
    for (int i = 0; i < 5; i++) cpanel(cx, Rf, -0.40f, -0.20f, yt + (3.6f + i * 0.5f) * sc, yt + (3.75f + i * 0.5f) * sc, dk, 1.6f);                                  /* data-port lights */
    cpanel(cx, Rf, 0.50f, 0.74f, yt + 1.4f * sc, yt + 5.4f * sc, shade(body, 0.9f), 1.3f);                                                                          /* tall white panel */
    cpanel(cx, Rf, -0.95f, -0.10f, yt + 3.7f * sc, yt + 5.9f * sc, shade(body, 0.93f), 1.3f);
    { V3 fc = cylp(cx, Rf * 1.004f, 0.0f, yt + 7.2f * sc); ellm(fc, v3(0.2f * sc, 0, 0), v3(0, -1.1f * sc, 0), v3(0, 0, 1.1f * sc), 8, 2, dk, 0, 0.8f); }                /* round fan at the lower left */
    cpanel(cx, Rf, -0.12f, 0.10f, yt + 7.5f * sc, yt + 7.8f * sc, gm, 1.7f);
    { V3 pc = cylp(cx, Rf * 1.004f, 1.40f, yt + 7.1f * sc); ellm(pc, v3(0.2f * sc, 0, 0), v3(0, -0.9f * sc, 0), v3(0, 0, 0.9f * sc), 6, 2, dk, 0, 0.8f); }                /* octagonal port at the lower right */
    cpanel(cx, Rf, -0.20f, 0.45f, yt + 8.3f * sc, yt + 8.7f * sc, grime, 1.4f);                                                                                     /* weathering */
    group();
    r2_leg(1, sc, R, cx, ysh, base_y, p, body, blue, gm);                                          /* near side leg and its rocket in front of the body */
    group();
    if (g_arm > 0) {                                                                                /* the tool arm: stowed except during his electric shock attacks */
        float e = (g_arm - 1) * 0.01f, L = 10.5f * sc * e, ca = cosf(0.35f), sa = sinf(0.35f);
        V3 d = v3(ca, -sa, 0), s0 = v3(cx + R * 0.80f, cy - 0.2f * sc, R * 0.52f), mid = add3(s0, v3(d.x * L * 0.5f, d.y * L * 0.5f, 0)), tp = add3(s0, v3(d.x * L, d.y * L, 0));
        box(s0, v3(1.1f * sc, 0, 0), v3(0, 1.0f * sc, 0), v3(0, 0, 1.0f * sc), RGB(60, 64, 76), 0.4f);                                       /* the hatch it slides out of */
        tube(s0, mid, 0.85f * sc, 0.85f * sc, 0.85f * sc, 0.85f * sc, 8, RGB(150, 156, 170), 1, 1);
        tube(mid, tp, 0.6f * sc, 0.6f * sc, 0.6f * sc, 0.6f * sc, 8, RGB(198, 204, 216), 1, 1);
        if (e > 0.5f) { V3 pr = add3(tp, v3(d.x * 1.5f * sc, d.y * 1.5f * sc, 0));                                                          /* two-pronged shock tip */
            tube(add3(tp, v3(0, 0, 0.45f * sc)), add3(pr, v3(0, 0, 0.45f * sc)), 0.22f * sc, 0.22f * sc, 0.16f * sc, 0.16f * sc, 5, RGB(60, 64, 76), 0, 1);
            tube(add3(tp, v3(0, 0, -0.45f * sc)), add3(pr, v3(0, 0, -0.45f * sc)), 0.22f * sc, 0.22f * sc, 0.16f * sc, 0.16f * sc, 5, RGB(60, 64, 76), 0, 1);
            float fl = 0.8f + 0.2f * sinf(g_tickg * 1.7f); ellm(add3(tp, v3(d.x * 1.0f * sc, d.y * 1.0f * sc, 0)), v3(0.8f * sc * fl, 0, 0), v3(0, -0.8f * sc * fl, 0), v3(0, 0, 0.8f * sc * fl), 6, 2, RGB(255, 246, 160), 0, 1.0f); }
    }
}

/* ---------------------------------------------------------------- Hutt */
#include "model_droids.h"
static void build_hutt(const ModelSpec *sp, const Pose *p) {
    u32 back = hexc(sp->col[MC_OUTFIT]), headc = hexc(sp->col[MC_SKIN]);
    float bob = p->hy * 0.8f, lean = p->lean * 0.32f; g_dy = 0;
    u32 belly = RGB(220, 172, 110), bellyd = RGB(186, 134, 80), armc = RGB(84, 98, 76), lipc = mixc(headc, RGB(226, 168, 110), 0.55f), mouthc = RGB(92, 28, 26), hmid = mixc(back, headc, 0.78f);
    /* long tail that curls up at the tip: olive on top, tan bands underneath (the references' ridged underside) */
    static const float TX[6] = { -6, -18, -30, -40, -47, -51 }, TY[6] = { -8, -6.2f, -4.2f, -3.4f, -5.6f, -11.5f }, TR[6] = { 9.5f, 7.6f, 5.6f, 3.8f, 2.3f, 0.8f };
    group();
    for (int i = 0; i < 5; i++) {
        V3 a0 = v3(TX[i], TY[i] + (i == 0 ? bob : 0), 0), b0 = v3(TX[i + 1], TY[i + 1], 0); u32 tc = shade(back, 1.0f - 0.045f * i);
        tube(a0, b0, TR[i], TR[i] * 1.06f, TR[i + 1], TR[i + 1] * 1.06f, 8, tc, 0, 0);
        if (i > 0) ellm(a0, v3(TR[i], 0, 0), v3(0, -TR[i], 0), v3(0, 0, TR[i] * 1.06f), 8, 2, tc, 0, 0);
        if (i < 4) for (int q = 1; q <= 2; q++) { float t = q / 3.0f; V3 c = lerp3(a0, b0, t); V3 dn = nrm3(sub3(b0, a0)); float r = (TR[i] + (TR[i + 1] - TR[i]) * t) * 1.085f;
            ring3(c, dn, 1.5f, r * 1.0f, shade(back, 0.80f - 0.03f * i)); }
        if (i < 4) ellm(v3(TX[i] - 4, TY[i] - TR[i] * 0.98f, 0), v3(1.3f, 0, 0), v3(0, -1.0f, 0), v3(0, 0, 1.5f), 5, 1, shade(back, 0.62f), 0, 0.3f);   /* warty bumps along the back */
    }
    group();
    V3 bc = v3(-3 + lean * 0.3f, -15 + bob, 0);
    ellm(bc, v3(23, 0, 0), v3(0, -15.8f, 0), v3(0, 0, 17.0f), 12, 4, back, 0, 0);
    group();
    ellm(v3(bc.x + 4.5f, bc.y + 3.2f, 0), v3(18.2f, 0, 0), v3(0, -12.8f, 0), v3(0, 0, 16.3f), 12, 4, belly, 0, 0.4f);                              /* tan belly bulging out of the olive back */
    { float cx = bc.x + 4.5f, cy = bc.y + 3.2f; static const float dxs[5] = { -11, -5, 1, 7, 13 };                                           /* fat folds: sagging bands wrapped around the belly */
      (void)dxs;
      ellm(v3(cx - 2, cy + 10.6f, 0), v3(14, 0, 0), v3(0, -3.4f, 0), v3(0, 0, 14.5f), 10, 2, shade(belly, 0.88f), 0, 0.5f); }                       /* the low belly roll */
    ellm(v3(7 + lean, -26 + bob, 0), v3(11, 0, 0), v3(0, -7.5f, 0), v3(0, 0, 14), 10, 3, shade(armc, 0.86f), 0, 0.2f);                         /* dark folded shoulder drape */
    group();
    for (int sd = -1; sd <= 1; sd += 2) {                                                                                                       /* thick arms resting on the belly */
        V3 S = v3(6 + lean, -24 + bob, sd * 12.5f), E = v3(14 + lean, -21 + bob, sd * 15.5f), Hh = v3(20 + lean, -15.5f + bob, sd * 13.0f); u32 ac = sd > 0 ? armc : shade(armc, 0.8f);
        tube(S, E, 3.8f, 3.6f, 3.1f, 3.0f, 6, ac, 0, 0); tube(E, Hh, 3.1f, 3.0f, 2.5f, 2.4f, 6, ac, 0, 0); ellm(E, v3(3.2f, 0, 0), v3(0, -3.2f, 0), v3(0, 0, 3.2f), 7, 2, ac, 0, 0);
        ellm(Hh, v3(3.6f, 0, 0), v3(0, -1.9f, 0), v3(0, 0, 3.6f), 8, 2, shade(ac, 0.92f), 0, 0);
        for (int f = -1; f <= 1; f++) cone(add3(Hh, v3(2.4f, 0.4f, f * 1.5f)), add3(Hh, v3(5.8f, 1.5f, f * 1.9f)), 0.62f, 3, RGB(52, 56, 48));
    }
    group();
    float hx = 11 + lean, hy = -33 + bob; Hd H; H.c = v3(hx, hy, 0); H.X = v3(11.5f, 0, 0); H.Y = v3(0, -9.5f, 0); H.Z = v3(0, 0, 10.5f);
    ellm(H.c, H.X, H.Y, H.Z, 12, 4, hmid, 0, 0);
    ellm(v3(hx + 2.5f, hy + 6.5f, 0), v3(9.5f, 0, 0), v3(0, -5.2f, 0), v3(0, 0, 8.8f), 10, 3, headc, 0, 0.3f);                                    /* jowls */
    ellm(v3(hx + 5.5f, hy + 9.4f, 0), v3(6.5f, 0, 0), v3(0, -3.2f, 0), v3(0, 0, 6.5f), 8, 2, shade(headc, 0.94f), 0, 0.3f);                         /* chin fold */
    for (int sd = -1; sd <= 1; sd += 2) { ellm(v3(hx + 1.0f, hy + 8.4f, sd * 6.2f), v3(4.6f, 0, 0), v3(0, -3.0f, 0), v3(0, 0, 3.6f), 6, 2, shade(headc, 0.9f), 0, 0.4f);   /* double-chin wattles */
        ellm(v3(hx - 4.5f, hy + 1.0f, sd * 9.6f), v3(3.0f, 0, 0), v3(0, -4.2f, 0), v3(0, 0, 2.2f), 6, 2, shade(hmid, 0.9f), 0, 0.4f); }   /* heavy cheek bulges */
    for (int sd = -1; sd <= 1; sd += 2) {
        float az = sd * 0.50f;
        ellm(surf(&H, az, 0.46f, 1.03f), v3(2.4f, 0, 0), v3(0, -1.5f, 0), v3(0, 0, 4.4f), 6, 2, shade(hmid, 0.9f), 0, 0.5f);                     /* heavy brow ridge */
        patch(&H, az - 0.15f, az + 0.15f, 0.20f, 0.34f, 2, RGB(236, 146, 34), 1.04f, 1.7f, TK_FLAT);                                              /* orange eyes */
        patch(&H, az - 0.03f, az + 0.03f, 0.20f, 0.34f, 1, RGB(24, 12, 10), 1.045f, 1.8f, TK_FLAT);                                               /* slit pupil */
        patch(&H, az - 0.19f, az + 0.19f, 0.33f, 0.43f, 2, shade(headc, 0.74f), 1.045f, 1.9f, TK_FLAT);                                           /* drooping lid */
        patch(&H, az - 0.17f, az + 0.17f, 0.14f, 0.19f, 2, shade(headc, 0.8f), 1.04f, 1.8f, TK_FLAT);                                             /* lower lid */
        patch(&H, sd * 0.10f - 0.035f, sd * 0.10f + 0.035f, 0.02f, 0.09f, 1, RGB(50, 24, 20), 1.04f, 1.7f, TK_FLAT);                              /* nostril slits */
        patch(&H, sd * 0.55f, sd * 0.92f, -0.15f, -0.11f, 3, shade(headc, 0.74f), 1.03f, 1.6f, TK_FLAT);                                          /* cheek crease */
    }
    for (int w = 0; w < 3; w++) patch(&H, -0.62f, 0.62f, 0.54f + w * 0.11f, 0.56f + w * 0.11f, 4, shade(hmid, 0.78f), 1.012f, 1.5f, TK_FLAT);       /* forehead folds */
    patch(&H, -0.74f, 0.74f, -0.30f, -0.17f, 6, mouthc, 1.03f, 1.7f, TK_FLAT);                                                                  /* wide mouth */
    patch(&H, -0.80f, 0.80f, -0.17f, -0.07f, 6, lipc, 1.045f, 1.2f, TK_SOLID);                                                                  /* upper lip */
    patch(&H, -0.72f, 0.72f, -0.46f, -0.30f, 6, lipc, 1.045f, 1.2f, TK_SOLID);                                                                  /* lower lip */
    group();
    if (p->hasw) { float L = p->wang >= 0 ? 11.0f : 5.0f; V3 s0 = v3(hx + 9, hy + 3.5f, 0), tp = v3(hx + 9 + L, hy + 3.5f + sinf(p->wang * PI_F / 180.0f) * 2, 0);
        tube(s0, tp, 1.5f, 1.5f, 1.3f, 1.3f, 6, RGB(210, 90, 100), 0, 1); }
}

/* ---------------------------------------------------------------- flush: transform, light, cull, sort, draw */
typedef struct { float ox, oy, k; int flip; float mr, mg, mb, wash; } Xf;
static u32 tcol(const Xf *x, u32 c) {
    float r = COL_R(c) * x->mr, g = COL_G(c) * x->mg, b = COL_B(c) * x->mb;
    if (x->wash > 0) { r += (205 - r) * x->wash; g += (228 - g) * x->wash; b += (255 - b) * x->wash; }
    return RGBA(clamp8(r), clamp8(g), clamp8(b), COL_A(c));                                                /* full 24-bit colour: no banding */
}
static void s_quad(float ax, float ay, float bx, float by, float w, u32 c) {
    float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return;
    float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f;
    gfx_trif(ax + nx, ay + ny, bx + nx, by + ny, bx - nx, by - ny, c); gfx_trif(ax + nx, ay + ny, bx - nx, by - ny, ax - nx, ay - ny, c);
}
typedef struct { float sx[3], sy[3], key; u32 col[3]; unsigned char smooth; } Dr;
static Dr dr[MAX_TR];
void model_set_fast(int fast) { g_fast = fast; }
void model_set_hd(int hd) { g_hd = hd; }
void model_set_jet(int j) { g_jet = j; }
void model_set_roll(int r) { g_roll = r; }
int model_is_fast(void) { return g_fast; }
static int g_last; int model_last_tris(void) { return g_last; }
static int g_shadow; void model_set_shadow(int on) { g_shadow = on; }
#define PITCH 0.19f
static float g_c, g_s, g_cp, g_sp;
/* world = yawed (and mirrored) model space; view = world tipped toward the camera by PITCH (the camera looks slightly down on the arena) */
static void xf3w(const Xf *x, V3 p, float *wx, float *wy, float *wz) { float px = x->flip ? -p.x : p.x; *wx = px * g_c - p.z * g_s; *wz = px * g_s + p.z * g_c; *wy = p.y + g_dy; }
static void xf3(const Xf *x, V3 p, float *vx, float *vy, float *vz) { float wx, wy, wz; xf3w(x, p, &wx, &wy, &wz); *vx = wx; *vy = wy * g_cp + wz * g_sp; *vz = wz * g_cp - wy * g_sp; }
static V3 xfn(const Xf *x, V3 n) { float px = x->flip ? -n.x : n.x; float wx = px * g_c - n.z * g_s, wz = px * g_s + n.z * g_c; return v3(wx, n.y * g_cp + wz * g_sp, wz * g_cp - n.y * g_sp); }
typedef struct { float x, y; } P2;
static int cmp_p2(const void *a, const void *b) { const P2 *p = a, *q = b; return p->x < q->x ? -1 : (p->x > q->x ? 1 : (p->y < q->y ? -1 : (p->y > q->y ? 1 : 0))); }
static float cr2(P2 o, P2 a, P2 b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); }
/* a cast shadow on the floor: every vertex is slid along the light direction onto the ground, then the outline of the result (convex hull) is filled once */
static void draw_shadow(const Xf *x) {
    static P2 pts[640], hull[1300]; int np = 0; float k = x->k;
    for (int i = 0; i < ntr && np < 600; i += 2) {
        const Tr *t = &tr[i]; if (t->kind == TK_FLAT) continue;
        float wx, wy, wz; xf3w(x, t->p[0], &wx, &wy, &wz); float h = -wy; if (h < 0) h = 0; float tt = h / 0.85f;
        pts[np].x = x->ox + (wx + 0.42f * tt) * k; pts[np].y = x->oy + (wz - 0.36f * tt) * g_sp * k; np++;
    }
    if (np < 3) return;
    qsort(pts, (size_t)np, sizeof(P2), cmp_p2); int m = 0;
    for (int i = 0; i < np; i++) { while (m >= 2 && cr2(hull[m - 2], hull[m - 1], pts[i]) <= 0) m--; hull[m++] = pts[i]; }
    for (int i = np - 2, lo = m + 1; i >= 0; i--) { while (m >= lo && cr2(hull[m - 2], hull[m - 1], pts[i]) <= 0) m--; hull[m++] = pts[i]; }
    u32 sc = tcol(x, RGBA(8, 6, 14, 78));
    for (int i = 1; i + 2 < m; i++) gfx_trif(floorf(hull[0].x), floorf(hull[0].y), floorf(hull[i].x), floorf(hull[i].y), floorf(hull[i + 1].x), floorf(hull[i + 1].y), sc);
    float rx = 7.0f * k; for (int i = 0; i < 8; i++) { float a0 = i * PI_F / 4, a1 = (i + 1) * PI_F / 4;                                     /* contact blob under the feet */
        gfx_trif(x->ox, x->oy, x->ox + cosf(a0) * rx, x->oy + sinf(a0) * rx * g_sp * 1.6f, x->ox + cosf(a1) * rx, x->oy + sinf(a1) * rx * g_sp * 1.6f, sc); }
}
/* ---- lighting environment + point lights ---- */
static inline void grade3(float *c) {                                          /* look grade: more saturation and a firmer contrast curve so lit areas glow and shadows deepen */
    float lum = 0.30f * c[0] + 0.59f * c[1] + 0.11f * c[2];
    for (int q = 0; q < 3; q++) { float v = lum + (c[q] - lum) * 1.20f; v = 128.0f + (v - 128.0f) * 1.12f; c[q] = v; }
}
static const LightEnv ENV_DEFAULT = { -0.42f, -0.58f, 0.70f, { 1.0f, 1.0f, 1.0f }, { 0.47f, 0.47f, 0.50f }, { 0.31f, 0.31f, 0.31f }, { 0.20f, 0.22f, 0.30f } };
static const LightEnv *g_env = &ENV_DEFAULT; static int g_lmode = 1;
typedef struct { float x, y, r, s, cr, cg, cb; } Lt;
#define MAX_GLT 12
static Lt glt[MAX_GLT]; static int nglt;
void model_set_env(const LightEnv *e) { g_env = e ? e : &ENV_DEFAULT; }
void model_set_lighting(int full) { g_lmode = full ? 1 : 0; }
void model_lights_clear(void) { nglt = 0; }
void model_light_add(float sx, float sy, float radius, u32 col, float strength) {
    if (nglt >= MAX_GLT || radius < 2.0f || strength < 0.02f) return; Lt *l = &glt[nglt++];
    l->x = sx; l->y = sy; l->r = radius; l->s = strength; l->cr = COL_R(col) / 255.0f; l->cg = COL_G(col) / 255.0f; l->cb = COL_B(col) / 255.0f;
}
int model_blade_color(int preset, int skin, u32 *col) {
    if (preset < 0 || preset >= MODEL_N || skin < 0 || skin > 15) return 0; const ModelSpec *sp = &MODEL_SPECS[preset][skin];
    if (sp->weapon < 1 || sp->weapon > 3) return 0; if (col) *col = hexc(sp->col[MC_BLADE]); return 1;
}
void model_glow(float cx, float cy, float r, u32 col, int a) {
    if (a <= 0 || r < 1.0f) return; if (a > 255) a = 255; u32 c0 = RGBA(COL_R(col), COL_G(col), COL_B(col), a), c1 = RGBA(COL_R(col), COL_G(col), COL_B(col), 0); const int N = 10;
    for (int i = 0; i < N; i++) { float a0 = i * 6.2831853f / N, a1 = (i + 1) * 6.2831853f / N; gfx_trig(cx, cy, c0, cx + cosf(a0) * r, cy + sinf(a0) * r, c1, cx + cosf(a1) * r, cy + sinf(a1) * r, c1); }
}
/* add the moving point lights to an accumulator at a screen position (sx, sy), view depth vz, with unit normal nv */
static void point_lights(const Lt *ll, int nl, float k, float sx, float sy, float vz, V3 nv, float *acc) {
    for (int i = 0; i < nl; i++) {
        float dx = ll[i].x - sx, dy = ll[i].y - sy, dz = (9.0f - vz) * k, d2 = dx * dx + dy * dy + dz * dz, R = ll[i].r; if (d2 >= R * R) continue;
        float d = sqrtf(d2), inv = d > 1e-3f ? 1.0f / d : 0.0f, ndl = (nv.x * dx + nv.y * dy + nv.z * dz) * inv * 0.75f + 0.25f; if (ndl <= 0) continue;
        float a = 1.0f - d / R; a = a * a * ll[i].s * ndl; acc[0] += ll[i].cr * a; acc[1] += ll[i].cg * a; acc[2] += ll[i].cb * a;
    }
}
static u32 mul3c(u32 c, float r, float g, float b) { return RGB(clamp8(COL_R(c) * r), clamp8(COL_G(c) * g), clamp8(COL_B(c) * b)); }
static void flush(const Xf *x) {
    float th = x->flip ? -YAW : YAW; g_c = cosf(th); g_s = sinf(th); g_cp = cosf(PITCH); g_sp = sinf(PITCH); float k = x->k;
    const LightEnv *E = g_lmode ? g_env : &ENV_DEFAULT; const V3 Lv = nrm3(v3(E->kx, E->ky, E->kz)); const V3 Hv = nrm3(add3(Lv, v3(0, 0, 1)));
    const float lxy = sqrtf(Lv.x * Lv.x + Lv.y * Lv.y) + 1e-4f;
    Lt ll[MAX_GLT]; int nl = 0;                                                       /* the moving lights that actually reach this fighter */
    if (g_lmode) { int cap = g_fast ? 4 : 8; float cx0 = x->ox, cy0 = x->oy - 20.0f * k;
        for (int i = 0; i < nglt && nl < cap; i++) { float dx = glt[i].x - cx0, dy = glt[i].y - cy0, rr = glt[i].r + 34.0f * k; if (dx * dx + dy * dy < rr * rr) ll[nl++] = glt[i]; } }
    if (ntr > g_maxtr) g_maxtr = ntr;
    if (g_shadow) draw_shadow(x);
    for (int g = 0; g < ngrp; g++) {
        int a = gstart[g], b = g + 1 < ngrp ? gstart[g + 1] : ntr; int m = 0;
        for (int i = a; i < b; i++) {
            const Tr *t = &tr[i]; float v[3][3]; for (int j = 0; j < 3; j++) xf3(x, t->p[j], &v[j][0], &v[j][1], &v[j][2]);
            V3 e1 = v3(v[1][0] - v[0][0], v[1][1] - v[0][1], v[1][2] - v[0][2]), e2 = v3(v[2][0] - v[0][0], v[2][1] - v[0][1], v[2][2] - v[0][2]); V3 n = cross3(e1, e2);
            if (len3(n) < 1e-5f) continue;
            if (t->kind == TK_SOLID) {
                float rx, ry, rz; xf3(x, t->ref, &rx, &ry, &rz); V3 cen = v3((v[0][0] + v[1][0] + v[2][0]) / 3 - rx, (v[0][1] + v[1][1] + v[2][1]) / 3 - ry, (v[0][2] + v[1][2] + v[2][2]) / 3 - rz);
                if (dot3(n, cen) < 0) n = mul3(n, -1.0f);
                if (n.z <= 0) continue;
            } else if (n.z < 0) n = mul3(n, -1.0f);
            Dr *d = &dr[m++]; d->smooth = t->smooth;
            if (t->smooth) {                                                       /* Gouraud: light each corner with its own normal */
                for (int j = 0; j < 3; j++) {
                    V3 nv = nrm3(xfn(x, t->n[j])); float l = dot3(nv, Lv); if (l < 0) l = 0; u32 c0;
                    if (!g_lmode) {
                        float lum = 0.40f + 0.78f * l + 0.10f * (1.0f - fabsf(nv.z)) * (nv.y < 0 ? 1.0f : 0.0f);
                        lum *= t->ao[j] * (1.0f / 255.0f); c0 = shade(t->c, lum);
                        if (t->shine) { float hh = dot3(nv, Hv); if (hh > 0) { hh = hh * hh; hh *= hh; hh *= hh; hh *= hh; float sp = hh * t->shine * (1.0f / 255.0f) * 190.0f; c0 = RGB(clamp8(COL_R(c0) + sp), clamp8(COL_G(c0) + sp), clamp8(COL_B(c0) + sp)); } }
                    } else {
                        float hemi = 0.5f - 0.5f * nv.y, pl[3] = { 0, 0, 0 }, aoF = t->ao[j] * (1.0f / 255.0f);
                        if (nl) point_lights(ll, nl, k, x->ox + v[j][0] * k, x->oy + v[j][1] * k, v[j][2], nv, pl);
                        float rim = 1.0f - (nv.z > 0 ? nv.z : 0.0f); rim *= rim; float away = 0.5f - 0.5f * (nv.x * Lv.x + nv.y * Lv.y) / lxy; rim *= away * away * 1.6f; if (rim > 1.0f) rim = 1.0f;
                        float sp = 0; if (t->shine) { float hh = dot3(nv, Hv); if (hh > 0) { hh = hh * hh; hh *= hh; hh *= hh; hh *= hh; sp = hh * t->shine * (1.0f / 255.0f) * 235.0f; } }
                        float m3[3], ch[3] = { (float)COL_R(t->c), (float)COL_G(t->c), (float)COL_B(t->c) };
                        unsigned gh = (unsigned)(i * 3 + j) * 2654435761u; gh ^= gh >> 15; float grain = 0.96f + (float)((gh >> 8) & 255) * (0.08f / 255.0f);                 /* stable per-vertex grain: wear and mottling, no shimmer */
                        for (int q = 0; q < 3; q++) { float amb = E->ground[q] + (E->sky[q] - E->ground[q]) * hemi; if (amb < 0.48f) amb = 0.48f; m3[q] = (amb + E->key[q] * 0.95f * l + pl[q]) * aoF * grain;
                            ch[q] = ch[q] * m3[q] + rim * E->rim[q] * 170.0f + sp * E->key[q] + pl[q] * 38.0f + 7.0f + E->sky[q] * 24.0f; }           /* + a small fill so dark costumes never sink into dark arenas */
                        grade3(ch); c0 = RGB(clamp8(ch[0]), clamp8(ch[1]), clamp8(ch[2]));
                    }      /* specular highlight */
                    d->col[j] = tcol(x, c0); }
            } else {
                u32 col = t->c;
                if (t->kind != TK_FLAT) {
                    n = nrm3(n); float l = dot3(n, Lv); if (l < 0) l = 0;
                    if (!g_lmode) { float lum = 0.50f + 0.62f * l; col = shade(col, lum); }
                    else {                                                         /* toon-banded key light + hemisphere ambient + point lights */
                        float q = l, hemi = 0.5f - 0.5f * n.y, pl[3] = { 0, 0, 0 };
                        if (nl) point_lights(ll, nl, k, x->ox + ((v[0][0] + v[1][0] + v[2][0]) / 3) * k, x->oy + ((v[0][1] + v[1][1] + v[2][1]) / 3) * k, (v[0][2] + v[1][2] + v[2][2]) / 3, n, pl);
                        unsigned gh = (unsigned)i * 2246822519u; gh ^= gh >> 13; float grain = 0.96f + (float)((gh >> 8) & 255) * (0.08f / 255.0f);
                        float mm[3]; for (int c3 = 0; c3 < 3; c3++) { float amb = E->ground[c3] + (E->sky[c3] - E->ground[c3]) * hemi; if (amb < 0.48f) amb = 0.48f; mm[c3] = (amb * 1.22f + E->key[c3] * 0.78f * q + pl[c3]) * grain; }
                        col = mul3c(col, mm[0], mm[1], mm[2]);
                        if (pl[0] + pl[1] + pl[2] > 0.05f) col = RGB(clamp8(COL_R(col) + pl[0] * 30.0f), clamp8(COL_G(col) + pl[1] * 30.0f), clamp8(COL_B(col) + pl[2] * 30.0f));
                    }
                }
                d->col[0] = d->col[1] = d->col[2] = tcol(x, col);
            }
            for (int j = 0; j < 3; j++) { d->sx[j] = x->ox + v[j][0] * k; d->sy[j] = x->oy + v[j][1] * k; }          /* sub-pixel vertices: no PS1-style wobble */
            d->key = (v[0][2] + v[1][2] + v[2][2]) / 3.0f + t->bias;
        }
        for (int i = 1; i < m; i++) { Dr key = dr[i]; int j = i - 1; while (j >= 0 && dr[j].key > key.key) { dr[j + 1] = dr[j]; j--; } dr[j + 1] = key; }       /* far to near */
        for (int i = 0; i < m; i++) {
            if (dr[i].smooth) gfx_trig(dr[i].sx[0], dr[i].sy[0], dr[i].col[0], dr[i].sx[1], dr[i].sy[1], dr[i].col[1], dr[i].sx[2], dr[i].sy[2], dr[i].col[2]);
            else gfx_trif(dr[i].sx[0], dr[i].sy[0], dr[i].sx[1], dr[i].sy[1], dr[i].sx[2], dr[i].sy[2], dr[i].col[0]);
        }
    }
    for (int i = 0; i < nbl; i++) {                                                   /* lightsaber blades: soft halo, coloured core, white centre */
        float ax, ay, az, bx, by, bz; xf3(x, bl[i].a, &ax, &ay, &az); xf3(x, bl[i].b, &bx, &by, &bz);
        float sx0 = floorf(x->ox + ax * k + 0.5f), sy0 = floorf(x->oy + ay * k + 0.5f), sx1 = floorf(x->ox + bx * k + 0.5f), sy1 = floorf(x->oy + by * k + 0.5f); u32 c = bl[i].c;
        if (g_lmode) { float gr = 7.5f * bl[i].w * k; u32 gc = tcol(x, c); model_glow((sx0 + sx1) * 0.5f, (sy0 + sy1) * 0.5f, gr * 1.9f, gc, 70); model_glow(sx1, sy1, gr * 1.2f, gc, 90); model_glow(sx0 + (sx1 - sx0) * 0.2f, sy0 + (sy1 - sy0) * 0.2f, gr, gc, 70); }
        s_quad(sx0, sy0, sx1, sy1, fmaxf(5.2f * bl[i].w * k * 0.9f, 3.0f), tcol(x, RGBA(COL_R(c), COL_G(c), COL_B(c), 95)));
        s_quad(sx0, sy0, sx1, sy1, fmaxf(3.0f * bl[i].w * k * 0.9f, 2.0f), tcol(x, c));
        s_quad(sx0, sy0, sx1, sy1, fmaxf(1.3f * bl[i].w * k, 1.0f), tcol(x, RGB(255, 255, 255)));
    }
}

#include "props.h"

/* ---------------------------------------------------------------- public API */
int model_count(void) { return MODEL_N; }
int model_peak_tris(void) { return g_maxtr; }
const Pose *model_pose(int preset, int frame) {
    int t = MODEL_SPECS[preset][0].body == 2 ? 2 : (MODEL_SPECS[preset][0].weapon == 4 ? 1 : 0);
    if (frame < 0) frame = 0; if (frame >= FR_COUNT) frame = 0; return &MODEL_POSES[t][frame];
}
void model_pose_ease(Pose *c, const Pose *t, float f) {
    #define E(a) c->a += (t->a - c->a) * f
    E(lean); E(htilt); E(hx); E(hy); E(wang); E(wind);
    for (int i = 0; i < 2; i++) { c->armF[i] = (short)lroundf(c->armF[i] + (t->armF[i] - c->armF[i]) * f); c->armB[i] = (short)lroundf(c->armB[i] + (t->armB[i] - c->armB[i]) * f);
                                  c->legF[i] = (short)lroundf(c->legF[i] + (t->legF[i] - c->legF[i]) * f); c->legB[i] = (short)lroundf(c->legB[i] + (t->legB[i] - c->legB[i]) * f); }
    c->hasw = t->hasw; c->whand = t->whand;
    #undef E
}
void model_draw(int preset, int skin, int cut, const Pose *pose, int x, int foot_y, float k, int flip, u32 tint, int tick) {
    g_tickg = tick;
    if (preset < 0 || preset >= MODEL_N || skin < 0 || skin > 15) return;
    g_id = preset; const ModelSpec *sp = &MODEL_SPECS[preset][skin]; ntr = 0; ngrp = 0; nbl = 0; g_dy = 0;
    Sk sk; Xf xf; xf.ox = (float)x; xf.oy = (float)foot_y; xf.k = k; xf.flip = flip; xf.mr = xf.mg = xf.mb = 1.0f; xf.wash = 0;
    if (tint != RGB(255, 255, 255) && COL_R(tint) + COL_G(tint) + COL_B(tint) < 750) { xf.mr = COL_R(tint) / 255.0f; xf.mg = COL_G(tint) / 255.0f; xf.mb = COL_B(tint) / 255.0f; }
    if (COL_A(tint) < 250) xf.wash = (255 - COL_A(tint)) / 255.0f * 0.8f;
    if (sp->body == 1) build_droid(sp, pose);
    else if (sp->body == 2) build_hutt(sp, pose);
    else if (sp->body == 3) build_deka(sp, pose);
    else if (sp->body == 4) { Sk s4; skeleton(sp, pose, &s4); g_dy = s4.dy; build_b1(sp, &s4, pose, tick, cut); }
    else if (sp->body == 5) { Sk s5; skeleton(sp, pose, &s5); g_dy = s5.dy; build_b2(sp, &s5, pose, tick, cut); }
    else { skeleton(sp, pose, &sk); g_dy = sk.dy; build_humanoid(sp, &sk, pose, tick, cut); }
    g_last = ntr; flush(&xf);
}
void model_weapon_preview(int is_saber, int kind, int x, int y, float k, u32 col) {
    g_id = 0; ntr = 0; ngrp = 0; nbl = 0; g_dy = 0; Xf xf; xf.ox = (float)x; xf.oy = (float)y; xf.k = k; xf.flip = 0; xf.mr = xf.mg = xf.mb = 1.0f; xf.wash = 0;
    group(); V3 h = v3(0, 0, 0), d = v3(1, 0, 0);
    if (is_saber) { saber_hilt(h, d, kind); (void)col; } else blaster(h, d, kind, kind == 13);
    g_last = ntr; flush(&xf);
}
void model_draw_frame(int preset, int skin, int cut, int frame, int x, int foot_y, float k, int flip, u32 tint, int tick) {
    model_draw(preset, skin, cut, model_pose(preset, frame), x, foot_y, k, flip, tint, tick);
}
void model_head(int preset, int skin, const Pose *pose, float *hx, float *hy, float *hr) {
    const ModelSpec *sp = &MODEL_SPECS[preset][skin];
    if (sp->body == 1) { *hx = 0; *hy = -14; *hr = 5.2f; return; }
    if (sp->body == 2) { *hx = 9 * cosf(YAW); *hy = -31; *hr = 9.0f; return; }
    if (sp->body == 3) { *hx = 4.0f * sp->scale * cosf(YAW); *hy = -22.0f * sp->scale; *hr = 6.0f * sp->scale; return; }
    Sk sk; skeleton(sp, pose, &sk); *hx = sk.head.x * cosf(YAW); *hy = sk.head.y + sk.dy; *hr = sk.headr;
}

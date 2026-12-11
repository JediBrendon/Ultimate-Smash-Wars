/* model_body.h - the humanoid builder (included by model.c): anatomy, clothing, armour, heads, the weapon asset library and the jetpack.
   Everything is built from the primitives in model.c (tube, ell, ellm, box, patch...) into the shared triangle list. */

/* ================================================================ weapon assets */
/* lightsaber hilts: 0 plain, 1 Vader, 2 Anakin (alloy, black rubber ribs), 3 Dooku curved, 4 Kylo cross-guard, 5 Mace (electrum), 6 short, 7 Maul double, 8 Ahsoka reverse short, 9 grey,
   10 Luke, 11 Obi-Wan (polished, ridged, notched choke), 12 Qui-Gon (plain black ridged), 13 Rey (repaired Skywalker hilt: strap + weld), 14 Yoda (studded chrome),
   15 Ventress (curved + guard), 16 Revan (bronze and gold), 17 Ezra (blaster grip), 18 Palpatine (silver and black), 19 Maul single */
static V3 saber_hilt(V3 h, V3 d, int st) {
    static const float LEN[20] = { 3.8f, 4.0f, 4.0f, 4.0f, 4.0f, 4.8f, 2.6f, 6.0f, 2.6f, 3.6f, 4.6f, 4.2f, 4.4f, 4.6f, 2.8f, 3.4f, 4.2f, 4.0f, 3.8f, 4.6f },
                       RG[20] = { 0.8f, 0.95f, 0.78f, 0.8f, 0.85f, 0.9f, 0.7f, 0.8f, 0.7f, 0.8f, 0.82f, 0.8f, 0.76f, 0.82f, 0.72f, 0.72f, 0.84f, 0.8f, 0.74f, 0.8f };
    static const unsigned char RIBS[20] = { 3, 5, 5, 3, 2, 4, 2, 4, 2, 3, 5, 5, 6, 4, 0, 3, 4, 3, 4, 4 };
    u32 metal[20] = { RGB(176, 178, 190), RGB(70, 70, 80), RGB(190, 194, 204), RGB(170, 160, 150), RGB(120, 124, 136), RGB(200, 176, 118), RGB(176, 178, 190), RGB(96, 96, 108), RGB(176, 178, 190), RGB(150, 150, 160),
                      RGB(196, 198, 208), RGB(224, 228, 236), RGB(150, 152, 160), RGB(184, 186, 196), RGB(206, 210, 222), RGB(130, 108, 116), RGB(176, 140, 86), RGB(150, 150, 160), RGB(190, 194, 206), RGB(96, 96, 108) };
    u32 grip[20] = { RGB(58, 58, 68), RGB(22, 22, 26), RGB(24, 24, 28), RGB(44, 36, 30), RGB(36, 36, 44), RGB(52, 40, 34), RGB(58, 58, 68), RGB(30, 30, 36), RGB(58, 58, 68), RGB(60, 60, 70),
                     RGB(24, 24, 28), RGB(26, 26, 30), RGB(26, 26, 30), RGB(26, 26, 30), RGB(190, 194, 206), RGB(36, 26, 30), RGB(72, 48, 32), RGB(46, 46, 54), RGB(26, 26, 32), RGB(30, 30, 36) };
    u32 acc[20] = { RGB(210, 60, 50), RGB(200, 40, 40), RGB(210, 60, 50), RGB(180, 60, 50), RGB(230, 70, 40), RGB(190, 70, 160), RGB(210, 60, 50), RGB(200, 40, 40), RGB(210, 60, 50), RGB(210, 60, 50),
                    RGB(210, 60, 50), RGB(70, 120, 220), RGB(70, 190, 90), RGB(210, 60, 50), RGB(40, 40, 46), RGB(200, 50, 60), RGB(220, 190, 90), RGB(230, 150, 40), RGB(190, 40, 40), RGB(200, 40, 40) };
    float L = LEN[st], rg = RG[st]; V3 pm = sub3(h, mul3(d, L * 0.5f)), gs = sub3(h, mul3(d, L * 0.42f)), ge = add3(h, mul3(d, L * 0.22f)), em = add3(h, mul3(d, L * 0.5f));
    V3 pp = perp2(d);
    if (st == 3 || st == 15) { float bw = st == 3 ? 0.62f : 0.45f; V3 m1 = add3(lerp3(gs, ge, 0.34f), mul3(pp, -bw)), m2 = add3(lerp3(gs, ge, 0.68f), mul3(pp, -bw)); tube(gs, m1, rg, rg, rg, rg, 7, grip[st], 0, 0); tube(m1, m2, rg, rg, rg, rg, 7, grip[st], 0, 0); tube(m2, ge, rg, rg, rg * 1.05f, rg * 1.05f, 7, grip[st], 0, 0); }
    else tube(gs, ge, rg, rg, rg, rg, 7, grip[st], 0, 0);
    int nr = RIBS[st];
    for (int i = 0; i < nr; i++) { V3 c = lerp3(gs, ge, 0.12f + i * (0.76f / (nr > 1 ? nr - 1 : 1))); ring3(c, d, 0.3f, rg * 1.2f, st == 1 ? RGB(120, 120, 130) : metal[st]); }   /* ribs */
    V3 pe = add3(pm, mul3(d, L * 0.1f));
    tube(pm, pe, rg * 1.25f, rg * 1.25f, rg * 1.25f, rg * 1.25f, 7, metal[st], 1, 1);                                                                        /* pommel */
    ellm(sub3(pm, mul3(d, 0.2f)), mul3(d, rg * 0.6f), mul3(pp, rg * 1.0f), v3(0, 0, rg * 1.0f), 6, 3, shade(metal[st], 0.8f), 0, 0.3f);                    /* pommel cap */
    ring3(lerp3(pe, gs, 0.5f), d, 0.4f, rg * 1.3f, metal[st]);                                                                                               /* lower collar */
    tube(ge, lerp3(ge, em, 0.55f), rg * 1.15f, rg * 1.15f, rg * 1.4f, rg * 1.4f, 7, metal[st], 0, 0);                                                       /* flared emitter shroud */
    tube(lerp3(ge, em, 0.55f), em, rg * 1.4f, rg * 1.4f, rg * 1.05f, rg * 1.05f, 7, shade(metal[st], 0.82f), 0, 1);
    ring3(lerp3(ge, em, 0.5f), d, 0.3f, rg * 1.5f, shade(metal[st], 1.1f));
    box(add3(lerp3(gs, ge, 0.55f), mul3(pp, rg * 1.1f)), mul3(d, 0.45f), mul3(pp, 0.3f), v3(0, 0, 0.35f), acc[st], 0.3f);                                   /* activation switch */
    box(add3(lerp3(gs, ge, 0.25f), mul3(pp, rg * 1.15f)), mul3(d, 0.3f), mul3(pp, 0.22f), v3(0, 0, 0.3f), shade(metal[st], 0.7f), 0.3f);                    /* clip */
    if (st == 4) { V3 g = lerp3(ge, em, 0.4f); tube(sub3(g, v3(0, 0, 2.0f)), add3(g, v3(0, 0, 2.0f)), 0.5f, 0.5f, 0.5f, 0.5f, 5, metal[st], 1, 1); }       /* cross-guard emitters */
    if (st == 7) { tube(h, sub3(h, mul3(d, L * 0.5f)), rg * 1.15f, rg * 1.15f, rg * 1.15f, rg * 1.15f, 7, metal[st], 0, 1); ring3(h, d, 0.5f, rg * 1.5f, RGB(120, 120, 130));
                   ring3(lerp3(h, em, 0.5f), d, 0.4f, rg * 1.5f, RGB(170, 30, 30)); ring3(lerp3(h, pm, 0.5f), d, 0.4f, rg * 1.5f, RGB(170, 30, 30)); }
    /* ---- per-character details (text sources: Skywalker hilt = black rubber ribbing; Obi-Wan RotS = slim, polished, ridged grip, notched choke by the emitter; Yoda = studded chrome grip,
       black trim; Qui-Gon = plain black ridged grip; Mace = electrum finish; Kylo = side vents and crossguard; Rey's repaired hilt = weld marks and a leather strap) */
    V3 gm = lerp3(gs, ge, 0.5f), zz = v3(0, 0, 1);
    if (st == 1) { V3 cb = add3(gm, mul3(pp, rg * 1.35f)); box(cb, mul3(d, 0.95f), mul3(pp, 0.5f), mul3(zz, 0.55f), RGB(46, 46, 54), 0.3f);                       /* Vader control box + buttons */
                   box(add3(add3(cb, mul3(pp, 0.5f)), mul3(d, -0.5f)), mul3(d, 0.2f), mul3(pp, 0.14f), mul3(zz, 0.2f), RGB(210, 40, 40), 0.3f);
                   box(add3(cb, mul3(pp, 0.5f)), mul3(d, 0.2f), mul3(pp, 0.14f), mul3(zz, 0.2f), RGB(24, 24, 28), 0.3f);
                   box(add3(add3(cb, mul3(pp, 0.5f)), mul3(d, 0.5f)), mul3(d, 0.2f), mul3(pp, 0.14f), mul3(zz, 0.2f), RGB(190, 192, 204), 0.3f); }
    if (st == 2 || st == 10) { V3 cb = add3(lerp3(gs, ge, 0.62f), mul3(pp, rg * 1.2f)); box(cb, mul3(d, 0.7f), mul3(pp, 0.35f), mul3(zz, 0.42f), shade(metal[st], 0.72f), 0.3f); box(add3(cb, mul3(pp, 0.35f)), mul3(d, 0.16f), mul3(pp, 0.1f), mul3(zz, 0.16f), acc[st], 0.3f); }
    if (st == 11) { V3 c1 = lerp3(ge, gs, 0.12f); ring3(c1, d, 0.18f, rg * 1.08f, RGB(14, 14, 18)); ring3(add3(c1, mul3(d, 0.42f)), d, 0.28f, rg * 1.3f, metal[st]); ring3(sub3(c1, mul3(d, 0.42f)), d, 0.28f, rg * 1.3f, metal[st]); }   /* notched choke */
    if (st == 12) ring3(lerp3(ge, em, 0.2f), d, 0.25f, rg * 1.2f, RGB(30, 30, 34));
    if (st == 13) { ring3(gm, d, 1.5f, rg * 1.26f, RGB(122, 86, 54)); ring3(add3(gm, mul3(d, 0.45f)), d, 0.16f, rg * 1.32f, RGB(86, 58, 36)); ring3(sub3(gm, mul3(d, 0.45f)), d, 0.16f, rg * 1.32f, RGB(86, 58, 36));  /* leather strap over the weld */
                    ellm(add3(gm, mul3(pp, rg * 1.2f)), mul3(d, 0.35f), mul3(pp, 0.2f), mul3(zz, 0.3f), 5, 3, RGB(40, 34, 32), 0, 0.3f); ellm(sub3(gm, mul3(pp, rg * 1.2f)), mul3(d, 0.3f), mul3(pp, 0.2f), mul3(zz, 0.3f), 5, 3, RGB(40, 34, 32), 0, 0.3f); }
    if (st == 14) { for (int q = 0; q < 4; q++) { V3 c = lerp3(gs, ge, 0.18f + q * 0.21f); box(add3(c, mul3(pp, rg * 1.12f)), mul3(d, 0.14f), mul3(pp, 0.1f), mul3(zz, 0.14f), RGB(236, 238, 246), 0.3f);
                                                    box(sub3(c, mul3(pp, rg * 1.12f)), mul3(d, 0.14f), mul3(pp, 0.1f), mul3(zz, 0.14f), RGB(236, 238, 246), 0.3f); }
                    ring3(pm, d, 0.5f, rg * 1.3f, RGB(20, 20, 24)); ring3(lerp3(ge, em, 0.55f), d, 0.3f, rg * 1.45f, RGB(20, 20, 24)); }
    if (st == 4) { V3 g = lerp3(ge, em, 0.4f); for (int q = -1; q <= 1; q += 2) for (int w = 0; w < 3; w++) box(add3(g, v3(0, 0, q * (1.1f + w * 0.55f))), mul3(d, 0.32f), mul3(pp, 0.62f), mul3(zz, 0.14f), RGB(16, 16, 20), 0.3f);   /* crossguard vents */
                   tube(add3(lerp3(gs, ge, 0.2f), mul3(pp, rg * 1.0f)), add3(lerp3(gs, ge, 0.8f), mul3(pp, rg * 1.0f)), 0.14f, 0.14f, 0.14f, 0.14f, 4, RGB(184, 112, 60), 0, 0); }          /* exposed wiring */
    if (st == 5) { ring3(add3(pm, mul3(d, L * 0.22f)), d, 0.3f, rg * 1.22f, RGB(150, 120, 70)); ring3(lerp3(ge, em, 0.2f), d, 0.3f, rg * 1.3f, RGB(150, 120, 70)); }
    if (st == 15) { tube(lerp3(gs, ge, 0.75f), add3(lerp3(ge, em, 0.2f), mul3(pp, rg * 1.7f)), 0.2f, 0.2f, 0.14f, 0.14f, 4, metal[st], 0, 0); ring3(pm, d, 0.4f, rg * 1.3f, RGB(200, 50, 60)); }   /* Ventress: curved hilt with a small guard */
    if (st == 16) { for (int q = 0; q < 3; q++) ring3(lerp3(gs, ge, 0.2f + q * 0.3f), d, 0.22f, rg * 1.3f, RGB(220, 190, 90));
                    for (int q = -1; q <= 1; q += 2) box(add3(lerp3(ge, em, 0.15f), mul3(zz, q * rg * 1.3f)), mul3(d, 0.5f), mul3(pp, 0.2f), mul3(zz, 0.35f), RGB(220, 190, 90), 0.3f); }
    if (st == 17) { V3 g0 = add3(lerp3(gs, ge, 0.45f), mul3(pp, rg * 0.9f)); V3 g1 = add3(add3(lerp3(gs, ge, 0.35f), mul3(pp, 3.2f)), mul3(d, -0.5f));        /* Ezra: blaster grip under the barrel */
                    tube(g0, g1, 0.62f, 0.58f, 0.56f, 0.52f, 6, RGB(60, 52, 46), 0, 1); tube(add3(g0, mul3(d, 1.1f)), add3(g1, mul3(d, 1.1f)), 0.14f, 0.14f, 0.14f, 0.14f, 4, RGB(40, 40, 46), 0, 0);
                    box(sub3(lerp3(ge, em, 0.5f), mul3(pp, rg * 1.35f)), mul3(d, 0.35f), mul3(pp, 0.25f), mul3(zz, 0.2f), RGB(40, 40, 46), 0.3f); }
    if (st == 18) { ring3(lerp3(ge, em, 0.25f), d, 0.3f, rg * 1.35f, RGB(170, 36, 36)); ring3(add3(pm, mul3(d, L * 0.2f)), d, 0.26f, rg * 1.3f, RGB(170, 36, 36)); }     /* Palpatine: silver body, black grip, dark-red bands */
    if (st == 19) { ring3(lerp3(ge, em, 0.3f), d, 0.34f, rg * 1.5f, RGB(170, 30, 30)); ring3(lerp3(pm, gs, 0.45f), d, 0.34f, rg * 1.5f, RGB(170, 30, 30)); ring3(lerp3(gs, ge, 0.5f), d, 0.3f, rg * 1.35f, RGB(150, 150, 160)); }   /* one half of Maul's staff */
    return em;
}
#define IS_CLONEARM (g_id == P_CLONE || g_id == P_COMMANDO)
/* blasters: 0 DL-44, 1 E-11, 2 DC-15A, 3 Westar-34 (silver), 4 EE-3, 5 bowcaster, 6 sporting pistol (Defender), 7 scoped long rifle, 8 rotary repeater, 9 spear, 10 DC-17 pistol,
   11 DT-12 heavy pistol, 12 X-30 Lancer, 13 F-11D (chrome), 14 DLT-20A rifle, 15 MK sniper (Fennec), 16 Amban phase-pulse (Mando) */
static void blaster(V3 h, V3 d, int kind, int chrome) {
    V3 p = perp2(d), z = v3(0, 0, 1); u32 dk = chrome ? RGB(196, 200, 212) : RGB(48, 50, 60), md = chrome ? RGB(232, 234, 244) : RGB(86, 88, 100), lt = RGB(150, 152, 166), wd = RGB(112, 76, 48), bk = RGB(24, 24, 30);
    #define PT(x, y) add3(h, add3(mul3(d, (x)), mul3(p, (y))))
    #define BX(x, y, hx, hy, hz, c) box(PT(x, y), mul3(d, hx), mul3(p, hy), mul3(z, hz), c, 0.3f)
    #define TB(x0, y0, x1, y1, r0, r1, n, c) tube(PT(x0, y0), PT(x1, y1), r0, r0, r1, r1, n, c, 0, 1)
    #define RGN(x, y, r, l, c) ring3(PT(x, y), d, l, r, c)
    #define EL(x, y, rx, ry, rz, c) ellm(PT(x, y), mul3(d, rx), mul3(p, ry), mul3(z, rz), 8, 4, c, 0, 0.3f)
    switch (kind) {
    case 0: /* DL-44: boxy receiver, long jacketed barrel, rear scope, magazine ahead of the trigger */
        BX(2.4f, -0.2f, 2.7f, 0.95f, 0.8f, md); TB(5.0f, -0.4f, 11.2f, -0.4f, 0.55f, 0.48f, 7, dk); TB(5.0f, -0.4f, 8.0f, -0.4f, 0.85f, 0.85f, 7, md); RGN(11.3f, -0.4f, 0.7f, 0.5f, bk);
        BX(10.2f, -1.1f, 0.25f, 0.4f, 0.2f, dk); TB(0.4f, -1.7f, 4.6f, -1.7f, 0.5f, 0.5f, 7, lt); RGN(4.7f, -1.7f, 0.65f, 0.4f, dk); BX(3.2f, 1.2f, 0.85f, 0.85f, 0.65f, lt);
        TB(0.5f, 0.6f, -0.3f, 3.4f, 0.58f, 0.52f, 6, wd); BX(1.6f, 1.6f, 0.9f, 0.12f, 0.35f, dk); BX(-2.4f, -0.1f, 0.9f, 0.7f, 0.5f, dk); BX(6.5f, -0.1f, 0.5f, 0.5f, 0.9f, bk); break;
    case 1: case 13: /* E-11 / F-11D: finned barrel shroud, side magazine, top scope, folding stock */
        BX(3.0f, 0.0f, 4.0f, 0.95f, 0.8f, md); TB(7.0f, -0.1f, 11.8f, -0.1f, 0.72f, 0.66f, 8, dk); for (int q = 0; q < 4; q++) RGN(7.6f + q * 1.0f, -0.1f, 0.85f, 0.3f, lt); TB(11.8f, -0.1f, 12.9f, -0.1f, 0.4f, 0.32f, 6, bk);
        BX(-3.8f, 0.2f, 2.2f, 0.75f, 0.55f, dk); BX(-6.0f, 0.4f, 0.4f, 1.2f, 0.55f, dk); BX(2.2f, 1.7f, 0.9f, 1.1f, 0.65f, lt); TB(0.4f, 0.6f, -0.2f, 3.2f, 0.55f, 0.5f, 6, dk);
        TB(1.6f, -1.6f, 6.4f, -1.6f, 0.55f, 0.55f, 8, kind == 13 ? lt : dk); RGN(6.5f, -1.6f, 0.75f, 0.4f, bk); BX(8.6f, -1.1f, 0.4f, 0.3f, 0.25f, dk); BX(5.0f, 0.9f, 1.0f, 0.1f, 0.9f, shade(md, 0.7f)); break;
    case 2: /* DC-15A: long slim barrel with vents, top rail and sight, big grip, rear stock */
        BX(3.2f, 0.0f, 4.6f, 1.0f, 0.85f, md); TB(7.8f, -0.2f, 15.0f, -0.2f, 0.7f, 0.55f, 8, dk); for (int q = 0; q < 3; q++) RGN(9.0f + q * 1.8f, -0.2f, 0.9f, 0.4f, lt); RGN(15.1f, -0.2f, 0.7f, 0.5f, bk);
        BX(-3.9f, 0.3f, 2.5f, 0.95f, 0.7f, dk); BX(-6.4f, 0.5f, 0.35f, 1.4f, 0.7f, shade(dk, 1.3f)); BX(5.0f, -1.3f, 2.3f, 0.22f, 0.3f, lt); BX(1.2f, -1.4f, 0.4f, 0.55f, 0.3f, dk);
        TB(0.7f, 0.7f, 0.0f, 3.6f, 0.6f, 0.55f, 7, dk); BX(5.4f, 1.3f, 1.5f, 0.7f, 0.55f, lt); TB(7.2f, 1.2f, 9.6f, 1.2f, 0.35f, 0.3f, 6, lt); break;
    case 3: /* Westar-34: flared silver pistol with a long top barrel */
        BX(2.4f, 0.0f, 3.0f, 0.85f, 0.65f, md); TB(5.2f, -0.3f, 9.6f, -0.3f, 0.5f, 0.4f, 8, dk); RGN(9.7f, -0.3f, 0.55f, 0.4f, bk); BX(1.8f, -1.0f, 1.8f, 0.25f, 0.35f, lt);
        TB(0.3f, 0.6f, -0.3f, 3.2f, 0.56f, 0.5f, 6, dk); for (int q = 0; q < 3; q++) BX(3.4f + q * 0.7f, 0.1f, 0.2f, 0.9f, 0.7f, shade(md, 0.6f)); EL(5.4f, 0.0f, 0.8f, 0.9f, 0.7f, md); break;
    case 4: /* EE-3 carbine: short, lightweight, heavily shrouded barrel, pistol grip, solid shoulder stock, optical sight; Fett's has a shiny barrel */
        BX(3.0f, 0.0f, 3.8f, 1.0f, 0.8f, md); TB(6.2f, -0.1f, 10.6f, -0.1f, 0.98f, 0.88f, 9, lt); for (int q = 0; q < 3; q++) RGN(6.9f + q * 1.2f, -0.1f, 1.08f, 0.3f, dk); TB(10.6f, -0.1f, 11.8f, -0.1f, 0.42f, 0.36f, 6, bk); RGN(11.9f, -0.1f, 0.5f, 0.3f, bk);
        BX(-3.4f, 0.3f, 2.6f, 0.9f, 0.6f, wd); BX(-5.8f, 0.8f, 0.4f, 1.4f, 0.6f, wd); BX(-4.2f, -0.6f, 1.8f, 0.3f, 0.45f, shade(wd, 0.8f));
        TB(1.2f, -1.6f, 6.2f, -1.6f, 0.58f, 0.58f, 8, dk); RGN(6.3f, -1.6f, 0.78f, 0.4f, lt); RGN(1.1f, -1.6f, 0.72f, 0.4f, lt); TB(0.5f, 0.7f, -0.1f, 3.4f, 0.56f, 0.5f, 6, dk); BX(5.0f, 1.3f, 0.9f, 0.7f, 0.5f, dk); break;
    case 5: /* bowcaster: crossbow built on a stormtrooper blaster frame and power pack, two bow limbs ending in polarizing orbs, automatic cocking channel */
        BX(2.8f, 0.0f, 4.4f, 1.1f, 0.9f, md); BX(-3.0f, 0.2f, 2.2f, 0.9f, 0.7f, dk); BX(0.8f, 1.7f, 0.7f, 1.6f, 0.6f, dk); BX(4.4f, 1.3f, 1.2f, 0.7f, 0.6f, lt); TB(0.6f, 0.7f, 0.0f, 3.2f, 0.58f, 0.52f, 6, dk);
        for (int sd = -1; sd <= 1; sd += 2) { V3 a = PT(6.4f, 0), b = add3(a, add3(mul3(d, 1.4f), mul3(z, 2.4f * sd))), c2 = add3(b, add3(mul3(d, 0.8f), mul3(z, 2.6f * sd)));
            tube(a, b, 0.6f, 0.6f, 0.5f, 0.5f, 6, dk, 0, 0); tube(b, c2, 0.5f, 0.5f, 0.4f, 0.4f, 6, dk, 0, 1); ellm(add3(c2, mul3(z, 0.5f * sd)), mul3(d, 0.95f), mul3(p, 0.95f), mul3(z, 0.95f), 10, 4, lt, 0, 0.3f); }
        tube(add3(PT(7.8f, 0), mul3(z, 5.4f)), add3(PT(7.8f, 0), mul3(z, -5.4f)), 0.12f, 0.12f, 0.12f, 0.12f, 4, RGB(224, 214, 184), 0, 0); TB(3.0f, -0.9f, 10.4f, -0.9f, 0.32f, 0.26f, 5, lt);
        RGN(3.6f, 0.0f, 1.25f, 0.4f, lt); RGN(5.6f, 0.0f, 1.25f, 0.4f, lt); break;
    case 6: /* sporting pistol: slim receiver, long thin barrel, wooden grip */
        BX(1.8f, -0.1f, 2.5f, 0.7f, 0.5f, md); TB(4.2f, -0.4f, 10.8f, -0.4f, 0.34f, 0.28f, 7, dk); RGN(10.9f, -0.4f, 0.42f, 0.4f, bk); TB(0.3f, 0.5f, -0.3f, 3.0f, 0.5f, 0.46f, 6, wd);
        BX(2.8f, -0.9f, 0.9f, 0.2f, 0.3f, lt); EL(1.0f, 0.9f, 0.7f, 0.5f, 0.45f, dk); RGN(6.0f, -0.4f, 0.5f, 0.3f, lt); break;
    case 7: /* scoped long rifle */
        BX(3.6f, 0.0f, 4.8f, 0.95f, 0.7f, md); TB(8.4f, -0.1f, 17.0f, -0.1f, 0.5f, 0.38f, 7, dk); RGN(17.1f, -0.1f, 0.55f, 0.6f, bk); BX(-4.0f, 0.3f, 2.6f, 0.9f, 0.6f, dk); BX(-6.4f, 0.6f, 0.35f, 1.3f, 0.6f, dk);
        TB(1.4f, -1.7f, 6.6f, -1.7f, 0.62f, 0.62f, 8, lt); RGN(6.7f, -1.7f, 0.85f, 0.5f, dk); RGN(1.3f, -1.7f, 0.72f, 0.5f, dk); BX(2.2f, -1.1f, 0.2f, 0.7f, 0.25f, dk); BX(5.6f, -1.1f, 0.2f, 0.7f, 0.25f, dk);
        TB(0.5f, 0.7f, -0.2f, 3.4f, 0.58f, 0.5f, 6, dk); BX(5.4f, 1.1f, 1.3f, 0.6f, 0.5f, lt); TB(9.6f, 0.6f, 9.0f, 2.6f, 0.2f, 0.18f, 4, lt); TB(9.6f, 0.6f, 10.2f, 2.6f, 0.2f, 0.18f, 4, lt); break;
    case 8: { /* rotary repeater: six barrels in a housing, carry handle, drum feed */
        BX(2.6f, 0.0f, 3.6f, 1.5f, 1.4f, md); TB(5.8f, 0.0f, 6.4f, 0.0f, 1.9f, 1.9f, 10, dk);
        for (int q = 0; q < 6; q++) { float an = q * 1.0472f, oy = cosf(an) * 1.1f, oz = sinf(an) * 1.1f; V3 a = add3(PT(6.4f, oy), mul3(z, oz)), b = add3(a, mul3(d, 7.0f)); tube(a, b, 0.32f, 0.32f, 0.3f, 0.3f, 6, bk, 0, 1); }
        RGN(11.0f, 0.0f, 1.55f, 0.5f, lt); RGN(7.4f, 0.0f, 1.85f, 0.5f, lt); EL(2.0f, 2.6f, 2.2f, 1.5f, 1.4f, dk); TB(-0.5f, -1.4f, 4.5f, -2.6f, 0.4f, 0.4f, 5, lt);
        BX(-1.6f, 0.4f, 1.6f, 1.0f, 1.0f, dk); BX(0.9f, 1.9f, 0.7f, 1.4f, 0.6f, dk); break; }
    case 10: /* DC-17 hand blaster */
        BX(2.0f, -0.1f, 2.6f, 0.8f, 0.55f, md); TB(4.4f, -0.3f, 7.2f, -0.3f, 0.45f, 0.4f, 7, dk); RGN(7.3f, -0.3f, 0.5f, 0.4f, bk); TB(0.3f, 0.6f, -0.2f, 3.2f, 0.55f, 0.5f, 6, dk);
        for (int q = 0; q < 3; q++) BX(1.0f + q * 0.7f, -0.8f, 0.18f, 0.12f, 0.45f, bk); BX(3.2f, -0.8f, 1.0f, 0.18f, 0.4f, lt); break;
    case 11: /* DT-12 heavy blaster pistol: chunky body, long barrel, side cell */
        BX(2.6f, 0.0f, 3.2f, 1.1f, 0.85f, md); TB(5.8f, -0.4f, 11.0f, -0.4f, 0.62f, 0.5f, 8, dk); TB(5.8f, -0.4f, 8.6f, -0.4f, 0.9f, 0.9f, 8, md); RGN(11.1f, -0.4f, 0.65f, 0.5f, bk);
        TB(0.3f, 0.7f, -0.3f, 3.5f, 0.62f, 0.56f, 6, dk); TB(1.4f, 1.9f, 5.2f, 1.9f, 1.05f, 1.05f, 10, lt); RGN(1.5f, 1.9f, 1.2f, 0.4f, dk); RGN(5.1f, 1.9f, 1.2f, 0.4f, dk); BX(10.0f, -1.2f, 0.25f, 0.4f, 0.2f, dk); break;
    case 12: /* X-30 Lancer */
        BX(2.6f, 0.0f, 3.6f, 1.2f, 0.9f, md); TB(6.0f, -0.2f, 10.4f, -0.2f, 0.6f, 0.5f, 8, dk); BX(0.8f, 1.5f, 0.7f, 1.5f, 0.65f, dk); BX(-1.8f, 0.1f, 1.6f, 0.9f, 0.7f, dk);
        BX(3.4f, -1.4f, 1.8f, 0.3f, 0.5f, lt); TB(7.0f, 0.5f, 9.0f, 0.5f, 0.5f, 0.5f, 6, lt); break;
    case 14: /* DLT-20A rifle: long barrel with forward guard, wood-look stock */
        BX(3.4f, 0.0f, 4.6f, 1.0f, 0.8f, md); TB(8.0f, -0.1f, 15.6f, -0.1f, 0.72f, 0.5f, 8, dk); TB(8.0f, -0.1f, 11.4f, -0.1f, 0.95f, 0.95f, 8, md); RGN(15.7f, -0.1f, 0.62f, 0.5f, bk);
        BX(-3.8f, 0.3f, 2.4f, 0.9f, 0.6f, wd); BX(-6.0f, 0.6f, 0.4f, 1.3f, 0.6f, wd); TB(1.6f, -1.6f, 6.4f, -1.6f, 0.5f, 0.5f, 8, lt); TB(0.5f, 0.7f, -0.2f, 3.4f, 0.56f, 0.5f, 6, dk); BX(5.4f, 1.2f, 1.2f, 0.7f, 0.5f, lt); break;
    case 15: /* modified MK sniper rifle (Fennec): long barrel, big scope, bipod, a small blade hidden in the stock */
        BX(3.4f, 0.0f, 4.6f, 0.9f, 0.7f, md); TB(8.0f, -0.1f, 16.4f, -0.1f, 0.46f, 0.36f, 7, dk); BX(16.7f, -0.1f, 0.7f, 0.8f, 0.5f, bk); BX(-4.2f, 0.3f, 2.8f, 0.85f, 0.6f, dk); BX(-6.6f, 0.6f, 0.35f, 1.3f, 0.6f, dk);
        BX(-4.4f, 1.2f, 2.5f, 0.07f, 0.28f, RGB(214, 218, 228)); TB(1.0f, -1.8f, 7.6f, -1.8f, 0.72f, 0.72f, 9, lt); RGN(1.0f, -1.8f, 0.9f, 0.5f, dk); RGN(7.6f, -1.8f, 0.95f, 0.5f, dk); RGN(4.2f, -1.8f, 0.82f, 0.4f, dk);
        TB(0.5f, 0.7f, -0.2f, 3.4f, 0.58f, 0.5f, 6, dk); BX(5.4f, 1.1f, 1.3f, 0.6f, 0.5f, lt); TB(10.0f, 0.6f, 9.2f, 2.8f, 0.16f, 0.14f, 4, lt); TB(10.0f, 0.6f, 10.8f, 2.8f, 0.16f, 0.14f, 4, lt); break;
    case 16: /* Amban phase-pulse blaster: very long barrel, brown stock, scope, power-cell port, fork-shaped resonator at the muzzle */
        { u32 br = RGB(104, 66, 40);
        BX(3.6f, 0.0f, 4.8f, 0.95f, 0.75f, md); TB(8.4f, -0.1f, 18.4f, -0.1f, 0.52f, 0.4f, 8, dk); RGN(10.0f, -0.1f, 0.7f, 0.5f, lt); RGN(14.0f, -0.1f, 0.62f, 0.5f, lt);
        TB(18.4f, 0.5f, 21.4f, 0.5f, 0.24f, 0.18f, 4, lt); TB(18.4f, -0.7f, 21.4f, -0.7f, 0.24f, 0.18f, 4, lt); BX(18.5f, -0.1f, 0.35f, 0.7f, 0.25f, dk);                       /* resonator fork */
        BX(-4.0f, 0.3f, 2.8f, 0.95f, 0.65f, br); BX(-6.6f, 0.6f, 0.4f, 1.4f, 0.65f, shade(br, 0.8f)); BX(1.6f, 1.6f, 0.8f, 0.5f, 0.55f, dk);                                    /* stock, power-cell port */
        TB(1.2f, -1.8f, 6.8f, -1.8f, 0.64f, 0.64f, 8, lt); RGN(6.9f, -1.8f, 0.86f, 0.5f, dk); RGN(1.1f, -1.8f, 0.76f, 0.5f, dk); TB(0.5f, 0.7f, -0.2f, 3.4f, 0.58f, 0.5f, 6, dk); } break;
    case 17: /* E-5 (B1): long, slim, grey-and-tan carbine - narrow receiver, long barrel with a square muzzle block, top-curved magazine, a thin folding stock and a forward handgrip */
        BX(3.0f, 0.0f, 3.8f, 0.8f, 0.55f, md); TB(6.6f, -0.1f, 13.8f, -0.1f, 0.42f, 0.36f, 7, dk); BX(14.2f, -0.1f, 0.7f, 0.65f, 0.5f, lt); RGN(14.9f, -0.1f, 0.5f, 0.3f, bk);
        BX(-3.6f, 0.2f, 2.2f, 0.55f, 0.4f, dk); BX(-5.6f, 0.7f, 0.3f, 1.1f, 0.4f, dk); TB(2.2f, -0.8f, 5.0f, -1.5f, 0.32f, 0.32f, 6, lt); BX(4.4f, 1.3f, 0.6f, 1.2f, 0.45f, dk);
        TB(0.5f, 0.6f, -0.1f, 2.9f, 0.45f, 0.42f, 6, dk); BX(8.6f, 0.9f, 0.5f, 0.7f, 0.4f, lt); TB(7.4f, 0.5f, 7.8f, 2.4f, 0.28f, 0.28f, 5, dk); BX(1.4f, -1.2f, 1.0f, 0.18f, 0.3f, lt); break;
    case 19: /* DC-17m (Republic commando): chunky angular carbine - boxy receiver with a long top rail, thick finned barrel shroud, forward grip, curved magazine, folding stock */
        BX(3.4f, 0.0f, 4.6f, 1.15f, 0.95f, md); BX(4.0f, -1.5f, 4.2f, 0.28f, 0.5f, lt); TB(8.0f, -0.1f, 14.4f, -0.1f, 0.95f, 0.82f, 8, dk); for (int q = 0; q < 4; q++) RGN(8.6f + q * 1.3f, -0.1f, 1.02f, 0.35f, lt);
        TB(14.4f, -0.1f, 16.4f, -0.1f, 0.42f, 0.36f, 6, bk); RGN(16.5f, -0.1f, 0.5f, 0.3f, lt); BX(-3.6f, 0.2f, 2.6f, 0.95f, 0.7f, dk); BX(-6.2f, 0.8f, 0.4f, 1.5f, 0.7f, dk);
        BX(1.8f, -2.1f, 1.0f, 0.42f, 0.4f, bk); TB(0.5f, 0.8f, -0.2f, 3.6f, 0.62f, 0.56f, 6, dk); BX(5.6f, 1.6f, 0.95f, 1.2f, 0.6f, lt); TB(9.6f, 0.9f, 9.2f, 3.0f, 0.34f, 0.3f, 5, dk); BX(2.6f, 1.5f, 0.9f, 0.6f, 0.55f, dk); break;
    default: { /* spear: bound shaft, flint head, feathers */
        V3 b0 = sub3(h, mul3(d, 5)), b1 = add3(h, mul3(d, 15)); tube(b0, b1, 0.7f, 0.7f, 0.7f, 0.7f, 6, wd, 1, 1);
        for (int q = 0; q < 4; q++) ring3(add3(b1, mul3(d, -1.0f - q * 0.55f)), d, 0.4f, 0.95f, RGB(170, 140, 90));
        tube(add3(b1, mul3(d, -0.2f)), add3(b1, mul3(d, 4.0f)), 1.3f, 0.6f, 0.0f, 0.0f, 5, RGB(176, 174, 166), 1, 0); tube(add3(b1, mul3(d, -0.2f)), add3(b1, mul3(d, 2.2f)), 0.5f, 1.4f, 0.0f, 0.0f, 5, RGB(150, 148, 140), 1, 0);
        ring3(add3(b1, mul3(d, -0.6f)), d, 0.8f, 1.1f, RGB(190, 70, 50)); for (int sd = -1; sd <= 1; sd += 2) tube(add3(b1, mul3(d, -2.4f)), add3(b1, add3(mul3(d, -4.4f), mul3(z, 1.3f * sd))), 0.35f, 0.35f, 0.05f, 0.05f, 4, RGB(220, 214, 196), 0, 0);
        break; }
    }
    #undef PT
    #undef BX
    #undef TB
    #undef RGN
    #undef EL
}
static const unsigned char BLASTER_OF[44] = { 0, 0, 0, 0, 4, 5, 2, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 16, 3, 0, 0, 6, 0, 6, 6, 11, 14, 6, 11, 9, 0, 14, 0, 0, 0, 1, 13, 6, 15, 6, 17, 255, 255, 19 };
static const unsigned char SABER_OF[44] = { 10, 1, 14, 0, 0, 0, 0, 7, 11, 0, 13, 4, 5, 2, 8, 3, 9, 0, 0, 0, 18, 0, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15, 16, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0 };

static u32 alt_blade(u32 bc) { return (COL_B(bc) > COL_G(bc) && COL_B(bc) > COL_R(bc)) ? RGB(70, 255, 90) : RGB(60, 150, 255); }   /* the other colour: blue if it is not blue, else green */
/* Grievous's sabers never point down: anything at or below the horizon is lifted into an upward fan, k spreads the four blades apart */
static float grv_up(float a, float k) {
    float sn = sinf(a), cs = cosf(a);
    if (sn > -0.30f) { float lift = 0.52f + 0.30f * k; a = cs >= 0 ? -lift : -(PI_F - lift); }
    return a;
}
static void grip_hand(V3 h, V3 d, float sc, u32 col) {          /* a hand closed round a hilt or gun grip: palm behind, four fingers wrapping across the near side */
    V3 pp = perp2(d); (void)pp;
    ellm(add3(h, v3(0, 0, 0.35f * sc)), v3(1.05f * sc, 0, 0), v3(0, -0.95f * sc, 0), v3(0, 0, 0.9f * sc), 8, 2, shade(col, 0.96f), 0, 0.6f);
    int nf = g_fast ? 2 : 4;
    for (int q = 0; q < nf; q++) {
        float t = (q - (nf - 1) * 0.5f) * (g_fast ? 0.95f : 0.62f) * sc; V3 c = add3(h, mul3(d, t));
        tube(add3(c, v3(0, 0, -0.35f * sc)), add3(c, v3(0, 0, 1.35f * sc)), 0.34f * sc, 0.34f * sc, 0.3f * sc, 0.3f * sc, 5, shade(col, 0.98f + 0.03f * (q & 1)), 1, 1);
    }
    tube(add3(h, v3(0, 0, 0.6f * sc)), add3(add3(h, mul3(d, 1.0f * sc)), v3(0, 0, 1.15f * sc)), 0.32f * sc, 0.32f * sc, 0.26f * sc, 0.26f * sc, 5, shade(col, 1.02f), 0, 1);   /* thumb over the grip */
}
static void build_weapon(const ModelSpec *sp, const Sk *k, const Pose *p, int cut, float zs) {
    int w = cut ? 1 : sp->weapon; float sc = k->sc; u32 bc = hexc(sp->col[MC_BLADE]);
    if (w == 0 || (!p->hasw && w != 3)) return;
    u32 gcol = ((sp->have >> MC_GLOVE) & 1) ? hexc(sp->col[MC_GLOVE]) : hexc(sp->col[MC_SKIN]); int hs = p->whand; V3 hand = P3(k->hand[hs], hs == 0 ? zs : -zs); float ang = p->wang; float blen = cut == 1 ? 12.0f : sp->blade_len; float a = ang * PI_F / 180.0f; V3 d = v3(cosf(a), sinf(a), 0);
    int style = SABER_OF[g_id]; if (cut == 1) style = 6; else if (cut == 2) style = 19;
    if (w == 1 || w == 2) grip_hand(hand, d, sc, gcol);                                         /* the hand closes round the hilt */
    if (w == 1 || w == 2) {
        float L = sc >= 1 ? blen * sqrtf(sc) : blen * sc * 1.4f;
        if (w == 2 && !cut) {                                                           /* Maul's double-bladed saber */
            V3 em = saber_hilt(hand, d, 7), em2 = sub3(hand, mul3(d, 3.0f));
            blade3(em, add3(em, mul3(d, 14.0f)), bc, 1.0f); blade3(em2, sub3(em2, mul3(d, 14.0f)), bc, 1.0f);
        } else { V3 em = saber_hilt(hand, d, style); blade3(em, add3(em, mul3(d, L)), bc, 1.0f); }
        if (sp->flags & MF_CROSSGUARD) { V3 g = add3(hand, mul3(d, 2.4f)); blade3(g, add3(g, v3(0, 0, 4.5f)), bc, 0.8f); blade3(g, sub3(g, v3(0, 0, 4.5f)), bc, 0.8f); }
    } else if (w == 3 && (sp->flags & MF_ARMS4)) {
        float base = p->hasw ? ang : 50.0f;                                             /* Grievous: green AND blue sabers across his four hands */
        for (int s = 0; s < 2; s++) { float aa = grv_up((base + (s ? 13 : -3)) * PI_F / 180.0f, (float)s); V3 dd = v3(cosf(aa), sinf(aa), 0); V3 h = P3(k->hand[s], s == 0 ? zs : -zs);
            V3 em = saber_hilt(h, dd, 9); blade3(em, add3(em, mul3(dd, 12.0f)), s == 0 ? bc : alt_blade(bc), 0.85f); }
    } else if (w == 3) {
        for (int s = 0; s < 2; s++) {
            V h = k->hand[s], e = k->elbow[s]; float zz = s == 0 ? zs : -zs; float a2 = atan2f(e.y - h.y, e.x - h.x);       /* reverse grip: the blade runs back along the forearm */
            V3 dd = v3(cosf(a2), sinf(a2), 0); V3 hh = P3(h, zz); float L = 8.0f * fmaxf(0.85f, sc);
            V3 em = saber_hilt(hh, dd, 8); blade3(em, add3(em, mul3(dd, L)), bc, 0.7f);
        }
    } else if (w == 4) {
        int kind = BLASTER_OF[g_id]; int chrome = g_id == P_PHASMA || g_id == P_JANGO;
        V3 gp = perp2(d), org = sub3(sub3(hand, mul3(d, 0.1f)), mul3(gp, 2.0f));              /* the pistol grip, not the receiver, sits in the palm */
        blaster(org, d, kind, chrome); grip_hand(hand, gp, sc, gcol);
        if (g_id == P_JANGO || g_id == P_CADBANE) { V3 h2 = P3(k->hand[1 - hs], hs == 0 ? -zs : zs); blaster(sub3(sub3(h2, mul3(d, 0.1f)), mul3(gp, 2.0f)), d, 3, 0); grip_hand(h2, gp, sc, gcol); }          /* dual pistols */
    } else if (w == 5) {
        V3 gp = perp2(d); blaster(sub3(sub3(hand, mul3(d, 0.1f)), mul3(gp, 2.0f)), d, 9, 0); grip_hand(hand, gp, sc, gcol);
    }
}

static void domeplate(V3 c, float dx, float dy, float dz, u32 col, float bias, int part) {                      /* armour dome: a rounded multi-ring cap (the old 6-sided one had a spiky tip) */
    if (g_fast) ell(c, v3(dx, 0, 0), v3(0, -dy, 0), v3(0, 0, dz), 6, 0.5f, col, part, bias); else ellm(c, v3(dx, 0, 0), v3(0, -dy, 0), v3(0, 0, dz), 8, 3, col, part, bias); }
/* ================================================================ jetpack (Boba Fett, Jango Fett, the Mandalorian) */
static void build_jetpack(const Sk *k, float tw, u32 base, u32 acc, int kind, int tick) {
    float sc = k->sc; V mid = v2((k->hip.x + k->sh.x) * 0.5f, (k->hip.y + k->sh.y) * 0.5f); float H = k->torso;
    float bx = mid.x - tw * 0.62f - 3.8f * sc, xr = bx - 0.9f * sc;                                                      /* xr: the centre line of the column and rocket */
    u32 dk = shade(base, 0.62f), sil = acc, amber = RGB(214, 152, 44), blk = RGB(30, 30, 34);
    (void)kind;
    box(v3(bx + 0.6f * sc, mid.y - 0.02f * H, 0), v3(2.2f * sc, 0, 0), v3(0, H * 0.40f, 0), v3(0, 0, tw * 0.58f), shade(base, 0.90f), 0);                      /* back plate */
    box(v3(bx + 0.2f * sc, mid.y - 0.41f * H, 0), v3(2.6f * sc, 0, 0), v3(0, 0.07f * H, 0), v3(0, 0, tw * 0.68f), shade(base, 0.97f), 0.2f);                    /* upper cowl, wider than the plate */
    for (int sd = -1; sd <= 1; sd += 2) box(v3(bx - 1.7f * sc, mid.y + 0.03f * H, sd * tw * 0.24f), v3(0.5f * sc, 0, 0), v3(0, H * 0.30f, 0), v3(0, 0, tw * 0.13f), mixc(base, RGB(168, 132, 90), 0.55f), 0.4f);   /* recessed side panels */
    box(v3(bx - 2.4f * sc, mid.y + 0.02f * H, 0), v3(0.5f * sc, 0, 0), v3(0, H * 0.34f, 0), v3(0, 0, 1.5f * sc), sil, 0.5f);                                     /* the tall silver strip down the middle */
    float ct = mid.y - 0.50f * H;                                                                                                                               /* top of the column */
    tube(v3(xr, mid.y - 0.30f * H, 0), v3(xr, ct, 0), 2.1f * sc, 2.1f * sc, 2.0f * sc, 2.0f * sc, 9, shade(base, 0.96f), 0, 1);                                       /* the vent column */
    if (!g_fast) { ring3(v3(xr, ct + 0.8f * sc, 0), v3(0, -1, 0), 0.35f * sc, 2.14f * sc, RGB(34, 32, 32)); ring3(v3(xr, ct + 1.5f * sc, 0), v3(0, -1, 0), 0.30f * sc, 2.12f * sc, RGB(34, 32, 32)); }
    tube(v3(xr, ct, 0), v3(xr, ct - 3.0f * sc, 0), 2.0f * sc, 2.0f * sc, 1.25f * sc, 1.25f * sc, 9, base, 0, 0);                                                  /* tapering neck */
    ring3(v3(xr, ct - 3.2f * sc, 0), v3(0, -1, 0), 0.7f * sc, 1.52f * sc, sil);                                                                                  /* silver collar */
    tube(v3(xr, ct - 3.55f * sc, 0), v3(xr, ct - 6.0f * sc, 0), 1.32f * sc, 1.32f * sc, 1.72f * sc, 1.72f * sc, 9, shade(base, 1.02f), 0, 0);                         /* rocket body, swelling */
    ring3(v3(xr, ct - 3.85f * sc, 0), v3(0, -1, 0), 0.6f * sc, 1.42f * sc, RGB(74, 76, 82));                                                                     /* grey band */
    cone(v3(xr, ct - 6.0f * sc, 0), v3(xr, ct - 10.9f * sc, 0), 1.72f * sc, 9, shade(base, 1.06f));                                                              /* the pointed warhead */
    for (int q = 0; q < 3; q++) { float an = q * 2.0944f + 0.5f, ca = cosf(an), sa = sinf(an);                                                                   /* three fins */
        V3 a = v3(xr + ca * 1.5f * sc, ct - 4.3f * sc, sa * 1.5f * sc), b = v3(xr + ca * 1.6f * sc, ct - 7.4f * sc, sa * 1.6f * sc), c = v3(xr + ca * 3.0f * sc, ct - 6.3f * sc, sa * 3.0f * sc);
        T(a, b, c, v3(xr, ct - 6.0f * sc, 0), shade(base, 0.82f), TK_TWO, 0.6f); }
    for (int sd = -1; sd <= 1; sd += 2) {
        float z = sd * tw * 0.46f; V3 a = v3(bx - 0.6f * sc, mid.y + H * 0.46f, z), b = v3(bx - 0.4f * sc, mid.y - H * 0.40f, z);
        tube(a, b, 2.3f * sc, 2.3f * sc, 2.15f * sc, 2.15f * sc, 8, base, 1, 0);                                                                                 /* fuel tank */
        for (int i = 0; i < 2; i++) ring3(lerp3(a, b, 0.2f + 0.5f * i), nrm3(sub3(b, a)), 0.7f * sc, 2.38f * sc, acc);
        domeplate(add3(b, v3(0, 0.2f * sc, 0)), 2.35f * sc, 1.4f * sc, 2.35f * sc, sil, 0.5f, 0);                                                              /* silver domed cap */
        ellm(add3(b, v3(0, -1.2f * sc, 0)), v3(1.15f * sc, 0, 0), v3(0, -0.5f * sc, 0), v3(0, 0, 1.15f * sc), 6, 2, amber, 0, 0.8f);                                 /* amber button */
        if (!g_fast) { box(v3(bx - 2.5f * sc, mid.y - 0.12f * H, z + sd * 0.4f * sc), v3(0.2f * sc, 0, 0), v3(0, 0.12f * H, 0), v3(0, 0, 0.9f * sc), sil, 0.6f);      /* paint chipped back to the metal */
            box(v3(bx - 2.5f * sc, mid.y + 0.20f * H, z - sd * 0.5f * sc), v3(0.2f * sc, 0, 0), v3(0, 0.08f * H, 0), v3(0, 0, 0.7f * sc), sil, 0.6f); }
        V3 n0 = add3(a, v3(0, 0.1f, 0)), n1 = add3(a, v3(-0.4f * sc, 1.9f * sc, 0));
        tube(n0, n1, 1.2f * sc, 1.2f * sc, 1.7f * sc, 1.7f * sc, 7, RGB(60, 60, 68), 0, 1);                                                                      /* nozzle bell */
        if (!g_fast) {                                                                                                                                           /* small booster pod on the hip: cone, ball, red target */
            float pz = sd * tw * 0.80f, px = bx + 0.6f * sc, py = mid.y + 0.40f * H;
            tube(v3(px, py + 1.7f * sc, pz), v3(px, py - 0.4f * sc, pz), 1.7f * sc, 1.7f * sc, 0.9f * sc, 0.9f * sc, 8, base, 1, 0);
            ellm(v3(px, py - 1.5f * sc, pz), v3(1.5f * sc, 0, 0), v3(0, -1.5f * sc, 0), v3(0, 0, 1.5f * sc), 8, 3, shade(base, 1.04f), 0, 0.2f);
            ellm(v3(px - 0.1f * sc, py - 1.5f * sc, pz + sd * 1.3f * sc), v3(0.9f * sc, 0, 0), v3(0, -0.9f * sc, 0), v3(0, 0, 0.3f * sc), 6, 1, RGB(200, 46, 42), 0, 0.8f); }
        if (g_jet) {
            float fl = (g_jet == 2 ? 13.0f : 3.5f) * sc * (0.85f + 0.3f * (0.5f + 0.5f * sinf(tick * 0.9f + sd))), r = 1.9f * sc; V3 o = add3(n1, v3(0, 0.2f, 0));
            for (int pass = 0; pass < 2; pass++) {
                float len = pass ? fl * 0.6f : fl, rr = pass ? r * 0.55f : r; u32 col = pass ? RGB(255, 240, 160) : (g_jet == 2 ? RGB(255, 120, 30) : RGB(255, 160, 60));
                V3 tip = add3(o, v3(-0.5f * sc, len, 0)); V3 q[4]; for (int i = 0; i < 4; i++) { float an = i * PI_F / 2 + 0.78f; q[i] = add3(o, v3(cosf(an) * rr, 0, sinf(an) * rr)); }
                for (int i = 0; i < 4; i++) T(q[i], q[(i + 1) & 3], tip, o, col, TK_FLAT, 1.2f + pass * 0.4f);
            }
        }
    }
    if (!g_fast) { V3 c0 = v3(bx + 0.4f * sc, mid.y + 0.30f * H, tw * 0.52f), c1 = v3(mid.x - tw * 0.30f, k->hip.y - 0.5f * sc, tw * 0.92f);                      /* a black hose from the pack to the belt */
        V3 cm = lerp3(c0, c1, 0.5f); cm.x -= 1.4f * sc; tube(c0, cm, 0.5f * sc, 0.5f * sc, 0.5f * sc, 0.5f * sc, 5, blk, 0, 0); tube(cm, c1, 0.5f * sc, 0.5f * sc, 0.5f * sc, 0.5f * sc, 5, blk, 0, 0); }
}

/* ================================================================ body part helpers */
static void furtufts(V3 a, V3 b, float r, u32 col, int n, float sc) {
    for (int i = 0; i < n; i++) {
        float t = (i + 0.5f) / n, an = i * 2.4f + 0.7f; V3 p = lerp3(a, b, t), base = add3(p, v3(cosf(an) * r * 0.8f, 0, sinf(an) * r * 0.8f));
        cone(base, add3(base, v3(cosf(an) * r * 0.5f, 2.6f * sc, sinf(an) * r * 0.5f)), r * 0.5f, 3, (i & 1) ? shade(col, 0.82f) : col);
    }
}
static void hand3(const Sk *k, int s, float zz, u32 gl, float f, int full) {
    float sc = k->sc; V h = k->hand[s]; float sg = zz > 0 ? 1.0f : -1.0f;
    ellm(P3(h, zz), v3(1.05f * sc, 0, 0), v3(0, -0.95f * sc, 0), v3(0, 0, 0.82f * sc), 8, 2, shade(gl, f), 0, 0);                                    /* palm / fist */
    if (full) {
        for (int q = 0; q < 4; q++) {                                                                                       /* four separate curled fingers with knuckles, tapering to the tips */
            float yo = (q - 1.5f) * 0.36f * sc, len = (q == 1 || q == 2) ? 0.95f : 0.8f;
            V3 k0 = v3(h.x + 0.85f * sc, h.y + yo - 0.1f * sc, zz - sg * len * 0.5f * sc), k1 = v3(h.x + 1.05f * sc, h.y + yo + 0.12f * sc, zz + sg * len * 0.55f * sc);
            tube(k0, k1, 0.20f * sc, 0.20f * sc, 0.15f * sc, 0.15f * sc, 5, shade(gl, f * (0.94f + 0.02f * (q & 1))), 1, 1);
            ellm(k0, v3(0.20f * sc, 0, 0), v3(0, -0.20f * sc, 0), v3(0, 0, 0.20f * sc), 5, 2, shade(gl, f * 1.04f), 0, 0);   /* knuckle */
        }
        tube(v3(h.x + 0.2f * sc, h.y - 0.7f * sc, zz + sg * 0.5f * sc), v3(h.x + 1.0f * sc, h.y - 0.85f * sc, zz + sg * 0.6f * sc), 0.34f * sc, 0.34f * sc, 0.28f * sc, 0.28f * sc, 5, shade(gl, f), 0, 1);       /* thumb root */
        tube(v3(h.x + 1.0f * sc, h.y - 0.85f * sc, zz + sg * 0.6f * sc), v3(h.x + 1.6f * sc, h.y - 0.7f * sc, zz + sg * 0.75f * sc), 0.26f * sc, 0.26f * sc, 0.19f * sc, 0.19f * sc, 5, shade(gl, f * 0.98f), 1, 1);   /* thumb tip */
    }
}
static u32 g_pl_sh, g_pl_fa, g_pl_kn, g_pl_th, g_cl_p2, g_cl_p3;                 /* per-part armour colours (0 = use the shared plate colour) */
static void arm3(const ModelSpec *sp, const Sk *k, int s, float zA, float f, u32 slc, u32 fcol, u32 glove, u32 plate, float lw, int full, int armor, int fur, int robe) {
    float sc = k->sc; int rich = !g_fast; V3 sp0 = P3(k->shp[s], zA), el = P3(k->elbow[s], zA), hd = P3(k->hand[s], zA); V3 fw = v3(1, 0, 0);
    static const float T4[4] = { 0, 0.2f, 0.58f, 1 }, T5[5] = { 0, 0.16f, 0.42f, 0.78f, 1 };
    static const float AU[5] = { 0.66f, 0.88f, 0.80f, 0.66f, 0.58f }, AV[5] = { 0.66f, 0.90f, 0.80f, 0.64f, 0.56f };                 /* shoulder / deltoid / biceps / elbow */
    static const float FU[4] = { 0.60f, 0.70f, 0.52f, 0.42f }, FV[4] = { 0.58f, 0.68f, 0.50f, 0.42f };                                /* forearm: belly then wrist */
    float ua[5], va[5], uf[4], vf[4]; for (int i = 0; i < 5; i++) { ua[i] = AU[i] * lw; va[i] = AV[i] * lw; } for (int i = 0; i < 4; i++) { uf[i] = FU[i] * lw; vf[i] = FV[i] * lw; }
    lathe(sp0, el, 5, T5, ua, va, NULL, fw, 10, shade(slc, f), 1, 0);
    if (robe) { float rr[4] = { lw * 0.6f, lw * 0.7f, lw * 0.95f, lw * 1.05f }; lathe(el, hd, 4, T4, rr, rr, NULL, fw, 10, shade(slc, f * 0.95f), 0, 1); }                     /* wide robe sleeve */
    else lathe(el, hd, 4, T4, uf, vf, NULL, fw, 10, shade(fcol, f), 0, 1);
    if (!robe && rich) lathe(lerp3(el, hd, 0.7f), lerp3(el, hd, 0.9f), 2, T4, (float[]){ lw * 0.56f, lw * 0.52f }, (float[]){ lw * 0.56f, lw * 0.52f }, NULL, fw, 10, shade(glove, f * 0.9f), 0, 0);   /* cuff */
    if (rich && !robe && !armor && !fur && !(sp->flags & MF_CYBORG)) {                                                       /* soft anatomy: deltoid cap, biceps and forearm belly so limbs read as muscle, not tubes */
        V3 bi = lerp3(sp0, el, 0.42f), fb = lerp3(el, hd, 0.28f); u32 c1 = shade(slc, f * 1.04f), c2 = shade(fcol, f * 1.03f);
        ellm(add3(sp0, v3(0.1f * sc, -0.2f * lw, 0)), v3(lw * 0.70f, 0, 0), v3(0, lw * 0.66f, 0), v3(0, 0, lw * 0.68f), 8, 3, c1, 0, 0.15f);
        ellm(bi, v3(lw * 0.52f, 0, 0), v3(0, lw * 1.0f, 0), v3(0, 0, lw * 0.72f), 8, 3, c1, 0, 0.12f);
        ellm(fb, v3(lw * 0.48f, 0, 0), v3(0, lw * 0.9f, 0), v3(0, 0, lw * 0.60f), 8, 3, c2, 0, 0.12f);
    }
    hand3(k, s, zA, glove, f, full && rich);
    if (IS_CLONEARM && rich) { V3 ad = sub3(hd, el); float al = sqrtf(ad.x * ad.x + ad.y * ad.y + ad.z * ad.z); if (al > 0.01f) ad = mul3(ad, 1.0f / al); u32 bk = shade(RGB(24, 24, 28), f);     /* Phase II undersuit bands at the elbow and wrist */
        ring3(lerp3(el, hd, 0.10f), ad, 0.5f * sc, lw * 0.72f, bk); ring3(lerp3(el, hd, 0.86f), ad, 0.45f * sc, lw * 0.56f, bk); }
    if (armor || (sp->flags & MF_CYBORG)) {
        g_shine = 120; g_bias = 0.9f; domeplate(add3(sp0, v3(0, -lw * 0.1f, 0)), lw * 1.15f, lw * 0.95f, lw * 1.05f, shade(g_pl_sh ? g_pl_sh : plate, f), 0.25f, 4);                           /* pauldron */
        lathe(lerp3(el, hd, 0.2f), lerp3(el, hd, 0.8f), 3, (float[]){ 0, 0.5f, 1 }, (float[]){ lw * 0.7f, lw * 0.78f, lw * 0.58f }, (float[]){ lw * 0.7f, lw * 0.78f, lw * 0.58f }, NULL, fw, 10, shade(g_pl_fa ? g_pl_fa : plate, f), 0, 0); g_shine = 0; g_bias = 0;   /* vambrace */
        if (IS_CLONEARM) { float bu[3] = { lw * 0.88f, lw * 0.98f, lw * 0.86f }; g_bias = 0.3f; g_shine = 90;                                                  /* white bicep plate over the black sleeve */
            lathe(lerp3(sp0, el, 0.30f), lerp3(sp0, el, 0.80f), 3, (float[]){ 0, 0.5f, 1 }, bu, bu, NULL, fw, 10, shade(plate, f), 0, 0); g_bias = 0; g_shine = 0; }
    }
    if (fur) furtufts(sp0, hd, lw * 0.6f, fcol, rich ? 6 : 3, sc);
    (void)sp;
}
/* a rocket exhaust: a hot core inside a coloured cone, pointing down and a little back from o */
static void flame_cone(V3 o, float r, float len, u32 outer, u32 core) {
    for (int pass = 0; pass < 2; pass++) {
        float l = pass ? len * 0.6f : len, rr = pass ? r * 0.55f : r; u32 col = pass ? core : outer;
        V3 tip = add3(o, v3(-0.5f, l, 0)), q[4]; for (int i = 0; i < 4; i++) { float an = i * PI_F / 2 + 0.78f; q[i] = add3(o, v3(cosf(an) * rr, 0, sinf(an) * rr)); }
        for (int i = 0; i < 4; i++) T(q[i], q[(i + 1) & 3], tip, o, col, TK_FLAT, 1.2f + pass * 0.4f);
    }
}
/* R2's ignition flame: a long roaring jet, blue at the nozzle fading through white and yellow to orange, with a licking tip */
static void flame_big(V3 o, float r, float len, int tick, int seed) {
    static const float Lk[4] = { 1.0f, 0.78f, 0.55f, 0.30f }, Rk[4] = { 1.0f, 0.78f, 0.55f, 0.95f };
    u32 col[4] = { RGB(255, 110, 28), RGB(255, 196, 70), RGB(255, 246, 214), RGB(110, 160, 255) };
    for (int pass = 0; pass < 4; pass++) {
        float fl = 0.88f + 0.22f * (0.5f + 0.5f * sinf(tick * 1.1f + seed * 2.3f + pass * 1.7f)), l = len * Lk[pass] * fl, rr = r * Rk[pass];
        float sw = sinf(tick * 0.7f + seed + pass) * r * 0.35f * (pass == 3 ? 0 : 1);
        V3 tip = add3(o, v3(sw, l, 0)), q[6];
        for (int i = 0; i < 6; i++) { float an = i * PI_F / 3 + 0.5f; q[i] = add3(o, v3(cosf(an) * rr, 0, sinf(an) * rr)); }
        for (int i = 0; i < 6; i++) T(q[i], q[(i + 1) % 6], tip, o, col[pass], TK_FLAT, 1.2f + pass * 0.3f);
    }
}
/* Cad Bane's rocket boots: a slim thruster tube up the back of each boot, a ball joint with a bolt at the heel, a flared bell nozzle below it, and a bandolier of rounds round the ankle */
static void boot_rocket(V3 kn, V3 ft, float zz, float legw, float sc, int s) {
    u32 gm = RGB(88, 92, 100), lt = RGB(156, 160, 168), dk = RGB(46, 48, 54), br = RGB(176, 140, 60);
    V3 back = v3(-legw * 0.98f, 0, 0), low = add3(lerp3(kn, ft, 0.90f), back), top = add3(lerp3(kn, ft, 0.12f), back), dn = nrm3(sub3(ft, kn));
    g_shine = 110;
    tube(low, top, 0.40f * legw, 0.40f * legw, 0.37f * legw, 0.37f * legw, 8, gm, 1, 1);                                                                          /* the thruster tube */
    ring3(lerp3(low, top, 0.62f), dn, 0.7f * sc, 0.46f * legw, lt);                                                                                              /* collar between its two sections */
    ellm(add3(top, v3(0, -0.15f * legw, 0)), v3(0.4f * legw, 0, 0), v3(0, -0.26f * legw, 0), v3(0, 0, 0.4f * legw), 8, 2, lt, 0, 0.3f);                          /* rounded cap */
    ellm(low, v3(0.64f * legw, 0, 0), v3(0, 0.64f * legw, 0), v3(0, 0, 0.64f * legw), 8, 3, dk, 0, 0.2f);                                                         /* ball joint */
    ellm(add3(low, v3(0, 0, (zz >= 0 ? 1.0f : -1.0f) * 0.62f * legw)), v3(0.2f * legw, 0, 0), v3(0, 0.2f * legw, 0), v3(0, 0, 0.12f * legw), 6, 1, lt, 0, 0.8f); /* the bolt */
    V3 end = add3(low, v3(-0.55f * legw, 1.35f * legw, 0));
    tube(add3(low, v3(-0.1f * legw, 0.3f * legw, 0)), end, 0.46f * legw, 0.46f * legw, 0.98f * legw, 0.98f * legw, 9, gm, 0, 1);                                   /* flared bell nozzle */
    g_shine = 0;
    if (!g_fast) { V3 an = lerp3(kn, ft, 0.80f); ring3(an, dn, 1.1f * sc, legw * 0.86f, RGB(72, 52, 38)); ring3(add3(an, v3(0, 0, 0)), dn, 0.45f * sc, legw * 0.9f, br); }   /* ankle bandolier */
    if (g_jet) { float fl = (g_jet == 2 ? 11.0f : 3.0f) * sc * (0.85f + 0.3f * (0.5f + 0.5f * sinf(g_tickg * 0.9f + s * 2.0f))); flame_cone(add3(end, v3(0, 0.2f, 0)), 0.9f * legw, fl, RGB(110, 160, 255), RGB(225, 240, 255)); }
}
static void leg3(const ModelSpec *sp, const Sk *k, int s, float zz, float f, V hp0, float legw, u32 lc, u32 bc, u32 plate, int armor, int fur, int boot_h) {
    float sc = k->sc; int rich = !g_fast; V3 th = P3(hp0, zz), kn = P3(k->knee[s], zz), ft = P3(k->foot[s], zz); V3 fw = v3(1, 0, 0);
    static const float T4[4] = { 0, 0.28f, 0.7f, 1 }, T3[3] = { 0, 0.5f, 1 };
    if (sp->flags & MF_CYBORG) {                                                  /* Maul's mechanical spider legs: armoured thigh, knee disc, thin strut shin, clawed foot */
        u32 gm = shade(lc, 0.9f), mt = RGB(128, 132, 146), dk = RGB(34, 34, 40);
        float tb[4] = { 0.86f * legw, 1.02f * legw, 0.84f * legw, 0.62f * legw };
        g_shine = 130;
        lathe(th, kn, 4, T4, tb, tb, NULL, fw, 10, gm, 1, 0);
        lathe(lerp3(th, kn, 0.06f), lerp3(th, kn, 0.86f), 3, T3, (float[]){ legw * 1.05f, legw * 1.18f, legw * 0.96f }, (float[]){ legw * 1.07f, legw * 1.20f, legw * 0.98f }, NULL, fw, 10, shade(mt, 0.62f), 0, 0);
        ellm(kn, v3(legw * 0.66f, 0, 0), v3(0, legw * 0.66f, 0), v3(0, 0, legw * 0.56f), 8, 4, mt, 0, 0.3f);
        ellm(kn, v3(legw * 0.34f, 0, 0), v3(0, legw * 0.34f, 0), v3(0, 0, legw * 0.62f), 8, 3, dk, 0, 0.4f);
        float lr = legw * 0.26f; V3 an = lerp3(kn, ft, 0.9f); V3 sd = sub3(an, kn); float sl = sqrtf(sd.x * sd.x + sd.y * sd.y + sd.z * sd.z); if (sl > 0.01f) sd = mul3(sd, 1.0f / sl);
        tube(kn, an, lr * 1.3f, lr * 1.3f, lr, lr, 8, shade(mt, 0.55f), 0, 1);
        for (int q = 0; q < 4; q++) ring3(lerp3(kn, an, 0.18f + 0.2f * q), sd, 0.5f * sc, lr * 1.65f, q & 1 ? mt : dk);
        ellm(an, v3(lr * 1.7f, 0, 0), v3(0, lr * 1.7f, 0), v3(0, 0, lr * 1.7f), 8, 4, mt, 0, 0.3f);
        for (int c = -1; c <= 1; c++) { float zo = c * legw * 0.62f; V3 bs = v3(an.x + 0.3f * sc, an.y, ft.z + zo * 0.3f), tp = v3(ft.x + 4.8f * sc, ft.y - 0.15f * sc, ft.z + zo);
            cone(bs, tp, lr * 0.95f, 5, dk); ellm(bs, v3(lr * 1.1f, 0, 0), v3(0, lr * 1.1f, 0), v3(0, 0, lr * 1.1f), 6, 3, mt, 0, 0.3f); }
        cone(v3(an.x - 0.3f * sc, an.y, ft.z), v3(ft.x - 3.6f * sc, ft.y - 0.15f * sc, ft.z), lr * 0.9f, 5, dk);
        g_shine = 0; (void)lc; (void)bc; (void)plate; (void)armor; (void)fur; (void)boot_h; (void)rich;
        return;
    }
    float tu[4] = { 0.74f * legw, 0.88f * legw, 0.70f * legw, 0.56f * legw }, tv[4] = { 0.78f * legw, 0.92f * legw, 0.74f * legw, 0.58f * legw };       /* thigh */
    float cu[4] = { 0.56f * legw, 0.68f * legw, 0.50f * legw, 0.40f * legw }, cv[4] = { 0.56f * legw, 0.70f * legw, 0.52f * legw, 0.42f * legw };       /* calf */
    int dmg_chrome = (sp->flags & MF_DAMAGED) && s == 0; u32 lcc = lc; if (dmg_chrome) { lcc = RGB(122, 128, 146); g_shine = 150; }          /* Vader's chrome prosthetic leg */
    lathe(th, kn, 4, T4, tu, tv, NULL, fw, 10, lcc, 1, 0);
    lathe(kn, ft, 4, (float[]){ 0, 0.22f, 0.62f, 1 }, cu, cv, NULL, fw, 10, lcc, 0, 0);
    if (dmg_chrome) {
        V3 kd = sub3(ft, th); float kl = sqrtf(kd.x * kd.x + kd.y * kd.y + kd.z * kd.z); if (kl > 0.01f) kd = mul3(kd, 1.0f / kl);
        ring3(lerp3(th, kn, 0.55f), kd, 0.7f * sc, legw * 0.92f, RGB(86, 90, 104)); ring3(kn, kd, 0.8f * sc, legw * 0.80f, RGB(70, 74, 88)); ring3(lerp3(kn, ft, 0.45f), kd, 0.6f * sc, legw * 0.66f, RGB(86, 90, 104));
        for (int q = -1; q <= 1; q += 2) tube(add3(lerp3(th, kn, 0.30f), v3(legw * 0.62f, 0, q * legw * 0.42f)), add3(lerp3(kn, ft, 0.62f), v3(legw * 0.52f, 0, q * legw * 0.34f)), 0.26f * sc, 0.26f * sc, 0.22f * sc, 0.22f * sc, 4, RGB(196, 36, 34), 0, 0);   /* exposed red wiring */
        g_shine = 0;
    }
    if ((sp->flags & MF_DAMAGED) && s == 1) { V3 pc = lerp3(th, kn, 0.40f); ellm(v3(pc.x + legw * 0.50f, pc.y, zz), v3(legw * 0.30f, 0, 0), v3(0, legw * 0.78f, 0), v3(0, 0, legw * 0.46f), 8, 3, RGB(212, 150, 140), 0, 0.9f);
                                              ellm(v3(pc.x + legw * 0.52f, pc.y + legw * 0.2f, zz + legw * 0.1f), v3(legw * 0.28f, 0, 0), v3(0, legw * 0.34f, 0), v3(0, 0, legw * 0.24f), 6, 3, RGB(150, 74, 78), 0, 0.95f); }
    if (rich && !armor && !fur && g_id != P_VADER && !dmg_chrome) {                                                          /* quad, hamstring and calf so legs have a body shape */
        V3 qd = lerp3(th, kn, 0.45f), cf = lerp3(kn, ft, 0.30f);
        ellm(qd, v3(legw * 0.60f, 0, 0), v3(0, legw * 1.35f, 0), v3(0, 0, legw * 0.92f), 8, 3, shade(lcc, 1.03f), 0, 0.12f);
        ellm(add3(cf, v3(-legw * 0.12f, 0, 0)), v3(legw * 0.55f, 0, 0), v3(0, legw * 1.15f, 0), v3(0, 0, legw * 0.72f), 8, 3, shade(lcc, 1.02f), 0, 0.12f);
    }
    V mid = v2(k->knee[s].x + (k->foot[s].x - k->knee[s].x) * (boot_h ? 0.35f : 0.58f), k->knee[s].y + (k->foot[s].y - k->knee[s].y) * (boot_h ? 0.35f : 0.58f));
    float bu[3] = { 0.64f * legw, 0.56f * legw, 0.5f * legw };
    lathe(P3(mid, zz), ft, 3, T3, bu, bu, NULL, fw, 10, bc, 1, 0);                                                                                 /* boot shaft */
    if (rich && !armor && g_id != P_VADER) { V3 bd = sub3(ft, P3(mid, zz)); float bl = sqrtf(bd.x * bd.x + bd.y * bd.y + bd.z * bd.z); if (bl > 0.01f) bd = mul3(bd, 1.0f / bl);
        for (int q = 0; q < 2; q++) ring3(lerp3(P3(mid, zz), ft, 0.34f + 0.30f * q), bd, 0.5f * sc, legw * (0.67f - 0.08f * q), shade(bc, 1.30f)); }       /* boot straps */
    if (rich) lathe(P3(mid, zz), add3(P3(mid, zz), v3((k->knee[s].x - mid.x) * 0.25f, (k->knee[s].y - mid.y) * 0.25f, 0)), 2, (float[]){ 0, 1 }, (float[]){ legw * 0.68f, legw * 0.66f }, (float[]){ legw * 0.68f, legw * 0.66f }, NULL, fw, 10, shade(bc, 1.14f), 0, 0);   /* boot cuff */
    box(v3(k->foot[s].x + 1.4f * sc, k->foot[s].y - 0.3f * sc, zz), v3(2.1f * sc, 0, 0), v3(0, legw * 0.3f, 0), v3(0, 0, legw * 0.5f), bc, 0);          /* foot */
    if (rich) {
        ellm(v3(k->foot[s].x + 3.3f * sc, k->foot[s].y - 0.1f * sc, zz), v3(1.5f * sc, 0, 0), v3(0, -legw * 0.26f, 0), v3(0, 0, legw * 0.48f), 8, 2, shade(bc, 1.12f), 0, 0.1f);   /* rounded toe cap */
        box(v3(k->foot[s].x + 1.4f * sc, k->foot[s].y + legw * 0.3f, zz), v3(2.7f * sc, 0, 0), v3(0, 0.22f * sc, 0), v3(0, 0, legw * 0.52f), shade(bc, 0.5f), 0);          /* sole */
    }
    if (g_id == P_CADBANE) boot_rocket(kn, ft, zz, legw, sc, s);
    if (armor && !dmg_chrome) {
        g_shine = 130; g_bias = 0.9f;                                                                                                       /* plates sort in front of the limb underneath (no dark flecks) */
        domeplate(add3(kn, v3(legw * 0.4f, 0, 0)), legw * 0.68f, legw * 0.56f, legw * 0.66f, g_pl_kn ? shade(g_pl_kn, 1.0f) : plate, 0.25f, 7);                                      /* knee plate */
        lathe(lerp3(th, kn, 0.15f), lerp3(th, kn, 0.8f), 3, (float[]){ 0, 0.5f, 1 }, (float[]){ legw * 0.84f, legw * 0.96f, legw * 0.78f }, (float[]){ legw * 0.86f, legw * 0.98f, legw * 0.8f }, NULL, fw, 10, g_pl_th ? g_pl_th : plate, 0, 0);   /* thigh plate */
        lathe(lerp3(kn, ft, 0.12f), lerp3(kn, ft, 0.62f), 3, (float[]){ 0, 0.5f, 1 }, (float[]){ legw * 0.66f, legw * 0.74f, legw * 0.58f }, (float[]){ legw * 0.68f, legw * 0.76f, legw * 0.6f }, NULL, fw, 10, g_pl_th ? g_pl_th : plate, 0, 0);   /* shin guard */
        if (IS_CLONEARM && g_cl_p2) {                                                                                                    /* paint: thigh band, shin stripe and a kneepad rim in the secondary colour */
            V3 tdir = sub3(kn, th); float tl = sqrtf(tdir.x * tdir.x + tdir.y * tdir.y) + 1e-4f; tdir = v3(tdir.x / tl, tdir.y / tl, 0);
            V3 sdir = sub3(ft, kn); float sl = sqrtf(sdir.x * sdir.x + sdir.y * sdir.y) + 1e-4f; sdir = v3(sdir.x / sl, sdir.y / sl, 0);
            ring3(lerp3(th, kn, 0.42f), tdir, 0.9f, legw * 0.99f, g_cl_p2);
            V3 sd0 = lerp3(kn, ft, 0.30f), sd1 = lerp3(kn, ft, 0.56f); tube(add3(sd0, v3(legw * 0.55f, 0, 0)), add3(sd1, v3(legw * 0.5f, 0, 0)), legw * 0.16f, legw * 0.16f, legw * 0.14f, legw * 0.14f, 5, g_cl_p2, 1, 1);
            ring3(lerp3(kn, ft, 0.12f), sdir, 0.5f, legw * 0.7f, g_cl_p2);
        }
        g_shine = 0; g_bias = 0;
    }
    if (fur) furtufts(th, ft, legw * 0.6f, lc, rich ? 6 : 3, sc);
    (void)sp;
}

/* piecewise-linear lookup into a torso profile, and a white armour band wrapped round the torso between two heights (clone plates over a black undersuit) */
static float prof(const float *T, const float *V, int n, float t) { if (t <= T[0]) return V[0]; for (int i = 0; i + 1 < n; i++) if (t <= T[i + 1]) { float u = (t - T[i]) / (T[i + 1] - T[i]); return V[i] + (V[i + 1] - V[i]) * u; } return V[n - 1]; }
static void clone_band(V3 hb, V3 sb, float t0, float t1, const float *TT, const float *tu, const float *tv, float grow, u32 col) {
    static const float K3[3] = { 0, 0.5f, 1 }; float u[3], v[3];
    for (int i = 0; i < 3; i++) { float t = t0 + (t1 - t0) * K3[i], g = grow * (i == 1 ? 1.03f : 1.0f); u[i] = prof(TT, tu, 6, t) * g; v[i] = prof(TT, tv, 6, t) * g; }
    g_bias = 1.4f; lathe(lerp3(hb, sb, t0), lerp3(hb, sb, t1), 3, K3, u, v, NULL, v3(1, 0, 0), 12, col, 0, 0); g_bias = 0;
}
static int weapon_holster(const ModelSpec *sp) { return sp->weapon == 4 && (g_id == P_HAN || g_id == P_JANGO || g_id == P_CADBANE || g_id == P_LANDO || g_id == P_FINN || g_id == P_BOBA); }
/* ================================================================ humanoid */
static void build_humanoid(const ModelSpec *sp, const Sk *k, const Pose *p, int tick, int cut) {
    float sc = k->sc; unsigned have = sp->have; int style = sp->style, rich = !g_fast;
    u32 outfit = hexc(sp->col[MC_OUTFIT]), outfit2 = hexc(sp->col[MC_OUTFIT2]), boots = hexc(sp->col[MC_BOOTS]), skin = hexc(sp->col[MC_SKIN]);
    int fur = style == 3, armor = style == 1, robe = style == 2; int sleeve = (style >= 1 && style <= 5) || (sp->flags & MF_SLEEVES);
    int jetp = g_id == P_BOBA || g_id == P_JANGO || g_id == P_MANDO;
    V hip = k->hip, sh = k->sh; float lw = k->pr[6] * sc, legw = k->pr[7] * sc, tw = k->pr[5] * sc;
    float wind = p->wind * sc + sinf(tick * 0.13f) * 1.1f * sc;
    u32 glove = ((have >> MC_GLOVE) & 1) ? hexc(sp->col[MC_GLOVE]) : skin; float footmax = fmaxf(k->foot[0].y, k->foot[1].y);
    float zl = legw * 0.55f + 0.25f * sc, zs = tw * 0.78f + lw * 0.2f; u32 plate = mixc(outfit, WHITEC, 0.22f);
    if (g_id == P_VADER || g_id == P_BOBA || g_id == P_JANGO || g_id == P_MANDO || IS_CLONEARM || g_id == P_PHASMA) plate = shade(mixc(outfit, WHITEC, 0.14f), 1.0f);
    g_pl_sh = g_pl_fa = g_pl_kn = g_pl_th = g_cl_p2 = g_cl_p3 = 0;
    if (g_id == P_JANGO) { g_pl_sh = RGB(176, 182, 194); g_pl_fa = RGB(58, 92, 152); g_pl_kn = RGB(176, 182, 194); g_pl_th = RGB(176, 182, 194); }                  /* Jango: silver armour, blue gauntlets */
    if (g_id == P_MANDO) { g_pl_sh = RGB(118, 124, 134); g_pl_fa = RGB(104, 110, 120); g_pl_kn = RGB(112, 118, 128); g_pl_th = RGB(104, 110, 120); }               /* Mando: dark beskar */
    if (g_id == P_CLONE) { u32 mk = ((have >> MC_VEST) & 1) ? hexc(sp->col[MC_VEST]) : 0; g_pl_th = RGB(238, 238, 244);
        g_cl_p2 = ((have >> MC_PAINT2) & 1) ? hexc(sp->col[MC_PAINT2]) : mk; g_cl_p3 = ((have >> MC_PAINT3) & 1) ? hexc(sp->col[MC_PAINT3]) : 0;
        if (mk) { g_pl_sh = mk; g_pl_fa = g_pl_kn = g_cl_p2; } }   /* Phase I all white; Phase II markings (501st blue, Cody yellow) on pauldrons, knees and vambraces */
    if (g_id == P_COMMANDO) { u32 pa = ((have >> MC_PAINT2) & 1) ? hexc(sp->col[MC_PAINT2]) : 0, pb = ((have >> MC_PAINT3) & 1) ? hexc(sp->col[MC_PAINT3]) : 0, vs = ((have >> MC_VEST) & 1) ? hexc(sp->col[MC_VEST]) : pa;
        g_pl_th = outfit; g_cl_p2 = pa; g_cl_p3 = pb; if (vs) { g_pl_sh = vs; g_pl_fa = pa ? pa : vs; g_pl_kn = pa ? pa : vs; } }          /* Republic commando: shoulder plates, vambraces and knees in the squad colour, white thighs */
    if (sp->flags & MF_CYBORG) { g_pl_sh = RGB(70, 72, 82); g_pl_fa = RGB(60, 62, 72); }                                                                  /* cyborg Maul: gunmetal pauldrons and vambraces */
    if (g_id == P_FENNEC) { g_pl_fa = RGB(214, 106, 34); g_pl_sh = RGB(30, 30, 36); }                                                                            /* black kit, orange bracers */
    if (g_id == P_BOBA) { g_pl_sh = RGB(216, 160, 46); g_pl_fa = RGB(160, 44, 38); g_pl_kn = RGB(216, 160, 46); g_pl_th = RGB(212, 212, 202); }
    if (g_id == P_BOBA && ((have >> MC_PAINT2) & 1)) { g_pl_sh = g_pl_kn = hexc(sp->col[MC_PAINT2]); if ((have >> MC_PAINT3) & 1) g_pl_fa = hexc(sp->col[MC_PAINT3]); g_pl_th = outfit2; }   /* Mandalorian Return: orange pauldron and knees, maroon gauntlets, black suit */          /* Fett: yellow pauldron and knees, red gauntlets, pale suit */
    V mid = v2((hip.x + sh.x) * 0.5f, (hip.y + sh.y) * 0.5f);

    /* 0: things behind the body */
    group();
    if ((have >> MC_CLOAK) & 1) {
        u32 cl = hexc(sp->col[MC_CLOAK]); float hem_y = hip.y + (k->foot[1].y - hip.y) * sp->cloak_len; float sw = tw * 0.9f; int dm = (sp->flags & MF_DAMAGED) != 0;
        for (int i = 0; i < 4; i++) {
            float z0 = -sw + sw * 0.667f * i, z1 = z0 + sw * 0.667f; float f0 = 1.0f + 0.15f * fabsf(z0) / sw, f1 = 1.0f + 0.15f * fabsf(z1) / sw;
            V3 a = v3(sh.x - 1.8f * sc, sh.y - 0.2f, z0), b = v3(sh.x - 1.8f * sc, sh.y - 0.2f, z1);
            V3 m0 = v3(hip.x - 3.2f * sc - wind * 0.6f, (sh.y + hem_y) * 0.5f, z0 * 1.08f), m1 = v3(m0.x, m0.y, z1 * 1.08f);
            float j0 = dm ? (float)((i * 5 + 2) % 4) * 1.9f * sc : 0.0f, j1 = dm ? (float)((i * 3 + 1) % 4) * 1.6f * sc : 0.0f;                     /* torn, burnt hem */
            V3 c0 = v3(hip.x - 4.4f * sc * f0 - wind * 1.4f, hem_y - j0, z0 * 1.2f), c1 = v3(hip.x - 4.4f * sc * f1 - wind * 1.4f, hem_y - 1.0f - j1, z1 * 1.2f);
            u32 cc = (i & 1) ? shade(cl, 0.86f) : cl; quad2(a, b, m1, m0, cc, TK_TWO, 0); quad2(m0, m1, c1, c0, dm ? shade(cc, 0.62f) : cc, TK_TWO, 0);
        }
    }
    if (jetp) { u32 pk = g_id == P_MANDO ? RGB(120, 124, 136) : (g_id == P_JANGO ? RGB(118, 130, 156) : ((have >> MC_HELMET) & 1 ? shade(hexc(sp->col[MC_HELMET]), 0.95f) : shade(outfit, 0.9f)));
        build_jetpack(k, tw, pk, RGB(198, 202, 210), g_id == P_BOBA ? 1 : 0, tick); }
    else if (sp->flags & MF_PACK) box(v3(mid.x - tw * 0.75f, mid.y, 0), v3(1.6f * sc, 0, 0), v3(0, k->torso * 0.45f, 0), v3(0, 0, tw * 0.55f), shade(outfit, 0.65f), 0);
    if ((have >> MC_CAPE_BACK) & 1) { u32 cc = hexc(sp->col[MC_CAPE_BACK]); V3 a = v3(sh.x - 1.2f, sh.y, -tw * 0.6f), b = v3(sh.x - 1.2f, sh.y, tw * 0.6f), c = v3(hip.x - 3 * sc - wind, hip.y + 6.5f * sc, 0); T(a, b, c, a, cc, TK_TWO, 0); }

    /* 1: far arm (and Grievous's extra arms) */
    group();
    u32 slc = sleeve ? (g_id == P_BOBA ? outfit2 : outfit) : skin; u32 fcol = (fur || armor) ? (fur ? outfit : (g_pl_fa ? g_pl_fa : plate)) : skin;
    if (IS_CLONEARM) slc = fcol = outfit2;                                                                                                        /* undersuit arms: plates go over it */
    if (IS_CLONEARM && ((have >> MC_ACCENT) & 1)) slc = fcol = hexc(sp->col[MC_ACCENT]);                                                          /* commander: fully coloured arms */
    arm3(sp, k, 1, -zs, 0.78f, slc, fcol, glove, plate, lw, 0, armor, fur, robe);
    if (sp->flags & MF_ARMS4) for (int s = 0; s < 2; s++) {
        float da = s == 0 ? 32.0f : -32.0f; const short *am = s == 0 ? p->armF : p->armB; float zz = (s == 0 ? 1 : -1) * zs * 0.45f;
        V e = fk(k->shp[s], am[0] + da, k->arm / 2), h = fk(e, am[1] + da, k->arm / 2); u32 bone = shade(skin, 0.82f);
        tube(P3(k->shp[s], zz), P3(e, zz), lw * 0.45f, lw * 0.45f, lw * 0.4f, lw * 0.4f, 5, bone, 0, 0); tube(P3(e, zz), P3(h, zz), lw * 0.4f, lw * 0.4f, lw * 0.35f, lw * 0.35f, 5, bone, 0, 1);
        if (rich) joint(P3(e, zz), lw * 0.42f, bone);
        float mb = p->hasw ? p->wang : 50.0f, base = da > 0 ? mb - 72 : mb + 72;   /* the spare pair flares well clear of the main pair, so four blades read as two pairs, not one fan */
        if (base > 55 && base < 200) base = mb - 130;                                                                /* ...and is never aimed down through his own legs or the floor */ float aa = grv_up(base * PI_F / 180.0f, 2.0f + s); V3 hh = P3(h, zz), dd = v3(cosf(aa), sinf(aa), 0);
        V3 em = saber_hilt(hh, dd, 9); blade3(em, add3(em, mul3(dd, 8.5f)), s == 0 ? alt_blade(hexc(sp->col[MC_BLADE])) : hexc(sp->col[MC_BLADE]), 0.62f);   /* hands 1-2 carry green/blue, these two carry blue/green */
    }

    /* 2: both legs */
    group();
    for (int s = 1; s >= 0; s--) {
        float zz = s == 0 ? zl : -zl, f = s == 0 ? 1.0f : 0.78f; V hp0 = v2(hip.x + (s == 0 ? 0.5f : -0.5f), hip.y);
        leg3(sp, k, s, zz, f, hp0, legw, shade(outfit2, f), shade(boots, f), shade(plate, f), armor, fur, armor || g_id == P_VADER);
        if (g_id == P_HAN) { float zo = zz + (s == 0 ? 1 : -1) * legw * 0.66f; V3 h0 = P3(hp0, zo), kn = P3(k->knee[s], zo), ft = P3(k->foot[s], zo);               /* Corellian bloodstripe */
            tube(h0, kn, 0.2f * sc, 0.2f * sc, 0.2f * sc, 0.2f * sc, 3, shade(RGB(190, 36, 30), f), 0, 0); tube(kn, lerp3(kn, ft, 0.8f), 0.2f * sc, 0.2f * sc, 0.2f * sc, 0.2f * sc, 3, shade(RGB(190, 36, 30), f), 0, 1); }
        if (g_id == P_IG88 && rich) for (int q = 1; q <= 3; q++) ring3(lerp3(P3(hp0, zz), P3(k->foot[s], zz), q * 0.22f), v3(0, 1, 0), 0.5f, legw * 0.7f, shade(RGB(70, 70, 76), f));
        if (weapon_holster(sp) && s == 0) {                                                                                                          /* thigh holster */
            V3 t0 = lerp3(P3(hp0, zz), P3(k->knee[s], zz), 0.35f); box(add3(t0, v3(0.3f * sc, 0, legw * 0.62f)), v3(0.9f * sc, 0, 0), v3(0, 2.4f * sc, 0), v3(0, 0, 0.5f * sc), RGB(70, 52, 40), 0.3f);
            tube(add3(t0, v3(0, -2.6f * sc, 0)), add3(t0, v3(-0.1f, 3.2f * sc, 0)), 0.1f, 0.1f, 0.1f, 0.1f, 3, RGB(60, 44, 34), 0, 0);
        }
    }

    /* 3: torso, belt, armour, robes */
    group();
    if (g_id == P_THRAWN) for (int sd = -1; sd <= 1; sd += 2) {                                                               /* gold epaulets and tassels */
        V3 e = v3(sh.x + 0.2f * sc, sh.y + 0.1f * sc, sd * zs * 1.02f); box(e, v3(1.6f * sc, 0, 0), v3(0, 0.5f * sc, 0), v3(0, 0, 1.4f * sc), RGB(214, 170, 52), 0.1f);
        tube(add3(e, v3(-0.6f * sc, 0, 0)), add3(e, v3(-0.9f * sc, 2.2f * sc, 0)), 0.18f * sc, 0.18f * sc, 0.1f * sc, 0.1f * sc, 4, RGB(224, 182, 60), 0, 1); }
    {
        V3 hb = P3(hip, 0), mb = P3(mid, 0), sb = P3(sh, 0);
        {   /* pelvis, then the torso as one lathed solid: hips, waist, ribs, chest, shoulder line, trapezius */
            static const float TP[3] = { 0, 0.55f, 1 }; float pu[3] = { tw * 0.46f, tw * 0.50f, tw * 0.42f }, pv[3] = { tw * 0.74f, tw * 0.80f, tw * 0.68f };
            lathe(v3(hip.x, hip.y - legw * 0.2f, 0), v3(hip.x, hip.y + legw * 0.95f, 0), 3, TP, pu, pv, NULL, v3(1, 0, 0), 10, outfit2, 0, 1);
            static const float TT[6] = { 0, 0.18f, 0.44f, 0.68f, 0.9f, 1.0f };
            float tu[6] = { tw * 0.46f, tw * 0.40f, tw * 0.45f, tw * 0.52f, tw * 0.50f, tw * 0.38f }, tv[6] = { tw * 0.72f, tw * 0.62f, tw * 0.70f, tw * 0.82f, tw * 0.88f, tw * 0.64f }, tf[6] = { 0, -tw * 0.02f, 0, tw * 0.05f, tw * 0.04f, 0 };
            lathe(hb, sb, 6, TT, tu, tv, tf, v3(1, 0, 0), 12, IS_CLONEARM ? outfit2 : outfit, 0, 1);
            if (IS_CLONEARM) { u32 wc = plate;                                                                      /* black undersuit with a chest plate and stacked abdomen plates over it */
                clone_band(hb, sb, 0.54f, 0.97f, TT, tu, tv, 1.12f, wc);
                if (rich) { clone_band(hb, sb, 0.09f, 0.215f, TT, tu, tv, 1.10f, shade(wc, 0.97f)); clone_band(hb, sb, 0.245f, 0.36f, TT, tu, tv, 1.10f, wc); clone_band(hb, sb, 0.39f, 0.51f, TT, tu, tv, 1.10f, shade(wc, 0.97f)); }
                else clone_band(hb, sb, 0.09f, 0.51f, TT, tu, tv, 1.10f, wc); }
            if (!armor && !fur && rich) { static const float YT[2] = { 0, 1 }; float yu[2] = { tw * 0.52f, tw * 0.40f }, yv[2] = { tw * 0.92f, tw * 0.67f };       /* shoulder yoke / collar band in a deeper tone */
                lathe(lerp3(hb, sb, 0.90f), sb, 2, YT, yu, yv, NULL, v3(1, 0, 0), 12, shade(outfit2, 0.80f), 0, 1); }
            if (((have >> MC_BELT) & 1) && !armor && !fur && rich) { u32 pc = shade(hexc(sp->col[MC_BELT]), 1.22f);                                        /* two belt pouches */
                box(v3(hip.x - tw * 0.22f, hip.y - 0.1f * sc, tw * 0.86f), v3(0.95f * sc, 0, 0), v3(0, 1.05f * sc, 0), v3(0, 0, 0.45f * sc), pc, 0.3f);
                box(v3(hip.x + tw * 0.16f, hip.y - 0.1f * sc, -tw * 0.86f), v3(0.8f * sc, 0, 0), v3(0, 0.9f * sc, 0), v3(0, 0, 0.4f * sc), shade(pc, 0.9f), 0.3f); }
            (void)mb;
        }
        if (armor) {
            domeplate(v3(mid.x + tw * 0.1f, mid.y - k->torso * 0.12f, 0), tw * 0.62f, k->torso * 0.4f, tw * 0.78f, plate, 0.3f, 7);                   /* breast plate */
            for (int q = 0; q < 3; q++) { V3 c = v3(lerp3(P3(hip, 0), P3(mid, 0), 0.2f + q * 0.3f).x + tw * 0.38f, lerp3(P3(hip, 0), P3(mid, 0), 0.2f + q * 0.3f).y, 0);
                box(c, v3(0.5f * sc, 0, 0), v3(0, k->torso * 0.1f, 0), v3(0, 0, tw * 0.52f - q * 0.04f * tw), shade(plate, 0.95f - q * 0.04f), 0.3f); }     /* abdomen plates */
        }
        if (robe && rich) {                                                                                                                          /* crossed robe lapels */
            for (int sd = -1; sd <= 1; sd += 2) quad2(v3(sh.x + tw * 0.55f, sh.y + 0.4f, sd * tw * 0.6f), v3(sh.x + tw * 0.57f, sh.y + 0.4f, sd * tw * 0.1f), v3(hip.x + tw * 0.5f, hip.y - 0.6f, -sd * tw * 0.15f), v3(hip.x + tw * 0.48f, hip.y - 0.6f, sd * tw * 0.3f), sd < 0 ? shade(outfit, 0.82f) : shade(outfit2, 1.1f), TK_TWO, 0.5f);
        }
        if ((have >> MC_VEST) & 1) box(v3(mid.x + tw * 0.42f, mid.y, 0), v3(0.6f * sc, 0, 0), v3(0, k->torso * 0.42f, 0), v3(0, 0, tw * 0.56f), hexc(sp->col[MC_VEST]), 0.3f);
        if (sp->flags & MF_CHEST) {
            V3 m = v3(mid.x + tw * 0.5f, mid.y - 0.5f * sc, 0); box(m, v3(0.7f, 0, 0), v3(0, 1.5f, 0), v3(0, 0, 2.0f), RGB(60, 60, 70), 0.5f);
            T(add3(m, v3(0.8f, -0.5f, -1.0f)), add3(m, v3(0.8f, 0.4f, -1.0f)), add3(m, v3(0.8f, -0.05f, -0.5f)), m, RGB(230, 40, 40), TK_FLAT, 1.0f);
            T(add3(m, v3(0.8f, -0.5f, 0.6f)), add3(m, v3(0.8f, 0.4f, 0.6f)), add3(m, v3(0.8f, -0.05f, 1.1f)), m, RGB(50, 120, 230), TK_FLAT, 1.0f);
        }
        if ((have >> MC_BANDOLIER) & 1) { u32 bc = hexc(sp->col[MC_BANDOLIER]); float bf = tw * 0.56f; quad2(v3(sh.x + bf, sh.y + 0.4f, zs * 0.8f), v3(sh.x + bf, sh.y + 2.4f, zs * 0.8f), v3(hip.x + bf, hip.y - 0.4f, -zs * 0.7f), v3(hip.x + bf, hip.y - 2.4f, -zs * 0.7f), bc, TK_TWO, 0.8f);
            if (rich) for (int q = 0; q < 4; q++) { float t = 0.12f + q * 0.24f; V3 c = lerp3(v3(sh.x + bf + 0.2f, sh.y + 1.4f, zs * 0.8f), v3(hip.x + bf + 0.2f, hip.y - 1.4f, -zs * 0.7f), t); box(c, v3(0.5f * sc, 0, 0), v3(0, 1.0f * sc, 0), v3(0, 0, 0.5f * sc), RGB(210, 180, 90), 0.6f); } }
        if ((have >> MC_BELT) & 1) {
            u32 bt = hexc(sp->col[MC_BELT]); tube(v3(hip.x, hip.y - 1.3f * sc, 0), v3(hip.x, hip.y + 0.7f * sc, 0), tw * 0.5f, tw * 0.68f, tw * 0.5f, tw * 0.68f, 8, bt, 0, 0);
            box(v3(hip.x + tw * 0.5f, hip.y - 0.3f, 0), v3(0.5f, 0, 0), v3(0, 0.9f * sc, 0), v3(0, 0, 1.0f * sc), mixc(bt, RGB(230, 200, 90), 0.6f), 0.4f);
            if (rich) for (int sd = -1; sd <= 1; sd += 2) box(v3(hip.x + tw * 0.2f, hip.y - 0.2f, sd * tw * 0.62f), v3(0.9f * sc, 0, 0), v3(0, 1.2f * sc, 0), v3(0, 0, 0.8f * sc), shade(bt, 0.8f), 0.3f);   /* pouches */
        }
        if (IS_CLONEARM) {                                                                                                                       /* Phase II kit: codpiece, rear plate, belly bands, chest vents, ammo belt blocks */
            u32 wh = plate, bk2 = RGB(24, 24, 30), mk = ((have >> MC_VEST) & 1) ? hexc(sp->col[MC_VEST]) : 0;
            box(v3(hip.x + tw * 0.54f, hip.y + 1.0f * sc, 0), v3(0.7f * sc, 0, 0), v3(0, 1.6f * sc, 0), v3(0, 0, tw * 0.40f), wh, 0.4f);                                /* codpiece */
            box(v3(hip.x - tw * 0.54f, hip.y + 0.8f * sc, 0), v3(0.7f * sc, 0, 0), v3(0, 1.5f * sc, 0), v3(0, 0, tw * 0.55f), shade(wh, 0.92f), 0.4f);                  /* rear plate */
            { u32 rk = g_cl_p3 ? g_cl_p3 : mk; if (rk) for (int q = -1; q <= 1; q++) box(v3(sh.x + tw * 0.66f, sh.y + k->torso * 0.35f, q * tw * 0.2f), v3(0.2f * sc, 0, 0), v3(0, 0.22f * sc, 0), v3(0, 0, 0.22f * sc), rk, 0.95f); }   /* rank dots */
            if (g_cl_p3) { box(v3(sh.x + tw * 0.64f, sh.y + k->torso * 0.50f, 0), v3(0.2f * sc, 0, 0), v3(0, 0.26f * sc, 0), v3(0, 0, tw * 0.46f), g_cl_p3, 0.95f);          /* chest bar */
                           box(v3(hip.x + tw * 0.56f, hip.y - 1.2f * sc, 0), v3(0.35f * sc, 0, 0), v3(0, 0.55f * sc, 0), v3(0, 0, tw * 0.52f), g_cl_p3, 0.7f); }                /* belly band */
            if (rich) for (int q = -2; q <= 2; q++) box(v3(hip.x + tw * 0.56f, hip.y - 0.3f * sc, q * tw * 0.22f), v3(0.4f * sc, 0, 0), v3(0, 0.8f * sc, 0), v3(0, 0, 0.5f * sc), RGB(52, 52, 60), 0.6f);   /* ammo pouches */
        }
        if (fur && rich) for (int q = 0; q < 8; q++) { float an = q * 1.9f; V3 c = lerp3(hb, sb, 0.15f + 0.1f * q); furtufts(add3(c, v3(cosf(an) * tw * 0.4f, 0, sinf(an) * tw * 0.6f)), add3(c, v3(cosf(an) * tw * 0.4f, 1.5f * sc, sinf(an) * tw * 0.6f)), tw * 0.2f, outfit, 1, sc); }
        if (sp->skirt) {
            static const float LEN[5] = { 0, 0.34f, 0.62f, 0.7f, 0.97f }, FL[5] = { 0, 1.3f, 1.9f, 1.6f, 2.4f };
            float hem = hip.y + (footmax - hip.y) * LEN[sp->skirt], fl = FL[sp->skirt] * sc, sx = p->wind * 0.35f * sc + sinf(tick * 0.13f) * 0.5f * sc;
            u32 sk = ((have >> MC_SKIRTCOL) & 1) ? hexc(sp->col[MC_SKIRTCOL]) : outfit; V3 top = v3(hip.x, hip.y - 0.8f, 0), bot = v3(hip.x - sx * 0.5f, hem, 0);
            V3 rt[8], rb[8]; for (int i = 0; i < 8; i++) { float an = 2 * PI_F * i / 8 + 0.39f, cs = cosf(an), sn = sinf(an);
                rt[i] = add3(top, v3(cs * tw * 0.5f, 0, sn * tw * 0.7f)); rb[i] = add3(bot, v3(cs * (tw * 0.55f + fl) - (cs < 0 ? sx : 0), 0, sn * (tw * 0.75f + fl * 1.2f))); }
            for (int i = 0; i < 8; i++) { int j = (i + 1) % 8; quad2(rt[i], rt[j], rb[j], rb[i], (i & 1) ? shade(sk, 0.9f) : sk, TK_TWO, 0); }
            if (rich) for (int i = 0; i < 8; i++) { int j = (i + 1) % 8;                                                                              /* cloth folds down each panel + a darker hem trim */
                tube(lerp3(rt[i], rb[i], 0.14f), lerp3(rt[i], rb[i], 0.97f), 0.14f * sc, 0.14f * sc, 0.24f * sc, 0.24f * sc, 3, shade(sk, 0.70f), 0, 0);
                tube(rb[i], rb[j], 0.22f * sc, 0.22f * sc, 0.22f * sc, 0.22f * sc, 3, shade(sk, 0.58f), 0, 0); }
        }
        /* per-character gear */
        switch (g_id) {
        case P_VADER: {
            V3 c = v3(mid.x + tw * 0.44f, mid.y - k->torso * 0.04f, 0); box(c, v3(0.8f * sc, 0, 0), v3(0, k->torso * 0.2f, 0), v3(0, 0, tw * 0.44f), RGB(30, 30, 36), 0.5f);
            u32 bc3[3] = { RGB(220, 40, 40), RGB(60, 110, 230), RGB(70, 200, 90) };
            for (int q = 0; q < 3; q++) { float z = (q - 1) * tw * 0.26f; V3 b0 = v3(c.x + 0.85f * sc, c.y - 0.3f * sc, z); quad2(add3(b0, v3(0, -0.5f * sc, -0.5f * sc)), add3(b0, v3(0, -0.5f * sc, 0.5f * sc)), add3(b0, v3(0, 0.5f * sc, 0.5f * sc)), add3(b0, v3(0, 0.5f * sc, -0.5f * sc)), bc3[q], TK_FLAT, 1.0f); }
            if (sp->flags & MF_DAMAGED) { float xs = c.x + 0.55f * sc; u32 f1 = RGB(214, 150, 142), f2 = RGB(150, 74, 78), f3 = RGB(232, 190, 180);     /* torn-open chest plate: scarred flesh showing through */
                ellm(v3(xs, c.y - k->torso * 0.14f, -tw * 0.36f), v3(0.30f * sc, 0, 0), v3(0, k->torso * 0.13f, 0), v3(0, 0, tw * 0.17f), 8, 3, f1, 0, 0.9f);
                ellm(v3(xs, c.y + k->torso * 0.12f, tw * 0.34f), v3(0.30f * sc, 0, 0), v3(0, k->torso * 0.11f, 0), v3(0, 0, tw * 0.15f), 8, 3, f1, 0, 0.9f);
                ellm(v3(xs + 0.1f * sc, c.y - k->torso * 0.10f, -tw * 0.34f), v3(0.30f * sc, 0, 0), v3(0, k->torso * 0.06f, 0), v3(0, 0, tw * 0.09f), 6, 3, f2, 0, 0.95f);
                ellm(v3(xs + 0.1f * sc, c.y + k->torso * 0.16f, tw * 0.32f), v3(0.30f * sc, 0, 0), v3(0, k->torso * 0.05f, 0), v3(0, 0, tw * 0.08f), 6, 3, f3, 0, 0.95f);
                ellm(v3(hip.x + tw * 0.40f, hip.y - 1.8f * sc, tw * 0.05f), v3(0.30f * sc, 0, 0), v3(0, 1.0f * sc, 0), v3(0, 0, tw * 0.14f), 6, 3, f1, 0, 0.9f); }
            box(v3(hip.x + tw * 0.5f, hip.y - 0.4f * sc, 0), v3(0.7f * sc, 0, 0), v3(0, 1.0f * sc, 0), v3(0, 0, 1.6f * sc), RGB(170, 170, 182), 0.6f);                      /* belt buckle */
            for (int sd = -1; sd <= 1; sd += 2) box(v3(hip.x + tw * 0.46f, hip.y - 0.4f * sc, sd * tw * 0.5f), v3(0.6f * sc, 0, 0), v3(0, 0.8f * sc, 0), v3(0, 0, 0.9f * sc), RGB(40, 40, 46), 0.5f);
            break; }
        case P_BOBA: case P_JANGO: case P_MANDO: case P_CLONE: case P_COMMANDO: case P_PHASMA: {
            if (!IS_CLONEARM && g_id != P_PHASMA && rich) domeplate(v3(sh.x + 0.2f * sc, sh.y + 0.2f * sc, zs * 1.05f), lw * 1.5f, lw * 1.2f, lw * 1.3f, g_id == P_BOBA ? g_pl_sh : mixc(outfit, g_id == P_MANDO ? RGB(200, 204, 216) : RGB(200, 70, 50), 0.3f), 0.35f, 4);   /* big pauldron */
            for (int sd = -1; sd <= 1; sd += 2) if (rich) box(v3(hip.x + tw * 0.15f, hip.y + 0.2f * sc, sd * tw * 0.7f), v3(1.0f * sc, 0, 0), v3(0, 1.3f * sc, 0), v3(0, 0, 0.8f * sc), shade(outfit2, 0.75f), 0.3f);   /* hip pouches */
            if (g_id == P_BOBA || g_id == P_JANGO) {                                                                                                  /* helmet rangefinder */
                tube(v3(k->head.x + 0.2f * sc, k->head.y - k->headr * 0.2f, k->headr * 1.0f), v3(k->head.x - 0.4f * sc, k->head.y - k->headr * 2.0f, k->headr * 1.05f), 0.35f * sc, 0.35f * sc, 0.25f * sc, 0.25f * sc, 4, RGB(90, 90, 100), 0, 1);
            }
            break; }
        case P_GRIEVOUS: if (rich) for (int q = 0; q < 4; q++) { float t = 0.18f + q * 0.2f; V3 c = lerp3(hb, sb, t); float ru = tw * (0.44f + 0.12f * t) * 1.06f, rv = tw * (0.64f + 0.2f * t) * 1.06f;
                tube(add3(c, v3(0, -0.5f * sc, 0)), add3(c, v3(0, 0.5f * sc, 0)), ru, rv, ru, rv, 8, shade(skin, 0.9f), 0, 0); } break;
        case P_CHEWIE: if (rich) { u32 fc = outfit; for (int sd = -1; sd <= 1; sd += 2) furtufts(v3(sh.x, sh.y, sd * tw * 0.85f), v3(sh.x - 1.0f * sc, sh.y + 3.0f * sc, sd * tw * 0.9f), 1.6f * sc, fc, 4, sc); } break;
        default: break;
        }
    }
    /* 4: neck and head */
    group();
    lathe(P3(sh, 0), P3(k->head, 0), 3, (float[]){ 0, 0.5f, 1 }, (float[]){ 2.1f * sc, 1.5f * sc, 1.45f * sc }, (float[]){ 2.4f * sc, 1.6f * sc, 1.5f * sc }, NULL, v3(1, 0, 0), 10, ((have >> MC_HELMET) & 1) ? shade(outfit, 0.8f) : skin, 0, 0);
    if (sp->flags & MF_CYBORG) { V3 n0 = P3(sh, 0), n1 = P3(k->head, 0); V3 dn = sub3(n1, n0); float nl = sqrtf(dn.x * dn.x + dn.y * dn.y + dn.z * dn.z); if (nl > 0.01f) dn = mul3(dn, 1.0f / nl);
        for (int q = 0; q < 3; q++) ring3(lerp3(n0, n1, 0.08f + 0.2f * q), dn, 1.0f * sc, (2.9f - 0.25f * q) * sc, q == 1 ? RGB(150, 154, 166) : RGB(84, 86, 96)); }      /* segmented metal collar */
    build_head(sp, k, p);

    /* 5: near arm */
    group();
    arm3(sp, k, 0, zs, 1.0f, slc, fcol, glove, plate, lw, 1, armor, fur, robe);
    group();
    build_weapon(sp, k, p, sp->weapon == 2 ? cut : 0, zs);
}

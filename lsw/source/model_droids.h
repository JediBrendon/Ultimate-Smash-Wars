/* Droid army bodies: B1 battle droid, B2 super battle droid, Droideka (included from model.c; uses its primitives).
   Colour roles (same ModelSpec slots for every skin): OUTFIT = main plating, OUTFIT2 = dark frame and joints, BOOTS = feet, SKIN = inner frame,
   ACCENT = chest and shoulder markings, PAINT2 = head cap, EYE = photoreceptors / sensors. */
static void drod(V3 a, V3 b, float r0, float r1, u32 col, int n) { tube(a, b, r0, r0, r1, r1, n, col, 0, 0); }
static void djt(V3 c, float r, u32 col) { ellm(c, v3(r, 0, 0), v3(0, -r, 0), v3(0, 0, r), 8, 3, col, 0, 0); }
static V3 vz(V a, float z) { return v3(a.x, a.y, z); }
/* a flat droid foot: a sole plate, a rounded toe and an ankle ball */
static void dfoot(V ft, float z, float sc, float len, float wid, u32 col, u32 jt) {
    box(v3(ft.x + len * 0.30f * sc, ft.y - 0.25f * sc, z), v3(len * 0.58f * sc, 0, 0), v3(0, 0.38f * sc, 0), v3(0, 0, wid * sc), col, 0.1f);
    ellm(v3(ft.x + len * 0.86f * sc, ft.y - 0.28f * sc, z), v3(len * 0.34f * sc, 0, 0), v3(0, -0.38f * sc, 0), v3(0, 0, wid * sc), 8, 2, col, 0, 0.1f);
    djt(v3(ft.x, ft.y - 1.0f * sc, z), 0.8f * sc, jt);
}

/* ---------------------------------------------------------------- B1 */
static void build_b1(const ModelSpec *sp, const Sk *k, const Pose *p, int tick, int cut) {
    float sc = k->sc; int rich = !g_fast; unsigned have = sp->have; (void)tick;
    u32 pl = hexc(sp->col[MC_OUTFIT]), fr = hexc(sp->col[MC_OUTFIT2]), ftc = hexc(sp->col[MC_BOOTS]), in = hexc(sp->col[MC_SKIN]), mk = hexc(sp->col[MC_ACCENT]), eye = hexc(sp->col[MC_EYE]);
    u32 cap = ((have >> MC_PAINT2) & 1) ? hexc(sp->col[MC_PAINT2]) : 0, glv = ((have >> MC_GLOVE) & 1) ? hexc(sp->col[MC_GLOVE]) : in;
    float tw = k->pr[5] * sc, lw = k->pr[6] * sc, zs = tw * 0.8f + lw * 0.2f, zl = 1.3f * sc, hr = k->headr;
    V hip = k->hip, sh = k->sh; float sl = sqrtf((sh.x - hip.x) * (sh.x - hip.x) + (sh.y - hip.y) * (sh.y - hip.y)) + 1e-4f;
    V up = v2((sh.x - hip.x) / sl, (sh.y - hip.y) / sl), fw = v2(-up.y, up.x);
    #define BAT(t, f, z) v3(hip.x + (sh.x - hip.x) * (t) + fw.x * (f), hip.y + (sh.y - hip.y) * (t) + fw.y * (f), (z))
    #define BH(f, u) v3(fw.x * (f) + up.x * (u), fw.y * (f) + up.y * (u), 0)
    g_shine = 25;
    /* 0: behind the body - the comlink booster pack with its antenna */
    group();
    { V3 c = BAT(0.58f, -2.2f * sc, 0);
      box(c, BH(1.2f * sc, 0), BH(0, 2.5f * sc), v3(0, 0, 1.9f * sc), fr, 0.2f); box(add3(c, BH(-1.1f * sc, 0.3f * sc)), BH(0.4f * sc, 0), BH(0, 1.6f * sc), v3(0, 0, 1.4f * sc), shade(fr, 1.3f), 0.2f);
      drod(add3(c, BH(-0.4f * sc, 2.4f * sc)), add3(c, BH(-0.9f * sc, 6.4f * sc)), 0.22f * sc, 0.14f * sc, shade(fr, 1.5f), 5); }
    /* 1: far leg, near leg, far arm */
    for (int s = 1; s >= 0; s--) {
        group();
        float z = (s == 0 ? 1.0f : -1.0f) * zl; V3 th = BAT(0.02f, 0, z), kn = vz(k->knee[s], z), ft = vz(k->foot[s], z);
        drod(th, kn, 0.78f * sc, 0.62f * sc, rich ? shade(in, 1.1f) : fr, 6); drod(lerp3(th, kn, 0.1f), lerp3(th, kn, 0.7f), 0.98f * sc, 0.8f * sc, pl, 7);               /* thigh with its plate */
        djt(kn, 0.9f * sc, fr); drod(kn, ft, 0.62f * sc, 0.52f * sc, in, 6); drod(lerp3(kn, ft, 0.08f), lerp3(kn, ft, 0.62f), 0.95f * sc, 0.74f * sc, pl, 7);               /* shin with its guard */
        drod(lerp3(kn, ft, 0.62f), lerp3(kn, ft, 0.92f), 0.58f * sc, 0.5f * sc, fr, 6);
        dfoot(k->foot[s], z, sc, 3.4f, 0.95f, ftc, fr);
    }
    group();
    { V3 sp0 = vz(k->shp[1], -zs), el = vz(k->elbow[1], -zs), hd = vz(k->hand[1], -zs);                                                                                        /* far arm */
      drod(sp0, el, 0.5f * sc, 0.46f * sc, in, 6); drod(lerp3(sp0, el, 0.14f), lerp3(sp0, el, 0.62f), 0.7f * sc, 0.58f * sc, shade(pl, 0.9f), 7); djt(el, 0.68f * sc, fr);
      drod(el, hd, 0.46f * sc, 0.4f * sc, in, 6); drod(lerp3(el, hd, 0.1f), lerp3(el, hd, 0.5f), 0.64f * sc, 0.52f * sc, shade(pl, 0.88f), 7);
      ellm(hd, v3(0.85f * sc, 0, 0), v3(0, -0.7f * sc, 0), v3(0, 0, 0.6f * sc), 6, 2, glv, 0, 0.2f); }
    /* 2: pelvis, spine, ribs, chest plate and shoulder plates */
    group();
    box(BAT(0.0f, 0.2f * sc, 0), BH(1.4f * sc, 0), BH(0, 1.1f * sc), v3(0, 0, 1.9f * sc), fr, 0.2f);                                                                            /* pelvis */
    box(BAT(-0.05f, 1.4f * sc, 0), BH(0.55f * sc, 0), BH(0, 0.9f * sc), v3(0, 0, 1.2f * sc), pl, 0.3f);                                                                             /* codpiece */
    drod(BAT(0.04f, 0, 0), BAT(0.78f, 0, 0), 0.62f * sc, 0.55f * sc, in, 6);                                                                                                         /* spine */
    if (rich) for (int q = 0; q < 4; q++) { V3 a = BAT(0.30f + 0.12f * q, 0, 0), d = v3(up.x, up.y, 0); ring3(a, d, 0.34f * sc, (1.75f - 0.1f * q) * sc, shade(in, 1.25f)); }              /* ribs */
    { V3 c = BAT(0.74f, 0.9f * sc, 0); box(c, BH(0.7f * sc, 0), BH(0, 2.0f * sc), v3(0, 0, tw * 0.8f), pl, 0.4f);                                                                  /* chest plate */
      if (mk != pl) box(add3(c, BH(0.5f * sc, 0.2f * sc)), BH(0.35f * sc, 0), BH(0, 1.3f * sc), v3(0, 0, tw * 0.62f), mk, 0.7f);                                                  /* command / role marking */
      if (cap && cap != pl && mk == pl) { ellm(add3(c, BH(0.78f * sc, 0.1f * sc)), BH(0.12f * sc, 0), BH(0, -0.95f * sc), v3(0, 0, 0.95f * sc), 10, 2, cap, 0, 0.7f); } }          /* chest circle (yellow commanders) */
    for (int sd = -1; sd <= 1; sd += 2) { V3 c = BAT(0.92f, 0.1f * sc, sd * zs); ellm(c, BH(1.3f * sc, 0), BH(0, -1.0f * sc), v3(0, 0, 1.0f * sc), 8, 3, mk, 0, 0.5f); }               /* shoulder plates */
    /* 3: neck and head */
    group();
    drod(BAT(0.88f, 0, 0), vz(k->head, 0), 0.55f * sc, 0.5f * sc, in, 6);
    if (rich) for (int q = 0; q < 3; q++) ring3(lerp3(BAT(0.9f, 0, 0), vz(k->head, 0), 0.2f + 0.22f * q), BH(0, 1.0f), 0.3f * sc, 0.8f * sc, shade(fr, 1.3f));
    { float tl = (p->lean + p->htilt) * PI_F / 180.0f; V hu = v2(sinf(tl), -cosf(tl)), hf = v2(cosf(tl), sinf(tl)); V3 hc = vz(k->head, 0);
      #define HH(f, u, z) v3(hc.x + hf.x * (f) + hu.x * (u), hc.y + hf.y * (f) + hu.y * (u), (z))
      ellm(HH(0.8f * hr, 0.1f * hr, 0), v3(hf.x * 1.5f * hr, hf.y * 1.5f * hr, 0), v3(hu.x * 0.95f * hr, hu.y * 0.95f * hr, 0), v3(0, 0, 0.78f * hr), 12, 4, pl, 0, 0);               /* elongated skull */
      if (cap) ellm(HH(0.55f * hr, 0.18f * hr, 0), v3(hf.x * 1.5f * hr, hf.y * 1.5f * hr, 0), v3(hu.x * 0.97f * hr, hu.y * 0.97f * hr, 0), v3(0, 0, 0.8f * hr), 12, 4, cap, 4, 0.6f);   /* head cap */
      drod(HH(1.6f * hr, 0.25f * hr, 0), HH(3.0f * hr, 0.12f * hr, 0), 0.52f * hr, 0.36f * hr, pl, 8);                                                                        /* long muzzle */
      drod(HH(1.5f * hr, -0.30f * hr, 0), HH(2.7f * hr, -0.34f * hr, 0), 0.34f * hr, 0.26f * hr, fr, 7);                                                                       /* lower jaw */
      ellm(HH(3.05f * hr, 0.1f * hr, 0), v3(hf.x * 0.22f * hr, hf.y * 0.22f * hr, 0), v3(hu.x * 0.34f * hr, hu.y * 0.34f * hr, 0), v3(0, 0, 0.34f * hr), 6, 2, shade(pl, 0.8f), 0, 0.1f);
      for (int sd = -1; sd <= 1; sd += 2) { ellm(HH(1.45f * hr, 0.38f * hr, sd * 0.66f * hr), v3(hf.x * 0.26f * hr, hf.y * 0.26f * hr, 0), v3(hu.x * 0.24f * hr, hu.y * 0.24f * hr, 0), v3(0, 0, 0.14f * hr), 8, 2, eye, 0, 0.8f);   /* photoreceptors */
          ellm(HH(0.35f * hr, 0.0f, sd * 0.74f * hr), v3(hf.x * 0.55f * hr, hf.y * 0.55f * hr, 0), v3(hu.x * 0.5f * hr, hu.y * 0.5f * hr, 0), v3(0, 0, 0.1f * hr), 8, 2, shade(fr, 1.2f), 0, 0.5f); }   /* ear plate */
      #undef HH
    }
    /* 4: near arm and the weapon */
    group();
    for (int s = 0; s < 1; s++) {
        float z = zs; V3 sp0 = vz(k->shp[s], z), el = vz(k->elbow[s], z), hd = vz(k->hand[s], z);
        drod(sp0, el, 0.5f * sc, 0.46f * sc, in, 6); drod(lerp3(sp0, el, 0.14f), lerp3(sp0, el, 0.62f), 0.7f * sc, 0.58f * sc, pl, 7); djt(el, 0.68f * sc, fr);                         /* upper arm and plate */
        drod(el, hd, 0.46f * sc, 0.4f * sc, in, 6); drod(lerp3(el, hd, 0.1f), lerp3(el, hd, 0.5f), 0.64f * sc, 0.52f * sc, shade(pl, 0.96f), 7);                                    /* forearm and guard */
        ellm(hd, v3(0.85f * sc, 0, 0), v3(0, -0.7f * sc, 0), v3(0, 0, 0.6f * sc), 6, 2, glv, 0, 0.2f);                                                                             /* hand */
    }
    group();
    build_weapon(sp, k, p, 0, zs);
    g_shine = 0; (void)cut;
    #undef BAT
    #undef BH
}

/* ---------------------------------------------------------------- B2 */
static void build_b2(const ModelSpec *sp, const Sk *k, const Pose *p, int tick, int cut) {
    float sc = k->sc; int rich = !g_fast; unsigned have = sp->have; (void)cut; (void)have;
    u32 pl = hexc(sp->col[MC_OUTFIT]), fr = hexc(sp->col[MC_OUTFIT2]), ftc = hexc(sp->col[MC_BOOTS]), in = hexc(sp->col[MC_SKIN]), mk = hexc(sp->col[MC_ACCENT]), eye = hexc(sp->col[MC_EYE]);
    float tw = k->pr[5] * sc, lw = k->pr[6] * sc, legw = k->pr[7] * sc, zs = tw * 0.62f + lw * 0.3f, zl = legw * 0.7f, hr = k->headr;
    V hip = k->hip, sh = k->sh; float sl = sqrtf((sh.x - hip.x) * (sh.x - hip.x) + (sh.y - hip.y) * (sh.y - hip.y)) + 1e-4f;
    V up = v2((sh.x - hip.x) / sl, (sh.y - hip.y) / sl), fw = v2(-up.y, up.x);
    #define BAT(t, f, z) v3(hip.x + (sh.x - hip.x) * (t) + fw.x * (f), hip.y + (sh.y - hip.y) * (t) + fw.y * (f), (z))
    #define BH(f, u) v3(fw.x * (f) + up.x * (u), fw.y * (f) + up.y * (u), 0)
    u32 hi = shade(pl, 1.22f), lo = shade(pl, 0.78f), dk = RGB(22, 22, 28);
    g_shine = 170;
    group();                                                                                                                                                                     /* behind: back pack (and the B2-RP rocket pack) */
    { V3 c = BAT(0.62f, -3.0f * sc, 0); box(c, BH(1.5f * sc, 0), BH(0, 3.0f * sc), v3(0, 0, zs * 0.9f), fr, 0.2f);
      if (sp->flags & MF_PACK) for (int sd = -1; sd <= 1; sd += 2) { V3 a = add3(c, v3(BH(-0.7f * sc, 3.0f * sc).x, BH(-0.7f * sc, 3.0f * sc).y, sd * zs * 0.45f)), b = add3(a, BH(-1.0f * sc, -8.0f * sc));
          drod(a, b, 1.0f * sc, 0.8f * sc, pl, 8); ring3(lerp3(a, b, 0.5f), BH(0, 1), 0.7f * sc, 1.1f * sc, mk); drod(b, add3(b, BH(-0.3f * sc, -1.4f * sc)), 0.7f * sc, 1.1f * sc, fr, 8);
          if (g_jet) flame_cone(add3(b, BH(-0.4f * sc, -1.5f * sc)), 1.0f * sc, (g_jet == 2 ? 14.0f : 4.0f) * sc, RGB(96, 150, 255), RGB(228, 242, 255)); } }
    for (int s = 1; s >= 0; s--) {                                                                                                                                              /* legs: thick armoured thigh, big domed kneecap, ribbed calf, wide flat foot */
        float z = (s == 0 ? 1.0f : -1.0f) * zl; V3 th = BAT(0.0f, 0, z), kn = vz(k->knee[s], z), ft = vz(k->foot[s], z);
        group();
        djt(th, 1.9f * sc, fr); drod(th, kn, 1.6f * sc, 1.3f * sc, fr, 8); drod(lerp3(th, kn, 0.12f), lerp3(th, kn, 0.88f), 1.95f * sc, 1.55f * sc, pl, 10);
        ring3(lerp3(th, kn, 0.5f), nrm3(sub3(kn, th)), 0.5f * sc, 2.0f * sc, mk);
        djt(kn, 1.8f * sc, fr); ellm(add3(kn, v3(1.1f * sc, 0, 0)), v3(1.6f * sc, 0, 0), v3(0, -1.8f * sc, 0), v3(0, 0, 1.7f * sc), 10, 4, hi, 0, 0.5f);                        /* kneecap dome */
        drod(kn, ft, 1.35f * sc, 1.7f * sc, fr, 8); drod(lerp3(kn, ft, 0.14f), lerp3(kn, ft, 0.74f), 1.85f * sc, 1.85f * sc, pl, 10);
        if (rich) for (int q = 0; q < 3; q++) ring3(lerp3(kn, ft, 0.78f + 0.06f * q), nrm3(sub3(ft, kn)), 0.35f * sc, 1.7f * sc, q & 1 ? shade(fr, 1.5f) : fr);                /* ankle ribs */
        dfoot(k->foot[s], z, sc, 5.6f, 2.0f, ftc, fr);
    }
    group();
    ellm(BAT(0.0f, 0.1f * sc, 0), BH(2.2f * sc, 0), BH(0, 1.3f * sc), v3(0, 0, zs * 0.8f), 10, 4, fr, 0, 0.2f);                                                                   /* pelvis */
    { V3 a = BAT(0.06f, 0, 0), b = BAT(0.66f, 0, 0); drod(a, b, 1.5f * sc, 1.5f * sc, fr, 8); }                                                                                 /* the narrow waist core */
    for (int q = 0; q < 10; q++) { V3 a = BAT(0.07f + 0.058f * q, 0, 0); ring3(a, v3(up.x, up.y, 0), 0.5f * sc, (1.95f - 0.04f * (q % 3)) * sc, q & 1 ? shade(fr, 1.55f) : mixc(fr, pl, 0.35f)); }   /* ten ribs */
    { V3 c = BAT(0.80f, 0.5f * sc, 0);                                                                                                                                           /* the big barrel chest */
      ellm(c, BH(3.7f * sc, 0), BH(0, k->torso * 0.36f), v3(0, 0, zs * 1.05f), 14, 5, pl, 0, 0.4f);
      ellm(add3(c, BH(1.2f * sc, 1.4f * sc)), BH(2.6f * sc, 0), BH(0, k->torso * 0.2f), v3(0, 0, zs * 0.9f), 12, 4, hi, 0, 0.7f);                                              /* polished chest plate */
      ring3(add3(c, BH(0, -k->torso * 0.2f)), v3(up.x, up.y, 0), 0.55f * sc, 3.4f * sc, fr);                                                                                    /* lower chest seam */
      if (mk != pl) box(add3(c, BH(3.4f * sc, -1.4f * sc)), BH(0.2f * sc, 0), BH(0, 0.7f * sc), v3(0, 0, zs * 0.45f), mk, 0.8f);
      ellm(add3(c, BH(3.45f * sc, 1.9f * sc)), BH(0.3f * sc, 0), BH(0, 0.8f * sc), v3(0, 0, 0.8f * sc), 8, 3, eye, 0, 0.9f); }                                                   /* red dot sensor on the chest */
    { V3 c = BAT(1.02f, 0.2f * sc, 0); ellm(add3(c, BH(0.2f * sc, -0.4f * sc)), BH(3.0f * sc, 0), BH(0, 1.8f * sc), v3(0, 0, zs * 0.95f), 12, 4, pl, 4, 0.6f);                         /* shoulder yoke / neck collar */
      ring3(add3(c, BH(0.6f * sc, 0.5f * sc)), v3(up.x, up.y, 0), 0.5f * sc, 1.9f * sc, fr); }
    for (int sd = -1; sd <= 1; sd += 2) { V3 c = BAT(0.97f, 0.0f, sd * zs * 1.15f);                                                                                              /* big domed shoulder plates */
        ellm(c, BH(3.0f * sc, 0), BH(0, 2.7f * sc), v3(0, 0, 2.5f * sc), 12, 5, pl, 0, 0.5f);
        ellm(add3(c, BH(0.7f * sc, 0.7f * sc)), BH(2.1f * sc, 0), BH(0, 1.5f * sc), v3(0, 0, 2.6f * sc), 10, 4, hi, 0, 0.7f);
        ring3(c, v3(0, 0, 1), 0.5f * sc, 2.4f * sc, fr);
        if (sd > 0) ellm(add3(c, v3(BH(0.6f * sc, 0.2f * sc).x, BH(0.6f * sc, 0.2f * sc).y, 2.5f * sc)), v3(0.7f * sc, 0, 0), v3(0, -0.7f * sc, 0), v3(0, 0, 0.35f * sc), 8, 2, eye, 0, 0.9f); }   /* red sensor dot on the shoulder */
    group();                                                                                                                                                                     /* the head: a tall oval plate sunk into the top of the chest */
    { float tl = (p->lean + p->htilt) * PI_F / 180.0f; V hu = v2(sinf(tl), -cosf(tl)), hf = v2(cosf(tl), sinf(tl)); V3 c = vz(v2(k->head.x, k->head.y + 1.7f * sc), 0);
      #define HH(f, u, z) v3(c.x + hf.x * (f) + hu.x * (u), c.y + hf.y * (f) + hu.y * (u), (z))
      ellm(HH(0.5f * hr, 0, 0), v3(hf.x * 0.95f * hr, hf.y * 0.95f * hr, 0), v3(hu.x * 1.55f * hr, hu.y * 1.55f * hr, 0), v3(0, 0, 0.9f * hr), 12, 5, pl, 0, 0);                  /* tall oval */
      ellm(HH(1.05f * hr, 0.25f * hr, 0), v3(hf.x * 0.5f * hr, hf.y * 0.5f * hr, 0), v3(hu.x * 1.0f * hr, hu.y * 1.0f * hr, 0), v3(0, 0, 0.6f * hr), 10, 4, shade(fr, 1.3f), 0, 0.5f);   /* dark sensor panel */
      ellm(HH(1.42f * hr, 0.55f * hr, 0), v3(hf.x * 0.2f * hr, hf.y * 0.2f * hr, 0), v3(hu.x * 0.24f * hr, hu.y * 0.24f * hr, 0), v3(0, 0, 0.24f * hr), 8, 2, eye, 0, 0.9f);  /* red eye */
      #undef HH
    }
    for (int s = 1; s >= 0; s--) {                                                                                                                                              /* arms: the near arm carries the wrist blaster, the far arm the wrist rocket */
        group();
        float z = (s == 0 ? 1.0f : -1.0f) * zs * 1.15f; V3 sp0 = vz(k->shp[s], z), el = vz(k->elbow[s], z), hd = vz(k->hand[s], z);
        drod(sp0, el, 1.45f * sc, 1.2f * sc, fr, 8); drod(lerp3(sp0, el, 0.15f), lerp3(sp0, el, 0.85f), 1.65f * sc, 1.35f * sc, pl, 9); djt(el, 1.4f * sc, fr);
        drod(el, hd, 1.25f * sc, 1.45f * sc, fr, 8); drod(lerp3(el, hd, 0.15f), lerp3(el, hd, 0.75f), 1.55f * sc, 1.7f * sc, pl, 9);
        V3 d = sub3(hd, el); float L = len3(d) + 1e-4f; d = mul3(d, 1.0f / L); V3 nz = v3(-d.y, d.x, 0);
        if (s == 0) {                                                                                                                                                           /* wrist blaster: a housing on the forearm with twin barrels */
            box(add3(lerp3(el, hd, 0.7f), mul3(nz, 0.9f * sc)), mul3(d, 2.4f * sc), mul3(nz, 0.8f * sc), v3(0, 0, 1.2f * sc), fr, 0.3f);
            for (int sd = -1; sd <= 1; sd += 2) { V3 a = add3(hd, v3(d.x * 0.2f * sc, d.y * 0.2f * sc, sd * 0.65f * sc)), b = add3(a, mul3(d, 5.8f * sc));
                a = add3(a, mul3(nz, 0.9f * sc)); b = add3(b, mul3(nz, 0.9f * sc));
                drod(a, b, 0.46f * sc, 0.36f * sc, dk, 6); ring3(lerp3(a, b, 0.72f), d, 0.5f * sc, 0.6f * sc, shade(fr, 1.7f)); ring3(lerp3(a, b, 0.4f), d, 0.4f * sc, 0.55f * sc, shade(fr, 1.4f));
                if (p->hasw) ellm(add3(b, mul3(d, 0.8f * sc)), v3(0.9f * sc, 0, 0), v3(0, -0.9f * sc, 0), v3(0, 0, 0.9f * sc), 6, 2, RGB(255, 120, 90), 0, 1.0f); }
        } else {                                                                                                                                                                /* wrist rocket: a fat launch tube under the forearm with a red-tipped warhead */
            V3 a = add3(lerp3(el, hd, 0.35f), mul3(nz, 1.1f * sc)), b = add3(hd, mul3(d, 1.4f * sc)); b = add3(b, mul3(nz, 1.1f * sc));
            drod(a, b, 1.05f * sc, 1.05f * sc, fr, 8); ring3(lerp3(a, b, 0.2f), d, 0.45f * sc, 1.2f * sc, shade(fr, 1.6f)); ring3(lerp3(a, b, 0.85f), d, 0.5f * sc, 1.2f * sc, shade(fr, 1.6f));
            V3 w0 = add3(b, mul3(d, 0.1f * sc)), w1 = add3(w0, mul3(d, 2.4f * sc)); drod(w0, w1, 0.85f * sc, 0.4f * sc, pl, 8); cone(w1, add3(w1, mul3(d, 1.6f * sc)), 0.4f * sc, 6, eye);   /* warhead */
            T(add3(a, mul3(nz, 1.0f * sc)), add3(a, add3(mul3(nz, 2.0f * sc), mul3(d, -1.0f * sc))), add3(a, add3(mul3(nz, 1.0f * sc), mul3(d, 1.8f * sc))), a, fr, 0, 0.3f); }
    }
    g_shine = 0; (void)tick; (void)p;
    #undef BAT
    #undef BH
}

/* ---------------------------------------------------------------- Droideka */
static void build_deka(const ModelSpec *sp, const Pose *p) {
    float sc = sp->scale; int rich = !g_fast;
    u32 cu = hexc(sp->col[MC_OUTFIT]), fr = hexc(sp->col[MC_OUTFIT2]), in = hexc(sp->col[MC_SKIN]), mk = hexc(sp->col[MC_ACCENT]), eye = hexc(sp->col[MC_EYE]);
    u32 gm = mixc(fr, RGB(150, 154, 164), 0.5f), cu2 = shade(cu, 1.2f), cu3 = shade(cu, 0.72f), dk = RGB(18, 18, 22);
    float lean = p->lean * 0.4f * PI_F / 180.0f, cx = sinf(lean) * 6.0f * sc, bob = p->hy * 0.4f; g_dy = 0; g_shine = 120;
    if (g_roll) {                                                                                                                                                                /* wheel form: hood arcs and leg blades close into one spinning ring around the ball */
        float R = 9.4f * sc, cy = -R - 0.6f * sc, ang0 = g_tickg * 0.42f; group();
        for (int i = 0; i < 3; i++) {
            float a0 = ang0 + i * 2.0944f;
            for (int zi = -1; zi <= 1; zi++) for (int q = 0; q < 6; q++) { float u0 = a0 + (q - 3.0f) * 0.19f, u1 = a0 + (q - 2.0f) * 0.19f, zz = zi * 2.3f * sc;                    /* hood arcs: ribbed copper */
                drod(v3(cx + cosf(u0) * R, cy + sinf(u0) * R, zz), v3(cx + cosf(u1) * R, cy + sinf(u1) * R, zz), 1.45f * sc, 1.45f * sc, (q + zi) & 1 ? cu : cu2, 6); }
            for (int q = 0; q < 3; q++) { float u0 = a0 + 1.05f + (q - 1.5f) * 0.16f, u1 = u0 + 0.16f;                                                                            /* leg blade between the arcs */
                drod(v3(cx + cosf(u0) * R, cy + sinf(u0) * R, 0), v3(cx + cosf(u1) * R, cy + sinf(u1) * R, 0), 1.9f * sc, 1.9f * sc, gm, 6); }
            V3 hub = v3(cx, cy, 0), mid = v3(cx + cosf(a0 + 1.05f) * R * 0.96f, cy + sinf(a0 + 1.05f) * R * 0.96f, 0); drod(hub, mid, 0.8f * sc, 1.1f * sc, fr, 5); }
        group();
        ellm(v3(cx, cy, 0), v3(5.2f * sc, 0, 0), v3(0, -5.2f * sc, 0), v3(0, 0, 4.9f * sc), 14, 5, cu, 0, 0.3f);                                                                  /* the ball */
        ring3(v3(cx, cy, 0), v3(1, 0, 0), 0.5f * sc, 5.25f * sc, dk);                                                                                                            /* seam between the two shell halves */
        ellm(v3(cx + 4.7f * sc, cy - 0.8f * sc, 1.4f * sc), v3(0.8f * sc, 0, 0), v3(0, -0.9f * sc, 0), v3(0, 0, 0.9f * sc), 8, 2, eye, 0, 0.9f);
        ellm(v3(cx + 4.7f * sc, cy - 0.8f * sc, -1.4f * sc), v3(0.8f * sc, 0, 0), v3(0, -0.9f * sc, 0), v3(0, 0, 0.9f * sc), 8, 2, eye, 0, 0.9f);
        g_shine = 0; return;
    }
    /* standing form */
    float H = -12.5f * sc + bob, swing = (p->legF[0] - 90.0f) * 0.04f * sc;
    group();
    for (int i = 0; i < 3; i++) {                                                                                                                                                /* i = 0 far front leg, 1 rear leg, 2 near front leg: thick gunmetal blades, ball knees, clawed feet */
        float z = i == 0 ? -4.4f * sc : (i == 1 ? 0.0f : 4.4f * sc), fx = i == 1 ? -7.2f * sc : 4.8f * sc, sw = i == 1 ? -swing : swing * (i == 0 ? -1 : 1);
        V3 hp = v3(cx + (i == 1 ? -3.4f : 2.6f) * sc, H + 2.4f * sc, z * 0.75f), kn = v3(cx + fx * 1.2f + sw * 0.6f, H - 0.4f * sc, z * 1.45f), an = v3(cx + fx * 1.6f + sw, -3.0f * sc, z * 1.55f);
        if (i == 2) group();
        tube(hp, kn, 2.1f * sc, 1.1f * sc, 1.7f * sc, 0.95f * sc, 7, gm, 0, 0); djt(hp, 1.9f * sc, fr);
        djt(kn, 1.8f * sc, shade(gm, 1.3f));                                                                                                                                     /* ball knee joint */
        tube(kn, an, 1.7f * sc, 0.95f * sc, 1.25f * sc, 0.8f * sc, 7, gm, 0, 0); tube(lerp3(kn, an, 0.18f), lerp3(kn, an, 0.6f), 1.95f * sc, 1.2f * sc, 1.8f * sc, 1.1f * sc, 7, shade(gm, 0.8f), 0, 0);
        djt(an, 1.2f * sc, fr);
        for (int c = -1; c <= 1; c++) { V3 tp = v3(an.x + (c == 0 ? 3.8f : 2.4f) * sc + sw * 0.15f, 0.0f, an.z + c * 1.7f * sc); tube(add3(an, v3(0, 0.2f * sc, 0)), tp, 0.7f * sc, 0.55f * sc, 0.25f * sc, 0.2f * sc, 5, fr, 0, 0); }   /* claws */
        if (i == 0) group();
    }
    group();
    ellm(v3(cx - 0.4f * sc, H, 0), v3(5.0f * sc, 0, 0), v3(0, -5.0f * sc, 0), v3(0, 0, 4.7f * sc), 14, 5, cu, 0, 0.3f);                                                          /* copper ball body */
    ring3(v3(cx - 0.4f * sc, H, 0), v3(0, 1, 0), 0.45f * sc, 5.05f * sc, dk);                                                                                                  /* the seam between the two halves */
    ellm(v3(cx - 0.4f * sc + 1.3f * sc, H + 1.4f * sc, 3.0f * sc), v3(2.2f * sc, 0, 0), v3(0, -1.9f * sc, 0), v3(0, 0, 0.5f * sc), 8, 3, cu2, 0, 0.6f);                              /* highlight panel */
    /* black ribbed spine column */
    V3 sb = v3(cx - 0.2f * sc, H - 4.2f * sc, 0), st = v3(cx + 0.6f * sc, H - 9.4f * sc, 0);
    drod(sb, st, 1.7f * sc, 1.45f * sc, fr, 8);
    for (int q = 0; q < 5; q++) ring3(lerp3(sb, st, 0.1f + 0.2f * q), nrm3(sub3(st, sb)), 0.55f * sc, 1.95f * sc, q & 1 ? gm : shade(fr, 1.2f));
    /* side plates with holes */
    for (int sd = -1; sd <= 1; sd += 2) { V3 c = v3(cx + 0.2f * sc, H - 7.2f * sc, sd * 2.3f * sc);
        ellm(c, v3(2.6f * sc, 0, 0), v3(0, -3.0f * sc, 0), v3(0, 0, 0.55f * sc), 10, 3, gm, 0, 0.3f);
        if (rich) for (int h = 0; h < 3; h++) ellm(add3(c, v3((h - 1) * 1.1f * sc, -0.4f * sc * (h & 1), sd * 0.5f * sc)), v3(0.4f * sc, 0, 0), v3(0, -0.4f * sc, 0), v3(0, 0, 0.1f * sc), 6, 2, dk, 0, 0.9f); }
    /* sensor head: a flat copper plate with two red eyes */
    box(v3(cx + 2.6f * sc, H - 9.2f * sc, 0), v3(2.4f * sc, 0, 0), v3(0, 0.9f * sc, 0), v3(0, 0, 2.5f * sc), cu2, 0.5f);
    ellm(v3(cx + 4.9f * sc, H - 9.2f * sc, 0), v3(0.6f * sc, 0, 0), v3(0, -0.9f * sc, 0), v3(0, 0, 2.2f * sc), 8, 3, cu3, 0, 0.6f);
    for (int sd = -1; sd <= 1; sd += 2) ellm(v3(cx + 5.3f * sc, H - 9.2f * sc, sd * 1.2f * sc), v3(0.5f * sc, 0, 0), v3(0, -0.8f * sc, 0), v3(0, 0, 0.8f * sc), 8, 2, eye, 0, 0.9f);
    /* the hood: ribbed copper arcs that rise behind the body and curl forward over the head */
    { V3 C = v3(cx - 2.2f * sc, H - 6.0f * sc, 0); float R = 8.4f * sc;
      for (int a = 0; a < 4; a++) { float zz = (a < 2 ? -1 : 1) * (a & 1 ? 1.1f : 3.3f) * sc; int near = zz > 0;
          if (near && a == 2) group();
          for (int q = 0; q < 9; q++) { float f0 = (28.0f + q * 19.0f) * PI_F / 180.0f, f1 = (28.0f + (q + 1) * 19.0f) * PI_F / 180.0f, rr = R - 0.35f * sc * (a & 1);
              u32 col = (q & 1) ? cu : cu2; if (q == 0 || q == 8) col = cu3;
              tube(v3(C.x + cosf(f0) * rr, C.y - sinf(f0) * rr, zz), v3(C.x + cosf(f1) * rr, C.y - sinf(f1) * rr, zz), 1.5f * sc, 0.95f * sc, 1.5f * sc, 0.95f * sc, 6, col, 0, 0); } } }
    /* arms: long, jointed, each ending in a spring-barrel twin blaster */
    float aang = (p->hasw ? p->wang : 8.0f) * PI_F / 180.0f; V3 ad = v3(cosf(aang), sinf(aang), 0);
    for (int sd = -1; sd <= 1; sd += 2) {
        group();
        V3 sh0 = v3(cx + 3.0f * sc, H - 5.4f * sc, sd * 4.6f * sc), el = add3(sh0, v3(2.8f * sc, 3.2f * sc, sd * 1.4f * sc)), wr = add3(el, mul3(ad, 5.4f * sc));
        djt(sh0, 1.4f * sc, gm); drod(sh0, el, 1.15f * sc, 0.95f * sc, fr, 7); ring3(lerp3(sh0, el, 0.5f), nrm3(sub3(el, sh0)), 0.5f * sc, 1.3f * sc, gm);
        djt(el, 1.25f * sc, gm); drod(el, wr, 1.0f * sc, 1.15f * sc, fr, 7);
        V3 nzv = v3(-ad.y, ad.x, 0);
        box(add3(wr, mul3(ad, 1.6f * sc)), mul3(ad, 1.9f * sc), mul3(nzv, 1.3f * sc), v3(0, 0, 1.5f * sc), shade(gm, 0.85f), 0.3f);                                                 /* blaster housing */
        for (int b = -1; b <= 1; b += 2) { V3 a = add3(wr, add3(mul3(ad, 3.0f * sc), mul3(nzv, b * 0.75f * sc))), e = add3(a, mul3(ad, 6.4f * sc));
            drod(a, e, 0.4f * sc, 0.34f * sc, dk, 6);
            for (int c = 0; c < 4; c++) ring3(lerp3(a, e, 0.2f + 0.2f * c), ad, 0.3f * sc, 0.6f * sc, gm);                                                                      /* the barrel spring coils */
            if (p->hasw) ellm(add3(e, mul3(ad, 0.8f * sc)), v3(0.9f * sc, 0, 0), v3(0, -0.9f * sc, 0), v3(0, 0, 0.9f * sc), 6, 2, RGB(255, 120, 90), 0, 1.0f); }
    }
    g_shine = 0; (void)in; (void)mk;
}

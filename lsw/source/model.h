#ifndef MODEL_H
#define MODEL_H
/* Live-drawn character models: every fighter is a posed skeleton drawn each frame from shaded shapes (no sprite sheets).
   Data (looks + poses) comes from tools/gen_models.py -> model_data.h. */
#include "plat.h"
enum { MC_OUTFIT, MC_OUTFIT2, MC_BOOTS, MC_BELT, MC_HAIR, MC_HELMET, MC_VISOR, MC_CLOAK, MC_SKIRTCOL, MC_HOOD, MC_HAT, MC_VEST, MC_BANDOLIER,
       MC_GLOVE, MC_SKIN, MC_HORNCOL, MC_CAPE_BACK, MC_EYE, MC_ACCENT, MC_BLADE, MC_PAINT2, MC_PAINT3, MC_COUNT };
enum { MF_SLEEVES = 1, MF_PACK = 2, MF_CHEST = 4, MF_CROSSGUARD = 8, MF_ARMS4 = 16, MF_BEARD = 32, MF_STACHE = 64, MF_TATTOO = 128, MF_WRINKLES = 256,
       MF_LEKKU = 512, MF_MONTRALS = 1024, MF_HORNS = 2048, MF_FINS = 4096, MF_SNOUT = 8192, MF_JAWTUSKS = 16384,
       MF_GOATEE = 32768, MF_SCAR = 65536, MF_TUBES = 131072, MF_TATTOO2 = 262144, MF_MARKINGS = 524288, MF_HORNS9 = 1048576, MF_CYBORG = 2097152, MF_DAMAGED = 4194304, MF_BRAID = 8388608 };
typedef struct {
    u32 col[MC_COUNT]; unsigned have, flags; float scale, blade_len, prop[8];
    unsigned char style, weapon, body, helm, hair, skirt, ears; float cloak_len;
} ModelSpec;
typedef struct { float lean, htilt, hx, hy; short armF[2], armB[2], legF[2], legB[2]; float wang, wind; unsigned char hasw, whand; } Pose;

void model_set_shadow(int on);
enum { PR_PILLAR, PR_CRATE, PR_TREE, PR_ROCK, PR_DOME, PR_SPIRE, PR_TORCH, PR_CONSOLE, PR_TURRET, PR_CRYSTAL, PR_BANNER, PR_PIPE, PR_VAPOR, PR_TENT, PR_ARCH, PR_LAMP, PR_DEADTREE, PR_PYRAMID, PR_WALKER, PR_MAST, PR_COUNT };
void model_prop_obj(int kind, float x, float y, float k, float rot, float w, float h, int chunk, int hp, int tick);   /* a throwable/cuttable arena prop: x,y = screen centre, k = zoom, rot in radians */
void model_prop(int kind, int var, int x, int ground_y, float k, int tick, unsigned c1, unsigned c2, float scale, float depth);   /* arena prop (see props.h); depth = how far behind the fighters */
int  model_is_fast(void);
int  model_last_tris(void);                      /* triangles in the last model_draw (for tests) */
void model_set_arm(int ext);                      /* R2's tool arm for the next model_draw: 0 = stowed, 1..101 = extended (percent + 1) */
void model_set_roll(int r);                      /* 1 = the Droideka is rolling in wheel form for the next model_draw */
void model_set_jet(int j);                       /* jetpack flame for the next model_draw: 0 off, 1 idle, 2 thrusting */
/* 1 = the next model_draw also casts a shadow on the floor (use when the fighter stands on something) */
void model_set_hd(int hd);                                              /* 1 = HD: more facets and smoothed limb profiles (about 2x the triangles; ignored while fast is on) */
void model_set_fast(int fast);                                          /* 1 = cheaper drawing (no shading streaks, fewer outline shapes) for slow machines */
int  model_count(void);
/* ---- lighting ("shader") controls: a lighting environment per arena + moving point lights, evaluated per vertex ---- */
typedef struct {
    float kx, ky, kz;          /* direction TO the key light, view space (x right, y down, z toward the viewer) */
    float key[3];              /* key light colour (1,1,1 = white) */
    float sky[3], ground[3];   /* hemisphere ambient: surfaces facing up get sky, facing down get ground bounce */
    float rim[3];              /* back-rim light colour (0 = none) */
} LightEnv;
void model_set_env(const LightEnv *e);                 /* NULL = the neutral default environment */
void model_set_lighting(int full);                     /* 1 = full lighting (default), 0 = basic old-style shading (cheaper) */
void model_lights_clear(void);                         /* forget this frame's point lights */
void model_light_add(float sx, float sy, float radius, u32 col, float strength);   /* screen-space point light (pixels) */
int  model_blade_color(int preset, int skin, u32 *col);                            /* 1 and the blade colour if this fighter carries lightsabers */
void model_glow(float cx, float cy, float r, u32 col, int alpha);                  /* soft radial glow disc (alpha at the centre, 0 at the rim) */
const Pose *model_pose(int preset, int frame);                         /* the pose table entry for a frame id (FR_*) */
void model_pose_ease(Pose *cur, const Pose *tgt, float t);              /* move cur toward tgt (t = 0..1)           */
/* Draw a fighter. (x, foot_y) = feet on screen; k = pixels per design unit (1.0 at the default battle zoom). tint: WHITE = none,
   other RGB multiplies the colours, alpha < 255 washes them toward light blue. tick drives cloth/wind motion. */
void model_draw(int preset, int skin, int cut, const Pose *pose, int x, int foot_y, float k, int flip, u32 tint, int tick);
/* Head centre and radius in design units relative to (x, foot_y), for portrait crops. */
void model_head(int preset, int skin, const Pose *pose, float *hx, float *hy, float *hr);
void model_weapon_preview(int is_saber, int kind, int x, int y, float k, u32 col);
void model_draw_frame(int preset, int skin, int cut, int frame, int x, int foot_y, float k, int flip, u32 tint, int tick);
#endif

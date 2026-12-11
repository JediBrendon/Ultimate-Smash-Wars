#ifndef SYNTH_H
#define SYNTH_H
/* Portable synthesizer: all sound effects, voices, ambience and music are generated from code (no audio files, nothing sampled or copied). */
enum { SY_MOVE = 10, SY_OK, SY_BACK, SY_BEEP, SY_GO, SY_WIN,                    /* 0..9 are the SFX_* ids from game.h */
       SY_V_ATK, SY_V_HURT, SY_V_KO, SY_V_INTRO, SY_V_WIN, SY_BREATH,
       SY_STEP0, SY_STEP1, SY_STEP2, SY_STEP3, SY_STEP4, SY_STEP5,      /* footstep / landing per floor material: stone, metal, sand, ice, rock, earth (vol >= 90 = a heavy landing) */
       SY_IGNITE, SY_BOLTHIT, SY_COUNT };       /* SY_BOLTHIT = 29 = SFX_BOLT in game.h */                                           /* saber ignition for the fighters that carry one */   /* 16.. = per-fighter voice events */
enum { MUS_NONE, MUS_TITLE, MUS_MENU, MUS_BATTLE0, MUS_BATTLE1, MUS_BATTLE2, MUS_BATTLE3, MUS_BATTLE4, MUS_BATTLE5, MUS_RESULTS, MUS_COUNT };
#define SYNTH_RATE 32000
void synth_init(void);                                       /* optional: builds tables; called lazily otherwise */
void synth_sfx(int id);                                      /* UI sounds and generic effects, centred */
void synth_sfx_who(int id, int preset, int pan, int vol);    /* fighter-flavoured effect: preset 0..39 (or -1), pan -100..100, vol 0..100 */
void synth_music(int track);                                 /* MUS_NONE stops */
int  synth_battle_track(int stage);                          /* which of the six battle tracks suits an arena */
void synth_ambient(int stage);                               /* looping arena atmosphere; -1 stops */
void synth_volume(float music, float sfx);                   /* 0..1 each */
void synth_mix(short *out, int frames);                      /* interleaved stereo 16-bit */
int  synth_selftest(char *report, int cap);                  /* returns number of problems found in song data */
#endif

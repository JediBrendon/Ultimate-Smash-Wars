/* Minimal stand-ins for libctru declarations - syntax/type check of main_3ds.c ONLY (no 3DS toolchain on this machine). */
#ifndef STUB_3DS_H
#define STUB_3DS_H
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int Result;
#define R_FAILED(r) ((r) < 0)
enum { KEY_A = 1, KEY_B = 2, KEY_SELECT = 4, KEY_START = 8, KEY_DRIGHT = 16, KEY_DLEFT = 32, KEY_DUP = 64, KEY_DDOWN = 128, KEY_R = 256, KEY_L = 512, KEY_X = 1024, KEY_Y = 2048, KEY_ZL = 1 << 14, KEY_ZR = 1 << 15, KEY_TOUCH = 1 << 20 };
typedef struct { short dx, dy; } circlePosition; typedef struct { u16 px, py; } touchPosition;
unsigned long long osGetTime(void); void osSetSpeedupEnable(bool e); void gfxInitDefault(void); void gfxExit(void); Result romfsInit(void); Result romfsExit(void); bool aptMainLoop(void);
void hidScanInput(void); u32 hidKeysHeld(void); void hidCircleRead(circlePosition *p); void hidTouchRead(touchPosition *p);
typedef enum { NDSP_OUTPUT_STEREO } ndspOutputMode; typedef enum { NDSP_INTERP_LINEAR } ndspInterp; typedef enum { NDSP_FORMAT_STEREO_PCM16 } ndspFormat; enum { NDSP_WBUF_DONE = 3 };
typedef struct { void *data_vaddr; u32 nsamples; u8 status; } ndspWaveBuf;
Result ndspInit(void); void ndspExit(void); void ndspSetOutputMode(ndspOutputMode m); void ndspChnReset(int c); void ndspChnSetInterp(int c, ndspInterp i); void ndspChnSetRate(int c, float r);
void ndspChnSetFormat(int c, ndspFormat f); void ndspChnWaveBufAdd(int c, ndspWaveBuf *b); void DSP_FlushDataCache(const void *p, u32 sz); void *linearAlloc(size_t n); void linearFree(void *p);
#endif

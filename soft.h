#ifndef SOFT_H
#define SOFT_H
/* Software rasterizer implementing the gfx_* part of plat.h. Used by the headless and SDL2 backends. */
#include "plat.h"
int  soft_load_pak(const char *path);              /* returns number of images indexed, 0 on failure */
const unsigned char *soft_framebuffer(int screen); /* RGBA bytes, TOP_W x TOP_H or BOT_W x BOT_H     */
int  soft_fb_width(int screen);
int  soft_fb_height(int screen);
void soft_shutdown(void);
#endif

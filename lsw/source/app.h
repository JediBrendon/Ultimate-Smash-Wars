#ifndef APP_H
#define APP_H
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "plat.h"
#include "game.h"
#include "assets_gen.h"
#include "synth.h"

#define GOLD RGB(255, 214, 64)
#define WHITE RGB(255, 255, 255)
#define GREY RGB(160, 168, 190)
#define DIM RGB(90, 96, 120)
static const u32 PCOL[4] = { RGB(255, 84, 84), RGB(84, 150, 255), RGB(96, 220, 110), RGB(255, 205, 64) };   /* P1..P4 */

/* ---- ui.c ---- */
typedef struct { unsigned pressed, held, repeat; int tap, tx, ty, touching; } Nav;   /* menu input, merged from every pad */
void ui_init(void);
int  ui_text_w(const char *s, int scale);
void ui_text(int x, int y, const char *s, u32 col, int scale);          /* with drop shadow */
void ui_text_plain(int x, int y, const char *s, u32 col, int scale);
void ui_text_c(int cx, int y, const char *s, u32 col, int scale);
void ui_text_r(int rx, int y, const char *s, u32 col, int scale);
int  ui_wrap(int x, int y, int w, const char *s, u32 col);               /* returns y after the last line */
void ui_panel(int x, int y, int w, int h, u32 fill, u32 border);
void ui_bar(int x, int y, int w, int h, float frac, u32 col);
void ui_button(int x, int y, int w, int h, const char *label, int selected);
int  ui_hit(const Nav *n, int x, int y, int w, int h);                   /* tapped inside this rectangle this frame */
void ui_portrait(int preset, int x, int y, int size);
void ui_logo(int cx, int y, int w);
void ui_bg(int idx, int dim_alpha);
void ui_fade_overlay(int alpha);
void ui_stars(int w, int h, int t);
extern int ui_img_font, ui_img_logo, ui_img_port, ui_img_title;

/* ---- render.c (battle drawing) ---- */
void render_begin(Match *m);                        /* load sheets, reset camera and effects */
void render_end(void);
void render_set_lighting(int full);                 /* 1 = full per-arena lighting, glow and vignette (default), 0 = basic shading */
void render_set_camera(int wide);                  /* 0 = tracking camera that follows the player (default), 1 = wide camera that frames everyone */
void render_update(Match *m, int shake_on);         /* spawn effects from what happened this frame, move camera */
void render_top(const Match *m, int countdown, int show_hitboxes);
void render_item_icon(int kind, int cx, int cy, int r);   /* small item icon, r = radius in pixels */
void render_bottom_hud(const Match *m, int selected_row);
void render_frame_xy(int preset, int skin, int frame, int x, int foot_y, int px, int flip, u32 tint);  /* draw one cell, px = size of the cell */
int  render_frame_for(const Match *m, int i);
#endif

#define LSW_BUILD "ULTIMATE CONTROLS 1211-39"

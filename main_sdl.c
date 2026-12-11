/* PC backend (SDL2): window with the two 3DS screens stacked, keyboard / mouse / gamepad input, synth audio.
   Build: see pc/Makefile (needs SDL2 development files). The game logic itself lives in the portable files. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SDL2/SDL.h>
#include "soft.h"
#include "synth.h"

#define CANVAS_W 400
#define CANVAS_H 480
#define BOT_X 40
#define BOT_Y 240

static SDL_AudioDeviceID audio_dev;
static SDL_GameController *ctrl[MAX_PADS];
static int ctrl_count;

int plat_pad_count(void) { return ctrl_count > 2 ? (ctrl_count > MAX_PADS ? MAX_PADS : ctrl_count) : 2; }
int plat_save(const void *d, int n) { FILE *f = fopen("lsw_save.bin", "wb"); if (!f) return 0; int ok = fwrite(d, 1, (size_t)n, f) == (size_t)n; fclose(f); return ok; }
int plat_load(void *d, int n) { FILE *f = fopen("lsw_save.bin", "rb"); if (!f) return 0; int ok = fread(d, 1, (size_t)n, f) == (size_t)n; fclose(f); return ok; }

static void audio_cb(void *ud, Uint8 *stream, int len) { (void)ud; synth_mix((short *)stream, len / 4); }

static unsigned keys_to_pad(const Uint8 *k, const SDL_Scancode *map, float *lx, float *ly) {
    /* map: up down left right A B X Y L R START SELECT */
    unsigned h = 0;
    if (k[map[0]]) h |= K_UP; if (k[map[1]]) h |= K_DOWN; if (k[map[2]]) h |= K_LEFT; if (k[map[3]]) h |= K_RIGHT;
    if (k[map[4]]) h |= K_A; if (k[map[5]]) h |= K_B; if (k[map[6]]) h |= K_X; if (k[map[7]]) h |= K_Y;
    if (k[map[8]]) h |= K_L; if (k[map[9]]) h |= K_R; if (k[map[10]]) h |= K_START; if (k[map[11]]) h |= K_SELECT;
    *lx = 0; *ly = 0; return h;
}

static unsigned pad_from_controller(SDL_GameController *c, float *lx, float *ly) {
    unsigned h = 0;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_UP)) h |= K_UP;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) h |= K_DOWN;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) h |= K_LEFT;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) h |= K_RIGHT;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_A)) h |= K_A;          /* south: attack / confirm */
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_B)) h |= K_B;          /* east: special / back    */
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_X)) h |= K_X;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_Y)) h |= K_Y;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) h |= K_L;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) h |= K_R;
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000) h |= K_ZL;
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000) h |= K_ZR;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_START)) h |= K_START;
    if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_BACK)) h |= K_SELECT;
    float x = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f, y = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
    if (x > -0.2f && x < 0.2f) x = 0; if (y > -0.2f && y < 0.2f) y = 0;
    *lx = x; *ly = y; return h;
}

static char *find_pak(void) {
    static char path[1024]; const char *cands[] = { "assets.pak", "pc_assets/assets.pak", "../pc_assets/assets.pak" };
    char *base = SDL_GetBasePath();
    if (base) { snprintf(path, sizeof path, "%sassets.pak", base); FILE *f = fopen(path, "rb"); if (f) { fclose(f); SDL_free(base); return path; } SDL_free(base); }
    for (int i = 0; i < 3; i++) { FILE *f = fopen(cands[i], "rb"); if (f) { fclose(f); snprintf(path, sizeof path, "%s", cands[i]); return path; } }
    return NULL;
}

int main(int argc, char **argv) {
    int max_frames = 0; for (int i = 1; i < argc; i++) if (!strcmp(argv[i], "--frames") && i + 1 < argc) max_frames = atoi(argv[++i]);     /* --frames N: self-test, exit after N frames */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) { fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()); return 1; }
    char *pak = find_pak(); if (!pak || !soft_load_pak(pak)) { fprintf(stderr, "cannot find assets.pak (run tools/pack_assets.py)\n"); return 1; }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_Window *win = SDL_CreateWindow("Ultimate Smash Wars", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 720, 864, SDL_WINDOW_RESIZABLE);
    if (!win) { fprintf(stderr, "window failed: %s\n", SDL_GetError()); return 1; }
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { fprintf(stderr, "renderer failed: %s\n", SDL_GetError()); return 1; }
    SDL_Texture *tex[2] = { SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, TOP_W, TOP_H), SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, BOT_W, BOT_H) };
    if (!tex[0] || !tex[1]) { fprintf(stderr, "texture failed: %s\n", SDL_GetError()); return 1; }
    for (int i = 0; i < SDL_NumJoysticks() && ctrl_count < MAX_PADS; i++) if (SDL_IsGameController(i)) { ctrl[ctrl_count] = SDL_GameControllerOpen(i); if (ctrl[ctrl_count]) ctrl_count++; }

    SDL_AudioSpec want; SDL_zero(want); want.freq = SYNTH_RATE; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 2048; want.callback = audio_cb;
    audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0); if (audio_dev) SDL_PauseAudioDevice(audio_dev, 0); else fprintf(stderr, "no audio: %s\n", SDL_GetError());

    /* keyboard layouts: P1 on the left of the keyboard (WASD + F attack, G special, H jump, Q or E shield, R or Left Shift smash; Z X C V also work), P2 on the right (arrows + , . / ; and the right Shift/Ctrl) */
    static const SDL_Scancode K1[12] = { SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_F, SDL_SCANCODE_G, SDL_SCANCODE_H, SDL_SCANCODE_T,
                                          SDL_SCANCODE_Q, SDL_SCANCODE_E, SDL_SCANCODE_RETURN, SDL_SCANCODE_TAB };
    static const SDL_Scancode K1B[12] = { 0, 0, 0, 0, SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C, SDL_SCANCODE_V, 0, 0, 0, 0 };
    static const SDL_Scancode K2[12] = { SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_COMMA, SDL_SCANCODE_PERIOD, SDL_SCANCODE_SLASH, SDL_SCANCODE_SEMICOLON,
                                          SDL_SCANCODE_RSHIFT, SDL_SCANCODE_RCTRL, SDL_SCANCODE_RETURN, SDL_SCANCODE_BACKSPACE };
    app_init();
    int running = 1, fullscreen = 0, frames = 0; Uint64 freq = SDL_GetPerformanceFrequency(), next = SDL_GetPerformanceCounter();
    while (running) {
        SDL_Event e; while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; }
        const Uint8 *k = SDL_GetKeyboardState(NULL);
        if (k[SDL_SCANCODE_ESCAPE]) running = 0;
        static int f11_prev; if (k[SDL_SCANCODE_F11] && !f11_prev) { fullscreen = !fullscreen; SDL_SetWindowFullscreen(win, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); } f11_prev = k[SDL_SCANCODE_F11];

        RawIn pads[MAX_PADS]; memset(pads, 0, sizeof pads);
        pads[0].held = keys_to_pad(k, K1, &pads[0].lx, &pads[0].ly) | keys_to_pad(k, K1B, &pads[0].lx, &pads[0].ly);
        pads[1].held = keys_to_pad(k, K2, &pads[1].lx, &pads[1].ly);
        if (k[SDL_SCANCODE_R] || k[SDL_SCANCODE_LSHIFT]) pads[0].held |= K_ZL;                  /* P1 smash modifier */
        if (k[SDL_SCANCODE_APOSTROPHE] || k[SDL_SCANCODE_RALT]) pads[1].held |= K_ZL;           /* P2 smash modifier */
        for (int c = 0; c < ctrl_count; c++) {
            float lx, ly; unsigned h = pad_from_controller(ctrl[c], &lx, &ly); pads[c].held |= h; if (fabsf(lx) > fabsf(pads[c].lx)) pads[c].lx = lx; if (fabsf(ly) > fabsf(pads[c].ly)) pads[c].ly = ly;
        }
        int ow, oh, ww, wh; SDL_GetRendererOutputSize(ren, &ow, &oh); SDL_GetWindowSize(win, &ww, &wh);
        float sc = (float)ow / CANVAS_W < (float)oh / CANVAS_H ? (float)ow / CANVAS_W : (float)oh / CANVAS_H; int ox = (int)((ow - CANVAS_W * sc) / 2), oy = (int)((oh - CANVAS_H * sc) / 2);
        int mx, my; Uint32 mb = SDL_GetMouseState(&mx, &my);
        if (mb & SDL_BUTTON_LMASK) {                              /* mouse acts as the touch screen */
            float px = (ww > 0 ? mx * (float)ow / ww : mx), py = (wh > 0 ? my * (float)oh / wh : my);
            int lx = (int)((px - ox) / sc) - BOT_X, ly = (int)((py - oy) / sc) - BOT_Y;
            if (lx >= 0 && lx < BOT_W && ly >= 0 && ly < BOT_H) { pads[0].touch = 1; pads[0].tx = lx; pads[0].ty = ly; }
        }
        if (audio_dev) SDL_LockAudioDevice(audio_dev);
        if (!app_frame(pads)) running = 0;
        if (audio_dev) SDL_UnlockAudioDevice(audio_dev);

        SDL_UpdateTexture(tex[0], NULL, soft_framebuffer(SCR_TOP), TOP_W * 4); SDL_UpdateTexture(tex[1], NULL, soft_framebuffer(SCR_BOT), BOT_W * 4);
        SDL_SetRenderDrawColor(ren, 18, 18, 26, 255); SDL_RenderClear(ren);
        SDL_Rect d0 = { ox, oy, (int)(TOP_W * sc), (int)(TOP_H * sc) }, d1 = { ox + (int)(BOT_X * sc), oy + (int)(BOT_Y * sc), (int)(BOT_W * sc), (int)(BOT_H * sc) };
        SDL_RenderCopy(ren, tex[0], NULL, &d0); SDL_RenderCopy(ren, tex[1], NULL, &d1); SDL_RenderPresent(ren);
        frames++; if (max_frames && frames >= max_frames) running = 0;
        next += freq / 60; Uint64 now = SDL_GetPerformanceCounter();                 /* hold 60 updates per second */
        if (next > now) SDL_Delay((Uint32)((next - now) * 1000 / freq)); else if (now - next > freq / 4) next = now;
    }
    if (audio_dev) SDL_CloseAudioDevice(audio_dev);
    for (int c = 0; c < ctrl_count; c++) SDL_GameControllerClose(ctrl[c]);
    soft_shutdown(); SDL_DestroyTexture(tex[0]); SDL_DestroyTexture(tex[1]); SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}

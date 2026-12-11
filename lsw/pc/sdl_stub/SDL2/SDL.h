/* MINIMAL SDL2 DECLARATIONS - used ONLY to compile-check and smoke-test main_sdl.c against an installed libSDL2 runtime
   when the real SDL2 development headers are not available (dummy video/audio drivers). Do not use for real builds:
   install SDL2 development files (libsdl2-dev / SDL2 for MinGW) and build with `make lsw`. */
#ifndef SDL_STUB_H
#define SDL_STUB_H
#include <string.h>
typedef unsigned char Uint8; typedef unsigned short Uint16; typedef unsigned int Uint32; typedef unsigned long long Uint64; typedef short Sint16;
typedef struct SDL_Window SDL_Window; typedef struct SDL_Renderer SDL_Renderer; typedef struct SDL_Texture SDL_Texture; typedef struct _SDL_GameController SDL_GameController;
typedef struct { int x, y, w, h; } SDL_Rect;
typedef Uint32 SDL_AudioDeviceID; typedef Uint16 SDL_AudioFormat; typedef int SDL_bool; typedef int SDL_Scancode;
typedef void (*SDL_AudioCallback)(void *userdata, Uint8 *stream, int len);
typedef struct { int freq; SDL_AudioFormat format; Uint8 channels, silence; Uint16 samples, padding; Uint32 size; SDL_AudioCallback callback; void *userdata; } SDL_AudioSpec;
typedef union { Uint32 type; Uint8 padding[56]; } SDL_Event;
#define SDL_INIT_AUDIO 0x10u
#define SDL_INIT_VIDEO 0x20u
#define SDL_INIT_GAMECONTROLLER 0x2000u
#define SDL_WINDOWPOS_CENTERED 0x2FFF0000
#define SDL_WINDOW_RESIZABLE 0x20
#define SDL_WINDOW_FULLSCREEN_DESKTOP 0x1001
#define SDL_RENDERER_SOFTWARE 1
#define SDL_RENDERER_ACCELERATED 2
#define SDL_RENDERER_PRESENTVSYNC 4
#define SDL_PIXELFORMAT_RGBA32 0x16762004u
#define SDL_TEXTUREACCESS_STREAMING 1
#define SDL_HINT_RENDER_SCALE_QUALITY "SDL_RENDER_SCALE_QUALITY"
#define AUDIO_S16SYS 0x8010
#define SDL_QUIT 0x100
#define SDL_BUTTON_LMASK 1
#define SDL_zero(x) memset(&(x), 0, sizeof(x))
enum { SDL_SCANCODE_A = 4, SDL_SCANCODE_C = 6, SDL_SCANCODE_D = 7, SDL_SCANCODE_E = 8, SDL_SCANCODE_F = 9, SDL_SCANCODE_G = 10, SDL_SCANCODE_H = 11, SDL_SCANCODE_Q = 20,
       SDL_SCANCODE_S = 22, SDL_SCANCODE_T = 23, SDL_SCANCODE_U = 24, SDL_SCANCODE_V = 25, SDL_SCANCODE_W = 26, SDL_SCANCODE_X = 27, SDL_SCANCODE_Y = 28, SDL_SCANCODE_Z = 29,
       SDL_SCANCODE_RETURN = 40, SDL_SCANCODE_ESCAPE = 41, SDL_SCANCODE_BACKSPACE = 42, SDL_SCANCODE_TAB = 43, SDL_SCANCODE_SEMICOLON = 51, SDL_SCANCODE_COMMA = 54, SDL_SCANCODE_PERIOD = 55, SDL_SCANCODE_SLASH = 56, SDL_SCANCODE_F11 = 68, SDL_SCANCODE_RCTRL = 228, SDL_SCANCODE_RSHIFT = 229, SDL_SCANCODE_RIGHT = 79, SDL_SCANCODE_LEFT = 80, SDL_SCANCODE_DOWN = 81, SDL_SCANCODE_UP = 82 };
typedef enum { SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_GUIDE, SDL_CONTROLLER_BUTTON_START,
       SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
       SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT } SDL_GameControllerButton;
typedef enum { SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY, SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY, SDL_CONTROLLER_AXIS_TRIGGERLEFT, SDL_CONTROLLER_AXIS_TRIGGERRIGHT } SDL_GameControllerAxis;
int SDL_Init(Uint32 flags); void SDL_Quit(void); const char *SDL_GetError(void); SDL_bool SDL_SetHint(const char *name, const char *value);
SDL_Window *SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags); void SDL_DestroyWindow(SDL_Window *w);
SDL_Renderer *SDL_CreateRenderer(SDL_Window *w, int index, Uint32 flags); void SDL_DestroyRenderer(SDL_Renderer *r);
SDL_Texture *SDL_CreateTexture(SDL_Renderer *r, Uint32 format, int access, int w, int h); void SDL_DestroyTexture(SDL_Texture *t);
int SDL_UpdateTexture(SDL_Texture *t, const SDL_Rect *rect, const void *pixels, int pitch);
int SDL_SetRenderDrawColor(SDL_Renderer *r, Uint8 R, Uint8 G, Uint8 B, Uint8 A); int SDL_RenderClear(SDL_Renderer *r);
int SDL_RenderCopy(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *src, const SDL_Rect *dst); void SDL_RenderPresent(SDL_Renderer *r);
int SDL_GetRendererOutputSize(SDL_Renderer *r, int *w, int *h); void SDL_GetWindowSize(SDL_Window *w, int *wd, int *ht); int SDL_SetWindowFullscreen(SDL_Window *w, Uint32 flags);
int SDL_PollEvent(SDL_Event *e); const Uint8 *SDL_GetKeyboardState(int *numkeys); Uint32 SDL_GetMouseState(int *x, int *y);
int SDL_NumJoysticks(void); SDL_bool SDL_IsGameController(int idx); SDL_GameController *SDL_GameControllerOpen(int idx); void SDL_GameControllerClose(SDL_GameController *c);
Uint8 SDL_GameControllerGetButton(SDL_GameController *c, SDL_GameControllerButton b); Sint16 SDL_GameControllerGetAxis(SDL_GameController *c, SDL_GameControllerAxis a);
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *dev, int iscapture, const SDL_AudioSpec *desired, SDL_AudioSpec *obtained, int allowed);
void SDL_PauseAudioDevice(SDL_AudioDeviceID d, int pause); void SDL_LockAudioDevice(SDL_AudioDeviceID d); void SDL_UnlockAudioDevice(SDL_AudioDeviceID d); void SDL_CloseAudioDevice(SDL_AudioDeviceID d);
Uint64 SDL_GetPerformanceFrequency(void); Uint64 SDL_GetPerformanceCounter(void); void SDL_Delay(Uint32 ms); char *SDL_GetBasePath(void); void SDL_free(void *p);
#endif

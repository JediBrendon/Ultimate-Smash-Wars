#ifndef STUB_C2D_H
#define STUB_C2D_H
#include "3ds.h"
typedef struct { u16 width, height; float left, top, right, bottom; } Tex3DS_SubTexture; typedef struct C3D_Tex C3D_Tex; typedef struct C3D_RenderTarget C3D_RenderTarget; typedef struct C2D_SpriteSheet_s *C2D_SpriteSheet;
typedef struct { C3D_Tex *tex; const Tex3DS_SubTexture *subtex; } C2D_Image;
typedef struct { struct { float x, y, w, h; } pos; struct { float x, y; } center; float depth, angle; } C2D_DrawParams; typedef struct { u32 corners[4]; } C2D_ImageTint;
typedef enum { GPU_NEAREST, GPU_LINEAR } GPU_TEXTURE_FILTER_PARAM; enum { GFX_TOP, GFX_BOTTOM }; enum { GFX_LEFT }; enum { C3D_FRAME_SYNCDRAW = 1 }; enum { C3D_DEFAULT_CMDBUF_SIZE = 0x40000 };
static inline u32 C2D_Color32(u8 r, u8 g, u8 b, u8 a) { return r | (g << 8) | (b << 16) | ((u32)a << 24); }
bool C3D_Init(size_t s); void C3D_Fini(void); bool C2D_Init(size_t n); void C2D_Fini(void); void C2D_Prepare(void);
C3D_RenderTarget *C2D_CreateScreenTarget(int screen, int side); void C2D_TargetClear(C3D_RenderTarget *t, u32 c); void C2D_SceneBegin(C3D_RenderTarget *t);
bool C3D_FrameBegin(u8 f); void C3D_FrameEnd(u8 f); void C3D_TexSetFilter(C3D_Tex *t, GPU_TEXTURE_FILTER_PARAM mag, GPU_TEXTURE_FILTER_PARAM min);
C2D_SpriteSheet C2D_SpriteSheetLoad(const char *f); void C2D_SpriteSheetFree(C2D_SpriteSheet s); C2D_Image C2D_SpriteSheetGetImage(C2D_SpriteSheet s, size_t i);
bool C2D_DrawRectSolid(float x, float y, float z, float w, float h, u32 c); bool C2D_DrawLine(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float th, float d);
bool C2D_DrawTriangle(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float x2, float y2, u32 c2, float d); bool C2D_DrawCircleSolid(float x, float y, float z, float r, u32 c);
bool C2D_DrawImage(C2D_Image i, const C2D_DrawParams *p, const C2D_ImageTint *t); void C2D_PlainImageTint(C2D_ImageTint *t, u32 c, float b); void C2D_AlphaImageTint(C2D_ImageTint *t, float a);
#endif

/* stand-ins for the supersampling path (real signatures from citro3d / citro2d / libctru gx.h) */
#define GPU_RB_RGBA8 0
#define GPU_RB_DEPTH24_STENCIL8 3
#define GX_TRANSFER_FLIP_VERT(x) ((x) << 0)
#define GX_TRANSFER_OUT_TILED(x) ((x) << 1)
#define GX_TRANSFER_RAW_COPY(x) ((x) << 3)
#define GX_TRANSFER_IN_FORMAT(x) ((x) << 8)
#define GX_TRANSFER_OUT_FORMAT(x) ((x) << 12)
#define GX_TRANSFER_SCALING(x) ((x) << 24)
#define GX_TRANSFER_FMT_RGBA8 0
#define GX_TRANSFER_FMT_RGB8 1
#define GX_TRANSFER_SCALE_XY 2
C3D_RenderTarget *C3D_RenderTargetCreate(int height, int width, int colorFmt, int depthFmt);
void C3D_RenderTargetSetOutput(C3D_RenderTarget *target, int screen, int side, unsigned flags);
void C2D_SceneSize(unsigned width, unsigned height, bool tilt);

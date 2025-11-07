#ifndef GFX_H
#define GFX_H 1

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/extensions/XShm.h>
#include <types.h>

#define GFX_WIDTH  640
#define GFX_HEIGHT 480

typedef struct {
    Display *display;
    Window window;
    GC gc;
    XImage *ximage;
    u32 *pixel_data;
} gfx_context_t;

extern gfx_context_t gfx;

epsilon_result_t gfxinit();
epsilon_result_t gfx_putpx(int x, int y, u32 color);
epsilon_result_t gfx_getpx(int x, int y, u32 *color);
void gfx_flip();

#endif /* GFX_H */

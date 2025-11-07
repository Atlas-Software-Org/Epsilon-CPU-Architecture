// src/gfx.c

#include <gfx.h>
#include <stdlib.h>
#include <X11/Xlib.h> 
// Note: You should include Xlib headers here if they are not already in gfx.h

// --- FIX: SINGLE DEFINITION OF GLOBAL VARIABLE ---
// This line MUST exist in exactly ONE .c file.
gfx_context_t gfx; 

epsilon_result_t gfxinit() {
    gfx.display = XOpenDisplay(NULL);
    if (!gfx.display) return EPSILON_STATUS_EFAIL; 

    int screen = DefaultScreen(gfx.display);
    gfx.window = XCreateSimpleWindow(gfx.display, RootWindow(gfx.display, screen),
        0, 0, GFX_WIDTH, GFX_HEIGHT, 1, 
        BlackPixel(gfx.display, screen), WhitePixel(gfx.display, screen));
    
    XStoreName(gfx.display, gfx.window, "Epsilon VM Display");
    XSelectInput(gfx.display, gfx.window, ExposureMask | KeyPressMask);
    XMapWindow(gfx.display, gfx.window);

    // Use calloc for zero initialization, often safer for buffers
    gfx.pixel_data = calloc(GFX_WIDTH * GFX_HEIGHT, sizeof(u32)); 
    if (!gfx.pixel_data) return EPSILON_STATUS_EFAIL;
    
    gfx.ximage = XCreateImage(
        gfx.display, 
        DefaultVisual(gfx.display, screen), 
        DefaultDepth(gfx.display, screen), 
        ZPixmap, 0, (char*)gfx.pixel_data, 
        GFX_WIDTH, GFX_HEIGHT, 32, 0
    );
    
    gfx.gc = DefaultGC(gfx.display, screen);

    return EPSILON_STATUS_OK;
}

// Put a pixel at (x, y) with a 32-bit color value.
epsilon_result_t gfx_putpx(int x, int y, u32 color) {
    if (x < 0 || x >= GFX_WIDTH || y < 0 || y >= GFX_HEIGHT) {
        return EPSILON_STATUS_EFAIL; // Out of bounds
    }

    gfx.pixel_data[y * GFX_WIDTH + x] = color;

    return EPSILON_STATUS_OK;
}

epsilon_result_t gfx_getpx(int x, int y, u32 *color) {
    if (x < 0 || x >= GFX_WIDTH || y < 0 || y >= GFX_HEIGHT) {
        return EPSILON_STATUS_EFAIL;
    }

    *color = gfx.pixel_data[y * GFX_WIDTH + x];
    
    return EPSILON_STATUS_OK;
}

void gfx_flip() {
    if (gfx.display && gfx.window && gfx.ximage) {
        XPutImage(
            gfx.display, 
            gfx.window, 
            gfx.gc, 
            gfx.ximage, 
            0, 0, 0, 0, 
            GFX_WIDTH, GFX_HEIGHT
        );
        XFlush(gfx.display);
    }
}

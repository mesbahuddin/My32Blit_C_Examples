#include "engine/engine.h"
#include <math.h>

static float _angle = 0;

void init(uint32_t time) { (void)time; }

int update(uint32_t time) {
    _angle += 0.05f;
    (void)time;
    return 0;
}

void render(uint32_t time) {
    blit_fb.pen = (blit_pen_t){0,0,0,255};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(0,0,320,240));

    // Rotating line to stress-test rendering
    int cx = 160, cy = 120, r = 80;
    blit_fb.pen = (blit_pen_t){0,255,100,255};
    blit_surface_line(&blit_fb,
        blit_point_init(cx, cy),
        blit_point_init(cx + (int)(r * cosf(_angle)), cy + (int)(r * sinf(_angle))));

    blit_fb.pen = (blit_pen_t){255,50,50,128};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(50,50,60,60));
    blit_fb.pen = (blit_pen_t){50,255,50,128};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(210,50,60,60));

    blit_fb.pen = (blit_pen_t){255,255,255,255};
    blit_surface_text(&blit_fb, "Profiler Test", &blit_minimal_font, blit_point_init(5,5), true, BLIT_ALIGN_LEFT);
    (void)time;
}

#include "engine/engine.h"
#include <stdio.h>

void init(uint32_t time) { (void)time; }

int update(uint32_t time) {
    // Print debug data every 60 frames
    static int frame = 0;
    if (++frame % 60 == 0) {
        blit_debugf("serial-debug: frame=%d time=%lu", frame, (unsigned long)time);
    }
    (void)time;
    return 0;
}

void render(uint32_t time) {
    blit_fb.pen = (blit_pen_t){0,0,0,255};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(0,0,320,240));
    blit_fb.pen = (blit_pen_t){255,255,255,255};
    blit_surface_text(&blit_fb, "Serial Debug Test", &blit_minimal_font, blit_point_init(160,80), true, BLIT_ALIGN_CENTER_H);
    blit_surface_text(&blit_fb, "Check UART console", &blit_minimal_font, blit_point_init(160,110), true, BLIT_ALIGN_CENTER_H);
    blit_surface_text(&blit_fb, "Debug messages every 60 frames", &blit_minimal_font, blit_point_init(160,140), true, BLIT_ALIGN_CENTER_H);
    (void)time;
}

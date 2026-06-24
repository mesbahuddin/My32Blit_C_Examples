#include "engine/engine.h"

// JPEG test — HW JPEG runs in firmware, this example demonstrates
// the API bridge. Place test.jpg in /games/ on SD.
void init(uint32_t time) { (void)time; }

int update(uint32_t time) { (void)time; return 0; }

void render(uint32_t time) {
    blit_fb.pen = (blit_pen_t){0,0,0,255};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(0,0,320,240));
    blit_fb.pen = (blit_pen_t){255,255,255,255};
    blit_surface_text(&blit_fb, "JPEG Decode Test", &blit_minimal_font, blit_point_init(160,80), true, BLIT_ALIGN_CENTER_H);
    blit_surface_text(&blit_fb, "Use from firmware", &blit_minimal_font, blit_point_init(160,110), true, BLIT_ALIGN_CENTER_H);
    blit_fb.pen = (blit_pen_t){150,150,150,255};
    blit_surface_text(&blit_fb, "(JPEG in /games/test.jpg)", &blit_minimal_font, blit_point_init(160,140), true, BLIT_ALIGN_CENTER_H);
    (void)time;
}

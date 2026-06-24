#include "engine/engine.h"
#include <stdio.h>

void init(uint32_t time) {
  (void)time;
  blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
}

int update(uint32_t time) {
    (void)time;
    return 0;
}

void render(uint32_t time) {
  (void)time;
  blit_fb.pen = (blit_pen_t){20, 30, 40, 255};
  blit_surface_clear(&blit_fb);

  blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
  blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 0, 320, 14));
  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  blit_surface_text(&blit_fb, "Metadata Test", &blit_minimal_font, blit_point_init(5, 4), true, BLIT_ALIGN_LEFT);

  blit_fb.pen = (blit_pen_t){80, 120, 160, 255};
  blit_surface_text(&blit_fb, "Title:", &blit_minimal_font, blit_point_init(5, 24), true, BLIT_ALIGN_LEFT);
  blit_surface_text(&blit_fb, "Author:", &blit_minimal_font, blit_point_init(5, 104), true, BLIT_ALIGN_LEFT);
  blit_surface_text(&blit_fb, "Version:", &blit_minimal_font, blit_point_init(5, 124), true, BLIT_ALIGN_LEFT);

  blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
  blit_surface_text(&blit_fb, "Doom Fire (Example)", &blit_minimal_font, blit_point_init(80, 24), true, BLIT_ALIGN_LEFT);
  blit_surface_text(&blit_fb, "Ported by Pi", &blit_minimal_font, blit_point_init(80, 104), true, BLIT_ALIGN_LEFT);
  blit_surface_text(&blit_fb, "v1.0.0", &blit_minimal_font, blit_point_init(80, 124), true, BLIT_ALIGN_LEFT);
}

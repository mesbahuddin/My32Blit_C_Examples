#include "engine/engine.h"
#include <stdio.h>

static blit_tween_t tween_bounce;
static blit_tween_t tween_colour;

void init(uint32_t time) {
  (void)time;
  blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);

  blit_tween_init(&tween_bounce, blit_tween_sine, 200.0f, 0.0f, 5000, -1);
  blit_tween_start(&tween_bounce);

  blit_tween_init(&tween_colour, blit_tween_sine, 0.0f, 1.0f, 10000, -1);
  blit_tween_start(&tween_colour);
}

int update(uint32_t time) {
    (void)time;
    return 0;
}

void render(uint32_t time) {
  (void)time;
  blit_fb.pen = (blit_pen_t){20, 30, 40, 255};
  blit_surface_clear(&blit_fb);

  blit_fb.pen = blit_hsv_to_rgba(tween_colour.value, 1.0f, 1.0f);
  blit_surface_circle(&blit_fb, blit_point_init(160, 20 + (int)tween_bounce.value), 20);

  blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
  char buf[32];
  snprintf(buf, sizeof(buf), "Value: %.2f", (double)tween_bounce.value);
  blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(175, 35 + (int)tween_bounce.value), true, BLIT_ALIGN_LEFT);
}

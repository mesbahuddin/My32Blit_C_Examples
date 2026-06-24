#include "engine/engine.h"
#include <stdio.h>

static blit_tween_t tween;

typedef struct {
  blit_tween_function_t func;
  const char *name;
} tween_info_t;

static const int num_tween_funcs = 5;
static tween_info_t tween_funcs[5] = {
  {blit_tween_linear, "Linear"},
  {blit_tween_ease_in_quad, "Ease in quad"},
  {blit_tween_ease_out_quad, "Ease out quad"},
  {blit_tween_ease_in_out_quad, "Ease in out quad"},
  {blit_tween_sine, "Sine"},
};

static int current_tween_func = 0;

void init(uint32_t time) {
  (void)time;
  blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
  blit_tween_init(&tween, blit_tween_linear, 0.0f, 200.0f, 5000, -1);
  blit_tween_start(&tween);
}

int update(uint32_t time) {
  (void)time;
  if(blit_buttons_released(BLIT_BUTTON_DPAD_LEFT)) {
    current_tween_func = current_tween_func == 0 ? num_tween_funcs - 1 : current_tween_func - 1;
    tween.function = tween_funcs[current_tween_func].func;
    blit_tween_start(&tween);
  } else if(blit_buttons_released(BLIT_BUTTON_DPAD_RIGHT)) {
    current_tween_func = (current_tween_func + 1) % num_tween_funcs;
    tween.function = tween_funcs[current_tween_func].func;
    blit_tween_start(&tween);
  }

  if(blit_buttons_released(BLIT_BUTTON_A)) {
    if(blit_tween_is_paused(&tween))
      blit_tween_start(&tween);
    else
      blit_tween_pause(&tween);
  }
  return 0;
}

void render(uint32_t time) {
  (void)time;
  blit_fb.pen = (blit_pen_t){20, 30, 40, 255};
  blit_surface_clear(&blit_fb);

  blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
  blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 0, 320, 14));

  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  char buf[64];
  snprintf(buf, sizeof(buf), "Tween demo - %s", tween_funcs[current_tween_func].name);
  blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(5, 4), true, BLIT_ALIGN_LEFT);

  blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
  blit_surface_circle(&blit_fb, blit_point_init(310, 24 + (int)tween.value), 5);

  // graph curve
  const int graph_y = 24, graph_w = 280, graph_h = 200;
  int prev_y = (int)tween.function(0, 0, (float)graph_h, 200);

  for(int x = 1; x < graph_w; x++) {
    int y = (int)tween.function(x, 0, (float)graph_h, (uint32_t)graph_w);
    blit_surface_line(&blit_fb, blit_point_init(x + 20 - 1, prev_y + graph_y), blit_point_init(x + 20, y + graph_y));
    prev_y = y;
  }

  blit_fb.pen = (blit_pen_t){127, 127, 127, 255};
  blit_surface_h_span(&blit_fb, blit_point_init(20, graph_y + graph_h), graph_w);
  blit_surface_v_span(&blit_fb, blit_point_init(20, graph_y), graph_h);
}

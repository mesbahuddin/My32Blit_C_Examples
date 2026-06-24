#include "engine/engine.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define GRAIN_COUNT 5000

static uint8_t grain_mask[160 * 120];

static bool is_occupied(int x, int y) {
  if(x < 0 || x >= 160 || y < 0 || y >= 120) return true;
  return grain_mask[x + (y * 160)] != 0;
}

static void set_occupied(int x, int y) {
  if(x >= 0 && x < 160 && y >= 0 && y < 120)
    grain_mask[x + (y * 160)] = 1;
}

static void clear_occupied(int x, int y) {
  if(x >= 0 && x < 160 && y >= 0 && y < 120)
    grain_mask[x + (y * 160)] = 0;
}

static blit_vec2_t gravity;

static blit_pen_t colours[] = {
  {7, 254, 9, 255},
  {230, 194, 41, 255},
  {239, 45, 86, 255},
  {241, 113, 5, 255},
  {26, 143, 227, 255},
  {201, 26, 227, 255},
};

typedef struct {
  blit_vec2_t p;
  blit_vec2_t v;
  uint8_t c;
} grain_t;

static grain_t grains[GRAIN_COUNT];

static bool test_move(grain_t *g, int tx, int ty) {
  if (tx >= 0 && tx < 160 && ty >= 0 && ty < 120) {
    if ((tx == (int)g->p.x && ty == (int)g->p.y) || !is_occupied(tx, ty)) {
      return true;
    }
  }
  return false;
}

static void grain_update(grain_t *g, float td) {
  blit_vec2_t force = gravity;
  blit_vec2_mul_scalar(&force, td);
  blit_vec2_add(&g->v, &force);

  float vlen = sqrtf(g->v.x * g->v.x + g->v.y * g->v.y);
  if (vlen > 50.0f) {
    blit_vec2_normalize(&g->v);
    blit_vec2_mul_scalar(&g->v, 50.0f);
  }

  blit_vec2_t np = g->p;
  blit_vec2_t move = g->v;
  blit_vec2_mul_scalar(&move, td);
  blit_vec2_t tp = g->p;
  blit_vec2_add(&tp, &move);

  bool found = false;
  if ((found = test_move(g, (int)tp.x, (int)tp.y))) {
    np = tp;
  } else {
    float rx = g->v.x * 0.70710f - g->v.y * -0.70710f;
    float ry = g->v.x * -0.70710f + g->v.y * 0.70710f;
    g->v.x = rx; g->v.y = ry;
    
    move = g->v;
    blit_vec2_mul_scalar(&move, td);
    tp = g->p;
    blit_vec2_add(&tp, &move);

    if ((found = test_move(g, (int)tp.x, (int)tp.y))) {
      np = tp;
    } else {
      rx = -g->v.y;
      ry = g->v.x;
      g->v.x = rx; g->v.y = ry;
      
      move = g->v;
      blit_vec2_mul_scalar(&move, td);
      tp = g->p;
      blit_vec2_add(&tp, &move);
      if ((found = test_move(g, (int)tp.x, (int)tp.y))) {
        np = tp;
      }
    }
  }

  if (found) {
    clear_occupied((int)g->p.x, (int)g->p.y);
    g->p = np;
    set_occupied((int)g->p.x, (int)g->p.y);
  } else {
    g->v = blit_vec2_init(0, 0);
  }
}

void init(uint32_t time) {
  (void)time;
  blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
  memset(grain_mask, 0, sizeof(grain_mask));
  for (int i = 0; i < GRAIN_COUNT; i++) {
    int x, y;
    do {
      x = rand() % 160;
      y = rand() % 120;
    } while (is_occupied(x, y));
    grains[i].p = blit_vec2_init((float)x, (float)y);
    grains[i].c = rand() % 6;
    grains[i].v = blit_vec2_init(0, 1);
    set_occupied(x, y);
  }
}

static uint32_t update_time_ms = 0;

int update(uint32_t time_ms) {
  static uint32_t last_time_ms = 0;
  if (last_time_ms == 0) last_time_ms = time_ms;

  gravity.x = blit_input.tilt.x;
  gravity.y = blit_input.tilt.y;
  blit_vec2_mul_scalar(&gravity, 1000.0f);

  float td = (time_ms - last_time_ms) / 1000.0f;
  uint32_t ms_start = blit_now();
  for (int i = 0; i < GRAIN_COUNT; i++) {
    grain_update(&grains[i], td);
  }
  uint32_t ms_end = blit_now();
  update_time_ms = ms_end - ms_start;

  last_time_ms = time_ms;
  return 0;
}

void render(uint32_t time) {
  (void)time;
  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  blit_surface_clear(&blit_fb);

  for (int i = 0; i < GRAIN_COUNT; i++) {
    blit_fb.pen = colours[grains[i].c];
    blit_surface_pixel(&blit_fb, blit_point_init((int)grains[i].p.x, (int)grains[i].p.y));
  }

  blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
  blit_point_t centre = blit_point_init(80, 60);
  blit_vec2_t g_line = gravity;
  blit_vec2_mul_scalar(&g_line, 0.02f); // Scale down for display
  blit_surface_line(&blit_fb, centre, blit_point_init(80 + (int)g_line.x, 60 + (int)g_line.y));

  // FPS/Perf meter
  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  blit_surface_fill_rect(&blit_fb, blit_rect_init(1, 120 - 10, 12, 9));
  blit_fb.pen = (blit_pen_t){255, 255, 255, 200};
  char buf[16];
  snprintf(buf, sizeof(buf), "%lu", update_time_ms);
  blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(3, 120 - 9), true, BLIT_ALIGN_LEFT);

  int block_size = 4;
  for (uint32_t i = 0; i < update_time_ms; i++) {
    blit_fb.pen = (blit_pen_t){i * 5, 255 - (i * 5), 0, 255};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(i * (block_size + 1) + 1 + 13, 120 - block_size - 1, block_size, block_size));
  }
}

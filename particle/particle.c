#include "engine/engine.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  blit_vec2_t pos;
  blit_vec2_t vel;
  int age;
  bool generated;
} test_particle_t;

static blit_vec2_t g_force;

void init(uint32_t time) {
  (void)time;
  blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
  g_force = blit_vec2_init(0, 9.8f * 5);
}

static void smoke_generate(test_particle_t *p) {
  p->pos = blit_vec2_init((rand() % 20) - 10, (rand() % 20) - 10);
  p->vel = blit_vec2_init(((rand() % 40) - 20) / 2.0f, (rand() % 20) - 60.0f);
  p->age = rand() % 200;
  p->generated = true;
}

static void smoke(uint32_t time_ms) {
  static test_particle_t s[150];
  static int generate_index = 0;
  static uint32_t last_time_ms = 0;
  if(last_time_ms == 0) last_time_ms = time_ms;

  float td = (time_ms - last_time_ms) / 1000.0f;
  last_time_ms = time_ms;

  smoke_generate(&s[generate_index++]);
  if (generate_index >= 150) generate_index = 0;

  float w = sinf(time_ms / 1000.0f) * 0.05f;

  for (int i = 0; i < 150; i++) {
    test_particle_t *p = &s[i];
    if (p->generated) {
      blit_vec2_t move = p->vel;
      blit_vec2_mul_scalar(&move, td);
      blit_vec2_add(&p->pos, &move);
      
      p->vel.x += w;
      p->age++;

      int alpha = (255 - (p->age / 2)) / 8;
      if (alpha < 0) alpha = 0;
      int radius = (p->age) / 16;
      blit_fb.pen = (blit_pen_t){255, 255, 255, alpha};
      blit_surface_circle(&blit_fb, blit_point_init((int)p->pos.x + 50, (int)p->pos.y + 240), radius);
      
      if(p->age > 400) p->generated = false;
    }
  }
}

static void spark_generate(test_particle_t *p) {
  p->pos = blit_vec2_init((rand() % 10) - 5, -100);
  p->vel = blit_vec2_init(((rand() % 40) - 20), (rand() % 80) - 70);
  p->age = 0;
  p->generated = true;
}

static void spark(uint32_t time_ms) {
  static test_particle_t s[500];
  static int generate_index = 0;
  static uint32_t last_time_ms = 0;
  if(last_time_ms == 0) last_time_ms = time_ms;

  float td = (time_ms - last_time_ms) / 1000.0f;
  last_time_ms = time_ms;

  spark_generate(&s[generate_index++]);
  if (generate_index >= 500) generate_index = 0;

  blit_vec2_t gravity = blit_vec2_init(0, 9.8f * 2);
  blit_vec2_mul_scalar(&gravity, td);

  for (int i = 0; i < 500; i++) {
    test_particle_t *p = &s[i];
    if (p->generated) {
      blit_vec2_add(&p->vel, &gravity);
      blit_vec2_t move = p->vel;
      blit_vec2_mul_scalar(&move, td);
      blit_vec2_add(&p->pos, &move);

      if (p->pos.y > 0) p->vel.y *= -0.7f;
      p->age++;

      int a = p->age / 2;
      int r = 255 - (p->age / 2); if(r < 0) r = 0;
      int g = 255 - (a * 2); if(g < 0) g = 0;
      int b = 255 - (a * 4); if(b < 0) b = 0;

      int bloom = (255 - a) / 64;
      blit_fb.pen = (blit_pen_t){r, g, b, 16};
      blit_surface_circle(&blit_fb, blit_point_init((int)p->pos.x + 160, (int)p->pos.y + 240), bloom);
      blit_fb.pen = (blit_pen_t){r, g, b, 255};
      blit_surface_pixel(&blit_fb, blit_point_init((int)p->pos.x + 160, (int)p->pos.y + 240));
      
      if(p->age > 500) p->generated = false;
    }
  }
}

static void rain_generate(test_particle_t *p) {
  p->pos = blit_vec2_init((rand() % 80) - 40, (rand() % 10) - 250);
  p->vel = blit_vec2_init(0, 140);
  p->age = 0;
  p->generated = true;
}

static void rain(uint32_t time_ms) {
  static test_particle_t s[200];
  static int generate_index = 0;
  static uint32_t last_time_ms = 0;
  if(last_time_ms == 0) last_time_ms = time_ms;

  float td = (time_ms - last_time_ms) / 1000.0f;
  last_time_ms = time_ms;

  rain_generate(&s[generate_index++]);
  if (generate_index >= 200) generate_index = 0;

  blit_vec2_t gravity = g_force;
  blit_vec2_mul_scalar(&gravity, td);

  for (int i = 0; i < 200; i++) {
    test_particle_t *p = &s[i];
    if (p->generated) {
      blit_vec2_add(&p->vel, &gravity);
      blit_vec2_t move = p->vel;
      blit_vec2_mul_scalar(&move, td);
      blit_vec2_add(&p->pos, &move);

      int floor_y = -3;
      if (p->pos.x > 20 && p->pos.x < 46) floor_y = -33;

      if (p->pos.y >= floor_y) {
        p->pos.y = (float)floor_y;
        float bounce = (rand() % 10) / 80.0f;
        p->vel.y *= -bounce;
        p->vel.x = (float)((rand() % 30) - 15);
      }
      p->age++;

      int a = p->age / 2;
      int r = 150 - (a / 2); if(r < 0) r = 0;
      int g = 150 - (a / 2); if(g < 0) g = 0;
      int b = 255;

      blit_fb.pen = (blit_pen_t){r, g, b, 180};
      blit_surface_pixel(&blit_fb, blit_point_init((int)p->pos.x + 270, (int)p->pos.y + 242));
      
      if(p->age > 400) p->generated = false;
    }
  }
}

int update(uint32_t time) {
  (void)time;
  if (blit_buttons_released(BLIT_BUTTON_A)) {
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
  } else if (blit_buttons_released(BLIT_BUTTON_B)) {
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
  }
  return 0;
}

void render(uint32_t time) {
  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  blit_surface_clear(&blit_fb);

  spark(time);
  smoke(time);
  rain(time);

  blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
  blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 0, 320, 14));
  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  blit_surface_text(&blit_fb, "Rain demo", &blit_minimal_font, blit_point_init(5, 4), true, BLIT_ALIGN_LEFT);
}

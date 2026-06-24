#include "engine/engine.h"
#include "engine/types/mat4.h"
#include "engine/math/constants.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static uint8_t logo_map[] = {
  1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 2,
  0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 2,
  1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 2,
  0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0,
  1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  1, 0, 0, 0, 0, 1, 0, 2, 0, 1, 0,
  1, 1, 1, 1, 0, 1, 0, 0, 0, 1, 1,
  2, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0,
  2, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0,
  2, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1
};

typedef struct {
  blit_vec3_t direction;
  blit_vec3_t position;
  blit_pen_t color;
} logo_particle_t;

static logo_particle_t particles[63];

static float clamp(float v, float min, float max) {
  return v < min ? min : (v > max) ? max : v;
}

void init(uint32_t time) {
  (void)time;
  blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);

  int i = 0;
  for (int y = 0; y < 11; y++) {
    for (int x = 0; x < 11; x++) {
      int col = logo_map[x + y * 11];
      if (col != 0) {
        particles[i].color = col == 1 ? (blit_pen_t){255, 255, 255, 255} : (blit_pen_t){0, 255, 0, 255};
        particles[i].position = blit_vec3_init(x - 5.0f, y - 5.0f, 0.0f);

        float dx = ((float)rand() / (float)RAND_MAX) - 0.5f;
        float dy = (((float)rand() / (float)RAND_MAX) - 0.5f) / 4.0f;
        float dz = ((float)rand() / (float)RAND_MAX) - 0.5f;

        particles[i].direction = blit_vec3_init(dx, dy, dz);
        blit_vec3_normalize(&particles[i].direction);
        i++;
      }
    }
  }
}

int update(uint32_t time) {
    (void)time;
    return 0;
}

void render(uint32_t time) {
  static float ts = 0.0f;
  static float dir = 0.02f;

  blit_fb.pen = (blit_pen_t){0, 0, 0, 50};
  blit_surface_clear(&blit_fb);

  ts += dir;
  if (ts > 4.0f) {
    dir *= -1;
    ts = 1.0f;
  }
  if (ts <= 0.0f) {
    dir *= -1;
  }

  float speed = 125.0f;
  float td = (1.0f - (ts < 1.0f ? ts : 1.0f));

  float scale = 7;
  float half_scale = scale / 2.0f + 0.5f;
  
  blit_mat4_t r = blit_mat4_rotation(td * 250.0f, blit_vec3_init(0, 1, 0));
  blit_mat4_t s = blit_mat4_scale(blit_vec3_init(scale, scale, scale));
  blit_mat4_t t = blit_mat4_translation(blit_vec3_init(160, 120, 0));

  for (int i = 0; i < 63; i++) {
    logo_particle_t pc = particles[i];
    
    // Position transformation
    blit_vec3_t pos = pc.position;
    pos = blit_mat4_mul_vec3(&s, pos);
    
    blit_vec3_t offset = pc.direction;
    blit_vec3_mul_scalar(&offset, td * speed);
    blit_vec3_add(&pos, &offset);

    blit_vec3_t verts[4];
    verts[0] = (blit_vec3_t){pos.x - half_scale, pos.y - half_scale, pos.z};
    verts[1] = (blit_vec3_t){pos.x + half_scale, pos.y - half_scale, pos.z};
    verts[2] = (blit_vec3_t){pos.x - half_scale, pos.y + half_scale, pos.z};
    verts[3] = (blit_vec3_t){pos.x + half_scale, pos.y + half_scale, pos.z};

    blit_point_t p[4];
    float pcs = 50.0f;
    for(int v = 0; v < 4; v++) {
        verts[v] = blit_mat4_mul_vec3(&r, verts[v]);
        float p_scale = 1.0f + clamp(verts[v].z / pcs, 0.0f, 1.0f);
        blit_vec3_mul_scalar(&verts[v], p_scale);
        verts[v] = blit_mat4_mul_vec3(&t, verts[v]);
        p[v] = blit_point_init((int)verts[v].x, (int)verts[v].y);
    }

    blit_fb.pen = pc.color;
    blit_surface_triangle(&blit_fb, p[0], p[1], p[2]);
    blit_surface_triangle(&blit_fb, p[2], p[1], p[3]);
  }
}

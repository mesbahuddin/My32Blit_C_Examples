#include "engine/engine.h"
#include "engine/math/constants.h"
#include <math.h>
#include <stdio.h>

static uint8_t logo_map[16][16] = {
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 2, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 2, 0, 0, 0},
  {0, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 2, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 1, 0, 0, 0, 0, 1, 0, 2, 0, 1, 0, 0, 0, 0},
  {0, 0, 1, 1, 1, 1, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0},
  {0, 0, 2, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0},
  {0, 0, 2, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0},
  {0, 0, 2, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
}

void rotozoom(uint32_t time_ms) {
    (void)time_ms;
    static float angle = 0.0f;
    static blit_pen_t palette[] = { {0, 0, 0, 255}, {255, 255, 255, 255}, {0, 255, 0, 255} };

    int32_t c = cosf(angle * BLIT_PI / 180.0f) * 1024;
    int32_t s = sinf(angle * BLIT_PI / 180.0f) * 1024;

    angle += 0.25f;
    if(angle >= 360.0f) angle = 0.0f;

    int16_t w = blit_fb.bounds.w;
    int16_t h = blit_fb.bounds.h;
    int16_t hw = w / 2;
    int16_t hh = h / 2;

    uint32_t o = 0;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t u = ((((x - hw) * c - (y - hh) * s) * s) >> 20) & 0b1111;
            uint8_t v = ((((x - hw) * s + (y - hh) * c) * s) >> 20) & 0b1111;
            uint8_t pi = logo_map[15 - u][v];
            blit_fb.pbf(&palette[pi], &blit_fb, o++, 1);
        }
    }
}

int update(uint32_t time) {
    (void)time;
    if (blit_buttons_released(BLIT_BUTTON_DPAD_UP)) {
        blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    }
    else if(blit_buttons_released(BLIT_BUTTON_DPAD_DOWN)) {
        blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
    }
    return 0;
}

void render(uint32_t time_ms) {
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_clear(&blit_fb);

    uint32_t ms_start = blit_now();
    rotozoom(time_ms);
    uint32_t ms_end = blit_now();

    // draw FPS meter
    blit_fb.pen = (blit_pen_t){0, 0, 0, 200};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(5, 5, 20, 16));
    
    blit_fb.pen = (blit_pen_t){255, 0, 0, 255};
    char buf[16];
    snprintf(buf, sizeof(buf), "%lu", ms_end - ms_start);
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(10, 10), true, BLIT_ALIGN_LEFT);

    int block_size = 4;
    for (uint32_t i = 0; i < (ms_end - ms_start); i++) {
        blit_fb.pen = (blit_pen_t){i * 5, 255 - (i * 5), 0, 255};
        blit_surface_fill_rect(&blit_fb, blit_rect_init(i * (block_size + 1) + 1, blit_fb.bounds.h - block_size - 1, block_size, block_size));
    }
}

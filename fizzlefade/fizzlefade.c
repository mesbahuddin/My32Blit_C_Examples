#include "engine/engine.h"
#include <stdio.h>

#define FADE_STEPS 3

static blit_pen_t fade_to[FADE_STEPS] = {
  {128, 64, 15, 64},
  {15, 128, 15, 64},
  {15, 64, 128, 64}
};

static uint16_t taps[FADE_STEPS] = {
  0x74b8,
  0x50e7,
  0x6000
};

static int8_t fade_current = 0;
static uint32_t lfsr = 1;
static uint16_t tap = 0x74b8;

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    blit_pen_t p = fade_to[FADE_STEPS - 1];
    p.a = 255;
    blit_fb.pen = p;
    blit_surface_clear(&blit_fb);
}

static blit_point_t fizzlefade(void) {
    uint16_t x = lfsr & 0x00ff;
    uint16_t y = (lfsr & 0x7f00) >> 8;
    uint8_t lsb = lfsr & 1;
    lfsr >>= 1;
    if (lsb) {
        lfsr ^= tap;
    }
    if (x - 1 < 160 && y < 120) {
        return blit_point_init(x - 1, y);
    }
    return blit_point_init(-1, -1);
}

int update(uint32_t time) {
    (void)time;
    return 0;
}

void render(uint32_t time) {
    (void)time;
    uint32_t ms_start = blit_now();
    blit_fb.pen = fade_to[fade_current];

    for (int c = 0; c < 500; c++) {
        blit_point_t ff = fizzlefade();
        if (ff.x > -1) {
            blit_surface_pixel(&blit_fb, ff);
        }
        if (lfsr == 1) {
            fade_current = (fade_current + 1) % FADE_STEPS;
            tap = taps[fade_current];
            break;
        }
    }

    uint32_t ms_end = blit_now();
    for (uint32_t i = 0; i < (ms_end - ms_start); i++) {
        blit_fb.pen = (blit_pen_t){i * 5, 255 - (i * 5), 0, 255};
        blit_surface_fill_rect(&blit_fb, blit_rect_init(i * 3 + 1, 117, 2, 2));
    }
}

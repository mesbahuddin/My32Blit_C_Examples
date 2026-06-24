#include "engine/engine.h"
#include <string.h>

#define FIRE_WIDTH 160
#define FIRE_HEIGHT 120

static uint8_t fire_pixels[FIRE_WIDTH * FIRE_HEIGHT];
static blit_pen_t palette[37];

static uint32_t lcg_seed = 12345;
static uint32_t lcg_rand() {
    lcg_seed = lcg_seed * 1103515245 + 12345;
    return (lcg_seed >> 16) & 0x7fff;
}

void spread_fire(int src) {
    int pixel = fire_pixels[src];
    if (pixel == 0) {
        fire_pixels[src - FIRE_WIDTH] = 0;
    } else {
        int rand_val = lcg_rand() & 3;
        int dst = src - rand_val + 1;
        fire_pixels[dst - FIRE_WIDTH] = pixel - (rand_val & 1);
    }
}

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);

    static const uint8_t palette_data[] = {
        0x07,0x07,0x07, 0x1f,0x07,0x07, 0x2f,0x0f,0x07, 0x47,0x0f,0x07, 0x57,0x17,0x07, 0x67,0x1f,0x07, 0x77,0x1f,0x07,
        0x8f,0x27,0x07, 0x9f,0x2f,0x07, 0xaf,0x3f,0x07, 0xbf,0x47,0x07, 0xc7,0x47,0x07, 0xdf,0x4f,0x07, 0xdf,0x57,0x07,
        0xdf,0x57,0x07, 0xd7,0x5f,0x07, 0xd7,0x5f,0x07, 0xd7,0x67,0x0f, 0xcf,0x6f,0x0f, 0xcf,0x77,0x0f, 0xcf,0x7f,0x0f,
        0xcf,0x87,0x17, 0xc7,0x87,0x17, 0xc7,0x8f,0x17, 0xc7,0x97,0x1f, 0xbf,0x9f,0x1f, 0xbf,0x9f,0x1f, 0xbf,0xa7,0x27,
        0xbf,0xa7,0x27, 0xbf,0xaf,0x2f, 0xb7,0xaf,0x2f, 0xb7,0xb7,0x2f, 0xb7,0xb7,0x37, 0xcf,0xcf,0x6f, 0xdf,0xdf,0x9f,
        0xef,0xef,0xc7, 0xff,0xff,0xff
    };

    for(int i = 0; i < 37; i++) {
        palette[i] = (blit_pen_t){palette_data[i*3], palette_data[i*3+1], palette_data[i*3+2], 255};
    }

    memset(fire_pixels, 0, sizeof(fire_pixels));
    for(int x = 0; x < FIRE_WIDTH; x++) {
        fire_pixels[(FIRE_HEIGHT - 1) * FIRE_WIDTH + x] = 36;
    }
}

int update(uint32_t time) {
    (void)time;
    for(int x = 0; x < FIRE_WIDTH; x++) {
        for(int y = 1; y < FIRE_HEIGHT; y++) {
            spread_fire(y * FIRE_WIDTH + x);
        }
    }
    return 0;
}

void render(uint32_t time) {
    (void)time;
    blit_surface_clear(&blit_fb);
    for(int y = 0; y < FIRE_HEIGHT; y++) {
        for(int x = 0; x < FIRE_WIDTH; x++) {
            uint8_t pixel = fire_pixels[y * FIRE_WIDTH + x];
            blit_fb.pen = palette[pixel];
            blit_surface_pixel(&blit_fb, blit_point_init(x, y));
        }
    }
}

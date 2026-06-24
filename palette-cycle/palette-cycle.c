#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "assets.h"

#define MIN(a,b) (((a)<(b))?(a):(b))
#define MAX(a,b) (((a)>(b))?(a):(b))

// Structs
typedef struct {
    uint8_t offset;
    float speed;
    bool reverse;
    blit_pen_t colours[12];
} cycleg_t;

// Globals
static cycleg_t cycle_gradients[3] = {
    {16, 100.0f, true, {{0}}},
    {32, 200.0f, true, {{0}}},
    {48, 300.0f, false, {{0}}},
};

static blit_surface_t fire_surface;
static blit_pen_t ram_palette[256];

// External symbols
extern uint8_t __fb_start;
extern char _flash_end;

// Forward declarations
void init(uint32_t);
int update(uint32_t time);
void render(uint32_t time);

// Game header
__attribute__((section(".game_header")))
const blit_game_header_t game_header = {
    .magic = BLIT_GAME_MAGIC,
    .render = render,
    .tick = update,
    .init = (BlitInitFunction)init,
    .end = (uint32_t)&_flash_end,
    .device_id = BLIT_DEVICE_STM32H7_32BLIT,
    .api_version_major = 1,
    .api_version_minor = 0
};

blit_pen_t fadeColour(blit_pen_t a, blit_pen_t b, float f) {
    blit_pen_t t = {0, 0, 0, 255};
    t.r = (uint8_t)MIN(255, MAX(0, (int)(a.r + ((float)b.r - (float)a.r) * f)));
    t.g = (uint8_t)MIN(255, MAX(0, (int)(a.g + ((float)b.g - (float)a.g) * f)));
    t.b = (uint8_t)MIN(255, MAX(0, (int)(a.b + ((float)b.b - (float)a.b) * f)));
    return t;
}

void init(uint32_t unused) {
    (void)unused;
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);

    blit_surface_load(&fire_surface, fire_data);
    
    // Copy palette to RAM since we'll be modifying it
    // Assets in standalone .blit files are mapped to FLASH (read-only)
    memcpy(ram_palette, fire_surface.palette, 256 * sizeof(blit_pen_t));
    fire_surface.palette = ram_palette;

    for (int g = 0; g < 3; g++) {
        for (int i = 0; i < 12; i++) {
            cycle_gradients[g].colours[i] = fire_surface.palette[cycle_gradients[g].offset + i];
        }
    }
}

void cycle(uint32_t time) {
    for (int g = 0; g < 3; g++) {
        int offset = cycle_gradients[g].offset;
        float speed = cycle_gradients[g].speed;
        float t = (float)time / speed;
        float phase = (t - floorf(t));
        int it = (int)floorf(t);

        for (int i = 0; i < 12; i++) {
            int index = (i + it) % 12;
            int blend_to = (index + 1) % 12;

            int target = i;
            if (cycle_gradients[g].reverse) {
                target = 11 - target;
            }

            fire_surface.palette[offset + target] = fadeColour(
                cycle_gradients[g].colours[index],
                cycle_gradients[g].colours[blend_to],
                MAX(0.0f, MIN(1.0f, phase)));
        }
    }
}

void render(uint32_t time) {
    cycle(time);

    blit_fb.pen = fire_surface.palette[0x59];
    blit_surface_clear(&blit_fb);

    // Header
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){0, 0, 320, 14});
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_text(&blit_fb, "Palette cycle demo", &blit_minimal_font, (blit_point_t){5, 4}, true, BLIT_ALIGN_TOP_LEFT);

    // Sprites
    int upscaled_size = 64 * 2;
    blit_rect_t src_r = {0, 0, 64, 64};
    blit_rect_t dst_r = {4 + blit_fb.bounds.w / 2, (blit_fb.bounds.h - upscaled_size) / 2, upscaled_size, upscaled_size};
    blit_surface_stretch_blit(&blit_fb, &fire_surface, src_r, dst_r, BLIT_TRANSFORM_NONE);

    // Palette swatches
    int swatch_size = 8;
    for (int y = 0; y < 6; y++) {
        for (int x = 0; x < 16; x++) {
            int ox = 28 + (x * swatch_size);
            int oy = (blit_fb.bounds.h - upscaled_size) / 2 + (y * swatch_size);
            int i = x + y * 16;
            
            blit_fb.pen = fire_surface.palette[i];
            blit_surface_fill_rect(&blit_fb, (blit_rect_t){ox, oy, swatch_size, swatch_size});
        }
    }
}

int update(uint32_t time) {
    (void)time;
    return 0;
}

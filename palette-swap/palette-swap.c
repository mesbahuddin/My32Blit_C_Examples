#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "assets.h"

// Constants
#define NUM_PALETTES 4
#define SWATCH_SIZE 29

// Palettes
static const blit_pen_t alternate_palettes[NUM_PALETTES][5] = {
    { {87, 37, 59, 255}, {148, 54, 61, 255}, {213, 112, 51, 255}, {242, 182, 61, 255}, {247, 206, 123, 255} },
    { {37, 38, 87, 255}, {85, 53, 148, 255}, {179, 51, 213, 255}, {242, 61, 226, 255}, {247, 123, 236, 255} },
    { {87, 87, 87, 255}, {148, 148, 148, 255}, {195, 198, 212, 255}, {225, 223, 240, 255}, {245, 245, 245, 255} },
    { {91, 21, 21, 255}, {134, 31, 31, 255}, {181, 21, 21, 255}, {233, 39, 39, 255}, {253, 76, 76, 255} }
};

static const blit_point_t base_positions[NUM_PALETTES] = {
    {30, 50}, {180, 140}, {50, 140}, {180, 40}
};

// Surfaces
static blit_surface_t ship_surface;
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
    .api_version_major = 1, .api_version_minor = 0
};

void init(uint32_t unused) {
    (void)unused;
    blit_audio_init();
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);

    blit_surface_load(&ship_surface, boar_ship);
    memcpy(ram_palette, ship_surface.palette, 256 * sizeof(blit_pen_t));
    ship_surface.palette = ram_palette;
}

void render(uint32_t time) {
    blit_fb.pen = (blit_pen_t){0x4e, 0xb3, 0xf7, 255};
    blit_surface_clear(&blit_fb);

    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){0, 0, 320, 14});
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_text(&blit_fb, "Palette swap demo", &blit_minimal_font, (blit_point_t){5, 4}, true, BLIT_ALIGN_LEFT);

    for (int p = 0; p < NUM_PALETTES; p++) {
        for (int x = 0; x < 5; x++) {
            ship_surface.palette[4 + x] = alternate_palettes[p][x];
        }

        int px = base_positions[p].x + (int)(sinf(time / 5000.0f + p) * 20.0f);
        int py = base_positions[p].y + (int)(sinf(time / 500.0f + p) * 10.0f);

        blit_surface_stretch_blit(&blit_fb, &ship_surface, 
            (blit_rect_t){0, 0, ship_surface.bounds.w, ship_surface.bounds.h},
            (blit_rect_t){px, py, ship_surface.bounds.w * 2, ship_surface.bounds.h * 2},
            0);
    }
}

int update(uint32_t time) {
    (void)time;
    return 0;
}

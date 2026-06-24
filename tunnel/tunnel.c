#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "assets.h"

// Surfaces
static blit_surface_t sprites_surface;
static blit_surface_t ship_surface;

// External symbols
extern uint8_t __fb_start;
extern char _flash_end;

// Forward declarations
void init(uint32_t);
int update(uint32_t time);
void render(uint32_t time);
void tunnel_test(uint32_t time_ms);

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
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);

    blit_surface_load(&sprites_surface, packed_data);
    blit_surface_load(&ship_surface, packed_data_ship);
    blit_fb.sprites = &sprites_surface;
}

void tunnel_test(uint32_t time_ms) {
    float x = time_ms / 1000.0f;

    for (int scanline = 0; scanline < blit_fb.bounds.w; scanline++) {
        float z = 3.0f + sinf((time_ms + scanline) / 1000.0f);
        float y_off = sinf((time_ms + scanline) / 200.0f);

        int wall_height = (int)(blit_fb.bounds.h / z);
        int wall_offset_top = (blit_fb.bounds.h - wall_height) / 2;
        float wall_offset = y_off * (wall_height / 4.0f);

        wall_offset_top -= (int)wall_offset;

        // Draw Wall
        for (int wall_y = 0; wall_y < wall_height; wall_y++) {
            float uv_x = (float)scanline / wall_height + x;
            float uv_y = (float)wall_y / wall_height;
            uv_x -= floorf(uv_x);
            uv_y -= floorf(uv_y);

            int tx = (int)(uv_x * 127.0f);
            int ty = (int)(uv_y * 127.0f);
            uint8_t index = *blit_surface_ptr(&sprites_surface, tx, ty);
            blit_fb.pen = sprites_surface.palette[index];
            blit_surface_pixel(&blit_fb, (blit_point_t){scanline, wall_offset_top + wall_y});
        }

        // Draw Ceiling
        for (int ceil_y = 0; ceil_y < wall_offset_top; ceil_y++) {
            float dist = (float)blit_fb.bounds.h / (2.0f * (blit_fb.bounds.h - ceil_y - wall_offset) - blit_fb.bounds.h);
            float weight = dist / z;
            float uv_x = ((float)scanline / wall_height + x) * weight + x * (1.0f - weight);
            float uv_y = 0.5f * weight + z * (1.0f - weight);
            uv_x -= floorf(uv_x); uv_y -= floorf(uv_y);
            int tx = (int)(uv_x * 127.0f); int ty = (int)(uv_y * 127.0f);
            uint8_t index = *blit_surface_ptr(&sprites_surface, tx, ty);
            blit_fb.pen = sprites_surface.palette[index];
            blit_fb.alpha = 200;
            blit_surface_pixel(&blit_fb, (blit_point_t){scanline, ceil_y});
        }

        // Draw Floor
        for (int floor_y = wall_offset_top + wall_height; floor_y < blit_fb.bounds.h; floor_y++) {
            float dist = (float)blit_fb.bounds.h / (2.0f * (floor_y + wall_offset) - blit_fb.bounds.h);
            float weight = dist / z;
            float uv_x = ((float)scanline / wall_height + x) * weight + x * (1.0f - weight);
            float uv_y = 0.1f * weight + z * (1.0f - weight);
            uv_x -= floorf(uv_x); uv_y -= floorf(uv_y);
            int tx = (int)(uv_x * 127.0f); int ty = (int)(uv_y * 127.0f);
            uint8_t index = *blit_surface_ptr(&sprites_surface, tx, ty);
            blit_fb.pen = sprites_surface.palette[index];
            blit_fb.alpha = 200;
            blit_surface_pixel(&blit_fb, (blit_point_t){scanline, floor_y});
        }
    }
    blit_fb.alpha = 255;
}

void render(uint32_t time_ms) {
    uint32_t ms_start = blit_now();
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_clear(&blit_fb);

    tunnel_test(time_ms);

    int ship_x = 20 + (int)(sinf(time_ms / 1000.0f) * 10.0f);
    int ship_y = 40 + (int)(sinf(time_ms / 1500.0f) * 30.0f);
    blit_surface_blit(&blit_fb, &ship_surface, (blit_rect_t){0, 0, 64, 32}, (blit_point_t){ship_x, ship_y}, 0);

    uint32_t ms_end = blit_now();
    char buf[32]; snprintf(buf, sizeof(buf), "%lu ms", ms_end - ms_start);
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, (blit_point_t){5, 110}, true, BLIT_ALIGN_LEFT);
}

int update(uint32_t time) {
    (void)time;
    return 0;
}

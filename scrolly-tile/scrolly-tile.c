#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"

// Constants
#define TILE_W 10
#define TILE_H 10
#define TILE_SOLID (1 << 7)
#define TILE_WATER (1 << 6)

#define TILE_LEFT        (1 << 7)
#define TILE_RIGHT       (1 << 6)
#define TILE_BELOW       (1 << 5)
#define TILE_ABOVE       (1 << 4)
#define TILE_ABOVE_LEFT  (1 << 3)
#define TILE_ABOVE_RIGHT (1 << 2)
#define TILE_BELOW_LEFT  (1 << 1)
#define TILE_BELOW_RIGHT (1 << 0)

#define TILES_X 16
#define TILES_Y 15

#define PASSAGE_COUNT 5
#define MAX_JUMP 3

// Globals
static uint8_t tiles[TILES_X * TILES_Y];
static uint32_t current_row = 0;
static blit_point_t tile_offset = {0, 0};
static blit_point_t camera_offset = {0, 0};

static blit_vec2_t player_position = {0, 0};
static blit_vec2_t player_velocity = {0, 0};
static uint8_t player_jump_count = 0;
static uint32_t player_progress = 0;
static bool player_on_floor = false;

static uint8_t last_passage_width = 0;
static uint8_t passages[PASSAGE_COUNT];
static uint32_t prng_lfsr = 0x64063701;
static const uint16_t prng_tap = 0x74b8;

// External symbols
extern uint8_t __fb_start;
extern char _flash_end;

// Forward declarations
void init(uint32_t);
int update(uint32_t time);
void render(uint32_t time);
uint32_t get_random_number();
uint8_t get_tile_at(uint8_t x, uint8_t y);
uint8_t get_adjacent_tile_solid_flags(uint8_t x, uint8_t y);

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

// --- Helpers ---
uint32_t get_random_number() {
    uint8_t lsb = prng_lfsr & 1;
    prng_lfsr >>= 1;
    if (lsb) prng_lfsr ^= prng_tap;
    return prng_lfsr;
}

uint8_t get_tile_at(uint8_t x, uint8_t y) {
    if (x >= TILES_X) return TILE_SOLID;
    if (y >= TILES_Y) return 0;
    return tiles[y * TILES_X + x];
}

uint8_t get_adjacent_tile_solid_flags(uint8_t x, uint8_t y) {
    uint8_t f = 0;
    if (get_tile_at(x - 1, y) & TILE_SOLID) f |= TILE_LEFT;
    if (get_tile_at(x + 1, y) & TILE_SOLID) f |= TILE_RIGHT;
    if (get_tile_at(x, y - 1) & TILE_SOLID) f |= TILE_ABOVE;
    if (get_tile_at(x, y + 1) & TILE_SOLID) f |= TILE_BELOW;
    if (get_tile_at(x - 1, y - 1) & TILE_SOLID) f |= TILE_ABOVE_LEFT;
    if (get_tile_at(x + 1, y - 1) & TILE_SOLID) f |= TILE_ABOVE_RIGHT;
    if (get_tile_at(x - 1, y + 1) & TILE_SOLID) f |= TILE_BELOW_LEFT;
    if (get_tile_at(x + 1, y + 1) & TILE_SOLID) f |= TILE_BELOW_RIGHT;
    return f;
}

void render_tile(uint8_t tile, uint8_t x, uint8_t y) {
    int tx = x * TILE_W + tile_offset.x + camera_offset.x;
    int ty = y * TILE_H + tile_offset.y + camera_offset.y;
    uint8_t f = get_adjacent_tile_solid_flags(x, y);

    bool r_tl = (f & (TILE_ABOVE_LEFT | TILE_ABOVE | TILE_LEFT)) == 0;
    bool r_tr = (f & (TILE_ABOVE_RIGHT | TILE_ABOVE | TILE_RIGHT)) == 0;
    bool r_bl = (f & (TILE_BELOW_LEFT | TILE_BELOW | TILE_LEFT)) == 0;
    bool r_br = (f & (TILE_BELOW_RIGHT | TILE_BELOW | TILE_RIGHT)) == 0;

    blit_pen_t color = blit_hsv_to_rgba(((120.0f - ty) + 110.0f) / 120.0f, 0.5f, 0.8f);

    if (tile & TILE_SOLID) {
        blit_fb.pen = color;
        int sx = r_tl ? 1 : 0, w = TILE_W - (r_tl ? 1 : 0) - (r_tr ? 1 : 0);
        blit_surface_h_span(&blit_fb, (blit_point_t){tx + sx, ty}, w);
        sx = r_bl ? 1 : 0; w = TILE_W - (r_bl ? 1 : 0) - (r_br ? 1 : 0);
        blit_surface_h_span(&blit_fb, (blit_point_t){tx + sx, ty + TILE_H - 1}, w);
        blit_surface_fill_rect(&blit_fb, (blit_rect_t){tx, ty + 1, TILE_W, TILE_H - 2});
    } else {
        blit_fb.pen = color;
        if ((f & TILE_ABOVE) && (f & TILE_LEFT)) blit_surface_pixel(&blit_fb, (blit_point_t){tx, ty});
        if ((f & TILE_ABOVE) && (f & TILE_RIGHT)) blit_surface_pixel(&blit_fb, (blit_point_t){tx + TILE_W - 1, ty});
        if ((f & TILE_BELOW) && (f & TILE_LEFT)) blit_surface_pixel(&blit_fb, (blit_point_t){tx, ty + TILE_H - 1});
        if ((f & TILE_BELOW) && (f & TILE_RIGHT)) blit_surface_pixel(&blit_fb, (blit_point_t){tx + TILE_W - 1, ty + TILE_H - 1});
    }
}

uint16_t generate_row_mask() {
    uint16_t mask = 0;
    uint8_t pw = (uint8_t)(((sinf(current_row / 10.0f) + 1.0f) / 2.0f) * PASSAGE_COUNT);
    for (int p = 0; p < PASSAGE_COUNT; p++) {
        if (p > pw) continue;
        uint8_t ts = get_random_number() % 7;
        mask |= (0x8000 >> passages[p]);
        switch(get_random_number() % 3) {
            case 0: while(ts--) { if (passages[p] < TILES_X - 2) passages[p]++; mask |= (0x8000 >> passages[p]); } break;
            case 1: while(ts--) { if (passages[p] > 1) passages[p]--; mask |= (0x8000 >> passages[p]); } break;
        }
    }
    last_passage_width = pw;
    return mask;
}

void init(uint32_t unused) {
    (void)unused;
    blit_audio_init(); blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    for (int i = 0; i < PASSAGE_COUNT; i++) passages[i] = 8;
    for (int i = 0; i < TILES_X * TILES_Y; i++) tiles[i] = TILE_SOLID;
    player_position = blit_vec2_init(80, 60);
}

int update(uint32_t time) {
    (void)time;
    // Basic movement logic
    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_LEFT) player_velocity.x -= 0.1f;
    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_RIGHT) player_velocity.x += 0.1f;
    
    blit_vec2_add(&player_position, &player_velocity);
    player_velocity.x *= 0.9f;
    player_velocity.y += 0.05f; // gravity
    
    if (player_position.y < 40) {
        float diff = 40 - player_position.y;
        player_position.y = 40;
        tile_offset.y += (int)diff;
        if (tile_offset.y >= TILE_H) {
            tile_offset.y -= TILE_H;
            memmove(tiles + TILES_X, tiles, TILES_X * (TILES_Y - 1));
            uint16_t mask = generate_row_mask();
            for (int x = 0; x < TILES_X; x++) tiles[x] = (mask & (0x8000 >> x)) ? 0 : TILE_SOLID;
            current_row++;
        }
    }
    return 0;
}

void render(uint32_t time) {
    (void)time;
    blit_fb.pen = (blit_pen_t){39, 39, 54, 255};
    blit_surface_clear(&blit_fb);
    for (int y = 0; y < TILES_Y; y++) {
        for (int x = 0; x < TILES_X; x++) render_tile(tiles[y * TILES_X + x], x, y);
    }
    // Player
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){(int)player_position.x, (int)player_position.y, 4, 8});
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text(&blit_fb, "RAINBOW ASCENT", &blit_minimal_font, (blit_point_t){5, 5}, true, BLIT_ALIGN_LEFT);
}

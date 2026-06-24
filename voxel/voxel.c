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
#define PI 3.1415926535f
#define TILE_CACHE_SIZE 64
#define MAP_TILES 32

// Globals
static blit_pen_t sky_colour = {127, 182, 212, 255};
static blit_pen_t colour_map_palette[256];

static uint16_t *tiles[MAP_TILES][MAP_TILES];
static uint16_t *free_tiles_stack[TILE_CACHE_SIZE];
static int free_tiles_top = -1;
static uint16_t tile_cache_buffer[32 * 32 * TILE_CACHE_SIZE];

static blit_vec3_t player_pos = {64, 64, 100};
static float player_angle = 0.0f;
static float player_lean = 0.0f;
static float player_pitch = 0.0f;

static uint8_t visited[MAP_TILES][MAP_TILES];
static uint8_t terrain_index = 1;

// External symbols
extern uint8_t __fb_start;
extern char _flash_end;

// Forward declarations
void init(uint32_t);
int update(uint32_t time);
void render(uint32_t time);
void load_map();
void load_tile(int16_t x, int16_t y);
uint16_t get_sample(int16_t x, int16_t y);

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
static float deg2rad(float d) { return d * PI / 180.0f; }

void load_map() {
    // load palette data from first 768 bytes
    for (uint16_t i = 0; i < 256; i++) {
        colour_map_palette[i] = (blit_pen_t){demo_map[i * 3 + 0], demo_map[i * 3 + 1], demo_map[i * 3 + 2], 255};
    }

    for (int y = 0; y < MAP_TILES; y++) {
        for (int x = 0; x < MAP_TILES; x++) {
            tiles[x][y] = NULL;
        }
    }

    free_tiles_top = -1;
    for (int i = 0; i < TILE_CACHE_SIZE; i++) {
        free_tiles_stack[++free_tiles_top] = &tile_cache_buffer[32 * 32 * i];
    }
}

void load_tile(int16_t x, int16_t y) {
    uint32_t tile_size = 32 * 32 * 2;
    uint32_t offset = 768 + ((x + y * MAP_TILES) * tile_size);

    if (free_tiles_top >= 0) {
        tiles[x][y] = free_tiles_stack[free_tiles_top--];
        memcpy(tiles[x][y], demo_map + offset, tile_size);
    }
}

uint16_t get_sample(int16_t x, int16_t y) {
    uint8_t tx = (x >> 5) & 0x1f;
    uint8_t ty = (y >> 5) & 0x1f;
    visited[tx][ty] = 1;
    if (tiles[tx][ty] == NULL) return 0;
    uint16_t sx = x & 0x1f;
    uint16_t sy = y & 0x1f;
    return tiles[tx][ty][sx + sy * 32];
}

void init(uint32_t unused) {
    (void)unused;
    blit_audio_init();
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    load_map();
}

int update(uint32_t time) {
    (void)time;
    float old_angle = player_angle;
    player_angle -= blit_input.joystick.x * 2.0f;
    player_lean = (player_angle - old_angle) * 10.0f;

    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_UP) player_pos.z += 1.0f;
    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_DOWN) player_pos.z -= 1.0f;

    player_pos.x += sinf(deg2rad(player_angle)) * blit_input.joystick.y * 2.0f;
    player_pos.y += cosf(deg2rad(player_angle)) * blit_input.joystick.y * 2.0f;
    player_pitch = blit_input.joystick.y * 20.0f;

    if (player_pos.x < 0) player_pos.x = 1023.0f;
    if (player_pos.x > 1023.0f) player_pos.x = 0.0f;
    if (player_pos.y < 0) player_pos.y = 1023.0f;
    if (player_pos.y > 1023.0f) player_pos.y = 0.0f;

    // Remove unused tiles
    for (int y = 0; y < MAP_TILES; y++) {
        for (int x = 0; x < MAP_TILES; x++) {
            if (tiles[x][y] != NULL && !visited[x][y]) {
                free_tiles_stack[++free_tiles_top] = tiles[x][y];
                tiles[x][y] = NULL;
            }
        }
    }

    // Load needed tiles
    for (int y = 0; y < MAP_TILES; y++) {
        for (int x = 0; x < MAP_TILES; x++) {
            if (tiles[x][y] == NULL && visited[x][y]) {
                load_tile(x, y);
            }
        }
    }

    return 0;
}

void render(uint32_t time) {
    (void)time;
    uint32_t ms_start = blit_now();
    blit_fb.pen = sky_colour;
    blit_surface_clear(&blit_fb);

    float horizon = 20.0f + player_pitch;
    float near = 3.0f;
    float far = 300.0f;

    static int16_t height_buffer[160];
    memset(visited, 0, sizeof(visited));
    for (int i = 0; i < blit_fb.bounds.w; i++) height_buffer[i] = blit_fb.bounds.h;

    float angle_rad = deg2rad(player_angle);
    float sina = sinf(angle_rad), cosa = cosf(angle_rad);

    float z = near;
    while (z < far) {
        blit_vec2_t f_left = { -cosa * z - sina * z, sina * z - cosa * z };
        blit_vec2_t f_right = { cosa * z - sina * z, -sina * z - cosa * z };
        blit_vec2_t step = { (f_right.x - f_left.x) / blit_fb.bounds.w, (f_right.y - f_left.y) / blit_fb.bounds.w };
        float lean_step = player_lean * 2.0f / blit_fb.bounds.w;

        uint8_t fog_b = (uint8_t)((z / far / 1.5f) * 255.0f);
        blit_pen_t fog = { (uint8_t)((sky_colour.r * fog_b) >> 8), (uint8_t)((sky_colour.g * fog_b) >> 8), (uint8_t)((sky_colour.b * fog_b) >> 8), 255 };
        uint8_t terrain_blend = 255 - fog_b;

        blit_vec2_t sample_p = { f_left.x + player_pos.x, f_left.y + player_pos.y };
        float sample_lean = -player_lean;
        float invz = 100.0f / z;

        for (int i = 0; i < blit_fb.bounds.w; i++) {
            uint16_t sample = get_sample((int16_t)sample_p.x, (int16_t)sample_p.y);
            uint8_t c_idx = sample >> 8;
            int16_t h = (int16_t)((player_pos.z - (sample & 0xff)) * invz + horizon + sample_lean);

            if (h < height_buffer[i]) {
                blit_pen_t c = colour_map_palette[c_idx];
                c.r = (uint8_t)(((c.r * terrain_blend) >> 8) + fog.r);
                c.g = (uint8_t)(((c.g * terrain_blend) >> 8) + fog.g);
                c.b = (uint8_t)(((c.b * terrain_blend) >> 8) + fog.b);
                blit_fb.pen = c;
                blit_surface_v_span(&blit_fb, (blit_point_t){i, h}, height_buffer[i] - h);
                height_buffer[i] = h;
            }
            blit_vec2_add(&sample_p, &step);
            sample_lean += lean_step;
        }
        z *= 1.025f;
    }

    uint32_t ms_end = blit_now();
    char buf[32];
    snprintf(buf, sizeof(buf), "%lu ms", ms_end - ms_start);
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, (blit_point_t){5, 110}, true, BLIT_ALIGN_LEFT);
}

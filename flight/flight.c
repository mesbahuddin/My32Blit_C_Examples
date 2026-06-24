#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "engine/graphics/mode7.h"
#include "assets.h"
#include "flight_data.h"

// Constants
#define MAP_SIZE 128
#define MAX_OBJECTS 256
#define PI 3.1415926535f

typedef struct {
    blit_vec2_t pos;
    uint8_t type;
} object_t;

typedef struct {
    object_t o;
    float dist;
    blit_vec2_t vs;
} draw_object_t;

// Surfaces
static blit_surface_t sprites_surface;
static blit_surface_t water_surface;
static blit_tilemap_t ground_tilemap;

// Globals
static object_t objects[MAX_OBJECTS];
static uint16_t num_objects = 0;

static blit_vec2_t player_pos = {512, 512};
static blit_vec2_t player_vel = {0, 0};
static float player_angle = -15.0f * (PI / 180.0f);

static float fov = 95.0f * (PI / 180.0f);
static float far_z = 500.0f;
static float near_z = 10.0f;
static blit_rect_t viewport = {0, 50, 160, 70};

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

// --- Helpers ---
static float deg2rad(float a) { return a * (PI / 180.0f); }
static float rad2deg(float r) { return r * (180.0f / PI); }

static int compare_draw_objects(const void *a, const void *b) {
    float da = ((const draw_object_t *)a)->dist;
    float db = ((const draw_object_t *)b)->dist;
    return (db > da) - (db < da); // Furthest first
}

float calculate_fade_alpha(int maxDist, int minDist, float dist) {
    float range = (float)(maxDist - minDist);
    float n = dist - (float)minDist;
    float percentage = n / range;
    float alpha = 1.0f - percentage;
    if (alpha < 0) alpha = 0;
    if (alpha > 1.0f) alpha = 1.0f;
    return alpha * 255.0f;
}

void init(uint32_t unused) {
    (void)unused;
    blit_audio_init();
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);

    blit_surface_load(&sprites_surface, packed_data);
    blit_surface_load(&water_surface, water_packed_data);

    // Initialize tilemap for ground
    // The layer_data is 128x128
    blit_tilemap_init(&ground_tilemap, (void*)layer_data, (uint8_t*)layer_transforms, (blit_size_t){MAP_SIZE, MAP_SIZE}, &sprites_surface);
    ground_tilemap.repeat = BLIT_TILEMAP_REPEAT;

    // Extract objects
    for (int y = 0; y < MAP_SIZE; y++) {
        for (int x = 0; x < MAP_SIZE; x++) {
            uint8_t tid = layer_data[y * MAP_SIZE + x];
            if (tid >= 27 && tid <= 30 && num_objects < MAX_OBJECTS) {
                objects[num_objects].pos = blit_vec2_init(x * 8.0f + 4, y * 8.0f + 4);
                objects[num_objects].type = tid - 26;
                num_objects++;
            }
        }
    }
}

int update(uint32_t time) {
    (void)time;
    static float angle_delta = 0.0f;
    float target_speed = 0.0f;
    float lerp_factor = 0.002f;

    bool is_off_ground = fabsf(far_z - 500.0f) > 0.001f;

    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_LEFT) angle_delta -= 0.025f;
    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_RIGHT) angle_delta += 0.025f;
    
    angle_delta += blit_input.joystick.x / 40.0f;
    if (angle_delta > 0.5f) angle_delta = 0.5f;
    if (angle_delta < -0.5f) angle_delta = -0.5f;

    if (blit_input.buttons.state & BLIT_BUTTON_Y) {
        target_speed = is_off_ground ? 2.0f : 0.5f;
    } else {
        target_speed = is_off_ground ? 0.8f : 0.0f;
    }

    if (blit_input.buttons.state & BLIT_BUTTON_X) {
        target_speed = is_off_ground ? 0.5f : 0.0f;
        if (!is_off_ground) lerp_factor *= 5.0f;
    }

    player_angle += deg2rad(angle_delta);
    
    blit_mat3_t rot = blit_mat3_rotation(player_angle);
    blit_vec2_t move_dir = {0, -1};
    blit_vec2_transform(&move_dir, &rot);
    
    // Simple vel lerp
    player_vel.x += (move_dir.x * target_speed - player_vel.x) * lerp_factor * 100.0f; // Approx
    player_vel.y += (move_dir.y * target_speed - player_vel.y) * lerp_factor * 100.0f;

    blit_vec2_add(&player_pos, &player_vel);

    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_UP) far_z += 2.0f;
    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_DOWN) far_z -= 2.0f;
    if (far_z < 100) far_z = 100;
    if (far_z > 1000) far_z = 1000;

    angle_delta *= 0.9f;
    return 0;
}

void render(uint32_t time_ms) {
    (void)time_ms;
    uint32_t ms_start = blit_now();

    // Sky
    blit_fb.pen = (blit_pen_t){99, 155, 255, 255};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){0, 0, 160, 50});

    // Dark water base
    blit_fb.pen = (blit_pen_t){91, 110, 225, 255};
    blit_surface_fill_rect(&blit_fb, viewport);

    // Water patterns
    blit_fb.alpha = 55;
    for (int y = 50; y < 120; y += 64) {
        for (int x = 0; x < 160; x += 64) {
            blit_surface_blit(&blit_fb, &water_surface, (blit_rect_t){0, 0, 64, 64}, (blit_point_t){x, y}, 0);
        }
    }
    blit_fb.alpha = 255;

    // Ground
    blit_mode7_draw(&blit_fb, &ground_tilemap, fov, player_angle, player_pos, near_z, far_z, viewport);

    // Objects
    draw_object_t drawables[MAX_OBJECTS];
    uint16_t num_drawables = 0;

    blit_mat3_t rot = blit_mat3_rotation(player_angle);
    blit_vec2_t forward = {0, -1};
    blit_vec2_transform(&forward, &rot);

    for (int i = 0; i < num_objects; i++) {
        blit_vec2_t vo = blit_vec2_sub_new(objects[i].pos, player_pos);
        float dist = blit_vec2_length(&vo);
        blit_vec2_normalize(&vo);
        
        if (blit_vec2_dot(&forward, &vo) > 0) {
            blit_vec2_t vs = blit_mode7_world_to_screen(objects[i].pos, fov, player_angle, player_pos, near_z, far_z, viewport);
            drawables[num_drawables].o = objects[i];
            drawables[num_drawables].dist = dist;
            drawables[num_drawables].vs = vs;
            num_drawables++;
        }
    }

    qsort(drawables, num_drawables, sizeof(draw_object_t), compare_draw_objects);

    for (int i = 0; i < num_drawables; i++) {
        if (drawables[i].dist < 600.0f) {
            if (drawables[i].dist > 300.0f) {
                blit_fb.alpha = (uint8_t)calculate_fade_alpha(600, 300, drawables[i].dist);
            } else {
                blit_fb.alpha = 255;
            }

            blit_rect_t sr = {120, 112, 8, 16};
            float scale = 200.0f / drawables[i].dist;
            blit_rect_t dr = {
                (int32_t)(drawables[i].vs.x - 4 * scale),
                (int32_t)(drawables[i].vs.y - 15 * scale),
                (int32_t)(sr.w * scale),
                (int32_t)(sr.h * scale)
            };
            
            blit_fb.sprites = &sprites_surface;
            blit_surface_stretch_blit(&blit_fb, &sprites_surface, sr, dr, 0);
        }
    }
    blit_fb.alpha = 255;

    // Debug
    char buf[64];
    snprintf(buf, sizeof(buf), "X: %d Y: %d", (int)player_pos.x, (int)player_pos.y);
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, (blit_point_t){5, 5}, true, BLIT_ALIGN_LEFT);
    snprintf(buf, sizeof(buf), "A: %d", (int)rad2deg(player_angle));
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, (blit_point_t){5, 15}, true, BLIT_ALIGN_LEFT);

    uint32_t ms_end = blit_now();
    snprintf(buf, sizeof(buf), "ms: %lu", ms_end - ms_start);
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, (blit_point_t){5, 110}, true, BLIT_ALIGN_LEFT);
}

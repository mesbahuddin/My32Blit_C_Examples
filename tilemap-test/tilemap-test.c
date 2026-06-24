#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "engine/graphics/tilemap.h"
#include "assets.h"

// Constants
#define PI 3.1415926535f

// Globals
static blit_surface_t sprites_surface;
static blit_tilemap_t* environment;
static uint32_t current_time;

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

float deg2rad(float a) {
    return a * (PI / 180.0f);
}

// Effect Callbacks
static blit_mat3_t dream(uint8_t y, void *user_data) {
    (void)user_data;
    float progress = (sinf(current_time / 2000.0f) + 1.0f) * 0.6f;
    if (progress > 1.0f) progress = 1.0f;

    blit_fb.alpha = (uint8_t)(progress * 255.0f);
    float step = (current_time / 200.0f) + (y / 10.0f);
    float x_offset = (sinf(step) * (cosf(step) * 50.0f)) * (1.0f - progress);

    return blit_mat3_translation(blit_vec2_init(256.0f + x_offset - 80.0f, 156.0f - 60.0f));
}

static blit_mat3_t rotozoom(uint8_t y, void *user_data) {
    (void)y; (void)user_data;
    float progress = (sinf(current_time / 2000.0f) + 1.0f) / 2.0f;
    float angle = (1.0f - progress) * 360.0f;
    float scale = progress;

    blit_mat3_t transform = blit_mat3_identity();
    blit_mat3_t m;
    
    m = blit_mat3_translation(blit_vec2_init(256.0f, 156.0f));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_rotation(deg2rad(angle));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_scale(blit_vec2_init(scale, scale));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_translation(blit_vec2_init(-80.0f, -60.0f));
    blit_mat3_mul(&transform, &m);

    return transform;
}

static blit_mat3_t zoom(uint8_t y, void *user_data) {
    (void)y; (void)user_data;
    float progress = (sinf(current_time / 1000.0f) + 1.0f) / 2.0f;
    float scale = progress;

    blit_mat3_t transform = blit_mat3_identity();
    blit_mat3_t m;
    
    m = blit_mat3_translation(blit_vec2_init(256.0f, 156.0f));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_scale(blit_vec2_init(scale, scale));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_translation(blit_vec2_init(-80.0f, -60.0f));
    blit_mat3_mul(&transform, &m);

    return transform;
}

static blit_mat3_t perspective(uint8_t y, void *user_data) {
    (void)user_data;
    float progress = (sinf(current_time / 2000.0f) + 1.0f) / 2.0f;
    if (progress > 1.0f) progress = 1.0f;

    blit_fb.alpha = y + (255 - 120);
    float scale = (y + 1) / 30.0f;

    blit_mat3_t transform = blit_mat3_identity();
    blit_mat3_t m;
    
    m = blit_mat3_translation(blit_vec2_init(156.0f, 130.0f + progress * 80.0f));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_scale(blit_vec2_init(1.0f / scale, 1.0f / scale));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_translation(blit_vec2_init(-80.0f, -60.0f));
    blit_mat3_mul(&transform, &m);

    return transform;
}

static blit_mat3_t water(uint8_t y, void *user_data) {
    (void)user_data;
    float step = (current_time / 200.0f) + (y / 10.0f);
    float x_offset = (sinf(step) + sinf(step / 3.0f) + sinf(step * 2.0f)) * 2.0f;

    return blit_mat3_translation(blit_vec2_init(156.0f + x_offset - 80.0f, 130.0f - 60.0f));
}

static blit_mat3_t warp(uint8_t y, void *user_data) {
    (void)user_data;
    float step = (current_time / 1000.0f) + (y / 100.0f);
    float x_offset = (sinf(step) * (cosf(step) * 50.0f));
    float angle = sinf(current_time / 500.0f) * 50.0f;

    blit_mat3_t transform = blit_mat3_identity();
    blit_mat3_t m;
    
    m = blit_mat3_translation(blit_vec2_init(140.0f, 140.0f));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_translation(blit_vec2_init(x_offset, 0.0f));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_rotation(deg2rad(angle));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_translation(blit_vec2_init(-80.0f, -60.0f));
    blit_mat3_mul(&transform, &m);

    return transform;
}

static blit_mat3_t ripple(uint8_t y, void *user_data) {
    (void)user_data;
    float step = (current_time / 250.0f) + (y / 25.0f);
    float scale = (sinf(step) / 4.0f) + 1.0f;

    blit_mat3_t transform = blit_mat3_identity();
    blit_mat3_t m;
    
    m = blit_mat3_translation(blit_vec2_init(256.0f, 156.0f));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_scale(blit_vec2_init(scale, scale));
    blit_mat3_mul(&transform, &m);
    
    m = blit_mat3_translation(blit_vec2_init(-80.0f, -60.0f));
    blit_mat3_mul(&transform, &m);

    return transform;
}

static blit_mat3_t betamax(uint8_t y, void *user_data) {
    (void)user_data;
    float step = (current_time / 250.0f) + (y / 25.0f);
    blit_point_t shake = {0, 0};

    int8_t scale = (int8_t)((sinf(step) + 1.0f) * 5);
    if (scale > 0) {
        shake.x = (rand() % scale) - scale / 2;
        shake.y = (rand() % scale) - scale / 2;
    }

    return blit_mat3_translation(blit_vec2_init(256.0f + shake.x - 80.0f, 156.0f + shake.y - 60.0f));
}

static blit_mat3_t shake_effect(uint8_t y, void *user_data) {
    (void)y; (void)user_data;
    static uint32_t last_time = 0;
    static blit_point_t shake = {0, 0};

    if (current_time != last_time) {
        last_time = current_time;
        uint8_t clamp = 20;
        float scale = sinf(current_time / 300.0f);
        if (scale < 0.0f) scale = 0.0f;

        shake.x = (int)((rand() % clamp) * scale);
        shake.y = (int)((rand() % clamp) * scale);
    }

    return blit_mat3_translation(blit_vec2_init(256.0f + shake.x - 80.0f, 156.0f + shake.y - 60.0f));
}

// Effect List
typedef blit_mat3_t (*effect_func_t)(uint8_t, void*);
static const effect_func_t effect_callbacks[] = {
    zoom, dream, ripple, rotozoom, warp, perspective, water, betamax, shake_effect
};

static const char* effect_names[] = {
    "zoom", "dream", "ripple", "rotozoom", "warp", "perspective", "water", "betamax", "shake"
};

static uint8_t current_effect = 0;

void init(uint32_t unused) {
    (void)unused;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);

    blit_surface_load(&sprites_surface, asset_platformer);
    environment = blit_tilemap_load_tmx(asset_tilemap, &sprites_surface, 0);
    if (environment) {
        environment->repeat = BLIT_TILEMAP_REPEAT;
    }
}

void render(uint32_t time_ms) {
    current_time = time_ms;

    blit_fb.alpha = 255;
    blit_fb.pen = (blit_pen_t){39, 39, 54, 255};
    blit_surface_clear(&blit_fb);

    if (environment) {
        blit_tilemap_draw(environment, &blit_fb, (blit_rect_t){0, 0, 160, 120}, effect_callbacks[current_effect], NULL);
    }

    blit_fb.alpha = 255;
    for (int i = 0; i < 9; i++) {
        if (current_effect == i)
            blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
        else
            blit_fb.pen = (blit_pen_t){255, 255, 255, 100};

        blit_surface_text(&blit_fb, effect_names[i], &blit_minimal_font, (blit_point_t){5, 19 + (i * 10)}, true, BLIT_ALIGN_LEFT);
    }

    // Header bar
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){0, 0, 160, 14});
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_text(&blit_fb, "Tilemap demo", &blit_minimal_font, (blit_point_t){5, 4}, true, BLIT_ALIGN_TOP_LEFT);
}

int update(uint32_t time) {
    (void)time;
    if (blit_input.buttons.pressed & BLIT_BUTTON_DPAD_DOWN) {
        current_effect = (current_effect + 1) % 9;
    }
    if (blit_input.buttons.pressed & BLIT_BUTTON_DPAD_UP) {
        current_effect = (current_effect == 0) ? 8 : current_effect - 1;
    }
    return 0;
}

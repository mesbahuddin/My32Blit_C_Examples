#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "engine/types/mat3.h"

// Constants
#define PI 3.1415926535f

// Globals
static float player_angle = 0.0f;

// External symbols
extern uint8_t __fb_start;
extern char _flash_end;

// Forward declarations
void init(uint32_t);
int update(uint32_t time);
void render(uint32_t time);
void draw_matrix_test(blit_vec2_t *vecs, blit_mat3_t *trs, int num_trs);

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

void draw_matrix_test(blit_vec2_t *vecs, blit_mat3_t *trs, int num_trs) {
    uint8_t s = (uint8_t)(150 / num_trs);
    blit_pen_t p = {255, 255, 255, 32};
    blit_vec2_t o = {80, 60};

    blit_fb.pen = p;
    for (int i = 0; i < 4; i++) {
        blit_surface_line(&blit_fb, 
            blit_point_from_vec2(blit_vec2_add_new(vecs[i], o)), 
            blit_point_from_vec2(blit_vec2_add_new(vecs[(i + 1) % 4], o)));
    }

    for (int i = 0; i < num_trs; i++) {
        p.a += s;
        for (int j = 0; j < 4; j++) {
            blit_vec2_transform(&vecs[j], &trs[i]);
        }
        blit_fb.pen = p;
        for (int j = 0; j < 4; j++) {
            blit_surface_line(&blit_fb, 
                blit_point_from_vec2(blit_vec2_add_new(vecs[j], o)), 
                blit_point_from_vec2(blit_vec2_add_new(vecs[(j + 1) % 4], o)));
        }
    }

    // reverse
    for (int i = num_trs - 1; i >= 0; i--) {
        blit_mat3_t inv = trs[i];
        blit_mat3_inverse(&inv);
        for (int j = 0; j < 4; j++) {
            blit_vec2_transform(&vecs[j], &inv);
        }
        blit_fb.pen = (blit_pen_t){255, 0, 0, 255};
        for (int j = 0; j < 4; j++) {
            blit_surface_line(&blit_fb, 
                blit_point_from_vec2(blit_vec2_add_new(vecs[j], o)), 
                blit_point_from_vec2(blit_vec2_add_new(vecs[(j + 1) % 4], o)));
        }
    }
}

void init(uint32_t unused) {
    (void)unused;
    blit_audio_init();
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
}

void render(uint32_t time_ms) {
    (void)time_ms;
    blit_fb.pen = (blit_pen_t){20, 30, 40, 255};
    blit_surface_clear(&blit_fb);

    blit_vec2_t vecs[4] = {
        {-10, -10}, {10, -10}, {10, 10}, {-10, 10}
    };

    blit_mat3_t trs[4] = {
        blit_mat3_translation(blit_vec2_init(20, 20)),
        blit_mat3_scale(blit_vec2_init(2, 2)),
        blit_mat3_rotation(player_angle),
        blit_mat3_translation(blit_vec2_init(10, 10))
    };

    draw_matrix_test(vecs, trs, 4);

    char buf[32];
    snprintf(buf, sizeof(buf), "angle: %d", (int)player_angle);
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, (blit_point_t){5, 5}, true, BLIT_ALIGN_LEFT);
}

int update(uint32_t time) {
    (void)time;
    player_angle += 0.05f;
    return 0;
}

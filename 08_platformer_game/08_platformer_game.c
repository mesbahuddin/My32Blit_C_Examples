/* 08_platformer_game: Complete 2D Platformer Reference Template (Physics, Coins, Enemies, Glow, SFX). */
#include "engine/engine.h"
#include "engine/game_helpers.h"
#include "engine/audio/sfx.h"
#include "example_ui.h"
#include <math.h>
#include <stdio.h>

#define MAP_W 40
#define MAP_H 12
#define TILE  8

/* 0=air, 1=brick, 2=coin, 3=torch */
static const char *level_src[MAP_H] = {
    "........................................",
    "........................................",
    "...............222......................",
    "..............11111........222..........",
    "........22................11111.........",
    ".......1111.........3...............22..",
    "...................1111............1111.",
    "...222......22.............222..........",
    "..11111....1111....222....11111....3....",
    "..........111111..11111...........111...",
    "1111111111111111111111111111111111111111",
    "1111111111111111111111111111111111111111",
};

static uint8_t level[MAP_H][MAP_W];
static float px = 20.0f, py = 64.0f, pvx = 0.0f, pvy = 0.0f;
static int coyote = 0, coins = 0, best_coins = 0;
static blit_camera_t cam;
static uint32_t last_ms = 0;
static float slime_x[2] = {120.0f, 224.0f}, slime_dir[2] = {0.5f, -0.5f};

static void reset_level(void) {
    for (int y = 0; y < MAP_H; ++y)
        for (int x = 0; x < MAP_W; ++x)
            level[y][x] = level_src[y][x] == '1' ? 1 : level_src[y][x] == '2' ? 2 : level_src[y][x] == '3' ? 3 : 0;
    px = 20.0f; py = 64.0f; pvx = pvy = 0.0f; coins = 0; coyote = 0;
    blit_camera_init(&cam, 160, 120, MAP_W * TILE, MAP_H * TILE);
}

static bool solid_at(float x, float y) {
    int tx = (int)(x / TILE), ty = (int)(y / TILE);
    if (tx < 0 || tx >= MAP_W || ty >= MAP_H) return true;
    if (ty < 0) return false;
    return level[ty][tx] == 1;
}

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    blit_set_save_identity("example_08_plat");
    blit_load_data(&best_coins, sizeof(best_coins), 0);
    reset_level();
}

int update(uint32_t time) {
    uint32_t dt = last_ms ? (time - last_ms) : 16u;
    last_ms = time;
    if (blit_buttons_pressed(BLIT_BUTTON_Y)) reset_level();

    pvx = blit_buttons_held(BLIT_BUTTON_DPAD_LEFT) ? -1.4f : blit_buttons_held(BLIT_BUTTON_DPAD_RIGHT) ? 1.4f : 0.0f;
    if (coyote > 0 && blit_buttons_pressed(BLIT_BUTTON_A)) {
        pvy = -3.4f;
        coyote = 0;
        blit_sfx_play(BLIT_SFX_JUMP, 520, 0x7000);
    }
    pvy += 0.16f;
    if (pvy > 3.5f) pvy = 3.5f;

    /* Horizontal move + tile collision */
    float nx = px + pvx;
    if (!solid_at(nx, py + 1) && !solid_at(nx + 6, py + 1) && !solid_at(nx, py + 6) && !solid_at(nx + 6, py + 6))
        px = nx;

    /* Vertical move + tile collision + coyote time */
    float ny = py + pvy;
    if (pvy >= 0) {
        if (solid_at(px + 1, ny + 7) || solid_at(px + 5, ny + 7)) {
            py = (float)(((int)(ny + 7) / TILE) * TILE - 7);
            pvy = 0.0f;
            coyote = 6;
        } else {
            py = ny;
            if (coyote > 0) coyote--;
        }
    } else {
        if (solid_at(px + 1, ny) || solid_at(px + 5, ny)) {
            pvy = 0.0f;
        } else {
            py = ny;
        }
    }

    /* Collect coins */
    int cx = (int)((px + 3) / TILE), cy = (int)((py + 3) / TILE);
    if (cx >= 0 && cx < MAP_W && cy >= 0 && cy < MAP_H && level[cy][cx] == 2) {
        level[cy][cx] = 0;
        coins++;
        blit_sfx_play(BLIT_SFX_COIN, 980, 0x7000);
        if (coins > best_coins) {
            best_coins = coins;
            blit_save_data(&best_coins, sizeof(best_coins), 0);
        }
    }

    /* Patrolling slimes */
    for (int i = 0; i < 2; ++i) {
        slime_x[i] += slime_dir[i];
        if (slime_x[i] < 80.0f || slime_x[i] > 280.0f) slime_dir[i] = -slime_dir[i];
        if (blit_aabb_overlap(px, py, 7.0f, 7.0f, slime_x[i], 73.0f, 7.0f, 6.0f)) {
            blit_sfx_play(BLIT_SFX_HIT, 160, 0x7000);
            blit_camera_shake(&cam, 3.0f, 180);
            px = 20.0f; py = 64.0f; pvy = 0.0f;
        }
    }

    /* Smooth camera follow + screen shake */
    blit_camera_follow(&cam, px + 4.0f, py + 4.0f, 0.15f, dt);
    return 0;
}

void render(uint32_t time) {
    blit_fb.pen = blit_pen_rgb(18, 22, 38);
    blit_surface_clear(&blit_fb);
    int ox = blit_camera_x(&cam);
    int oy = 13 + cam.shake_oy;

    /* Draw dynamic torch glow & level tiles */
    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            int sx = x * TILE - ox, sy = oy + y * TILE;
            if (sx < -TILE || sx > 160) continue;
            uint8_t t = level[y][x];
            if (t == 1) {
                blit_fb.pen = blit_pen_rgb(82, 98, 126);
                blit_surface_fill_rect(&blit_fb, blit_rect_init(sx, sy, TILE, TILE));
                blit_fb.pen = blit_pen_rgb(112, 132, 164);
                blit_surface_fill_rect(&blit_fb, blit_rect_init(sx, sy, TILE, 1));
            } else if (t == 2) {
                int bob = (int)(sinf((float)time * 0.006f + (float)x) * 1.5f);
                blit_fb.pen = blit_pen_rgb(255, 213, 79);
                blit_surface_circle(&blit_fb, blit_point_init(sx + 4, sy + 4 + bob), 2);
            } else if (t == 3) {
                blit_fb.pen = blit_pen_rgba(255, 160, 40, 48);
                blit_surface_circle(&blit_fb, blit_point_init(sx + 4, sy + 2), 18 + (int)((time / 90) & 3));
                blit_fb.pen = blit_pen_rgb(255, 190, 60);
                blit_surface_fill_rect(&blit_fb, blit_rect_init(sx + 3, sy + 1, 2, 6));
            }
        }
    }

    /* Slimes */
    blit_fb.pen = blit_pen_rgb(74, 222, 128);
    for (int i = 0; i < 2; ++i)
        blit_surface_fill_rect(&blit_fb, blit_rect_init((int)slime_x[i] - ox, oy + 74, 7, 6));

    /* Hero */
    blit_fb.pen = blit_pen_rgb(56, 206, 255);
    blit_surface_fill_rect(&blit_fb, blit_rect_init((int)px - ox, oy + (int)py, 7, 7));
    blit_fb.pen = blit_pen_rgb(255, 255, 255);
    blit_surface_fill_rect(&blit_fb, blit_rect_init((int)px - ox + 4, oy + (int)py + 2, 2, 2));

    char hud[44];
    snprintf(hud, sizeof(hud), "COINS:%d BEST:%d  A:JUMP Y:RESET", coins, best_coins);
    ex_draw_footer(hud);
    ex_draw_header("08 PLATFORMER", "GAME", 0, 1);
}

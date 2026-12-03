/* 02_tilemap_worlds: 2D Scrolling Tilemaps, Scanline Wave Effects & Mode-7 Flight. */
#include "engine/engine.h"
#include "graphics/mode7.h"
#include "graphics/tilemap.h"
#include "example_ui.h"
#include <math.h>
#include <string.h>

static int mode = 0;
static bool wave_fx = false;
static float cam_x = 0.0f, cam_y = 0.0f;
static float yaw = 0.0f, speed = 0.55f, alt = 22.0f;
static uint32_t g_time = 0;

/* 32x16 indexed tileset (4 tiles of 8x8: 0=water, 1=grass, 2=road, 3=building) */
static uint8_t tile_px[32 * 16];
static blit_pen_t tile_pal[8];
static blit_surface_t tile_sheet;
static uint8_t world_map[32 * 32];
static blit_tilemap_t world;

static blit_mat3_t wave_line_cb(uint8_t y, void *user) {
    (void)user;
    blit_mat3_t m = blit_mat3_identity();
    float wob = wave_fx ? sinf((float)y * 0.14f + (float)g_time * 0.006f) * 6.0f : 0.0f;
    m.v02 = cam_x + wob;
    m.v12 = cam_y;
    return m;
}

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);

    tile_pal[0] = blit_pen_rgb(24, 92, 168);  /* water */
    tile_pal[1] = blit_pen_rgb(48, 134, 210); /* water shimmer */
    tile_pal[2] = blit_pen_rgb(64, 168, 72);  /* grass */
    tile_pal[3] = blit_pen_rgb(92, 198, 86);  /* grass hi */
    tile_pal[4] = blit_pen_rgb(186, 152, 98); /* sand/road */
    tile_pal[5] = blit_pen_rgb(232, 206, 148);/* road stripe */
    tile_pal[6] = blit_pen_rgb(196, 64, 62);  /* roof */
    tile_pal[7] = blit_pen_rgb(242, 232, 210);/* wall */

    /* Paint 4 distinct 8x8 tiles */
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            /* Tile 0: water */
            tile_px[y * 32 + x] = ((x + y) % 4 == 0) ? 1 : 0;
            /* Tile 1: grass */
            tile_px[y * 32 + 8 + x] = ((x * 3 + y * 5) % 7 == 0) ? 3 : 2;
            /* Tile 2: road */
            tile_px[y * 32 + 16 + x] = (x == 3 || x == 4) && (y % 4 < 2) ? 5 : 4;
            /* Tile 3: house/runway block */
            tile_px[y * 32 + 24 + x] = (y < 4) ? 6 : 7;
        }
    }
    blit_surface_init(&tile_sheet, tile_px, BLIT_FORMAT_P, blit_size_init(32, 16));
    tile_sheet.palette = tile_pal;

    /* Build 32x32 island + roads map */
    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 32; ++x) {
            uint8_t t = 1;
            if (x < 3 || x > 28 || y < 3 || y > 28) t = 0;
            else if (x == 16 || y == 16) t = 2;
            else if ((x % 6 == 0) && (y % 6 == 0)) t = 3;
            world_map[y * 32 + x] = t;
        }
    }
    blit_tilemap_init(&world, world_map, NULL, blit_size_init(32, 32), &tile_sheet);
    world.repeat = BLIT_TILEMAP_REPEAT;
}

int update(uint32_t time) {
    g_time = time;
    mode = ex_step_mode(mode, 2);

    if (mode == 0) {
        if (blit_buttons_pressed(BLIT_BUTTON_A)) wave_fx = !wave_fx;
        if (ex_held(BLIT_BUTTON_DPAD_LEFT))  cam_x -= 1.5f;
        if (ex_held(BLIT_BUTTON_DPAD_RIGHT)) cam_x += 1.5f;
        if (ex_held(BLIT_BUTTON_DPAD_UP))    cam_y -= 1.5f;
        if (ex_held(BLIT_BUTTON_DPAD_DOWN))  cam_y += 1.5f;
        if (!ex_held(BLIT_BUTTON_DPAD_LEFT | BLIT_BUTTON_DPAD_RIGHT)) cam_x += 0.35f;
    } else {
        if (ex_held(BLIT_BUTTON_DPAD_LEFT))  yaw -= 0.04f;
        if (ex_held(BLIT_BUTTON_DPAD_RIGHT)) yaw += 0.04f;
        if (ex_held(BLIT_BUTTON_DPAD_UP) && alt > 8.0f) alt -= 0.5f;
        if (ex_held(BLIT_BUTTON_DPAD_DOWN) && alt < 60.0f) alt += 0.5f;
        if (ex_held(BLIT_BUTTON_A) && speed < 1.8f) speed += 0.03f;
        if (ex_held(BLIT_BUTTON_B) && speed > 0.1f) speed -= 0.03f;
        cam_x += sinf(yaw) * speed;
        cam_y -= cosf(yaw) * speed;
    }
    return 0;
}

void render(uint32_t time) {
    (void)time;
    static const char *names[2] = {"2D Scroller", "Mode-7 Flight"};

    if (mode == 0) {
        blit_tilemap_draw(&world, &blit_fb, blit_rect_init(0, 13, 160, 96), wave_line_cb, NULL);
        ex_draw_footer("DPAD:PAN  A:WAVE  X/Y:MODE");
    } else {
        /* Sky gradient above horizon (y=13..45) */
        for (int y = 13; y < 46; ++y) {
            uint8_t k = (uint8_t)((y - 13) * 4);
            blit_fb.pen = blit_pen_rgb((uint8_t)(24 + k / 2), (uint8_t)(92 + k), (uint8_t)(180 + k / 2));
            blit_surface_fill_rect(&blit_fb, blit_rect_init(0, y, 160, 1));
        }
        /* Mode-7 perspective ground below horizon */
        blit_mode7_draw(&blit_fb, &world, 1.2f, yaw, blit_vec2_init(cam_x, cam_y), alt * 0.4f, alt * 12.0f,
                        blit_rect_init(0, 46, 160, 63));
        ex_draw_footer("DPAD:STEER/ALT  A/B:SPD  X/Y:MODE");
    }

    ex_draw_header("02 TILEMAPS", names[mode], mode, 2);
}

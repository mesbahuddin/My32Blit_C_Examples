#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "assets.h"

// Scenery Rects (in tiles)
#define SCENERY_BIG_SKULL (blit_rect_t){11, 3, 4, 3}
#define SCENERY_TUSK     (blit_rect_t){10, 3, 1, 3}
#define SCENERY_BIG_TUSK (blit_rect_t){10, 6, 2, 3}
#define SCENERY_BIG_BONE (blit_rect_t){12, 6, 3, 2}
#define SCENERY_CLAWS    (blit_rect_t){6, 5, 3, 2}
#define SCENERY_BIG_ROCK (blit_rect_t){3, 5, 3, 3}

#define SHOT_BIG_RED    (blit_rect_t){6, 0, 2, 1}
#define SHOT_LONG_RED   (blit_rect_t){6, 0, 4, 1}
#define SHOT_BIG_PINK   (blit_rect_t){10, 0, 2, 1}

// Palette
static const blit_pen_t desert_palette[] = {
    {0, 0, 0, 0}, {98, 26, 142, 255}, {174, 57, 172, 255}, {238, 141, 255, 255},
    {245, 6, 189, 255}, {171, 21, 91, 255}, {235, 42, 103, 255}, {255, 225, 244, 255},
    {244, 239, 152, 255}, {247, 136, 86, 255}, {179, 73, 91, 255}, {56, 18, 50, 255},
    {229, 42, 50, 255}, {19, 46, 62, 255}, {116, 241, 235, 255}, {32, 67, 74, 255},
    {181, 82, 68, 255}, {159, 103, 74, 255}, {125, 87, 61, 255}, {149, 106, 64, 255},
    {187, 141, 81, 255}, {227, 171, 98, 255}, {227, 212, 98, 255}, {186, 187, 90, 255},
    {110, 112, 63, 255}, {190, 193, 129, 255}, {211, 215, 178, 255}, {239, 220, 194, 255},
    {238, 191, 129, 255}, {105, 75, 35, 255}, {126, 90, 43, 255}, {147, 106, 52, 255}
};

// Ship data structures
typedef struct {
    uint8_t o_x, o_y;
    uint8_t w;
    uint8_t rows;
    uint8_t masks[8];
} ship_data_t;

static const ship_data_t BG_SHIP_1 = { 12 * 8, 5 * 8, 4, 3, { 0b00100000, 0b01110000, 0b11110000 } };
static const ship_data_t BG_SHIP_2 = { 9 * 8, 4 * 8, 5, 3, { 0b11111000, 0b11111000, 0b01110000 } };
static const ship_data_t HOG_SHIP   = { 10 * 8, 0, 6, 4, { 0b11111100, 0b11111100, 0b11111100, 0b11111100 } };

// Globals
static blit_surface_t sprites_ships_surface;
static blit_surface_t sprites_background_surface;
static blit_pen_t background_ram_palette[256];

static blit_tween_t tween_bob;
static blit_tween_t tween_dusk_dawn;
static blit_tween_t tween_parallax;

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

#ifndef MIN
#define MIN(a,b) (((a)<(b))?(a):(b))
#endif

void blit_surface_sprite_rect(blit_surface_t *dest, blit_rect_t sprite_r, blit_point_t position, uint8_t transform) {
    if(!dest->sprites) return;
    blit_rect_t src_r = {sprite_r.x * 8, sprite_r.y * 8, sprite_r.w * 8, sprite_r.h * 8};
    blit_surface_blit(dest, dest->sprites, src_r, position, transform);
}

void blit_surface_sprite_rect_scaled(blit_surface_t *dest, blit_rect_t sprite_r, blit_point_t position, float scale, uint8_t transform) {
    if(!dest->sprites) return;
    blit_rect_t src_r = {sprite_r.x * 8, sprite_r.y * 8, sprite_r.w * 8, sprite_r.h * 8};
    blit_rect_t dst_r = {position.x, position.y, (int32_t)(src_r.w * scale), (int32_t)(src_r.h * scale)};
    blit_surface_stretch_blit(dest, dest->sprites, src_r, dst_r, transform);
}

void draw_tilebased_sprite(blit_surface_t *ss, blit_point_t origin, const ship_data_t *ship, bool hflip) {
    uint8_t o_x = ship->o_x;
    uint8_t o_y = ship->o_y;
    uint8_t w = ship->w;

    for (int i = 0; i < ship->rows; i++) {
        uint8_t mask = ship->masks[i];
        int offset_y = i * 8;
        int src_y = o_y + offset_y;
        for (int j = 0; j < w; j++) {
            int jj = hflip ? (w - 1 - j) : j;
            if (mask & (0b10000000 >> jj)) {
                int src_x = o_x + (jj * 8);
                blit_surface_blit(&blit_fb, ss, (blit_rect_t){src_x, src_y, 8, 8}, (blit_point_t){origin.x + (j * 8), origin.y + offset_y}, hflip ? BLIT_TRANSFORM_HORIZONTAL : 0);
            }
        }
    }
}

void init(uint32_t unused) {
    (void)unused;
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);

    blit_surface_load(&sprites_ships_surface, sprites_ships);
    blit_surface_load(&sprites_background_surface, sprites_background);
    
    // Copy palette to RAM
    memcpy(background_ram_palette, sprites_background_surface.palette, 256 * sizeof(blit_pen_t));
    sprites_background_surface.palette = background_ram_palette;
    
    // Set desert palette
    for (int x = 0; x < 32; x++) {
        sprites_background_surface.palette[x] = desert_palette[x];
    }

    blit_tween_init(&tween_bob, blit_tween_sine, 0.0f, 1.0f, 2500, -1);
    blit_tween_start(&tween_bob);

    blit_tween_init(&tween_dusk_dawn, blit_tween_sine, 0.0f, 1.0f, 500, 1);
    blit_tween_start(&tween_dusk_dawn);

    blit_tween_init(&tween_parallax, blit_tween_linear, 0.0f, 1.0f, 10000, -1);
    blit_tween_start(&tween_parallax);
}

void render(uint32_t time) {
    uint32_t ms_start = blit_now();

    blit_fb.pen = sprites_background_surface.palette[21];
    blit_surface_clear(&blit_fb);
    blit_fb.sprites = &sprites_background_surface;

    for (int x = 0; x < 40; x++) {
        blit_surface_sprite_rect(&blit_fb, (blit_rect_t){15, 3, 1, 5}, (blit_point_t){x * 8, 0}, 0);
        blit_surface_sprite_rect(&blit_fb, (blit_rect_t){0, 1, 1, 8}, (blit_point_t){x * 8, blit_fb.bounds.h - 64}, 0);
    }

    blit_pen_t t = sprites_background_surface.palette[29];
    sprites_background_surface.palette[29] = sprites_background_surface.palette[20];

    // Far mountains (scaled)
    int parallax_x = (int)(tween_parallax.value * 60.0f);
    blit_surface_sprite_rect_scaled(&blit_fb, (blit_rect_t){1, 2, 15, 1}, (blit_point_t){parallax_x, blit_fb.bounds.h - 80}, 2.0f, 0);
    blit_surface_sprite_rect_scaled(&blit_fb, (blit_rect_t){5, 1, 2, 1}, (blit_point_t){parallax_x + (8 * 4 * 2), blit_fb.bounds.h - 96}, 2.0f, 0);
    blit_surface_sprite_rect_scaled(&blit_fb, (blit_rect_t){12, 1, 3, 1}, (blit_point_t){parallax_x + (8 * 11 * 2), blit_fb.bounds.h - 96}, 2.0f, 0);

    // Reflections
    blit_pen_t p19 = sprites_background_surface.palette[19];
    sprites_background_surface.palette[29] = (blit_pen_t){p19.r, p19.g, p19.b, 100};
    blit_surface_sprite_rect_scaled(&blit_fb, (blit_rect_t){1, 2, 15, 1}, (blit_point_t){parallax_x, blit_fb.bounds.h - 64}, 2.0f, BLIT_TRANSFORM_VERTICAL);
    blit_surface_sprite_rect_scaled(&blit_fb, (blit_rect_t){5, 1, 2, 1}, (blit_point_t){parallax_x + (8 * 4 * 2), blit_fb.bounds.h - 48}, 2.0f, BLIT_TRANSFORM_VERTICAL);
    blit_surface_sprite_rect_scaled(&blit_fb, (blit_rect_t){12, 1, 3, 1}, (blit_point_t){parallax_x + (8 * 11 * 2), blit_fb.bounds.h - 48}, 2.0f, BLIT_TRANSFORM_VERTICAL);
    sprites_background_surface.palette[29] = t;

    blit_surface_sprite_rect(&blit_fb, (blit_rect_t){2, 0, 2, 1}, (blit_point_t){0, blit_fb.bounds.h - 72}, 0);
    blit_surface_sprite_rect(&blit_fb, (blit_rect_t){1, 2, 3, 1}, (blit_point_t){60, blit_fb.bounds.h - 72}, 0);
    blit_surface_sprite_rect(&blit_fb, (blit_rect_t){2, 1, 2, 1}, (blit_point_t){120, blit_fb.bounds.h - 72}, 0);

    sprites_background_surface.palette[29] = sprites_background_surface.palette[18];
    blit_surface_sprite_rect(&blit_fb, (blit_rect_t){2, 0, 2, 1}, (blit_point_t){0, blit_fb.bounds.h - 64}, BLIT_TRANSFORM_VERTICAL);
    blit_surface_sprite_rect(&blit_fb, (blit_rect_t){1, 2, 3, 1}, (blit_point_t){60, blit_fb.bounds.h - 64}, BLIT_TRANSFORM_VERTICAL);
    blit_surface_sprite_rect(&blit_fb, (blit_rect_t){2, 1, 2, 1}, (blit_point_t){120, blit_fb.bounds.h - 64}, BLIT_TRANSFORM_VERTICAL);
    sprites_background_surface.palette[29] = t;

    blit_surface_sprite_rect(&blit_fb, SCENERY_BIG_SKULL, (blit_point_t){0, blit_fb.bounds.h - 52}, 0);
    blit_surface_sprite_rect(&blit_fb, SCENERY_CLAWS, (blit_point_t){30, blit_fb.bounds.h - 48}, 0);
    blit_surface_sprite_rect(&blit_fb, SCENERY_BIG_TUSK, (blit_point_t){70, blit_fb.bounds.h - 32}, 0);
    blit_surface_sprite_rect(&blit_fb, SCENERY_BIG_BONE, (blit_point_t){120, blit_fb.bounds.h - 64}, 0);
    blit_surface_sprite_rect(&blit_fb, SCENERY_BIG_ROCK, (blit_point_t){230, blit_fb.bounds.h - 32}, 0);

    blit_surface_sprite_rect(&blit_fb, SHOT_BIG_RED, (blit_point_t){30, 60}, 0);

    // Chessboard
    for (int x = 0; x < 128 / 8; x++) {
        for (int y = 0; y < 128 / 8; y++) {
            blit_fb.pen = ((y + x) & 1) ? (blit_pen_t){0, 0, 0, 64} : (blit_pen_t){255, 255, 255, 64};
            blit_surface_fill_rect(&blit_fb, (blit_rect_t){x * 8, y * 8, 8, 8});
        }
    }

    // Ships spritesheet
    blit_surface_blit(&blit_fb, &sprites_ships_surface, (blit_rect_t){0, 0, 128, 128}, (blit_point_t){0, 0}, 0);

    float bob = tween_bob.value;
    draw_tilebased_sprite(&sprites_ships_surface, (blit_point_t){170, (int)(120 + 5.0f * bob)}, &BG_SHIP_1, false);
    draw_tilebased_sprite(&sprites_ships_surface, (blit_point_t){120, (int)(120 + 10.0f * bob)}, &BG_SHIP_2, false);
    draw_tilebased_sprite(&sprites_ships_surface, (blit_point_t){200, (int)(160 + 10.0f * bob)}, &HOG_SHIP, false);
    draw_tilebased_sprite(&sprites_ships_surface, (blit_point_t){60, (int)(160 + 10.0f * bob)}, &HOG_SHIP, true);

    blit_fb.alpha = 200;
    for (int x = 0; x < 10; x++) {
        for (int y = 0; y < 10; y++) {
            draw_tilebased_sprite(&sprites_ships_surface, (blit_point_t){x * 32, y * 24 + (int)(5.0f * bob)}, &BG_SHIP_1, (x + y) & 1);
        }
    }
    blit_fb.alpha = 255;

    uint32_t ms_end = blit_now();
    char buf[32];
    snprintf(buf, sizeof(buf), "%lu", ms_end - ms_start);
    blit_fb.pen = (blit_pen_t){255, 100, 100, 255};
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, (blit_point_t){5, 230}, true, BLIT_ALIGN_LEFT);
}

int update(uint32_t time) {
    (void)time;
    if (blit_input.buttons.state & BLIT_BUTTON_A && blit_tween_is_finished(&tween_dusk_dawn)) {
        blit_tween_start(&tween_dusk_dawn);
    }

    float s = 1.0f - tween_dusk_dawn.value;
    float c = tween_dusk_dawn.value;

    for (int x = 0; x < 32; x++) {
        // Original palette data is in the packed binary (mapped in FLASH)
        // Offset 20 is after Header(6)+Type(2)+Size(4)+W(2)+H(2)+Fmt(1)+PalCnt(1)+Skip(2?)
        // Let's re-verify SPRITE format.
        // Payload starts at data + 12.
        // W(2), H(2), Fmt(1), PalCnt(1) -> Palette starts at payload + 6
        // So palette starts at data + 18.
        const uint8_t *orig_pal_data = sprites_background + 18;
        blit_pen_t original = {
            orig_pal_data[x * 4 + 0],
            orig_pal_data[x * 4 + 1],
            orig_pal_data[x * 4 + 2],
            orig_pal_data[x * 4 + 3]
        };

        blit_pen_t d = desert_palette[x];

        background_ram_palette[x] = (blit_pen_t){
            (uint8_t)MIN(255, (int)((d.r * s) + (original.r * c))),
            (uint8_t)MIN(255, (int)((d.g * s) + (original.g * c))),
            (uint8_t)MIN(255, (int)((d.b * s) + (original.b * c))),
            original.a
        };
    }
    
    return 0;
}

/* 01_graphics_lab: Primitives, Clipping, Sprites, 3x3 Matrix, Palette Cycle/Swap & Fonts. */
#include "engine/engine.h"
#include "engine/types/mat3.h"
#include "graphics/font.h"
#include "example_ui.h"
#include <math.h>
#include <string.h>

static int mode = 0;
static bool cycle_on = true;
static int pal_theme = 0;
static int box_w = 130;

/* 32x16 8-bit indexed procedural spritesheet (4 sprites of 8x8 + 16x16 gem) */
static uint8_t spr_pixels[32 * 16];
static blit_pen_t spr_pal[16];
static blit_surface_t spr_sheet;

/* 64x48 8-bit indexed procedural plasma/torch surface for palette cycling & swapping */
static uint8_t pal_pixels[64 * 48];
static blit_pen_t pal_colors[16];
static blit_surface_t pal_surf;

static const blit_pen_t theme_palettes[3][4] = {
    {{20, 8, 28, 255}, {180, 32, 24, 255}, {250, 140, 20, 255}, {255, 246, 170, 255}},
    {{8, 20, 44, 255}, {18, 92, 168, 255}, {44, 200, 224, 255}, {210, 252, 255, 255}},
    {{18, 10, 38, 255}, {132, 32, 210, 255}, {244, 64, 152, 255}, {120, 255, 210, 255}},
};

static void build_pal_theme(int t, int shift) {
    pal_colors[0] = blit_pen_rgba(0, 0, 0, 0);
    for (int i = 1; i < 16; ++i) {
        int idx = (i - 1 + shift) % 15;
        int seg = idx / 5;
        float f = (float)(idx % 5) / 5.0f;
        blit_pen_t a = theme_palettes[t][seg];
        blit_pen_t b = theme_palettes[t][seg + 1];
        pal_colors[i] = blit_pen_rgb(
            (uint8_t)(a.r + (b.r - a.r) * f),
            (uint8_t)(a.g + (b.g - a.g) * f),
            (uint8_t)(a.b + (b.b - a.b) * f));
    }
}

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);

    /* Procedural 8x8 sprite tiles in a 32x16 indexed sheet */
    spr_pal[0] = blit_pen_rgba(0, 0, 0, 0);
    spr_pal[1] = blit_pen_rgb(240, 248, 255);
    spr_pal[2] = blit_pen_rgb(56, 198, 255);
    spr_pal[3] = blit_pen_rgb(255, 210, 64);
    spr_pal[4] = blit_pen_rgb(236, 72, 92);
    spr_pal[5] = blit_pen_rgb(40, 56, 76);

    memset(spr_pixels, 0, sizeof(spr_pixels));
    /* Tile 0 (0..7,0..7): Directional arrow/ship sprite to showcase HFLIP/VFLIP/R90 */
    static const char *ship[8] = {
        "...22...",
        "..2112..",
        ".212212.",
        "22211222",
        "25222252",
        "25533552",
        ".4.33.4.",
        "4..44..4",
    };
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x)
            if (ship[y][x] != '.')
                spr_pixels[y * 32 + x] = (uint8_t)(ship[y][x] - '0');

    blit_surface_init(&spr_sheet, spr_pixels, BLIT_FORMAT_P, blit_size_init(32, 16));
    spr_sheet.palette = spr_pal;
    spr_sheet.transparent_index = 0;

    /* Procedural radial wave pattern for palette cycle / swap demo */
    for (int y = 0; y < 48; ++y) {
        for (int x = 0; x < 64; ++x) {
            float dx = (float)(x - 32), dy = (float)(y - 24);
            float d = sqrtf(dx * dx + dy * dy);
            int v = (int)(d * 0.9f + sinf(x * 0.25f) * 2.0f + cosf(y * 0.25f) * 2.0f);
            pal_pixels[y * 64 + x] = (uint8_t)(1 + (v & 15) % 15);
        }
    }
    blit_surface_init(&pal_surf, pal_pixels, BLIT_FORMAT_P, blit_size_init(64, 48));
    pal_surf.palette = pal_colors;
    build_pal_theme(0, 0);
}

int update(uint32_t time) {
    mode = ex_step_mode(mode, 4);
    if (mode == 2) {
        if (blit_buttons_pressed(BLIT_BUTTON_A)) cycle_on = !cycle_on;
        if (blit_buttons_pressed(BLIT_BUTTON_B)) pal_theme = (pal_theme + 1) % 3;
        build_pal_theme(pal_theme, cycle_on ? (int)((time / 70) % 15) : 0);
    } else if (mode == 3) {
        if (ex_held(BLIT_BUTTON_DPAD_LEFT) && box_w > 64) box_w -= 2;
        if (ex_held(BLIT_BUTTON_DPAD_RIGHT) && box_w < 150) box_w += 2;
    }
    return 0;
}

void render(uint32_t time) {
    static const char *names[4] = {"Primitives", "Sprites+Mat3", "Palettes", "Fonts"};
    float t = (float)time * 0.002f;

    blit_fb.pen = blit_pen_rgb(18, 24, 36);
    blit_surface_clear(&blit_fb);

    if (mode == 0) {
        /* Primitives, translucent alpha blend & animated clipping rect */
        blit_fb.pen = blit_pen_rgba(56, 189, 248, 180);
        blit_surface_circle(&blit_fb, blit_point_init(52, 62), 26);
        blit_fb.pen = blit_pen_rgba(244, 63, 94, 170);
        blit_surface_circle(&blit_fb, blit_point_init(74, 68), 24);
        blit_fb.pen = blit_pen_rgba(250, 204, 21, 170);
        blit_surface_triangle(&blit_fb, blit_point_init(118, 30), blit_point_init(148, 86), blit_point_init(92, 86));

        /* Clipped animated grid window */
        blit_rect_t clip = blit_rect_init(12 + (int)(sinf(t) * 8), 24, 54, 40);
        blit_fb.pen = blit_pen_rgb(255, 255, 255);
        ex_draw_rect(clip);
        blit_fb.clip = clip;
        blit_fb.pen = blit_pen_rgb(74, 222, 128);
        for (int i = -20; i < 160; i += 8)
            blit_surface_line(&blit_fb, blit_point_init(i, 20), blit_point_init(i + 40, 80));
        blit_fb.clip = blit_rect_init(0, 0, blit_fb.bounds.w, blit_fb.bounds.h);
        ex_draw_footer("X/Y: MODE  ALPHA + CLIPPING");
    } else if (mode == 1) {
        /* Sprite transforms + 3x3 Matrix rotating quad */
        static const uint8_t xforms[4] = {0, BLIT_TRANSFORM_R90, BLIT_TRANSFORM_R180, BLIT_TRANSFORM_R270};
        static const char *xlbl[4] = {"NORM", "R90", "R180", "R270"};
        for (int i = 0; i < 4; ++i) {
            int x = 14 + i * 36;
            blit_surface_stretch_blit(&blit_fb, &spr_sheet, blit_rect_init(0, 0, 8, 8),
                                      blit_rect_init(x, 22, 24, 24), xforms[i]);
            blit_fb.pen = blit_pen_rgb(190, 210, 230);
            blit_surface_text(&blit_fb, xlbl[i], &blit_minimal_font, blit_point_init(x + 12, 50), true, BLIT_ALIGN_CENTER_H);
        }
        /* 3x3 Matrix transformed rotating quad */
        blit_mat3_t m = blit_mat3_translation(blit_vec2_init(80.0f, 84.0f));
        blit_mat3_t rot = blit_mat3_rotation(t * 1.4f);
        blit_mat3_mul(&m, &rot);
        float sc = 1.0f + 0.25f * sinf(t * 2.0f);
        blit_mat3_t sm = blit_mat3_scale(blit_vec2_init(sc, sc));
        blit_mat3_mul(&m, &sm);
        blit_vec2_t pts[4] = {{-16, -12}, {16, -12}, {16, 12}, {-16, 12}};
        blit_point_t out[4];
        for (int i = 0; i < 4; ++i) {
            blit_vec2_t v = pts[i];
            blit_vec2_transform(&v, &m);
            out[i] = blit_point_init((int)v.x, (int)v.y);
        }
        blit_fb.pen = blit_pen_rgb(56, 224, 255);
        for (int i = 0; i < 4; ++i)
            blit_surface_line(&blit_fb, out[i], out[(i + 1) & 3]);
        ex_draw_footer("X/Y: MODE  SPRITES + MAT3");
    } else if (mode == 2) {
        /* Dynamic palette cycling & theme swapping */
        blit_surface_stretch_blit(&blit_fb, &pal_surf, blit_rect_init(0, 0, 64, 48),
                                  blit_rect_init(16, 18, 128, 74), 0);
        for (int i = 1; i < 16; ++i) {
            blit_fb.pen = pal_colors[i];
            blit_surface_fill_rect(&blit_fb, blit_rect_init(16 + (i - 1) * 8, 95, 7, 8));
        }
        ex_draw_footer("A:CYCLE  B:SWAP PAL  X/Y:MODE");
    } else {
        /* Fonts & alignment inside resizable bounding box */
        int bx = (blit_fb.bounds.w - box_w) / 2;
        blit_fb.pen = blit_pen_rgb(60, 82, 112);
        ex_draw_rect(blit_rect_init(bx, 18, box_w, 84));
        blit_fb.pen = blit_pen_rgb(255, 255, 255);
        blit_surface_text(&blit_fb, "Minimal Left", &blit_minimal_font, blit_point_init(bx + 4, 22), true, BLIT_ALIGN_TOP_LEFT);
        blit_fb.pen = blit_pen_rgb(255, 213, 79);
        blit_surface_text(&blit_fb, "Outline Center", &blit_outline_font, blit_point_init(bx + box_w / 2, 40), true, BLIT_ALIGN_CENTER_H);
        blit_fb.pen = blit_pen_rgb(74, 222, 128);
        blit_surface_text(&blit_fb, "Fat Font", &blit_fat_font, blit_point_init(bx + box_w - 4, 62), true, BLIT_ALIGN_TOP_RIGHT);
        blit_fb.pen = blit_pen_rgb(160, 210, 255);
        blit_surface_text_rect(&blit_fb, "Word wrap demo inside dynamic rect!", &blit_minimal_font,
                               blit_rect_init(bx + 4, 82, box_w - 8, 20), true, BLIT_ALIGN_CENTER_H);
        ex_draw_footer("L/R:BOX WIDTH  X/Y:MODE");
    }

    ex_draw_header("01 GRAPHICS", names[mode], mode, 4);
}

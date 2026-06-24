#include "engine/engine.h"
#include "assets.h"
#include <stdio.h>

static blit_surface_t spritesheet;

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
    blit_surface_load(&spritesheet, asset_dingbads);
    blit_fb.sprites = &spritesheet;
}

int update(uint32_t time) {
    (void)time;
    return 0;
}

void render(uint32_t time) {
    (void)time;
    blit_fb.pen = (blit_pen_t){20, 30, 40, 255};
    blit_surface_clear(&blit_fb);

    // Title bar
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 0, 320, 14));
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_text(&blit_fb, "Sprite demo", &blit_minimal_font, blit_point_init(5, 4), true, BLIT_ALIGN_LEFT);

    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text(&blit_fb, "Apple", &blit_minimal_font, blit_point_init(5, 20), true, BLIT_ALIGN_LEFT);
    blit_surface_text(&blit_fb, "Skull", &blit_minimal_font, blit_point_init(5, 40), true, BLIT_ALIGN_LEFT);
    blit_surface_text(&blit_fb, "Flowers", &blit_minimal_font, blit_point_init(5, 60), true, BLIT_ALIGN_LEFT);
    blit_surface_text(&blit_fb, "Rotate", &blit_minimal_font, blit_point_init(5, 80), true, BLIT_ALIGN_LEFT);
    blit_surface_text(&blit_fb, "Flip", &blit_minimal_font, blit_point_init(5, 100), true, BLIT_ALIGN_LEFT);

    blit_surface_text(&blit_fb, "Big\n(Blit)", &blit_minimal_font, blit_point_init(85, 20), true, BLIT_ALIGN_LEFT);
    blit_surface_text(&blit_fb, "Big\n(Sprite)", &blit_minimal_font, blit_point_init(85, 40), true, BLIT_ALIGN_LEFT);

    uint32_t ms_start = blit_now();

    // 1. Apple
    blit_surface_sprite(&blit_fb, 1, blit_point_init(50, 20), BLIT_TRANSFORM_NONE);

    // 2. Skull (Index 41: 9, 2)
    // 9 + 2 * 16 = 41
    blit_surface_sprite(&blit_fb, 41, blit_point_init(50, 40), BLIT_TRANSFORM_NONE);

    // 3. Flowers (Index 181: 5, 11)
    // 5 + 11 * 16 = 181
    blit_surface_sprite(&blit_fb, 181, blit_point_init(50, 60), BLIT_TRANSFORM_NONE);
    blit_surface_sprite(&blit_fb, 182, blit_point_init(58, 60), BLIT_TRANSFORM_NONE);
    blit_surface_sprite(&blit_fb, 183, blit_point_init(66, 60), BLIT_TRANSFORM_NONE);

    // 4. Rotate Heart (Index 64: 0, 4)
    blit_fb.pen = (blit_pen_t){40, 60, 80, 255};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(50, 80, 8, 8));
    blit_surface_sprite(&blit_fb, 64, blit_point_init(50, 80), BLIT_TRANSFORM_R90);
    
    blit_surface_fill_rect(&blit_fb, blit_rect_init(60, 80, 8, 8));
    blit_surface_sprite(&blit_fb, 64, blit_point_init(60, 80), BLIT_TRANSFORM_R180);
    
    blit_surface_fill_rect(&blit_fb, blit_rect_init(70, 80, 8, 8));
    blit_surface_sprite(&blit_fb, 64, blit_point_init(70, 80), BLIT_TRANSFORM_R270);

    // 5. Flip Heart
    blit_surface_fill_rect(&blit_fb, blit_rect_init(50, 100, 8, 8));
    blit_surface_sprite(&blit_fb, 64, blit_point_init(50, 100), BLIT_TRANSFORM_HORIZONTAL);
    
    blit_surface_fill_rect(&blit_fb, blit_rect_init(60, 100, 8, 8));
    blit_surface_sprite(&blit_fb, 64, blit_point_init(60, 100), BLIT_TRANSFORM_VERTICAL);

    // 6. Stretched Cherry (Index 0)
    blit_surface_stretch_blit(&blit_fb, &spritesheet, blit_rect_init(0, 0, 8, 8), blit_rect_init(130, 16, 16, 16), BLIT_TRANSFORM_NONE);

    // 7. Stretched Index 0 via sprite (Scale 2.0)
    // Note: our C engine blit_surface_sprite doesn't support scale yet.
    // We'll use stretch_blit instead for parity.
    blit_surface_stretch_blit(&blit_fb, &spritesheet, blit_rect_init(0, 0, 8, 8), blit_rect_init(130, 40, 16, 16), BLIT_TRANSFORM_NONE);

    uint32_t ms_end = blit_now();

    // FPS Meter
    blit_fb.pen = (blit_pen_t){0, 0, 0, 200};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(1, 230, 12, 9));
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    char buf[16];
    snprintf(buf, sizeof(buf), "%lu", ms_end - ms_start);
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(3, 231), true, BLIT_ALIGN_LEFT);
}

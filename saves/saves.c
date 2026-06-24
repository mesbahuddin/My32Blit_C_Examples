#include "engine/engine.h"
#include <string.h>
#include <stdio.h>

typedef struct {
  char name[10];
  int32_t score;
} game_save_t;

static game_save_t save_data;

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);

    if (blit_load_data(&save_data, sizeof(save_data), -1)) {
        // Loaded
    } else {
        strncpy(save_data.name, "My Name", 10);
        save_data.score = 0;
    }
}

int update(uint32_t time) {
    (void)time;
    if (blit_input.buttons.state & BLIT_BUTTON_A) {
        save_data.score++;
    }

    if (blit_input.buttons.released & BLIT_BUTTON_A) {
        blit_save_data(&save_data, sizeof(save_data), -1);
    }
    return 0;
}

void render(uint32_t time) {
    (void)time;
    blit_fb.pen = (blit_pen_t){20, 30, 40, 255};
    blit_surface_clear(&blit_fb);

    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 0, 320, 14));

    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_text(&blit_fb, "Saves", &blit_minimal_font, blit_point_init(5, 4), true, BLIT_ALIGN_LEFT);

    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    char buf[128];
    snprintf(buf, sizeof(buf), "Hello %s\n\nHold A to win!\n\nCurrent score: %d", save_data.name, (int)save_data.score);
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(160, 120), true, BLIT_ALIGN_CENTER_CENTER);
}

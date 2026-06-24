#include "engine/engine.h"
#include <stdio.h>

static uint32_t count = 0;
static blit_timer_t timer_count;

void timer_count_update(blit_timer_t *t){
    count++;
    if(count == 10) {
        blit_timer_stop(t);
    }
}

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
    blit_timer_init(&timer_count, timer_count_update, 1000, -1);
    blit_timer_start(&timer_count);
}

int update(uint32_t time) {
    (void)time;
    if ((blit_input.buttons.state & BLIT_BUTTON_A) && blit_timer_is_stopped(&timer_count)) {
        count = 0;
        blit_timer_start(&timer_count);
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
    blit_surface_text(&blit_fb, "Timer Test", &blit_minimal_font, blit_point_init(5, 4), true, BLIT_ALIGN_LEFT);

    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    char buf[32];
    snprintf(buf, sizeof(buf), "Count: %lu", count);
    blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(120, 100), true, BLIT_ALIGN_LEFT);

    if(blit_timer_is_running(&timer_count)) {
        blit_surface_text(&blit_fb, "Timer running...", &blit_minimal_font, blit_point_init(120, 110), true, BLIT_ALIGN_LEFT);
    } else {
        blit_surface_text(&blit_fb, "Timer stopped!", &blit_minimal_font, blit_point_init(120, 110), true, BLIT_ALIGN_LEFT);
        blit_surface_text(&blit_fb, "Press A to restart.", &blit_minimal_font, blit_point_init(120, 120), true, BLIT_ALIGN_LEFT);
    }
}

/* Minimal shared HUD & mode-switcher helpers for the 8 consolidated 32Blit C Examples. */
#ifndef EXAMPLE_UI_H
#define EXAMPLE_UI_H

#include "engine/engine.h"
#include "graphics/font.h"
#include "graphics/primitive.h"
#include "graphics/text.h"
#include <stdio.h>

static inline bool ex_held(uint32_t b) {
    return (blit_input.buttons.state & b) != 0;
}
static inline blit_pen_t blit_pen_rgb(uint8_t r, uint8_t g, uint8_t b) {
    return (blit_pen_t){r, g, b, 255};
}
static inline blit_pen_t blit_pen_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return (blit_pen_t){r, g, b, a};
}
static inline void ex_draw_rect(blit_rect_t r) {
    blit_surface_fill_rect(&blit_fb, blit_rect_init(r.x, r.y, r.w, 1));
    blit_surface_fill_rect(&blit_fb, blit_rect_init(r.x, r.y + r.h - 1, r.w, 1));
    blit_surface_fill_rect(&blit_fb, blit_rect_init(r.x, r.y, 1, r.h));
    blit_surface_fill_rect(&blit_fb, blit_rect_init(r.x + r.w - 1, r.y, 1, r.h));
}

static inline void ex_draw_header(const char *title, const char *mode_name, int idx, int count) {
    int w = blit_fb.bounds.w;
    blit_fb.pen = blit_pen_rgba(14, 20, 31, 220);
    blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 0, w, 13));
    blit_fb.pen = blit_pen_rgb(255, 213, 79);
    blit_surface_text(&blit_fb, title, &blit_minimal_font, blit_point_init(3, 3), true, BLIT_ALIGN_TOP_LEFT);
    if (mode_name && count > 1) {
        char buf[48];
        snprintf(buf, sizeof(buf), "%s (%d/%d)", mode_name, idx + 1, count);
        blit_fb.pen = blit_pen_rgb(220, 236, 250);
        blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(w - 3, 3), true, BLIT_ALIGN_TOP_RIGHT);
    }
}

static inline void ex_draw_footer(const char *hint) {
    int w = blit_fb.bounds.w;
    int h = blit_fb.bounds.h;
    blit_fb.pen = blit_pen_rgba(14, 20, 31, 220);
    blit_surface_fill_rect(&blit_fb, blit_rect_init(0, h - 11, w, 11));
    blit_fb.pen = blit_pen_rgb(200, 214, 228);
    blit_surface_text(&blit_fb, hint, &blit_minimal_font, blit_point_init(w / 2, h - 9), true, BLIT_ALIGN_CENTER_H);
}

static inline int ex_step_mode(int mode, int count) {
    if (blit_buttons_pressed(BLIT_BUTTON_Y)) {
        return (mode + 1) % count;
    }
    if (blit_buttons_pressed(BLIT_BUTTON_X)) {
        return (mode + count - 1) % count;
    }
    return mode;
}

#endif

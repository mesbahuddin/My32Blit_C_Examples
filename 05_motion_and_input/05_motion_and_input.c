/* 05_motion_and_input: Software Timers, Tween Easing Curves, Accelerometer Tilt Sand & Joystick. */
#include "engine/engine.h"
#include "example_ui.h"
#include <stdio.h>

static int mode = 0;

/* Mode 0: Timers */
static blit_timer_t beat_timer;
static uint32_t beat_count = 0;
static int pulse_frames = 0;
static bool timer_on = true;

/* Mode 1: All 5 SDK tween curves */
static blit_tween_t tweens[5];

/* Mode 2: Accelerometer / Joystick Sand */
typedef struct { float x, y, vx, vy; uint8_t col; } grain_t;
static grain_t sand[48];

static void on_beat(blit_timer_t *t) {
    (void)t;
    beat_count++;
    pulse_frames = 10;
}

static void start_all_tweens(void) {
    static const blit_tween_function_t fns[5] = {
        blit_tween_linear, blit_tween_sine, blit_tween_ease_in_quad,
        blit_tween_ease_out_quad, blit_tween_ease_in_out_quad
    };
    for (int i = 0; i < 5; ++i) {
        blit_tween_init(&tweens[i], fns[i], 46.0f, 146.0f, 1600, -1);
        blit_tween_start(&tweens[i]);
    }
}

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    blit_timer_init(&beat_timer, on_beat, 500, -1);
    blit_timer_start(&beat_timer);
    start_all_tweens();

    for (int i = 0; i < 48; ++i) {
        sand[i].x = 30.0f + (float)(i % 12) * 8.0f;
        sand[i].y = 30.0f + (float)(i / 12) * 8.0f;
        sand[i].vx = sand[i].vy = 0.0f;
        sand[i].col = (uint8_t)(i % 4);
    }
}

int update(uint32_t time) {
    mode = ex_step_mode(mode, 3);
    blit_update_timers(time);
    blit_update_tweens(time);

    if (pulse_frames > 0) pulse_frames--;
    blit_input.vibration = 0.0f;

    if (mode == 0) {
        if (blit_buttons_pressed(BLIT_BUTTON_A)) {
            timer_on = !timer_on;
            if (timer_on) blit_timer_start(&beat_timer); else blit_timer_pause(&beat_timer);
        }
        if (ex_held(BLIT_BUTTON_B)) blit_input.vibration = 0.45f;
    } else if (mode == 1) {
        if (blit_buttons_pressed(BLIT_BUTTON_A)) start_all_tweens();
    } else {
        float gx = blit_input.tilt.x * 0.4f + blit_input.joystick.x * 0.25f;
        float gy = blit_input.tilt.y * 0.4f + blit_input.joystick.y * 0.25f + 0.12f;
        if (ex_held(BLIT_BUTTON_DPAD_LEFT))  gx -= 0.25f;
        if (ex_held(BLIT_BUTTON_DPAD_RIGHT)) gx += 0.25f;
        if (ex_held(BLIT_BUTTON_DPAD_UP))    gy -= 0.30f;
        if (ex_held(BLIT_BUTTON_DPAD_DOWN))  gy += 0.25f;
        for (int i = 0; i < 48; ++i) {
            sand[i].vx = (sand[i].vx + gx) * 0.94f;
            sand[i].vy = (sand[i].vy + gy) * 0.94f;
            sand[i].x += sand[i].vx;
            sand[i].y += sand[i].vy;
            if (sand[i].x < 6.0f)   { sand[i].x = 6.0f;   sand[i].vx *= -0.5f; }
            if (sand[i].x > 151.0f) { sand[i].x = 151.0f; sand[i].vx *= -0.5f; }
            if (sand[i].y < 16.0f)  { sand[i].y = 16.0f;  sand[i].vy *= -0.5f; }
            if (sand[i].y > 103.0f) { sand[i].y = 103.0f; sand[i].vy *= -0.5f; }
        }
    }
    return 0;
}

void render(uint32_t time) {
    (void)time;
    static const char *names[3] = {"Timers", "Tweens", "Tilt Sand"};
    blit_fb.pen = blit_pen_rgb(16, 22, 34);
    blit_surface_clear(&blit_fb);

    if (mode == 0) {
        char buf[32];
        snprintf(buf, sizeof(buf), "TICKS: %lu (%s)", (unsigned long)beat_count, timer_on ? "RUN" : "PAUSE");
        blit_fb.pen = blit_pen_rgb(240, 248, 255);
        blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(80, 24), true, BLIT_ALIGN_CENTER_H);
        blit_fb.pen = pulse_frames > 0 ? blit_pen_rgb(74, 222, 128) : blit_pen_rgb(56, 78, 108);
        blit_surface_circle(&blit_fb, blit_point_init(80, 66), pulse_frames > 0 ? 22 : 16);
        ex_draw_footer("A:PAUSE/RUN B:VIBE X/Y:MODE");
    } else if (mode == 1) {
        static const char *tlbl[5] = {"LIN", "SIN", "IN", "OUT", "I/O"};
        for (int i = 0; i < 5; ++i) {
            int y = 22 + i * 17;
            blit_fb.pen = blit_pen_rgb(180, 200, 220);
            blit_surface_text(&blit_fb, tlbl[i], &blit_minimal_font, blit_point_init(6, y), true, BLIT_ALIGN_TOP_LEFT);
            blit_fb.pen = blit_pen_rgb(40, 54, 76);
            blit_surface_fill_rect(&blit_fb, blit_rect_init(44, y + 3, 104, 2));
            blit_fb.pen = blit_pen_rgb(255, 213, 79);
            blit_surface_circle(&blit_fb, blit_point_init((int)tweens[i].value, y + 4), 4);
        }
        ex_draw_footer("A:RESTART TWEENS  X/Y:MODE");
    } else {
        blit_fb.pen = blit_pen_rgb(44, 60, 86);
        ex_draw_rect(blit_rect_init(4, 15, 152, 92));
        for (int i = 0; i < 48; ++i) {
            blit_fb.pen = sand[i].col == 0 ? blit_pen_rgb(255, 213, 79)
                        : sand[i].col == 1 ? blit_pen_rgb(56, 206, 255)
                        : sand[i].col == 2 ? blit_pen_rgb(244, 84, 106)
                                           : blit_pen_rgb(74, 222, 128);
            blit_surface_fill_rect(&blit_fb, blit_rect_init((int)sand[i].x, (int)sand[i].y, 3, 3));
        }
        ex_draw_footer("TILT/JOY/DPAD:GRAVITY X/Y:MODE");
    }

    ex_draw_header("05 MOTION", names[mode], mode, 3);
}

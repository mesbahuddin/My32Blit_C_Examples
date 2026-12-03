/* 06_system_and_storage: Persistent SD Saves, Live Frame/Heap Profiler & Serial Debug. */
#include "engine/engine.h"
#include "engine/diagnostics.h"
#include "example_ui.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t magic;
    uint32_t counter;
    uint32_t last_ms;
} demo_save_t;

static int mode = 0;
static demo_save_t saved = {0x53415631u, 0, 0};
static char save_msg[40] = "READY";
static uint32_t last_render_us = 0;
static uint32_t last_frame_ms = 0;
static uint32_t fps_est = 60;
static uint32_t log_seq = 0;

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    blit_set_save_identity("example_06_sys");
    demo_save_t tmp;
    if (blit_load_data(&tmp, sizeof(tmp), 0) && tmp.magic == 0x53415631u) {
        saved = tmp;
        snprintf(save_msg, sizeof(save_msg), "LOADED #%lu", (unsigned long)saved.counter);
    } else {
        snprintf(save_msg, sizeof(save_msg), "NO SAVE YET");
    }
}

int update(uint32_t time) {
    mode = ex_step_mode(mode, 3);
    if (last_frame_ms && time > last_frame_ms) {
        uint32_t dt = time - last_frame_ms;
        fps_est = dt ? (1000u / dt) : 60u;
    }
    last_frame_ms = time;

    if (mode == 0) {
        if (blit_buttons_pressed(BLIT_BUTTON_A)) {
            saved.magic = 0x53415631u;
            saved.counter++;
            saved.last_ms = time;
            bool ok = blit_save_data(&saved, sizeof(saved), 0);
            snprintf(save_msg, sizeof(save_msg), ok ? "SAVED #%lu" : "SAVE FAILED", (unsigned long)saved.counter);
        } else if (blit_buttons_pressed(BLIT_BUTTON_B)) {
            demo_save_t tmp;
            if (blit_load_data(&tmp, sizeof(tmp), 0) && tmp.magic == 0x53415631u) {
                saved = tmp;
                snprintf(save_msg, sizeof(save_msg), "RELOADED #%lu", (unsigned long)saved.counter);
            } else {
                snprintf(save_msg, sizeof(save_msg), "EMPTY SLOT");
            }
        } else if (blit_buttons_pressed(BLIT_BUTTON_DPAD_UP)) {
            bool ok = blit_remove_save(0);
            saved.counter = 0;
            snprintf(save_msg, sizeof(save_msg), ok ? "SAVE ERASED" : "ERASE FAILED");
        }
    } else if (mode == 2) {
        if (blit_buttons_pressed(BLIT_BUTTON_A)) {
            log_seq++;
            LOG_INFO("SYS", "seq=%lu time=%lu btns=0x%lx",
                     (unsigned long)log_seq, (unsigned long)time, (unsigned long)blit_input.buttons.state);
        }
    }
    return 0;
}

void render(uint32_t time) {
    uint32_t t0 = blit_now();
    static const char *names[3] = {"SD Saves", "Profiler", "Serial/Info"};
    char line[48];

    blit_fb.pen = blit_pen_rgb(16, 22, 34);
    blit_surface_clear(&blit_fb);

    if (mode == 0) {
        blit_fb.pen = blit_pen_rgb(255, 213, 79);
        snprintf(line, sizeof(line), "COUNTER: %lu", (unsigned long)saved.counter);
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(10, 24), true, BLIT_ALIGN_TOP_LEFT);
        blit_fb.pen = blit_pen_rgb(180, 220, 255);
        snprintf(line, sizeof(line), "TIME: %lu MS", (unsigned long)saved.last_ms);
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(10, 40), true, BLIT_ALIGN_TOP_LEFT);
        blit_fb.pen = blit_pen_rgb(74, 222, 128);
        blit_surface_text(&blit_fb, save_msg, &blit_minimal_font, blit_point_init(10, 62), true, BLIT_ALIGN_TOP_LEFT);
        ex_draw_footer("A:SAVE B:LOAD UP:ERASE X/Y:MODE");
    } else if (mode == 1) {
        blit_heap_diagnostics_t heap;
        blit_get_heap_diagnostics(&heap);
        blit_fb.pen = blit_pen_rgb(240, 248, 255);
        snprintf(line, sizeof(line), "FPS: %lu  RENDER: %lu MS", (unsigned long)fps_est, (unsigned long)last_render_us);
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(8, 22), true, BLIT_ALIGN_TOP_LEFT);
        snprintf(line, sizeof(line), "HEAP USED: %lu B", (unsigned long)heap.allocated_bytes);
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(8, 38), true, BLIT_ALIGN_TOP_LEFT);
        snprintf(line, sizeof(line), "HEAP FREE: %lu B", (unsigned long)heap.free_arena_bytes);
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(8, 54), true, BLIT_ALIGN_TOP_LEFT);
        snprintf(line, sizeof(line), "UPTIME: %lu S", (unsigned long)(time / 1000u));
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(8, 70), true, BLIT_ALIGN_TOP_LEFT);
        ex_draw_footer("LIVE TELEMETRY  X/Y:MODE");
    } else {
        blit_fb.pen = blit_pen_rgb(255, 213, 79);
        snprintf(line, sizeof(line), "FB: %dx%d  SAVE ID: 06_SYS", (int)blit_fb.bounds.w, (int)blit_fb.bounds.h);
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(8, 22), true, BLIT_ALIGN_TOP_LEFT);
        blit_fb.pen = blit_pen_rgb(200, 226, 248);
        snprintf(line, sizeof(line), "BTNS: 0x%04lX  LOGS: %lu",
                 (unsigned long)blit_input.buttons.state, (unsigned long)log_seq);
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(8, 42), true, BLIT_ALIGN_TOP_LEFT);
        snprintf(line, sizeof(line), "JOY: %.2f, %.2f", blit_input.joystick.x, blit_input.joystick.y);
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(8, 58), true, BLIT_ALIGN_TOP_LEFT);
        snprintf(line, sizeof(line), "TILT: %.2f, %.2f", blit_input.tilt.x, blit_input.tilt.y);
        blit_surface_text(&blit_fb, line, &blit_minimal_font, blit_point_init(8, 74), true, BLIT_ALIGN_TOP_LEFT);
        ex_draw_footer("A:LOG SERIAL  X/Y:MODE");
    }

    ex_draw_header("06 SYSTEM", names[mode], mode, 3);
    last_render_us = blit_now() - t0;
}

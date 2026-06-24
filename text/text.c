#include <stdio.h>
#include <string.h>
#include <math.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "font_asset.h"

// Globals
static bool variable_width = true;
static blit_text_align_t alignment = BLIT_ALIGN_TOP_LEFT;

// External symbols from linker script
extern uint8_t __fb_start;
extern char _flash_end;

// Forward declarations
void init(uint32_t);
int update(uint32_t time);
void render(uint32_t time);

// Game header for the firmware launcher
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

const char* alignment_to_string(blit_text_align_t align) {
    if (align == BLIT_ALIGN_BOTTOM_LEFT) return "align: bottom_left";
    if (align == BLIT_ALIGN_BOTTOM_RIGHT) return "align: bottom_right";
    if (align == BLIT_ALIGN_TOP_LEFT) return "align: top_left";
    if (align == BLIT_ALIGN_TOP_RIGHT) return "align: top_right";
    if (align == BLIT_ALIGN_CENTER_CENTER) return "align: center_center";
    if (align == BLIT_ALIGN_CENTER_LEFT) return "align: center_left";
    if (align == BLIT_ALIGN_CENTER_RIGHT) return "align: center_right";
    if (align == BLIT_ALIGN_TOP_CENTER) return "align: top_center";
    if (align == BLIT_ALIGN_BOTTOM_CENTER) return "align: bottom_center";
    return "";
}

void init(uint32_t unused) {
    (void)unused;
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
}

void render(uint32_t time) {
    // Reset clip and clear screen
    blit_fb.clip = (blit_rect_t){0, 0, blit_fb.bounds.w, blit_fb.bounds.h};
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_clear(&blit_fb);

    // Header bar
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){0, 0, 320, 14});
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_text(&blit_fb, "Text Rendering", &blit_minimal_font, (blit_point_t){5, 4}, true, BLIT_ALIGN_TOP_LEFT);

    // Alignment demo rectangle
    blit_rect_t text_rect = {20, 20, 120, 80};
    blit_fb.pen = (blit_pen_t){64, 64, 64, 255};
    blit_surface_fill_rect(&blit_fb, text_rect);

    char buf[256];
    strncpy(buf, "This is some aligned text!\nUse the dpad to change the alignment\nand A to toggle variable-width.", sizeof(buf));
    
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text_rect(&blit_fb, buf, &blit_minimal_font, text_rect, variable_width, alignment);

    // Alignment label
    blit_surface_text(&blit_fb, alignment_to_string(alignment), &blit_minimal_font, (blit_point_t){80, 102}, true, BLIT_ALIGN_CENTER_H);

    // Measure text demo
    blit_size_t size = blit_measure_text(buf, &blit_minimal_font, variable_width);
    char size_buf[64];
    snprintf(size_buf, sizeof(size_buf), "bounds: %ldx%ld", size.w, size.h);
    blit_surface_text(&blit_fb, size_buf, &blit_minimal_font, (blit_point_t){80, 110}, true, BLIT_ALIGN_CENTER_H);

    // Clipping demo
    text_rect.x += 160;
    blit_fb.pen = (blit_pen_t){64, 64, 64, 255};
    blit_surface_fill_rect(&blit_fb, text_rect);

    const char* clipped_text = "This text is clipped!\nIt's slightly hard to read since half of it is missing.";
    
    int32_t clip_x = text_rect.x + 30 + (int32_t)(30.0f * cosf(time / 1000.0f));
    blit_fb.clip = (blit_rect_t){clip_x, text_rect.y, 60, 80};
    
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text_rect(&blit_fb, clipped_text, &blit_minimal_font, text_rect, variable_width, BLIT_ALIGN_CENTER_CENTER);
    
    // Reset clip
    blit_fb.clip = (blit_rect_t){0, 0, blit_fb.bounds.w, blit_fb.bounds.h};

    // Custom Font Demo
    text_rect.x -= 160;
    text_rect.y += 120;
    blit_fb.pen = (blit_pen_t){64, 64, 64, 255};
    blit_surface_fill_rect(&blit_fb, text_rect);

    const char* custom_text = "This text uses\nan imported\nTrueType font.";
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    
    // Use the imported custom font
    // The font is named based on 'press_start_font' in assets.yml
    extern const uint8_t press_start_font[];
    blit_font_t custom_font;
    
    custom_font.char_w = press_start_font[5];
    custom_font.char_h = press_start_font[6];
    custom_font.spacing_y = press_start_font[7];
    custom_font.char_w_variable = press_start_font + 8;
    custom_font.data = press_start_font + 8 + press_start_font[4];

    blit_surface_text_rect(&blit_fb, custom_text, &custom_font, text_rect, variable_width, alignment);

    // Alignment around a Point
    blit_point_t text_point = {240, 180};
    blit_fb.pen = (blit_pen_t){64, 64, 64, 255};
    
    blit_surface_line(&blit_fb, (blit_point_t){text_point.x - 20, text_point.y}, (blit_point_t){text_point.x + 20, text_point.y});
    blit_surface_line(&blit_fb, (blit_point_t){text_point.x, text_point.y - 20}, (blit_point_t){text_point.x, text_point.y + 20});

    const char* point_text = "This text is\naligned to a\nPoint instead\nof a Rect.";
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text(&blit_fb, point_text, &blit_minimal_font, text_point, variable_width, alignment);
}

int update(uint32_t time) {
    (void)time;
    if (blit_input.buttons.released & BLIT_BUTTON_A)
        variable_width = !variable_width;

    alignment = BLIT_ALIGN_TOP_LEFT;

    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_DOWN) {
        alignment |= BLIT_ALIGN_BOTTOM;
    } else if (!(blit_input.buttons.state & BLIT_BUTTON_DPAD_UP)) {
        alignment |= BLIT_ALIGN_CENTER_V;
    }

    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_RIGHT) {
        alignment |= BLIT_ALIGN_RIGHT;
    } else if (!(blit_input.buttons.state & BLIT_BUTTON_DPAD_LEFT)) {
        alignment |= BLIT_ALIGN_CENTER_H;
    }

    return 0;
}

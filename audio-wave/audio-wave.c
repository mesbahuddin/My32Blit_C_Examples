#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "assets.h"

// Globals
static uint32_t wav_size = 0;
static uint32_t wav_pos = 0;
static const uint8_t *wav_sample = NULL;

// External symbols
extern uint8_t __fb_start;
extern char _flash_end;

// Forward declarations
void init(uint32_t);
int update(uint32_t time);
void render(uint32_t time);
void buff_callback(blit_audio_channel_t *channel);

// Game header
__attribute__((section(".game_header")))
const blit_game_header_t game_header = {
    .magic = BLIT_GAME_MAGIC,
    .render = render,
    .tick = update,
    .init = (BlitInitFunction)init,
    .end = (uint32_t)&_flash_end,
    .device_id = BLIT_DEVICE_STM32H7_32BLIT,
    .api_version_major = 1, .api_version_minor = 0
};

void buff_callback(blit_audio_channel_t *channel) {
    if (!wav_sample) return;
    for (int x = 0; x < 64; x++) {
        channel->wave_buffer[x] = (wav_pos < wav_size) ? (int16_t)((wav_sample[wav_pos] << 8) - 0x7f00) : 0;
        wav_pos++;
    }
    if (wav_pos >= wav_size) {
        blit_audio_channel_off(channel);
        wav_sample = NULL;
        wav_size = 0;
        wav_pos = 0;
    }
}

void init(uint32_t unused) {
    (void)unused;
    blit_audio_init();
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);
    blit_channels[0].waveforms = BLIT_WAVEFORM_WAVE;
    blit_channels[0].wave_buffer_callback = buff_callback;
}

int update(uint32_t time) {
    (void)time;
    if (blit_input.buttons.pressed & BLIT_BUTTON_A) {
        wav_sample = glass_wav;
        wav_size = glass_wav_length;
        wav_pos = 0;
        blit_audio_channel_trigger_attack(&blit_channels[0]);
    }
    return 0;
}

void render(uint32_t time) {
    (void)time;
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_clear(&blit_fb);

    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){0, 0, 320, 14});
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_text(&blit_fb, "Wave Example", &blit_minimal_font, (blit_point_t){5, 4}, true, BLIT_ALIGN_LEFT);

    blit_fb.pen = (blit_pen_t){64, 64, 64, 255};
    blit_surface_text(&blit_fb, "Press A to break screen.", &blit_minimal_font, (blit_point_t){20, 60}, true, BLIT_ALIGN_LEFT);
}

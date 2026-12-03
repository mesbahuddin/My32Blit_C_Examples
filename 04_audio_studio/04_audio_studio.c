/* 04_audio_studio: Waveforms/ADSR/LPF, Playable Mini Piano, 4-Track Sequencer & PCM Callback. */
#include "engine/engine.h"
#include "example_ui.h"
#include <math.h>
#include <stdio.h>

static int mode = 0;
static int wave_idx = 0;
static int freq_hz = 440;
static bool lpf_on = false;
static int active_key = -1;
static bool seq_playing = true;
static uint32_t last_step_ms = 0;
static int seq_step = 0;

/* Procedural PCM wave_buffer_callback bell state */
static uint32_t bell_phase = 0;
static int32_t bell_env = 0;

static void pcm_bell_cb(blit_audio_channel_t *ch) {
    for (int i = 0; i < 64; ++i) {
        if (bell_env > 0) {
            float p = (float)(bell_phase & 0xFFFFu) * (6.283185f / 65536.0f);
            int32_t s = (int32_t)((sinf(p) + 0.4f * sinf(p * 2.756f)) * (float)bell_env);
            ch->wave_buffer[i] = (int16_t)(s > 30000 ? 30000 : s < -30000 ? -30000 : s);
            bell_phase += 2610; /* ~880 Hz @ 22050 Hz */
            bell_env = (bell_env * 9992) / 10000;
        } else {
            ch->wave_buffer[i] = 0;
        }
    }
}

static const uint8_t wave_types[5] = {
    BLIT_WAVEFORM_TRIANGLE, BLIT_WAVEFORM_SQUARE, BLIT_WAVEFORM_SAW, BLIT_WAVEFORM_SINE, BLIT_WAVEFORM_NOISE
};
static const char *wave_names[5] = {"TRIANGLE", "SQUARE", "SAW", "SINE", "NOISE"};
static const uint16_t scale_hz[8] = {262, 294, 330, 349, 392, 440, 494, 523};
static const char *note_names[8] = {"C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5"};

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    for (int i = 0; i < BLIT_CHANNEL_COUNT; ++i) {
        blit_channels[i].volume = 0;
        blit_channels[i].adsr_phase = BLIT_ADSR_OFF;
    }
    /* Configure channel 7 for PCM wave callback */
    blit_channels[7].waveforms = BLIT_WAVEFORM_WAVE;
    blit_channels[7].volume = 0x9000;
    blit_channels[7].sustain = 0xFFFF;
    blit_channels[7].wave_buffer_callback = pcm_bell_cb;
    blit_audio_channel_trigger_sustain(&blit_channels[7]);
}

static void trigger_synth(int ch, uint8_t wf, uint16_t hz, uint16_t vol, uint16_t dec) {
    blit_audio_channel_t *c = &blit_channels[ch];
    c->waveforms = wf;
    c->frequency = hz;
    c->volume = vol;
    c->attack_ms = 6;
    c->decay_ms = dec;
    c->sustain = 0;
    c->release_ms = 20;
    c->filter_enable = lpf_on;
    c->filter_cutoff_frequency = 1400;
    blit_audio_channel_trigger_attack(c);
}

int update(uint32_t time) {
    int prev = mode;
    mode = ex_step_mode(mode, 3);
    if (mode != prev) {
        for (int i = 0; i < 6; ++i) blit_audio_channel_off(&blit_channels[i]);
    }

    if (mode == 0) {
        if (blit_buttons_pressed(BLIT_BUTTON_DPAD_LEFT))  wave_idx = (wave_idx + 4) % 5;
        if (blit_buttons_pressed(BLIT_BUTTON_DPAD_RIGHT)) wave_idx = (wave_idx + 1) % 5;
        if (ex_held(BLIT_BUTTON_DPAD_UP) && freq_hz < 1760) freq_hz += 10;
        if (ex_held(BLIT_BUTTON_DPAD_DOWN) && freq_hz > 110) freq_hz -= 10;
        if (blit_buttons_pressed(BLIT_BUTTON_B)) lpf_on = !lpf_on;
        if (blit_buttons_pressed(BLIT_BUTTON_A))
            trigger_synth(0, wave_types[wave_idx], (uint16_t)freq_hz, 0xA000, 320);
    } else if (mode == 1) {
        static const uint32_t btns[6] = {
            BLIT_BUTTON_DPAD_LEFT, BLIT_BUTTON_DPAD_DOWN, BLIT_BUTTON_DPAD_UP,
            BLIT_BUTTON_DPAD_RIGHT, BLIT_BUTTON_B, BLIT_BUTTON_A
        };
        active_key = -1;
        for (int i = 0; i < 6; ++i) {
            if (blit_buttons_pressed(btns[i]))
                trigger_synth(i & 3, BLIT_WAVEFORM_TRIANGLE | BLIT_WAVEFORM_SQUARE, scale_hz[i], 0x8000, 260);
            if (ex_held(btns[i])) active_key = i;
        }
    } else {
        if (blit_buttons_pressed(BLIT_BUTTON_A)) seq_playing = !seq_playing;
        if (blit_buttons_pressed(BLIT_BUTTON_B)) bell_env = 18000;
        if (seq_playing && time - last_step_ms >= 150) {
            last_step_ms = time;
            static const uint16_t bass[8] = {131, 131, 165, 165, 196, 196, 147, 196};
            static const uint16_t lead[8] = {523, 0, 659, 587, 784, 0, 659, 523};
            if ((seq_step & 3) == 0) trigger_synth(0, BLIT_WAVEFORM_TRIANGLE, 85, 0xB000, 90);
            if ((seq_step & 1) == 1) trigger_synth(1, BLIT_WAVEFORM_NOISE, 1200, 0x5000, 40);
            trigger_synth(2, BLIT_WAVEFORM_SAW, bass[seq_step & 7], 0x6000, 120);
            if (lead[seq_step & 7]) trigger_synth(3, BLIT_WAVEFORM_SQUARE, lead[seq_step & 7], 0x5500, 130);
            seq_step = (seq_step + 1) & 15;
        }
    }
    return 0;
}

void render(uint32_t time) {
    static const char *names[3] = {"Synth+LPF", "Mini Piano", "Sequencer+PCM"};
    blit_fb.pen = blit_pen_rgb(16, 20, 32);
    blit_surface_clear(&blit_fb);

    if (mode == 0) {
        char info[48];
        snprintf(info, sizeof(info), "%s  %dHZ  LPF:%s", wave_names[wave_idx], freq_hz, lpf_on ? "ON" : "OFF");
        blit_fb.pen = blit_pen_rgb(240, 248, 255);
        blit_surface_text(&blit_fb, info, &blit_minimal_font, blit_point_init(80, 20), true, BLIT_ALIGN_CENTER_H);

        /* Waveform preview trace */
        blit_fb.pen = blit_pen_rgb(30, 42, 62);
        blit_surface_fill_rect(&blit_fb, blit_rect_init(10, 34, 140, 58));
        blit_fb.pen = blit_pen_rgb(56, 224, 255);
        int py = 63;
        for (int x = 0; x < 136; ++x) {
            float p = (float)x * 0.09f + (float)time * 0.008f;
            float v = wave_idx == 0 ? (2.0f / 3.14159f) * asinf(sinf(p))
                    : wave_idx == 1 ? (sinf(p) >= 0 ? 1.0f : -1.0f)
                    : wave_idx == 2 ? (fmodf(p * 0.3183f, 2.0f) - 1.0f)
                    : wave_idx == 3 ? sinf(p)
                                    : (((float)((x * 37 + (int)time) & 31) / 15.5f) - 1.0f);
            int ny = 63 - (int)(v * 20.0f);
            if (x > 0) blit_surface_line(&blit_fb, blit_point_init(11 + x, py), blit_point_init(12 + x, ny));
            py = ny;
        }
        ex_draw_footer("L/R:WAVE U/D:HZ A:PLAY B:LPF");
    } else if (mode == 1) {
        for (int i = 0; i < 6; ++i) {
            int x = 14 + i * 22;
            blit_fb.pen = (i == active_key) ? blit_pen_rgb(255, 213, 79) : blit_pen_rgb(236, 242, 248);
            blit_surface_fill_rect(&blit_fb, blit_rect_init(x, 26, 20, 68));
            blit_fb.pen = blit_pen_rgb(24, 32, 46);
            blit_surface_text(&blit_fb, note_names[i], &blit_minimal_font, blit_point_init(x + 10, 80), true, BLIT_ALIGN_CENTER_H);
        }
        ex_draw_footer("DPAD+A/B:PLAY NOTES  X/Y:MODE");
    } else {
        for (int s = 0; s < 16; ++s) {
            int x = 8 + s * 9;
            blit_fb.pen = (s == ((seq_step + 15) & 15)) ? blit_pen_rgb(255, 213, 79) : blit_pen_rgb(44, 58, 80);
            blit_surface_fill_rect(&blit_fb, blit_rect_init(x, 28, 7, 14));
        }
        /* Live PCM channel 7 oscilloscope */
        blit_fb.pen = blit_pen_rgb(74, 222, 128);
        for (int i = 0; i < 64; ++i) {
            int y = 78 - (blit_channels[7].wave_buffer[i] / 1200);
            blit_surface_fill_rect(&blit_fb, blit_rect_init(16 + i * 2, y, 2, 2));
        }
        ex_draw_footer("A:PLAY/PAUSE B:PCM BELL X/Y:MODE");
    }

    ex_draw_header("04 AUDIO", names[mode], mode, 3);
}

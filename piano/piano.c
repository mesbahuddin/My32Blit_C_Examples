#include "engine/engine.h"
#include <math.h>
#include <string.h>

static uint16_t music_tick = 0;
static uint16_t beat = 0;

#define STEP_COUNT 30
#define CHANNEL_COUNT 1

static int16_t notes[CHANNEL_COUNT][STEP_COUNT];
static int16_t note_y[41];
static int16_t selected_note = 0;
static int16_t selected_channel = 0;
static bool playing = false;

static int note_to_freq(int note) {
  // Musical A4 = 440Hz. Formula: 440 * 2^((n-21)/12)
  return (int)(powf(2.0f, ((float)note / 12.0f)) * 293.67f);
}

void init(uint32_t time) {
  (void)time;
  // We don't call blit_audio_init() here anymore, the bridge handles it.
  blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);

  for(int channel = 0; channel < CHANNEL_COUNT; channel++) {
    for(int b = 0; b < STEP_COUNT; b++) {
      notes[channel][b] = 12;
    }
  }

  blit_channels[0].waveforms   = BLIT_WAVEFORM_TRIANGLE;
  blit_channels[0].attack_ms   = 10;
  blit_channels[0].decay_ms    = 350;
  blit_channels[0].sustain     = 0;
  blit_channels[0].release_ms  = 168;
  blit_channels[0].volume      = 0x7FFF;

  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  blit_surface_clear(&blit_fb);
}

static void play_selected_note(void) {
  if(playing) return;
  int16_t hz = note_to_freq(notes[selected_channel][selected_note] & ~0x100);
  blit_channels[selected_channel].frequency = hz;
  blit_audio_channel_trigger_attack(&blit_channels[selected_channel]);
}

static void play(void) {
  if(!playing) return;
  static uint16_t prev_beat = 1;
  beat = (music_tick / 25) % STEP_COUNT;
  music_tick++;

  if (beat == prev_beat) return;
  prev_beat = beat;

  for(uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    if(notes[i][beat] & 0x100) {
      blit_audio_channel_trigger_release(&blit_channels[i]);
    } else {
      int16_t hz = note_to_freq(notes[i][beat] & ~0x100);
      blit_channels[i].frequency = hz;
      blit_audio_channel_trigger_attack(&blit_channels[i]);
    }
  }
}

int update(uint32_t time) {
  (void)time;
  play();

  if(blit_buttons_pressed(BLIT_BUTTON_DPAD_LEFT)) {
    if(selected_note > 0){
      selected_note--;
      play_selected_note();
    }
  }
  if(blit_buttons_pressed(BLIT_BUTTON_DPAD_RIGHT)) {
    if(selected_note < 30){
      selected_note++;
      play_selected_note();
    }
  }
  if(blit_buttons_pressed(BLIT_BUTTON_DPAD_UP)) {
    if(notes[selected_channel][selected_note] < 41) {
      notes[selected_channel][selected_note]++;
      play_selected_note();
    }
  }
  if(blit_buttons_pressed(BLIT_BUTTON_DPAD_DOWN)) {
    if(notes[selected_channel][selected_note] > 0) {
      notes[selected_channel][selected_note]--;
      play_selected_note();
    }
  }
  if(blit_buttons_pressed(BLIT_BUTTON_A)) {
    playing = !playing;
  }
  if(blit_buttons_pressed(BLIT_BUTTON_B)) {
    bool mute = notes[0][selected_note] & 0x100;
    notes[0][selected_note] &= ~0x100;
    if(!mute) {
      notes[selected_channel][selected_note] |= 0x100;
    }
  }
  if(blit_buttons_pressed(BLIT_BUTTON_Y)) {
    music_tick = 0;
    beat = 0;
  }
  return 0;
}

void render(uint32_t time) {
  (void)time;
  blit_fb.pen = (blit_pen_t){20, 30, 40, 255};
  blit_surface_clear(&blit_fb);

  for(int pass = 0; pass < 2; pass++) {
    for(int note = 0; note < 41; note++) {
      int octave = note / 12;
      int y = 70 * octave;
      int y_offset = 0;
      int w = 20;
      int h = 9;
      switch(note % 12) {
        case 11: y += 10; /* fallthrough */
        case 9: y += 10; /* fallthrough */
        case 7: y += 10; /* fallthrough */
        case 5: y += 10; /* fallthrough */
        case 4: y += 10; /* fallthrough */
        case 2: y += 10; /* fallthrough */
        case 0:
          y_offset = 3;
          if (pass == 1) continue;
          blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
          break;
        case 3: y += 10; /* fallthrough */
        case 1:
          y += 4; w = 15; h = 7; y_offset = 2;
          if (pass == 0) continue;
          blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
          break;
        case 10: y += 10; /* fallthrough */
        case 8: y += 10; /* fallthrough */
        case 6:
          y += 34; w = 15; h = 7; y_offset = 2;
          if (pass == 0) continue;
          blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
          break;
      }
      y = blit_fb.bounds.h - y - 10;
      note_y[note] = y + y_offset;
      blit_surface_fill_rect(&blit_fb, blit_rect_init(0, y, w, h));
      blit_surface_fill_rect(&blit_fb, blit_rect_init(20, y, 300, h));
    }
  }

  for(int x = 0; x < 30; x++) {
    blit_fb.pen = x & 1 ? (blit_pen_t){20, 30, 40, 220} : (blit_pen_t){30, 40, 50, 220};
    blit_surface_fill_rect(&blit_fb, blit_rect_init(20 + x * 10, 0, 10, 240));
    int note = notes[selected_channel][x] & ~0x100;
    bool mute = notes[selected_channel][x] & 0x100;
    if(note > -1){
      blit_fb.pen = mute ? (blit_pen_t){255, 255, 255, 100} : (blit_pen_t){255, 255, 255, 255};
      blit_surface_fill_rect(&blit_fb, blit_rect_init(21 + x * 10, note_y[note], 8, 3));
    }
  }

  blit_fb.pen = (blit_pen_t){255, 200, 200, 255};
  blit_surface_fill_rect(&blit_fb, blit_rect_init(20 + beat * 10, note_y[notes[selected_channel][beat] & ~0x100] - 1, 10, 5));

  blit_fb.pen = (blit_pen_t){255, 0, 0, 255};
  blit_surface_fill_rect(&blit_fb, blit_rect_init(20 + selected_note * 10, note_y[notes[selected_channel][selected_note] & ~0x100] - 1, 10, 5));

  // Instructions
  blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
  blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 0, 320, 14));
  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  blit_surface_text(&blit_fb, "PIANO: DPAD move/change, A: Play, B: Mute, Y: Reset", &blit_minimal_font, blit_point_init(5, 4), true, BLIT_ALIGN_LEFT);
}

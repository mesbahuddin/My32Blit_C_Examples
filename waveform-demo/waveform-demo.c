#include "engine/engine.h"
#include <stdio.h>

enum CurrentSound {
  NO_SOUND,
  A_SOUND,
  B_SOUND,
  X_SOUND,
  Y_SOUND,
  UP_SOUND,
  DOWN_SOUND,
  LEFT_SOUND,
  RIGHT_SOUND
};

static int current_sound = NO_SOUND;
static float sound_sweep = 0.0f;
static uint32_t start_time = 0;
static bool frequency_jump_done = false;
static uint32_t sound_time = 0;

void init(uint32_t time) {
  (void)time;
  blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);

  // CRITICAL FIX: The C++ SDK auto-initializes volume to 0xFFFF via constructor.
  // In our C engine, channel memory is zero-initialized by default! 
  // We must explicitly set the channel volumes or they will be perfectly silent.
  for(int i = 0; i < 8; i++) {
      blit_channels[i].volume = 0xFFFF; 
  }

  blit_channels[0].waveforms = BLIT_WAVEFORM_SQUARE;
  blit_channels[0].frequency = 0;
  blit_channels[0].attack_ms = 5;
  blit_channels[0].decay_ms = 400;
  blit_channels[0].sustain = 0;
  blit_channels[0].release_ms = 5;

  blit_channels[1].waveforms = BLIT_WAVEFORM_TRIANGLE;
  blit_channels[1].frequency = 0;
  blit_channels[1].attack_ms = 5;
  blit_channels[1].decay_ms = 300;
  blit_channels[1].sustain = 0;
  blit_channels[1].release_ms = 5;

  blit_channels[2].waveforms = BLIT_WAVEFORM_TRIANGLE;
  blit_channels[2].frequency = 800;
  blit_channels[2].attack_ms = 5;
  blit_channels[2].decay_ms = 500;
  blit_channels[2].sustain = 0;
  blit_channels[2].release_ms = 5;

  blit_channels[3].waveforms = BLIT_WAVEFORM_TRIANGLE;
  blit_channels[3].frequency = 0;
  blit_channels[3].attack_ms = 5;
  blit_channels[3].decay_ms = 400;
  blit_channels[3].sustain = 0;
  blit_channels[3].release_ms = 5;

  blit_channels[4].waveforms = BLIT_WAVEFORM_NOISE;
  blit_channels[4].frequency = 7700;
  blit_channels[4].attack_ms = 5;
  blit_channels[4].decay_ms = 350;
  blit_channels[4].sustain = 0;
  blit_channels[4].release_ms = 5;

  blit_channels[5].waveforms = BLIT_WAVEFORM_SINE;
  blit_channels[5].frequency = 0;
  blit_channels[5].attack_ms = 5;
  blit_channels[5].decay_ms = 400;
  blit_channels[5].sustain = 0;
  blit_channels[5].release_ms = 5;

  blit_channels[6].waveforms = BLIT_WAVEFORM_TRIANGLE;
  blit_channels[6].frequency = 1400;
  blit_channels[6].attack_ms = 5;
  blit_channels[6].decay_ms = 100;
  blit_channels[6].sustain = 0;
  blit_channels[6].release_ms = 5;

  blit_channels[7].waveforms = BLIT_WAVEFORM_SINE;
  blit_channels[7].frequency = 0;
  blit_channels[7].attack_ms = 5;
  blit_channels[7].decay_ms = 500;
  blit_channels[7].sustain = 0;
  blit_channels[7].release_ms = 5;
}

int update(uint32_t time) {
  if (current_sound == NO_SOUND) {
    if (blit_buttons_pressed(BLIT_BUTTON_X)) {
      current_sound = X_SOUND;
      blit_audio_channel_trigger_attack(&blit_channels[0]);
      sound_sweep = 1.0f;
      start_time = time;
    }
    else if (blit_buttons_pressed(BLIT_BUTTON_A)) {
      current_sound = A_SOUND;
      blit_audio_channel_trigger_attack(&blit_channels[1]);
      sound_sweep = 1.0f;
      start_time = time;
    }
    else if (blit_buttons_pressed(BLIT_BUTTON_B)) {
      current_sound = B_SOUND;
      blit_channels[2].frequency = 800;
      blit_audio_channel_trigger_attack(&blit_channels[2]);
      frequency_jump_done = false;
      start_time = time;
    }
    else if (blit_buttons_pressed(BLIT_BUTTON_Y)) {
      current_sound = Y_SOUND;
      blit_audio_channel_trigger_attack(&blit_channels[3]);
      sound_sweep = 1.0f;
      start_time = time;
    }
    else if (blit_buttons_pressed(BLIT_BUTTON_DPAD_UP)) {
      current_sound = UP_SOUND;
      blit_audio_channel_trigger_attack(&blit_channels[4]);
      start_time = time;
    }
    else if (blit_buttons_pressed(BLIT_BUTTON_DPAD_RIGHT)) {
      current_sound = RIGHT_SOUND;
      blit_audio_channel_trigger_attack(&blit_channels[5]);
      sound_sweep = 1.0f;
      start_time = time;
    }
    else if (blit_buttons_pressed(BLIT_BUTTON_DPAD_DOWN)) {
      current_sound = DOWN_SOUND;
      blit_audio_channel_trigger_attack(&blit_channels[6]);
      start_time = time;
    }
    else if (blit_buttons_pressed(BLIT_BUTTON_DPAD_LEFT)) {
      current_sound = LEFT_SOUND;
      blit_audio_channel_trigger_attack(&blit_channels[7]);
      sound_sweep = 1.0f;
      start_time = time;
    }
  }

  if (current_sound == NO_SOUND) {
    sound_time = 0;
  }
  else {
    sound_time = time - start_time;
  }

  switch (current_sound) {
  case X_SOUND:
    if (sound_time > 400) {
      current_sound = NO_SOUND;
      blit_audio_channel_trigger_release(&blit_channels[0]);
    } else {
      blit_channels[0].frequency = (uint16_t)(1000.0f - (400.0f * sound_sweep));
      sound_sweep -= 0.01f;
    }
    break;

  case A_SOUND:
    if (sound_time > 300) {
      current_sound = NO_SOUND;
      blit_audio_channel_trigger_release(&blit_channels[1]);
    } else {
      blit_channels[1].frequency = (uint16_t)(1300.0f - (1000.0f * sound_sweep));
      sound_sweep -= 0.01f;
    }
    break;

  case B_SOUND:
    if (sound_time > 500) {
      current_sound = NO_SOUND;
      blit_audio_channel_trigger_release(&blit_channels[2]);
    } else if (sound_time > 200 && !frequency_jump_done) {
      blit_channels[2].frequency = (uint16_t)((float)blit_channels[2].frequency * 1.6f);
      frequency_jump_done = true;
    }
    break;

  case Y_SOUND:
    if (sound_time > 400) {
      current_sound = NO_SOUND;
      blit_audio_channel_trigger_release(&blit_channels[3]);
    } else {
      blit_channels[3].frequency = (uint16_t)(1300.0f * sound_sweep);
      sound_sweep -= 0.01f;
    }
    break;

  case UP_SOUND:
    if (sound_time > 350) {
      current_sound = NO_SOUND;
      blit_audio_channel_trigger_release(&blit_channels[4]);
    }
    break;

  case RIGHT_SOUND:
    if (sound_time > 400) {
      current_sound = NO_SOUND;
      blit_audio_channel_trigger_release(&blit_channels[5]);
    } else {
      blit_channels[5].frequency = (uint16_t)(1800.0f - (1000.0f * sound_sweep));
      sound_sweep -= 0.05f;
    }
    break;

  case DOWN_SOUND:
    if (sound_time > 100) {
      current_sound = NO_SOUND;
      blit_audio_channel_trigger_release(&blit_channels[6]);
    }
    break;

  case LEFT_SOUND:
    if (sound_time > 500) {
      current_sound = NO_SOUND;
      blit_audio_channel_trigger_release(&blit_channels[7]);
    } else {
      blit_channels[7].frequency = (uint16_t)((3000.0f * sound_sweep) - 800.0f);
      sound_sweep -= 0.05f;
    }
    break;
  default: break;
  }
  return 0;
}

void render(uint32_t time) {
  (void)time;
  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  blit_surface_clear(&blit_fb);

  blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
  blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 0, 160, 14));
  blit_surface_text(&blit_fb, "Press a button to", &blit_minimal_font, blit_point_init(5, 24), true, BLIT_ALIGN_LEFT);
  blit_surface_text(&blit_fb, "play a sound", &blit_minimal_font, blit_point_init(5, 32), true, BLIT_ALIGN_LEFT);

  char buf[32];
  if (current_sound != NO_SOUND) {
    snprintf(buf, sizeof(buf), "Current sound: %d", current_sound);
  } else {
    snprintf(buf, sizeof(buf), "Current sound: ");
  }
  blit_surface_text(&blit_fb, buf, &blit_minimal_font, blit_point_init(5, 48), true, BLIT_ALIGN_LEFT);

  blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
  blit_surface_text(&blit_fb, "Waveform Demo", &blit_minimal_font, blit_point_init(5, 4), true, BLIT_ALIGN_LEFT);
}

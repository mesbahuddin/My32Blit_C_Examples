/* 07_arcade_action: Playable Vector Asteroids + Side-Scrolling Shmup with Synth SFX. */
#include "engine/engine.h"
#include "example_ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct { float x, y, vx, vy, r; uint8_t alive; } ent_t;

static int mode = 0; /* 0=Asteroids, 1=Shmup */
static float sx = 80.0f, sy = 60.0f, svx = 0.0f, svy = 0.0f, sang = -1.57f;
static ent_t bullets[16], foes[12];
static uint32_t score = 0, hi_score = 0;
static uint32_t last_fire = 0;

static void sfx(uint8_t wf, uint16_t hz, uint16_t dec) {
    blit_audio_channel_t *c = &blit_channels[0];
    c->waveforms = wf; c->frequency = hz; c->volume = 0x8000;
    c->attack_ms = 2; c->decay_ms = dec; c->sustain = 0; c->release_ms = 10;
    blit_audio_channel_trigger_attack(c);
}

static void reset_mode(int m) {
    memset(bullets, 0, sizeof(bullets));
    memset(foes, 0, sizeof(foes));
    score = 0;
    if (m == 0) {
        sx = 80.0f; sy = 60.0f; svx = svy = 0.0f; sang = -1.57f;
        for (int i = 0; i < 6; ++i) {
            foes[i].alive = 1;
            foes[i].x = (i & 1) ? 18.0f : 142.0f;
            foes[i].y = 22.0f + (float)i * 14.0f;
            foes[i].vx = ((float)(int)(blit_random() % 100) - 50.0f) * 0.015f;
            foes[i].vy = ((float)(int)(blit_random() % 100) - 50.0f) * 0.015f;
            foes[i].r = 8.0f;
        }
    } else {
        sx = 20.0f; sy = 60.0f;
        for (int i = 0; i < 6; ++i) {
            foes[i].alive = 1;
            foes[i].x = 130.0f + (float)i * 22.0f;
            foes[i].y = 22.0f + (float)((i * 23) % 74);
            foes[i].vx = -0.8f - (float)(i & 1) * 0.35f;
            foes[i].vy = 0.0f;
            foes[i].r = 5.0f;
        }
    }
}

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    blit_set_save_identity("example_07_arc");
    blit_load_data(&hi_score, sizeof(hi_score), 0);
    reset_mode(0);
}

static void spawn_bullet(float x, float y, float vx, float vy) {
    for (int i = 0; i < 16; ++i) {
        if (!bullets[i].alive) {
            bullets[i] = (ent_t){x, y, vx, vy, 1.5f, 1};
            sfx(BLIT_WAVEFORM_SQUARE, 880, 45);
            return;
        }
    }
}

int update(uint32_t time) {
    int prev = mode;
    mode = ex_step_mode(mode, 2);
    if (mode != prev) reset_mode(mode);

    if (mode == 0) {
        if (ex_held(BLIT_BUTTON_DPAD_LEFT))  sang -= 0.09f;
        if (ex_held(BLIT_BUTTON_DPAD_RIGHT)) sang += 0.09f;
        if (ex_held(BLIT_BUTTON_DPAD_UP)) {
            svx += cosf(sang) * 0.10f;
            svy += sinf(sang) * 0.10f;
        }
        svx *= 0.98f; svy *= 0.98f;
        sx += svx; sy += svy;
        if (sx < 0) sx += 160; else if (sx >= 160) sx -= 160;
        if (sy < 14) sy = 107; else if (sy > 107) sy = 14;
        if (ex_held(BLIT_BUTTON_A) && time - last_fire >= 160) {
            last_fire = time;
            spawn_bullet(sx + cosf(sang) * 5.0f, sy + sinf(sang) * 5.0f, cosf(sang) * 2.8f, sinf(sang) * 2.8f);
        }
    } else {
        if (ex_held(BLIT_BUTTON_DPAD_LEFT)  && sx > 8.0f)   sx -= 1.6f;
        if (ex_held(BLIT_BUTTON_DPAD_RIGHT) && sx < 120.0f) sx += 1.6f;
        if (ex_held(BLIT_BUTTON_DPAD_UP)    && sy > 18.0f)  sy -= 1.6f;
        if (ex_held(BLIT_BUTTON_DPAD_DOWN)  && sy < 102.0f) sy += 1.6f;
        if (ex_held(BLIT_BUTTON_A) && time - last_fire >= 120) {
            last_fire = time;
            spawn_bullet(sx + 6.0f, sy, 3.2f, 0.0f);
        }
    }

    for (int i = 0; i < 16; ++i) {
        if (!bullets[i].alive) continue;
        bullets[i].x += bullets[i].vx;
        bullets[i].y += bullets[i].vy;
        if (bullets[i].x < 0 || bullets[i].x > 160 || bullets[i].y < 13 || bullets[i].y > 109)
            bullets[i].alive = 0;
    }

    int any_foe = 0;
    for (int f = 0; f < 12; ++f) {
        if (!foes[f].alive) continue;
        any_foe = 1;
        foes[f].x += foes[f].vx;
        foes[f].y += foes[f].vy;
        if (mode == 0) {
            if (foes[f].x < 0) foes[f].x += 160; else if (foes[f].x >= 160) foes[f].x -= 160;
            if (foes[f].y < 14) foes[f].y = 107; else if (foes[f].y > 107) foes[f].y = 14;
        } else if (foes[f].x < -6.0f) {
            foes[f].x = 166.0f;
            foes[f].y = 20.0f + (float)(blit_random() % 80);
        }
        /* Bullet collisions */
        for (int b = 0; b < 16; ++b) {
            if (!bullets[b].alive) continue;
            float dx = bullets[b].x - foes[f].x, dy = bullets[b].y - foes[f].y;
            if (dx * dx + dy * dy < (foes[f].r + 2.0f) * (foes[f].r + 2.0f)) {
                bullets[b].alive = 0;
                score += 100;
                if (score > hi_score) { hi_score = score; blit_save_data(&hi_score, sizeof(hi_score), 0); }
                sfx(BLIT_WAVEFORM_NOISE, 220, 90);
                if (mode == 0 && foes[f].r > 5.0f) {
                    foes[f].r = 4.5f;
                    foes[f].vx = -foes[f].vy;
                    for (int n = 0; n < 12; ++n) {
                        if (!foes[n].alive) {
                            foes[n] = (ent_t){foes[f].x, foes[f].y, -foes[f].vx, foes[f].vy, 4.5f, 1};
                            break;
                        }
                    }
                } else if (mode == 1) {
                    foes[f].x = 168.0f + (float)(blit_random() % 30);
                    foes[f].y = 20.0f + (float)(blit_random() % 80);
                } else {
                    foes[f].alive = 0;
                }
                break;
            }
        }
    }
    if (!any_foe) reset_mode(mode);
    return 0;
}

void render(uint32_t time) {
    static const char *names[2] = {"Asteroids", "Shmup"};
    blit_fb.pen = blit_pen_rgb(10, 14, 24);
    blit_surface_clear(&blit_fb);

    /* Starfield */
    blit_fb.pen = blit_pen_rgb(64, 82, 112);
    for (int i = 0; i < 24; ++i) {
        int px = ((i * 37) - (mode == 1 ? (int)(time / 20) * (1 + (i & 1)) : 0)) & 255;
        if (px < 160) blit_surface_fill_rect(&blit_fb, blit_rect_init(px, 16 + (i * 19) % 90, 1, 1));
    }

    /* Player ship */
    blit_fb.pen = blit_pen_rgb(56, 224, 255);
    if (mode == 0) {
        blit_point_t p0 = blit_point_init((int)(sx + cosf(sang) * 6.0f), (int)(sy + sinf(sang) * 6.0f));
        blit_point_t p1 = blit_point_init((int)(sx + cosf(sang + 2.4f) * 5.0f), (int)(sy + sinf(sang + 2.4f) * 5.0f));
        blit_point_t p2 = blit_point_init((int)(sx + cosf(sang - 2.4f) * 5.0f), (int)(sy + sinf(sang - 2.4f) * 5.0f));
        blit_surface_line(&blit_fb, p0, p1);
        blit_surface_line(&blit_fb, p1, p2);
        blit_surface_line(&blit_fb, p2, p0);
    } else {
        blit_surface_triangle(&blit_fb, blit_point_init((int)sx + 7, (int)sy),
                              blit_point_init((int)sx - 4, (int)sy - 4), blit_point_init((int)sx - 4, (int)sy + 4));
    }

    /* Bullets & Foes */
    blit_fb.pen = blit_pen_rgb(255, 213, 79);
    for (int i = 0; i < 16; ++i)
        if (bullets[i].alive) blit_surface_fill_rect(&blit_fb, blit_rect_init((int)bullets[i].x, (int)bullets[i].y, 2, 2));

    blit_fb.pen = mode == 0 ? blit_pen_rgb(200, 180, 150) : blit_pen_rgb(244, 72, 92);
    for (int f = 0; f < 12; ++f)
        if (foes[f].alive) blit_surface_circle(&blit_fb, blit_point_init((int)foes[f].x, (int)foes[f].y), (int)foes[f].r);

    char hud[40];
    snprintf(hud, sizeof(hud), "SCORE:%lu HI:%lu", (unsigned long)score, (unsigned long)hi_score);
    ex_draw_footer(hud);
    ex_draw_header("07 ARCADE", names[mode], mode, 2);
}

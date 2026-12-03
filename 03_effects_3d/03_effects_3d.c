/* 03_effects_3d: 3D Logo, Doom Fire + Fizzlefade, Rotozoom/Tunnel, Particles, Voxel & Raycaster. */
#include "engine/engine.h"
#include "example_ui.h"
#include <math.h>
#include <string.h>

static int mode = 0;

/* Fire buffer (80x50 upscaled 2x) */
static uint8_t fire[80 * 50];
static bool fizzle_active = false;
static uint32_t fizzle_lfsr = 1;

/* Rotozoom vs Tunnel toggle */
static bool tunnel_on = false;

/* Particles (Sparks/Rain) */
typedef struct { float x, y, vx, vy; uint8_t life, col; } part_t;
static part_t parts[64];

/* Voxel & Raycaster camera */
static float vx = 32.0f, vy = 32.0f, vang = 0.0f;
static float rx = 3.5f, ry = 3.5f, rang = 0.0f;
static const uint8_t rc_map[8][8] = {
    {1,1,1,1,1,1,1,1},
    {1,0,0,0,0,2,0,1},
    {1,0,3,0,0,2,0,1},
    {1,0,0,0,0,0,0,1},
    {1,0,0,4,4,0,0,1},
    {1,2,0,0,0,0,3,1},
    {1,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1},
};

static uint8_t height_at(int x, int y) {
    float fx = (float)(x & 63) * 0.19635f;
    float fy = (float)(y & 63) * 0.19635f;
    float h = 24.0f + 14.0f * sinf(fx) * cosf(fy) + 7.0f * sinf(fx * 2.0f + fy);
    return (uint8_t)(h < 4.0f ? 4 : h > 56.0f ? 56 : h);
}

void init(uint32_t time) {
    (void)time;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    memset(fire, 0, sizeof(fire));
    for (int i = 0; i < 64; ++i) parts[i].life = 0;
}

int update(uint32_t time) {
    (void)time;
    mode = ex_step_mode(mode, 6);

    if (mode == 1) {
        if (blit_buttons_pressed(BLIT_BUTTON_A)) {
            fizzle_active = !fizzle_active;
            fizzle_lfsr = 1;
        }
        /* Seed bottom fire row and propagate upward */
        for (int x = 0; x < 80; ++x) fire[49 * 80 + x] = (uint8_t)(28 + (blit_random() & 7));
        for (int y = 0; y < 49; ++y) {
            for (int x = 0; x < 80; ++x) {
                int src = (y + 1) * 80 + ((x + ((int)(blit_random() % 3) - 1) + 80) % 80);
                int v = (int)fire[src] - (int)(blit_random() & 1);
                fire[y * 80 + x] = (uint8_t)(v > 0 ? v : 0);
            }
        }
    } else if (mode == 2) {
        if (blit_buttons_pressed(BLIT_BUTTON_A)) tunnel_on = !tunnel_on;
    } else if (mode == 3) {
        float wind = ex_held(BLIT_BUTTON_DPAD_RIGHT) ? 0.08f
                   : ex_held(BLIT_BUTTON_DPAD_LEFT)  ? -0.08f : 0.0f;
        for (int i = 0; i < 64; ++i) {
            if (parts[i].life == 0) {
                parts[i].x = 80.0f;
                parts[i].y = 92.0f;
                parts[i].vx = ((float)(int)(blit_random() % 100) - 50.0f) * 0.03f;
                parts[i].vy = -1.6f - (float)(blit_random() % 100) * 0.015f;
                parts[i].life = (uint8_t)(30 + (blit_random() % 35));
                parts[i].col = (uint8_t)(blit_random() % 3);
            } else {
                parts[i].vx += wind;
                parts[i].vy += 0.06f;
                parts[i].x += parts[i].vx;
                parts[i].y += parts[i].vy;
                if (parts[i].y > 106.0f) { parts[i].y = 106.0f; parts[i].vy *= -0.55f; }
                parts[i].life--;
            }
        }
    } else if (mode == 4) {
        if (ex_held(BLIT_BUTTON_DPAD_LEFT))  vang -= 0.05f;
        if (ex_held(BLIT_BUTTON_DPAD_RIGHT)) vang += 0.05f;
        vx += cosf(vang) * 0.45f;
        vy += sinf(vang) * 0.45f;
    } else if (mode == 5) {
        if (ex_held(BLIT_BUTTON_DPAD_LEFT))  rang -= 0.05f;
        if (ex_held(BLIT_BUTTON_DPAD_RIGHT)) rang += 0.05f;
        float step = ex_held(BLIT_BUTTON_DPAD_UP) ? 0.08f
                   : ex_held(BLIT_BUTTON_DPAD_DOWN) ? -0.08f : 0.0f;
        float nx = rx + cosf(rang) * step, ny = ry + sinf(rang) * step;
        if (rc_map[(int)ny][(int)nx] == 0) { rx = nx; ry = ny; }
    }
    return 0;
}

void render(uint32_t time) {
    static const char *names[6] = {"3D Logo", "Fire+Fade", "Roto/Tunnel", "Particles", "Voxel", "Raycaster"};
    float t = (float)time * 0.002f;

    if (mode == 0) {
        /* 3D Rotating Particle Ring + Cube */
        blit_fb.pen = blit_pen_rgb(10, 14, 24);
        blit_surface_clear(&blit_fb);
        for (int i = 0; i < 48; ++i) {
            float a = (float)i * 0.1309f + t;
            float px = cosf(a) * 26.0f;
            float py = sinf(a * 2.0f) * 12.0f;
            float pz = sinf(a) * 26.0f + 60.0f;
            int sx = 80 + (int)(px * 90.0f / pz);
            int sy = 60 + (int)(py * 90.0f / pz);
            int sz = pz < 52.0f ? 3 : 2;
            blit_fb.pen = (i & 1) ? blit_pen_rgb(236, 72, 106) : blit_pen_rgb(56, 206, 255);
            blit_surface_fill_rect(&blit_fb, blit_rect_init(sx, sy, sz, sz));
        }
        ex_draw_footer("3D PROJECTION  X/Y:MODE");
    } else if (mode == 1) {
        /* Doom Fire + optional LFSR Fizzlefade overlay */
        for (int y = 0; y < 48; ++y) {
            for (int x = 0; x < 80; ++x) {
                uint8_t v = fire[y * 80 + x];
                uint8_t r = (uint8_t)(v * 7 > 255 ? 255 : v * 7);
                uint8_t g = (uint8_t)(v > 14 ? (v - 14) * 12 : 0);
                uint8_t b = (uint8_t)(v > 26 ? (v - 26) * 24 : 0);
                blit_fb.pen = blit_pen_rgb(r, g, b);
                blit_surface_fill_rect(&blit_fb, blit_rect_init(x * 2, 13 + y * 2, 2, 2));
            }
        }
        if (fizzle_active) {
            blit_fb.pen = blit_pen_rgb(180, 24, 32);
            for (int k = 0; k < 400; ++k) {
                int fx = (int)(fizzle_lfsr & 0xFFu);
                int fy = (int)((fizzle_lfsr >> 8) & 0x7Fu);
                if (fx < 160 && fy >= 13 && fy < 109)
                    blit_surface_fill_rect(&blit_fb, blit_rect_init(fx, fy, 1, 1));
                uint32_t bit = fizzle_lfsr & 1u;
                fizzle_lfsr >>= 1;
                if (bit) fizzle_lfsr ^= 0x00012000u;
            }
        }
        ex_draw_footer("A:FIZZLEFADE  X/Y:MODE");
    } else if (mode == 2) {
        /* Rotozoom / Polar Tunnel (80x48 blocks of 2x2 for smooth 60fps) */
        float cs = cosf(t), sn = sinf(t), sc = 1.2f + 0.5f * sinf(t * 0.7f);
        for (int y = 0; y < 48; ++y) {
            for (int x = 0; x < 80; ++x) {
                float dx = (float)(x - 40), dy = (float)(y - 24);
                int u, v;
                if (tunnel_on) {
                    float d = sqrtf(dx * dx + dy * dy) + 1.0f;
                    u = (int)(260.0f / d + t * 24.0f);
                    v = (int)(atan2f(dy, dx) * 10.18f + t * 8.0f);
                } else {
                    u = (int)((dx * cs - dy * sn) * sc);
                    v = (int)((dx * sn + dy * cs) * sc);
                }
                int chk = ((u >> 3) ^ (v >> 3)) & 1;
                blit_fb.pen = chk ? blit_pen_rgb(48, 186, 240) : blit_pen_rgb(24, 42, 74);
                blit_surface_fill_rect(&blit_fb, blit_rect_init(x * 2, 13 + y * 2, 2, 2));
            }
        }
        ex_draw_footer("A:TOGGLE TUNNEL  X/Y:MODE");
    } else if (mode == 3) {
        /* Particle Emitter Physics */
        blit_fb.pen = blit_pen_rgb(14, 18, 28);
        blit_surface_clear(&blit_fb);
        for (int i = 0; i < 64; ++i) {
            if (!parts[i].life) continue;
            blit_fb.pen = parts[i].col == 0 ? blit_pen_rgb(255, 210, 72)
                        : parts[i].col == 1 ? blit_pen_rgb(244, 84, 72)
                                            : blit_pen_rgb(90, 216, 255);
            blit_surface_fill_rect(&blit_fb, blit_rect_init((int)parts[i].x, (int)parts[i].y, 2, 2));
        }
        ex_draw_footer("L/R:WIND  X/Y:MODE");
    } else if (mode == 4) {
        /* Voxel Terrain Flyover */
        blit_fb.pen = blit_pen_rgb(36, 98, 178);
        blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 13, 160, 96));
        float cs = cosf(vang), sn = sinf(vang);
        for (int sx = 0; sx < 160; sx += 2) {
            float ray_a = vang + ((float)sx - 80.0f) * 0.007f;
            float rdx = cosf(ray_a), rdy = sinf(ray_a);
            int ybuf = 109;
            for (int d = 4; d < 54 && ybuf > 13; d += 2) {
                int wx = (int)(vx + rdx * (float)d);
                int wy = (int)(vy + rdy * (float)d);
                uint8_t h = height_at(wx, wy);
                int sy = 70 - (int)(((float)h - 36.0f) * 48.0f / (float)d);
                if (sy < 13) sy = 13;
                if (sy < ybuf) {
                    uint8_t shade = (uint8_t)(255 - d * 3);
                    blit_fb.pen = h > 36 ? blit_pen_rgb(shade, shade, shade)
                                : h > 22 ? blit_pen_rgb(shade / 3, shade, shade / 3)
                                         : blit_pen_rgb(shade / 2, shade * 3 / 4, shade / 3);
                    blit_surface_fill_rect(&blit_fb, blit_rect_init(sx, sy, 2, ybuf - sy));
                    ybuf = sy;
                }
            }
            (void)cs; (void)sn;
        }
        ex_draw_footer("L/R:STEER VOXEL  X/Y:MODE");
    } else {
        /* DDA 3D Raycaster + Minimap */
        blit_fb.pen = blit_pen_rgb(28, 36, 52);
        blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 13, 160, 48));
        blit_fb.pen = blit_pen_rgb(46, 50, 58);
        blit_surface_fill_rect(&blit_fb, blit_rect_init(0, 61, 160, 48));
        for (int sx = 0; sx < 160; sx += 2) {
            float ca = ((float)sx - 80.0f) * 0.0085f;
            float ra = rang + ca;
            float dx = cosf(ra) * 0.06f, dy = sinf(ra) * 0.06f;
            float px = rx, py = ry;
            uint8_t hit = 0;
            float dist = 0.06f;
            for (int step = 0; step < 120; ++step) {
                px += dx; py += dy; dist += 0.06f;
                hit = rc_map[(int)py & 7][(int)px & 7];
                if (hit) break;
            }
            float corr = dist * cosf(ca);
            int wh = (int)(54.0f / (corr > 0.2f ? corr : 0.2f));
            if (wh > 94) wh = 94;
            int y0 = 61 - wh / 2;
            uint8_t s = (uint8_t)(240 - (int)(corr * 26.0f));
            if (s < 40) s = 40;
            blit_fb.pen = hit == 1 ? blit_pen_rgb(s, s / 2, s / 2)
                        : hit == 2 ? blit_pen_rgb(s / 3, s, s / 2)
                        : hit == 3 ? blit_pen_rgb(s / 2, s / 2, s)
                                   : blit_pen_rgb(s, s, s / 3);
            blit_surface_fill_rect(&blit_fb, blit_rect_init(sx, y0, 2, wh));
        }
        /* Minimap */
        for (int my = 0; my < 8; ++my)
            for (int mx = 0; mx < 8; ++mx) {
                blit_fb.pen = rc_map[my][mx] ? blit_pen_rgb(180, 196, 214) : blit_pen_rgb(20, 26, 36);
                blit_surface_fill_rect(&blit_fb, blit_rect_init(4 + mx * 3, 16 + my * 3, 3, 3));
            }
        blit_fb.pen = blit_pen_rgb(255, 80, 80);
        blit_surface_fill_rect(&blit_fb, blit_rect_init(4 + (int)(rx * 3.0f), 16 + (int)(ry * 3.0f), 2, 2));
        ex_draw_footer("DPAD:WALK/TURN  X/Y:MODE");
    }

    ex_draw_header("03 EFFECTS/3D", names[mode], mode, 6);
}

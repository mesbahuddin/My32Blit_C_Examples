#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "assets.h"
#include "map_data.h"

// Constants
#define SCREEN_W 160
#define SCREEN_H 120
#define MAX_LIGHT_RADIUS 60
#define PI 3.1415926535f

// Tile Flags
#define SOLID  1
#define WATER  2
#define LADDER 4

// Player States
typedef enum { STILL, WALKING, JUMPING, SWIMMING, CLIMBING } player_state_t;

// Structs
typedef struct {
    blit_vec2_t vel;
    blit_vec2_t pos;
    blit_size_t size;
    bool flip;
    player_state_t state;
    float animation_frame;
} player_t;

typedef struct {
    blit_vec2_t pos;
    blit_vec2_t vel;
    uint8_t current_frame;
} entity_t;

// Map layers (mutable copies)
static uint8_t layer_background[MAP_W * MAP_H];
static uint8_t layer_environment[MAP_W * MAP_H];
static uint8_t layer_effects[MAP_W * MAP_H];
static uint8_t layer_objects[MAP_W * MAP_H];
static uint8_t layer_flags[MAP_W * MAP_H];

// Surfaces
static blit_surface_t sprites_surface;
static blit_surface_t mask_surface;
static uint8_t mask_buffer[SCREEN_W * SCREEN_H];
static blit_surface_t shadow_surface;
static uint8_t shadow_buffer[(MAX_LIGHT_RADIUS * 2 + 1) * (MAX_LIGHT_RADIUS * 2 + 1)];

// Globals
static player_t player;
static entity_t bat1;
static entity_t slime1;
static uint32_t current_time;

// External symbols
extern uint8_t __fb_start;
extern char _flash_end;

// Forward declarations
void init(uint32_t);
int update(uint32_t time);
void render(uint32_t time);
void render_light(blit_point_t pt, float radius, bool shadows);
void blur(uint8_t passes);
void bloom(uint8_t passes);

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

// --- Helpers ---
float orient2d(blit_vec2_t p1, blit_vec2_t p2, blit_vec2_t p3) {
    return (p2.x - p1.x) * (p3.y - p1.y) - (p2.y - p1.y) * (p3.x - p1.x);
}

blit_point_t camera_pos() {
    int32_t cx = (int32_t)player.pos.x, cy = (int32_t)player.pos.y;
    int32_t min_x = SCREEN_W / 2, min_y = SCREEN_H / 2;
    int32_t max_x = MAP_W * 8 - SCREEN_W / 2, max_y = MAP_H * 8 - SCREEN_H / 2;
    if (cx < min_x) cx = min_x; if (cx > max_x) cx = max_x;
    if (cy < min_y) cy = min_y; if (cy > max_y) cy = max_y;
    return (blit_point_t){cx, cy};
}

blit_point_t world_to_screen_pt(blit_point_t p) {
    blit_point_t c = camera_pos();
    return (blit_point_t){ p.x - c.x + SCREEN_W / 2, p.y - c.y + SCREEN_H / 2 };
}

blit_point_t screen_to_world(blit_point_t p) {
    blit_point_t c = camera_pos();
    return (blit_point_t){ p.x + c.x - SCREEN_W / 2, p.y + c.y - SCREEN_H / 2 };
}

bool has_flag(int32_t x, int32_t y, uint8_t flag) {
    if (x < 0 || x >= MAP_W || y < 0 || y >= MAP_H) return false;
    return (layer_flags[y * MAP_W + x] & flag) != 0;
}

uint8_t get_animation_sprite(player_state_t state, float frame) {
    static const uint8_t anim_still[] = { 208, 208, 208, 208, 208, 208, 209, 208, 208, 208, 208, 208, 208, 208 };
    static const uint8_t anim_walk[] = { 208, 209, 210, 211, 212 };
    uint32_t f = (uint32_t)frame;
    switch (state) {
        case STILL: return anim_still[f % 14];
        case WALKING: return anim_walk[f % 5];
        case JUMPING: case SWIMMING: case CLIMBING: return 217;
    }
    return 208;
}

// --- Player Logic ---
blit_rect_t player_feet() {
    return (blit_rect_t){(int32_t)player.pos.x, (int32_t)player.pos.y - player.size.h / 2, player.size.w, player.size.h / 2};
}

void player_update() {
    float ground_acc = 0.5f, air_acc = 0.2f, ground_drag = 0.70f, air_drag = 0.8f, jump_vel = 4.0f;
    blit_vec2_t gravity = {0, 0.098f};
    int32_t tx = (int32_t)(player.pos.x + player.size.w / 2) / 8, ty = (int32_t)(player.pos.y - 8) / 8;
    bool is_ladder = has_flag(tx, ty, LADDER), is_water = has_flag(tx, ty, WATER);
    bool on_ground = (player.state == STILL || player.state == WALKING || player.state == SWIMMING || player.state == CLIMBING);

    player.vel.x *= on_ground ? ground_drag : air_drag;
    if (!is_ladder) blit_vec2_add(&player.vel, &gravity);
    if (is_water) player.vel.y *= 0.80f; else player.vel.y *= is_ladder ? 0.80f : 0.95f;

    player.pos.x += player.vel.x;
    blit_rect_t feet = player_feet();
    for (int32_t y = feet.y / 8; y <= (feet.y + feet.h) / 8; y++) {
        for (int32_t x = feet.x / 8; x <= (feet.x + feet.w) / 8; x++) {
            if (has_flag(x, y, SOLID)) {
                blit_rect_t tr = {x * 8, y * 8, 8, 8};
                if ((feet.y + feet.h > tr.y && feet.y + feet.h < tr.y + tr.h) || (feet.y > tr.y && feet.y < tr.y + tr.h)) {
                    if (feet.x + feet.w > tr.x && feet.x < tr.x) { player.pos.x = (float)(tr.x - feet.w); player.vel.x = 0; }
                    else if (feet.x < tr.x + tr.w && feet.x + feet.w > tr.x + tr.w) { player.pos.x = (float)(tr.x + tr.w); player.vel.x = 0; }
                }
            }
        }
    }
    player.pos.y += player.vel.y;
    feet = player_feet();
    for (int32_t y = feet.y / 8; y <= (feet.y + feet.h) / 8; y++) {
        for (int32_t x = feet.x / 8; x <= (feet.x + feet.w) / 8; x++) {
            if (has_flag(x, y, SOLID)) {
                blit_rect_t tr = {x * 8, y * 8, 8, 8};
                if (feet.x + feet.w > tr.x && feet.x < tr.x + tr.w) {
                    if (feet.y < tr.y + tr.h && feet.y + feet.h > tr.y + tr.h) { player.pos.y = (float)(tr.y + tr.h + feet.h); player.vel.y = 0; }
                    else if (feet.y + feet.h > tr.y && feet.y < tr.y) { player.pos.y = (float)tr.y; player.vel.y = 0; player.state = STILL; }
                }
            }
        }
    }
    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_LEFT) { player.vel.x -= on_ground ? ground_acc : air_acc; player.flip = true; if (on_ground) player.state = WALKING; }
    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_RIGHT) { player.vel.x += on_ground ? ground_acc : air_acc; player.flip = false; if (on_ground) player.state = WALKING; }
    if (on_ground && blit_input.buttons.pressed & BLIT_BUTTON_A) { player.vel.y = -jump_vel; player.state = JUMPING; }
    if (is_ladder || is_water) {
        if (blit_input.buttons.state & BLIT_BUTTON_DPAD_UP) player.vel.y -= 0.2f;
        if (blit_input.buttons.state & BLIT_BUTTON_DPAD_DOWN) player.vel.y += 0.2f;
        player.state = is_water ? SWIMMING : CLIMBING;
    }
    player.animation_frame += fabsf(player.vel.x) * 0.2f + 0.1f;
}

void draw_layer(uint8_t *data) {
    blit_point_t tl = screen_to_world((blit_point_t){0, 0}), br = screen_to_world((blit_point_t){SCREEN_W, SCREEN_H});
    int32_t tltx = tl.x / 8, tlty = tl.y / 8, brtx = br.x / 8, brty = br.y / 8;
    if (tltx < 0) tltx = 0; if (tlty < 0) tlty = 0; if (brtx >= MAP_W) brtx = MAP_W - 1; if (brty >= MAP_H) brty = MAP_H - 1;
    for (int32_t y = tlty; y <= brty; y++) {
        for (int32_t x = tltx; x <= brtx; x++) {
            uint8_t tile = data[y * MAP_W + x];
            if (tile != 0) blit_surface_sprite(&blit_fb, tile, world_to_screen_pt((blit_point_t){x * 8, y * 8}), BLIT_TRANSFORM_NONE);
        }
    }
}

void init(uint32_t unused) {
    (void)unused;
    blit_audio_init(); blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    blit_surface_load(&sprites_surface, packed_data); blit_fb.sprites = &sprites_surface;
    blit_surface_init(&mask_surface, mask_buffer, BLIT_FORMAT_M, (blit_size_t){SCREEN_W, SCREEN_H});
    blit_surface_init(&shadow_surface, shadow_buffer, BLIT_FORMAT_M, (blit_size_t){MAX_LIGHT_RADIUS * 2 + 1, MAX_LIGHT_RADIUS * 2 + 1});
    
    memcpy(layer_background, bg_data, 1152); memcpy(layer_environment, env_data, 1152);
    memcpy(layer_effects, eff_data, 1152); memcpy(layer_objects, obj_data, 1152);
    
    uint8_t sol[] = { 8, 59, 31, 47, 28, 29, 44, 45, 60, 48, 49, 50, 64, 66, 80, 81, 82, 56, 57, 58, 72, 74, 88, 89, 90, 61, 62, 63, 77, 79, 93, 94, 95 };
    uint8_t wat[] = { 16, 55, 223 };
    memset(layer_flags, 0, 1152);
    for (int i = 0; i < 1152; i++) {
        uint8_t t = layer_environment[i];
        for (size_t s = 0; s < sizeof(sol); s++) if (t == sol[s]) layer_flags[i] |= SOLID;
        for (size_t w = 0; w < sizeof(wat); w++) if (t == wat[w]) layer_flags[i] |= WATER;
        if (t == 7) layer_flags[i] |= LADDER;
    }
    player.pos = (blit_vec2_t){100, 32}; player.size = (blit_size_t){6, 14}; player.state = STILL;
    bat1.pos = (blit_vec2_t){200, 22}; bat1.vel = (blit_vec2_t){-2.0f, 0};
    slime1.pos = (blit_vec2_t){50, 112}; slime1.vel = (blit_vec2_t){1.0f, 0};
}

int update(uint32_t time) {
    current_time = time; player_update();
    static uint32_t last_anim = 0;
    if (time - last_anim > 50) {
        last_anim = time;
        bat1.current_frame = (bat1.current_frame + 1) % 6; slime1.current_frame = (slime1.current_frame + 1) % 4;
        blit_vec2_t bt = bat1.pos, bd = bat1.vel; blit_vec2_normalize(&bd); blit_vec2_mul_scalar(&bd, 8.0f); blit_vec2_add(&bt, &bd);
        if (has_flag((int)bt.x / 8, (int)bt.y / 8, SOLID)) bat1.vel.x *= -1; blit_vec2_add(&bat1.pos, &bat1.vel);
        blit_vec2_t st = slime1.pos, sd = slime1.vel; blit_vec2_normalize(&sd); blit_vec2_mul_scalar(&sd, 8.0f); blit_vec2_add(&st, &sd);
        if (has_flag((int)st.x / 8, (int)st.y / 8, SOLID)) slime1.vel.x *= -1; blit_vec2_add(&slime1.pos, &slime1.vel);
    }
    return 0;
}

void render(uint32_t time) {
    mask_surface.pen = (blit_pen_t){0, 0, 0, 64}; blit_surface_clear(&mask_surface);
    for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) {
        uint8_t ti = layer_effects[y * MAP_W + x]; if (ti == 37 || ti == 38) render_light((blit_point_t){x * 8 + 4, y * 8 + 3}, 15.0f, false);
    }
    render_light((blit_point_t){(int)player.pos.x, (int)player.pos.y - 7}, 60.0f, true);
    mask_surface.pen = (blit_pen_t){0, 0, 0, 255};
    struct { int32_t x, y, w, h; } rd[] = { {0, 0, 112, 40}, {0, 40, 80, 48}, {0, 48, 72, 56}, {0, 56, 48, 64}, {0, 64, 32, 72} };
    for (int i = 0; i < 5; i++) { blit_point_t sp = world_to_screen_pt((blit_point_t){rd[i].x, rd[i].y}); blit_surface_fill_rect(&mask_surface, (blit_rect_t){ sp.x, sp.y, rd[i].w, rd[i].h }); }
    bloom(3); blur(1);
    blit_fb.pen = (blit_pen_t){39, 39, 54, 255}; blit_surface_clear(&blit_fb);
    draw_layer(layer_background); draw_layer(layer_environment); draw_layer(layer_effects); draw_layer(layer_objects);
    uint8_t anim = STILL; if (fabsf(player.vel.x) > 0.1f) anim = WALKING; if (player.state == JUMPING) anim = JUMPING;
    uint8_t si = get_animation_sprite(anim, player.animation_frame);
    blit_point_t sp = world_to_screen_pt((blit_point_t){(int)player.pos.x, (int)player.pos.y - 8});
    blit_surface_sprite(&blit_fb, si, sp, player.flip ? BLIT_TRANSFORM_HORIZONTAL : 0); sp.y -= 8; blit_surface_sprite(&blit_fb, si - 16, sp, player.flip ? BLIT_TRANSFORM_HORIZONTAL : 0);
    static const uint8_t bf[] = { 96, 97, 98, 99, 98, 97 }, sf[] = { 112, 113, 114, 113 };
    blit_surface_sprite(&blit_fb, bf[bat1.current_frame], world_to_screen_pt((blit_point_t){(int)bat1.pos.x, (int)bat1.pos.y}), bat1.vel.x > 0 ? BLIT_TRANSFORM_HORIZONTAL : 0);
    blit_surface_sprite(&blit_fb, sf[slime1.current_frame], world_to_screen_pt((blit_point_t){(int)slime1.pos.x, (int)slime1.pos.y}), slime1.vel.x > 0 ? BLIT_TRANSFORM_HORIZONTAL : 0);
    for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) if (has_flag(x, y, WATER)) {
        blit_point_t pt = world_to_screen_pt((blit_point_t){x * 8, y * 8}); blit_fb.pen = (blit_pen_t){56, 136, 205, 125}; blit_surface_fill_rect(&blit_fb, (blit_rect_t){pt.x, pt.y, 8, 8});
    }
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) mask_buffer[i] = 255 - mask_buffer[i];
    blit_fb.mask = &mask_surface; blit_fb.pen = (blit_pen_t){19, 19, 27, 255}; blit_surface_clear(&blit_fb); blit_fb.mask = NULL;
    blit_surface_sprite(&blit_fb, 139, (blit_point_t){2, 2}, 0); blit_surface_sprite(&blit_fb, 139, (blit_point_t){12, 2}, 0); blit_surface_sprite(&blit_fb, 139, (blit_point_t){22, 2}, 0);
}

void render_light(blit_point_t pt, float radius, bool shadows) {
    blit_point_t lpt = {MAX_LIGHT_RADIUS, MAX_LIGHT_RADIUS};
    shadow_surface.pen = (blit_pen_t){0, 0, 0, 0}; blit_surface_clear(&shadow_surface);
    shadow_surface.alpha = (uint8_t)((rand() % 10) + 40);
    for (int j = 20; j > 0; j--) { shadow_surface.pen = (blit_pen_t){0, 0, 0, 255}; blit_surface_circle(&shadow_surface, lpt, (int)(j * radius / 20.0f)); }
    if (shadows) {
        shadow_surface.alpha = 255; shadow_surface.pen = (blit_pen_t){0, 0, 0, 255};
        float rs = radius * radius;
        for (int y = -8; y <= 8; y++) for (int x = -8; x <= 8; x++) {
            int32_t tx = pt.x / 8 + x, ty = pt.y / 8 + y;
            if (has_flag(tx, ty, SOLID)) {
                blit_rect_t rb = {tx * 8 - pt.x, ty * 8 - pt.y, 8, 8}; blit_vec2_t o = {0, 0}, tl = {(float)rb.x-1, (float)rb.y-1}, tr = {(float)rb.x+7, (float)rb.y-1}, bl = {(float)rb.x-1, (float)rb.y+7}, br = {(float)rb.x+7, (float)rb.y+7};
                blit_vec2_t pairs[4][2] = { {bl, br}, {tl, bl}, {tr, tl}, {br, tr} }; int nx[4] = {0, -1, 0, 1}, ny[4] = {1, 0, -1, 0};
                for (int i = 0; i < 4; i++) if (!has_flag(tx + nx[i], ty + ny[i], SOLID) && orient2d(pairs[i][0], pairs[i][1], o) > 0) {
                    blit_vec2_t p1 = pairs[i][0], p2 = pairs[i][1];
                    if ((fabsf(p1.x) * fabsf(p1.y)) < rs && (fabsf(p2.x) * fabsf(p2.y)) < rs) {
                        float c1 = (MAX_LIGHT_RADIUS * 2) / fmaxf(fabsf(p1.x), fabsf(p1.y)), c2 = (MAX_LIGHT_RADIUS * 2) / fmaxf(fabsf(p2.x), fabsf(p2.y));
                        blit_vec2_t p3 = blit_vec2_mul_scalar_new(p1, c1), p4 = blit_vec2_mul_scalar_new(p2, c2);
                        blit_point_t wp1 = {(int)p1.x + lpt.x, (int)p1.y + lpt.y}, wp2 = {(int)p2.x + lpt.x, (int)p2.y + lpt.y}, wp3 = {(int)p3.x + lpt.x, (int)p3.y + lpt.y}, wp4 = {(int)p4.x + lpt.x, (int)p4.y + lpt.y};
                        blit_surface_triangle(&shadow_surface, wp1, wp2, wp3); blit_surface_triangle(&shadow_surface, wp2, wp4, wp3);
                    }
                }
            }
        }
    }
    blit_point_t corner = world_to_screen_pt((blit_point_t){pt.x - MAX_LIGHT_RADIUS, pt.y - MAX_LIGHT_RADIUS});
    for (int y = 0; y < shadow_surface.bounds.h; y++) for (int x = 0; x < shadow_surface.bounds.w; x++) {
        int32_t dx = corner.x + x, dy = corner.y + y;
        if (dx >= 0 && dx < SCREEN_W && dy >= 0 && dy < SCREEN_H) {
            uint8_t src = shadow_buffer[y * shadow_surface.bounds.w + x]; uint8_t *dst = &mask_buffer[dy * SCREEN_W + dx]; if (src > *dst) *dst = src;
        }
    }
}

void blur(uint8_t passes) {
    for (uint8_t pass = 0; pass < passes; pass++) {
        for (int y = 0; y < SCREEN_H; y++) { uint8_t *row = &mask_buffer[y * SCREEN_W], last = row[0]; for (int x = 1; x < SCREEN_W - 1; x++) { row[x] = (row[x + 1] + last + row[x] + row[x]) >> 2; last = row[x]; } }
        for (int x = 0; x < SCREEN_W; x++) { uint8_t last = mask_buffer[x]; for (int y = 1; y < SCREEN_H - 1; y++) { uint8_t *p = &mask_buffer[y * SCREEN_W + x]; *p = (mask_buffer[(y + 1) * SCREEN_W + x] + last + *p + *p) >> 2; last = *p; } }
    }
}

void bloom(uint8_t passes) {
    for (uint8_t pass = 0; pass < passes; pass++) {
        for (int i = SCREEN_W; i < SCREEN_W * SCREEN_H - SCREEN_W; i++) { uint8_t v1 = mask_buffer[i], v2 = mask_buffer[i+1], v3 = mask_buffer[i+SCREEN_W]; mask_buffer[i] = v1 > v2 ? (v1 > v3 ? v1 : v3) : (v2 > v3 ? v2 : v3); }
        for (int i = SCREEN_W * SCREEN_H - SCREEN_W - 1; i >= SCREEN_W; i--) { uint8_t v1 = mask_buffer[i], v2 = mask_buffer[i-1], v3 = mask_buffer[i-SCREEN_W]; mask_buffer[i] = v1 > v2 ? (v1 > v3 ? v1 : v3) : (v2 > v3 ? v2 : v3); }
    }
}

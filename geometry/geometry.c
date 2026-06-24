#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/app.h"
#include "engine/blit_executable.h"
#include "engine/engine.h"
#include "engine/types/mat3.h"
#include "font_asset.h"

// Game Constants
#define STARTING_ENERGY 5000
#define REGEN_ENERGY 10
#define LASER_COST 12
#define MOVEMENT_COST 10
#define DAMAGE_COST 100
#define STARTING_LIVES 3
#define P_MAX_AGE 255
#define WARNING_ENERGY 0.4f

#define ASTEROID_COUNT 5
#define ASTEROID_MIN_R 40
#define ASTEROID_MAX_R 50
#define ASTEROID_MIN_AREA 100

#define PI 3.1415926535f

// Memory Pool Sizes
#define MAX_PARTICLES 200
#define MAX_POLYGONS 64
#define MAX_POLY_POINTS 32

// Structs
typedef struct {
    blit_vec2_t pos;
    blit_vec2_t vel;
    uint32_t age;
    uint8_t color;
    bool active;
} space_dust_t;

typedef struct {
    blit_vec2_t velocity;
    blit_vec2_t position;
    float rotation;
    float rotational_velocity;
    blit_vec2_t shape[4];
    int32_t energy;
    unsigned int score;
    bool shot_fired;
    unsigned int t_shot_fired;
    blit_vec2_t shot_origin;
    blit_vec2_t shot_target;
    int32_t shot_charge;
    uint8_t lives;
    bool invincible;
} player_t;

typedef struct {
    float colour_offset;
    blit_vec2_t velocity;
    float rotational_velocity;
    blit_vec2_t origin;
    blit_vec2_t points[MAX_POLY_POINTS];
    uint8_t num_points;
    bool prune;
    uint16_t area;
    bool active;
} polygon_t;

// Globals
static space_dust_t particles[MAX_PARTICLES];
static polygon_t polygons[MAX_POLYGONS];
static player_t player;
static blit_font_t custom_font_struct;
static uint32_t current_time;

// External symbols
extern uint8_t __fb_start;
extern char _flash_end;

// Forward declarations
void init(uint32_t);
int update(uint32_t time);
void render(uint32_t time);
void reset_game();
bool player_reset_or_die();
void explode(blit_vec2_t origin, float factor);

// Game header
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

// Math & Utility Helpers
static float deg2rad(float a) { return a * (PI / 180.0f); }

static int compare_floats(const void *a, const void *b) {
    float fa = *(const float *)a;
    float fb = *(const float *)b;
    return (fa > fb) - (fa < fb);
}

static float random_float_between(float a, float b) {
    float r = (float)rand() / (float)RAND_MAX;
    return a + r * (b - a);
}

uint16_t area_of_polygon(blit_vec2_t *points, uint8_t num_points) {
    if (num_points < 3) return 0;
    blit_vec2_t a = points[num_points - 1];
    float area = 0;
    for (uint8_t i = 0; i < num_points; i++) {
        blit_vec2_t b = points[i];
        area += ((a.x * b.y) - (b.x * a.y)) / 2.0f;
        a = b;
    }
    return (area > 60000 || area < 0) ? 0 : (uint16_t)area;
}

blit_vec2_t centroid_of_polygon(blit_vec2_t *points, uint8_t num_points) {
    blit_vec2_t t = {0, 0};
    if (num_points == 0) return t;
    for (uint8_t i = 0; i < num_points; i++) {
        blit_vec2_add(&t, &points[i]);
    }
    blit_vec2_div_scalar(&t, (float)num_points);
    return t;
}

bool line_segment_intersection(blit_vec2_t *intersection, blit_vec2_t a, blit_vec2_t b, blit_vec2_t c, blit_vec2_t d) {
    blit_vec2_t r = blit_vec2_sub_new(b, a);
    blit_vec2_t s = blit_vec2_sub_new(d, c);
    float rxs = (r.x * s.y) - (r.y * s.x);
    if (fabsf(rxs) < 0.0001f) return false;
    float u = ((c.x - a.x) * r.y - (c.y - a.y) * r.x) / rxs;
    float t = ((c.x - a.x) * s.y - (c.y - a.y) * s.x) / rxs;
    if (u >= 0 && u <= 1 && t >= 0 && t <= 1) {
        if (intersection) *intersection = blit_vec2_add_new(a, blit_vec2_mul_scalar_new(r, t));
        return true;
    }
    return false;
}

void rotate_points(blit_vec2_t *points, uint8_t count, float angle, blit_vec2_t origin) {
    blit_mat3_t t = blit_mat3_identity();
    blit_mat3_t m;
    m = blit_mat3_translation(origin); blit_mat3_mul(&t, &m);
    m = blit_mat3_rotation(-angle); blit_mat3_mul(&t, &m);
    m = blit_mat3_translation(blit_vec2_neg(origin)); blit_mat3_mul(&t, &m);
    for (uint8_t i = 0; i < count; i++) {
        blit_vec2_transform(&points[i], &t);
    }
}

void translate_polygon_points(blit_vec2_t *points, uint8_t count, blit_vec2_t translation) {
    blit_mat3_t t = blit_mat3_translation(translation);
    for (uint8_t i = 0; i < count; i++) {
        blit_vec2_transform(&points[i], &t);
    }
}

// Particle System
void explode(blit_vec2_t origin, float factor) {
    blit_audio_channel_trigger_attack(&blit_channels[2]);
    blit_channels[2].frequency = 800;
    uint8_t count = (uint8_t)((5 + (rand() % 25)) * factor);
    for (uint8_t i = 0; i < count; i++) {
        for (int p = 0; p < MAX_PARTICLES; p++) {
            if (!particles[p].active) {
                float r = (float)(rand() % 360) * PI / 180.0f;
                float v = (50.0f + (rand() % 100)) / 100.0f;
                particles[p].pos = origin;
                particles[p].vel = blit_vec2_init(cosf(r) * v, sinf(r) * v);
                particles[p].color = 100 + rand() % 128;
                particles[p].age = 0;
                particles[p].active = true;
                break;
            }
        }
    }
}

void thrust_particles(blit_vec2_t origin, blit_vec2_t vel) {
    blit_vec2_rotate(&vel, PI);
    for (uint8_t i = 0; i < 10; i++) {
        for (int p = 0; p < MAX_PARTICLES; p++) {
            if (!particles[p].active) {
                float r = ((rand() % 300) - 150) / 5000.0f;
                blit_vec2_t v = vel;
                blit_vec2_rotate(&v, r);
                particles[p].pos = origin;
                particles[p].vel = v;
                particles[p].color = 255;
                particles[p].age = 0;
                particles[p].active = true;
                break;
            }
        }
    }
}

// Gameplay logic
void random_convex_polygon(polygon_t *poly, blit_vec2_t origin, float radius) {
    uint8_t count = (rand() % 7) + 3;
    float angles[MAX_POLY_POINTS];
    origin.x += radius; origin.y += radius;
    for (uint8_t i = 0; i < count; i++) angles[i] = (float)(rand() % 360) * PI / 180.0f;
    qsort(angles, count, sizeof(float), compare_floats);
    poly->num_points = count;
    for (uint8_t i = 0; i < count; i++) {
        blit_vec2_t p = blit_vec2_init(0, -radius);
        blit_vec2_rotate(&p, angles[i]);
        poly->points[i] = blit_vec2_add_new(p, origin);
    }
}

void split_polygon(int poly_idx, blit_vec2_t a, blit_vec2_t b) {
    polygon_t *poly = &polygons[poly_idx];
    blit_vec2_t split_a[MAX_POLY_POINTS], split_b[MAX_POLY_POINTS], split_line_segment[2];
    uint8_t num_a = 0, num_b = 0, num_ls = 0;

    blit_vec2_t last_point = poly->points[poly->num_points - 1];
    for (uint8_t i = 0; i < poly->num_points; i++) {
        blit_vec2_t p = poly->points[i];
        float bside = ((p.x - a.x) * (b.y - a.y)) - ((p.y - a.y) * (b.x - a.x));
        float last_bside = ((last_point.x - a.x) * (b.y - a.y)) - ((last_point.y - a.y) * (b.x - a.x));

        if ((bside > 0) != (last_bside > 0) && fabsf(bside - last_bside) > 0.0001f) {
            blit_vec2_t intersection;
            if (line_segment_intersection(&intersection, last_point, p, a, b)) {
                if (num_a < MAX_POLY_POINTS) split_a[num_a++] = intersection;
                if (num_b < MAX_POLY_POINTS) split_b[num_b++] = intersection;
                if (num_ls < 2) split_line_segment[num_ls++] = intersection;
                explode(intersection, 0.25f);
            }
        }
        if (bside > 0) { if (num_a < MAX_POLY_POINTS) split_a[num_a++] = p; }
        else { if (num_b < MAX_POLY_POINTS) split_b[num_b++] = p; }
        last_point = p;
    }

    if (num_ls == 2) {
        memcpy(poly->points, split_a, num_a * sizeof(blit_vec2_t));
        poly->num_points = num_a;
        poly->origin = centroid_of_polygon(poly->points, poly->num_points);
        poly->area = area_of_polygon(poly->points, poly->num_points);

        blit_vec2_t midpoint = blit_vec2_add_new(split_line_segment[0], split_line_segment[1]);
        blit_vec2_div_scalar(&midpoint, 2.0f);
        blit_vec2_t original_velocity = poly->velocity;

        poly->velocity = blit_vec2_sub_new(poly->origin, midpoint);
        blit_vec2_normalize(&poly->velocity);
        blit_vec2_mul_scalar(&poly->velocity, 0.1f);
        blit_vec2_add(&poly->velocity, &original_velocity);
        poly->rotational_velocity = blit_vec2_angle(&poly->origin, &midpoint) * 0.1f;

        if (poly->area < ASTEROID_MIN_AREA) { player.score += poly->area; poly->prune = true; }

        uint16_t area_b = area_of_polygon(split_b, num_b);
        if (area_b >= ASTEROID_MIN_AREA) {
            for (int i = 0; i < MAX_POLYGONS; i++) {
                if (!polygons[i].active) {
                    polygons[i].active = true;
                    polygons[i].colour_offset = poly->colour_offset;
                    memcpy(polygons[i].points, split_b, num_b * sizeof(blit_vec2_t));
                    polygons[i].num_points = num_b;
                    polygons[i].origin = centroid_of_polygon(polygons[i].points, polygons[i].num_points);
                    polygons[i].velocity = blit_vec2_sub_new(polygons[i].origin, midpoint);
                    blit_vec2_normalize(&polygons[i].velocity);
                    blit_vec2_mul_scalar(&polygons[i].velocity, 0.1f);
                    blit_vec2_add(&polygons[i].velocity, &original_velocity);
                    polygons[i].rotational_velocity = blit_vec2_angle(&polygons[i].origin, &midpoint) * 0.1f;
                    polygons[i].area = area_b;
                    polygons[i].prune = false;
                    break;
                }
            }
        } else {
            player.score += area_b;
            explode(centroid_of_polygon(split_b, num_b), (float)area_b / (float)ASTEROID_MIN_AREA);
        }
    }
}

void reset_game() {
    for (int i = 0; i < MAX_POLYGONS; i++) polygons[i].active = false;
    for (int i = 0; i < ASTEROID_COUNT; i++) {
        polygons[i].active = true;
        float x = random_float_between(0, (float)blit_fb.bounds.w);
        float y = random_float_between(0, (float)blit_fb.bounds.h);
        float r = (float)(rand() % (ASTEROID_MAX_R - ASTEROID_MIN_R)) + ASTEROID_MIN_R;
        polygons[i].colour_offset = random_float_between(0.0f, 1.0f);
        random_convex_polygon(&polygons[i], blit_vec2_init(x, y), r);
        polygons[i].velocity = blit_vec2_init(random_float_between(-0.1f, 0.1f), random_float_between(-0.1f, 0.1f));
        polygons[i].origin = centroid_of_polygon(polygons[i].points, polygons[i].num_points);
        polygons[i].rotational_velocity = random_float_between(-0.002f, 0.002f);
        polygons[i].area = area_of_polygon(polygons[i].points, polygons[i].num_points);
        polygons[i].prune = false;
    }
}

bool player_reset_or_die() {
    bool reset = false;
    player.energy = STARTING_ENERGY;
    if (player.lives == 0) { player.lives = STARTING_LIVES; player.score = 0; reset = true; }
    player.invincible = true;
    player.position = blit_vec2_init(blit_fb.bounds.w / 2.0f, blit_fb.bounds.h / 2.0f);
    player.rotation = 0.0f;
    player.rotational_velocity = 0.0f;
    player.velocity = blit_vec2_init(0, 0);
    return reset;
}

void init(uint32_t unused) {
    (void)unused;
    blit_audio_init();
    blit_set_screen_mode(BLIT_SCREEN_MODE_HIRES);

    // Custom Font setup
    custom_font_struct.char_w = asset_custom_font[5];
    custom_font_struct.char_h = asset_custom_font[6];
    custom_font_struct.spacing_y = asset_custom_font[7];
    custom_font_struct.char_w_variable = asset_custom_font + 8;
    custom_font_struct.data = asset_custom_font + 8 + asset_custom_font[4];

    player.shape[0] = blit_vec2_init(0, -6);
    player.shape[1] = blit_vec2_init(-6, 6);
    player.shape[2] = blit_vec2_init(0, 2);
    player.shape[3] = blit_vec2_init(6, 6);
    player.lives = STARTING_LIVES;

    blit_channels[0].waveforms = BLIT_WAVEFORM_NOISE;
    blit_channels[0].frequency = 4200;
    blit_channels[0].attack_ms = 10;
    blit_channels[0].decay_ms = 1;
    blit_channels[0].sustain = 0xffff;
    blit_channels[0].release_ms = 10;
    blit_channels[0].volume = 4000;

    blit_channels[1].waveforms = BLIT_WAVEFORM_SQUARE | BLIT_WAVEFORM_SINE;
    blit_channels[1].attack_ms = 10;
    blit_channels[1].decay_ms = 500;
    blit_channels[1].sustain = 0;
    blit_channels[1].release_ms = 0;
    blit_channels[1].volume = 3000;

    blit_channels[2].waveforms = BLIT_WAVEFORM_NOISE;
    blit_channels[2].attack_ms = 10;
    blit_channels[2].decay_ms = 500;
    blit_channels[2].sustain = 0;
    blit_channels[2].release_ms = 0;
    blit_channels[2].volume = 8000;

    player_reset_or_die();
    reset_game();
}

int update(uint32_t time) {
    current_time = time;
    blit_vec2_t movement = {0, 0};
    float rotation_speed = PI / 720.0f;
    if (blit_input.buttons.state & BLIT_BUTTON_B) rotation_speed /= 2.0f;

    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_LEFT) player.rotational_velocity += rotation_speed;
    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_RIGHT) player.rotational_velocity -= rotation_speed;

    if (player.energy >= MOVEMENT_COST) {
        bool moving = false;
        if (blit_input.buttons.state & BLIT_BUTTON_DPAD_UP) { movement.y -= 0.03f; moving = true; }
        if (blit_input.buttons.state & BLIT_BUTTON_DPAD_DOWN) { movement.y += 0.03f; moving = true; }
        if (moving) {
            player.energy -= MOVEMENT_COST;
            blit_audio_channel_trigger_attack(&blit_channels[0]);
        } else {
            blit_audio_channel_trigger_release(&blit_channels[0]);
        }
    } else {
        blit_audio_channel_trigger_release(&blit_channels[0]);
    }

    if (blit_input.buttons.pressed & BLIT_BUTTON_A) player.invincible = false;

    if (blit_input.buttons.state & BLIT_BUTTON_A) {
        if (player.energy >= LASER_COST) { player.shot_charge++; player.energy -= LASER_COST; }
        blit_vec2_t shot_offset = {0, -10.0f};
        blit_vec2_rotate(&shot_offset, -player.rotation);
        player.shot_origin = blit_vec2_add_new(player.position, shot_offset);
        blit_vec2_t beam = {0, -(float)player.shot_charge};
        blit_vec2_rotate(&beam, -player.rotation);
        player.shot_target = blit_vec2_add_new(player.shot_origin, beam);
    }

    if (blit_input.buttons.released & BLIT_BUTTON_A && time - player.t_shot_fired > 50) {
        player.shot_fired = true;
        player.t_shot_fired = time;
        blit_channels[1].frequency = 2000;
        blit_audio_channel_trigger_attack(&blit_channels[1]);
        player.shot_charge = 0;
    }

    if (blit_channels[1].frequency > 0) blit_channels[1].frequency *= 0.98f;
    if (blit_channels[2].frequency > 0) blit_channels[2].frequency *= 0.98f;

    blit_vec2_rotate(&movement, -player.rotation);
    blit_vec2_add(&player.velocity, &movement);
    player.velocity = blit_vec2_mul_scalar_new(player.velocity, 0.99f);
    blit_vec2_add(&player.position, &player.velocity);
    player.rotational_velocity *= 0.95f;
    player.rotation += player.rotational_velocity;

    bool player_inside_asteroid = false;
    for (int i = 0; i < MAX_POLYGONS; i++) {
        if (!polygons[i].active) continue;
        uint32_t collisions = 0;
        blit_vec2_t last = polygons[i].points[polygons[i].num_points - 1];
        for (uint8_t p = 0; p < polygons[i].num_points; p++) {
            if (!player.invincible && !player_inside_asteroid && line_segment_intersection(NULL, last, polygons[i].points[p], player.position, blit_vec2_add_new(player.position, blit_vec2_init(1000, 0)))) collisions++;
            if (player.shot_fired && line_segment_intersection(NULL, last, polygons[i].points[p], player.shot_origin, player.shot_target)) {
                if (polygons[i].area <= ASTEROID_MIN_AREA * 2) { player.score += polygons[i].area; polygons[i].prune = true; }
                else split_polygon(i, player.shot_origin, player.shot_target);
            }
            last = polygons[i].points[p];
        }
        if (collisions & 1) player_inside_asteroid = true;
    }
    player.shot_fired = false;
    if (player_inside_asteroid) player.energy -= DAMAGE_COST;

    for (int i = 0; i < MAX_POLYGONS; i++) {
        if (!polygons[i].active) continue;
        if (polygons[i].prune) { explode(polygons[i].origin, (float)polygons[i].area / (float)ASTEROID_MIN_AREA); polygons[i].active = false; continue; }
        polygons[i].rotational_velocity *= 0.9999f;
        blit_vec2_mul_scalar(&polygons[i].velocity, 0.9999f);
        rotate_points(polygons[i].points, polygons[i].num_points, polygons[i].rotational_velocity, polygons[i].origin);
        translate_polygon_points(polygons[i].points, polygons[i].num_points, polygons[i].velocity);
        blit_vec2_add(&polygons[i].origin, &polygons[i].velocity);

        blit_vec2_t offset = {0, 0};
        for (uint8_t p = 0; p < polygons[i].num_points; p++) {
            if (polygons[i].points[p].x > (float)blit_fb.bounds.w - 1) offset.x = fminf(offset.x, (float)blit_fb.bounds.w - 1 - polygons[i].points[p].x);
            else if (polygons[i].points[p].x < 0) offset.x = fmaxf(offset.x, -polygons[i].points[p].x);
            if (polygons[i].points[p].y > (float)blit_fb.bounds.h - 1) offset.y = fminf(offset.y, (float)blit_fb.bounds.h - 1 - polygons[i].points[p].y);
            else if (polygons[i].points[p].y < 0) offset.y = fmaxf(offset.y, -polygons[i].points[p].y);
        }
        if (offset.x != 0) polygons[i].velocity.x *= -1;
        if (offset.y != 0) polygons[i].velocity.y *= -1;
        translate_polygon_points(polygons[i].points, polygons[i].num_points, offset);
        blit_vec2_add(&polygons[i].origin, &offset);
    }

    blit_vec2_t p_offset = {0, 0};
    blit_vec2_t p_shape[4]; memcpy(p_shape, player.shape, sizeof(p_shape));
    translate_polygon_points(p_shape, 4, player.position);
    rotate_points(p_shape, 4, player.rotation, player.position);
    for (int i = 0; i < 4; i++) {
        if (p_shape[i].x > (float)blit_fb.bounds.w - 1) p_offset.x = fminf(p_offset.x, (float)blit_fb.bounds.w - 1 - p_shape[i].x);
        else if (p_shape[i].x < 0) p_offset.x = fmaxf(p_offset.x, -p_shape[i].x);
        if (p_shape[i].y > (float)blit_fb.bounds.h - 1) p_offset.y = fminf(p_offset.y, (float)blit_fb.bounds.h - 1 - p_shape[i].y);
        else if (p_shape[i].y < 0) p_offset.y = fmaxf(p_offset.y, -p_shape[i].y);
    }
    if (p_offset.x != 0) player.velocity.x *= -1;
    if (p_offset.y != 0) player.velocity.y *= -1;
    blit_vec2_add(&player.position, &p_offset);

    if (player.energy < 0) {
        explode(player.position, 1.0f);
        if (player.lives > 0) player.lives--;
        if (player_reset_or_die()) reset_game();
    }
    if (player.energy <= STARTING_ENERGY && player.shot_charge == 0) player.energy += REGEN_ENERGY;
    
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].active) {
            blit_vec2_add(&particles[i].pos, &particles[i].vel);
            particles[i].age += 2;
            if (particles[i].age >= P_MAX_AGE) particles[i].active = false;
        }
    }

    if (player.invincible && time - player.t_shot_fired > 2000) player.invincible = false;

    return 0;
}

void render(uint32_t time) {
    float h = (float)time / (PI * 2.0f) / 50.0f;
    blit_fb.pen = (blit_pen_t){0, 0, 0, 255};
    blit_surface_clear(&blit_fb);

    float energy_pct = (float)player.energy / (float)STARTING_ENERGY;
    if (player.invincible) {
        uint8_t rgb = (uint8_t)((sinf(time / 200.0f) * 70.0f) + 100.0f);
        blit_fb.pen = (blit_pen_t){rgb, rgb, rgb, 255};
    } else if (energy_pct <= WARNING_ENERGY) {
        uint8_t c = (uint8_t)(128.0f + sinf(time / 100.0f) * 127.0f);
        blit_fb.pen = (blit_pen_t){255, c, c, 255};
    } else {
        blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    }

    blit_vec2_t p_shape[4]; memcpy(p_shape, player.shape, sizeof(p_shape));
    translate_polygon_points(p_shape, 4, player.position);
    rotate_points(p_shape, 4, player.rotation, player.position);
    blit_vec2_t last = p_shape[3];
    for (int i = 0; i < 4; i++) {
        blit_surface_line(&blit_fb, blit_point_from_vec2(last), blit_point_from_vec2(p_shape[i]));
        last = p_shape[i];
    }

    for (int i = 0; i < MAX_POLYGONS; i++) {
        if (!polygons[i].active) continue;
        uint16_t area = polygons[i].area > 5000 ? 5000 : polygons[i].area;
        if (area <= ASTEROID_MIN_AREA * 2) blit_fb.pen = blit_hsv_to_rgba(h + polygons[i].colour_offset, 1.0f, 1.0f);
        else { float scale = (float)area / 10000.0f; blit_fb.pen = (blit_pen_t){(uint8_t)((1.0f - scale) * 255), 0, 255, 255}; }
        
        blit_vec2_t l = polygons[i].points[polygons[i].num_points - 1];
        for (uint8_t p = 0; p < polygons[i].num_points; p++) {
            blit_surface_line(&blit_fb, blit_point_from_vec2(l), blit_point_from_vec2(polygons[i].points[p]));
            l = polygons[i].points[p];
        }
    }

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].active) {
            blit_fb.pen = (blit_pen_t){particles[i].color, particles[i].color, particles[i].color, (uint8_t)(P_MAX_AGE - particles[i].age)};
            blit_surface_pixel(&blit_fb, blit_point_from_vec2(particles[i].pos));
        }
    }

    if (time - player.t_shot_fired < 500) {
        uint8_t c = (uint8_t)(255 - ((time - player.t_shot_fired) / 2));
        blit_fb.pen = (blit_pen_t){c, c, c, 255};
        blit_surface_line(&blit_fb, blit_point_from_vec2(player.shot_origin), blit_point_from_vec2(player.shot_target));
    } else if (player.shot_charge > 0) {
        blit_fb.pen = (blit_pen_t){0, 255, 0, 255};
        blit_surface_line(&blit_fb, blit_point_from_vec2(player.shot_origin), blit_point_from_vec2(player.shot_target));
    }

    char buf[32]; snprintf(buf, sizeof(buf), "%u", player.score);
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text(&blit_fb, buf, &custom_font_struct, (blit_point_t){5, 5}, true, BLIT_ALIGN_LEFT);

    blit_vec2_t lives_pos = { (float)blit_fb.bounds.w - (STARTING_LIVES * 18) + 7, 11 };
    for (uint8_t i = 0; i < STARTING_LIVES; i++) {
        blit_vec2_t l_shape[4]; memcpy(l_shape, player.shape, sizeof(l_shape));
        translate_polygon_points(l_shape, 4, lives_pos);
        blit_fb.pen = i < player.lives ? (blit_pen_t){255, 255, 255, 255} : (blit_pen_t){64, 64, 64, 255};
        blit_vec2_t l_last = l_shape[3];
        for (int j = 0; j < 4; j++) {
            blit_surface_line(&blit_fb, blit_point_from_vec2(l_last), blit_point_from_vec2(l_shape[j]));
            l_last = l_shape[j];
        }
        lives_pos.x += 18;
    }

    uint8_t alpha = energy_pct <= WARNING_ENERGY ? (uint8_t)(128.0f + sinf(time / 100.0f) * 127.0f) : 255;
    blit_rect_t rect_e = { 5, blit_fb.bounds.h - 10, (int32_t)((blit_fb.bounds.w - 10) * energy_pct), 5 };
    for (int y = 0; y < rect_e.h; y += 2) {
        blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
        blit_surface_line(&blit_fb, (blit_point_t){rect_e.x, rect_e.y + y}, (blit_point_t){rect_e.x + rect_e.w, rect_e.y + y});
        blit_fb.alpha = alpha;
        blit_fb.pen = (blit_pen_t){(uint8_t)((1.0f - energy_pct) * 255), (uint8_t)(energy_pct * 255), 0, 255};
        blit_surface_line(&blit_fb, (blit_point_t){rect_e.x, rect_e.y + y}, (blit_point_t){rect_e.x + rect_e.w, rect_e.y + y});
        blit_fb.alpha = 255;
    }
}

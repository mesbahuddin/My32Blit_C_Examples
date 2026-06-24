#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "engine/engine.h"
#include "engine/file.h"
#include "utils/logger/logger.h"
#include "assets.h"

// --- Constants ---
#define PI 3.1415926535f
#define EPSILON 0.00000001f

#define NUM_SPRITES 1000
#define NUM_STARS 100
#define SCREEN_WIDTH 160
#define SCREEN_HEIGHT 120
#define OFFSET_TOP 0
#define MAX_SPRAY 100
#define MAX_ENEMIES 10
#define MAX_SPRAY_HEALTH 128.0f
#define VIEW_HEIGHT (SCREEN_HEIGHT - OFFSET_TOP - 24)
#define HORIZON (VIEW_HEIGHT / 2)
#define SPRITE_SCALE ((float)VIEW_HEIGHT / 60.0f)
#define MAP_WIDTH 16
#define MAP_HEIGHT 16
#define MAX_RAY_STEPS 24

// Tile Flags
#define TILE_WALL 1
#define TILE_NO_GRASS 2

// --- Types ---
typedef struct {
    blit_vec2_t position;
    blit_vec2_t velocity;
    float rotation;
    float health;
} entity_t;

typedef struct {
    entity_t e;
    blit_vec2_t direction;
    blit_vec2_t camera;
    float inverse_det;
    bool spraying;
    bool facing;
} player_t;

typedef enum { PLANT = 0, WASP = 1, SPRAY = 2 } sprite_type_t;
typedef enum {
    FULL_TREE = 0,
    MATURE_TREE = 1,
    TALL_SHRUB = 2,
    SHORT_SHRUB = 3,
    TALL_GRASS = 4,
    MID_GRASS = 5,
    SMOL_GRASS = 6,
    ANGRY_WASP = 7,
    BUGSPRAY = 8
} sprite_texture_t;

typedef struct {
    entity_t e;
    uint8_t size;
    sprite_texture_t texture;
    sprite_type_t type;
    uint8_t color;
    float distance;
    bool active;
} sprite_t;

typedef struct {
    blit_point_t position;
    uint8_t brightness;
} star_t;

// --- State ---
static blit_surface_t sprites_world;
static blit_surface_t sprites_wasp_ent;
static blit_surface_t mask_surface;
static uint8_t mask_buffer[SCREEN_WIDTH * SCREEN_HEIGHT];
static uint8_t ram_pixels[160 * 160];
static blit_pen_t ram_palette[64];

static player_t player;
static sprite_t map_sprites[NUM_SPRITES];
static star_t stars[NUM_STARS] HOT_DATA;
static float depth_buffer[SCREEN_WIDTH] HOT_DATA;
static blit_vec2_t ray_cache[SCREEN_WIDTH] HOT_DATA;
static float lut_camera_displacement[SCREEN_WIDTH] HOT_DATA;
static uint32_t current_time;
static uint8_t map_flags[MAP_WIDTH * MAP_HEIGHT];

// Fizzlefade LFSR
static uint32_t death_lfsr = 1;
static const uint16_t death_tap = 0x74b8;

// Map Data
static const uint8_t map_walls_data[] = {
    0x01, 0x02, 0x03, 0x04, 0x03, 0x02, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x01, 0x00, 0x01, 0x02, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x01, 0x00, 0x01,
    0x01, 0x04, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x01, 0x00, 0x01,
    0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x01, 0x00, 0x01,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01, 0x00, 0x01, 0x00, 0x00, 0x01, 0x00, 0x01,
    0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x01, 0x00, 0x01, 0x01, 0x01, 0x01, 0x00, 0x01,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x01,
    0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
};

static const uint8_t map_floor_data[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x01, 0x05, 0x01, 0x00, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00,
    0x00, 0x05, 0x03, 0x04, 0x05, 0x01, 0x01, 0x05, 0x00, 0x01, 0x01, 0x01, 0x01, 0x05, 0x01, 0x00,
    0x00, 0x04, 0x01, 0x05, 0x01, 0x01, 0x05, 0x01, 0x00, 0x05, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00,
    0x00, 0x02, 0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00,
    0x00, 0x03, 0x01, 0x00, 0x04, 0x03, 0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x05, 0x01, 0x00, 0x01, 0x02, 0x01, 0x01, 0x00, 0x01, 0x00, 0x01, 0x05, 0x00, 0x01, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x00, 0x01, 0x00,
    0x00, 0x01, 0x01, 0x00, 0x05, 0x01, 0x01, 0x01, 0x00, 0x01, 0x00, 0x01, 0x04, 0x05, 0x01, 0x00,
    0x00, 0x05, 0x01, 0x00, 0x03, 0x01, 0x01, 0x01, 0x00, 0x05, 0x00, 0x01, 0x01, 0x00, 0x01, 0x00,
    0x00, 0x01, 0x05, 0x01, 0x04, 0x01, 0x01, 0x00, 0x00, 0x01, 0x00, 0x05, 0x01, 0x00, 0x01, 0x00,
    0x00, 0x01, 0x03, 0x00, 0x03, 0x01, 0x05, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00,
    0x00, 0x01, 0x01, 0x01, 0x02, 0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x00, 0x01, 0x00, 0x00,
    0x00, 0x05, 0x01, 0x00, 0x01, 0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x05, 0x01, 0x01, 0x01, 0x00,
    0x00, 0x01, 0x01, 0x00, 0x05, 0x01, 0x01, 0x01, 0x00, 0x05, 0x01, 0x01, 0x00, 0x01, 0x01, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static const blit_rect_t sprite_bounds_ref[9] = {
    {0, 64, 28, 64}, {28, 74, 28, 54}, {56, 94, 28, 34}, {56, 70, 28, 24},
    {48, 65, 8, 8}, {38, 66, 9, 7}, {30, 68, 7, 5}, {0, 0, 64, 64}, {96, 64, 64, 64}
};

static const blit_pen_t cols_a_ref[] = { {0x15, 0x98, 0x5d, 200}, {0x35, 0xA8, 0x3d, 200}, {0x45, 0x88, 0x2d, 200} };
static const blit_pen_t cols_b_ref[] = { {0x00, 0x7f, 0x43, 200}, {0x20, 0x6f, 0x33, 200}, {0x30, 0x8f, 0x23, 200} };

// --- Prototypes ---
void init(uint32_t offset);
int update(uint32_t time);
void render(uint32_t time);
void render_world();
void render_sprites();
void render_sky();
void render_stars();
void blur_mask(uint8_t passes);
void reset_game();
bool get_flag(int x, int y, uint8_t flag);
blit_vec2_t update_position(entity_t *ent, blit_vec2_t move);

// --- Helpers ---
bool get_flag(int x, int y, uint8_t flag) {
    if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) return (flag == TILE_WALL);
    return (map_flags[y * MAP_WIDTH + x] & flag) != 0;
}

static int compare_sprites(const void *a, const void *b) {
    float da = ((const sprite_t *)a)->distance;
    float db = ((const sprite_t *)b)->distance;
    if (!((const sprite_t *)a)->active) return 1;
    if (!((const sprite_t *)b)->active) return -1;
    return (db > da) - (db < da);
}

void get_random_empty_loc(blit_point_t *pos) {
    while (1) {
        pos->x = blit_random() % MAP_WIDTH; pos->y = blit_random() % MAP_HEIGHT;
        if (get_flag(pos->x, pos->y, TILE_NO_GRASS)) continue;
        return;
    }
}

void reset_game() {
    player.e.position = blit_vec2_init(3.5f, 3.5f);
    player.direction = blit_vec2_init(0, -1.0f);
    player.e.rotation = 0.0f;
    player.e.health = 4.0f;
    death_lfsr = 1;

    for (int i = 0; i < NUM_SPRITES; i++) {
        map_sprites[i].active = false;
        map_sprites[i].e.velocity = blit_vec2_init(0, 0);

        if (i < NUM_SPRITES - MAX_ENEMIES - MAX_SPRAY) {
            int tex = blit_random() % 100;
            map_sprites[i].texture = (tex <= 3) ? (sprite_texture_t)tex : (sprite_texture_t)(4 + (tex % 3));
            blit_point_t tp; get_random_empty_loc(&tp);
            float ox = (float)blit_random() / 4294967295.0f;
            float oy = (float)blit_random() / 4294967295.0f;
            map_sprites[i].e.position = blit_vec2_init(tp.x + ox, tp.y + oy);
            map_sprites[i].color = blit_random() % 3;
            map_sprites[i].e.velocity = blit_vec2_init(0, 0);
            map_sprites[i].size = 1;
            map_sprites[i].type = PLANT;
            map_sprites[i].active = true;
        } else if (i < NUM_SPRITES - MAX_SPRAY) {
            map_sprites[i].texture = ANGRY_WASP;
            blit_point_t tp; get_random_empty_loc(&tp);
            map_sprites[i].e.position = blit_vec2_init(tp.x + 0.5f, tp.y + 0.5f);
            map_sprites[i].color = blit_random() % 3;
            map_sprites[i].e.velocity = blit_vec2_init(0, 0);
            map_sprites[i].size = map_sprites[i].color & 1;
            map_sprites[i].type = WASP;
            map_sprites[i].e.health = 4.0f;
            map_sprites[i].e.rotation = (float)(blit_random() % 360) / 360.0f * 2.0f * PI;
            map_sprites[i].active = true;
        } else {
            map_sprites[i].type = SPRAY;
            map_sprites[i].e.health = 0.0f;
            map_sprites[i].active = false;
            map_sprites[i].color = 0;
        }
    }
}

void init(uint32_t offset) {
    (void)offset;
    blit_set_screen_mode(BLIT_SCREEN_MODE_LORES);
    blit_surface_load(&sprites_world, asset_raycaster);
    blit_surface_load(&sprites_wasp_ent, asset_wasp);
    blit_fb.sprites = &sprites_world;

    // Copy spritesheet to RAM so we can modify it
    memcpy(ram_palette, sprites_world.palette, 64 * sizeof(blit_pen_t));
    sprites_world.palette = ram_palette;
    memcpy(ram_pixels, sprites_world.data, sprites_world.bounds.w * sprites_world.bounds.h);
    sprites_world.data = ram_pixels;

    // Paint a circle into the spritesheet for bug spray
    sprites_world.pen = blit_pen_init(0, 0, 0, 16);
    blit_surface_circle(&sprites_world, (blit_point_t){128, 96}, 32);

    blit_surface_init(&mask_surface, mask_buffer, BLIT_FORMAT_M, (blit_size_t){SCREEN_WIDTH, SCREEN_HEIGHT});

    memset(map_flags, 0, sizeof(map_flags));
    for (int i = 0; i < 256; i++) {
        if (map_walls_data[i] > 0) map_flags[i] |= TILE_WALL | TILE_NO_GRASS;
        if (map_floor_data[i] >= 3 && map_floor_data[i] <= 5) map_flags[i] |= TILE_NO_GRASS;
    }

    for (int x = 0; x < SCREEN_WIDTH; x++)
        lut_camera_displacement[x] = (float)(2 * x) / (float)SCREEN_WIDTH - 1.0f;

    for (int i = 0; i < NUM_STARS; i++) {
        stars[i].position = (blit_point_t){blit_random() % 360, blit_random() % (HORIZON / 2)};
        stars[i].brightness = 32 + (blit_random() % 128);
    }

    reset_game();
}

// Collision detection with corner checks
blit_vec2_t update_position(entity_t *ent, blit_vec2_t move) {
    blit_vec2_t size = {0.3f, 0.3f};
    blit_vec2_t result = {0, 0};
    int check_tile = 0;

    if (move.x < 0) {
        int bound = (int)floorf(ent->position.x + move.x - size.x);
        check_tile |= get_flag(bound, (int)floorf(ent->position.y), TILE_WALL) ? TILE_WALL : 0;
        if (move.y > 0)
            check_tile |= get_flag(bound, (int)floorf(ent->position.y - size.y), TILE_WALL) ? TILE_WALL : 0;
        else if (move.y < 0)
            check_tile |= get_flag(bound, (int)floorf(ent->position.y + size.y), TILE_WALL) ? TILE_WALL : 0;
    } else if (move.x > 0) {
        int bound = (int)floorf(ent->position.x + move.x + size.x);
        check_tile |= get_flag(bound, (int)floorf(ent->position.y), TILE_WALL) ? TILE_WALL : 0;
        if (move.y > 0)
            check_tile |= get_flag(bound, (int)floorf(ent->position.y - size.y), TILE_WALL) ? TILE_WALL : 0;
        else if (move.y < 0)
            check_tile |= get_flag(bound, (int)floorf(ent->position.y + size.y), TILE_WALL) ? TILE_WALL : 0;
    }

    if ((check_tile & TILE_WALL) == 0) {
        ent->position.x += move.x;
        result.x = move.x;
    }

    check_tile = 0;

    if (move.y < 0) {
        int bound = (int)floorf(ent->position.y + move.y - size.y);
        check_tile |= get_flag((int)floorf(ent->position.x), bound, TILE_WALL) ? TILE_WALL : 0;
        if (move.x > 0)
            check_tile |= get_flag((int)floorf(ent->position.x - size.x), bound, TILE_WALL) ? TILE_WALL : 0;
        else if (move.x < 0)
            check_tile |= get_flag((int)floorf(ent->position.x + size.x), bound, TILE_WALL) ? TILE_WALL : 0;
    } else if (move.y > 0) {
        int bound = (int)floorf(ent->position.y + move.y + size.y);
        check_tile |= get_flag((int)floorf(ent->position.x), bound, TILE_WALL) ? TILE_WALL : 0;
        if (move.x > 0)
            check_tile |= get_flag((int)floorf(ent->position.x - size.x), bound, TILE_WALL) ? TILE_WALL : 0;
        else if (move.x < 0)
            check_tile |= get_flag((int)floorf(ent->position.x + size.x), bound, TILE_WALL) ? TILE_WALL : 0;
    }

    if ((check_tile & TILE_WALL) == 0) {
        ent->position.y += move.y;
        result.y = move.y;
    }

    return result;
}

void take_screenshot(const char *filename) {
    blit_file_t f = blit_file_open(filename, BLIT_FILE_WRITE);
    if (!f.fh) return;

    uint32_t width = blit_fb.bounds.w;
    uint32_t height = blit_fb.bounds.h;
    uint32_t pixel_data_size = width * height * 3;
    uint32_t file_size = 54 + pixel_data_size;

    uint8_t header[54] = {
        'B', 'M', 
        file_size & 0xFF, (file_size >> 8) & 0xFF, (file_size >> 16) & 0xFF, (file_size >> 24) & 0xFF,
        0, 0, 0, 0,
        54, 0, 0, 0,
        40, 0, 0, 0,
        width & 0xFF, (width >> 8) & 0xFF, (width >> 16) & 0xFF, (width >> 24) & 0xFF,
        height & 0xFF, (height >> 8) & 0xFF, (height >> 16) & 0xFF, (height >> 24) & 0xFF,
        1, 0, 24, 0,
        0, 0, 0, 0,
        pixel_data_size & 0xFF, (pixel_data_size >> 8) & 0xFF, (pixel_data_size >> 16) & 0xFF, (pixel_data_size >> 24) & 0xFF,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    blit_file_write(&f, 0, 54, header);

    uint8_t *row_buf = malloc(width * 3);
    if (!row_buf) {
        blit_file_close(&f);
        return;
    }

    for (int y = height - 1; y >= 0; y--) {
        for (uint32_t x = 0; x < width; x++) {
            uint16_t p = ((uint16_t *)blit_fb.data)[y * width + x];
            uint8_t r5 = (p >> 11) & 0x1F;
            uint8_t g6 = (p >> 5) & 0x3F;
            uint8_t b5 = p & 0x1F;
            
            uint8_t r = (r5 << 3) | (r5 >> 2);
            uint8_t g = (g6 << 2) | (g6 >> 4);
            uint8_t b = (b5 << 3) | (b5 >> 2);
            
            row_buf[x * 3 + 0] = b;
            row_buf[x * 3 + 1] = g;
            row_buf[x * 3 + 2] = r;
        }
        blit_file_write(&f, 54 + (height - 1 - y) * width * 3, width * 3, row_buf);
    }

    free(row_buf);
    blit_file_close(&f);
}

FAST_CODE int update(uint32_t time) {
    current_time = time;
    static uint32_t last_spray = 0;

    if (player.e.health <= 0) {
        if (blit_input.buttons.pressed & BLIT_BUTTON_A) reset_game();
        return 0;
    }

    blit_vec2_t move = {0, 0};
    float joystick_deadzone = 0.1f;

    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_UP)
        move.x = 0.02f;
    else if (blit_input.buttons.state & BLIT_BUTTON_DPAD_DOWN)
        move.x = -0.02f;
    else if (fabsf(blit_input.joystick.y) > joystick_deadzone)
        move.x = -blit_input.joystick.y * 0.02f;

    blit_vec2_t rmove = {
        move.x * player.direction.x - move.y * player.direction.y,
        move.x * player.direction.y + move.y * player.direction.x
    };

    player.e.velocity = update_position(&player.e, rmove);

    if (blit_input.buttons.state & BLIT_BUTTON_DPAD_LEFT) {
        player.facing = false;
        player.e.rotation -= 0.02f;
    } else if (blit_input.buttons.state & BLIT_BUTTON_DPAD_RIGHT) {
        player.facing = true;
        player.e.rotation += 0.02f;
    } else if (fabsf(blit_input.joystick.x) > joystick_deadzone) {
        player.e.rotation += blit_input.joystick.x * 0.02f;
        player.facing = blit_input.joystick.x > 0;
    }

    player.direction = blit_vec2_init(0, -1.0f);
    blit_vec2_rotate(&player.direction, player.e.rotation);
    blit_vec2_normalize(&player.direction);

    if (blit_input.buttons.state & BLIT_BUTTON_A) {
        player.spraying = true;

        if (time - last_spray > 50) {
            blit_vec2_t spray_offset = {0.1f, 0.0f};
            blit_vec2_rotate(&spray_offset, player.e.rotation);

            for (int i = 0; i < NUM_SPRITES; i++) {
                if (map_sprites[i].type == SPRAY && !map_sprites[i].active) {
                    blit_vec2_t pos_offset = blit_vec2_mul_scalar_new(player.direction, 0.1f);
                    map_sprites[i].e.position = blit_vec2_add_new(
                        blit_vec2_add_new(player.e.position, pos_offset), spray_offset);
                    map_sprites[i].texture = BUGSPRAY;
                    map_sprites[i].e.velocity = blit_vec2_add_new(
                        blit_vec2_mul_scalar_new(player.direction, 0.01f), player.e.velocity);
                    map_sprites[i].e.health = MAX_SPRAY_HEALTH;
                    map_sprites[i].active = true;
                    last_spray = time;
                    break;
                }
            }
        }
    } else {
        player.spraying = false;
    }

    for (int i = 0; i < NUM_SPRITES; i++) {
        if (!map_sprites[i].active) continue;

        if (map_sprites[i].type == SPRAY) {
            map_sprites[i].e.health -= 1.0f;
            if (map_sprites[i].e.health < 0.0f) {
                map_sprites[i].e.health = 0.0f;
                map_sprites[i].active = false;
            } else {
                update_position(&map_sprites[i].e, map_sprites[i].e.velocity);
            }
        } else if (map_sprites[i].type == WASP) {
            blit_vec2_t to_player = blit_vec2_sub_new(player.e.position, map_sprites[i].e.position);
            float dist = blit_vec2_length(&to_player);

            if (dist < 0.3f)
                player.e.health -= 0.01f;

            // Wasp AI
            float angle = atan2f(map_sprites[i].e.position.y - player.e.position.y,
                                 map_sprites[i].e.position.x - player.e.position.x);
            angle = (2.0f * PI) - angle;
            if (angle > map_sprites[i].e.rotation) map_sprites[i].e.rotation += 0.005f;
            if (angle < map_sprites[i].e.rotation) map_sprites[i].e.rotation -= 0.005f;
            while (map_sprites[i].e.rotation < 0.0f) map_sprites[i].e.rotation += 2.0f * PI;
            while (map_sprites[i].e.rotation > 2.0f * PI) map_sprites[i].e.rotation -= 2.0f * PI;

            blit_vec2_normalize(&to_player);
            blit_vec2_t wasp_move = blit_vec2_mul_scalar_new(to_player, 0.003f);

            // Boids-like wasp avoidance
            for (int j = 0; j < NUM_SPRITES; j++) {
                if (!map_sprites[j].active) continue;
                if (map_sprites[j].type == WASP &&
                    (map_sprites[i].e.position.x != map_sprites[j].e.position.x ||
                     map_sprites[i].e.position.y != map_sprites[j].e.position.y)) {
                    blit_vec2_t d = blit_vec2_sub_new(map_sprites[i].e.position, map_sprites[j].e.position);
                    float dl = blit_vec2_length(&d);
                    if (fabsf(dl) < 1.0f) {
                        blit_vec2_normalize(&d);
                        wasp_move.x += d.x * 0.003f;
                        wasp_move.y += d.y * 0.003f;
                    }
                } else if (map_sprites[j].type == SPRAY) {
                    blit_vec2_t d = blit_vec2_sub_new(map_sprites[i].e.position, map_sprites[j].e.position);
                    float dl = blit_vec2_length(&d);
                    if (fabsf(dl) < 1.0f) {
                        map_sprites[i].e.health -= 0.01f;
                        if (map_sprites[i].e.health < 0.0f) {
                            map_sprites[i].e.health = 0.0f;
                            map_sprites[i].active = false;
                        }
                    }
                }
            }

            if (map_sprites[i].active)
                update_position(&map_sprites[i].e, wasp_move);
        }
    }
    return 0;
}

FAST_CODE void render_sky() {
    blit_fb.pen = (blit_pen_t){12, 33, 52, 255};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){0, 0, SCREEN_WIDTH, OFFSET_TOP + HORIZON});

    blit_fb.sprites = &sprites_world;

    for (int x = 0; x < SCREEN_WIDTH; x++) {
        blit_vec2_t ry = ray_cache[x];
        float r = atan2f(ry.x, ry.y);
        r = (r > 0.0f ? r : (2.0f * PI + r)) * 360.0f / (2.0f * PI);

        blit_point_t uv = {24 + ((int)(r * 3.0f) % 16), 160 - 32};

        int fade_val = (int)r - 120;
        if (fade_val < -120) fade_val = -120;
        if (fade_val > 120) fade_val = 120;
        if (fade_val < 0) fade_val = -fade_val;
        uint8_t fade = (uint8_t)(fade_val + 60);

        blit_fb.alpha = 255 - fade;
        blit_surface_stretch_blit_vspan(&blit_fb, &sprites_world, uv, 32,
            (blit_point_t){x, 0}, HORIZON + OFFSET_TOP);
    }
    blit_fb.alpha = 255;
}

FAST_CODE void render_stars() {
    float r = atan2f(player.direction.x, player.direction.y);
    r = (r > 0.0f ? r : (2.0f * PI + r)) * 360.0f / (2.0f * PI);

    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};

    for (int i = 0; i < NUM_STARS; i++) {
        if ((180 - (int)fabsf(fabsf(r - stars[i].position.x) - 180)) < 45) {
            int x = (int)r - stars[i].position.x + 180;
            x = x % 360;
            x -= 180;
            x = 80 + (int)((x / 45.0f) * 80.0f);
            blit_fb.alpha = stars[i].brightness;
            blit_surface_pixel(&blit_fb, (blit_point_t){x, stars[i].position.y * 2});
        }
    }
    blit_fb.alpha = 255;
}

FAST_CODE void render_world() {
#ifdef AMBIENT_OCCLUSION
    int last_side = -1;
    float last_wall_distance = 0;
    blit_point_t last_map_loc = {-1, -1};
#endif

    for (int x = 0; x < SCREEN_WIDTH; x++) {
        blit_vec2_t ry = ray_cache[x];
        int mx = (int)player.e.position.x;
        int my = (int)player.e.position.y;

        blit_vec2_t dd = {fabsf(1.0f / ry.x), fabsf(1.0f / ry.y)};
        blit_vec2_t sd;
        int sx, sy;

        if (ry.x < 0) { sx = -1; sd.x = (player.e.position.x - mx) * dd.x; }
        else { sx = 1; sd.x = (mx + 1.0f - player.e.position.x) * dd.x; }
        if (ry.y < 0) { sy = -1; sd.y = (player.e.position.y - my) * dd.y; }
        else { sy = 1; sd.y = (my + 1.0f - player.e.position.y) * dd.y; }

        int side = 0;
        bool hit = false;
        for (int i = 0; i < MAX_RAY_STEPS; i++) {
            if (sd.x < sd.y) { sd.x += dd.x; mx += sx; side = 0; }
            else { sd.y += dd.y; my += sy; side = 1; }
            if (get_flag(mx, my, TILE_WALL)) { hit = true; break; }
        }

        if (hit) {
            float pd;
            if (side == 0)
                pd = ((float)mx - player.e.position.x + (1 - sx) / 2.0f) / ry.x;
            else
                pd = ((float)my - player.e.position.y + (1 - sy) / 2.0f) / ry.y;

            float wx;
            if (side == 0)
                wx = player.e.position.y + pd * ry.y;
            else
                wx = player.e.position.x + pd * ry.x;
            wx -= floorf(wx);

            int h = (int)((float)HORIZON / pd);
            int start_y = HORIZON - h;
            int end_y = HORIZON + h;

            depth_buffer[x] = pd;

            // Ambient occlusion mask calculation
            int width = h / 8;
            if (width < 1) width = 1;

#ifdef AMBIENT_OCCLUSION
            float line_distance = fabsf(pd - last_wall_distance);

            if (x > 0 && side != last_side && line_distance < 0.5f &&
                !(mx == last_map_loc.x && my == last_map_loc.y)) {
                for (int c = x - width; c < x + width; c++) {
                    int alpha = (abs(x - c) * 160) / width;
                    uint8_t mask_val = 160 - alpha;
                    for (int r = start_y; r < end_y; r++) {
                        int yr = r + OFFSET_TOP;
                        if (c >= 0 && c < SCREEN_WIDTH && yr >= 0 && yr < SCREEN_HEIGHT) {
                            uint8_t *dst = mask_buffer + yr * SCREEN_WIDTH + c;
                            if (mask_val > *dst) *dst = mask_val;
                        }
                    }
                }
            } else {
                for (int r = end_y - width; r < end_y + width; r++) {
                    int alpha = (abs(end_y - r) * 160) / width;
                    uint8_t mask_val = 160 - alpha;
                    int yr = r + OFFSET_TOP;
                    if (yr >= 0 && yr < SCREEN_HEIGHT) {
                        uint8_t *dst = mask_buffer + yr * SCREEN_WIDTH + x;
                        if (mask_val > *dst) *dst = mask_val;
                    }
                }
            }

            last_side = side;
            last_wall_distance = pd;
            last_map_loc = (blit_point_t){mx, my};
#endif

            // Draw wall texture
            uint8_t ti = map_walls_data[my * MAP_WIDTH + mx] - 1;
            blit_point_t uv = {(int)(wx * 32.0f) + ti * 32, 0};
            blit_surface_stretch_blit_vspan(&blit_fb, &sprites_world, uv, 32,
                (blit_point_t){x, start_y + OFFSET_TOP}, end_y - start_y);

            // Distance fog overlay for walls
            float wall_distance = pd / (float)MAX_RAY_STEPS;
            uint8_t alpha = (uint8_t)(wall_distance * 255.0f);
            blit_fb.pen = (blit_pen_t){0, 0, 0, alpha};
            blit_surface_v_span(&blit_fb, (blit_point_t){x, start_y + OFFSET_TOP}, end_y - start_y);

            // Floor calculation
            blit_vec2_t floor_wall = {(float)mx, (float)my};
            if (side == 0 && ry.x > 0) {
                floor_wall.y += wx;
            } else if (side == 0 && ry.x < 0) {
                floor_wall.x += 1.0f;
                floor_wall.y += wx;
            } else if (side == 1 && ry.y > 0) {
                floor_wall.x += wx;
            } else {
                floor_wall.x += wx;
                floor_wall.y += 1.0f;
            }

            // Draw floor pixels directly into 16-bit RGB565 buffer with distance fog
            uint16_t *fb = (uint16_t *)blit_fb.data;
            uint8_t *spr = (uint8_t *)sprites_world.data;

            for (int y = end_y + 1; y < VIEW_HEIGHT + 1; y++) {
                float distance = (float)VIEW_HEIGHT / (2.0f * y - VIEW_HEIGHT);
                float weight = distance / pd;

                blit_vec2_t cur = {
                    weight * floor_wall.x + (1.0f - weight) * player.e.position.x,
                    weight * floor_wall.y + (1.0f - weight) * player.e.position.y
                };

                int ftx = (int)((cur.x - floorf(cur.x)) * 32.0f);
                int fty = (int)((cur.y - floorf(cur.y)) * 32.0f);
                int fx = (int)cur.x;
                int fy = (int)cur.y;
                if (fx < 0 || fx >= MAP_WIDTH || fy < 0 || fy >= MAP_HEIGHT) continue;
                int ft = map_floor_data[fy * MAP_WIDTH + fx] - 1;

                int si = ft * 32 + ftx + (32 + fty) * sprites_world.bounds.w;
                uint8_t idx = spr[si];
                blit_pen_t fragment_c = sprites_world.palette[idx];

                // Apply distance fog (1.0 - floor_distance)
                float floor_distance = distance / (float)MAX_RAY_STEPS;
                float fog_factor = 1.0f - floor_distance;
                if (fog_factor < 0.0f) fog_factor = 0.0f;
                
                fragment_c.r = (uint8_t)(fragment_c.r * fog_factor);
                fragment_c.g = (uint8_t)(fragment_c.g * fog_factor);
                fragment_c.b = (uint8_t)(fragment_c.b * fog_factor);

                // Pack RGB888 into RGB565
                uint16_t color_565 = ((fragment_c.r >> 3) << 11) | ((fragment_c.g >> 2) << 5) | (fragment_c.b >> 3);
                fb[(y - 1 + OFFSET_TOP) * blit_fb.bounds.w + x] = color_565;
            }
        }
    }
}

FAST_CODE void render_sprites() {
    for (int i = 0; i < NUM_SPRITES; i++) {
        if (!map_sprites[i].active) continue;
        blit_vec2_t d = blit_vec2_sub_new(map_sprites[i].e.position, player.e.position);
        map_sprites[i].distance = d.x * d.x + d.y * d.y;
    }

    qsort(map_sprites, NUM_SPRITES, sizeof(sprite_t), compare_sprites);

    blit_fb.clip = (blit_rect_t){0, 0, SCREEN_WIDTH, VIEW_HEIGHT + OFFSET_TOP};

    for (int i = 0; i < NUM_SPRITES; i++) {
        if (!map_sprites[i].active) continue;

        blit_rect_t bounds = sprite_bounds_ref[map_sprites[i].texture];
        int sprite_width, sprite_height;
        float factor = 1.0f;

        float max_distance;
        if (map_sprites[i].texture == FULL_TREE || map_sprites[i].texture == MATURE_TREE)
            max_distance = MAX_RAY_STEPS;
        else if (map_sprites[i].type == WASP)
            max_distance = MAX_RAY_STEPS * 2;
        else
            max_distance = MAX_RAY_STEPS / 2;

        if (map_sprites[i].distance >= max_distance * max_distance)
            continue;

        blit_vec2_t rel = blit_vec2_sub_new(map_sprites[i].e.position, player.e.position);
        float tx = player.inverse_det * (player.direction.y * rel.x - player.direction.x * rel.y);
        float ty = player.inverse_det * (-player.camera.y * rel.x + player.camera.x * rel.y);

        if (ty <= 0.01f) continue;

        if (map_sprites[i].type == SPRAY) {
            factor = 1.0f - (map_sprites[i].e.health / MAX_SPRAY_HEALTH);
            sprite_height = abs((int)(bounds.h * factor * factor / ty));
            sprite_width = sprite_height;
        } else {
            sprite_height = abs((int)(bounds.h * SPRITE_SCALE / ty));
            sprite_width = (int)((float)bounds.w / (float)bounds.h * sprite_height);
        }

        int screen_x = (int)((SCREEN_WIDTH / 2) * (1 + tx / ty));
        int screen_y = HORIZON + (int)(HORIZON / ty);

        int dsx = screen_x - sprite_width / 2;
        int dsy = screen_y - sprite_height;

        if (map_sprites[i].type == SPRAY)
            dsy -= (int)(43.0f / ty);

        int clip_x = dsx < 0 ? 0 : dsx;
        int clip_w = (dsx + sprite_width > SCREEN_WIDTH) ? (SCREEN_WIDTH - clip_x) : (dsx + sprite_width - clip_x);

        bool start = true;
        int end = clip_x + clip_w;
        for (int xx = clip_x; xx < end; xx++) {
            if (ty > depth_buffer[xx]) {
                if (start) { clip_x++; clip_w--; }
                else { clip_w -= end - xx; break; }
            } else {
                start = false;
            }
        }

        uint8_t transform = 0;
        if (map_sprites[i].type == WASP) {
            float angle = atan2f(map_sprites[i].e.position.y - player.e.position.y,
                                 map_sprites[i].e.position.x - player.e.position.x);
            angle += map_sprites[i].e.rotation;
            angle -= 22.5f * PI / 180.0f;
            while (angle < 0) angle += 2.0f * PI;
            while (angle > 2.0f * PI) angle -= 2.0f * PI;
            angle *= 180.0f / PI;
            int facing = ((360 - (int)angle) + 22) / 45;
            if (facing > 4) {
                facing = 4 - (facing - 4);
                transform = BLIT_TRANSFORM_HORIZONTAL;
            }
            if (facing < 0) facing = 0;
            bounds.x = facing * 64;
            map_sprites[i].size = !map_sprites[i].size;
            bounds.y = map_sprites[i].size * 64;
        }

        if (clip_w > 0 && bounds.w > 0 && sprite_width > 0) {
            blit_fb.sprites = (map_sprites[i].type == WASP) ? &sprites_wasp_ent : &sprites_world;

            if (map_sprites[i].type == PLANT) {
                blit_fb.sprites->palette[11] = cols_a_ref[map_sprites[i].color];
                blit_fb.sprites->palette[12] = cols_b_ref[map_sprites[i].color];
            } else if (map_sprites[i].type == SPRAY) {
                blit_fb.alpha = 128 - (uint8_t)(128.0f * factor);
            }

            blit_fb.clip = (blit_rect_t){clip_x, 0, clip_w, VIEW_HEIGHT + OFFSET_TOP};
            blit_surface_stretch_blit(&blit_fb, blit_fb.sprites, bounds,
                (blit_rect_t){dsx, dsy + OFFSET_TOP, sprite_width, sprite_height}, transform);

            if (map_sprites[i].type == PLANT) {
                blit_fb.sprites->palette[11] = (blit_pen_t){0x15, 0x98, 0x5d, 200};
                blit_fb.sprites->palette[12] = (blit_pen_t){0x00, 0x7f, 0x43, 200};
            } else if (map_sprites[i].type == SPRAY) {
                blit_fb.alpha = 255;
            }
        }
    }

    blit_fb.clip = (blit_rect_t){0, 0, SCREEN_WIDTH, VIEW_HEIGHT + OFFSET_TOP};
    blit_fb.sprites = &sprites_world;
}

FAST_CODE void blur_mask(uint8_t passes) {
    for (uint8_t pass = 0; pass < passes; pass++) {
        for (int y = 0; y < SCREEN_HEIGHT; y++) {
            uint8_t *p = mask_buffer + y * SCREEN_WIDTH;
            uint8_t last = *p;
            p++;
            for (int x = 1; x < SCREEN_WIDTH - 1; x++) {
                *p = (*(p + 1) + last + *p + *p) >> 2;
                last = *p;
                p++;
            }
        }
    }

    for (uint8_t pass = 0; pass < passes; pass++) {
        for (int x = 0; x < SCREEN_WIDTH; x++) {
            uint8_t *p = mask_buffer + x;
            uint8_t last = *p;
            p += SCREEN_WIDTH;
            for (int y = 1; y < SCREEN_HEIGHT - 1; y++) {
                *p = (*(p + SCREEN_WIDTH) + last + *p + *p) >> 2;
                last = *p;
                p += SCREEN_WIDTH;
            }
        }
    }
}

void render(uint32_t time) {
    if (player.e.health <= 0) {
        blit_fb.alpha = 255;
        blit_fb.pen = (blit_pen_t){255, 0, 0, 255};
        // Fizzlefade death screen
        for (int i = 0; i < 50; i++) {
            uint16_t fx = death_lfsr & 0x00ff;
            uint16_t fy = (death_lfsr & 0x7f00) >> 8;
            uint8_t lsb = death_lfsr & 1;
            death_lfsr >>= 1;
            if (lsb) death_lfsr ^= death_tap;
            blit_point_t ff = {fx - 1, fy};
            if (ff.x >= 0 && ff.x < SCREEN_WIDTH && ff.y >= 0 && ff.y < SCREEN_HEIGHT)
                blit_surface_pixel(&blit_fb, ff);
        }
        blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
        blit_surface_text(&blit_fb, "You Died!", &blit_minimal_font,
            (blit_point_t){80, 60}, true, BLIT_ALIGN_CENTER_CENTER);
        return;
    }

    // Update camera plane
    player.camera = blit_vec2_init(-player.direction.y, player.direction.x);
    player.inverse_det = 1.0f / (player.camera.x * player.direction.y - player.direction.x * player.camera.y);

    // Cache ray directions
    for (int i = 0; i < SCREEN_WIDTH; i++) {
        ray_cache[i].x = player.direction.x + player.camera.x * lut_camera_displacement[i];
        ray_cache[i].y = player.direction.y + player.camera.y * lut_camera_displacement[i];
    }

#ifdef AMBIENT_OCCLUSION
    // Clear mask
    memset(mask_buffer, 0, sizeof(mask_buffer));
#endif

    blit_fb.alpha = 255;

    render_sky();
    render_stars();

    blit_fb.clip = (blit_rect_t){0, 0, SCREEN_WIDTH, OFFSET_TOP + VIEW_HEIGHT};
    render_world();

#ifdef AMBIENT_OCCLUSION
    blur_mask(1);
    
    // Draw ambient occlusion shadows using the mask
    uint16_t *fb = (uint16_t *)blit_fb.data;
    for (int y = 0; y < VIEW_HEIGHT + OFFSET_TOP; y++) {
        for (int x = 0; x < SCREEN_WIDTH; x++) {
            uint8_t mask_val = mask_buffer[y * SCREEN_WIDTH + x];
            if (mask_val > 0) {
                // Dim the pixel by mask_val/256
                uint16_t bg = fb[y * SCREEN_WIDTH + x];
                uint8_t r = (bg >> 11) & 0x1F; r = (r << 3) | (r >> 2);
                uint8_t g = (bg >> 5) & 0x3F; g = (g << 2) | (g >> 4);
                uint8_t b = bg & 0x1F; b = (b << 3) | (b >> 2);
                
                uint8_t factor = 255 - mask_val;
                r = (r * factor) >> 8;
                g = (g * factor) >> 8;
                b = (b * factor) >> 8;
                
                fb[y * SCREEN_WIDTH + x] = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
            }
        }
    }
#endif

    render_sprites();

    blit_fb.clip = (blit_rect_t){0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};

    // --- FPS COUNTER ---
    static uint32_t last_fps_update = 0;
    static int frames = 0;
    static char fps_text[16] = "FPS: --";
    frames++;
    if (time - last_fps_update > 1000) {
        snprintf(fps_text, sizeof(fps_text), "%d FPS", frames);
        frames = 0;
        last_fps_update = time;
    }
    blit_fb.pen = (blit_pen_t){0, 0, 0, 180};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){SCREEN_WIDTH - 40, 1, 39, 10});
    blit_fb.pen = (blit_pen_t){255, 255, 255, 255};
    blit_surface_text(&blit_fb, fps_text, &blit_minimal_font, (blit_point_t){SCREEN_WIDTH - 20, 5}, true, BLIT_ALIGN_CENTER_CENTER);

    // Draw bug spray indicator with bob
    blit_fb.sprites = &sprites_world;
    int bob = OFFSET_TOP + (int)(sinf((player.e.position.x + player.e.position.y) * 4.0f) * 3.0f);
    blit_rect_t spray_rect = player.spraying ?
        (blit_rect_t){8, 16, 3, 4} : (blit_rect_t){5, 16, 3, 4};
    blit_surface_blit_sprite_rect(&blit_fb, spray_rect,
        (blit_point_t){SCREEN_WIDTH - 48, VIEW_HEIGHT - 30 + bob}, 0);

    // Draw HUD background
    blit_fb.pen = (blit_pen_t){37, 36, 46, 255};
    blit_surface_fill_rect(&blit_fb, (blit_rect_t){0, SCREEN_HEIGHT - 24, SCREEN_WIDTH, 24});
    for (int x = 0; x < SCREEN_WIDTH / 8; x++)
        blit_surface_sprite(&blit_fb, 340, (blit_point_t){x * 8, SCREEN_HEIGHT - 24}, 0);

    // Draw hearts
    for (int x = 0; x < 4; x++)
        blit_surface_sprite(&blit_fb, x >= (int)player.e.health ? 322 : 321,
            (blit_point_t){32 + x * 10, SCREEN_HEIGHT - 16}, 0);

    // Draw DOOM guy
    blit_surface_blit_sprite_rect(&blit_fb, (blit_rect_t){11, 16, 3, 4},
        (blit_point_t){0, SCREEN_HEIGHT - 32},
        player.facing ? BLIT_TRANSFORM_HORIZONTAL : 0);

    if (blit_input.buttons.pressed & BLIT_BUTTON_X) {
        take_screenshot("raycaster.bmp");
    }
}

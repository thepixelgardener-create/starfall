#pragma once
#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL.h>
#include <GL/gl.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { RING_SLOTS = 3 };

// The game passes only render data, in units of one ship cell across.
// A vertical cell is two units high. All scene coordinates grow downwards.
typedef struct {
    int width, height, phase, sector, score, best, lives, shield, gun, bombs;
    int sound, sound_notice, notice, boss, step, ready, music, effects, mix;
    int combo, boss_armor, boss_parts, medals, best_sector;
    int difficulty, upgrades, demo, record, bosses, chain, best_chain;
    int reduced_motion, motion_notice, toast_seq;
    // Packed boss-part bars (up to 4): bits 0..2 kind (1..4), bit 3 alive, bit 4 hurt, bits 8..15 hp% (0..100).
    int part0, part1, part2, part3;
    // 4-faction campaign & Graze -> Overdrive telemetry.
    int faction, sky_theme, overdrive, overdrive_left, grazes, start_faction;
    // Earned ship capacities, credits, tactical bomb state, 6-system bay ranks, and post-pickup delta flash.
    int max_lives, max_shield, max_gun, max_bombs, credits, bomb_cd, bomb_radius;
    int upgrades2, upg_afford, change_stat, change_left, sector_event;
    int soundtrack, ost_notice, gun_boost, hangar_used;
    int run_mode, over_flags, replay_total, replay_meta;
    float time, progress, warp, flash, shake, pan, damage;
    // `time` stands still with the world; `clock` never does. `panel` is how far a menu has
    // opened, and `chain_left` what is left of the time to add to a chain, both from 0 to 1.
    float clock, panel, chain_left, dust_offset;
} FrameData;
typedef struct {
    float x, y, scale, yaw, pitch, roll, hit, mesh, r, g, b, glow;
} Instance;
typedef struct {
    float x, y, w, h, r, g, b, power, kind, angle, age, seed;
} Particle;
typedef struct {
    float x, y;
    int kind, value;
} Marker;
typedef struct {
    int key, down, x, y;
} Input;
static_assert(sizeof(FrameData) == 300 && sizeof(Instance) == 48 && sizeof(Particle) == 48 &&
                  sizeof(Input) == 16 && sizeof(Marker) == 16,
              "Blood video ABI mismatch");
typedef struct {
    int w, h;                          // physical drawable size
    float left, top, wide, tall, unit; // playable rectangle and pixels per world unit
    int style, density, info, phase, demo, title_hover, cat_hover, ready, over_flags;
    Uint64 view_until; // tells of a change to the view until then
    float fps, gpu_ms;
} Display;
extern Display screen;
extern bool diagnostic;
bool renderer_open(void);
void renderer_close(void);
void draw_hud(int ring_slot, const FrameData *s, const char *sector, const char *wave, const char *notice,
              const char *news, const char *change, const Instance *objects, size_t count, const Marker *marks,
              size_t total);
// Score, sector and gauges get a second line in narrow windows.
static inline bool compact_for(float w, float h) { return w < 840 && h * 3 > w; }
static inline bool compact_hud(void) { return compact_for(screen.w, screen.h); }
static inline float header_for(float w, float h) {
    return compact_for(w, h) ? fminf(h * .15f, w * .123f) : fminf(h * .115f, w * .046f);
}
static inline float header_height(void) { return header_for(screen.w, screen.h); }
float replay_footer(float w, float h);
void build_letters(GLuint texture);
void viewport_fit(int width, int height, bool replay);
void present(void);
GLuint program(const char *vert, const char *frag);
GLuint compute_program(const char *src);
void stream_copy(void *dst, const void *src, size_t bytes);
bool hud_open(void);
void hud_close(void);
void pad_update_rumble(const FrameData *s);
void sf_reset_rumble(void);
void sf_set_display(int style, int density);
void sf_get_display(int *style, int *density);
typedef struct {
    float x, y, w, h;
} HudRect;
int sf_play_width(void);
int sf_hangar_is_portrait(int w, int h);
int sf_hangar_slot(int w, int h, float px, float py);
void sf_hangar_part_boxes(int w, int h, HudRect boxes[6]);
int sf_title_slot(int w, int h, float px, float py);
int sf_over_slot(int w, int h, float px, float py);
int sf_replay_slot(int w, int h, float px, float py);
int sf_replay_scrub(int w, int h, float px);
int sf_catalog_slot(int w, int h, float px, float py);

#include "gfx.h"
#include "game.h"
#define MAX_ANIMATED_SPRITES 50
#define ANIMATED_SPRITE_BYTES 0x20
#define SPRITE_USE_FIRST_FRAME 0x10
#define SPRITE_FIRST_FRAME_HOLD 0x3e80
#define SPRITE_ANIMATION_DELAY_SHIFT 4
#define SPRITE_FOLLOW_RACKET_SHIFT 3
#define SPRITE_SIGNALS_BONUS_SHIFT 2
#define SPRITE_CHECK_SCREEN_BOUNDS_SHIFT 1
#define SPRITE_CULL_RIGHT_LIMIT 0x150
#define SPRITE_CULL_BOTTOM_LIMIT 0xd8
#define SPRITE_CULL_MARGIN 0x10

unsigned char spell_slots[8];
struct FallingSpell falling_spells[24];
unsigned char front_page_bufs[5120];
unsigned char back_page_queue[5120];
struct SpriteDrawCommand sprite_commands[256];
int remaining_brick_count;
struct TimedLevelChange *timed_change_cursor;
struct BrickCell *cell_cursor;
int sprite_instance_count;
/* Animated sprite records and frame updates. */
typedef unsigned int size_t;
extern int projectile_index;
extern int enemy_projectile_count;
extern int remaining_level_time;
extern int total_level_time;
extern int last_displayed_time;
extern int temp;
extern int sprite_removal_index;
extern int current_ball_count;
extern int game_ball_slot;
extern struct AuxiliaryProjectile *bolt_cursor;
extern struct GameBall *current_ball_pointer;
extern struct GameBall game_balls[MAX_GAME_BALLS];
extern void move_auxiliary_projectiles(void);
extern void draw_animated_sprites(void);
extern void update_game_balls(void);
extern void set_mouse_bounds(int, int, int, int);
extern void move_mouse_to(int, int);
struct PlayerShot player_shot_records[12];
struct BrickCell brick_code_map[288];
struct EnemyProjectile moving_target_records[8];
int brick_x_index;
int brick_y_index;
int portal_start_x;
int portal_y_source;
int portal_exit_xpos;
struct AnimatedSprite *sprite_current;
int portal_destination_y;
int timed_change_count;

extern void update_mouse(void);
void *memmove(void *, const void *, size_t);
void sprclr(void);
/* External 0x7112 entry point; the current sources do not establish its role. */
void initialize_level_hud(void);
void update_auxiliary_projectiles(void);
void remove_auxiliary_projectile(void);
void animate(void);
void remove_animated_sprite(void);
void update(void);
void remove_game_ball(void);
void spawn_game_ball(int x, int y);
extern int sprite_frame_pointer;
extern struct PlayerInputFlags *player_key_flags;
extern struct Racket *racket_object;
extern struct IntRect collision_box_a_left;
struct AnimatedSprite sprite_animations[50];
struct TimedLevelChange timed_change_records[288];
unsigned char *vga_buffer_base;
unsigned char *sprite_memory_base;
unsigned char *sfx_data_ptr;
unsigned char *game_sprite_base;
unsigned current_brick_code;
int timed_event_cursor;

extern int collision_box_a_top;
extern struct SpriteDrawCommand *image_buffer_cursor;
extern void get_sprite_bounds(struct IntRect *, int);
void *memcpy(void *, const void *, size_t);

/* _DATA [0x6984,0x739c) */
char *text_entry_buffer = "123456789012345678901234679012";
int keypad_x_min_bounds = 0x5b;
int keypad_x_max_bounds = 0xde;
int keypad_y_min_bounds = 0x46;
int keypad_y_max_bounds[13] = {
    0x5d, 0x5b, 0xde, 0x6f, 0x86, 0x5b, 0xde, 0x97, 0xae, 0x5b, 0xde, 0xbf,
    0xd6
};
/* Palette ramps used while the player is readying the next stage. */
struct TransitionTrack level_palette_transition_tracks[12] = {
    { 0x1400, 0, 0, 0, 0x2e, 2 },
    { -256, 0, 0, 0, 0x2e, 2 },
    { 0x740, 0x740, 0, 0, 0x2e, 0x71a },
    { -256, 0, 0, 0, 0x2e, 0x71a },
    { 0, 0xb40, 0, 0, 0x2e, 0xb52 },
    { -256, 0, 0, 0, 0x2e, 0xb52 },
    { 0x1400, 0, 0, 0, 0x2e, 0x13ee },
    { 0x180, 0x180, 0, 0, 0x2e, 0x13ee },
    { -256, 0x1300, 0, 0, 0x2e, 0x26ba },
    { 0x180, 0x180, 0, 0, 0x2e, 0x26ba },
    { 0, 0, 0, 0, 0x2e, 0x3988 },
    { 0xc80, 0x100, 0, 0, 0x2e, 0x3988 }
};
/* Six level-number transition tracks, with a zero-filled final auxiliary field. */
struct TransitionTrack level_number_transition_tracks_a[6] = {
    { -1792, 0xa00, 0, 0, 0x32, 0x5bf8 },
    { 0x640, 0x640, 0, 0, 0x32, 0 },
    { -640, 0x780, 0, 0, 0x32, 0 },
    { 0xf00, 0x640, 0, 0, 0x32, 0 },
    { 0x1400, 0xa00, 0, 0, 0x32, 0 },
    { 0xf00, 0x640, 0, 0, 0x32 }
};
/* Fallback transition source selected when the level-number prompt times out. */
short level_prompt_fallback_tracks[19] = {
    0xa00, 0, 0x1b00, 0, 0, 0, 0, 0, 0x32, 0, 0x5bf8, 0,
    0x640, 0, 0x640
};
/* Drop-value map indexed by tile codes in LEVEL_MAPPED_TILE_FIRST..LAST. */
unsigned char brick_code_mapping[106] = {
    0, 0, 0x32, 0, 0, 0, 0, 0, 0, 0, 0x80, 0x7, 0, 0, 0, 0x14,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x32, 0, 0, 0, 0, 0,
    0, 0, 0x40, 0x6, 0, 0, 0x80, 0xfd, 0xff, 0xff, 0, 0, 0, 0, 0, 0,
    0, 0, 0x32, 0, 0, 0, 0, 0, 0, 0, 0, 0xa, 0, 0, 0x80, 0xfd,
    0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0x32, 0, 0, 0, 0, 0,
    0, 0, 0x40, 0x6, 0, 0, 0x80, 0xfd, 0xff, 0xff, 0, 0, 0, 0, 0, 0,
    0, 0, 0x32
};
int main_menu_return_transition_tracks[23] = {
    0xa00, 0xa00, 0, 0, 0x96, 0x87be, 0xfa0, 0x640, 0, 0, 0x96, 0,
    0xa00, 0xa00, 0, 0, 0x96, 0x9b1c, -800, 0x640, 0, 0, 0x96
};
int bonus_stage_enemy_intervals[6] = {0, 0x78, 0x6e, 0x64, 0x5a, 0x50};
/* Bonus-stage brick data; load_and_draw_level indexes it when bonus_index is nonzero. */
unsigned char bonus_stage_brick_counts[63] = {
    0x46, 0, 0, 0, 0xf, 0, 0, 0, 0x14, 0, 0, 0,
    0x19, 0, 0, 0, 0x1e, 0, 0, 0, 0x23, 0, 0, 0,
    0x2d, 0, 0, 0, 2, 2, 3, 3, 4, 4, 5, 0x5e,
    1, 0, 0, 0x5e, 1, 0, 0, 0xa4, 1, 0, 0, 0xea,
    1, 0, 0, 0x30, 2, 0, 0, 0x76, 2, 0, 0, 0xbc,
    2
};
/* 110 AudioRequestEntry-shaped 16-byte rows plus one trailing byte. The final row
   has ten explicit bytes; its last six bytes and the trailing byte are implicit zero fill. */
unsigned char level_audio_requests[1761] = {
    0, 0, 0, 0,  0x14, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 000 */
    0x14, 5, 0, 0,  0x14, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 001 */
    0x28, 0xa, 0, 0,  0x19, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 002 */
    0x41, 0xf, 0, 0,  0xf, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 003 */
    0x50, 0x14, 0, 0,  0x14, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 004 */
    0x64, 0x19, 0, 0,  0xe2, 4, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 005 */
    0x46, 0x1e, 0, 0,  0xe2, 4, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 006 */
    0x28, 0x23, 0, 0,  0xb0, 4, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 007 */
    0xd8, 0x27, 0, 0,  0x4c, 4, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 008 */
    0x24, 0x2c, 0, 0,  0x10, 0x27, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 009 */
    0x34, 0x53, 0, 0,  0x88, 0x2a, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 010 */
    0xbc, 0x7d, 0, 0,  0x78, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 011 */
    0x34, 0x83, 0, 0,  0x78, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 012 */
    0xac, 0x88, 0, 0,  0x78, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 013 */
    0x24, 0x8e, 0, 0,  0xe8, 3, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 014 */
    0xc, 0x92, 0, 0,  0xe2, 4, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 015 */
    0xee, 0x96, 0, 0,  0x46, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 016 */
    0x34, 0x9c, 0, 0,  0x40, 6, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 017 */
    0x74, 0xa2, 0, 0,  0xdc, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 018 */
    0x50, 0xa8, 0, 0,  0xdc, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 019 */
    0x2c, 0xae, 0, 0,  0x14, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 020 */
    0x40, 0xb3, 0, 0,  0xe8, 3, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 021 */
    0x28, 0xb7, 0, 0,  0x78, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 022 */
    0xa0, 0xbc, 0, 0,  0x78, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 023 */
    0x18, 0xc2, 0, 0,  0x78, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 024 */
    0x90, 0xc7, 0, 0,  0xe8, 3, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 025 */
    0x78, 0xcb, 0, 0,  0xe8, 3, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 026 */
    0xfc, 0xce, 0, 0,  0xf2, 3, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 027 */
    0xee, 0xd2, 0, 0,  0xa, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 028 */
    0xf8, 0xd7, 0, 0,  0xa0, 0xf, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 029 */
    0x98, 0xe7, 0, 0,  0x1c, 0xc, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 030 */
    0xb4, 0xf3, 0, 0,  0xe4, 0xc, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 031 */
    0x98, 0, 1, 0,  0xc4, 9, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 032 */
    0x5c, 0xa, 1, 0,  0x98, 8, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 033 */
    0xf4, 0x12, 1, 0,  0x4c, 4, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 034 */
    0x40, 0x17, 1, 0,  0x7e, 4, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 035 */
    0xbe, 0x1b, 1, 0,  0x4c, 0x1d, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 036 */
    0xa, 0x39, 1, 0,  0x4c, 0x1d, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 037 */
    0x56, 0x56, 1, 0,  0x48, 0xd, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 038 */
    0x9e, 0x63, 1, 0,  0xb8, 0xb, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 039 */
    0x56, 0x6f, 1, 0,  0xf8, 0x11, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 040 */
    0x4e, 0x81, 1, 0,  0xdc, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 041 */
    0x2a, 0x87, 1, 0,  0xdc, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 042 */
    6, 0x8d, 1, 0,  0xd0, 7, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 043 */
    0xd6, 0x94, 1, 0,  0xd0, 7, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 044 */
    0xa6, 0x9c, 1, 0,  0xd0, 7, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 045 */
    0x76, 0xa4, 1, 0,  0xd0, 7, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 046 */
    0x46, 0xac, 1, 0,  0xdc, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 047 */
    0x22, 0xb2, 1, 0,  0xdc, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 048 */
    0xfe, 0xb7, 1, 0,  0x14, 5, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 049 */
    0, 0, 0, 0,  0x24, 0x2c, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 050 */
    0x14, 5, 0, 0,  0x14, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 051 */
    0x28, 0xa, 0, 0,  0x14, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 052 */
    0x3c, 0xf, 0, 0,  0x14, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 053 */
    0x50, 0x14, 0, 0,  0x14, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 054 */
    0x64, 0x19, 0, 0,  0xe2, 4, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 055 */
    0x46, 0x1e, 0, 0,  0xe2, 4, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 056 */
    0x28, 0x23, 0, 0,  0xb0, 4, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 057 */
    0xd8, 0x27, 0, 0,  0x4c, 4, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 058 */
    0x24, 0x2c, 0, 0,  0x10, 0x27, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 059 */
    0x34, 0x53, 0, 0,  0x88, 0x2a, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 060 */
    0xbc, 0x7d, 0, 0,  0x78, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 061 */
    0x34, 0x83, 0, 0,  0x78, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 062 */
    0xac, 0x88, 0, 0,  0x78, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 063 */
    0x24, 0x8e, 0, 0,  0xe8, 3, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 064 */
    0xc, 0x92, 0, 0,  0xe2, 4, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 065 */
    0xee, 0x96, 0, 0,  0x46, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 066 */
    0x34, 0x9c, 0, 0,  0x40, 6, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 067 */
    0x74, 0xa2, 0, 0,  0xdc, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 068 */
    0x50, 0xa8, 0, 0,  0xdc, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 069 */
    0x2c, 0xae, 0, 0,  0x14, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 070 */
    0x40, 0xb3, 0, 0,  0xe8, 3, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 071 */
    0x28, 0xb7, 0, 0,  0x78, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 072 */
    0xa0, 0xbc, 0, 0,  0x78, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 073 */
    0x18, 0xc2, 0, 0,  0x78, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 074 */
    0x90, 0xc7, 0, 0,  0xcc, 0x10, 0, 0,  0x10, 0x27, 0, 0,  0, 0, 0, 0, /* row 075 */
    0xf8, 0xd7, 0, 0,  0xa0, 0xf, 0, 0,  0x58, 0x1b, 0, 0,  0, 0, 0, 0, /* row 076 */
    0x98, 0xe7, 0, 0,  0x1c, 0xc, 0, 0,  0x40, 0x1f, 0, 0,  0, 0, 0, 0, /* row 077 */
    0xf8, 0xd7, 0, 0,  0xa0, 0xf, 0, 0,  0x28, 0x23, 0, 0,  0, 0, 0, 0, /* row 078 */
    0xf8, 0xd7, 0, 0,  0xa0, 0xf, 0, 0,  0x10, 0x27, 0, 0,  0, 0, 0, 0, /* row 079 */
    0x98, 0xe7, 0, 0,  0x1c, 0xc, 0, 0,  0x40, 0x1f, 0, 0,  0, 0, 0, 0, /* row 080 */
    0xb4, 0xf3, 0, 0,  0xe4, 0xc, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 081 */
    0x98, 0, 1, 0,  0xc4, 9, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 082 */
    0x5c, 0xa, 1, 0,  0x98, 8, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 083 */
    0xf4, 0x12, 1, 0,  0x4c, 4, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 084 */
    0x40, 0x17, 1, 0,  0x7e, 4, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 085 */
    0xbe, 0x1b, 1, 0,  0x4c, 0x1d, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 086 */
    0xa, 0x39, 1, 0,  0x4c, 0x1d, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 087 */
    0x56, 0x56, 1, 0,  0x48, 0xd, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 088 */
    0x9e, 0x63, 1, 0,  0xb8, 0xb, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 089 */
    0x56, 0x6f, 1, 0,  0xf8, 0x11, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 090 */
    0x4e, 0x81, 1, 0,  0x88, 0x13, 0, 0,  0xe0, 0x2e, 0, 0,  0, 0, 0, 0, /* row 091 */
    0x2a, 0x87, 1, 0,  0xdc, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 092 */
    6, 0x8d, 1, 0,  0xd0, 7, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 093 */
    0xd6, 0x94, 1, 0,  0xd0, 7, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 094 */
    0xa6, 0x9c, 1, 0,  0xd0, 7, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 095 */
    0x76, 0xa4, 1, 0,  0xd0, 7, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 096 */
    0x46, 0xac, 1, 0,  0xdc, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 097 */
    0x22, 0xb2, 1, 0,  0xdc, 5, 0, 0,  0xb8, 0xb, 0, 0,  0, 0, 0, 0, /* row 098 */
    0xfe, 0xb7, 1, 0,  0x14, 5, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 099 */
    0x12, 0xbd, 1, 0,  0x60, 9, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 100 */
    0x72, 0xc6, 1, 0,  0xea, 0xb, 0, 0,  0x88, 0x13, 0, 0,  0, 0, 0, 0, /* row 101 */
    0x12, 0xbd, 1, 0,  0x60, 9, 0, 0,  0x20, 0x4e, 0, 0,  0, 0, 0, 0, /* row 102 */
    0x72, 0xc6, 1, 0,  0xea, 0xb, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 103 */
    0x34, 0x53, 0, 0,  0x88, 0x2a, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 104 */
    0xbe, 0x1b, 1, 0,  0x88, 0x13, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 105 */
    0xbe, 0x1b, 1, 0,  0x88, 0x13, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 106 */
    0x34, 0x53, 0, 0,  0x88, 0x2a, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 107 */
    0x34, 0x53, 0, 0,  0x88, 0x2a, 0, 0,  0x98, 0x3a, 0, 0,  0, 0, 0, 0, /* row 108 */
    0x34, 0x53, 0, 0,  0x88, 0x2a, 0, 0,  0x98, 0x3a /* row 109 prefix: 10 explicit bytes; 7 zero bytes implicit */
};

void animate(void) { if (sprite_instance_count) draw_animated_sprites(); }

/* Advance each sprite animation and append visible frames to the draw list. */
void draw_animated_sprites(void)
{
    sprite_current = sprite_animations;
    for (sprite_removal_index = 0; sprite_removal_index < sprite_instance_count; sprite_removal_index++) {
        if (sprite_current->follows_player) {
            sprite_current->x = racket_object->x;
            sprite_current->y = racket_object->y;
        } else if (sprite_current->animation_delay == 0) {
            sprite_current->x += sprite_current->velocity_x;
            sprite_current->y += sprite_current->velocity_y;
        } else {
            sprite_current->animation_delay--;
        }
        if (--sprite_current->frame_delay <= 0) {
            temp = (++sprite_current->current_frame)->duration_or_delta;
            if (temp < 0) {
                if (sprite_current->signals_bonus) player_key_flags->control_flags |= CONTROL_GUARD_ANIMATION;
                if (sprite_current->remove_after_animation) {
                    remove_animated_sprite();
                    continue;
                }
                sprite_current->current_frame += temp;
                temp = sprite_current->current_frame->duration_or_delta;
            }
            sprite_current->frame_delay = temp;
        }
        sprite_frame_pointer = sprite_current->sprite_bank + sprite_current->current_frame->image_offset;
        if (sprite_current->check_screen_bounds) {
            collision_box_a_left.left = sprite_current->x;
            collision_box_a_left.top = sprite_current->y;
            get_sprite_bounds(&collision_box_a_left, sprite_frame_pointer);
            if (sprite_current->x > SPRITE_CULL_RIGHT_LIMIT || sprite_current->x < -SPRITE_CULL_MARGIN ||
                sprite_current->y > SPRITE_CULL_BOTTOM_LIMIT || sprite_current->y < -SPRITE_CULL_MARGIN) {
                remove_animated_sprite();
                continue;
            }
        }
        image_buffer_cursor->sprite_or_frame = sprite_frame_pointer;
        image_buffer_cursor->x = sprite_current->x;
        image_buffer_cursor->y = sprite_current->y;
        image_buffer_cursor->flags = 0;
        image_buffer_cursor++;
        sprite_current++;
    }
}

void remove_animated_sprite(void)
{
    --sprite_instance_count;
    if (sprite_removal_index != sprite_instance_count)
        memcpy(sprite_current, sprite_current + 1, (sprite_instance_count - sprite_removal_index) * ANIMATED_SPRITE_BYTES);
    --sprite_removal_index;
}

void spawn_animated_sprite(int x, int y, int velocity_x, int velocity_y, int sprite_bank, struct SpriteFrame *first_frame, int animation_flags)
{
    if (sprite_instance_count < MAX_ANIMATED_SPRITES) {
        sprite_current = sprite_animations;
        sprite_current += sprite_instance_count;
        sprite_current->x = x;
        sprite_current->y = y;
        sprite_current->velocity_x = velocity_x;
        sprite_current->velocity_y = velocity_y;
        if (animation_flags & SPRITE_USE_FIRST_FRAME) {
            sprite_current->frame_delay = SPRITE_FIRST_FRAME_HOLD;
            sprite_current->current_frame = first_frame;
        } else {
            sprite_current->frame_delay = 0;
            sprite_current->current_frame = first_frame - 1;
        }
        sprite_current->sprite_bank = sprite_bank;
        sprite_current->animation_delay = animation_flags >> SPRITE_ANIMATION_DELAY_SHIFT;
        sprite_current->follows_player = animation_flags >> SPRITE_FOLLOW_RACKET_SHIFT;
        sprite_current->signals_bonus = animation_flags >> SPRITE_SIGNALS_BONUS_SHIFT;
        sprite_current->check_screen_bounds = animation_flags >> SPRITE_CHECK_SCREEN_BOUNDS_SHIFT;
        sprite_current->remove_after_animation = animation_flags;
        sprite_instance_count++;
    }
}

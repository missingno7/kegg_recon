#include "hw.h"
#include "vga.h"
#include "gfx.h"
#include "game.h"
unsigned char sprite_removal_index[8];
int enemy_timer;
int palette_base;
unsigned char *tile_art_base;
extern struct DisplayModeInfo vga_state;
int spell_count;
int moving_target_number;
int player_shot_total;
int moving_target_count;

void save_bios(void);
extern int tileid;
extern int background_tile_offsets[];
extern void draw_bob_sprite_entry(unsigned char *, int, int);
extern struct BobFrameMetrics *sprite_metadata;
extern short x_delta;
extern short y_offset;
extern short width;
extern short height;
extern struct TransitionTrack *transition_track_data;
extern int path_count;
extern int tick;
extern int sprite_base;
extern struct SpriteDrawCommand *image_buffer_cursor;
void read_sprite_frame_bounds(void);
void get_sprite_bounds(struct IntRect *rect, struct BobFrameMetrics *info);
void get_sprite_collision_bounds(struct IntRect *rect, struct BobFrameMetrics *info);
void init_tracks(void);
void advance_tracks(void);
void queue_draws(void);
extern unsigned char difficulty_tier_index;
int player_shot_index;
int falling_spell_cursor;
int current_ball_count;
int game_ball_slot;
int enemy_spawn_wait_time;
int current_ball_pointer;
int motion_dir;
int spell_cursor;

extern unsigned char arcade;
extern union KeyboardKeyBitmap scan_code_bitmap[8];
extern unsigned char *vga_buffer_base;
extern struct GameProgressState *score_state;
extern int work_value;
extern int temp;
extern int palette_fade_delay_ticks;
extern int total_level_time;
extern int remaining_level_time;
extern int enemy_max_health;
extern int enemy_health_current;
extern int last_displayed_enemy_health;
extern int enemy_pattern;
extern int enemy_attack_interval;
extern int attack_cooldown;
extern int attack_delay;
extern int enemy_attack_timer;
struct PlayerShot *player_shot_cursor;
int player_key_flag_storage;
struct EnemyProjectile *moving_target_cursor;
int enemy_cursor;

extern unsigned short mouse_btn;
extern unsigned short mouse_btn_old;
extern short x_cursor_sensitivity;
extern short mouse_sensitivity_y_axis;
extern void query_mouse_sensitivity(void);
extern void restore_mouse_driver_sensitivity(void);

void draw_background_tiles(void)
{
    int tile_x;
    int tile_y;
    struct BobFrameMetrics *tile_descriptor;
    tile_y = 16;
    while (tile_y < vga_state.screen_height) {
        tile_x = 0;
        while (tile_x < vga_state.screen_width) {
            tile_descriptor = (struct BobFrameMetrics *)(tile_art_base + background_tile_offsets[2 * tileid]);
            draw_bob_sprite_entry((unsigned char *)tile_descriptor, tile_x, tile_y);
            tile_x += tile_descriptor->width;
        }
        tile_y += tile_descriptor->height;
    }
}

void get_sprite_bounds(struct IntRect *bounds, struct BobFrameMetrics *frame_info)
{
    sprite_metadata = frame_info;
    read_sprite_frame_bounds();
    bounds->left += x_delta;
    bounds->top += y_offset;
    bounds->right = bounds->left + width - 2;
    bounds->bottom = bounds->top + height - 2;
}

void get_sprite_collision_bounds(struct IntRect *bounds, struct BobFrameMetrics *frame_info)
{
    sprite_metadata = frame_info;
    read_sprite_frame_bounds();
    bounds->left += x_delta + 3;
    bounds->top += y_offset + 3;
    bounds->right = bounds->left - 3 + width - 5;
    bounds->bottom = bounds->top - 3 + height - 5;
}

#define KEY_SCAN_MOUSE_SENSITIVITY 0x20
#define MOUSE_BUTTON_LOWER_SENSITIVITY 1
#define MOUSE_BUTTON_RAISE_SENSITIVITY 2
#define MOUSE_SENSITIVITY_STEP 2

/* Button clicks change the mouse driver's horizontal and vertical sensitivity. */
void adjust(void)
{
    if (scan_code_bitmap[1].bytes.high & KEY_SCAN_MOUSE_SENSITIVITY) {
        if (mouse_btn != mouse_btn_old) {
            if (mouse_btn == MOUSE_BUTTON_LOWER_SENSITIVITY) {
                query_mouse_sensitivity();
                x_cursor_sensitivity -= MOUSE_SENSITIVITY_STEP;
                mouse_sensitivity_y_axis -= MOUSE_SENSITIVITY_STEP;
                restore_mouse_driver_sensitivity();
            } else if (mouse_btn == MOUSE_BUTTON_RAISE_SENSITIVITY) {
                query_mouse_sensitivity();
                x_cursor_sensitivity += MOUSE_SENSITIVITY_STEP;
                mouse_sensitivity_y_axis += MOUSE_SENSITIVITY_STEP;
                restore_mouse_driver_sensitivity();
            }
        }
    }
}

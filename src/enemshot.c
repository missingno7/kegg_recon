/* Update enemy projectile spawns and movement. */
#include <string.h>
#include "vga.h"
#include "gfx.h"
#include "sound.h"
#include "game.h"
typedef unsigned int size_t;
struct SpriteFrame;

#define ENEMY_PROJECTILE_CAPTURE_FLAG 0x01
#define ENEMY_PROJECTILE_FLAG_02 0x02
#define ENEMY_PROJECTILE_CLEAR_CAPTURE 0xfe
#define ENEMY_PROJECTILE_CLEAR_FLAG_02 0xfd
#define ENEMY_PROJECTILE_CAPACITY 8
#define SPELL_SLOT_COUNT 8
#define SPELL_SLOT_MAX 7
#define SPELL_SLOT_MASK 0x07
#define BONUS_SPELL_REMAPPED_SLOT 5
#define BONUS_ENEMY_TELEGRAPH_TICKS 0x16
#define STANDARD_ENEMY_SPAWN_TICKS 0x37
#define ENEMY_WARNING_X 0x90
#define ENEMY_WARNING_Y 0x10
#define SPELL_ID_CAPTURE_BALL 1
#define SPELL_ID_ADVANCE_RACKET 0x0f
#define SPELL_ID_CLEAR_PROJECTILE_FLAGS 0x1b
#define PROJECTILE_ANIMATION_WITH_CAPTURE 2
#define AUDIO_CUE_ENEMY_PROJECTILE_LAUNCH 0x22
#define AUDIO_CUE_ENEMY_PROJECTILE_HIT 0x25
extern void submit_audio_request(int);
extern void spawn_game_ball(int, int);
extern void write_dac_palette(void *, int, int, int);
extern void adjust_game_ball_velocity(void);
extern void move_mouse_to(int, int);
extern void update_racket_movement_bounds(void);
extern void resize_racket(void);
extern int get_racket_sprite_height(void);
extern int load_next_file(char *file_path);
extern int load_picture_keep(char *filename);
extern void stop_audio_stream(void);
extern void spawn_player_shot(unsigned char, int, int, int);
extern void update_player_shots(void);
void get_sprite_collision_bounds(struct IntRect *rect, void *info);
extern int next_packed_table_value(int *remaining, struct SpriteFrame **cursor);
void get_sprite_bounds(struct IntRect *rect, void *info);
extern int rectangles_intersect(struct IntRect *, struct IntRect *);
extern void tick_racket_capture(void);
extern void spawn_falling_spell(unsigned char spell_id, unsigned char variant, int x, int y);
extern void spawn_animated_sprite(int x, int y, int velocity_x, int velocity_y, int sprite_bank, struct SpriteFrame *first_frame, int animation_flags);
extern int next_random_value();
extern struct SpriteFrame racket_shield_flash_frames[];
extern char *best_of_the_bests_text;
extern char *immortality_cheat_phrase;
extern struct FallingSpell *falling_spell_cursor;
extern int spell_cursor;
extern int spell_count;
extern struct FallingSpell falling_spells[];
extern unsigned char life_lost_flag;
extern unsigned char arcade;
struct SpriteFrame racket_movement_animation_frames[9] = { { 2, 4 }, { 172, 4 }, { 378, 4 }, { 638, 4 }, { 964, 4 }, { 1356, 4 }, { 2018, 4 }, { 2316, 4 }, { 0, - 8 }, };
struct SpriteFrame racket_sprite_frames[14] = { { 2662, 0 }, { 3046, 0 }, { 3482, 0 }, { 3972, 0 }, { 4512, 0 }, { 5102, 0 }, { 5754, 0 }, { 6466, 0 }, { 7238, 0 }, { 8082, 0 }, { 8974, 0 }, { 9926, 0 }, { 10964, 0 }, { 0, - 13 }, };
struct SpriteFrame racket_effect_frames_a[14] = { { 12036, 0 }, { 12036, 0 }, { 12530, 0 }, { 12530, 0 }, { 13202, 0 }, { 13202, 0 }, { 13976, 0 }, { 13976, 0 }, { 15072, 0 }, { 15072, 0 }, { 16254, 0 }, { 16254, 0 }, { 17558, 0 }, { 0, - 13 }, };
struct SpriteFrame racket_effect_frames_b[14] = { { 18958, 0 }, { 18958, 0 }, { 19470, 0 }, { 19470, 0 }, { 20118, 0 }, { 20118, 0 }, { 20894, 0 }, { 20894, 0 }, { 21782, 0 }, { 21782, 0 }, { 22870, 0 }, { 22870, 0 }, { 24086, 0 }, { 0, - 13 }, };
struct SpriteFrame racket_guard_animation_frames[2] = { { 25398, 0 }, { 25516, 0 }, };
struct SpriteFrame racket_effect_frames_c[12] = { { 25660, 0 }, { 25832, 0 }, { 26038, 0 }, { 26286, 0 }, { 26604, 0 }, { 26966, 0 }, { 27368, 0 }, { 27818, 0 }, { 28310, 0 }, { 28830, 0 }, { 29388, 0 }, { 0, - 13 }, };
struct SpriteFrame bonus_sprite_animations[119] = { { 1356, 4 }, { 964, 4 }, { 638, 4 }, { 378, 4 }, { 172, 4 }, { 2, 4 }, { 0, - 6 }, { 31592, 5 }, { 31956, 5 }, { 32320, 5 }, { 32684, 5 }, { 33048, 5 }, { 33412, 5 }, { 33776, 5 }, { 34140, 5 }, { 34504, 5 }, { 34868, 5 }, { 35232, 5 }, { 35596, 5 }, { 35596, 5 }, { 35596, 5 }, { 35596, 5 }, { 35596, 5 }, { 35596, 5 }, { 35596, 5 }, { 35596, 5 }, { 35232, 5 }, { 34868, 5 }, { 34504, 5 }, { 34140, 5 }, { 33776, 5 }, { 33412, 5 }, { 33048, 5 }, { 32684, 5 }, { 32320, 5 }, { 31956, 5 }, { 31592, 5 }, { 0, - 30 }, { 31592, 2 }, { 31956, 2 }, { 32320, 2 }, { 32684, 2 }, { 33048, 2 }, { 33412, 2 }, { 33776, 2 }, { 34140, 2 }, { 34504, 2 }, { 34868, 2 }, { 35232, 2 }, { 35596, 2 }, { 35596, 2 }, { 35596, 2 }, { 35596, 2 }, { 35596, 2 }, { 35596, 2 }, { 35596, 2 }, { 35596, 2 }, { 35232, 2 }, { 34868, 2 }, { 34504, 2 }, { 34140, 2 }, { 33776, 2 }, { 33412, 2 }, { 33048, 2 }, { 32684, 2 }, { 32320, 2 }, { 31956, 2 }, { 31592, 2 }, { 0, - 30 }, { 2, 6 }, { 1240, 6 }, { 0, - 2 }, { 2664, 15 }, { 3316, 15 }, { 4102, 15 }, { 3316, 15 }, { 0, - 4 }, { 4758, 3 }, { 4758, 3 }, { 4758, 3 }, { 4758, 3 }, { 5404, 3 }, { 6192, 3 }, { 35960, 3 }, { 37020, 3 }, { 35960, 3 }, { 6192, 3 }, { 5404, 3 }, { 0, - 11 }, { 7124, 8 }, { 7636, 8 }, { 8152, 8 }, { 0, - 3 }, { 8698, 15 }, { 9498, 15 }, { 10262, 15 }, { 9498, 15 }, { 0, - 4 }, { 11070, 10 }, { 11548, 10 }, { 11990, 10 }, { 11548, 10 }, { 0, - 4 }, { 12468, 10 }, { 12958, 10 }, { 13460, 10 }, { 13940, 10 }, { 14374, 10 }, { 14842, 10 }, { 0, - 6 }, { 15318, 10 }, { 15848, 10 }, { 16262, 10 }, { 16792, 10 }, { 17206, 10 }, { 17736, 10 }, { 18150, 10 }, { 18680, 10 }, { 0, - 8 }, };
struct SpriteFrame *bonus_animations_by_type[8] = { & bonus_sprite_animations[69], & bonus_sprite_animations[72], & bonus_sprite_animations[77], & bonus_sprite_animations[89], & bonus_sprite_animations[93], & bonus_sprite_animations[98], & bonus_sprite_animations[103], & bonus_sprite_animations[110] };
int previous_level_art_base = 0;
/* The negative final delta loops the impact animation back across its 21 frames. */
struct SpriteFrame bolt_impact_animation_frames[22] = { { 2, 3 }, { 96, 3 }, { 276, 3 }, { 478, 3 }, { 774, 3 }, { 1094, 3 }, { 1486, 3 }, { 1956, 3 }, { 2518, 3 }, { 3206, 3 }, { 3934, 3 }, { 4702, 3 }, { 5470, 3 }, { 6238, 3 }, { 7054, 3 }, { 7874, 3 }, { 8700, 3 }, { 9502, 3 }, { 10296, 3 }, { 11056, 3 }, { 11806, 3 }, { 0, -21 }, };
struct SpriteFrame player_projectile_animation_frames[3] = { { 13112, 4 }, { 13480, 4 }, { 0, - 2 }, };
struct SpriteFrame enemy_projectile_animation_frames[1] = { { 12500, 4 }, };
struct EnemyStageTuning gameplay_tuning_by_stage[7] = { { 12500, 4, 0, - 2 }, { 200, 8, 3, 100 }, { 250, 10, 4, 100 }, { 275, 12, 4, 95 }, { 300, 13, 5, 90 }, { 325, 14, 5, 85 }, { 350, 16, 5, 75 }, };
int player_shot_button_latch = 0;
void spawn_enemy_projectile(int, int, int, int);
extern void move_enemy_projectiles(void);
extern void set_mouse_horizontal_bounds(int, int);
extern void set_mouse_vertical_bounds(int, int);
extern struct Racket *racket_object;
extern unsigned char *game_art_base;
extern struct SpriteDrawCommand *image_buffer_cursor;
extern struct PlayerInputFlags *player_key_flags;
extern int game_ball_slot;
extern int current_ball_count;
extern int motion_dir;
extern unsigned char *file_buf_ptr;
extern struct AudioRequest *audio_request_entries;
extern unsigned char *level_art_load_base;
extern int level_art_base;
extern unsigned char *enemy_picture;
extern int n_read;
extern int player_shot_total;
extern struct IntRect collision_box_a_left;
extern int collision_box_a_top;
extern struct IntRect collision_box_b_left;
extern int b_box_top;
extern struct IntRect sprite_rect_c_left;
extern int collision_box_c_top;
extern int collision_box_c_right;
extern int collision_rect_c_bottom;
extern unsigned char bonus_index;
extern unsigned char level_number;
extern int remaining_brick_count;
extern int enemy_timer;
extern int enemy_spawn_wait_time;
extern int enemy_cursor;
extern unsigned scratch;
extern struct SpriteFrame *ptrbuf;
extern unsigned char spell_slots[];
extern struct GameProgressState *score_state;
extern short sound_blaster_detected;
extern unsigned short mouse_btn_old;
extern unsigned short mouse_btn;
extern struct AudioRequest level_audio_requests[];
extern char *main_screen_data_filename;
extern struct GameBall *current_ball_pointer;
extern struct GameBall game_balls[MAX_GAME_BALLS];
extern int work_value;
extern int temp;
extern int frames;
extern int sprite_frame_offset_scratch;
extern int result;
extern int (*current_spell_effect_handler)(void);
extern int (*spell_effect_handlers[])(void);
extern int moving_target_number;
extern int moving_target_count;
extern struct EnemyProjectile *moving_target_cursor;
extern struct EnemyProjectile moving_target_records[];
extern short mouse_x_average_recent;
extern short mouse_y_mean_recent;
void load_monster_art(void);
void prep_level(void);
extern struct SpriteFrame collision_animation_frames[];
extern struct SpriteFrame racket_spell_animation_frames[];
extern struct SpriteFrame spell_impact_animation_frames[];
extern int sprite_frame_pointer;
extern struct PlayerShot player_shot_records[];
extern struct BrickCell brick_code_map[288];
extern unsigned current_brick_code;
extern int portal_start_x;
extern int portal_y_source;
extern int portal_exit_xpos;
extern int portal_destination_y;
extern struct PlayerShot *player_shot_cursor;
extern int player_shot_index;
extern int sprite_rect_a_right;
extern int sprite_bounds_a_bottom;
extern void process_brick_hit(int, int, int, int);
extern void draw_level_tile_on_pages(int, int, int);
extern void queue_timed_level_change(int, int);
extern void remove_player_shot(void);
extern void play_audio_request_at(int, int);
void *memcpy(void *, const void *, size_t);
extern short audio_stream_flag;
extern short page_idx;
extern short page2;
extern short src_page;
extern short dst_page;
extern int level_intro_ticks;
extern int enemy_shot_countdown;
extern int old_display_mode;
extern int hud_flash_ticks;
extern int remaining_level_time;
extern int enemy_health_current;
extern struct DisplayModeInfo vga_state;
extern unsigned char current_scan_code;
extern unsigned char keyboard_scan_byte;
extern void fatal_exit(unsigned error_code, char *error_message);
extern void copy_screen_span_entry(int, int, int, int, int);
extern void handle_s_key(void);
extern void restore_gameplay_display_mode(void);
extern int fade_level_to_white(void);
extern int award_level_completion_bonus(void);
extern void scan(void);
extern void zapbol(void);
extern void sprclr(void);
extern void aitune(void);
extern void initialize_level_hud(void);
extern void update_level_hud(void);
extern void firein(void);
extern void update_auxiliary_projectiles(void);
extern void update_enemy_attack_cycle(void);
extern void animate(void);
extern void wait_for_tick(short ticks);
extern void plot_transformed_pixel(unsigned char *pixels, int transform_index);
extern void set_image_pages(struct SpriteDrawCommand *sprite_update_list, int record_limit, short color_depth, unsigned char *front_page_buffer, unsigned char *back_page_buffer);
extern void redraw_image_region(int, int);
extern int random_in_range(int, int);
extern void fade_dac(void *, int, int, int);
extern void show_page(void);
extern int palette_fade_delay_ticks;
extern void write_vga_palette(void *palette_bytes);
extern unsigned char difficulty_tier_index;
extern int total_level_time;
extern int enemy_max_health;
extern int last_displayed_enemy_health;
extern int enemy_pattern;
extern int enemy_attack_interval;
extern int attack_cooldown;
extern int attack_delay;
extern int enemy_attack_timer;
extern int attack_frame_count;
extern int enemy_fire_acceleration;
extern short stored_page_2_index;
extern short page_3;
extern short drawpage;
extern short page3;
extern short x_cursor_sensitivity;
extern short mouse_sensitivity_y_axis;
extern void query_mouse_sensitivity(void);
extern void restore_mouse_driver_sensitivity(void);
void adjust(void);
void set_page(void);
extern int open_brick_x_by_row[175];
extern unsigned char read_vga_pixel_entry(int, int);
extern int enemy_projectile_count;
extern int projectile_index;
extern int last_displayed_time;
extern int sprite_instance_count;
extern int sprite_removal_index;
extern struct AuxiliaryProjectile *bolt_cursor;
extern struct AnimatedSprite *sprite_current;
extern void move_auxiliary_projectiles(void);
extern void draw_animated_sprites(void);
extern void update_game_balls(void);
extern void set_mouse_bounds(int, int, int, int);
extern void update_mouse(void);
void *memmove(void *, const void *, size_t);
void remove_auxiliary_projectile(void);
void remove_animated_sprite(void);
void update(void);
void remove_game_ball(void);
extern short history_mouse_x_0;
extern short mouse_y_sample_0;
extern void fill_clipped_vga_rectangle(int page, int left, int top, int right, int bottom, int color);
extern void spawn_auxiliary_projectile(int target_type, int damage, int x, int y, int velocity_x, int velocity_y, struct SpriteFrame *frame_sequence);
extern struct AuxiliaryProjectile auxiliary_projectiles[];
extern int frames_intersect_inset(struct BobFrameMetrics, int, int, struct BobFrameMetrics, int, int, int, int, int, int);
extern struct AnimatedSprite sprite_animations[];
extern int tileid;
extern unsigned char *tile_art_base;
extern int background_tile_offsets[];
extern void draw_bob_sprite(int, int, int);
extern short x_delta;
extern short y_offset;
extern short width;
extern short height;
extern struct TransitionTrack *transition_track_data;
extern int path_count;
extern int tick;
extern int sprite_base;
void read_sprite_frame_bounds(void);
void init_tracks(void);
void advance_tracks(void);
void queue_draws(void);
extern unsigned char keyboard_cheat_flags;
extern unsigned char prior_key_ascii;
extern unsigned char current_ascii;
extern struct SpriteDrawCommand *save_cur;
extern short retrace_tick_count;
extern short ticklim;
extern struct SpriteFrame normal_ball_animation_frames[];
extern struct SpriteFrame spell_ball_animation_frames[];
extern struct SpriteFrame area_spell_ball_animation_frames[];
extern int brick_x_index;
extern int brick_y_index;
extern int collision_box_b_right;
extern int collision_rect_b_bottom;
extern struct IntRect collision_box_d_left;
extern int sprite_bounds_d_top;
extern short vertical_mouse_frame_2;
extern short mouse_y_sample_1;
extern int resolve_ball_brick_collision(int, int);
void update_racket_state(void);
void draw_racket_and_effects(void);
void start_racket_release_animation(void);
void start_racket_movement_animation(void);
void update_racket_dimensions(void);
void update_enemy_projectiles(void);
void remove_enemy_projectile(void);
void load_palette(void);
void load_enemy(void);
void shot_cd(void);
int run_level(void);
void draw_background_tiles(void);
void handle_keyboard_controls(void);
void await_input(int input_mode);

void update_enemy_projectiles(void)
{
    if (bonus_index) {
        if ((remaining_brick_count - moving_target_count) <= 0) goto move_existing_projectiles; /* Keep active projectiles moving after bonus spawns stop. */
        temp = BONUS_ENEMY_TELEGRAPH_TICKS;
        ptrbuf = &bonus_sprite_animations[38];
    } else {
        temp = STANDARD_ENEMY_SPAWN_TICKS;
        ptrbuf = &bonus_sprite_animations[7];
    }
    if (enemy_timer == temp) {
        spawn_animated_sprite(ENEMY_WARNING_X, ENEMY_WARNING_Y, 0, 0, (int)enemy_picture, ptrbuf, 1);
    }
    --enemy_timer;
    if (enemy_timer <= 0) {
        enemy_timer = enemy_spawn_wait_time;
        if (enemy_cursor >= SPELL_SLOT_COUNT) {
            enemy_cursor -= SPELL_SLOT_COUNT;
        }
        scratch = *(unsigned char *)(spell_slots + enemy_cursor++);
        if (bonus_index) {
            scratch = next_random_value() & SPELL_SLOT_MASK;
            spawn_falling_spell(SPELL_ID_CAPTURE_BALL, 0, 0xa0, 0x20);
            if (scratch == BONUS_SPELL_REMAPPED_SLOT) {
                scratch = 0;
            }
        }
        if (scratch > SPELL_SLOT_MAX) {
            scratch = SPELL_SLOT_MAX;
        }
        spawn_enemy_projectile(0xa0, 0x10, (unsigned)next_random_value() >> 7, scratch);
    }
move_existing_projectiles:;
    if (moving_target_count) {
        move_enemy_projectiles();
    }
}

void move_enemy_projectiles(void)
{
    collision_box_a_left.left = racket_object->x;
    collision_box_a_left.top = racket_object->y;
    get_sprite_collision_bounds(&collision_box_a_left, racket_object->sprite_pointer);
    collision_box_b_left.left = racket_object->previous_x_snapshot;
    collision_box_b_left.top = racket_object->y;
    get_sprite_collision_bounds(&collision_box_b_left, game_art_base + 0x7536);
    moving_target_cursor = moving_target_records;
    for (moving_target_number = 0; moving_target_number < moving_target_count; ++moving_target_number) {
        moving_target_cursor->x += moving_target_cursor->velocity_x;
        moving_target_cursor->y += moving_target_cursor->velocity_y;
        if (--moving_target_cursor->flight_phase <= 0) {
            moving_target_cursor->flight_phase = (unsigned)next_random_value() >> 7;
            if (frames & 0x20) {
                moving_target_cursor->velocity_x = -moving_target_cursor->velocity_x;
            } else if (frames & 8) {
                moving_target_cursor->velocity_y = -moving_target_cursor->velocity_y;
            }
            if (bonus_index) {
                spawn_falling_spell(SPELL_ID_CAPTURE_BALL, 0, moving_target_cursor->x, moving_target_cursor->y);
            }
        }
        moving_target_cursor->sprite_info = enemy_picture + next_packed_table_value(&moving_target_cursor->animation_ticks, &moving_target_cursor->animation_sequence);
        sprite_rect_c_left.left = moving_target_cursor->x;
        sprite_rect_c_left.top = moving_target_cursor->y;
        get_sprite_bounds(&sprite_rect_c_left, moving_target_cursor->sprite_info);
        if (!(moving_target_cursor->flags & ENEMY_PROJECTILE_FLAG_02) || moving_target_cursor->hit_points > 0) {
            if (sprite_rect_c_left.left <= 0x10) {
                if (moving_target_cursor->velocity_x < 0) {
                    moving_target_cursor->velocity_x = -moving_target_cursor->velocity_x;
                }
            }
            if (sprite_rect_c_left.right >= 0x130) {
                if (moving_target_cursor->velocity_x > 0) {
                    moving_target_cursor->velocity_x = -moving_target_cursor->velocity_x;
                }
            }
            if (sprite_rect_c_left.top <= 0x18) {
                if (moving_target_cursor->velocity_y < 0) {
                    moving_target_cursor->velocity_y = -moving_target_cursor->velocity_y;
                }
            }
            if (bonus_index) {
                scratch = 0x98;
            } else {
                scratch = 0xc8;
            }
            if (sprite_rect_c_left.bottom >= scratch) {
                if (moving_target_cursor->velocity_y > 0) {
                    moving_target_cursor->velocity_y = -moving_target_cursor->velocity_y;
                }
            }
            if (rectangles_intersect(&collision_box_a_left, &sprite_rect_c_left)) {
                if (moving_target_cursor->flags & ENEMY_PROJECTILE_CAPTURE_FLAG) {
                    if (!(INPUT_FLAGS->control_flags & CONTROL_TIMED_EFFECT)) {
                        tick_racket_capture();
                    }
                    if (racket_object->capture_timer >= 0) goto remove_hit_projectile; /* This racket collision ends the bolt's flight. */
                    goto check_racket_shield_collision; /* Check whether the shield catches the bolt. */
                }
            } else {
check_racket_shield_collision:;
                if (!(INPUT_FLAGS->spell_flags & SPELL_OVERLAY_ACTIVE)) goto draw_surviving_projectile; /* Without the shield, the bolt keeps flying. */
                if (!rectangles_intersect(&collision_box_b_left, &sprite_rect_c_left)) goto draw_surviving_projectile; /* A shield miss leaves the bolt in flight. */
            }
        }
remove_hit_projectile:;
        spawn_animated_sprite((sprite_rect_c_left.left + sprite_rect_c_left.right) >> 1, ((sprite_rect_c_left.top + sprite_rect_c_left.bottom) + 0xa) >> 1, moving_target_cursor->velocity_x, moving_target_cursor->velocity_y, (int)enemy_picture, collision_animation_frames, 1);
        remove_enemy_projectile();
        continue;
draw_surviving_projectile:;
        image_buffer_cursor->sprite_or_frame = moving_target_cursor->sprite_info;
        image_buffer_cursor->x = (short)moving_target_cursor->x;
        image_buffer_cursor->y = (short)moving_target_cursor->y;
        image_buffer_cursor->flags = 0;
        ++image_buffer_cursor;
        ++moving_target_cursor;
    }
}

void remove_enemy_projectile(void) {
    int bonus_drop_roll;
    if (bonus_index) {
        if (remaining_brick_count > 0) --remaining_brick_count;
        bonus_drop_roll = next_random_value(0, SPELL_SLOT_MAX) - 2;
        switch (bonus_drop_roll) {
            case 5:
                motion_dir = 1;
                spawn_falling_spell(SPELL_ID_ADVANCE_RACKET, 0, moving_target_cursor->x, moving_target_cursor->y);
                break;
            case 3:
                spawn_falling_spell(SPELL_ID_CLEAR_PROJECTILE_FLAGS, 0, moving_target_cursor->x, moving_target_cursor->y);
                break;
            case 0: case 1: case 2:
                spawn_falling_spell(SPELL_ID_CAPTURE_BALL, 0, moving_target_cursor->x, moving_target_cursor->y);
                break;
            case 4:
                break;
        }
    }
    score_state->score += 3 << racket_object->reward_level;
    submit_audio_request(AUDIO_CUE_ENEMY_PROJECTILE_HIT);
    --moving_target_count;
    if (moving_target_number != moving_target_count)
        memcpy(moving_target_cursor, moving_target_cursor + 1, (moving_target_count - moving_target_number) * sizeof(*moving_target_cursor));
    --moving_target_number;
}

void spawn_enemy_projectile(int start_x, int start_y, int flight_phase, int animation_index) {
    if (moving_target_count >= ENEMY_PROJECTILE_CAPACITY) return;
    moving_target_cursor = moving_target_records;
    moving_target_cursor += moving_target_count;
    moving_target_cursor->x = start_x;
    moving_target_cursor->y = start_y;
    moving_target_cursor->velocity_x = -1;
    moving_target_cursor->velocity_y = 1;
    if (next_random_value() & 0x100)
        moving_target_cursor->velocity_x = -moving_target_cursor->velocity_x;
    moving_target_cursor->flight_phase = flight_phase;
    moving_target_cursor->animation_ticks = 0;
    moving_target_cursor->animation_sequence = bonus_animations_by_type[animation_index];
    moving_target_cursor->animation_sequence--;
    moving_target_cursor->sprite_info = enemy_picture + 2;
    moving_target_cursor->hit_points = (int)level_number / 20 + 2;
    moving_target_cursor->flags &= ENEMY_PROJECTILE_CLEAR_FLAG_02;
    if (animation_index != PROJECTILE_ANIMATION_WITH_CAPTURE) moving_target_cursor->flags &= ENEMY_PROJECTILE_CLEAR_CAPTURE;
    else moving_target_cursor->flags |= ENEMY_PROJECTILE_CAPTURE_FLAG;
    submit_audio_request(AUDIO_CUE_ENEMY_PROJECTILE_LAUNCH);
    ++moving_target_count;
}

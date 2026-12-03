#include "vga.h"
#include "gfx.h"
#include "sound.h"
#include "game.h"
#define LEVEL_INTRO_GRACE_TICKS 0x118
#define LEVEL_TIME_LIMIT_SECONDS 100
#define LEVEL_HUD_BOTTOM 0xa6
#define BRICK_ROW_SCAN_X_START 0xa0
#define BRICK_ROW_SCAN_X_END 0x140
#define BRICK_ROW_SCAN_STEP 2
#define VGA_DAC_ENTRY_COUNT 0x100
#define VGA_PALETTE_COMPONENT_BYTES 0x300
#define AUXILIARY_PROJECTILE_CAPACITY 0x18
#define PROJECTILE_TARGET_ENEMY 0
#define PROJECTILE_TARGET_PLAYER 1
#define PLAYER_SHOT_SPRITE_OFFSET 0x35d6
#define ENEMY_ATTACK_FLASH_OFFSET 0x43b6
#define ENEMY_ATTACK_WINDUP_OFFSET 0x3e70
#define ENEMY_IDLE_SPRITE_OFFSET 0x395c
#define ENEMY_DRAW_X 0xf6
#define ENEMY_DRAW_Y 0x46
#define MOUSE_BUTTON_LEFT 1
#define MOUSE_BUTTON_RIGHT 2
#define MOUSE_BUTTON_BOTH 3
#define PLAYER_SHOT_SINGLE_DAMAGE 4
#define PLAYER_SHOT_SPREAD_DAMAGE 1
#define PLAYER_SHOT_SINGLE_SPEED 0x40
#define PLAYER_SHOT_SPREAD_SPEED 0x60
#define PLAYER_SHOT_SPREAD_SIDE_SPEED 0x18
#define ENEMY_BODY_ANCHOR_X 0xf6
#define ENEMY_BODY_ANCHOR_Y 0x56
#define AUDIO_CUE_ENEMY_DEFEATED 0x6b
#define AUDIO_CUE_TIME_EXPIRED 0x6a
#define AUDIO_CUE_GAME_OVER 0x0b
#define AUDIO_CUE_LEVEL_COMPLETE 0x26
#define AUDIO_CUE_TIMER_UPDATE 0x69
#define AUDIO_CUE_ENEMY_HIT 0x25
#define AUDIO_CUE_PLAYER_SHOT 0x66
#define AUDIO_CUE_BRICK_HIT 0x57
#define AUDIO_CUE_ENEMY_FIRE 0x58
#define LEVEL_COMPLETION_BONUS_POINTS 5000
#define ENEMY_DEFEAT_SETTLE_TICKS 0x1388
struct AuxiliaryProjectile auxiliary_projectiles[24];
int last_displayed_time;
int enemy_attack_timer;
/* Main level loop, player shots, enemy attacks, and transition effects. */
typedef unsigned int size_t;
typedef struct BobFrameMetrics BobFrameMetrics;
int total_level_time;
int enemy_max_health;
int enemy_health_current;
int enemy_pattern;

extern struct SpriteFrame bolt_impact_animation_frames[];
extern short audio_stream_flag;
extern short image_buffer_error_code;
extern short page_idx;
extern short page2;
extern short src_page;
extern short dst_page;
union KeyboardHookFlags { short word; unsigned char bytes[2]; };
extern union KeyboardHookFlags hook_flags_word;
extern unsigned char *file_error_state;
extern unsigned char front_page_bufs[];
extern unsigned char back_page_queue[];
extern struct SpriteDrawCommand sprite_commands[];
extern unsigned char *vga_buffer_base;
extern unsigned char *sprite_memory_base;
extern unsigned char *game_sprite_base;
extern struct DisplayModeInfo vga_state;
void save_bios(void);
extern unsigned char current_scan_code;
extern unsigned char keyboard_scan_byte;
extern short mouse_y_mean_recent;
extern short mouse_x_average_recent;
int remaining_level_time;
int last_displayed_enemy_health;
int attack_frame_count;
int attack_delay;

extern unsigned char *file_buf_ptr;
extern void fatal_exit(unsigned error_code, char *error_message);
extern void copy_screen_span_entry(int, int, int, int, int);
extern void handle_s_key(void);
extern void load_monster_art(void);
extern void prep_level(void);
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
extern void spawn_animated_sprite(int x, int y, int velocity_x, int velocity_y, int sprite_bank, struct SpriteFrame *first_frame, int animation_flags);
extern void wait_for_tick(short ticks);
int enemy_shot_countdown;
int enemy_fire_acceleration;
struct AuxiliaryProjectile *bolt_cursor;
int old_display_mode;
int projectile_index;
int hud_flash_ticks;
int enemy_projectile_count;
int attack_cooldown;

extern void plot_transformed_pixel(unsigned char *pixels, int transform_index);
extern void submit_audio_request(int);
extern void set_image_pages(struct SpriteDrawCommand *sprite_update_list, int record_limit, short color_depth, unsigned char *front_page_buffer, unsigned char *back_page_buffer);
extern void redraw_image_region(int, int);
extern int random_in_range(int, int);
extern void fade_dac(void *, int, int, int);
extern void show_page(void);
extern int palette_fade_delay_ticks;
extern int work_value;
extern int temp;
extern void write_vga_palette(void *palette_bytes);
extern unsigned char difficulty_tier_index;
extern unsigned char arcade;
extern unsigned char g_e46b;
extern struct GameProgressState *score_state;
void restore_bios(void);
void save_vga_state(void);
int level_intro_ticks;
int enemy_attack_interval;

extern struct EnemyStageTuning gameplay_tuning_by_stage[];
extern short stored_page_2_index;
extern short page_3;
extern short drawpage;
extern short page3;
extern unsigned short mouse_btn;
extern unsigned short mouse_btn_old;
extern short x_cursor_sensitivity;
extern short mouse_sensitivity_y_axis;
extern void query_mouse_sensitivity(void);
extern void restore_mouse_driver_sensitivity(void);
void adjust(void);
void set_page(void);
extern unsigned char read_vga_pixel_entry(int, int);
extern int sprite_instance_count;
extern int sprite_removal_index;
extern int current_ball_count;
extern int game_ball_slot;
extern struct AnimatedSprite *sprite_current;
extern struct GameBall *current_ball_pointer;
extern struct GameBall game_balls[];
extern void move_auxiliary_projectiles(void);
extern void draw_animated_sprites(void);
int open_brick_x_by_row[175];

extern void update_game_balls(void);
extern void set_mouse_bounds(int, int, int, int);
extern void move_mouse_to(int, int);
extern void update_mouse(void);
void *memmove(void *, const void *, size_t);
void remove_auxiliary_projectile(void);
void remove_animated_sprite(void);
void update(void);
void remove_game_ball(void);
void spawn_game_ball(int x, int y);
extern short history_mouse_x_0;
extern short mouse_y_sample_0;
extern void fill_clipped_vga_rectangle(int page, int left, int top, int right, int bottom, int color);
extern void write_dac_palette(void *, int, int, int);
extern int player_shot_button_latch;
extern struct SpriteDrawCommand *image_buffer_cursor;
extern struct SpriteFrame player_projectile_animation_frames[];
extern void spawn_auxiliary_projectile(int target_type, int damage, int x, int y, int velocity_x, int velocity_y, struct SpriteFrame *frame_sequence);
extern int next_packed_table_value(int *remaining, struct SpriteFrame **cursor);
extern int frames_intersect_inset(struct BobFrameMetrics, int, int, struct BobFrameMetrics, int, int, int, int, int, int);
void *memcpy(void *, const void *, size_t);
extern struct SpriteFrame enemy_projectile_animation_frames[];

/* Filenames for game art, menus, scores, and level assets. */
char *main_palette_fn = "ke_all.pal";
char *title_image_file = "ke_tit.gif";
char *title_data_filename = "ke_tit.dig";
char *menu_image_filename = "ke_menu.gif";
char *menu_sprite_filename = "ke_menu.bob";
char *menu_data_filename = "ke_menu.dig";
char *order_image_filename = "ke_order.gif";
char *order_sprite_filename = "ke_menu.bob";
char *score_image_filename = "ke_score.gif";
char *font_sprite_filename = "ke_font.bob";
char *score_data_filename = "ke_score.dig";
char *high_score_filename = "ke_score.lst";
char *score_background_filename = "ke_score.gif";
char *score_font_filename = "ke_font.bob";
char *end_screen_data_filename = "ke_end.dig";
char *scoref = "ke_score.gif";
char *end_fn = "ke_font.bob";
char *information_data_filename = "ke_infos.dig";
char *brick_sprite_fn = "ke_brick.bob";
char *spell_sprite_fn = "ke_spell.bob";
char *foe_sprite_fn = "ke_nmy.bob";
char *racket_sprite_filename = "ke_rack.bob";
char *fill_sprite_filename = "ke_fill.bob";
char *game_font_filename = "ke_font.bob";
char *digit_sprite_filename = "ke_digit.bob";
char *monster_sprite_filename = "ke_monst.bob";
char *monster_anim_fname = "ke_monst.gif";
char *main_screen_data_filename = "ke_main.dig";
char *level_screen_data_filename = "ke_lvl.dig";
char *game_over_data_filename = "ke_go.dig";
char *pause_screen_data_filename = "ke_pause.dig";
char *publisher_data_filename = "ke_pub.dig";
char *publisher_image_one_filename = "ke_pub1.gif";
char *publisher_image_two_filename = "ke_pub2.gif";
char *publisher_image_three_filename = "ke_pub3.gif";

int run_level(void)
{
    level_intro_ticks = LEVEL_INTRO_GRACE_TICKS;
    hud_flash_ticks = 0;
    old_display_mode = vga_state.viewport_bottom_or_height;
    vga_state.viewport_bottom_or_height = LEVEL_HUD_BOTTOM;
    fade_dac(vga_buffer_base, 0, VGA_DAC_MAX_COMPONENT, 8);
    file_buf_ptr = file_error_state;
    load_monster_art();
    prep_level();
    hook_flags_word.bytes[0] &= 0xf8;
    set_image_pages(sprite_commands, 0x100, 4, front_page_bufs, back_page_queue);
    initialize_level_hud();
    zapbol();
    sprclr();
    aitune();
    wait_for_tick(0);
    wait_for_tick(0);
    plot_transformed_pixel(sprite_memory_base, page2);
    copy_screen_span_entry(page2, 0, src_page, 0, vga_state.buffer_size_or_draw_parameter);
    copy_screen_span_entry(page2, 0, dst_page, 0, vga_state.buffer_size_or_draw_parameter);
    page_idx = page2;
    scan();
    update_enemy_attack_cycle();
    firein();
    fade_dac(vga_buffer_base, VGA_DAC_MAX_COMPONENT, 0, 1);
    do {
        wait_for_tick(3);
        update_level_hud();
        handle_s_key();
        update_enemy_attack_cycle();
        update_auxiliary_projectiles();
        firein();
        animate();
        redraw_image_region(0, 0);
        if (image_buffer_error_code) {
            fatal_exit(image_buffer_error_code, 0);
        }
        show_page();
        if (enemy_health_current <= 0 || remaining_level_time <= 0) {
            --level_intro_ticks;
            --enemy_shot_countdown;
            if (enemy_shot_countdown <= 0) {
                if (enemy_health_current <= 0) {
                    if (!audio_stream_flag) {
                        submit_audio_request(AUDIO_CUE_ENEMY_DEFEATED);
                    }
                    for (enemy_shot_countdown = 0; enemy_shot_countdown < 2; ++enemy_shot_countdown) {
                        spawn_animated_sprite(random_in_range(-0x1e, 0x1e) + 0x106, random_in_range(-0x1e, 0x1e) + 0x56, 0, 0, (int)game_sprite_base, bolt_impact_animation_frames, 1);
                    }
                    enemy_shot_countdown = 8;
                } else {
                    if (!audio_stream_flag) {
                        submit_audio_request(AUDIO_CUE_TIME_EXPIRED);
                    }
                    spawn_animated_sprite(random_in_range(-0x10, 0x10) + (mouse_x_average_recent + 4), (mouse_y_mean_recent + 8) + random_in_range(-0x10, 0x10), 0, 0, (int)game_sprite_base, bolt_impact_animation_frames, 1);
                    enemy_shot_countdown = 0x19;
                }
            }
        }
        if (enemy_health_current <= 0 && level_intro_ticks <= 0) {
            restore_gameplay_display_mode();
            return award_level_completion_bonus();
        }
    } while (level_intro_ticks > 0 && (current_scan_code == keyboard_scan_byte || keyboard_scan_byte != 1));
    restore_gameplay_display_mode();
    return fade_level_to_white();
}

void restore_gameplay_display_mode(void) { vga_state.viewport_bottom_or_height = old_display_mode; }

int fade_level_to_white(void)
{
    submit_audio_request(AUDIO_CUE_GAME_OVER);
    palette_fade_delay_ticks = 2;
    for (work_value = 0; work_value < 0x3f; ++work_value) {
        for (temp = 0; temp < VGA_PALETTE_COMPONENT_BYTES; temp += 3) {
            if (++vga_buffer_base[temp] > VGA_DAC_MAX_COMPONENT)
                vga_buffer_base[temp] = VGA_DAC_MAX_COMPONENT;
        }
        write_vga_palette(vga_buffer_base);
        wait_for_tick(3);
    }
    palette_fade_delay_ticks = 1;
    return 0;
}

int award_level_completion_bonus(void)
{
    submit_audio_request(AUDIO_CUE_LEVEL_COMPLETE);
    if (arcade == 0)
        score_state->score += (LEVEL_COMPLETION_BONUS_POINTS / total_level_time) * remaining_level_time + LEVEL_COMPLETION_BONUS_POINTS;
    palette_fade_delay_ticks = 3;
    fade_dac(vga_buffer_base, 0, -VGA_DAC_MAX_COMPONENT, -1);
    palette_fade_delay_ticks = 1;
    return 1;
}

/* Record the first brick x coordinate on each screen row. */
void scan(void)
{
    int screen_x;
    int screen_y;
    int tile_code;
    for (screen_y = 0; screen_y < LEVEL_HUD_BOTTOM; screen_y++) {
        for (screen_x = BRICK_ROW_SCAN_X_START; screen_x < BRICK_ROW_SCAN_X_END; screen_x += BRICK_ROW_SCAN_STEP) {
            tile_code = (unsigned char)read_vga_pixel_entry(screen_x, screen_y);
            if (tile_code >= 0x18 && tile_code <= 0x27) {
                open_brick_x_by_row[screen_y] = screen_x;
                break;
            }
            if (tile_code >= 0x50 && tile_code <= 0x58) {
                open_brick_x_by_row[screen_y] = screen_x;
                break;
            }
            if (tile_code >= 0x90 && tile_code <= 0xa7) {
                open_brick_x_by_row[screen_y] = screen_x;
                break;
            }
        }
    }
}

/* Resetting the active count drops every enemy bolt. */
void zapbol(void) { enemy_projectile_count = 0; }

/* Reset the draw list before the level starts. */
void sprclr(void) { sprite_instance_count = 0; }

void aitune(void)
{
    enemy_max_health = gameplay_tuning_by_stage[difficulty_tier_index].enemy_health_max;
    enemy_health_current = enemy_max_health;
    last_displayed_enemy_health = enemy_health_current;
    enemy_pattern = ((struct EnemyStageTuning *)((unsigned char *)gameplay_tuning_by_stage + ((difficulty_tier_index << 2) << 2)))->enemy_pattern;
    enemy_attack_interval = ((struct EnemyStageTuning *)((unsigned char *)gameplay_tuning_by_stage + ((difficulty_tier_index << 2) << 2)))->enemy_attack_interval;
    attack_cooldown = enemy_attack_interval;
    attack_delay = ((struct EnemyStageTuning *)((unsigned char *)gameplay_tuning_by_stage + ((difficulty_tier_index << 2) << 2)))->attack_delay;
    enemy_attack_timer = 0;
    attack_frame_count = 7;
    enemy_fire_acceleration = 0xf;
}

void initialize_level_hud(void)
{
    set_mouse_bounds(4, 16, 4, 0x95);
    move_mouse_to(4, 0x52);
    for (temp = 0; temp < 4; ++temp)
        update_mouse();
    total_level_time = LEVEL_TIME_LIMIT_SECONDS;
    remaining_level_time = total_level_time;
    last_displayed_time = remaining_level_time;
}

void update_level_hud(void)
{
    if (remaining_level_time <= 0) {
        remaining_level_time = 0;
        set_mouse_bounds(history_mouse_x_0, mouse_y_sample_0, history_mouse_x_0, mouse_y_sample_0);
    }
    if (remaining_level_time != last_displayed_time) {
        last_displayed_time = remaining_level_time;
        vga_state.viewport_bottom_or_height = old_display_mode;
        fill_clipped_vga_rectangle(drawpage, ((remaining_level_time * 0x6f) / total_level_time) + 0x1c, 0xb3, 0x8b, 0xb9, 0);
        fill_clipped_vga_rectangle(page_idx, ((remaining_level_time * 0x6f) / total_level_time) + 0x1c, 0xb3, 0x8b, 0xb9, 0);
        vga_state.viewport_bottom_or_height = LEVEL_HUD_BOTTOM;
        for (temp = 0; temp < VGA_PALETTE_COMPONENT_BYTES; temp += 3) {
            if ((vga_buffer_base[temp] += 3) > VGA_DAC_MAX_COMPONENT) {
                vga_buffer_base[temp] = VGA_DAC_MAX_COMPONENT;
            }
        }
        hud_flash_ticks = 1;
        submit_audio_request(AUDIO_CUE_TIMER_UPDATE);
    }
    if (enemy_health_current != last_displayed_enemy_health) {
        if (enemy_health_current < 0) {
            enemy_health_current = 0;
            enemy_attack_timer = ENEMY_DEFEAT_SETTLE_TICKS;
        }
        last_displayed_enemy_health = enemy_health_current;
        vga_state.viewport_bottom_or_height = old_display_mode;
        fill_clipped_vga_rectangle(drawpage, ((enemy_health_current * 0x6f) / enemy_max_health) + 0xb4, 0xb3, 0x123, 0xb9, 0);
        fill_clipped_vga_rectangle(page_idx, ((enemy_health_current * 0x6f) / enemy_max_health) + 0xb4, 0xb3, 0x123, 0xb9, 0);
        vga_state.viewport_bottom_or_height = LEVEL_HUD_BOTTOM;
        hud_flash_ticks += 8;
        submit_audio_request(AUDIO_CUE_ENEMY_HIT);
    }
    if (hud_flash_ticks > 0) {
        write_dac_palette(vga_buffer_base, 0, VGA_DAC_ENTRY_COUNT, -hud_flash_ticks);
        --hud_flash_ticks;
    }
}

void firein(void)
{
    if (remaining_level_time > 0) {
        if (!player_shot_button_latch && mouse_btn != MOUSE_BUTTON_BOTH) {
            if (mouse_btn != mouse_btn_old && (mouse_btn & MOUSE_BUTTON_LEFT) == MOUSE_BUTTON_LEFT) {
                submit_audio_request(AUDIO_CUE_PLAYER_SHOT);
                spawn_auxiliary_projectile(PROJECTILE_TARGET_ENEMY, PLAYER_SHOT_SINGLE_DAMAGE, mouse_x_average_recent, mouse_y_mean_recent, PLAYER_SHOT_SINGLE_SPEED, 0, player_projectile_animation_frames);
                history_mouse_x_0 -= 7;
                player_shot_button_latch = 1;
            } else if (mouse_btn != mouse_btn_old && mouse_btn & MOUSE_BUTTON_RIGHT) {
                submit_audio_request(AUDIO_CUE_PLAYER_SHOT);
                spawn_auxiliary_projectile(PROJECTILE_TARGET_ENEMY, PLAYER_SHOT_SPREAD_DAMAGE, mouse_x_average_recent, mouse_y_mean_recent, PLAYER_SHOT_SPREAD_SPEED, PLAYER_SHOT_SPREAD_SIDE_SPEED, player_projectile_animation_frames);
                spawn_auxiliary_projectile(PROJECTILE_TARGET_ENEMY, PLAYER_SHOT_SPREAD_DAMAGE, mouse_x_average_recent, mouse_y_mean_recent, PLAYER_SHOT_SPREAD_SPEED, -PLAYER_SHOT_SPREAD_SIDE_SPEED, player_projectile_animation_frames);
                history_mouse_x_0 -= 7;
                player_shot_button_latch = 1;
            }
        } else {
            player_shot_button_latch = 0;
        }
    }
    image_buffer_cursor->sprite_or_frame = game_sprite_base + PLAYER_SHOT_SPRITE_OFFSET;
    image_buffer_cursor->x = mouse_x_average_recent;
    image_buffer_cursor->y = mouse_y_mean_recent;
    image_buffer_cursor->flags = 0;
    ++image_buffer_cursor;
}

void update_auxiliary_projectiles(void) { if (enemy_projectile_count) move_auxiliary_projectiles(); }

/* Move enemy bolts, test them against the racket and brick field, and draw survivors. */
void move_auxiliary_projectiles(void)
{
    struct BobFrameMetrics *target_bounds;
    struct BobFrameMetrics *shot_frame_info;
    bolt_cursor = auxiliary_projectiles;
    for (projectile_index = 0; projectile_index < enemy_projectile_count; ++projectile_index) {
        bolt_cursor->x += bolt_cursor->velocity_x;
        bolt_cursor->y += bolt_cursor->velocity_y;
        next_packed_table_value(&bolt_cursor->frame_info, &bolt_cursor->frame_offset);
        shot_frame_info = (struct BobFrameMetrics *)(bolt_cursor->sprite_data + bolt_cursor->frame_offset->image_offset);
        if ((bolt_cursor->x >> 4) > 0x150 || (bolt_cursor->x >> 4) < -0x10 || (bolt_cursor->y >> 4) > 0xd8 || (bolt_cursor->y >> 4) < -0x10) {
            remove_auxiliary_projectile();
            continue;
        }
        if (!bolt_cursor->target_type) {
            target_bounds = (struct BobFrameMetrics *)(game_sprite_base + ENEMY_IDLE_SPRITE_OFFSET);
            if (frames_intersect_inset(*target_bounds, ENEMY_DRAW_X, ENEMY_DRAW_Y, *shot_frame_info, bolt_cursor->x >> 4, bolt_cursor->y >> 4, 0xa, 0, 0xa, 0) == -1) {
                enemy_health_current -= bolt_cursor->damage;
                spawn_animated_sprite(bolt_cursor->x >> 4, bolt_cursor->y >> 4, bolt_cursor->velocity_x >> 6, bolt_cursor->velocity_y >> 6, (int)game_sprite_base, bolt_impact_animation_frames, 1);
                remove_auxiliary_projectile();
                continue;
            }
            if (((bolt_cursor->x >> 4) + 5) > open_brick_x_by_row[bolt_cursor->y >> 4]) {
                submit_audio_request(AUDIO_CUE_BRICK_HIT);
                spawn_animated_sprite(bolt_cursor->x >> 4, bolt_cursor->y >> 4, 0, 0, (int)game_sprite_base, bolt_impact_animation_frames, 1);
                remove_auxiliary_projectile();
                continue;
            }
        } else {
            target_bounds = (struct BobFrameMetrics *)(game_sprite_base + PLAYER_SHOT_SPRITE_OFFSET);
            if (frames_intersect_inset(*target_bounds, mouse_x_average_recent, mouse_y_mean_recent, *shot_frame_info, (bolt_cursor->x >> 4) + 8, bolt_cursor->y >> 4, 4, 4, 4, 4) == -1) {
                if (remaining_level_time > 0) {
                    remaining_level_time -= bolt_cursor->damage;
                }
                spawn_animated_sprite(bolt_cursor->x >> 4, bolt_cursor->y >> 4, 0, 0, (int)game_sprite_base, bolt_impact_animation_frames, 1);
                remove_auxiliary_projectile();
                continue;
            }
        }
        image_buffer_cursor->sprite_or_frame = shot_frame_info;
        image_buffer_cursor->x = (unsigned short)(bolt_cursor->x >> 4);
        image_buffer_cursor->y = (unsigned short)(bolt_cursor->y >> 4);
        image_buffer_cursor->flags = 0;
        ++image_buffer_cursor;
        ++bolt_cursor;
    }
}

void remove_auxiliary_projectile(void)
{
    --enemy_projectile_count;
    if (projectile_index != enemy_projectile_count)
        memcpy(bolt_cursor, bolt_cursor + 1, (enemy_projectile_count - projectile_index) * sizeof(*bolt_cursor));
    --projectile_index;
}

void spawn_auxiliary_projectile(int target_type, int damage_amount, int x, int y, int velocity_x, int velocity_y, struct SpriteFrame *frame_sequence)
{
    if (enemy_projectile_count < AUXILIARY_PROJECTILE_CAPACITY) {
        bolt_cursor = auxiliary_projectiles;
        bolt_cursor += enemy_projectile_count;
        bolt_cursor->target_type = target_type;
        bolt_cursor->damage = damage_amount;
        bolt_cursor->x = x << 4;
        bolt_cursor->y = y << 4;
        bolt_cursor->velocity_x = velocity_x;
        bolt_cursor->velocity_y = velocity_y;
        bolt_cursor->frame_info = 0;
        bolt_cursor->frame_offset = frame_sequence - 1;
        bolt_cursor->sprite_data = game_sprite_base;
        ++enemy_projectile_count;
    }
}

void update_enemy_attack_cycle(void)
{
    int monster_x;
    int monster_y;
    int projectile_dx;
    int projectile_dy;
    int emitted_effect;
    monster_x = ENEMY_BODY_ANCHOR_X;
    monster_y = ENEMY_BODY_ANCHOR_Y;
    emitted_effect = 0;
    if (enemy_health_current > 0) {
        --enemy_attack_timer;
        if (enemy_attack_timer <= 0) {
            image_buffer_cursor->sprite_or_frame = game_sprite_base + ENEMY_ATTACK_FLASH_OFFSET;
            image_buffer_cursor->x = ENEMY_DRAW_X;
            image_buffer_cursor->y = ENEMY_DRAW_Y;
            image_buffer_cursor->flags = 0;
            ++image_buffer_cursor;
            emitted_effect = 1;
            --attack_frame_count;
            if (attack_frame_count <= 0) {
                attack_frame_count = 7;
                projectile_dx = ((mouse_x_average_recent - monster_x) << 4) / 0x28;
                projectile_dy = ((random_in_range(-0x1e, 0x1e) + (mouse_y_mean_recent - monster_y)) << 4) / 0x28;
                spawn_auxiliary_projectile(PROJECTILE_TARGET_PLAYER, enemy_pattern, monster_x, monster_y, projectile_dx, projectile_dy, enemy_projectile_animation_frames);
                if (remaining_level_time > 0) {
                    submit_audio_request(AUDIO_CUE_ENEMY_FIRE);
                }
                --attack_cooldown;
                if (attack_cooldown <= 0) {
                    attack_delay -= 2;
                    enemy_attack_timer = attack_delay;
                    attack_cooldown = enemy_attack_interval;
                    --enemy_fire_acceleration;
                    if (enemy_fire_acceleration <= 0) {
                        ++enemy_attack_interval;
                        enemy_fire_acceleration = 0xf;
                    }
                }
            }
        }
        if (!emitted_effect) {
            if (enemy_attack_timer < 0xf || (attack_delay - 0x14) < enemy_attack_timer) {
                image_buffer_cursor->sprite_or_frame = game_sprite_base + ENEMY_ATTACK_WINDUP_OFFSET;
                image_buffer_cursor->x = ENEMY_DRAW_X;
                image_buffer_cursor->y = ENEMY_DRAW_Y;
                image_buffer_cursor->flags = 0;
                ++image_buffer_cursor;
            } else {
                image_buffer_cursor->sprite_or_frame = game_sprite_base + ENEMY_IDLE_SPRITE_OFFSET;
                image_buffer_cursor->x = ENEMY_DRAW_X;
                image_buffer_cursor->y = ENEMY_DRAW_Y;
                image_buffer_cursor->flags = 0;
                ++image_buffer_cursor;
            }
        }
        return;
    }
    image_buffer_cursor->sprite_or_frame = game_sprite_base + ENEMY_ATTACK_FLASH_OFFSET;
    image_buffer_cursor->x = ENEMY_DRAW_X;
    image_buffer_cursor->y = ENEMY_DRAW_Y;
    image_buffer_cursor->flags = 0;
    ++image_buffer_cursor;
}

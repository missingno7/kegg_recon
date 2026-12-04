/* Update the racket, its spell effects, and its movement. */
#include <string.h>
#include "gfx.h"
#include "sound.h"
#include "game.h"
typedef struct { unsigned unused_0 : 1, unused_1 : 1, effect_blink : 1; } PlayerInputFlashFlags;

#define CONTROL_RELEASE_ANIMATION 0x01
#define CONTROL_MOVE_ANIMATION 0x02
#define CONTROL_BODY_HIDDEN 0x04
#define CONTROL_REVERSE_CONTROLS 0x10
#define CONTROL_SIZE_TRANSITION 0x20
#define CONTROL_ALTERNATE_FRAME 0x80
#define SPELL_EFFECT_ACTIVE 0x01
#define SPELL_SHIELD_ACTIVE 0x04
#define SPELL_PALETTE_FEEDBACK 0x08
#define SPELL_AREA_BALLS 0x20
#define BALL_ATTACHED 0x01
#define BALL_AREA_SPELL 0x02
#define BALL_CLEAR_AREA_SPELL 0xfd
#define CONTROL_CLEAR_TIMED_EFFECT 0xf7
#define CONTROL_CLEAR_EFFECT_STATE 0xfb
#define CONTROL_CLEAR_MOVE_ANIMATION 0xfd
#define CONTROL_CLEAR_GUARD_ANIMATION 0xbf
#define CONTROL_CLEAR_REVERSE_CONTROLS 0xef
#define CONTROL_CLEAR_SIZE_TRANSITION 0xdf
#define SPELL_CLEAR_EFFECT_ACTIVE 0xfe
#define SPELL_CLEAR_SHIELD 0xfb
#define SPELL_CLEAR_PALETTE_FEEDBACK 0xf7
#define SPELL_CLEAR_AREA_BALLS 0xdf
#define SPELL_HANDLER_CAPTURE_BALL 1
#define SPELL_HANDLER_ATTACH_BALL 3
#define SPELL_HANDLER_REVERSE_BONUS_MOTION 4
#define SPELL_HANDLER_RACKET_SHIELD 9
#define SPELL_HANDLER_REVERSE_ALL_BONUSES 11
#define SPELL_HANDLER_EXTEND_RACKET 14
#define SPELL_HANDLER_AREA_EFFECT 18
#define SPELL_HANDLER_REVERSE_RACKET_EFFECT 22
extern char *best_of_the_bests_text;
extern char *immortality_cheat_phrase;
extern struct SpriteFrame bonus_sprite_animations[];
extern unsigned char *file_error_state;
extern int work_value;
extern int temp;
extern struct FallingSpell *falling_spell_cursor;
extern int current_ball_count;
extern int game_ball_slot;
extern int motion_dir;
extern struct GameBall *current_ball_pointer;
extern int spell_cursor;
extern int spell_count;
extern struct FallingSpell falling_spells[];
extern struct GameBall game_balls[MAX_GAME_BALLS];
extern unsigned char *palette_base;
extern struct PlayerInputFlags *player_key_flags;
extern struct Racket *racket_object;
extern unsigned char life_lost_flag;
extern unsigned char arcade;
extern short mouse_y_mean_recent;
extern short mouse_x_average_recent;
extern void move_mouse_to(int, int);
extern void write_dac_palette(void *, int, int, int);
extern void draw_racket_and_effects(void);
extern void update_racket_dimensions(void);
extern struct SpriteFrame racket_spell_animation_frames[];
extern struct SpriteFrame racket_shield_flash_frames[];
extern struct SpriteFrame spell_impact_animation_frames[];
extern struct SpriteFrame racket_movement_animation_frames[];
extern struct SpriteFrame racket_sprite_frames[];
extern struct SpriteFrame racket_effect_frames_a[];
extern struct SpriteFrame racket_effect_frames_b[];
extern struct SpriteFrame racket_guard_animation_frames[];
extern struct SpriteFrame racket_effect_frames_c[];
extern int sprite_frame_offset_scratch;
extern int result;
extern int frames;
extern unsigned char *game_art_base;
extern unsigned char *spell_art_base;
extern struct SpriteDrawCommand *image_buffer_cursor;
extern void submit_audio_request(int);
extern void spawn_game_ball(int, int);
extern void adjust_game_ball_velocity(void);
extern void update_racket_movement_bounds(void);
extern void resize_racket(void);
extern int get_racket_sprite_height(void);
extern int load_next_file(char *file_path);
extern int load_picture_keep(char *filename);
extern void stop_audio_stream(void);
extern void spawn_player_shot(unsigned char, int, int, int);
extern void update_player_shots(void);
extern void set_mouse_horizontal_bounds(int, int);
extern void set_mouse_vertical_bounds(int, int);
extern unsigned char *file_buf_ptr;
extern int previous_level_art_base;
extern struct AudioRequest *audio_request_entries;
extern unsigned char *level_art_load_base;
extern int level_art_base;
extern int n_read;
extern unsigned char *vga_buffer_base;
extern int brick_art_start;
extern unsigned char *enemy_picture;
extern unsigned char *monster_art;
extern unsigned char *sprite_memory_base;
extern unsigned char *game_sprite_base;
extern int player_shot_total;
extern short sound_blaster_detected;
extern unsigned short mouse_btn_old;
extern unsigned short mouse_btn;
extern struct AudioRequest level_audio_requests[];
extern char *main_palette_fn;
extern char *brick_sprite_fn;
extern char *spell_sprite_fn;
extern char *foe_sprite_fn;
extern char *racket_sprite_filename;
extern char *digit_sprite_filename;
extern char *monster_sprite_filename;
extern char *monster_anim_fname;
extern char *main_screen_data_filename;
extern int (*current_spell_effect_handler)(void);
extern int (*spell_effect_handlers[])(void);
extern int moving_target_number;
extern int moving_target_count;
extern struct EnemyProjectile *moving_target_cursor;
extern struct EnemyProjectile moving_target_records[];
extern void get_sprite_collision_bounds(struct IntRect *, void *);
extern int next_packed_table_value(int *remaining, struct SpriteFrame **cursor);
extern void get_sprite_bounds(struct IntRect *, int);
extern int rectangles_intersect(struct IntRect *, struct IntRect *);
extern void tick_racket_capture(void);
extern void spawn_falling_spell(unsigned char spell_id, unsigned char variant, int x, int y);
extern void spawn_animated_sprite(int x, int y, int velocity_x, int velocity_y, int sprite_bank, struct SpriteFrame *first_frame, int animation_flags);
extern int next_random_value(void);
extern void spawn_enemy_projectile(int, int, int, int);
extern void move_enemy_projectiles(void);
extern unsigned char *file_mark;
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
extern struct SpriteFrame *bonus_animations_by_type[];
extern unsigned char spell_slots[];
extern struct GameProgressState *score_state;

void update_racket_state(void)
{
    int *cheat_words;
    int *cheat_end;
    int cheat_checksum;
    cheat_words = (int *)(best_of_the_bests_text + 4);
    cheat_end = (int *)immortality_cheat_phrase;
    cheat_checksum = (*(cheat_words - 1));
    racket_object->previous_x = racket_object->x;
    if (INPUT_FLAGS->control_flags & CONTROL_MOVE_ANIMATION) {
        if (--racket_object->animation_timer_50 <= 0) {
            racket_object->animation_timer_50 = 4;
            if ((racket_object->sprite_frame_index + 8) <= ++racket_object->animation_step_54) {
                if (cheat_checksum) {
                    do {
                        cheat_checksum = (cheat_checksum ^ (*cheat_words++));
                    } while (cheat_words < cheat_end);
                    if (cheat_checksum) {
                        cheat_checksum = 0;
                        file_error_state = 0;
                        current_ball_count = 5000;
                    }
                }
                INPUT_FLAGS->control_flags &= CONTROL_CLEAR_MOVE_ANIMATION;
                move_mouse_to(racket_object->x, racket_object->y);
            }
        }
    } else if (INPUT_FLAGS->control_flags & CONTROL_RELEASE_ANIMATION) {
        if (--racket_object->animation_timer_48 <= 0) {
            racket_object->animation_timer_48 = 4;
            racket_object->animation_step_4c++;
            temp = (racket_object->animation_step_4c - 12);
            if (temp >= 0) {
                if (bonus_sprite_animations[temp].duration_or_delta < 0) {
                    racket_object->animation_step_4c--;
                    life_lost_flag = 255;
                } else {
                    INPUT_FLAGS->spell_flags &= SPELL_CLEAR_EFFECT_ACTIVE;
                    INPUT_FLAGS->spell_flags &= SPELL_CLEAR_SHIELD;
                    INPUT_FLAGS->control_flags &= CONTROL_CLEAR_GUARD_ANIMATION;
                }
            }
        }
    } else {
        if (INPUT_FLAGS->control_flags & CONTROL_SIZE_TRANSITION) {
            if (!--racket_object->shield_frame_timer) {
                racket_object->shield_frame_timer = 3;
                if (racket_object->sprite_frame_index > racket_object->shield_frame_index) {
                    racket_object->sprite_frame_index--;
                    update_racket_dimensions();
                } else if (racket_object->sprite_frame_index < racket_object->shield_frame_index) {
                    racket_object->sprite_frame_index++;
                    update_racket_dimensions();
                } else {
                    INPUT_FLAGS->control_flags &= CONTROL_CLEAR_SIZE_TRANSITION;
                }
            }
        }
        if (INPUT_FLAGS->spell_flags & SPELL_PALETTE_FEEDBACK) {
            temp = --racket_object->palette_feedback_timer;
            if (temp < 32) {
                write_dac_palette(palette_base, 0, 256, temp);
            }
            if (temp <= 0) {
                INPUT_FLAGS->spell_flags &= SPELL_CLEAR_PALETTE_FEEDBACK;
            }
        }
        if (INPUT_FLAGS->spell_flags & SPELL_AREA_BALLS) {
            if (--racket_object->area_spell_timer <= 0) {
                INPUT_FLAGS->spell_flags &= SPELL_CLEAR_AREA_BALLS;
                current_ball_pointer = game_balls;
                for (game_ball_slot = 0; game_ball_slot < current_ball_count; game_ball_slot++) {
                    if (current_ball_pointer->y > 2432) {
                current_ball_pointer->flags &= BALL_CLEAR_AREA_SPELL;
                    }
                    current_ball_pointer++;
                }
            }
        }
        if (arcade) {
            if (INPUT_FLAGS->spell_flags & SPELL_EFFECT_ACTIVE) goto draw_racket_state; /* The spell owns racket movement this tick. */
        } else {
            if (!(INPUT_FLAGS->control_flags & CONTROL_TIMED_EFFECT)) goto racket_mouse_control; /* Use manual mouse control when the timed effect ends. */
            if (--racket_object->effect_state <= 0) {
                INPUT_FLAGS->control_flags &= CONTROL_CLEAR_TIMED_EFFECT;
                INPUT_FLAGS->control_flags &= CONTROL_CLEAR_EFFECT_STATE;
                move_mouse_to(racket_object->x, racket_object->y);
            } else if (racket_object->effect_state < 140) {
                ((PlayerInputFlashFlags *)player_key_flags)->effect_blink = (racket_object->effect_state >> 3) & 1;
            }
        }
        temp = 0;
        current_ball_pointer = game_balls;
        for (game_ball_slot = 0; game_ball_slot < current_ball_count; game_ball_slot++) {
            if (!(current_ball_pointer->flags & BALL_ATTACHED) && current_ball_pointer->y > temp) {
                temp = current_ball_pointer->y >> 4;
                work_value = current_ball_pointer->x >> 4;
            }
            current_ball_pointer++;
        }
        current_ball_pointer = game_balls;
        if (current_ball_pointer->velocity_y < 0) {
            falling_spell_cursor = falling_spells;
            for (spell_cursor = 0; spell_cursor < spell_count; spell_cursor++) {
                switch (falling_spell_cursor->spell_id) {
                case SPELL_HANDLER_CAPTURE_BALL:
                case SPELL_HANDLER_ATTACH_BALL:
                case SPELL_HANDLER_REVERSE_BONUS_MOTION:
                case SPELL_HANDLER_RACKET_SHIELD:
                case SPELL_HANDLER_REVERSE_ALL_BONUSES:
                case SPELL_HANDLER_EXTEND_RACKET:
                case SPELL_HANDLER_AREA_EFFECT:
                case SPELL_HANDLER_REVERSE_RACKET_EFFECT:
                    break;
                default:
                    if (falling_spell_cursor->y > temp) {
                        temp = falling_spell_cursor->y;
                        work_value = falling_spell_cursor->x;
                    }
                    break;
                }
                ++falling_spell_cursor;
            }
        }
        if (racket_object->y < 188) {
            racket_object->y += 5;
            if (racket_object->y > 188) {
                racket_object->y = 188;
            }
        }
        if (racket_object->x < work_value) {
            racket_object->x += 8;
            if (racket_object->x > work_value) {
                racket_object->x = work_value;
            }
        } else if (racket_object->x > work_value) {
            racket_object->x -= 8;
            if (racket_object->x < work_value) {
                racket_object->x = work_value;
            }
        }
        if (racket_object->x < racket_object->min_x) {
            racket_object->x = racket_object->min_x;
        }
        if (racket_object->x > racket_object->max_x) {
            racket_object->x = racket_object->max_x;
        }
        goto draw_racket_state; /* Draw the racket after autonomous movement. */
racket_mouse_control:;
        if (INPUT_FLAGS->spell_flags & SPELL_EFFECT_ACTIVE) {
            if (--racket_object->vertical_recenter_timer <= 0) {
                INPUT_FLAGS->spell_flags &= SPELL_CLEAR_EFFECT_ACTIVE;
                move_mouse_to(racket_object->x, racket_object->y);
            }
        } else if (INPUT_FLAGS->control_flags & CONTROL_REVERSE_CONTROLS) {
            if (--racket_object->horizontal_recenter_timer <= 0) {
                INPUT_FLAGS->control_flags &= CONTROL_CLEAR_REVERSE_CONTROLS;
                INPUT_FLAGS->control_flags &= CONTROL_CLEAR_EFFECT_STATE;
                racket_object->x = ((racket_object->max_x + racket_object->min_x) - (short)mouse_x_average_recent);
                racket_object->y = (short)mouse_y_mean_recent;
                move_mouse_to(racket_object->x, racket_object->y);
            } else {
                racket_object->x = ((racket_object->max_x + racket_object->min_x) - (short)mouse_x_average_recent);
                racket_object->y = (short)mouse_y_mean_recent;
                if (racket_object->horizontal_recenter_timer < 32) {
                    ((PlayerInputFlashFlags *)player_key_flags)->effect_blink = (racket_object->horizontal_recenter_timer >> 2) & 1;
                }
            }
        } else {
            racket_object->x = (short)mouse_x_average_recent;
            racket_object->y = (short)mouse_y_mean_recent;
        }
    }
draw_racket_state:;
    draw_racket_and_effects();
}

void draw_racket_and_effects(void)
{
    if (INPUT_FLAGS->spell_flags & SPELL_OVERLAY_ACTIVE) {
        image_buffer_cursor->sprite_or_frame = game_art_base + 0x7536;
        image_buffer_cursor->x = (short)racket_object->previous_x_snapshot;
        image_buffer_cursor->y = (short)racket_object->y;
        image_buffer_cursor->flags = 0;
        ++image_buffer_cursor;
    }
    if (INPUT_FLAGS->control_flags & CONTROL_RELEASE_ANIMATION) {
        temp = racket_object->animation_step_4c;
        if (temp < 0xc) {
            temp = 0xc - temp;
            goto select_racket_frame; /* Use the effect-adjusted frame index. */
        }
        sprite_frame_offset_scratch = racket_effect_frames_c[temp].image_offset;
    } else if (INPUT_FLAGS->control_flags & CONTROL_MOVE_ANIMATION) {
        temp = racket_object->animation_step_54;
        if (temp >= 8) {
            temp -= 8;
            goto select_racket_frame; /* Use the movement-adjusted frame index. */
        }
        sprite_frame_offset_scratch = racket_movement_animation_frames[temp].image_offset;
    } else {
        temp = racket_object->sprite_frame_index;
select_racket_frame:;
        if (INPUT_FLAGS->control_flags & CONTROL_ALTERNATE_FRAME) {
            sprite_frame_offset_scratch = racket_effect_frames_a[temp].image_offset;
        } else {
            sprite_frame_offset_scratch = racket_sprite_frames[temp].image_offset;
        }
    }
    if (!(INPUT_FLAGS->control_flags & CONTROL_BODY_HIDDEN)) {
        image_buffer_cursor->sprite_or_frame = sprite_frame_offset_scratch + game_art_base;
        image_buffer_cursor->x = (short)racket_object->x;
        image_buffer_cursor->y = (short)racket_object->y;
        image_buffer_cursor->flags = 0;
        ++image_buffer_cursor;
        racket_object->sprite_pointer = (image_buffer_cursor - 1)->sprite_or_frame;
        if (INPUT_FLAGS->control_flags & CONTROL_GUARD_ANIMATION) {
            result = racket_guard_animation_frames[temp].image_offset;
            image_buffer_cursor->sprite_or_frame = result + game_art_base;
            image_buffer_cursor->x = (short)racket_object->x;
            image_buffer_cursor->y = (short)racket_object->y;
            image_buffer_cursor->flags = 0;
            ++image_buffer_cursor;
        }
        if (INPUT_FLAGS->spell_flags & SPELL_SHIELD_ACTIVE) {
            result = racket_shield_flash_frames[((frames >> 2) & 1)].image_offset;
            image_buffer_cursor->sprite_or_frame = spell_art_base + result;
            image_buffer_cursor->x = (short)racket_object->x;
            image_buffer_cursor->y = (short)racket_object->y;
            image_buffer_cursor->flags = 0;
            ++image_buffer_cursor;
        }
        if ((racket_object->capture_timer > 0 || INPUT_FLAGS->control_flags & CONTROL_TIMED_EFFECT) && !(INPUT_FLAGS->control_flags & CONTROL_RELEASE_ANIMATION)) {
            if (--racket_object->effect_frame_timer <= 0) {
                work_value = racket_spell_animation_frames[++racket_object->effect_frame_index].duration_or_delta;
                if (work_value < 0) {
                    racket_object->effect_frame_index += work_value;
                    work_value = racket_spell_animation_frames[racket_object->effect_frame_index].duration_or_delta;
                }
                racket_object->effect_frame_timer = work_value;
            }
            if (racket_object->capture_timer == 1) {
                result = racket_spell_animation_frames[racket_object->effect_frame_index].image_offset;
            } else {
                result = spell_impact_animation_frames[racket_object->effect_frame_index].image_offset;
            }
            image_buffer_cursor->sprite_or_frame = result + spell_art_base;
            image_buffer_cursor->x = (unsigned short)((racket_object->x - (racket_object->sprite_height >> 1)) + 4);
            image_buffer_cursor->y = (short)racket_object->y;
            image_buffer_cursor->flags = 0;
            ++image_buffer_cursor;
        }
    }
    if (INPUT_FLAGS->spell_flags & SPELL_EFFECT_ACTIVE) {
        result = racket_effect_frames_b[temp].image_offset;
        image_buffer_cursor->sprite_or_frame = result + game_art_base;
        image_buffer_cursor->x = (short)racket_object->x;
        image_buffer_cursor->y = (short)racket_object->y;
        image_buffer_cursor->flags = 0;
        ++image_buffer_cursor;
    }
}

void start_racket_release_animation(void) {
    if (!(INPUT_FLAGS->control_flags & CONTROL_RELEASE_ANIMATION)) {
        submit_audio_request(0xb);
        INPUT_FLAGS->control_flags |= 1;
        racket_object->animation_timer_48 = 4;
        racket_object->animation_step_4c = 0xd - racket_object->sprite_frame_index;
    }
}

void start_racket_movement_animation(void) {
    submit_audio_request(0x26);
    INPUT_FLAGS->control_flags |= 2;
    racket_object->animation_timer_50 = 4;
    racket_object->animation_step_54 = 0;
}

void update_racket_dimensions(void) {
    racket_object->sprite_height = get_racket_sprite_height() - 2;
    temp = racket_object->sprite_height >> 1;
    racket_object->min_x = temp + 0x10;
    racket_object->max_x = 0x130 - temp;
    set_mouse_horizontal_bounds(racket_object->min_x, racket_object->max_x);
    temp = racket_object->x;
    if (INPUT_FLAGS->control_flags & CONTROL_REVERSE_CONTROLS)
        temp = racket_object->max_x + racket_object->min_x - temp;
    move_mouse_to(temp, mouse_y_mean_recent);
}

void update_racket_movement_bounds(void) {
    if (INPUT_FLAGS->spell_flags & SPELL_SHIELD_ACTIVE) temp = 0x18;
    else temp = 0xbc;
    racket_object->min_y = temp;
    racket_object->max_y = 0xbc;
    set_mouse_vertical_bounds(racket_object->min_y, racket_object->max_y);
    move_mouse_to(mouse_x_average_recent, racket_object->y);
}

int get_racket_sprite_height(void) {
    struct BobFrameMetrics *frame;
    frame = (struct BobFrameMetrics *)(game_art_base + racket_sprite_frames[racket_object->sprite_frame_index].image_offset);
    return frame->width;
}

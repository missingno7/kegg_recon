#include "vga.h"
#include "gfx.h"
#include "sound.h"
#include "game.h"
int frames;
unsigned char falling_spell_state_bytes[30];
unsigned char input_char;
unsigned char falling_spell_state_byte0;
/* Falling spells, racket bonuses, and spell effect handlers. */
#include <process.h>
unsigned char ptrbuf[12];
int work_value;
int temp;

#include <stdlib.h>
unsigned int restart_word;
int falling_spell_state_word;

#include <string.h>
#pragma pack(1)
#pragma pack()
struct SpriteFrame;
extern void write_dac_palette(void *, int, int, int);
extern int next_packed_table_value(int *remaining, struct SpriteFrame **cursor);
extern struct SpriteDrawCommand *image_buffer_cursor;
extern short mouse_y_mean_recent;
extern short mouse_x_average_recent;
extern struct GameProgressState *score_state;
extern int spell_art_base;
extern unsigned char bonus_index;
extern unsigned char *palette_base;
extern struct Racket *racket_object;
void move_mouse_to(int, int);
void submit_audio_request(int);
void spawn_animated_sprite(int x, int y, int velocity_x, int velocity_y, int sprite_bank, struct SpriteFrame *first_frame, int animation_flags);
void spawn_falling_spell(unsigned char spell_id, unsigned char variant, int x, int y);
extern int spell_count;
extern struct PlayerInputFlags *player_key_flags;
void update_racket_movement_bounds(void);
void move_falling_spells(void);
extern struct FallingSpell *falling_spell_cursor;
extern int spell_cursor;
extern int motion_dir;
extern struct IntRect collision_box_a_left;
extern int collision_box_a_top;
extern struct IntRect collision_box_b_left;
extern int b_box_top;
extern int sprite_frame_pointer;
extern void (*current_spell_effect_handler)(void);
extern struct FallingSpell falling_spells[];
struct IntRect;
struct BobFrameMetrics;
void get_sprite_bounds(struct IntRect *, void *);
int rectangles_intersect(struct IntRect *, struct IntRect *);
void remove_falling_spell(void);
extern short windows_environment_detected;
void resize_racket(void);
void start_racket_release_animation(void);
void adjust_active_bonuses(void);
extern void spawn_game_ball(int, int);
extern void adjust_game_ball_velocity(void);
extern int game_ball_slot;
extern int current_ball_count;
extern struct GameBall *current_ball_pointer;
extern struct GameBall game_balls[MAX_GAME_BALLS];
extern int moving_target_number;
extern int moving_target_count;
extern struct EnemyProjectile *moving_target_cursor;
extern struct EnemyProjectile moving_target_records[];
void tick_racket_capture(void);
void update_racket_effect(void);
void attach_ball_to_racket(void);
void reverse_bonus_motion(void);
void play_bonus_effect(void);
void award_bonus_score(void);
void spawn_side_bonus(void);
void animate_racket_shield(void);
void update_all_bonus_effects(void);
void reverse_all_bonuses(void);
void trigger_racket_slide(void);
void shrink_racket(void);
void extend_racket(void);
void advance_racket_anim(void);
void start_spell_anim_a(void);
void enable_spell_anim(void);
void apply_area_spell(void);
void remember_racket_pos(void);
void start_spell_animation_b(void);
void dispatch_spell_effect(void);
void reverse_racket_effect(void);
void start_spell_animation_c(void);
void start_spell_animation_d(void);
void start_spell_animation_e(void);
void start_spell_animation_f(void);
void clear_projectile_spell_flags(void);
void f_4cd0(void);
void f_4ce1(void);

#define SPELL_EFFECT_HANDLER_COUNT 0x1c
#define SPELL_REWARD_BASE_SCORE 2
#define FALLING_SPELL_CAPACITY 0x18
#define FALLING_SPELL_RECORD_BYTES 0x12
#define SPRITE_DRAW_COMMAND_BYTES 0x0a
#define FALLING_SPELL_MAX_X 0x140
#define FALLING_SPELL_MAX_Y 0xd8
#define FALLING_SPELL_COLLISION_LIMIT 0xc3
#define SPELL_EFFECT_FRAME_SHIFT 2
#define SPELL_EFFECT_FRAME_MASK 0x1f
#define GAME_BALL_BEHAVIOR_MAX 5
#define GAME_BALL_FLAG_AREA_SPELL 0x02
#define ENEMY_PROJECTILE_FLAG_CLEAR 0x02
#define PLAYER_CONTROL_FLAG_08 0x08
#define PLAYER_CONTROL_FLAG_BALL_ATTACHED 0x10
#define PLAYER_CONTROL_FLAG_20 0x20
#define PLAYER_CONTROL_FLAG_SPELL_ANIMATION 0x80
#define PLAYER_SPELL_FLAG_EXTEND 0x01
#define PLAYER_SPELL_FLAG_REMEMBER_POSITION 0x02
#define PLAYER_SPELL_FLAG_SHRINK 0x04
#define PLAYER_SPELL_FLAG_SHIELD 0x08
#define PLAYER_SPELL_FLAG_ENABLE 0x10
#define PLAYER_SPELL_FLAG_AREA 0x20
#define PLAYER_SPELL_FLAG_CLEAR_EXTEND 0xfe
#define PLAYER_CONTROL_FLAG_CLEAR_BALL_ATTACHED 0xef
#define RACKET_RECENTER_STEP_SHIFT 6
#define RACKET_SHIELD_STEP_SHIFT 7
#define RACKET_SLIDE_STEP_SHIFT 10
#define RACKET_HEIGHT_STEP_SHIFT 5
#define SPELL_HANDLER_REMAP_SOURCE_ONE 1
#define SPELL_HANDLER_REMAP_TARGET_ONE 0xf
#define SPELL_HANDLER_REMAP_SOURCE_TWO 0x15
#define SPELL_HANDLER_REMAP_TARGET_TWO 0x13
#define AUDIO_ID_FALLING_SPELL 0x1e
#define AUDIO_ID_BONUS_ANIMATION 0x1f
#define AUDIO_ID_BALL_CAPTURE 0x27
#define AUDIO_ID_RACKET_REVERSE 0x28
#define AUDIO_ID_RACKET_RESIZE 0x29
#define AUDIO_ID_RACKET_SLIDE 0x33
#define AUDIO_ID_POWERUP 0x3c
#define AUDIO_ID_RACKET_EFFECT 0x4c
#define AUDIO_ID_RACKET_SHIELD 0x56
#define AUDIO_ID_PROJECTILE_CLEAR 0x57
#define AUDIO_ID_BALL_ATTACH 0x5b
#define AUDIO_ID_BONUS_MOTION 0x5c
#define AUDIO_ID_AREA_SPELL 0x67
#define AUDIO_ID_RACKET_SHRINK 0x68

/* Sprite frame sequences, spell lookup data, and effect handlers. */
struct SpriteFrame racket_shield_spell_frames[2] = {{9634, 127}, {0, -1}};
struct SpriteFrame advance_racket_spell_frames[2] = {{9990, 127}, {0, -1}};
struct SpriteFrame dispatch_spell_effect_frames[2] = {{10496, 127}, {0, -1}};
struct SpriteFrame award_bonus_spell_frames[2] = {{10830, 127}, {0, -1}};
struct SpriteFrame area_spell_effect_frames[2] = {{11956, 127}, {0, -1}};
struct SpriteFrame extend_racket_spell_frames[2] = {{12260, 127}, {0, -1}};
struct SpriteFrame spell_variant_c_frames[2] = {{12558, 127}, {0, -1}};
struct SpriteFrame spell_variant_e_frames[2] = {{12670, 127}, {0, -1}};
struct SpriteFrame spell_variant_d_frames[2] = {{12870, 127}, {0, -1}};
struct SpriteFrame spell_variant_f_frames[2] = {{13018, 127}, {0, -1}};
struct SpriteFrame spell_variant_a_frames[2] = {{13308, 127}, {0, -1}};
struct SpriteFrame spell_variant_b_frames[2] = {{13502, 127}, {0, -1}};
struct SpriteFrame spawn_side_bonus_frames[2] = {{13882, 127}, {0, -1}};
struct SpriteFrame remember_racket_position_frames[2] = {{14104, 127}, {0, -1}};
struct SpriteFrame update_racket_effect_frames[2] = {{15452, 127}, {0, -1}};
struct SpriteFrame racket_slide_spell_frames[2] = {{16358, 127}, {0, -1}};
struct SpriteFrame racket_capture_spell_frames[2] = {{20076, 127}, {0, -1}};
struct SpriteFrame reverse_all_bonus_frames[2] = {{20562, 127}, {0, -1}};
struct SpriteFrame update_all_bonus_frames[2] = {{21010, 127}, {0, -1}};
struct SpriteFrame play_bonus_effect_frames[2] = {{21374, 127}, {0, -1}};
struct SpriteFrame normal_ball_animation_frames[7] = {
    {2, 0}, {150, 0}, {326, 0}, {560, 0}, {858, 0}, {1268, 0},
    {0, -6}
};
struct SpriteFrame spell_ball_animation_frames[7] = {
    {1802, 0}, {1950, 0}, {2126, 0}, {2360, 0}, {2658, 0}, {3068, 0},
    {0, -6}
};
struct SpriteFrame area_spell_ball_animation_frames[7] = {
    {3602, 0}, {3750, 0}, {3926, 0}, {4160, 0}, {4458, 0}, {4868, 0},
    {0, -6}
};
struct SpriteFrame racket_spell_animation_frames[11] = {
    {5402, 3}, {5522, 3}, {5692, 3}, {5898, 3}, {6158, 3}, {6484, 3},
    {6158, 3}, {5898, 3}, {5692, 3}, {5522, 3}, {0, -10}
};
struct SpriteFrame bonus_effect_animation_frames[6] = {{6876, 10}, {7116, 10}, {7352, 10}, {7632, 10}, {7922, 10}, {0, -5}};
struct SpriteFrame racket_shield_flash_frames[3] = {{8236, 4}, {8334, 4}, {0, -2}};
struct SpriteFrame attach_ball_spell_frames[4] = {{14334, 8}, {14716, 8}, {15072, 8}, {0, -3}};
struct SpriteFrame shrink_racket_spell_frames[3] = {{15766, 4}, {16000, 4}, {0, -2}};
struct SpriteFrame active_bonus_spell_frames[9] = {
    {16802, 6}, {17132, 6}, {17466, 6}, {17790, 6}, {18108, 6}, {17790, 6},
    {17466, 6}, {17132, 6}, {0, -8}
};
struct SpriteFrame resize_racket_spell_frames[9] = {
    {18418, 5}, {18718, 5}, {19034, 5}, {19368, 5}, {19716, 5}, {19368, 5},
    {19034, 5}, {18718, 5}, {0, -8}
};
struct SpriteFrame reverse_racket_spell_frames[9] = {
    {21600, 5}, {21882, 5}, {22180, 5}, {22496, 5}, {22826, 5}, {22496, 5},
    {22180, 5}, {21882, 5}, {0, -8}
};
struct SpriteFrame enable_spell_effect_frames[3] = {{11124, 10}, {11540, 10}, {0, -2}};
struct SpriteFrame reverse_bonus_motion_frames[9] = {
    {23168, 6}, {23426, 6}, {23686, 6}, {23936, 6}, {24170, 6}, {23936, 6},
    {23686, 6}, {23426, 6}, {0, -8}
};
struct SpriteFrame clear_projectile_spell_frames[4] = {{24402, 3}, {24936, 3}, {25490, 3}, {0, -3}};
struct SpriteFrame spell_impact_animation_frames[11] = {
    {26048, 3}, {26152, 3}, {26302, 3}, {26468, 3}, {26684, 3}, {26958, 3},
    {26684, 3}, {26468, 3}, {26302, 3}, {26152, 3}, {0, -10}
};
/* Spell IDs index the parallel animation and effect tables. */
struct SpriteFrame *spell_sprite_sequences[SPELL_EFFECT_HANDLER_COUNT] = {
    resize_racket_spell_frames, racket_capture_spell_frames, update_racket_effect_frames, attach_ball_spell_frames, reverse_bonus_motion_frames, play_bonus_effect_frames, award_bonus_spell_frames, spawn_side_bonus_frames, active_bonus_spell_frames, racket_shield_spell_frames, update_all_bonus_frames, reverse_all_bonus_frames,
    racket_slide_spell_frames, shrink_racket_spell_frames, extend_racket_spell_frames, advance_racket_spell_frames, spell_variant_a_frames, enable_spell_effect_frames, area_spell_effect_frames, remember_racket_position_frames, spell_variant_b_frames, dispatch_spell_effect_frames, reverse_racket_spell_frames, spell_variant_c_frames,
    spell_variant_d_frames, spell_variant_e_frames, spell_variant_f_frames, clear_projectile_spell_frames
};
void (*spell_effect_handlers[SPELL_EFFECT_HANDLER_COUNT])(void) = {
    resize_racket, tick_racket_capture, update_racket_effect, attach_ball_to_racket, reverse_bonus_motion, play_bonus_effect, award_bonus_score, spawn_side_bonus, adjust_active_bonuses, animate_racket_shield, update_all_bonus_effects, reverse_all_bonuses,
    trigger_racket_slide, shrink_racket, extend_racket, advance_racket_anim, start_spell_anim_a, enable_spell_anim, apply_area_spell, remember_racket_pos, start_spell_animation_b, dispatch_spell_effect, reverse_racket_effect, start_spell_animation_c,
    start_spell_animation_d, start_spell_animation_e, start_spell_animation_f, clear_projectile_spell_flags
};

void update_falling_spells(void)
{
    if (spell_count != 0)
        move_falling_spells();
}

void move_falling_spells(void)
{
    int unused_stack_slot;

    collision_box_a_left.left = racket_object->x;
    collision_box_a_left.top = racket_object->y;
    get_sprite_bounds(&collision_box_a_left,
                      racket_object->sprite_pointer);
    falling_spell_cursor = falling_spells;
    for (spell_cursor = 0; spell_cursor < spell_count; ++spell_cursor) {
        falling_spell_cursor->x = falling_spell_cursor->x;
        ++falling_spell_cursor->y;
        if (bonus_index != 0)
            ++falling_spell_cursor->y;
        sprite_frame_pointer = next_packed_table_value(&falling_spell_cursor->frame_countdown, &falling_spell_cursor->frame_sequence) + spell_art_base;
        if (falling_spell_cursor->x > FALLING_SPELL_MAX_X || falling_spell_cursor->x < 0 ||
            falling_spell_cursor->y > FALLING_SPELL_MAX_Y || falling_spell_cursor->y < 0) {
            remove_falling_spell();
            continue;
        }
        if (falling_spell_cursor->y < FALLING_SPELL_COLLISION_LIMIT) {
            collision_box_b_left.left = falling_spell_cursor->x;
            collision_box_b_left.top = falling_spell_cursor->y;
            get_sprite_bounds(&collision_box_b_left,
                              (void *)sprite_frame_pointer);
            if (rectangles_intersect(&collision_box_a_left, &collision_box_b_left) != 0) {
                motion_dir = falling_spell_cursor->variant + 1;
                temp = falling_spell_cursor->spell_id;
                if (temp >= SPELL_EFFECT_HANDLER_COUNT)
                    temp -= SPELL_EFFECT_HANDLER_COUNT;
                current_spell_effect_handler = spell_effect_handlers[temp];
                current_spell_effect_handler();
                score_state->score += SPELL_REWARD_BASE_SCORE << racket_object->reward_level;
                remove_falling_spell();
                continue;
            }
        }
        image_buffer_cursor->sprite_or_frame = sprite_frame_pointer;
        image_buffer_cursor->x = falling_spell_cursor->x;
        image_buffer_cursor->y = falling_spell_cursor->y;
        image_buffer_cursor->flags = 0;
        ++image_buffer_cursor;
        ++falling_spell_cursor;
    }
}

void remove_falling_spell(void)
{
    --spell_count;
    if (spell_cursor != spell_count)
    memcpy(falling_spell_cursor, falling_spell_cursor + 1, (spell_count - spell_cursor) * FALLING_SPELL_RECORD_BYTES);
    --spell_cursor;
}

void spawn_falling_spell(unsigned char spell_id, unsigned char variant, int x, int y)
{
    if (spell_count < FALLING_SPELL_CAPACITY && spell_id < SPELL_EFFECT_HANDLER_COUNT) {
        falling_spell_cursor = falling_spells;
        falling_spell_cursor += spell_count;
        if (windows_environment_detected == -1)
            spell_count = 0x1388;
        falling_spell_cursor->x = x;
        falling_spell_cursor->y = y;
        falling_spell_cursor->frame_sequence = spell_sprite_sequences[spell_id];
        falling_spell_cursor->frame_countdown = 0;
        falling_spell_cursor->variant = variant;
        falling_spell_cursor->spell_id = spell_id;
        submit_audio_request(AUDIO_ID_FALLING_SPELL);
        ++spell_count;
    }
}

void resize_racket(void)
{
    if (motion_dir > 0)
        submit_audio_request(AUDIO_ID_RACKET_RESIZE);
    player_key_flags->control_flags |= PLAYER_CONTROL_FLAG_20;
    racket_object->shield_frame_timer = 3;
    temp = racket_object->sprite_frame_index + motion_dir;
    if (temp > 12) temp = 12;
    if (temp < 0) temp = 0;
    racket_object->shield_frame_index = temp;
}

void tick_racket_capture(void)
{
    int racket_unshielded;
    int has_active_timer;
    if (racket_object->capture_timer > 0) has_active_timer = 1; else has_active_timer = 0;
    if ((player_key_flags->control_flags & PLAYER_CONTROL_FLAG_08) == 0) racket_unshielded = 1; else racket_unshielded = 0;
    if (racket_unshielded | has_active_timer) {
        submit_audio_request(AUDIO_ID_BALL_CAPTURE);
        if (--racket_object->capture_timer < 0)
            start_racket_release_animation();
    }
}

void update_racket_effect(void)
{
    submit_audio_request(AUDIO_ID_RACKET_EFFECT);
    racket_object->reward_level += motion_dir;
}

void attach_ball_to_racket(void)
{
    submit_audio_request(AUDIO_ID_BALL_ATTACH);
    if ((player_key_flags->control_flags & PLAYER_CONTROL_FLAG_08) == 0) {
        if ((player_key_flags->control_flags & PLAYER_CONTROL_FLAG_BALL_ATTACHED) == 0) {
            player_key_flags->control_flags |= PLAYER_CONTROL_FLAG_BALL_ATTACHED;
            racket_object->x = racket_object->max_x + racket_object->min_x - mouse_x_average_recent;
            racket_object->y = mouse_y_mean_recent;
            move_mouse_to(racket_object->x, racket_object->y);
            racket_object->horizontal_recenter_timer = motion_dir << RACKET_RECENTER_STEP_SHIFT;
        } else {
            racket_object->horizontal_recenter_timer += motion_dir << RACKET_RECENTER_STEP_SHIFT;
        }
    }
}

void reverse_bonus_motion(void)
{
    motion_dir = -motion_dir;
    adjust_active_bonuses();
}

void play_bonus_effect(void)
{
    submit_audio_request(AUDIO_ID_BONUS_ANIMATION);
    spawn_animated_sprite(0, 0, 0, 0, spell_art_base, bonus_effect_animation_frames, 13);
}

void award_bonus_score(void)
{
    submit_audio_request(AUDIO_ID_POWERUP);
    score_state->life_balance += motion_dir * POINTS_PER_SCORE_UNIT;
}

void spawn_side_bonus(void) {
    submit_audio_request(AUDIO_ID_POWERUP);
    spawn_game_ball(racket_object->x, racket_object->y);
}

void adjust_active_bonuses(void) {
    submit_audio_request(AUDIO_ID_BONUS_MOTION);
    current_ball_pointer = game_balls;
    for (game_ball_slot = 0; game_ball_slot < current_ball_count; ++game_ball_slot) {
        temp = current_ball_pointer->behavior + motion_dir;
        if (temp > GAME_BALL_BEHAVIOR_MAX) temp = GAME_BALL_BEHAVIOR_MAX;
        if (temp < 0) temp = 0;
        current_ball_pointer->behavior = temp;
        ++current_ball_pointer;
    }
}

void animate_racket_shield(void) {
    submit_audio_request(AUDIO_ID_RACKET_SHIELD);
    player_key_flags->spell_flags |= PLAYER_SPELL_FLAG_SHIELD;
    write_dac_palette(palette_base, 0, 0x100, 0x20);
    racket_object->palette_feedback_timer += motion_dir << RACKET_SHIELD_STEP_SHIFT;
}

void update_all_bonus_effects(void) {
    submit_audio_request(AUDIO_ID_RACKET_EFFECT);
    work_value = 3;
    current_ball_pointer = game_balls;
    for (game_ball_slot = 0; game_ball_slot < current_ball_count; ++game_ball_slot) {
        adjust_game_ball_velocity();
        current_ball_pointer++;
    }
}

void reverse_all_bonuses(void) {
    motion_dir = -motion_dir;
    update_all_bonus_effects();
}

void trigger_racket_slide(void) {
    submit_audio_request(AUDIO_ID_RACKET_SLIDE);
    player_key_flags->spell_flags &= PLAYER_SPELL_FLAG_CLEAR_EXTEND;
    player_key_flags->control_flags |= PLAYER_CONTROL_FLAG_08;
    racket_object->effect_state = motion_dir << RACKET_SLIDE_STEP_SHIFT;
    player_key_flags->spell_flags &= PLAYER_SPELL_FLAG_CLEAR_EXTEND;
    if (player_key_flags->control_flags & PLAYER_CONTROL_FLAG_BALL_ATTACHED) {
        player_key_flags->control_flags &= PLAYER_CONTROL_FLAG_CLEAR_BALL_ATTACHED;
        racket_object->x = racket_object->max_x + racket_object->min_x - (short)mouse_x_average_recent;
        racket_object->y = (short)mouse_y_mean_recent;
        move_mouse_to(racket_object->x, racket_object->y);
    }
}

void shrink_racket(void) {
    submit_audio_request(AUDIO_ID_RACKET_SHRINK);
    if (!(player_key_flags->spell_flags & 4)) {
        racket_object->y = racket_object->max_y;
        player_key_flags->spell_flags |= PLAYER_SPELL_FLAG_SHRINK;
        update_racket_movement_bounds();
    }
}

void extend_racket(void) {
    submit_audio_request(AUDIO_ID_BALL_ATTACH);
    if (!(player_key_flags->control_flags & 8)) {
        player_key_flags->spell_flags |= PLAYER_SPELL_FLAG_EXTEND;
        racket_object->vertical_recenter_timer += motion_dir << RACKET_HEIGHT_STEP_SHIFT;
    }
}

void advance_racket_anim(void) {
    submit_audio_request(AUDIO_ID_POWERUP);
    if (!racket_object->capture_timer) {
        racket_object->effect_frame_index = 0;
        racket_object->effect_frame_timer = 3;
    }
    racket_object->capture_timer += motion_dir;
}

void start_spell_anim_a(void) {
    submit_audio_request(AUDIO_ID_POWERUP);
    player_key_flags->control_flags |= PLAYER_CONTROL_FLAG_SPELL_ANIMATION;
    racket_object->spell_anim_timer = 0xf;
    racket_object->spell_anim_index = 0xf;
    racket_object->spell_parameter_68 = 1;
    racket_object->spell_parameter_6c = 2;
    racket_object->spell_parameter_70 = -2;
}

void enable_spell_anim(void) {
    submit_audio_request(AUDIO_ID_POWERUP);
    player_key_flags->spell_flags |= PLAYER_SPELL_FLAG_ENABLE;
}

void apply_area_spell(void) {
    submit_audio_request(AUDIO_ID_AREA_SPELL);
    player_key_flags->spell_flags |= PLAYER_SPELL_FLAG_AREA;
    racket_object->area_spell_timer += motion_dir << 9;
    current_ball_pointer = game_balls;
    for (game_ball_slot = 0; game_ball_slot < current_ball_count; ++game_ball_slot) {
        current_ball_pointer->flags |= GAME_BALL_FLAG_AREA_SPELL;
        ++current_ball_pointer;
    }
}

void remember_racket_pos(void) {
    submit_audio_request(AUDIO_ID_BONUS_ANIMATION);
    player_key_flags->spell_flags |= PLAYER_SPELL_FLAG_REMEMBER_POSITION;
    racket_object->previous_x_snapshot = racket_object->x;
}

void start_spell_animation_b(void) {
    submit_audio_request(AUDIO_ID_POWERUP);
    player_key_flags->control_flags |= PLAYER_CONTROL_FLAG_SPELL_ANIMATION;
    racket_object->spell_anim_timer = 0xf;
    racket_object->spell_anim_index = 0xf;
    racket_object->spell_parameter_68 = 5;
    racket_object->spell_parameter_6c = 2;
    racket_object->spell_parameter_70 = -2;
}

void dispatch_spell_effect(void) {
    temp = (frames >> SPELL_EFFECT_FRAME_SHIFT) & SPELL_EFFECT_FRAME_MASK;
    if (temp >= SPELL_EFFECT_HANDLER_COUNT)
        temp -= SPELL_EFFECT_HANDLER_COUNT;
    if (temp == SPELL_HANDLER_REMAP_SOURCE_ONE) temp = SPELL_HANDLER_REMAP_TARGET_ONE;
    if (temp == SPELL_HANDLER_REMAP_SOURCE_TWO) temp = SPELL_HANDLER_REMAP_TARGET_TWO;
    current_spell_effect_handler = spell_effect_handlers[temp];
    current_spell_effect_handler();
}

void reverse_racket_effect(void) {
    submit_audio_request(AUDIO_ID_RACKET_REVERSE);
    motion_dir = -motion_dir;
    resize_racket();
}

void start_spell_animation_c(void) {
    submit_audio_request(AUDIO_ID_POWERUP);
    player_key_flags->control_flags |= PLAYER_CONTROL_FLAG_SPELL_ANIMATION;
    racket_object->spell_anim_timer = 4;
    racket_object->spell_anim_index = 4;
    racket_object->spell_parameter_68 = 1;
    racket_object->spell_parameter_6c = 0;
    racket_object->spell_parameter_70 = -5;
}

void start_spell_animation_d(void) {
    submit_audio_request(AUDIO_ID_POWERUP);
    player_key_flags->control_flags |= PLAYER_CONTROL_FLAG_SPELL_ANIMATION;
    racket_object->spell_anim_timer = 6;
    racket_object->spell_anim_index = 6;
    racket_object->spell_parameter_68 = 1;
    racket_object->spell_parameter_6c = 1;
    racket_object->spell_parameter_70 = -4;
}

void start_spell_animation_e(void) {
    submit_audio_request(AUDIO_ID_POWERUP);
    player_key_flags->control_flags |= PLAYER_CONTROL_FLAG_SPELL_ANIMATION;
    racket_object->spell_anim_timer = 4;
    racket_object->spell_anim_index = 4;
    racket_object->spell_parameter_68 = 5;
    racket_object->spell_parameter_6c = 0;
    racket_object->spell_parameter_70 = -5;
}

void start_spell_animation_f(void) {
    submit_audio_request(AUDIO_ID_POWERUP);
    player_key_flags->control_flags |= PLAYER_CONTROL_FLAG_SPELL_ANIMATION;
    racket_object->spell_anim_timer = 6;
    racket_object->spell_anim_index = 6;
    racket_object->spell_parameter_68 = 3;
    racket_object->spell_parameter_6c = 1;
    racket_object->spell_parameter_70 = -4;
}

void clear_projectile_spell_flags(void) {
    submit_audio_request(AUDIO_ID_PROJECTILE_CLEAR);
    moving_target_cursor = moving_target_records;
    for (moving_target_number = 0; moving_target_number < moving_target_count; ++moving_target_number) {
        moving_target_cursor->flags |= ENEMY_PROJECTILE_FLAG_CLEAR;
        moving_target_cursor->hit_points = 0;
        ++moving_target_cursor;
    }
}


void f_4cd0(void) { }


void f_4ce1(void) {
}

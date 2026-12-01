/* Move balls, resolve collisions, and queue their sprites for drawing. */
#include "gfx.h"
#include "game.h"
typedef unsigned int size_t;
void *memmove(void *, const void *, size_t);
#define MAX_GAME_BALLS 25
#define BALL_FLAG_ATTACHED 0x01
#define BALL_FLAG_AREA_SPELL 0x02
#define PLAYER_FLAG_INPUT_LOCK 0x02
#define PLAYER_FLAG_RACKET_CATCH 0x40
#define PLAYER_SPELL_COLLISION_FIELD 0x02
#define PLAYER_SPELL_ALTERNATE_BALL 0x10
#define PLAYER_SPELL_KEEP_AREA_BALL 0x20
#define ENEMY_PROJECTILE_HIT 0x02
#define BALL_EDGE_VERTICAL 1
#define BALL_EDGE_HORIZONTAL 2
#define BALL_EDGE_CORNER 3
#define BALL_COLLISION_NONE 0
#define BALL_COLLISION_VERTICAL 1
#define BALL_COLLISION_HORIZONTAL 2
#define BALL_COLLISION_PORTAL 3
#define BALL_WORLD_RIGHT_LIMIT 0x1400
#define BALL_WORLD_BOTTOM_LIMIT 0x0dc0
#define BALL_FIELD_LEFT_EDGE 0x10
#define BALL_FIELD_RIGHT_EDGE 0x130
#define BALL_FIELD_TOP_EDGE 0x18
#define BRICK_COLUMN_COUNT 0x12
#define BALL_AREA_MODE_EXIT_Y 0x980
#define BALL_CORNER_SINGLE_CONTACT 1


struct GlyphRecord *menu_sprite_frame_table;
int restart_code_entry_state;
struct GameBall game_balls[MAX_GAME_BALLS];
unsigned char start_decade;
unsigned char high_score_cursor;
unsigned char bonus_index;
unsigned char level_number;

extern int projectile_index;
extern int enemy_projectile_count;
extern int remaining_level_time;
extern int total_level_time;
extern int last_displayed_time;
extern int temp;
extern int sprite_instance_count;
extern int sprite_removal_index;
extern int current_ball_count;
extern int game_ball_slot;
extern char *bolt_cursor;
extern char *sprite_current;
extern struct BrickCell *cell_cursor;
int prompt;
int palette_entries;
int menu_result;
int prompt_timeout;
int menu_frame;
int cursor_direction;
int high_score_name_timer;
int screen_timer;
unsigned char done;

extern struct GameBall *current_ball_pointer;
extern struct GameProgressState *score_state;
extern void move_auxiliary_projectiles(void);
extern void draw_animated_sprites(void);
extern void update_game_balls(void);
extern void set_mouse_bounds(int, int, int, int);
extern void move_mouse_to(int, int);
extern void update_mouse(void);
void sprclr(void);
/* Initialize the level status display. */
void initialize_level_hud(void);
void update_auxiliary_projectiles(void);
void remove_auxiliary_projectile(void);
void animate(void);
void remove_animated_sprite(void);
void update(void);
void remove_game_ball(void);
void spawn_game_ball(int x, int y);
extern struct SpriteFrame normal_ball_animation_frames[];
extern struct SpriteFrame spell_ball_animation_frames[];
extern struct SpriteFrame area_spell_ball_animation_frames[];
int file_mark;
int code_index;
int palette_cycle_offset;
int palette_cycle_delay;
unsigned char high_score_input_redraw_flag;
unsigned char difficulty_tier_index;

extern struct SpriteFrame spell_impact_animation_frames[];
extern unsigned short mouse_btn;
extern unsigned short mouse_btn_old;
extern int result;
extern int work_value;
extern int frames;
extern struct EnemyProjectile moving_target_records[];
extern int brick_x_index;
extern int brick_y_index;
extern unsigned char ptrbuf[];
extern struct BrickCell brick_code_map[];
extern unsigned current_brick_code;
extern struct EnemyProjectile *moving_target_cursor;
extern int motion_dir;
extern int moving_target_number;
extern int moving_target_count;
extern struct PlayerInputFlags *player_key_flags;
extern unsigned char *game_art_base;
extern struct IntRect collision_box_b_left;
int fill_sprite_data;
int spell_art_base;
int tileid;
int level_art_load_base;
unsigned char arcade;
unsigned char lives;

extern struct IntRect sprite_rect_c_left;
extern struct IntRect collision_box_a_left;
extern struct IntRect collision_box_d_left;
extern struct SpriteDrawCommand *image_buffer_cursor;
extern short vertical_mouse_frame_2;
extern short mouse_y_sample_1;
extern short mouse_y_sample_0;
extern void spawn_animated_sprite(int, int, int, int, int, int, int);
extern void get_sprite_bounds(struct IntRect *, struct BobFrameMetrics *);
extern void get_sprite_collision_bounds(struct IntRect *, struct BobFrameMetrics *);
extern void adjust_game_ball_velocity(void);
extern int resolve_ball_brick_collision(int, int);
extern int rectangles_intersect(struct IntRect *, struct IntRect *);
extern void submit_audio_request(int);
extern void process_brick_hit(int, int, int, int);
extern void draw_level_tile_on_pages(int, int, int);
extern void queue_timed_level_change(int, int);
extern void resize_racket(void);
extern void play_audio_request_at(int, int);
void *memcpy(void *, const void *, size_t);
int brick_art_start;
int level_data_cursor;
int enemy_picture;
unsigned char life_lost_flag;
/* Unreferenced 28-byte object at 0xdee8; its original purpose is not established. */
unsigned char g_dee8_d0[28];
struct Racket *racket_object;
struct GameProgressState score_storage;
int monster_art;

extern struct SpriteFrame racket_spell_animation_frames[];
extern int portal_start_x;
extern int portal_y_source;
extern int portal_exit_xpos;
extern int portal_destination_y;

/* Run the ball update only while the active list has entries. */
void update(void) { if (current_ball_count) update_game_balls(); }

/* Move each ball, handle wall, racket, and brick contacts, then queue it to draw. */
void update_game_balls(void)
{
    unsigned char collision_count;
    unsigned char bounce_horizontal;
    unsigned char edge_index;
    unsigned char bounce_vertical;
    struct BobFrameMetrics *ball_frame_metrics;
    struct BallCollisionEdges collision_edges;
    collision_box_a_left.left = racket_object->x;
    collision_box_a_left.top = racket_object->y;
    get_sprite_bounds(&collision_box_a_left,
                      (struct BobFrameMetrics *)racket_object->sprite_pointer);
    collision_box_a_left.top += 3;
    collision_box_a_left.bottom = collision_box_a_left.top + 0xa;
    collision_box_a_left.left += 2;
    collision_box_a_left.right -= 2;
    sprite_rect_c_left.left = racket_object->previous_x_snapshot;
    get_sprite_bounds(&sprite_rect_c_left,
                      (struct BobFrameMetrics *)(game_art_base + 0x7536));
    current_ball_pointer = game_balls;
    for (game_ball_slot = 0; game_ball_slot < current_ball_count; ++game_ball_slot) {
        temp = current_ball_pointer->behavior;
        if (current_ball_pointer->flags & BALL_FLAG_AREA_SPELL) {
            result = area_spell_ball_animation_frames[temp].image_offset;
            if (!(player_key_flags->spell_flags & PLAYER_SPELL_KEEP_AREA_BALL) && current_ball_pointer->y > BALL_AREA_MODE_EXIT_Y) {
                current_ball_pointer->flags &= (unsigned char)~BALL_FLAG_AREA_SPELL;
            }
        } else if (player_key_flags->spell_flags & PLAYER_SPELL_ALTERNATE_BALL) {
            result = spell_ball_animation_frames[temp].image_offset;
        } else {
            result = normal_ball_animation_frames[temp].image_offset;
        }
        ball_frame_metrics = (struct BobFrameMetrics *)(spell_art_base + result);
        if (!(current_ball_pointer->flags & BALL_FLAG_ATTACHED)) {
            current_ball_pointer->x += current_ball_pointer->velocity_x;
            current_ball_pointer->y += current_ball_pointer->velocity_y;
        } else {
            current_ball_pointer->y = racket_object->y << 4;
            if (!(player_key_flags->control_flags & PLAYER_FLAG_INPUT_LOCK)) {
                if ((mouse_btn_old != mouse_btn && mouse_btn & 1) || player_key_flags->control_flags & PLAYER_FLAG_CATCH_BALL) {
                    current_ball_pointer->x += racket_object->x << 4;
                    current_ball_pointer->flags &= (unsigned char)~BALL_FLAG_ATTACHED;
                    mouse_btn_old = mouse_btn;
                }
            }
            goto queue_current_ball_draw; /* Attached balls and portal hits skip collision passes but still queue this ball. */
        }
        if (current_ball_pointer->x > BALL_WORLD_RIGHT_LIMIT || current_ball_pointer->x < 0 || current_ball_pointer->y > BALL_WORLD_BOTTOM_LIMIT || current_ball_pointer->y < 0) {
            remove_game_ball();
            continue;
        }
        collision_box_b_left.left = current_ball_pointer->x >> 4;
        collision_box_b_left.top = current_ball_pointer->y >> 4;
        get_sprite_bounds(&collision_box_b_left, ball_frame_metrics);
        if (collision_box_b_left.left <= BALL_FIELD_LEFT_EDGE) {
            if (current_ball_pointer->velocity_x >= 0) goto check_right_wall_edge; /* An inward-moving ball can reach the right-wall check. */
            temp = BALL_FIELD_LEFT_EDGE;
        } else {
check_right_wall_edge:;
            /* A ball moving inward from the left can still reach the right wall. */
            if (collision_box_b_left.right >= BALL_FIELD_RIGHT_EDGE) {
                if (current_ball_pointer->velocity_x <= 0) goto check_top_wall_edge; /* An inward-moving ball can reach the ceiling check. */
                temp = 0x130;
            } else {
check_top_wall_edge:;
                /* A ball moving inward from the right can still hit the ceiling. */
                if (collision_box_b_left.top <= BALL_FIELD_TOP_EDGE) {
                    if (current_ball_pointer->velocity_y < 0) {
                        work_value = 0x18;
                        goto reflect_ceiling_contact; /* The ceiling hit reverses vertical speed before the wall effect. */
                    }
                }
                goto check_racket_collision; /* Continue with racket contact when no wall bounce occurs. */
            }
        }
        current_ball_pointer->velocity_x = -current_ball_pointer->velocity_x;
        work_value = current_ball_pointer->y >> 4;
        goto play_wall_impact_effect; /* Side-wall hits also trigger the wall impact effect. */
reflect_ceiling_contact:;
        /* Ceiling hits reverse vertical speed and trigger the wall impact effect. */
        current_ball_pointer->velocity_y = -current_ball_pointer->velocity_y;
        temp = current_ball_pointer->x >> 4;
play_wall_impact_effect:;
        /* Play the wall impact sound and show its sprite. */
        submit_audio_request(0x24);
        spawn_animated_sprite(temp, work_value, 0, 0, spell_art_base, (int)spell_impact_animation_frames, 1);
check_racket_collision:;
        /* Check racket contact only while the ball is low enough. */
        if (collision_box_b_left.top <= 0xbe) {
            if (current_ball_pointer->velocity_y >= 0) {
                if (collision_box_a_left.top <= collision_box_b_left.bottom) {
                    if (collision_box_a_left.bottom < collision_box_b_left.top) goto skip_racket_contact_resolution; /* A missed racket edge skips direction handling and rejoins target tests. */
                    if (collision_box_a_left.left <= collision_box_b_left.right) {
                        if (collision_box_a_left.right >= collision_box_b_left.left) {
                            if (!(player_key_flags->control_flags & PLAYER_FLAG_CATCH_BALL)) {
                                if (player_key_flags->control_flags & PLAYER_FLAG_RACKET_CATCH) {
                                    current_ball_pointer->x -= racket_object->x << 4;
                                    current_ball_pointer->flags |= BALL_FLAG_ATTACHED;
                                }
                            } else if (!current_ball_pointer->velocity_x) {
                                current_ball_pointer->velocity_x -= 4;
                            }
                            temp = ((current_ball_pointer->behavior >> 1) & -2) + 3;
                            if (!(current_ball_pointer->flags & BALL_FLAG_AREA_SPELL)) {
                                mouse_y_sample_0 += (short)temp;
                                mouse_y_sample_1 += (short)temp;
                                vertical_mouse_frame_2 += (short)temp;
                            } else if (!(player_key_flags->spell_flags & PLAYER_SPELL_KEEP_AREA_BALL)) {
                                current_ball_pointer->flags &= (unsigned char)~BALL_FLAG_AREA_SPELL;
                            }
                            if (player_key_flags->control_flags & PLAYER_FLAG_RACKET_EFFECT) {
                                submit_audio_request(0x20);
                            } else {
                                submit_audio_request(0x65);
                            }
                            if ((collision_box_a_left.left + 3) >= collision_box_b_left.right) goto reflect_right_racket_edge; /* The right edge uses the shared side-contact bounce. */
                            if ((collision_box_a_left.right - 3) <= collision_box_b_left.left) goto reflect_left_racket_edge; /* The left edge uses the shared side-contact bounce. */
                            goto reflect_racket_center_contact; /* A center hit uses the separate spin-adjusted bounce path. */
                        }
                    }
                    if (!(player_key_flags->spell_flags & PLAYER_SPELL_COLLISION_FIELD) || sprite_rect_c_left.left > collision_box_b_left.right) goto skip_racket_contact_resolution; /* A missed racket edge skips direction handling and rejoins target tests. */
                    if (sprite_rect_c_left.right < collision_box_b_left.left) goto skip_racket_contact_resolution; /* A missed racket edge skips direction handling and rejoins target tests. */
                    submit_audio_request(0x21);
                    if ((sprite_rect_c_left.left + 3) >= collision_box_b_left.right) goto reflect_right_racket_edge; /* The right edge uses the shared side-contact bounce. */
                    if ((sprite_rect_c_left.right - 3) <= collision_box_b_left.left) goto reflect_left_racket_edge; /* The left edge uses the shared side-contact bounce. */
                } else {
                    /* Side and center hits use different racket responses. */
skip_racket_contact_resolution:;
                    /* A missed racket edge leaves the ball eligible for enemy and brick hits. */
                    goto process_ball_target_collisions; /* Check moving targets and bricks after the racket response. */
reflect_left_racket_edge:;
                    /* Left-edge overlap reverses only a ball moving into that racket edge. */
                    if (current_ball_pointer->velocity_x < 0) {
                        current_ball_pointer->velocity_x = -current_ball_pointer->velocity_x;
                    }
                    goto reflect_racket_side_contact; /* Side contact also reverses vertical speed. */
reflect_right_racket_edge:;
                    /* Right-edge overlap reverses only a ball moving into that racket edge. */
                    if (current_ball_pointer->velocity_x > 0) {
                        current_ball_pointer->velocity_x = -current_ball_pointer->velocity_x;
                    }
reflect_racket_side_contact:;
                    /* Side contact reverses vertical speed and nudges the ball away. */
                    current_ball_pointer->velocity_y = -current_ball_pointer->velocity_y;
                    current_ball_pointer->y += current_ball_pointer->velocity_y;
                    goto process_ball_target_collisions; /* Check moving targets and bricks after the racket response. */
                }
reflect_racket_center_contact:;
                /* The central racket hit reflects vertically and adds racket-motion spin. */
                current_ball_pointer->velocity_y = -current_ball_pointer->velocity_y;
                current_ball_pointer->y += current_ball_pointer->velocity_y;
                temp = racket_object->x - racket_object->previous_x;
                if (temp > 0x18) {
                    temp = 0x18;
                }
                if (temp < -0x18) {
                    temp = -0x18;
                }
                temp = ((temp * 2) + (temp >> 1)) + current_ball_pointer->velocity_x;
                if (temp > 0x20) {
                    temp = 0x20;
                }
                if (temp < -0x20) {
                    temp = -0x20;
                }
                current_ball_pointer->velocity_x = temp;
            }
process_ball_target_collisions:;
            /* After racket contact, check moving targets and bricks. */
            if (!(current_ball_pointer->flags & BALL_FLAG_AREA_SPELL)) {
                moving_target_cursor = moving_target_records;
                for (moving_target_number = 0; moving_target_number < moving_target_count; ++moving_target_number) {
                    collision_box_d_left.left = moving_target_cursor->x;
                    collision_box_d_left.top = moving_target_cursor->y;
                    get_sprite_collision_bounds(&collision_box_d_left,
                                                (struct BobFrameMetrics *)moving_target_cursor->sprite_info);
                    if (rectangles_intersect(&collision_box_b_left, &collision_box_d_left)) {
                        moving_target_cursor->flags |= ENEMY_PROJECTILE_HIT;
                        moving_target_cursor->hit_points = 0;
                        moving_target_cursor->velocity_x += current_ball_pointer->velocity_x >> 4;
                        moving_target_cursor->velocity_y += current_ball_pointer->velocity_y >> 4;
                        if (!(player_key_flags->spell_flags & PLAYER_SPELL_ALTERNATE_BALL)) {
                            if (frames & 0x10) {
                                current_ball_pointer->velocity_y = -current_ball_pointer->velocity_y;
                            } else {
                                current_ball_pointer->velocity_x = -current_ball_pointer->velocity_x;
                            }
                            if (!current_ball_pointer->velocity_x) {
                                current_ball_pointer->velocity_x -= 4;
                            } else {
                                motion_dir = 2;
                                if (frames & 1) {
                                    motion_dir = -motion_dir;
                                }
                                work_value = 1;
                                adjust_game_ball_velocity();
                            }
                        }
                    }
                    ++moving_target_cursor;
                }
                if (current_ball_pointer->velocity_y < 0) {
                    collision_edges.edges[0].edge_mask = BALL_EDGE_VERTICAL;
                    collision_edges.edges[1].edge_mask = BALL_EDGE_VERTICAL;
                    collision_edges.edges[2].edge_mask = 0;
                    collision_edges.edges[3].edge_mask = 0;
                    collision_edges.edges[0].x = collision_box_b_left.left;
                    collision_edges.edges[0].y = collision_box_b_left.top;
                    collision_edges.edges[1].x = collision_box_b_left.right;
                    collision_edges.edges[1].y = collision_box_b_left.top;
                } else {
                    collision_edges.edges[0].edge_mask = 0;
                    collision_edges.edges[1].edge_mask = 0;
                    collision_edges.edges[2].edge_mask = BALL_EDGE_VERTICAL;
                    collision_edges.edges[3].edge_mask = BALL_EDGE_VERTICAL;
                    collision_edges.edges[2].x = collision_box_b_left.right;
                    collision_edges.edges[2].y = collision_box_b_left.bottom;
                    collision_edges.edges[3].x = collision_box_b_left.left;
                    collision_edges.edges[3].y = collision_box_b_left.bottom;
                }
                if (current_ball_pointer->velocity_x < 0) {
                    collision_edges.edges[0].edge_mask += BALL_EDGE_HORIZONTAL;
                    collision_edges.edges[3].edge_mask += BALL_EDGE_HORIZONTAL;
                    collision_edges.edges[0].x = collision_box_b_left.left;
                    collision_edges.edges[0].y = collision_box_b_left.top;
                    collision_edges.edges[3].x = collision_box_b_left.left;
                    collision_edges.edges[3].y = collision_box_b_left.bottom;
                } else if (current_ball_pointer->velocity_x > 0) {
                    collision_edges.edges[1].edge_mask += BALL_EDGE_HORIZONTAL;
                    collision_edges.edges[2].edge_mask += BALL_EDGE_HORIZONTAL;
                    collision_edges.edges[1].x = collision_box_b_left.right;
                    collision_edges.edges[1].y = collision_box_b_left.top;
                    collision_edges.edges[2].x = collision_box_b_left.right;
                    collision_edges.edges[2].y = collision_box_b_left.bottom;
                }
                collision_count = 0;
                brick_x_index = -1;
                brick_y_index = -1;
                for (edge_index = 0; edge_index < 4; edge_index++) {
                    if (collision_edges.edges[edge_index].edge_mask) {
                        collision_edges.edges[edge_index].collision_result = (unsigned char)resolve_ball_brick_collision(collision_edges.edges[edge_index].x, collision_edges.edges[edge_index].y);
                        if (collision_edges.edges[edge_index].collision_result) {
                            collision_count++;
                        }
                        if (collision_edges.edges[edge_index].collision_result == BALL_COLLISION_PORTAL) goto queue_current_ball_draw; /* Attached balls and portal hits skip collision passes but still queue this ball. */
                    } else {
                        collision_edges.edges[edge_index].collision_result = BALL_COLLISION_NONE;
                    }
                }
                bounce_horizontal = 0;
                bounce_vertical = 0;
                if (!(player_key_flags->spell_flags & PLAYER_SPELL_ALTERNATE_BALL)) {
                    for (edge_index = 0; edge_index < 4; edge_index++) {
                        if (collision_edges.edges[edge_index].collision_result) {
                            switch (collision_edges.edges[edge_index].edge_mask) {
                            case BALL_EDGE_VERTICAL:
                                bounce_vertical = 1;
                                break;
                            case BALL_EDGE_HORIZONTAL:
                                bounce_horizontal = 1;
                                break;
                            case BALL_EDGE_CORNER:
                                if (collision_count == BALL_CORNER_SINGLE_CONTACT) {
                                    if (collision_edges.edges[edge_index].collision_result == BALL_COLLISION_VERTICAL) {
                                        bounce_vertical = 1;
                                    } else {
                                        bounce_horizontal = 1;
                                    }
                                }
                            }
                        }
                    }
                    if (bounce_horizontal) {
                        current_ball_pointer->velocity_x = -current_ball_pointer->velocity_x;
                    }
                    if (bounce_vertical) {
                        current_ball_pointer->velocity_y = -current_ball_pointer->velocity_y;
                    }
                }
            }
        }
        /* Attached balls and portal contacts skip the remaining collision passes. */
queue_current_ball_draw:;
        temp = current_ball_pointer->x >> 4;
        if (current_ball_pointer->flags & BALL_FLAG_ATTACHED) {
            temp += racket_object->x;
        }
        image_buffer_cursor->sprite_or_frame = (int)ball_frame_metrics;
        image_buffer_cursor->x = (short)temp;
        image_buffer_cursor->y = current_ball_pointer->y >> 4;
        image_buffer_cursor->flags = 0;
        image_buffer_cursor++;
        ++current_ball_pointer;
    }
}

void remove_game_ball(void)
{
    --current_ball_count;
    if (game_ball_slot != current_ball_count)
        memcpy(current_ball_pointer, current_ball_pointer + 1, (current_ball_count - game_ball_slot) * sizeof(*current_ball_pointer));
    --game_ball_slot;
}

void spawn_game_ball(int x, int y)
{
    if (current_ball_count < MAX_GAME_BALLS) {
        current_ball_pointer = game_balls;
        current_ball_pointer += current_ball_count;
        current_ball_pointer->x = x << 4;
        current_ball_pointer->y = y << 4;
        current_ball_pointer->velocity_x = 10;
        current_ball_pointer->velocity_y = -20;
        current_ball_pointer->flags &= (unsigned char)~1;
        current_ball_pointer->flags &= (unsigned char)~2;
        current_ball_pointer->behavior = 0;
        ++current_ball_count;
    }
}

void adjust_game_ball_velocity(void)
{
    if (work_value & 1) {
        temp = current_ball_pointer->velocity_x;
        if (temp > 0) {
            temp += motion_dir * 4;
            if (temp > 0x20) temp = 0x20;
            if (temp < 4) temp = 4;
        } else if (temp < 0) {
            temp -= motion_dir * 4;
            if (temp < -0x20) temp = -0x20;
            if (temp > -4) temp = -4;
        }
        current_ball_pointer->velocity_x = temp;
    }
    if (work_value & 2) {
        temp = current_ball_pointer->velocity_y;
        if (temp > 0) {
            temp += motion_dir * 4;
            if (temp > 0x28) temp = 0x28;
            if (temp < 4) temp = 4;
        } else {
            temp -= motion_dir * 4;
            if (temp < -0x28) temp = -0x28;
            if (temp > -4) temp = -4;
        }
        current_ball_pointer->velocity_y = temp;
    }
}

int resolve_ball_brick_collision(int ball_x, int ball_y)
{
    int brick_column;
    int brick_row;
    if (ball_y >= BALL_FIELD_TOP_EDGE && ball_y < BRICK_FIELD_BOTTOM) {
        if (ball_x < BALL_FIELD_LEFT_EDGE || ball_x >= BALL_FIELD_RIGHT_EDGE) goto return_no_brick_contact; /* Out-of-field cells are treated as no contact. */
        brick_column = (ball_x - BALL_FIELD_LEFT_EDGE) >> 4;
        brick_row = ((ball_y - BALL_FIELD_TOP_EDGE) >> 3) * BRICK_COLUMN_COUNT;
        if (brick_column == brick_x_index && brick_row == brick_y_index) goto classify_repeated_brick_contact; /* A repeated edge cell skips duplicate effects but still classifies bounce direction. */
        cell_cursor = brick_code_map;
        cell_cursor += brick_row;
        current_brick_code = cell_cursor[brick_column].tile_code;
        if (!current_brick_code) goto return_no_brick_contact; /* Empty cells are treated as no contact. */
        if (current_brick_code == 0xf8) {
            current_ball_pointer->x += (portal_exit_xpos - portal_start_x) << 4;
            current_ball_pointer->y += (portal_destination_y - portal_y_source) << 4;
            goto process_portal_contact; /* Both portal codes share the offset and portal-result path. */
        }
        if (current_brick_code == 0xf9) {
            current_ball_pointer->x += (portal_start_x - portal_exit_xpos) << 4;
            current_ball_pointer->y += (portal_y_source - portal_destination_y) << 4;
            goto process_portal_contact; /* Both portal codes share the offset and portal-result path. */
        }
        if (current_brick_code >= 1 && current_brick_code <= 0x90) {
            if ((current_brick_code >= 1 && current_brick_code <= 0x10) || (current_brick_code >= 0x31 && current_brick_code <= 0x40) || (current_brick_code >= 0x61 && current_brick_code <= 0x70)) {
                process_brick_hit(brick_column, brick_row, current_ball_pointer->velocity_x >> 3, current_ball_pointer->velocity_y >> 3);
            } else {
                current_brick_code -= 0x10;
                cell_cursor[brick_column].tile_code = current_brick_code;
                draw_level_tile_on_pages(brick_column, brick_row, current_brick_code);
            }
            play_audio_request_at(0xc, 0x19);
            *(struct SpriteFrame **)ptrbuf = racket_spell_animation_frames;
        } else {
            if (current_brick_code < 0x91 || current_brick_code > 0x100) goto return_no_brick_contact; /* Unsupported cells are treated as no contact. */
            *(struct SpriteFrame **)ptrbuf = spell_impact_animation_frames;
            if (player_key_flags->spell_flags & PLAYER_SPELL_ALTERNATE_BALL) {
                process_brick_hit(brick_column, brick_row, current_ball_pointer->velocity_x >> 3, current_ball_pointer->velocity_y >> 3);
            } else if (current_brick_code >= 0xf5 && current_brick_code <= 0xf7) {
                play_audio_request_at(0x2e, 0x32);
                motion_dir = -1;
                resize_racket();
            } else if (current_brick_code >= 0xfa && current_brick_code <= 0x100) {
                play_audio_request_at(1, 9);
                if (!--cell_cursor[brick_column].drop_value) {
                    score_state->score += 2 << racket_object->reward_level;
                    queue_timed_level_change(current_brick_code, brick_column + brick_row);
                    process_brick_hit(brick_column, brick_row, current_ball_pointer->velocity_x >> 3, current_ball_pointer->velocity_y >> 3);
                }
                *(struct SpriteFrame **)ptrbuf = racket_spell_animation_frames;
            } else {
                play_audio_request_at(0x2a, 0x2d);
            }
        }
        spawn_animated_sprite(ball_x, ball_y, 0, 0, spell_art_base, (int)*(struct SpriteFrame **)ptrbuf, 1);
    } else {
    return_no_brick_contact:;
        /* Out-of-field, empty, and non-colliding cells converge on the no-contact result. */
        temp = BALL_COLLISION_NONE;
        goto return_collision_result; /* Invalid brick locations do not bounce the ball. */
process_portal_contact:;
        /* A portal moves the ball and marks the contact for the caller. */
        if (current_ball_pointer->velocity_y > 0) {
            current_ball_pointer->y += 0x80;
        } else {
            current_ball_pointer->y -= 0x80;
        }
        if (current_ball_pointer->velocity_x > 0) {
            current_ball_pointer->x += 0x100;
        } else if (current_ball_pointer->velocity_x < 0) {
            current_ball_pointer->x -= 0x100;
        }
        temp = BALL_COLLISION_PORTAL;
        goto return_collision_result; /* The caller uses the portal result to skip bounce handling. */
    }
classify_repeated_brick_contact:;
    /* Repeated hits use the cell edge to choose the bounce axis. */
    temp = BALL_COLLISION_VERTICAL;
    ball_x &= 0xf;
    if (ball_x > 7) {
        ball_x = 0xf - ball_x;
    }
    ball_y = (ball_y * 2) & 0xf;
    if (ball_y > 7) {
        ball_y = 0xf - ball_y;
    }
    if (ball_y > ball_x) {
        temp = BALL_COLLISION_HORIZONTAL;
    }
    brick_x_index = brick_column;
    brick_y_index = brick_row;
return_collision_result:;
    /* The caller uses this result to choose the ball's bounce. */
    return temp;
}

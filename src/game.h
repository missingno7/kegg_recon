/* GAME.H: Game objects: racket, balls, bricks, spells, shots, enemies, progress and high scores. */
#ifndef GAME_H
#define GAME_H

#define MAX_GAME_BALLS 25
#define INPUT_FLAGS (player_key_flags)
#define BRICK_FIELD_BOTTOM 0x98
#define CONTROL_GUARD_ANIMATION 0x40
#define CONTROL_TIMED_EFFECT 0x08
#define LEVEL_COLUMN_COUNT 0x12
#define PLAYER_CONTROL_FLAG_CLEAR_SPELL_ANIMATION 0x7f
#define PLAYER_FLAG_CATCH_BALL 0x08
#define PLAYER_FLAG_RACKET_EFFECT 0x80
#define PLAYER_KEY_FIRE_FLAG 8
#define PLAYER_SPELL_FLAG_CLEAR_SHRINK 0xfb
#define POINTS_PER_SCORE_UNIT 0x71
#define SPELL_OVERLAY_ACTIVE 0x02

struct Racket {
    int x;
    int y;
    int previous_x;
    int min_x;
    int max_x;
    int min_y;
    int max_y;
    int sprite_frame_index;
    int sprite_height;
    int reward_level;
    int capture_timer;
    int area_spell_timer;
    int palette_feedback_timer;
    int effect_state;
    int horizontal_recenter_timer;
    int vertical_recenter_timer;
    int effect_frame_timer;
    int effect_frame_index;
    int animation_timer_48;
    int animation_step_4c;
    int animation_timer_50;
    int animation_step_54;
    int shield_frame_timer;
    int shield_frame_index;
    int spell_anim_timer;
    int spell_anim_index;
    int spell_parameter_68;
    int spell_parameter_6c;
    int spell_parameter_70;
    int previous_x_snapshot;
    unsigned char *sprite_pointer;
};

struct GameBall {
    int x, y, velocity_x, velocity_y;
    unsigned char behavior;
    unsigned char flags;
};

struct FallingSpell {
    int x;
    int y;
    int frame_countdown;
    struct SpriteFrame *frame_sequence;
    unsigned char variant;
    unsigned char spell_id;
};

struct BrickCell {
    unsigned char drop_kind : 2;
    unsigned char drop_value : 6;
    unsigned char tile_code;
};

struct PlayerShot {
    int x;
    int y;
    int vertical_speed;
    unsigned char *sprite_offset;
    unsigned flags;
};

struct PlayerShotKindBits {
    unsigned f : 2;
};

struct EnemyProjectile {
    int x;
    int y;
    int velocity_x;
    int velocity_y;
    unsigned char *sprite_info;
    int flight_phase;
    int animation_ticks;
    struct SpriteFrame *animation_sequence;
    int hit_points;
    unsigned char flags;
    unsigned char tail[3];
};

struct AuxiliaryProjectile { int target_type, x, y, velocity_x, velocity_y; unsigned char *sprite_data; int frame_info; struct SpriteFrame *frame_offset; int damage; };

struct EnemyStageTuning { int enemy_health_max, enemy_pattern, enemy_attack_interval, attack_delay; };

struct TimedLevelChange { int cell_index, ticks_remaining; unsigned char replacement_tile; };

struct PlayerInputFlags { unsigned char control_flags, spell_flags, reserved_2, reserved_3; };

struct GameProgressState {
    int progress_marker;
    int life_balance;
    int displayed_life_balance;
    int opaque_0c;
    int opaque_10;
    int score;
    int displayed_score;
};

/* The original compiler emits ten-byte records: edge bytes followed immediately by x and y. */
struct BallCollisionEdge {
    unsigned char edge_mask;
    unsigned char collision_result;
    int x;
    int y;
};

struct BallCollisionEdges {
    struct BallCollisionEdge edges[4];
};

struct HighScoreName { unsigned char bytes[9]; };

struct HighScoreRecord {
    struct HighScoreName name;
    unsigned score;
    unsigned factor_a;
    unsigned factor_b;
    unsigned checksum;
};

#endif

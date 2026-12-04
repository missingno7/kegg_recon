/* GFX.H: Sprites, frames, text glyphs, palettes and screen transitions. */
#ifndef GFX_H
#define GFX_H

struct FontGlyphMetricOffset { int bitmap_offset; int reserved; };

struct SpriteFrame {
    unsigned image_offset;
    int duration_or_delta;
};

struct SpriteDrawCommand {
    unsigned char *sprite_or_frame;
    short x;
    short y;
    short flags;
};

struct BobFrameMetrics {
    short prefix;
    short width;
    short height;
    int opaque_06;
    short x_offset;
    short y_offset;
    int opaque_0e;
};

struct GlyphRecord { int offset, count; };

struct IntRect { int left, top, right, bottom; };

struct PaletteGradient {
    short first_index;
    short last_index;
    unsigned char start_red;
    unsigned char start_green;
    unsigned char start_blue;
    unsigned char end_red;
    unsigned char end_green;
    unsigned char end_blue;
};

struct DecodedImage {
    unsigned char *pixels;
    unsigned char *palette;
    int width;
    int height;
    int pixel_format;
    int palette_entries;
    int allocation_size;
    int palette_size;
    int pixel_size;
};

/* Packed shared state; the gameplay view calls line_advance its v20d field. */
struct TextRenderState {
    unsigned char font_mode;
    int character_advance;
    int line_advance;
    int cursor_x;
    int cursor_y;
    int clip_left;
    int clip_right;
    int clip_top;
    int clip_bottom;
    unsigned char reserved_tail[3];
};

struct AnimatedSprite {
    int x;
    int y;
    int velocity_x;
    int velocity_y;
    int sprite_bank;
    int frame_delay;
    struct SpriteFrame *current_frame;
    unsigned reserved_flag : 1;
    unsigned animation_delay : 4;
    unsigned follows_player : 1;
    unsigned signals_bonus : 1;
    unsigned check_screen_bounds : 1;
    unsigned remove_after_animation : 1;
};

struct TransitionTrack {
    int first_value;
    int second_value;
    int current_value;
    int step_delta;
    int duration_ticks;
    int auxiliary;
};

struct TransitionSpritePath {
    int x_first;
    int x_target;
    int x_current;
    int x_step_delta;
    int x_duration;
    unsigned char *sprite_offset;
    int y_first;
    int y_target;
    int y_current;
    int y_step_delta;
    int y_duration;
    int y_auxiliary;
};

struct DigitSpriteRecord {
    int sprite_offset;
    int opaque_04;
};

#endif

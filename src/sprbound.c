#include "gfx.h"
struct TransitionTrack *transition_track_data;
int sprite_base;
struct BobFrameMetrics *sprite_metadata;
short height;
extern struct SpriteDrawCommand *image_buffer_cursor;
int codeok;
int path_count;
int tick;
short x_delta;
short y_offset;
short width;

void read_sprite_frame_bounds(void)
{
    width = sprite_metadata->width;
    height = sprite_metadata->height;
    x_delta = sprite_metadata->x_offset;
    y_offset = sprite_metadata->y_offset;
}

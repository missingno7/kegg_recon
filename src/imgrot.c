#include "vga.h"
#include "gfx.h"
unsigned char gif_decoded_image_state[24];
int screen_page_base;
int render_page_base;
unsigned char *active_video_page_buffer;
struct SpriteDrawCommand *image_buffer_cursor;
int iff_output_byte_count;
unsigned char *front_image_page_buffer;
int iff_decoded_pixel_count;
unsigned char *image_page_back_buffer;
struct SpriteDrawCommand *image_update_list_start;
/* Rotate image pages and draw sprite update regions. */
#include <stdlib.h>
int iff_width_pixels;
int iff_height_pixels;

unsigned char *rotate_image_buffer(void);
extern void replay_sprite_update_list_entry(unsigned char *page_list);
void clear_and_rotate_image_buffer(void);
extern void process_sprite_update_list_entry(int x, int y, struct SpriteDrawCommand *list, unsigned char *page_list);
void render_image_region(int x, int y);
extern short drawpage;
extern void draw_bob_sprite_entry(void *bob, int x, int y);
extern struct DisplayModeInfo vga_state;
extern short windows_environment_detected;
extern int windows_mode_code;
void set_image_pages(struct SpriteDrawCommand *sprite_update_list, int record_limit, short color_depth,
                     unsigned char *front_page_buffer, unsigned char *back_page_buffer);
void redraw_image_region(int x, int y);
void render_image_with_options(int display_state, int color_depth, unsigned char *render_arg1, int render_arg2, int render_arg3);
void f_ca51(void);
int detect_windows_environment(void);

#define SPRITE_UPDATE_RECORD_BYTES 10
/* This is a game error value, not a VGA or DOS service number. */
#define IMAGE_UPDATE_LIST_OVERFLOW_ERROR 0x407

/* Image buffer error and color-depth state. */
short image_buffer_error_code = 0;
short image_color_depth = 8;
unsigned int image_buffer_record_limit = 0;

unsigned char *rotate_image_buffer(void) {
    active_video_page_buffer = image_page_back_buffer;
    image_page_back_buffer = front_image_page_buffer;
    front_image_page_buffer = active_video_page_buffer;
    return front_image_page_buffer;
}

/* Keep two image pages available for drawing and display. */
void set_image_pages(struct SpriteDrawCommand *sprite_update_list, int record_limit, short color_depth,
                     unsigned char *front_page_buffer, unsigned char *back_page_buffer) {
    image_buffer_record_limit = record_limit;
    image_update_list_start = sprite_update_list;
    image_buffer_cursor = image_update_list_start;
    image_color_depth = color_depth;
    if (image_color_depth == 4) {
        front_image_page_buffer = front_page_buffer;
        active_video_page_buffer = front_image_page_buffer;
        *(short *)active_video_page_buffer = 0;
        image_page_back_buffer = back_page_buffer;
        active_video_page_buffer = image_page_back_buffer;
        *(short *)active_video_page_buffer = 0;
    }
}

void clear_and_rotate_image_buffer(void) {
    image_buffer_cursor->sprite_or_frame = 0;
    replay_sprite_update_list_entry(rotate_image_buffer());
}

void render_image_region(int x, int y) {
    process_sprite_update_list_entry(x, y, image_update_list_start, active_video_page_buffer);
    *(short *)active_video_page_buffer = 0;
    /* Report an oversized sprite update list. */
    if (image_buffer_cursor - image_update_list_start >
        image_buffer_record_limit * SPRITE_UPDATE_RECORD_BYTES)
        image_buffer_error_code = IMAGE_UPDATE_LIST_OVERFLOW_ERROR;
    image_buffer_cursor = image_update_list_start;
}

void redraw_image_region(int x, int y) {
    clear_and_rotate_image_buffer();
    render_image_region(x, y);
}

void render_image_with_options(int display_state, int color_depth, unsigned char *render_arg1, int render_arg2, int render_arg3) {
    int previous_display_state = drawpage;
    int previous_color_depth = image_color_depth;
    image_color_depth = color_depth;
    drawpage = display_state;
    draw_bob_sprite_entry(render_arg1, render_arg2, render_arg3);
    drawpage = previous_display_state;
    image_color_depth = previous_color_depth;
}

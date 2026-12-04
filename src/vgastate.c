#include "vga.h"
/* Checks the current video state. */
#include <stdlib.h>
extern unsigned char *front_image_page_buffer;
extern unsigned char *image_page_back_buffer;
extern unsigned char *active_video_page_buffer;
unsigned char *rotate_image_buffer(void);
extern unsigned int image_buffer_record_limit;
extern short image_color_depth;
extern struct SpriteDrawCommand *image_update_list_start;
extern struct SpriteDrawCommand *image_buffer_cursor;
extern void replay_sprite_update_list_entry(unsigned char *page_list);
void clear_and_rotate_image_buffer(void);
extern short image_buffer_error_code;
extern void process_sprite_update_list_entry(int x, int y, struct SpriteDrawCommand *list, unsigned char *page_list);
void render_image_region(int x, int y);
extern short drawpage;
extern void draw_bob_sprite_entry(void *bob, int x, int y);
extern struct DisplayModeInfo vga_state;
extern short windows_environment_detected;
extern int windows_mode_code;
void set_image_pages(struct SpriteDrawCommand *sprite_update_list, int record_limit, short color_depth, unsigned char *front_page_buffer, unsigned char *back_page_buffer);
void redraw_image_region(int x, int y);
void render_image_with_options(int display_state, int color_depth, unsigned char *render_arg1, int render_arg2, int render_arg3);
int detect_windows_environment(void);


void f_ca51(void) { if (vga_state.render_state) {} }

/* Detects Windows and records the active Windows mode. */
#include <stdlib.h>
#define WINDOWS_VERSION_3_10_CODE 0x310
extern unsigned char *front_image_page_buffer;
extern unsigned char *image_page_back_buffer;
extern unsigned char *active_video_page_buffer;
int rotate_image_buffer(void);
extern unsigned int image_buffer_record_limit;
extern short image_color_depth;
extern unsigned char *image_update_list_start;
extern unsigned char *image_buffer_cursor;
extern void replay_sprite_update_list_entry(int);
void clear_and_rotate_image_buffer(void);
extern short image_buffer_error_code;
extern void process_sprite_update_list_entry();
void render_image_region(int x, int y);
extern short drawpage;
extern void draw_bob_sprite_entry();
extern short vga_state;
void set_image_pages(unsigned char *, int, int, unsigned char *, unsigned char *);
void redraw_image_region(int x, int y);
void render_image_with_options(int display_state, int color_depth, int render_arg1, int render_arg2, int render_arg3);
void f_ca51(void);

short windows_environment_detected = 0;
int windows_mode_code = -1;

int detect_windows_environment(void)
{
    if (getenv("WINDIR")) {
        windows_mode_code = WINDOWS_VERSION_3_10_CODE;
        windows_environment_detected = -1;
        return windows_environment_detected;
    } else {
        windows_environment_detected = 0;
        return windows_environment_detected;
    }
}

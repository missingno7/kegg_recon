#include "gfx.h"
/* Start the game and handle the display-copy key. */
#include <stdlib.h>
#define MINIMUM_CONVENTIONAL_MEMORY_BYTES 0x1f40
#define MAIN_RESOURCE_ARENA_BYTES 0x55730
#define INITIAL_SPRITE_UPDATE_LIMIT 0x100
#define PLANAR_COLOR_DEPTH 4
#define ALL_SYSTEM_REPORT_FLAGS -1
#define REQUIRED_HARDWARE_VGA 0x01
#define REQUIRED_HARDWARE_MOUSE 0x02
#define REQUIRED_HARDWARE_386_CPU 0x04
#define ASCII_UPPERCASE_S 0x53
extern short audio_stream_stop_flag;
extern unsigned char *file_error_state;
extern unsigned char *buf_lim;
extern int (*decode_hook)(void);
extern unsigned char front_page_bufs[];
extern unsigned char back_page_queue[];
extern struct SpriteDrawCommand sprite_commands[];
extern unsigned char *file_buf_ptr;
extern int decode_and_verify_asset(void);
extern int sys_report(int, int, unsigned);
extern void sysinit(int, int, int, int);
extern int check_hardware(unsigned long);
extern void fatal_exit(unsigned error_code, char *error_message);
extern void run_main_menu(void);
extern void set_image_pages(struct SpriteDrawCommand *sprite_update_list, int record_limit, short color_depth, unsigned char *front_page_buffer, unsigned char *back_page_buffer);
extern void *alloc_heap_block(int byte_count);
extern unsigned char prior_key_ascii;
extern unsigned char current_ascii;
extern void toggle_audio_transfer_mode(void);

/* _DATA [0x8428,0x842c) */
int file_operation_result = 0;

void main(void)
{
    /* Run startup checks before reserving the game's main resource arena. */
    if (sys_report(MINIMUM_CONVENTIONAL_MEMORY_BYTES, MAIN_RESOURCE_ARENA_BYTES, ALL_SYSTEM_REPORT_FLAGS) != 0)
        fatal_exit(0, 0);
    if (check_hardware(REQUIRED_HARDWARE_VGA | REQUIRED_HARDWARE_MOUSE | REQUIRED_HARDWARE_386_CPU) != 0)
        fatal_exit(0, 0);

    sysinit(-1, -1, 0, -1);
    file_error_state = alloc_heap_block(MAIN_RESOURCE_ARENA_BYTES);
    file_buf_ptr = file_error_state;
    buf_lim = file_error_state + MAIN_RESOURCE_ARENA_BYTES;
    decode_hook = decode_and_verify_asset;
    audio_stream_stop_flag = -1;
    /* Register the arena and load the protected-mode game support code. */
    set_image_pages(sprite_commands, INITIAL_SPRITE_UPDATE_LIMIT, PLANAR_COLOR_DEPTH,
                    front_page_bufs, back_page_queue);
    run_main_menu();
    fatal_exit(0, 0);
    exit(0);
}

void handle_s_key(void)
{
    /* Toggle the display-copy setting on a newly pressed S key. */
    if (prior_key_ascii != ASCII_UPPERCASE_S && current_ascii == ASCII_UPPERCASE_S)
        toggle_audio_transfer_mode();
}

#include "hw.h"
/* Selects video pages and controls the display start position. */
#include <i86.h>
#include <stdlib.h>
#include "vga.h"
#define VGA_CRTC_START_ADDRESS_HIGH_REGISTER 0x0c
#define VGA_CRTC_START_ADDRESS_LOW_REGISTER 0x0d
#define VGA_CRTC_START_ADDRESS_QUARTER_SHIFT 2
#define VGA_CRTC_START_ADDRESS_LOW_SHIFT 6
#define VGA_CRTC_REGISTER_HIGH_BYTE_MASK 0xff00
extern struct DisplayModeInfo vga_state;
extern short bios_video_mode_saved;
extern short video_restore_registered;
/* Timer callbacks and retrace waits bracket BIOS mode changes. */
extern void reset_timer(void);
extern int start_timer(int rate);
extern void restore_bios(void);
void save_bios(void);
extern struct InterruptState tmr_rec;
extern struct VideoModeInfo video_mode_table[VIDEO_MODE_COUNT];
extern struct VgaRegisterPreset vga_register_presets[VGA_REGISTER_PRESET_COUNT];
extern int clear_video_bytes_entry(int, int);
extern void set_vga_memory_layout(int);
void restore_vga_register_preset(struct VgaRegisterPreset *preset);
extern void initialize_vga_map_mask(void);
extern void clear_draw_page(short page);
extern void clear_vga_palette(void);
extern short vga_register_state_saved;
extern void _disable(void);
extern void _enable(void);
extern int update_crtc_register(unsigned char, unsigned char, unsigned char);
extern int old_display_mode;
extern void fill_clipped_vga_rectangle(int page, int left, int top, int right, int bottom, int color);
extern void set_vga_display_start(int offset);
extern void advance_video_page_indices(void);
extern int pending_horizontal_pan;
extern int update_attr_register(unsigned char, unsigned char, unsigned char);
extern void outpw(int, int);
extern int palette_fade_first_index;
extern int palette_fade_end_index;
extern int palette_fade_delay_ticks;
extern void write_dac_palette(void *, int, int, int);
extern void wait_for_tick(short ticks);
extern short vga_palette_saved;
extern int outp(int, int);
extern int inp(int);
extern void write_vga_palette(void *palette_bytes);
extern void set_vga_palette_rgb(unsigned char, unsigned char, unsigned char, unsigned char);
int set_display_mode(int mode);
void save_vga_state(void);
void restore_vga_register_state(void);
void set_video_viewport(int left, int top, int right, int bottom);
void set_video_display_address(int screen_x, int screen_y);
void set_vga_horizontal_panning(int pixel_pan);
void set_vga_horizontal_pan_register(unsigned char pixel_pan);
void set_vga_scanline_stride(int scanline_bytes);
void write_vga_mode_register(unsigned char mode_register_value);
void set_vga_line_compare(int scanline);
void set_vga_max_scan_line(unsigned char maximum_scanline);
void fade_dac(void *palette_bytes, int start_level, int end_level, int fade_step);
void read_vga_palette(unsigned char *palette_bytes);
void apply_saved_palette_once(void *palette_bytes);
void show_page(void);
void display_next_video_page(void);
void draw_page(int page);
extern short video_state_word_a;
extern short video_state_word_b;

short page_idx = 0;
short drawpage = 1;
short page2 = 2;
short page3 = 3;
/* Reserved video-page state. */
short video_page_state_a = 0;
short video_page_state_b = 1;
short src_page = 0;
short dst_page = 1;
short stored_page_2_index = 2;
short page_3 = 3;

void show_page(void) {
    page_idx = drawpage;
    if (vga_state.page_mode_classes[page_idx] == VIDEO_STORAGE_CLASS_8) set_vga_display_start(vga_state.page_offsets_or_transform_b[page_idx] << VGA_CRTC_START_ADDRESS_QUARTER_SHIFT);
    else set_vga_display_start(vga_state.page_offsets_or_transform_b[page_idx]);
    advance_video_page_indices();
}

void advance_video_page_indices(void) {
    drawpage = src_page;
    src_page = dst_page;
    dst_page = drawpage;
}

void display_next_video_page(void) {
    set_vga_display_start(vga_state.page_offsets_or_transform_b[page_idx] + vga_state.page_adjustments_or_transform_c[page_idx]);
    page_idx = src_page;
    src_page = dst_page;
    dst_page = page_idx;
}

void draw_page(int page_index) {
    set_vga_display_start(vga_state.page_offsets_or_transform_b[page_index] + vga_state.page_adjustments_or_transform_c[page_index]);
}

void set_vga_display_start(int start_address) {
    outpw(VGA_CRTC_INDEX_PORT, ((start_address >> VGA_CRTC_START_ADDRESS_QUARTER_SHIFT) & VGA_CRTC_REGISTER_HIGH_BYTE_MASK) | VGA_CRTC_START_ADDRESS_HIGH_REGISTER);
    outpw(VGA_CRTC_INDEX_PORT, ((start_address << VGA_CRTC_START_ADDRESS_LOW_SHIFT) & VGA_CRTC_REGISTER_HIGH_BYTE_MASK) | VGA_CRTC_START_ADDRESS_LOW_REGISTER);
}

#include "hw.h"
/* Saves and restores BIOS and VGA display state. */
#include <i86.h>
#include <stdlib.h>
#include "vga.h"
#define VGA_CRTC_OFFSET_REGISTER 0x13
#define VGA_ATTRIBUTE_HORIZONTAL_PAN_REGISTER 0x13
#define VGA_ATTRIBUTE_PAN_PRESERVE_MASK 0xf0
#define VGA_ATTRIBUTE_PAN_BITS 3
#define VGA_ATTRIBUTE_PAN_SHIFT 1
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
extern short page_idx;
extern short drawpage;
extern void set_vga_display_start(int offset);
extern void advance_video_page_indices(void);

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
extern short flip_source_page_index;
extern short flip_destination_page_index;

void save_bios(void);

void restore_bios(void);

int set_display_mode(int mode);

void save_vga_state(void);

void restore_vga_register_state(void);

void set_vga_memory_layout(int chain4_enabled);

void restore_vga_register_preset(struct VgaRegisterPreset *preset);

void initialize_vga_map_mask(void);

void clear_draw_page(short page);

void set_video_viewport(int left, int top, int right, int bottom);

int pending_horizontal_pan = 0;

void set_video_display_address(int screen_x, int screen_y) {
    page_idx = drawpage;
    set_vga_display_start(screen_y * vga_state.row_stride + vga_state.page_offsets_or_transform_b[page_idx] + screen_x);
    advance_video_page_indices();
}

void set_vga_horizontal_panning(int new_panning)
{
    extern void set_vga_horizontal_pan_register();
    set_vga_horizontal_pan_register(pending_horizontal_pan);
    pending_horizontal_pan = new_panning;
}

void set_vga_horizontal_pan_register(unsigned char pixel_pan) {
    update_attr_register(VGA_ATTRIBUTE_HORIZONTAL_PAN_REGISTER, VGA_ATTRIBUTE_PAN_PRESERVE_MASK,
                         (pixel_pan & VGA_ATTRIBUTE_PAN_BITS) << VGA_ATTRIBUTE_PAN_SHIFT);
}

void set_vga_scanline_stride(int scanline_bytes) {
    outpw(VGA_CRTC_INDEX_PORT, ((scanline_bytes >> 3) << 8) | VGA_CRTC_OFFSET_REGISTER);
}

void write_vga_mode_register(unsigned char mode_register_value);

void set_vga_line_compare(int scanline);

void set_vga_max_scan_line(unsigned char maximum_scanline);

void fade_dac(void *palette_bytes, int start_level, int end_level, int fade_step);

void read_vga_palette(unsigned char *palette_bytes);

void apply_saved_palette_once(void *palette_bytes);

void write_vga_palette(void *palette_bytes);

void clear_vga_palette(void);

void set_vga_palette_rgb(unsigned char color_index, unsigned char red, unsigned char green, unsigned char blue);

void show_page(void);

void advance_video_page_indices(void);

void display_next_video_page(void);

void draw_page(int page);

void set_vga_display_start(int offset);
/* Video mode records and VGA register presets. */
extern short video_restore_registered;
extern short bios_video_mode_saved;
extern short vga_register_state_saved;
extern struct VideoModeInfo video_mode_table[VIDEO_MODE_COUNT];
extern struct VgaRegisterPreset vga_register_presets[VGA_REGISTER_PRESET_COUNT];
extern short video_state_word_a;
extern int palette_fade_first_index;
extern int palette_fade_end_index;
extern int palette_fade_delay_ticks;
extern short vga_palette_saved;
extern short video_state_word_b;
extern short page_idx;
extern short drawpage;
extern short page2;
extern short page3;
extern short video_page_state_a;
extern short video_page_state_b;
extern short flip_source_page_index;
extern short flip_destination_page_index;
extern short stored_page_2_index;
extern short page_3;
extern struct DisplayModeInfo vga_state;

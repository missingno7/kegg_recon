#include "hw.h"
/* Saves BIOS video state and manages VGA display modes. */
#include <i86.h>
#include <stdlib.h>
#include "vga.h"
#define BIOS_VIDEO_MODE_13H 0x13
#define VGA_STANDARD_APERTURE 0xa0000
#define VGA_STANDARD_APERTURE_SIZE 0x10000
#define VGA_STANDARD_APERTURE_LAST_OFFSET 0xffff
#define VGA_EXTENDED_MEMORY_BASE 0x280000
#define VGA_EXTENDED_MEMORY_LAST_OFFSET 0x3ffff
#define VIDEO_PAGE_COUNT 4
#define VIDEO_MODE_COUNT 16
#define VGA_REGISTER_PRESET_COUNT 14
#define VIDEO_MODE_320X200_STANDARD 0
#define VIDEO_MODE_320X200_EXTENDED 1
#define VIDEO_MODE_320X240 2
#define VIDEO_MODE_360X200 3
#define VIDEO_MODE_360X240 4
#define VIDEO_MODE_320X400 5
#define VIDEO_MODE_320X480 6
#define VIDEO_MODE_360X400 7
#define VIDEO_MODE_360X480 8
#define VIDEO_MODE_256X200 9
#define VIDEO_MODE_256X240 0x0a
#define VIDEO_MODE_256X256 0x0b
#define VIDEO_MODE_320X192 0x0c
#define VIDEO_MODE_90X60_CLASS_8 0x0d
#define VIDEO_MODE_80X50_CLASS_8 0x0e
#define VIDEO_STORAGE_CLASS_STANDARD 0
#define VIDEO_STORAGE_CLASS_EXTENDED 1
#define VGA_MEMORY_LAYOUT_UNCHAINED 0
#define VGA_MEMORY_LAYOUT_CHAINED 1

#define BIOS_VIDEO_INTERRUPT 0x10
#define BIOS_VIDEO_GET_MODE 0x0f
#define BIOS_VIDEO_SET_MODE 0
#define VIDEO_ERROR_UNAVAILABLE_MODE 0x503

#define VGA_GRAPHICS_INDEX_PORT 0x3ce
#define VGA_GRAPHICS_DATA_PORT 0x3cf
#define VGA_SEQUENCER_INDEX_PORT 0x3c4
#define VGA_SEQUENCER_DATA_PORT 0x3c5
#define VGA_CRTC_DATA_PORT 0x3d5
#define VGA_ATTRIBUTE_PORT 0x3c0
#define VGA_MISC_OUTPUT_PORT 0x3c2

#define VGA_CRTC_HORIZONTAL_BLANK_END 0x03
#define VGA_CRTC_VERTICAL_RETRACE_END 0x11
#define VGA_CRTC_UNDERLINE_LOCATION 0x14
#define VGA_SEQUENCER_MEMORY_MODE 0x04
#define VGA_GRAPHICS_MODE 0x05
#define VGA_GRAPHICS_MISCELLANEOUS 0x06
#define VGA_CRTC_LAST_REGISTER 0x18
#define VGA_SEQUENCER_LAST_SMALL_REGISTER 4
#define VGA_SEQUENCER_LAST_REGISTER 8
#define VGA_ATTRIBUTE_FIRST_REGISTER 0x10
#define VGA_ATTRIBUTE_LAST_REGISTER 0x14
#define VGA_PRESET_SEQUENCER_SMALL_IMAGE_OFFSET 0x19
#define VGA_PRESET_ATTRIBUTE_IMAGE_OFFSET 0x1e
#define VGA_PRESET_SEQUENCER_IMAGE_OFFSET 0x23
#define VGA_PRESET_MISC_OUTPUT_IMAGE_OFFSET 0x2c
#define VGA_PRESET_INPUT_STATUS_1_IMAGE_OFFSET 0x2d
#define VGA_ATTRIBUTE_DISPLAY_ENABLE 0x20

#define VGA_PRESET_CRTC 0x01
#define VGA_PRESET_SEQUENCER_SMALL 0x02
#define VGA_PRESET_ATTRIBUTE 0x04
#define VGA_PRESET_SEQUENCER 0x08
#define VGA_PRESET_MISCELLANEOUS 0x10

struct BiosVideoModeRequest {
    short ax;
    short reserved_2;
    short bx;
    unsigned char reserved_6_to_27[22];
};
struct DisplayModeInfo vga_state;
/* Timer callbacks and retrace waits bracket BIOS mode changes. */
extern void reset_timer(void);
extern int start_timer(int rate);
extern void restore_bios(void);
void save_bios(void);
extern struct InterruptState tmr_rec;
extern int clear_video_bytes_entry(int, int);
extern void set_vga_memory_layout(int);
void restore_vga_register_preset(struct VgaRegisterPreset *preset);
extern void initialize_vga_map_mask(void);
extern void clear_draw_page(short page);
extern void clear_vga_palette(void);
extern void _disable(void);
extern void _enable(void);
extern int update_crtc_register(unsigned char, unsigned char, unsigned char);
extern int old_display_mode;
extern void fill_clipped_vga_rectangle(int page, int left, int top, int right, int bottom, int color);
extern short page_idx;
extern short drawpage;
extern void set_vga_display_start(int offset);
extern void advance_video_page_indices(void);
extern int pending_horizontal_pan;
extern int update_attr_register(unsigned char, unsigned char, unsigned char);
extern void outpw(int, int);
extern int palette_fade_first_index;
extern int palette_fade_end_index;
extern int palette_fade_delay_ticks;
extern void write_dac_palette(void *, int, int, int);
/* Delay through the logical timer tick service. */
extern void wait_for_tick(short ticks);
extern short vga_palette_saved;
extern int outp(int, int);
extern int inp(int);
extern void write_vga_palette(void *palette_bytes);
extern void set_vga_palette_rgb(unsigned char, unsigned char, unsigned char, unsigned char);
extern short flip_source_page_index;
extern short flip_destination_page_index;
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
extern short video_state_word_b;
extern short page2;
extern short page3;
extern short video_page_state_a;
extern short video_page_state_b;
extern short stored_page_2_index;
extern short page_3;

short video_restore_registered = 0;
short bios_video_mode_saved = 0;
short vga_register_state_saved = 0;
/* Game mode IDs pair BIOS requests with geometry and page sizes. */
struct VideoModeInfo video_mode_table[VIDEO_MODE_COUNT] = {
    {VIDEO_MODE_320X200_STANDARD, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_STANDARD, 0x140, 0xc8, 0x140, 0x10000, 0xfa00},
    {VIDEO_MODE_320X200_EXTENDED, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x140, 0xc8, 0x140, 0x10000, 0xfa00},
    {VIDEO_MODE_320X240, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x140, 0xf0, 0x140, 0x12c00, 0x12c00},
    {VIDEO_MODE_360X200, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x168, 0xc8, 0x168, 0x11940, 0x11940},
    {VIDEO_MODE_360X240, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x168, 0xf0, 0x168, 0x15180, 0x15180},
    {VIDEO_MODE_320X400, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x140, 0x190, 0x140, 0x20000, 0x1f400},
    {VIDEO_MODE_320X480, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x140, 0x1e0, 0x140, 0, 0x25800},
    {VIDEO_MODE_360X400, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x168, 0x190, 0x168, 0, 0x23280},
    {VIDEO_MODE_360X480, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x168, 0x1e0, 0x168, 0, 0x2a300},
    {VIDEO_MODE_256X200, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x100, 0xc8, 0x100, 0x10000, 0xc800},
    {VIDEO_MODE_256X240, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x100, 0xf0, 0x100, 0x10000, 0xf000},
    {VIDEO_MODE_256X256, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x100, 0x100, 0x100, 0x10000, 0x10000},
    {VIDEO_MODE_320X192, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_EXTENDED, 0x140, 0xc0, 0x148, 0x10000, 0xf600},
    {VIDEO_MODE_90X60_CLASS_8, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_8, 0x5a, 0x3c, 0x5a, 0x4000, 0x1518},
    {VIDEO_MODE_80X50_CLASS_8, 0, 0, {BIOS_VIDEO_MODE_13H}, 8, VIDEO_STORAGE_CLASS_8, 0x50, 0x32, 0x50, 0x4000, 0xfa0},
    {-1, 0, 0, {0}, 0, 0, 0, 0, 0, 0, 0},
};
/* Each mask selects the VGA register groups to restore for a mode. */
struct VgaRegisterPreset vga_register_presets[VGA_REGISTER_PRESET_COUNT] = {
    {0x11, {0}, {0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0, 0x41, 0, 0, 0, 0, 0, 0x31, 0x9c, 0x8e, 0x8f, 0x28, 0x40, 0x96, 0xb9, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0x63}, 0},
    {0x11, {0}, {0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0, 0x41, 0, 0, 0, 0, 0, 0x31, 0x9c, 0x8e, 0x8f, 0x28, 0x40, 0x96, 0xb9, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0x63}, 1},
    {0x11, {0}, {0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xb, 0x3e, 0, 0x41, 0, 0, 0, 0, 0, 0x31, 0xea, 0x8c, 0xdf, 0x28, 0x40, 0xe7, 4, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0xe3}, 2},
    {0x11, {0}, {0x6a, 0x59, 0x5a, 0x89, 0x61, 0x80, 0xbf, 0x1f, 0, 0x41, 0, 0, 0, 0, 0, 0x31, 0x9c, 0x8e, 0x8f, 0x2d, 0x40, 0x96, 0xb9, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0x63}, 3},
    {0x11, {0}, {0x6a, 0x59, 0x5a, 0x89, 0x61, 0x8e, 0xd, 0x3e, 0, 0x41, 0, 0, 0, 0, 0, 0x31, 0xea, 0xac, 0xdf, 0x2d, 0x40, 0xe7, 4, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0xe3}, 4},
    {0x11, {0}, {0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0, 0x40, 0, 0, 0, 0, 0, 0x31, 0x9c, 0x8e, 0x8f, 0x28, 0x40, 0x96, 0xb9, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0x63}, 5},
    {0x11, {0}, {0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xb, 0x3e, 0, 0x40, 0, 0, 0, 0, 0, 0x31, 0xea, 0x8c, 0xdf, 0x28, 0x40, 0xe7, 4, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0xe3}, 6},
    {0x11, {0}, {0x6a, 0x59, 0x5a, 0x89, 0x61, 0x80, 0xbf, 0x1f, 0, 0x40, 0, 0, 0, 0, 0, 0x31, 0x9c, 0x8e, 0x8f, 0x2d, 0x40, 0x96, 0xb9, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0x63}, 7},
    {0x11, {0}, {0x6a, 0x59, 0x5a, 0x89, 0x61, 0x8e, 0xd, 0x3e, 0, 0x40, 0, 0, 0, 0, 0, 0x31, 0xea, 0xac, 0xdf, 0x2d, 0x40, 0xe7, 4, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0xe3}, 8},
    {0x11, {0}, {0x5d, 0x3f, 0x40, 0x80, 0x4f, 0x80, 0xbf, 0x1f, 0, 0x41, 0, 0, 0, 0, 0, 0x31, 0x9c, 0x8e, 0x8f, 0x20, 0x40, 0x96, 0xb9, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0x63}, 9},
    {0x11, {0}, {0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0, 0x41, 0, 0, 0, 0, 0, 0x31, 0x9c, 0x8e, 0x8f, 0x29, 0x40, 0x7f, 0xb9, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0x63}, 0xc},
    {0x11, {0}, {0x6a, 0x59, 0x5a, 0x89, 0x61, 0x8e, 0xd, 0x3e, 0, 0x47, 0, 0, 0, 0, 0, 0x31, 0xea, 0xac, 0xdf, 0x2d, 0x40, 0xe7, 4, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0xe3}, 0xd},
    {0x11, {0}, {0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0, 0x47, 0, 0, 0, 0, 0, 0x31, 0x9c, 0x8e, 0x8f, 0x28, 0x40, 0x96, 0xb9, 0xa3, 0xff, 3, 1, 0xf, 0, 0xe, 0x41, 0, 0xf, 0, 0, 0, 0, 0, 0, 0, 0x40, 5, 0xf, 0xff, 0x63}, 0xe},
    {0, {0}, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0, 1, 2, 3, 4, 0, 1, 2, 3, 4, 0, 1, 2, 3, 4, 5, 6, 7, 8, 0xaa, 0xbb, 0xcc, 0xdd}, -1},
};
/* Reserved video mode state. */
short video_state_word_a = 0;

void save_bios(void) {
    union REGS regs;
    if (bios_video_mode_saved != -1) {
        regs.h.ah = BIOS_VIDEO_GET_MODE;
        int386(BIOS_VIDEO_INTERRUPT, &regs, &regs);
        vga_state.saved_video_mode = regs.h.al;
        if (video_restore_registered == 0) {
            atexit(restore_bios);
            video_restore_registered = -1;
        }
        bios_video_mode_saved = -1;
    }
}

void restore_bios(void) {
    int timer_was_active = tmr_rec.status;
    union REGS regs;
    if (bios_video_mode_saved == -1) {
        reset_timer();
        regs.h.ah = BIOS_VIDEO_SET_MODE;
        vga_state.reserved_vga_byte = vga_state.saved_video_mode;
        regs.h.al = vga_state.reserved_vga_byte;
        int386(BIOS_VIDEO_INTERRUPT, &regs, &regs);
        bios_video_mode_saved = 1;
        if (timer_was_active == -1)
            start_timer(0);
    }
}

int set_display_mode(int requested_mode_id)
{
    int video_memory_limit;
    int previous_timer_state;
    int mode_index;
    int page_index;
    int preset_index;
    int frame_buffer_base;
    int page_offset;
    struct BiosVideoModeRequest bios_register_block;
    previous_timer_state = tmr_rec.status;
    mode_index = 0;
    if (bios_video_mode_saved != -1) {
        save_bios();
    }
    while (video_mode_table[mode_index].mode_id != requested_mode_id && video_mode_table[mode_index].mode_id != -1) {
        mode_index++;
    }
    if (video_mode_table[mode_index].mode_id != -1) {
        reset_timer();
        clear_vga_palette();
        clear_video_bytes_entry(VGA_STANDARD_APERTURE, VGA_STANDARD_APERTURE_SIZE);
        if (vga_state.reserved_vga_byte != video_mode_table[mode_index].bios_mode_data.raw) {
            vga_state.reserved_vga_byte = video_mode_table[mode_index].bios_mode_data.bytes[0];
            bios_register_block.ax = video_mode_table[mode_index].bios_mode_data.word;
            bios_register_block.bx = video_mode_table[mode_index].bios_mode_number;
            int386(BIOS_VIDEO_INTERRUPT, (void *)&bios_register_block, (void *)&bios_register_block);
        }
        clear_video_bytes_entry(VGA_STANDARD_APERTURE, VGA_STANDARD_APERTURE_SIZE);
        vga_state.screen_width = video_mode_table[mode_index].pixel_width;
        vga_state.screen_height = video_mode_table[mode_index].pixel_height;
        vga_state.row_stride = video_mode_table[mode_index].scanline_bytes;
        vga_state.resolution_height = vga_state.screen_height;
        vga_state.viewport_left = 0;
        vga_state.viewport_top = 0;
        vga_state.viewport_right_or_width = vga_state.screen_width - 1;
        vga_state.viewport_bottom_or_height = vga_state.screen_height - 1;
        vga_state.buffer_size_or_draw_parameter = video_mode_table[mode_index].page_buffer_bytes;
        switch (video_mode_table[mode_index].storage_class) {
        case VIDEO_STORAGE_CLASS_STANDARD:
            video_memory_limit = VGA_STANDARD_APERTURE_LAST_OFFSET;
            frame_buffer_base = VGA_STANDARD_APERTURE;
            set_vga_memory_layout(VGA_MEMORY_LAYOUT_UNCHAINED);
            break;
        case VIDEO_STORAGE_CLASS_EXTENDED:
            video_memory_limit = VGA_EXTENDED_MEMORY_LAST_OFFSET;
            frame_buffer_base = VGA_EXTENDED_MEMORY_BASE;
            set_vga_memory_layout(VGA_MEMORY_LAYOUT_CHAINED);
            break;
        case VIDEO_STORAGE_CLASS_8:
            video_memory_limit = VGA_STANDARD_APERTURE_LAST_OFFSET;
            frame_buffer_base = VGA_STANDARD_APERTURE;
            set_vga_memory_layout(VGA_MEMORY_LAYOUT_CHAINED);
            vga_state.render_state = 0;
        }
        vga_state.mode_flags = video_mode_table[mode_index].mode_flags;
        page_offset = 0;
        for (page_index = 0; page_index < VIDEO_PAGE_COUNT; page_index++) {
            vga_state.plane_addresses_or_transform_a[page_index] = frame_buffer_base;
            vga_state.page_offsets_or_transform_b[page_index] = page_offset;
            vga_state.page_adjustments_or_transform_c[page_index] = 0;
            vga_state.page_mode_classes[page_index] = video_mode_table[mode_index].storage_class;
            page_offset += video_mode_table[mode_index].image_bytes;
            if ((page_offset + vga_state.buffer_size_or_draw_parameter) > video_memory_limit) {
                page_offset -= video_mode_table[mode_index].image_bytes;
            }
            clear_draw_page(page_index);
        }
        initialize_vga_map_mask();
        preset_index = 0;
        do {
            if (vga_register_presets[preset_index].mode_id == video_mode_table[mode_index].mode_id) {
                restore_vga_register_preset(&vga_register_presets[preset_index]);
                switch (video_mode_table[mode_index].storage_class) {
                case VIDEO_STORAGE_CLASS_STANDARD:
                    set_vga_memory_layout(VGA_MEMORY_LAYOUT_UNCHAINED);
                    break;
                case VIDEO_STORAGE_CLASS_EXTENDED:
                    set_vga_memory_layout(VGA_MEMORY_LAYOUT_CHAINED);
                    break;
                case VIDEO_STORAGE_CLASS_8:
                    set_vga_memory_layout(VGA_MEMORY_LAYOUT_CHAINED);
                    vga_state.render_state = 0;
                }
            }
            ++preset_index;
        } while (vga_register_presets[preset_index].mode_id != -1);
        if (previous_timer_state == -1) {
            start_timer(0);
        }
        return 0;
    }
    if (requested_mode_id) {
        return VIDEO_ERROR_UNAVAILABLE_MODE;
    }
    return 0;
}

void save_vga_state(void) {
    vga_state.graphics_read_map = vga_state.graphics_read_map_cache;
    vga_state.sequencer_plane_mask = vga_state.sequencer_plane_mask_cache;
    vga_state.graphics_controller_mode = vga_state.graphics_controller_mode_cache;
    vga_register_state_saved = -1;
}

void restore_vga_register_state(void) {
    extern void set_gc_read_map(unsigned int);
    extern void set_seq_plane_mask(unsigned int);
    extern void set_gc_mode(unsigned int);
    if (vga_register_state_saved == -1) {
        set_gc_read_map(vga_state.graphics_read_map);
        set_seq_plane_mask(vga_state.sequencer_plane_mask);
        set_gc_mode(vga_state.graphics_controller_mode);
        vga_register_state_saved = 1;
    }
}

void set_vga_memory_layout(int chain4_enabled)
{
    extern void set_gc_read_map(short);
    extern void set_seq_plane_mask(short);
    extern void set_gc_mode(short);
    if (chain4_enabled == 1) {
        _disable();
        outp(VGA_GRAPHICS_INDEX_PORT, VGA_GRAPHICS_MODE);
        outp(VGA_GRAPHICS_DATA_PORT, inp(VGA_GRAPHICS_DATA_PORT) & 0xef);
        outp(VGA_GRAPHICS_INDEX_PORT, VGA_GRAPHICS_MISCELLANEOUS);
        outp(VGA_GRAPHICS_DATA_PORT, inp(VGA_GRAPHICS_DATA_PORT) & 0xfd);
        outp(VGA_SEQUENCER_INDEX_PORT, VGA_SEQUENCER_MEMORY_MODE);
        outp(VGA_SEQUENCER_DATA_PORT, (inp(VGA_SEQUENCER_DATA_PORT) & 0xf7) | 4);
        outp(VGA_CRTC_INDEX_PORT, VGA_CRTC_UNDERLINE_LOCATION);
        outp(VGA_CRTC_DATA_PORT, inp(VGA_CRTC_DATA_PORT) & 0xbf);
        outp(VGA_CRTC_INDEX_PORT, VGA_CRTC_MODE_CONTROL);
        outp(VGA_CRTC_DATA_PORT, inp(VGA_CRTC_DATA_PORT) | 0x40);
        _enable();
    } else if (!chain4_enabled) {
        _disable();
        outp(VGA_GRAPHICS_INDEX_PORT, VGA_GRAPHICS_MODE);
        outp(VGA_GRAPHICS_DATA_PORT, inp(VGA_GRAPHICS_DATA_PORT) | -0xf0);
        outp(VGA_GRAPHICS_INDEX_PORT, VGA_GRAPHICS_MISCELLANEOUS);
        outp(VGA_GRAPHICS_DATA_PORT, inp(VGA_GRAPHICS_DATA_PORT) | -0xfe);
        outp(VGA_SEQUENCER_INDEX_PORT, VGA_SEQUENCER_MEMORY_MODE);
        outp(VGA_SEQUENCER_DATA_PORT, inp(VGA_SEQUENCER_DATA_PORT) | -0xf8);
        outp(VGA_CRTC_INDEX_PORT, VGA_CRTC_UNDERLINE_LOCATION);
        outp(VGA_CRTC_DATA_PORT, inp(VGA_CRTC_DATA_PORT) | -0xc0);
        outp(VGA_CRTC_INDEX_PORT, VGA_CRTC_MODE_CONTROL);
        outp(VGA_CRTC_DATA_PORT, inp(VGA_CRTC_DATA_PORT) & -0x41);
        _enable();
    }
    set_gc_read_map(0);
    set_seq_plane_mask(0xf);
    set_gc_mode(0x40);
    vga_state.render_state = (unsigned short)chain4_enabled;
}

void restore_vga_register_preset(struct VgaRegisterPreset *preset) {
    int register_index;
    initialize_vga_map_mask();
    _disable();
    if (preset->restore_groups & VGA_PRESET_CRTC) {
        for (register_index = 0; register_index <= VGA_CRTC_LAST_REGISTER; register_index++)
            outpw(VGA_CRTC_INDEX_PORT, ((unsigned int)preset->register_bytes[register_index] << 8) | register_index);
    }
    if (preset->restore_groups & VGA_PRESET_SEQUENCER_SMALL) {
        for (register_index = 0; register_index <= VGA_SEQUENCER_LAST_SMALL_REGISTER; register_index++)
            outpw(VGA_SEQUENCER_INDEX_PORT, ((unsigned int)preset->register_bytes[register_index + VGA_PRESET_SEQUENCER_SMALL_IMAGE_OFFSET] << 8) | register_index);
    }
    if (preset->restore_groups & VGA_PRESET_ATTRIBUTE) {
        for (register_index = VGA_ATTRIBUTE_FIRST_REGISTER; register_index <= VGA_ATTRIBUTE_LAST_REGISTER; register_index++) {
            outp(VGA_ATTRIBUTE_PORT, register_index | VGA_ATTRIBUTE_DISPLAY_ENABLE);
            outp(VGA_ATTRIBUTE_PORT, preset->register_bytes[register_index + VGA_PRESET_ATTRIBUTE_IMAGE_OFFSET]);
        }
    }
    if (preset->restore_groups & VGA_PRESET_SEQUENCER) {
        for (register_index = 0; register_index <= VGA_SEQUENCER_LAST_REGISTER; register_index++)
            outpw(VGA_SEQUENCER_INDEX_PORT, ((unsigned int)preset->register_bytes[register_index + VGA_PRESET_SEQUENCER_IMAGE_OFFSET] << 8) | register_index);
    }
    if (preset->restore_groups & VGA_PRESET_MISCELLANEOUS) {
        outp(VGA_MISC_OUTPUT_PORT, preset->register_bytes[VGA_PRESET_MISC_OUTPUT_IMAGE_OFFSET]);
        outp(VGA_INPUT_STATUS_1_PORT, preset->register_bytes[VGA_PRESET_INPUT_STATUS_1_IMAGE_OFFSET]);
    }
    _enable();
    initialize_vga_map_mask();
}

void initialize_vga_map_mask(void)
{
    update_crtc_register(VGA_CRTC_HORIZONTAL_BLANK_END, 0xff, 0x80);
    update_crtc_register(VGA_CRTC_VERTICAL_RETRACE_END, 0x7f, 0);
}

void clear_draw_page(short page_index)
{
    fill_clipped_vga_rectangle(page_index, vga_state.viewport_left, vga_state.viewport_top, vga_state.viewport_right_or_width, vga_state.viewport_bottom_or_height, 0);
}

void set_video_viewport(int left, int top, int right, int bottom) {
    int t;
    if (left > right) { t = left; left = right; right = t; }
    if (top > bottom) { t = top; top = bottom; bottom = t; }
    vga_state.viewport_left = left;
    vga_state.viewport_right_or_width = right;
    vga_state.viewport_top = top;
    vga_state.viewport_bottom_or_height = bottom;
    vga_state.screen_height = vga_state.viewport_bottom_or_height - vga_state.viewport_top + 1;
    vga_state.screen_width = vga_state.viewport_right_or_width - vga_state.viewport_left + 1;
}

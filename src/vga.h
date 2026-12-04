/* VGA.H: VGA display-mode state and register presets. */
#ifndef VGA_H
#define VGA_H

#define VIDEO_MODE_COUNT 16
#define VGA_REGISTER_PRESET_COUNT 14
#define VGA_CRTC_INDEX_PORT 0x3d4
#define VGA_CRTC_LINE_COMPARE 0x18
#define VGA_CRTC_MAX_SCAN_LINE 0x09
#define VGA_CRTC_MODE_CONTROL 0x17
#define VGA_CRTC_OVERFLOW 0x07
#define VGA_DAC_MAX_COMPONENT 0x3f
#define VGA_INPUT_STATUS_1_PORT 0x3da
#define VIDEO_STORAGE_CLASS_8 8

struct DisplayModeInfo {
    short render_state;
    int plane_addresses_or_transform_a[4];
    int page_offsets_or_transform_b[4];
    int page_adjustments_or_transform_c[4];
    unsigned char page_mode_classes[4];
    int buffer_size_or_draw_parameter;
    int row_stride;
    int resolution_height;
    int screen_width;
    int screen_height;
    int viewport_left;
    int viewport_top;
    int viewport_right_or_width;
    int viewport_bottom_or_height;
    unsigned char mode_flags;
    unsigned char sequencer_plane_mask;
    unsigned char graphics_read_map;
    unsigned char reserved_vga_byte;
    unsigned char saved_video_mode;
    unsigned char graphics_controller_mode;
    unsigned char graphics_controller_mode_cache;
    unsigned char sequencer_plane_mask_cache;
    unsigned char graphics_read_map_cache;
    unsigned char tail;
};

struct VideoModeInfo {
    int mode_id;
    short bios_mode_number;
    short reserved;
    union { int raw; short word; unsigned char bytes[4]; } bios_mode_data;
    unsigned char mode_flags;
    unsigned char storage_class;
    int pixel_width;
    int pixel_height;
    int scanline_bytes;
    int image_bytes;
    int page_buffer_bytes;
};

struct VgaRegisterPreset {
    unsigned char restore_groups;
    unsigned char reserved[3];
    unsigned char register_bytes[48];
    int mode_id;
};

#endif

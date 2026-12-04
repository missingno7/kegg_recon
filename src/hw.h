/* HW.H: Hardware, DOS and DPMI definitions shared by the low-level modules. */
#ifndef HW_H
#define HW_H

#define DOS_INTERRUPT 0x21
#define DOS_PAGE_ALIGNED_ADDRESS_MASK 0xffffefff
#define DPMI_INTERRUPT 0x31
#define KEYBOARD_RELEASE_BIT 0x80
#define PIC_MASTER_COMMAND_PORT 0x20
#define PIC_SLAVE_COMMAND_PORT 0xa0

struct DpmiInterruptContext { short state; unsigned char saved_registers[20]; };

struct InterruptState {
    short status;
    short state_saved;
    short cleanup_registered;
    unsigned int old_dpmi_offset;
    unsigned short old_dpmi_selector;
    unsigned int old_dos_offset;
    unsigned short old_dos_segment;
    unsigned short descriptor_selector;
    unsigned short descriptor_offset;
    unsigned char interrupt_number;
    unsigned char irq_line;
    unsigned char saved_pic_mask;
    unsigned int hook_flags;
    unsigned int handler_address;
    unsigned int physical_start;
    unsigned int physical_end;
    unsigned int mapping_length;
    int allocated_base;
    unsigned int dpmi_memory_handle;
    char *mapped_address;
};

union KeyboardHookFlags {
    unsigned short word;
    unsigned char bytes[2];
};

union KeyboardKeyBitmap {
    unsigned short word;
    struct {
        unsigned char low, high;
    }
    bytes;
};

#endif

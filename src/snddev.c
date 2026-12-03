/* Installs and configures the Sound Blaster callback. */
#include <stdlib.h>
#include <string.h>

#include "hw.h"
#include "sound.h"
#define SOUND_CALLBACK_VECTOR_OFFSET 8
#define SOUND_SLAVE_IRQ_VECTOR_OFFSET 0x60
#define SOUND_CALLBACK_STUB_BYTES 0x69
#define SOUND_CALLBACK_HANDLER_OFFSET 0x90
#define SOUND_ERROR_DEVICE_NOT_READY 0x605
#define SOUND_ERROR_CALLBACK_SETUP_FAILED 0x607

extern short sound_blaster_detected;
extern unsigned char sound_blaster_irq;
extern unsigned char sound_blaster_dma_channel;
struct DpmiInterruptContext { short state; unsigned char saved_registers[20]; };
extern struct InterruptState scbctx;
extern short sound_blaster_base_port;
extern int load_protracker_module(int, int, int, int, int);
extern void stop_protracker_module(void);
extern void release_sound_callback(void);
/* PIC vectors and DPMI hooks are shared with the timer and keyboard setup. */
extern unsigned char picvec;
extern unsigned char slave_pic_vector_base;
extern unsigned char sndvec;
extern unsigned char sound_system_irq_line;
extern unsigned char sound_callback_interrupt_number;
extern unsigned char sound_callback_irq_line;
extern struct InterruptState sndirq;
extern int audio_dma_allocation_bytes;
extern char *next_screenshot_filename;
extern void stop_audio_stream(void);
extern void restore(struct InterruptState *record);
extern void free_dpmi_memory(unsigned int memory_selector);
extern void save_irq(void *, void(*)(void));
extern int save_screen_image(char *);
void prepare_sound_callback(void);
/* Entry point of the mapped Sound Blaster callback. */
extern void __far a_70(void);
extern int sound_callback_hook_flags;
extern int sound_callback_physical_start;
extern int sound_callback_mapping_state;
extern struct SoundBlasterIrqStub *sound_callback_mapped_address;
extern unsigned dpmi_err;
extern int install(struct InterruptState *record);

int sound_callback_allocation_size = 0;

short initialize_sound_device(int device_mode, short sample_rate)
{
    int unused_8;
    if (sound_blaster_detected == -1) {
        if (scbctx.status == -1)
            release_sound_callback();
        atexit(stop_protracker_module);
        return load_protracker_module(device_mode, sample_rate, sound_blaster_base_port, sound_blaster_irq, sound_blaster_dma_channel);
    }
    return SOUND_ERROR_DEVICE_NOT_READY;
}

void restore_sound_device(void)
{
    if (scbctx.status == -1)
        stop_protracker_module();
}

void prepare_sound_callback(void)
{
    if (sound_blaster_detected == -1) {
        sound_callback_irq_line = sound_blaster_irq + SOUND_CALLBACK_VECTOR_OFFSET;
        sound_callback_interrupt_number = sound_callback_irq_line;
        if (sound_blaster_irq >= 8)
            sound_callback_interrupt_number += SOUND_SLAVE_IRQ_VECTOR_OFFSET;
        save_irq(&scbctx, release_sound_callback);
    }
}

void release_sound_callback(void)
{
    if (sound_blaster_detected == -1) {
        stop_audio_stream();
        restore(&scbctx);
        free_dpmi_memory(sound_callback_allocation_size);
        sound_callback_allocation_size = 0;
    }
}

int configure_sound_callback(int allocation_bytes)
{
    struct SoundBlasterIrqStub * interrupt_stub;
    if (!allocation_bytes) {
        allocation_bytes = sound_callback_hook_flags;
        if (!allocation_bytes) {
            return 0;
        }
    }
    if (sound_blaster_detected != -1 || sndirq.status == -1) {
        return SOUND_ERROR_INTERRUPT_UNAVAILABLE;
    }
    sound_callback_hook_flags = allocation_bytes;
    prepare_sound_callback();
    sound_callback_physical_start = (int)a_70;
    sound_callback_mapping_state = (int)((unsigned char __far *)a_70 + SOUND_CALLBACK_STUB_BYTES);
    if (install(&scbctx) != -1) {
        if ((allocation_bytes & 1) == 1) {
            interrupt_stub = sound_callback_mapped_address;
            interrupt_stub->dsp_base_port = sound_blaster_base_port;
            interrupt_stub->handler_entry_offset = SOUND_CALLBACK_HANDLER_OFFSET;
            if (sound_blaster_irq < 8) {
                interrupt_stub->pic_command_port = PIC_MASTER_COMMAND_PORT;
            } else {
                interrupt_stub->pic_command_port = PIC_SLAVE_COMMAND_PORT;
            }
        }
        if (dpmi_err) {
            return SOUND_ERROR_CALLBACK_SETUP_FAILED;
        }
    }
    return 0;
}

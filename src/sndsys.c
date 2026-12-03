/* Initializes the Sound Blaster transfer system. */
#include <string.h>

#include "hw.h"
#include "sound.h"
#define SOUND_DMA_DEFAULT_BUFFER_BYTES 0x500
#define SOUND_DMA_ALLOCATION_SLACK 0x1010
#define DOS_PAGE_OFFSET_MASK 0xfff
#define SOUND_IRQ_STUB_BYTES 0x69
#define SOUND_TRANSFER_HANDLER_OFFSET 0x280
#define SOUND_ERROR_DMA_SETUP_FAILED 0x607

extern signed short sound_blaster_detected;
extern unsigned char sound_blaster_irq;
extern unsigned char sndvec;
extern unsigned char sound_system_irq_line;
/* PIC vectors and DPMI hooks are shared with the timer and keyboard setup. */
extern unsigned char picvec;
extern unsigned char slave_pic_vector_base;
extern struct InterruptState sndirq;
extern void save_irq(void *, void(*)(void));
extern void release_sound_system(void);
void prepare_sound_system(void);
extern unsigned char sound_callback_interrupt_number;
extern unsigned char sound_callback_irq_line;
struct DpmiInterruptContext { short state; unsigned char saved_registers[20]; };
extern struct InterruptState scbctx;
extern int sound_callback_allocation_size;
extern char *next_screenshot_filename;
extern void stop_audio_stream(void);
extern void stop_protracker_module(void);
extern void restore(struct InterruptState *record);
extern void free_dpmi_memory(unsigned int memory_selector);
extern int save_screen_image(char *);
extern void release_sound_callback(void);
/* Entry point of the mapped Sound Blaster IRQ handler. */
extern void __far a_0(void);
extern int sound_system_hook_flags;
extern int sound_system_handler_address;
extern int sound_system_physical_start;
extern int sound_system_mapping_state;
extern struct SoundBlasterIrqStub *sound_system_mapped_address;
extern unsigned dpmi_err;
extern unsigned char *audio_dma_memory;
extern short sound_blaster_base_port;
extern unsigned dpmi_selector_or_failure_marker;
extern void __far sound_blaster_irq_handler(void);
extern int install(struct InterruptState *record);
extern unsigned char *allocate_dpmi_memory(int);

int audio_dma_buffer_bytes = SOUND_DMA_DEFAULT_BUFFER_BYTES;
int audio_dma_allocation_bytes = 0;

void prepare_sound_system(void)
{
    if (sound_blaster_detected == -1) {
        sound_system_irq_line = sound_blaster_irq + picvec;
        sndvec = sound_system_irq_line;
        if (sound_blaster_irq >= 8)
            sndvec += slave_pic_vector_base - 8 - picvec;
        save_irq(&sndirq, release_sound_system);
    }
}

void release_sound_system(void)
{
    if (sound_blaster_detected == -1) {
        stop_audio_stream();
        restore(&sndirq);
        free_dpmi_memory(audio_dma_allocation_bytes);
        audio_dma_allocation_bytes = 0;
    }
}

int configure_sound_dma(int bytes_requested)
{
    struct SoundBlasterIrqStub * interrupt_stub;
    if (!bytes_requested) {
        bytes_requested = sound_system_hook_flags;
        if (!bytes_requested) {
            return 0;
        }
    }
    if (sound_blaster_detected != -1 || scbctx.status == -1) {
        return SOUND_ERROR_INTERRUPT_UNAVAILABLE;
    }
    sound_system_hook_flags = bytes_requested;
    prepare_sound_system();
    sound_system_handler_address = (int)sound_blaster_irq_handler;
    sound_system_physical_start = (int)a_0;
    sound_system_mapping_state = (int)((unsigned char __far *)a_0 + SOUND_IRQ_STUB_BYTES);
    /* Install the Sound Blaster transfer hook and reserve its DMA buffer. */
    if (install(&sndirq) != -1) {
        if ((bytes_requested & 1) == 1) {
            interrupt_stub = sound_system_mapped_address;
            interrupt_stub->dsp_base_port = sound_blaster_base_port;
            interrupt_stub->handler_entry_offset = SOUND_TRANSFER_HANDLER_OFFSET;
            if (sound_blaster_irq < 8) {
                interrupt_stub->pic_command_port = PIC_MASTER_COMMAND_PORT;
            } else {
                interrupt_stub->pic_command_port = PIC_SLAVE_COMMAND_PORT;
            }
        }
        if (dpmi_err) {
            return SOUND_ERROR_DMA_SETUP_FAILED;
        }
        if (bytes_requested) {
            audio_dma_memory = allocate_dpmi_memory(audio_dma_buffer_bytes + SOUND_DMA_ALLOCATION_SLACK);
            if (audio_dma_memory) {
                audio_dma_memory = (unsigned char *)((unsigned int)(audio_dma_memory + DOS_PAGE_OFFSET_MASK) & DOS_PAGE_ALIGNED_ADDRESS_MASK);
                audio_dma_allocation_bytes = dpmi_selector_or_failure_marker;
            } else {
                return SOUND_ERROR_DMA_SETUP_FAILED;
            }
        }
    }
    return 0;
}

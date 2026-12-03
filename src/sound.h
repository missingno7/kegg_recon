/* SOUND.H: Sound requests and the Sound Blaster interrupt stub. */
#ifndef SOUND_H
#define SOUND_H

#define SOUND_ERROR_INTERRUPT_UNAVAILABLE 0x606

/* Level sound-table entries are four dwords; submit_audio_request uses one-based indices. */
struct AudioRequest {
    unsigned char *source_address;
    int byte_count;
    int sample_rate;
    int playback_mode;
};

/* Word operands at byte offsets 2, 4 and 6 are patched in the callback stub. */
struct SoundBlasterIrqStub {
    unsigned char instruction_prefix[2];
    short dsp_base_port;
    short handler_entry_offset;
    short pic_command_port;
};

#endif

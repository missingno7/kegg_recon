/* Seeds the game random generator and scales its results. */
/* Shared DPMI memory status. */
#include <stdlib.h>
#include <i86.h>
#include <string.h>
extern unsigned int largest_dpmi_free_block_bytes;
extern int dos_memory_error;
extern unsigned int largest_dos_free_block_bytes;
extern unsigned int dpmi_err;
extern void *heap_block;
extern unsigned int dpmi_dos_segment;
extern unsigned int dpmi_selector_or_failure_marker;
extern unsigned int dpmi_segment_linear_base;
#define RNG_ROTATE_COUNT_MASK 0xff
#define RNG_RESULT_MASK 0xffff
#define RNG_RANGE_SCALE_SHIFT 16
void seed_random_generator(int a, int b);
int next_random_value(void);
int random_in_range(int minimum, int maximum);
void *alloc_heap_block(int byte_count);
void free_heap_block(void *p);
unsigned int query_largest_dpmi_free_block(void);
unsigned int allocate_dpmi_memory(int byte_count);
void free_dpmi_memory(unsigned int memory_handle);
unsigned int query_largest_dos_free_block(void);

int random_seed_low = 0x5daf753b;
int random_seed_high = -1001132175;

/* The game uses a two-word multiply-and-rotate generator for varied gameplay. */
void seed_random_generator(int first_seed, int second_seed) {
    extern int random_seed_low, random_seed_high;
    random_seed_low = first_seed;
    random_seed_high = second_seed;
}

int next_random_value(void) {
    unsigned int product = random_seed_low * random_seed_high++;
    random_seed_low = _rotl(random_seed_low, product & RNG_ROTATE_COUNT_MASK);
    return product & RNG_RESULT_MASK;
}

int random_in_range(int minimum, int maximum) {
    unsigned int product = random_seed_low * random_seed_high++;
    random_seed_low = _rotl(random_seed_low, product & RNG_ROTATE_COUNT_MASK);
    /* Scale the low word plus one across the inclusive [minimum, maximum] range. */
    return minimum + ((((product & RNG_RESULT_MASK) + 1) *
                       (unsigned int)(maximum - minimum + 1)) >> RNG_RANGE_SCALE_SHIFT);
}

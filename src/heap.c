/* Shared DPMI memory status. */
#include "hw.h"
void *heap_block;
/* Manages conventional and DPMI heap blocks. */
#include <stdlib.h>
#include <i86.h>
#include <string.h>
/* Application error code returned when memory allocation fails. */
#define HEAP_ALLOCATION_ERROR_CODE 0x505
#define DPMI_GET_FREE_MEMORY_INFORMATION 0x0500
#define DPMI_FREE_MEMORY_INFO_BYTES 48
extern int random_seed_low;
extern int random_seed_high;
extern unsigned int largest_dos_free_block_bytes;
extern unsigned int dpmi_err;
extern unsigned int dpmi_dos_segment;
extern unsigned int dpmi_selector_or_failure_marker;
extern unsigned int dpmi_segment_linear_base;
void seed_random_generator(int a, int b);
int next_random_value(void);
int random_in_range(int minimum, int maximum);
void *alloc_heap_block(int byte_count);
void free_heap_block(void *p);
unsigned int query_largest_dpmi_free_block(void);
unsigned int allocate_dpmi_memory(int byte_count);
void free_dpmi_memory(unsigned int memory_handle);
unsigned int query_largest_dos_free_block(void);

unsigned int largest_dpmi_free_block_bytes = 0;
int dos_memory_error = 0;

void *alloc_heap_block(int byte_count) {
    if (byte_count == 0) {
        heap_block = (void *)1;
        dos_memory_error = HEAP_ALLOCATION_ERROR_CODE;
    } else {
        heap_block = malloc(byte_count);
        if (heap_block == 0)
            dos_memory_error = HEAP_ALLOCATION_ERROR_CODE;
        else
            dos_memory_error = 0;
    }
    return heap_block;
}

void free_heap_block(void *memory_block) { free(memory_block); }

unsigned int query_largest_dpmi_free_block(void) {
    union REGS regs;
    struct SREGS sregs;
    unsigned char dpmi_info[DPMI_FREE_MEMORY_INFO_BYTES];
    memset(&sregs, 0, sizeof(sregs));
    regs.x.eax = DPMI_GET_FREE_MEMORY_INFORMATION;
    sregs.es = FP_SEG(dpmi_info);
    regs.x.edi = (unsigned int)dpmi_info;
    int386x(DPMI_INTERRUPT, &regs, &regs, &sregs);
    /* DPMI 0500h puts the largest available free block in the first dword. */
    largest_dpmi_free_block_bytes = *(unsigned int *)dpmi_info;
    return largest_dpmi_free_block_bytes;
}

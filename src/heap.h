#ifndef MOH_HEAP_H
#define MOH_HEAP_H

#include "psx.h"

/* one metadata record per possible block start, no payload storage */
enum
{
    GAME_HEAP_UNITS = (0x12B810 / 16) - 2
};

typedef struct
{
    uint32 units, link_or_owner, flags, checksum;
} HEAP_BLOCK;

typedef struct
{
    uint32 module_base, module_size;
    uint32 start, size, tail, free_head;
    uint32 serial, used_units, free_units, peak_units, minimum_free;
    HEAP_BLOCK blocks[GAME_HEAP_UNITS + 1];
} GAME_HEAP;

extern GAME_HEAP game_heap;

uint32 game_heap_initialize(uint32 start, uint32 size);
uint32 game_heap_reset(void);
uint32 game_heap_allocate(uint32 size);
void game_heap_release(uint32 allocation);
void game_free_if_allocated(uint32 allocation);
uint32 game_allocate_with_retry(uint32 size);
uint32 game_heap_calloc(uint32 size, uint32 count);

#endif

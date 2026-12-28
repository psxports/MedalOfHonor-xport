#include "heap.h"

#include <stdio.h>
#include <stdlib.h>

#include "psx_gpu.h"
#include "xport_trace.h"

#include "diagnostics.h"
#include "game_main.h"
#include "render.h"
#include "terrain.h"

static void game_heap_log_init(uint32 start, uint32 size);

GAME_HEAP game_heap;

static void exit_on_allocation_failure(void)
{
    FUNCTION_MARKER(0x80022530, "SLUS_009.74");
    bios_exit(-1);
}

static uint32 game_heap_allocate_tagged(uint32 size, uint32 owner, uint32 flags)
{
    uint32 units, free_head, prev, block_idx, block_units, next, prev_flags;
    uint32 remaining, serial, free_units, used, tag, checksum, high_water;
    sint32 interrupts_enabled;
    FUNCTION_MARKER(0x80036C14, "SLUS_009.74");
    if (!size)
        return 0;
    interrupts_enabled = xport_bios_enter_critical();
    units = ((size + 15) >> 4) + 1;
    free_head = game_heap.free_head;
    prev = free_head;
    block_idx = game_heap.blocks[prev].link_or_owner;
    for (;;)
    {
        block_units = game_heap.blocks[block_idx].units;
        if (block_units >= units)
            break;
        prev = block_idx;
        if (block_idx == free_head)
            goto allocation_failed;
        block_idx = game_heap.blocks[block_idx].link_or_owner;
    }
    if (block_units == units)
    {
        if (block_idx == prev)
            goto allocation_failed;
        next = game_heap.blocks[block_idx].link_or_owner;
        checksum = 0xB562439F - (game_heap.blocks[prev].units + next + game_heap.blocks[prev].flags);
        game_heap.blocks[prev].link_or_owner = next;
        game_heap.blocks[prev].checksum = checksum;
    }
    else
    {
        next = game_heap.blocks[block_idx].link_or_owner;
        prev_flags = game_heap.blocks[block_idx].flags;
        remaining = block_units - units;
        game_heap.blocks[block_idx].units = remaining;
        checksum = 0xB562439F - (remaining + next + prev_flags);
        game_heap.blocks[block_idx].checksum = checksum;
        block_idx += remaining;
    }
    game_heap.free_head = prev;
    serial = game_heap.serial;
    free_units = game_heap.free_units;
    tag = flags | 0x80000000 | serial;
    checksum = 0xB562439F - (units + owner + tag);
    free_units -= units;
    used = game_heap.used_units;
    game_heap.blocks[block_idx].checksum = checksum;
    high_water = game_heap.peak_units;
    game_heap.blocks[block_idx].units = units;
    game_heap.blocks[block_idx].link_or_owner = owner;
    game_heap.blocks[block_idx].flags = tag;
    game_heap.free_units = free_units;
    used += units;
    game_heap.used_units = used;
    if ((sint32)high_water < (sint32)used)
        game_heap.peak_units = used;
    if ((sint32)free_units < (sint32)game_heap.minimum_free)
        game_heap.minimum_free = free_units;
    game_heap.serial = serial + 0x10000;
    if (interrupts_enabled)
        xport_bios_exit_critical();
    return block_idx + 1;
allocation_failed:
    if (interrupts_enabled)
        xport_bios_exit_critical();
    return 0;
}

uint32 game_heap_initialize(uint32 start, uint32 size)
{
    uint32 units;
    FUNCTION_MARKER(0x80036B20, "SLUS_009.74");
    game_heap.start = start;
    game_heap.size = size;
    game_heap_log_init(start, size);
    units = (size >> 4) - 2;
    if (!units || units > GAME_HEAP_UNITS)
        runtime_error("Invalid heap budget", size);
    game_heap.free_units = units;
    game_heap.minimum_free = units;
    game_heap.free_head = 0;
    game_heap.peak_units = 0;
    game_heap.used_units = 0;
    game_heap.tail = units;
    game_heap.serial = 0x10000;
    game_heap.blocks[0] = (HEAP_BLOCK){.units = units, .checksum = 0xB562439F - units};
    game_heap.blocks[units] = (HEAP_BLOCK){.checksum = 0xB562439F};
    gpu_packet_free(level_packets.data);
    level_packets.data = NULL;
    level_packets.size = 0;
    tsp_res_forget(0);
#ifdef _DEBUG
    fputs("Returning from InitHeap()...\n", stdout);
    fflush(stdout);
#endif
    return 0;
}

uint32 game_heap_reset(void)
{
    FUNCTION_MARKER(0x80036AF8, "SLUS_009.74");
    return game_heap_initialize(game_heap.start, game_heap.size);
}

uint32 game_heap_allocate(uint32 size)
{
    FUNCTION_MARKER(0x80036BF0, "SLUS_009.74");
    return game_heap_allocate_tagged(size, 0, 0);
}

void game_heap_release(uint32 allocation)
{
    uint32 block, size, flags, checksum, end, next, prev;
    const char *diagnostic;
    uint32 free_units, used, next_size, next_link, prev_size;
    sint32 interrupts_enabled;
    FUNCTION_MARKER(0x80036E44, "SLUS_009.74");
    interrupts_enabled = xport_bios_enter_critical();
    block = allocation - 1;
    if (block >= game_heap.tail)
    {
        diagnostic = "WARNING - Attempt to free an invalid or corrupt memory block !\n";
        goto error;
    }
    size = game_heap.blocks[block].units;
    flags = game_heap.blocks[block].flags;
    checksum = size + game_heap.blocks[block].link_or_owner + flags + game_heap.blocks[block].checksum;
    if (checksum != 0xB562439F)
    {
        diagnostic = "WARNING - Attempt to free an invalid or corrupt memory block !\n";
        goto error;
    }
    if (size > game_heap.tail - block)
    {
        diagnostic = "WARNING - Memory overrun detected during free() !\n";
        goto error;
    }
    end = block + size;

    if (game_heap.blocks[end].units + game_heap.blocks[end].link_or_owner + game_heap.blocks[end].flags + game_heap.blocks[end].checksum != checksum)
    {
        diagnostic = "WARNING - Memory overrun detected during free() !\n";
        goto error;
    }
    if ((sint32)flags >= 0)
    {
        diagnostic = "WARNING - Attempt to free an already free memory block !\n";
        goto error;
    }
    tsp_res_forget(allocation);
    prev = game_heap.free_head;
    free_units = game_heap.free_units;
    game_heap.blocks[block].flags = 0;
    size = game_heap.blocks[block].units;
    used = game_heap.used_units;
    next = game_heap.blocks[prev].link_or_owner;
    game_heap.free_units = free_units + size;
    game_heap.used_units = used - size;
    if (prev != next)
    {
        for (;;)
        {
            if (prev < block && block < next || prev >= next && (prev < block || block < next))
                break;
            prev = next;
            next = game_heap.blocks[prev].link_or_owner;
        }
    }
    size = game_heap.blocks[block].units;
    if (block + size == next)
    {
        next_size = game_heap.blocks[next].units;
        game_heap.blocks[block].units = size + next_size;
        next_link = game_heap.blocks[next].link_or_owner;
        game_heap.blocks[block].link_or_owner = next_link;
        if (prev == next)
            prev = block;
    }
    else
    {
        game_heap.blocks[block].link_or_owner = next;
    }
    prev_size = game_heap.blocks[prev].units;
    if (prev + prev_size == block)
    {
        size = game_heap.blocks[block].units;
        game_heap.blocks[prev].units = prev_size + size;
        next_link = game_heap.blocks[block].link_or_owner;
        block = prev;
        game_heap.blocks[prev].link_or_owner = next_link;
    }
    else
    {
        flags = game_heap.blocks[prev].flags;
        game_heap.blocks[prev].link_or_owner = block;
        game_heap.blocks[prev].checksum = 0xB562439F - (prev_size + block + flags);
    }
    size = game_heap.blocks[block].units;
    next = game_heap.blocks[block].link_or_owner;
    flags = game_heap.blocks[block].flags;
    game_heap.free_head = prev;
    game_heap.blocks[block].checksum = 0xB562439F - (size + next + flags);
    if (interrupts_enabled)
        xport_bios_exit_critical();
    return;
error:
    if (interrupts_enabled)
        xport_bios_exit_critical();
#ifdef _DEBUG
    fputs(diagnostic, stdout);
    fflush(stdout);
#else
    (void)diagnostic;
#endif
}

void game_free_if_allocated(uint32 allocation)
{
    FUNCTION_MARKER(0x8001DFB0, "SLUS_009.74");
    if (allocation)
        game_heap_release(allocation);
}

uint32 game_allocate_with_retry(uint32 size)
{
    uint32 allocation;
    FUNCTION_MARKER(0x80016718, "SLUS_009.74");
    if (!size)
        size = 1;
    for (;;)
    {
        allocation = game_heap_allocate(size);
        if (allocation)
            return allocation;
        exit_on_allocation_failure();
    }
}

static uint32 game_heap_calloc_tagged(uint32 size, uint32 count, uint32 owner, uint32 flags)
{
    FUNCTION_MARKER(0x80036DC4, "SLUS_009.74");
    if (count != 1)
        size *= count;
    if (!size)
        return 0;
    /* payload owners clear their own typed state */
    return game_heap_allocate_tagged(size, owner, flags);
}

uint32 game_heap_calloc(uint32 size, uint32 count)
{
    FUNCTION_MARKER(0x80036DA0, "SLUS_009.74");
    return game_heap_calloc_tagged(size, count, 0, 0);
}

static void game_heap_log_init(uint32 start, uint32 size)
{
    static const char heap_format[] = "Custom heap initialization called (addr=0x%lX, size=%lud.\n";
    FORMAT_ARGUMENTS values = {0};
    uint32 defaults[3] = {0, 0, 0xFFFFFFFF};
    char heap_message[sizeof(heap_format) + 18u];
    values.count = 2;
    values.kinds[0] = values.kinds[1] = PSX_FORMAT_UNSIGNED_WORD;
    values.values[0].value = start;
    values.values[1].value = size;
    psx_format_arguments_bounded(xport_host_ref(heap_message), sizeof(heap_message), xport_host_ref((void *)heap_format), xport_host_ref(defaults), format_read_argument, &values);
#ifdef _DEBUG
    fputs(heap_message, stdout);
    fflush(stdout);
#endif
}

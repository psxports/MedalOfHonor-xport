#include "batch.h"
#include <string.h>

void spread_particle_position_refs_native(uint32 pool, XportMemoryRef position, sint32 count, uint32 lifetime,
    uint32 horizontal_spread, uint32 vertical_spread, uint32 size,
    uint32 parameter, uint32 extra_flags)
{
    uint32 index, slot, flags, random, first, second, third, value, remaining;
    uint32 horizontal_width, vertical_width, horizontal_base, vertical_base;
    remaining = (uint32)count;
    horizontal_width = horizontal_spread << 1;
    horizontal_base = 0 - horizontal_spread;
    vertical_width = vertical_spread + 5;
    vertical_base = 0 - vertical_spread;
    slot = pool;
    for (index = 0; index < 15; ++index, slot += 0x74)
    {
        flags = r_u32(slot);
        if (flags & 1)
            continue;
        w_u32(slot, flags | 0x31 | extra_flags);
        w_u32(slot + 4, lifetime);
        random = sub_8001552C();
        w_u32(slot + 8, (uint32)((sint32)(random << 12) >> 15));
        if (position.kind == XPORT_MEMORY_REF_GUEST) {
            first = r_u32(position.guest_address);
            second = r_u32(position.guest_address + 4);
            third = r_u32(position.guest_address + 8);
        } else if (position.kind == XPORT_MEMORY_REF_HOST &&
            xport_memory_readable(position.host_pointer, 12)) {
            memcpy(&first, position.host_pointer, sizeof(first));
            memcpy(&second, (const uint8 *)position.host_pointer + 4, sizeof(second));
            memcpy(&third, (const uint8 *)position.host_pointer + 8, sizeof(third));
        } else {
            draft_fail_fast("Invalid native spread-particle position", 0x800727B4);
        }
        w_u32(slot + 0x28, first);
        w_u32(slot + 0x2C, second);
        w_u32(slot + 0x30, third);
        first = r_u32(slot + 0x28);
        second = r_u32(slot + 0x2C);
        third = r_u32(slot + 0x30);
        w_u32(slot + 0x34, first);
        w_u32(slot + 0x38, second);
        w_u32(slot + 0x3C, third);
        first = r_u32(slot + 0x34);
        second = r_u32(slot + 0x38);
        third = r_u32(slot + 0x3C);
        w_u32(slot + 0x40, first);
        w_u32(slot + 0x44, second);
        w_u32(slot + 0x48, third);
        w_u32(slot + 0x10, 0x10000);
        w_u8(slot + 0x4C, 60);
        w_u8(slot + 0x4E, 0);
        w_u8(slot + 0x4D, 0);
        w_u32(slot + 0xC, 0);
        value = horizontal_base;
        if (horizontal_width)
        {
            random = sub_8001552C();
            value += (uint32)((sint32)(random * horizontal_width) >> 15);
        }
        w_u32(slot + 0x1C, value << 16);
        value = vertical_base;
        if (vertical_width)
        {
            random = sub_8001552C();
            value += (uint32)((sint32)(random * vertical_width) >> 15);
        }
        w_u32(slot + 0x20, value << 16);
        value = horizontal_base;
        if (horizontal_width)
        {
            random = sub_8001552C();
            value += (uint32)((sint32)(random * horizontal_width) >> 15);
        }
        w_u32(slot + 0x24, value << 16);
        w_u32(slot + 0x14, 0x10000);
        value = size + 15;
        w_u8(slot + 0x70, value);
        w_u8(slot + 0x71, value);
        --remaining;
        w_u32(slot + 0x18, parameter);
        if ((sint32)remaining <= 0)
            return;
    }
}

void sub_800727B4(uint32 pool, uint32 position, sint32 count, uint32 lifetime,
    uint32 horizontal_spread, uint32 vertical_spread, uint32 size,
    uint32 parameter, uint32 extra_flags)
{
    FUNCTION_MARKER(0x800727B4, "LEVEL.BIN");
    spread_particle_position_refs_native(pool, xport_guest_ref(position), count, lifetime,
        horizontal_spread, vertical_spread, size, parameter, extra_flags);
}

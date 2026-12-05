#include "batch.h"
#include <string.h>

void simple_particle_position_refs_native(uint32 pool, XportMemoryRef position)
{
    uint32 index, slot, flags, random, x, y, z;
    slot = pool;
    for (index = 0; index < 5; ++index, slot += 36)
    {
        flags = r_u32(slot);
        if (flags & 1)
            continue;
        w_u32(slot, flags | 1);
        w_u32(slot + 4, 60);
        random = sub_8001552C();
        w_u32(slot + 8, (uint32)((sint32)(random << 12) >> 15));
        if (position.kind == XPORT_MEMORY_REF_GUEST) {
            x = r_u32(position.guest_address);
            y = r_u32(position.guest_address + 4);
            z = r_u32(position.guest_address + 8);
        } else if (position.kind == XPORT_MEMORY_REF_HOST &&
            xport_memory_readable(position.host_pointer, 12)) {
            memcpy(&x, position.host_pointer, sizeof(x));
            memcpy(&y, (const uint8 *)position.host_pointer + 4, sizeof(y));
            memcpy(&z, (const uint8 *)position.host_pointer + 8, sizeof(z));
        } else {
            draft_fail_fast("Invalid native simple-particle position", 0x80072244);
        }
        w_u32(slot + 16, x);
        w_u32(slot + 20, y);
        w_u32(slot + 24, z);
        w_u32(slot + 28, 0x20000);
        w_u8(slot + 34, 60);
        w_u8(slot + 33, 60);
        w_u8(slot + 32, 60);
        random = sub_8001552C();
        w_u32(slot + 12, (uint32)((sint32)(random * 25) >> 15) + 8);
        return;
    }
}

void sub_80072244(uint32 pool, uint32 position)
{
    FUNCTION_MARKER(0x80072244, "LEVEL.BIN");
    simple_particle_position_refs_native(pool, xport_guest_ref(position));
}

uint32 sub_80074A60(void)
{
    uint32 owner;
    FUNCTION_MARKER(0x80074A60, "LEVEL.BIN");
    owner = sub_80074898(15);
    if (owner)
    {
        w_u32(owner + 0x36C, 0x80074A38);
        sub_8005C97C(owner, 0, 0);
        sub_8005C97C(owner, 2, 0);
        sub_8005C97C(owner, 3, 0);
    }
    return owner;
}

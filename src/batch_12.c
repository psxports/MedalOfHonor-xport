#include "batch.h"

uint32 sub_80043E38(uint32 owner, uint32 parameter2, uint32 target, uint32 index)
{
    uint32 data, kind;
    uint32 random, record, value, position, midpoint;
    FUNCTION_MARKER(0x80043E38, "LEVEL.BIN");
    data = r_u32(owner + 0x388);
    
    if (object_handle_equals_refs_native(data + 0x54, xport_host_ref(&target), 0)) return 0;
    kind = r_u32(target + 8);
    if (kind - 0x13F0u < 10 || kind == 0x25) return 0;
    sub_8004C1B4(owner, parameter2, target, index);
    if (r_u16(data + 0x38) & 0x100)
    {
        w_u16(owner + 0x368, 0);
        w_u16(owner + 0x366, 0);
        w_u16(owner + 0x364, 0);
        sub_800719C0(owner, 6, 6, 0x4B, 0x10000, 0x1000, 0x40000, 5, 0);
        sub_80042DF8(owner);
        level_sub_8006B8F0(owner);
        return 1;
    }
    if (r_u32(target + 8) == 0x1402)
    {
        random = sub_8001552C();
        level_sub_80041CE8(0, (uint32)((sint32)random >> 15) + 12,
            owner, 0x20000, 0, 0x10000, 0x4CCD, 0, 0, 0, 0);
    }
    level_sub_8006B8F0(owner);
    /* keep the original reads and discarded local midpoint arithmetic */
    record = r_u32(target + 0x304) + index * 72;
    position = r_u32(owner + 0x20C);
    value = r_u32(record + 0x20);
    midpoint = (uint32)((sint32)((value << 16) + position) >> 1);
    (void)midpoint;
    value = r_u32(record + 0x24);
    position = r_u32(owner + 0x210);
    midpoint = (uint32)((sint32)((value << 16) + position) >> 1);
    (void)midpoint;
    value = r_u32(record + 0x28);
    position = r_u32(owner + 0x214);
    midpoint = (uint32)((sint32)((value << 16) + position) >> 1);
    (void)midpoint;
    return 1;
}

uint32 sub_80044014(uint32 owner, uint32 parameter2, uint32 target, uint32 parameter4)
{
    uint32 data, kind;
    FUNCTION_MARKER(0x80044014, "LEVEL.BIN");
    data = r_u32(owner + 0x388);
    
    if (object_handle_equals_refs_native(data + 0x54, xport_host_ref(&target), 0)) return 0;
    kind = r_u32(target + 8);
    if (kind - 0x13F0u < 10 || kind == 0x1777) return 0;
    sub_8004C1B4(owner, parameter2, target, parameter4);
    if (r_u16(data + 0x38) & 0x100)
    {
        w_u16(owner + 0x368, 0);
        w_u16(owner + 0x366, 0);
        w_u16(owner + 0x364, 0);
        sub_800719C0(owner, 6, 6, 0x4B, 0x10000, 0x1000, 0x40000, 5, 0);
        sub_80042DF8(owner);
        level_sub_8006B8F0(owner);
    }
    return 1;
}


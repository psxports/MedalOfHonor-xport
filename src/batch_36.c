#include "batch.h"

uint32 sub_80050658(uint32 owner, uint32 target)
{
    uint32 x, owner_x, z, owner_z, smaller;
    FUNCTION_MARKER(0x80050658, "LEVEL.BIN");
    x = r_u32(target + 0x20C);
    owner_x = r_u32(owner + 0x20C);
    z = r_u32(target + 0x214);
    x -= owner_x;
    owner_z = r_u32(owner + 0x214);
    if ((sint32)x < 0) x = 0 - x;
    z -= owner_z;
    if ((sint32)z < 0) z = 0 - z;
    smaller = (sint32)z < (sint32)x ? z : x;
    return ((sint32)x >> 16) + ((sint32)z >> 16) - ((sint32)smaller >> 17);
}

void sub_800506B0(uint32 owner)
{
    uint32 data, record;
    sint32 index = 0, count;
    FUNCTION_MARKER(0x800506B0, "LEVEL.BIN");
    data = r_u32(owner + 0x388);
    record = data + 0xB0;
    count = r_s32(data + 0x18);
    if (count <= 0) return;
    do {
        sub_8006B234(record, 0, 2);
        ++index;
        count = r_s32(data + 0x18);
        record += 0x144;
    } while (index < count);
}

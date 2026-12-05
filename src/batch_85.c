#include "batch.h"

void sub_80061160(void)
{
    FUNCTION_MARKER(0x80061160, "LEVEL.BIN");
}

void sub_800611D0(uint32 owner)
{
    uint32 player, state, player_state, distance, limit, height;
    FUNCTION_MARKER(0x800611D0, "LEVEL.BIN");
    player = r_u32(0x8009D654);
    state = r_u32(owner + 0x388);
    player_state = r_u32(player + 0x388);
    distance = sub_80050658(owner, player);
    limit = r_u32(state);
    if ((sint32)limit < (sint32)distance) return;
    height = r_u32(player + 0x210);
    limit = r_u32(state + 4);
    if ((sint32)height < (sint32)limit) return;
    w_u32(player_state + 0x70, limit);
}

uint32 sub_80061244(uint32 resource, uint32 parameter)
{
    uint32 previous, owner, flags, state, value, height;
    FUNCTION_MARKER(0x80061244, "LEVEL.BIN");
    previous = r_u32(0x8009A5B8);
    if (previous == resource) w_u32(0x8009A5B8, 0);
    else sub_8006149C();
    owner = level_sub_8006B5B8(0, 8, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
    {
        if (parameter) sub_80036E44(parameter);
        return 0;
    }
    w_u32(owner + 8, 0x4C);
    w_u32(owner + 0x10, 0x203);
    w_u32(owner + 0x36C, 0x800611D0);
    w_u32(owner + 0x384, 0x8006A318);
    flags = r_u32(owner + 12);
    state = r_u32(owner + 0x388);
    w_u32(owner + 0x14, 0);
    w_u32(owner + 0x370, 0);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 12, flags | 0x20000);
    level_sub_80074AD8(owner, resource);
    value = r_s16(parameter + 0x2A);
    w_u32(state, value);
    value = r_s16(parameter + 0x2C);
    height = r_u32(owner + 0x210);
    w_u32(state + 4, height - (value << 16));
    return owner;
}

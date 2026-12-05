#include "batch.h"

void level2p_sub_80076414(uint32 owner)
{
    uint32 state, handle, target, target_state, port, value, flags, other_flags;
    uint32 x, y, z, direction_x, direction_y, direction_z;
    sint32 old_mode, mode, scaled;

    FUNCTION_MARKER(0x80076414, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    handle = r_u32(state + 0xA0);
    target = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
    port = r_u8(state + 0x726);
    old_mode = r_s8(state + 0x727);
    mode = r_s8(0x8008FE58 + port);
    target_state = r_u32(target + 0x388);
    if (old_mode != mode) level2p_sub_80076118(owner, state, port);
    if (r_s32(owner + 0x210) > 0x13880000)
    {
        level2p_sub_8004B60C(owner, 0x27100000, 0);
        printf_no_arguments_guest(0x8003CF7C, 44);
    }
    if (r_u32(owner + 0x38) & 0x4000)
    {
        (void)r_u32(state + 0x83C);
        level2p_sub_80074A2C(owner);
        goto update;
    }
    if (sub_80068A64(state + 0x82C))
    {
        flags = r_u32(state);
        w_u32(state, flags & 0xFFFFBFFF);
        w_u32(owner + 0x36C, 0x800767D8);
        level2p_sub_80047E10(target_state);
        goto release;
    }
    if (level2p_sub_8006FE38(port, 5))
    {
        if (!sub_80068A64(state + 0x82C))
        {
            handle = r_u32(state + 0x82C);
            target = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
            value = r_u32(target + 0x3C);
            w_u32(target + 0x3C, value | 0x400);
        }
        level2p_sub_80068A04(state + 0x82C, 0);
        goto release;
    }
    handle = r_u32(state + 0x82C);
    target = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
    value = r_u32(target + 0x3C);
    w_u32(target + 0x3C, value | 0x4000);
    flags = r_u32(owner + 0xC);
    other_flags = r_u32(owner + 0x10);
    w_u32(owner + 0xC, (flags | 0x20000) & 0xFFFFFFDF);
    w_u32(owner + 0x10, other_flags | 0x11);
    direction_x = r_u16(target + 0x344);
    direction_y = r_u16(target + 0x34A);
    direction_z = r_u16(target + 0x350);
    value = r_u32(target + 0x22C);
    w_u32(owner + 0x22C, value);
    value = r_u32(target + 0x22C);
    w_u32(state + 0x800, value);
    scaled = (sint16)direction_x * -75;
    x = r_u32(target + 0x20C);
    value = scaled >> 11;
    w_u32(owner + 0x20C, x + (value << 16));
    scaled = (sint16)direction_y * -155;
    y = r_u32(owner + 0x208);
    value = scaled >> 12;
    w_u32(owner + 0x210, y + (value << 16));
    scaled = (sint16)direction_z * -75;
    z = r_u32(target + 0x214);
    value = scaled >> 11;
    w_u32(owner + 0x214, z + (value << 16));
    goto update;

release:
    value = r_u32(owner + 0x28);
    w_u32(state + 0x840, value);
    flags = r_u32(owner + 0xC);
    w_u32(owner + 0xC, (flags & 0xFFFDFFFF) | 0x20);
    flags = r_u32(owner + 0x10);
    w_u32(owner + 0x10, flags & 0xFFFFFFEE);
    x = r_u32(state + 0x830);
    y = r_u32(state + 0x834);
    z = r_u32(state + 0x838);
    w_u32(owner + 0x20C, x);
    w_u32(owner + 0x210, y);
    w_u32(owner + 0x214, z);
update:
    level2p_sub_8003FF0C(owner);
    if (r_s32(owner + 0x288) < 0)
    {
        w_u32(owner + 0x288, 1);
        w_u32(owner + 0x28C, 1);
        value = r_u32(owner + 0x22C);
        w_u32(owner + 0x22C, value + 0x8000000);
    }
    level2p_sub_8003FC00(owner);
    flags = r_u32(state);
    value = r_u32(state + 0x70);
    w_u32(state + 4, flags);
    if (value)
    {
        w_u32(state + 0x74, value);
        w_u32(state + 0x70, 0);
    }
    else if (r_u32(state + 0x74))
    {
        w_u32(owner + 0x21C, 0);
        w_u32(state + 0x74, 0);
    }
    value = r_u32(owner + 0x284);
    w_u32(state + 0x8C, value);
    flags = r_u32(state);
    value = r_u32(state + 0x674);
    w_u32(state, flags & 0xFFFFF1FF);
    if ((sint32)value > 0) w_u32(state + 0x674, (sint32)value >> 1);
    level2p_sub_80082394(owner, 0);
}

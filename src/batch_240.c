#include "batch.h"

void level2p_sub_80075D04(uint32 owner, uint32 state)
{
    uint32 mode, flags, previous, source_x, source_y, source_z, action, changed = 0;
    uint32 x, y, z;
    sint32 first_abs, second_abs, turn, saved_frame, current_frame;

    FUNCTION_MARKER(0x80075D04, "LEVEL2P.BIN");
    mode = r_u32(state + 0x4A8);
    if (mode & 4)
    {
        if (!(mode & 8)) goto apply_animation;
        local_motion_native_outputs(owner, state, &source_x, &source_y, &source_z);
        previous = r_u32(state + 0x1F0);
        level2p_sub_80075074(owner, state, source_z, source_x);
        goto update_action;
    }

    local_motion_native_outputs(owner, state, &source_x, &source_y, &source_z);
    flags = r_u32(state);
    previous = r_u32(state + 0x1F0);
    if (flags & 0x6000000)
    {
        action = ((flags & 0x6000000) >> 25) + 0x2A;
        w_u32(state + 0x1F0, action);
        w_u32(state, flags & 0xF9FFFFFF);
        goto update_action;
    }
    if (r_u32(state + 0x70))
    {
        action = (sint32)source_y > 0 ? 0x15 : 0x14;
        goto store_action;
    }
    if (!r_u32(owner + 0x284))
    {
        action = 0x12;
        if (r_u32(state + 0x8C) && r_s32(owner + 0x21C) < 0) action = 0x11;
        goto store_action;
    }
    if (!r_u32(state + 0x8C))
    {
        action = 0x13;
        goto store_action;
    }
    if (flags & 0x600)
    {
        level2p_sub_80075074(owner, state, source_z, source_x);
        goto update_action;
    }
    if (flags & 0x800)
    {
        action = flags & 2 ? 0x10 : 8;
        goto store_action;
    }

    first_abs = sub_8001DB60(source_z);
    if (first_abs <= 0x20000)
    {
        second_abs = sub_8001DB60(source_x);
        if (second_abs <= 0x20000) goto turning;
    }
    first_abs = sub_8001DB60(source_z);
    second_abs = sub_8001DB60(source_x);
    flags = r_u32(state);
    if (second_abs < first_abs)
    {
        if (flags & 2) action = (sint32)source_z > 0x20000 ? 10 : 11;
        else action = (sint32)source_z > 0x20000 ? 2 : 3;
    }
    else
    {
        if (flags & 2) action = (sint32)source_x > 0x20000 ? 13 : 12;
        else action = (sint32)source_x > 0x20000 ? 5 : 4;
    }
    goto store_action;

turning:
    turn = r_s32(owner + 0x238);
    flags = r_u32(state);
    if (turn > 0x10000) action = flags & 2 ? 15 : 7;
    else if (turn < -0x10000) action = flags & 2 ? 14 : 6;
    else action = flags & 2 ? 9 : 0;

store_action:
    w_u32(state + 0x1F0, action);
update_action:
    changed = level2p_sub_80074F84(owner, state, previous, state + 0x100,
        source_z, source_x, source_y);
apply_animation:
    level2p_sub_800751BC(owner, state, changed, state + 0xA4, state + 0x100);
    if (!changed)
    {
        saved_frame = r_s16(state + 0x4EC);
        current_frame = r_s16(state + 0x102);
        if (saved_frame == current_frame) return;
    }
    x = r_u16(state + 0x102);
    w_u16(state + 0x4EC, x);
    x = r_u32(owner + 0x20C);
    y = r_u32(owner + 0x210);
    z = r_u32(owner + 0x214);
    w_u32(state + 0x4E0, x);
    w_u32(state + 0x4E4, y);
    w_u32(state + 0x4E8, z);
}

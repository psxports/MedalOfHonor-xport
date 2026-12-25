#include "batch.h"

static void reaction_accumulate_frame(uint32 owner, uint32 state, uint32 offset)
{
    uint32 axis, animation, table, descriptor, stream, packed, value, delta;
    for (axis = 0; axis < 3; ++axis)
    {
        animation = r_s16(state + 0x100);
        table = r_u32(state + 0x11C);
        descriptor = r_u32(table + (animation << 2));
        stream = r_u32(descriptor + 4);
        packed = r_u32(stream + offset + 4);
        value = r_u32(owner + 0x1F0 + axis * 4);
        if (!axis) delta = (sint32)(packed << 22) >> 11;
        else if (axis == 1)
        {
            delta = (sint32)(packed << 11) >> 21;
            delta <<= 11;
        }
        else
        {
            delta = (sint32)(packed << 1) >> 22;
            delta <<= 11;
        }
        w_u32(owner + 0x1F0 + axis * 4, value + delta);
    }
}

void level2p_sub_80075894(uint32 owner, uint32 state)
{
    uint32 contact, previous, flags, action, volume = 0, choice, changed;
    uint32 frame, offset, x, y, z;
    sint32 current, maximum, threshold;

    FUNCTION_MARKER(0x80075894, "LEVEL2P.BIN");
    contact = r_u32(owner + 0x284);
    previous = r_u32(state + 0x1F0);
    if (contact)
    {
        if (previous >= 0x20 && previous <= 0x22)
        {
            flags = r_u32(state);
            if (!(flags & 0x40000000))
            {
                threshold = previous == 0x20 ? 49 : previous == 0x21 ? 60 : 23;
                if (r_s16(state + 0x102) >= threshold) volume = 0x10000;
            }
        }
        else if (previous >= 0x25 && previous <= 0x2A)
        {
            action = previous == 0x25 || previous == 0x28 || previous == 0x2A ? 0x23 : 0x24;
            volume = 0x20000;
            w_u32(state + 0x1F0, action);
            w_u32(owner + 0x218, 0);
            w_u32(owner + 0x200, 0);
        }
    }
    else
    {
        flags = r_u32(owner + 0x38);
        if ((flags & 0x18000) && previous - 0x25 < 2)
        {
            action = previous == 0x26 ? 0x28 : 0x27;
            volume = 0x20000;
            w_u32(state + 0x1F0, action);
            w_u32(owner + 0x218, 0);
            w_u32(owner + 0x200, 0);
        }
        else if (r_u32(state + 0x4A8) & 2)
        {
            current = r_s16(state + 0x100);
            if (current == 0x28) w_u32(state + 0x1F0, 0x2A);
            else if (current == 0x27) w_u32(state + 0x1F0, 0x29);
        }
    }
    if (volume)
    {
        choice = random_next();
        choice = ((sint32)(choice << 1) >> 15) + 0x19;
        multiplayer_play_voice(0, choice, owner, volume, 0,
            0x8000, 0x3333, 0, 0, 0, 0);
        flags = r_u32(state);
        w_u32(state, flags | 0x40000000);
    }
    changed = level2p_sub_80074F84(owner, state, previous, state + 0x100, 0, 0, 0);
    frame = r_u16(state + 0x102);
    level2p_sub_800751BC(owner, state, changed, state + 0xA4, state + 0x100);
    if (!changed)
    {
        if (r_s16(state + 0x102) < (sint16)frame)
        {
            do
            {
                ++frame;
                maximum = r_s16(state + 0x660);
                current = (sint16)frame;
                if (maximum < current) { frame = 0; current = 0; }
                offset = (uint32)current * 20;
                reaction_accumulate_frame(owner, state, offset);
            } while (r_s16(state + 0x102) < current);
        }
        if ((sint16)frame < r_s16(state + 0x102))
        {
            do
            {
                ++frame;
                current = (sint16)frame;
                offset = (uint32)current * 20;
                reaction_accumulate_frame(owner, state, offset);
            } while (current < r_s16(state + 0x102));
        }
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

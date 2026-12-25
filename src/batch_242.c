#include "batch.h"

void level2p_sub_800767D8(uint32 owner)
{
    uint32 state, port, flags, value, first, second, third, slot, kind, row;
    uint32 edge, refresh, other, other_state, handle, adjustment, next, delta;
    sint32 old_mode, mode;

    FUNCTION_MARKER(0x800767D8, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    port = r_u8(state + 0x726);
    old_mode = r_s8(state + 0x727);
    mode = r_s8(0x8008FE58 + port);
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
    if (r_u32(owner + 0x284))
    {
        value = level2p_sub_8005A3E4(3, owner);
        if (value & 2)
        {
            flags = r_u32(owner + 0x38);
            w_u32(owner + 0x38, flags | 2);
        }
        if (r_u32(owner + 0x284) && level2p_sub_8006FDCC(port, 8))
        {
            flags = r_u32(state);
            kind = r_u8(state + 0x55);
            flags |= 0x20;
            w_u32(state, flags);
            if (kind == 5)
            {
                w_u32(state, (flags & 0xFFDFFFFF) | 0x140);
                w_u32(state + 0x67C, 0x98F);
            }
            else if (flags & 0x400000)
            {
                kind = r_u8(state + 0x55);
                if (r_s16(0x8008F948 + kind * 68))
                {
                    w_u32(state, (flags & 0xFFFFFFBF) | 0x200000);
                    w_u32(state + 0x67C, 0x1DB);
                }
            }
            goto movement_ready;
        }
    }
    flags = r_u32(state);
    w_u32(state, flags & 0xFFDFFF9F);
movement_ready:
    value = level2p_sub_80077FA4(owner, state);
    w_u32(state + 0x844, value);
    kind = r_s16(owner + 0x11E);
    if (kind == 2 || (r_s32(state + 0x48) > 0 && kind == 8)
        || kind == 9 || kind == 10 || kind == 13 || kind == 16)
    {
        flags = r_u32(state); w_u32(state, flags | 0x800000);
    }
    else
    {
        flags = r_u32(state); w_u32(state, flags & 0xFF7FFFFF);
    }
    edge = 0;
    if (r_u32(0x8008FE5C + port * 4) & 0x100)
        edge = !(r_u32(0x8008FE64 + port * 4) & 0x100);
    if (edge)
    {
        if (r_u32(state + 0x7D0)) level2p_sub_8007D0A4(owner, state);
        else level2p_sub_8007D0DC(owner, state);
    }
    else if (r_u32(state + 0x7D0) && r_u32(0x800968C4) != 0xFFFFFFFF && !r_u8(0x800968E4))
        level2p_sub_8007D0DC(owner, state);
    if (!r_u32(state + 0x710) && !r_u32(state + 0x6F8) && level2p_sub_8006FE38(port, 2))
        level2p_sub_8007D430(owner, state);
    refresh = level2p_sub_8005A3E4(0x11, owner) != 0;
    if (refresh)
    {
        value = level2p_sub_80076378(owner);
        sub_8005A1B8(owner, 0x11, 0);
        slot = (sint8)value;
        w_u8(state + 0x54, value);
    }
    else slot = r_s8(state + 0x54);
    kind = r_u8(0x8009AB8C + slot);
    row = state + (slot << 1);
    if ((kind == 3 || kind == 10) && !r_s16(row + 0x66) && !r_s16(row + 0x56))
    {
        value = level2p_sub_80076378(owner);
        w_u8(state + 0x54, value);
        refresh = 1;
    }
    if (refresh) level2p_sub_8007A898(owner);
    if (level2p_sub_8006FE38(port, 5))
    {
        slot = r_s8(state + 0x54);
        kind = r_u8(state + 0x55);
        row = state + (slot << 1);
        first = r_s16(row + 0x66);
        second = r_s16(0x8008F92A + kind * 68);
        if (first == second || r_s16(row + 0x56) < (sint32)second)
        {
            flags = r_u32(state);
            if (flags & 0x8000000) level2p_sub_8007D74C(owner, state);
            else if (r_u32(0x800968CC))
            {
                other = r_u32(0x8009943C);
                if (owner == other) other = r_u32(0x80099440);
                other_state = r_u32(other + 0x388);
                first = r_s16(state + 0x716);
                second = r_s16(other_state + 0x716);
                if ((sint32)second < (sint32)first) level2p_sub_8007D74C(owner, state);
            }
        }
        if (r_u32(state + 0x72C) & 0x8000)
        {
            multiplayer_play_voice(0, 0x35, owner, 0x10000, 0, 0x8000, 0x1999, 0, 0, 0, 0);
            level2p_sub_8006F9B8(owner);
        }
        level2p_sub_80083618(owner);
        if (!r_u32(state + 0x710))
        {
            slot = r_s8(state + 0x54);
            kind = r_u8(0x8009AB8C + slot);
            if (!(r_u16(0x8008F94A + kind * 68) & 1) && !level2p_sub_80046500(owner))
                sub_8005A1B8(owner, 0x10, 1);
        }
    }
    first = r_u32(state + 0x4C);
    second = r_u32(state + 0x50);
    value = first + second;
    w_u32(state + 0x4C, value);
    if ((sint32)value > 0xF0000) w_u32(state + 0x4C, 0xF0000);
    value = r_u32(state + 0x4C);
    if ((sint32)value > 0) w_u32(state + 0x4C, value - 0x7FFF);
    else w_u32(state + 0x4C, (sint32)value < -0x2000 ? value + 0x1FFF : 0);
    value = r_u32(state + 0x50);
    w_u32(state + 0x50, (sint32)value < 0x2001 ? 0 : value - 0x2000);
    flags = r_u32(state); w_u32(state, flags & 0xFFFBFFFF);
    kind = r_u8(state + 0x55);
    value = r_u32(state + 0x48);
    if (kind == 3 || kind == 10)
    {
        if ((sint32)value > 0)
        {
            w_u32(state + 0x48, value - 1);
            w_u32(state + 0x6FC, 0);
        }
        else if (!r_u32(state + 0x6F8))
        {
            edge = level2p_sub_8006FDCC(port, 0);
            if (edge)
            {
                if (!r_u32(state + 0x6FC))
                {
                    w_u32(state + 0x6F0, 0);
                    w_u16(state + 0x664, 0);
                    w_u16(state + 0x666, 0x18);
                }
                else
                {
                    value = r_u32(state + 0x6F0);
                    if ((sint32)value < 30) w_u32(state + 0x6F0, value + 1);
                }
            }
            else if (r_u32(state + 0x6FC))
            {
                flags = r_u32(owner + 0x3C); w_u32(owner + 0x3C, flags | 2);
            }
            w_u32(state + 0x6FC, edge);
        }
    }
    else if ((sint32)value > 0) w_u32(state + 0x48, value - 1);
    else
    {
        edge = r_s32(state + 0x44) > 0 ? level2p_sub_8006FDCC(port, 0) : level2p_sub_8006FE38(port, 0);
        if (edge) { flags = r_u32(owner + 0x3C); w_u32(owner + 0x3C, flags | 2); }
    }
    if (!(r_u32(state) & 0x20) && r_u32(owner + 0x284) && level2p_sub_8006FE38(port, 1)
        && !(r_u32(state) & 2))
    {
        level2p_sub_8006F44C(owner);
        w_u32(owner + 0x21C, 0xFFE60000);
        if (r_u32(state + 0x72C) & 0x100)
        {
            multiplayer_play_voice(0, 0x2E, owner, 0x20000, 0, 0x8000, 0x1999, 0, 0, 0, 0);
            value = r_u32(owner + 0x21C); w_u32(owner + 0x21C, (sint32)value >> 2);
        }
    }
    value = r_u32(owner + 0x388);
    handle = r_u32(value + 0xA0);
    other = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
    other_state = r_u32(other + 0x388);
    if (level2p_sub_8006FE38(port, 3))
    {
        flags = r_u32(state);
        if (!(flags & 2))
        {
            w_u32(state, flags | 2);
            w_u32(state + 0x3C, 0xFFFFFF6A);
        }
        else if (!(r_u32(owner + 0x10) & 0x800)) level2p_sub_800742C8(owner, port);
    }
    first = r_u32(other_state + 0x94);
    second = r_u32(state + 0x3C);
    if (first != second)
    {
        if ((sint32)(second + 18) < (sint32)first) adjustment = 0 - 20;
        else if ((sint32)first < (sint32)(second - 18)) adjustment = 20;
        else if ((r_u32(state) & 2) && (r_u32(owner + 0x200) || r_u32(owner + 0x218) || r_u32(owner + 0x238)))
        {
            first = r_u32(other_state + 0x94); second = r_u32(state + 0x3C); adjustment = first - second;
        }
        else
        {
            second = r_u32(state + 0x3C); first = r_u32(other_state + 0x94); adjustment = second - first;
        }
        first = r_u32(other_state + 0x94); second = r_u32(other_state + 0x98);
        next = first + adjustment; w_u32(other_state + 0x94, next);
        w_u32(other_state + 0x98, second + adjustment);
        first = r_u32(other_state + 0x1C);
        w_u32(other_state + 0x4C, next << 16); w_u32(other_state + 0x58, next << 16);
        second = r_u32(other_state + 0x28); delta = adjustment << 16;
        w_u32(other_state + 0x1C, first + delta);
        third = r_u32(other_state + 0x94); w_u32(other_state + 0x28, second + delta);
        value = r_u32(state + 0x3C);
        if (third == value && (r_u32(state) & 2)) level2p_sub_80074480(owner, port);
    }
    else if ((r_u32(state) & 2) && sub_80068A64(owner + 0x2C))
    {
        w_u32(owner + 0x2D4, 0x960000); w_u16(owner + 0x2DA, 0);
    }
    if (r_u32(state + 0x70) && (r_u32(state) & 2)) level2p_sub_800742C8(owner, port);
    level2p_sub_8007BED8(owner, port);
    if (!r_u32(state + 0x70)) { flags = r_u32(owner + 0xC); w_u32(owner + 0xC, flags | 0x20); }
    if (!(r_u32(state) & 0x20) && (r_u32(owner + 0x200) || r_u32(owner + 0x218)))
    {
        sub_8005A1B8(owner, 2, 1); flags = r_u32(owner + 0x3C); w_u32(owner + 0x3C, flags | 0x40);
    }
    else
    {
        sub_8005A1B8(owner, 2, 0); flags = r_u32(owner + 0x3C); w_u32(owner + 0x3C, flags | 0x80);
    }
    slot = r_s8(state + 0x54); kind = r_u8(0x8009AB8C + slot);
    row = state + (slot << 1);
    if (!(r_u16(0x8008F94A + kind * 68) & 1) && !r_s16(row + 0x66)
        && r_s32(state + 0x48) <= 0 && r_s16(row + 0x56)) level2p_sub_80046500(owner);
    value = r_u32(state + 0x38);
    if (value)
    {
        --value; w_u32(state + 0x38, value);
        if (value) sub_8004D148(owner, 0xFFFF, 8, 0, 0);
        else sub_8004D148(owner, 0xFFFF, -1, -1, -1);
    }
    else
    {
        first = r_u32(owner + 0x114);
        if (r_u32(first) & 8)
        {
            first = r_u32(owner + 0x100);
            if (!r_s16(first + 0x5E))
            {
                w_u32(state + 0x38, 4); sub_8004D148(owner, 0xFFFF, 8, 0, 0);
            }
        }
    }
    if (r_u16(state + 0x728))
    {
        if (r_u32(state) & 2) w_u16(state + 0x728, 0);
        else
        {
            first = r_u32(owner + 0x218); second = r_u32(owner + 0x1F0);
            value = second - ((sint32)first >> 2); third = r_u32(owner + 0x21C);
            w_u32(owner + 0x1F0, value);
            second = r_u32(owner + 0x1F4); value = second - ((sint32)third >> 2);
            first = r_u32(owner + 0x220); w_u32(owner + 0x1F4, value);
            second = r_u32(owner + 0x1F8); value = second - ((sint32)first >> 2);
            third = r_u32(owner + 0x1F0); w_u32(owner + 0x1F8, value);
            second = r_u32(state + 0x80); w_u32(owner + 0x1F0, third + second);
            first = r_u32(owner + 0x1F4); second = r_u32(state + 0x84); w_u32(owner + 0x1F4, first + second);
            first = r_u32(owner + 0x1F8); second = r_u32(state + 0x88); w_u32(owner + 0x1F8, first + second);
            if (!(r_u16(state + 0x728) & 1))
            {
                first = r_u32(owner + 0x24C); second = r_u32(owner + 0x254);
                w_u32(owner + 0x24C, (sint32)first >> 1);
                third = r_u32(owner + 0x250); w_u32(owner + 0x254, (sint32)second >> 1);
                w_u32(owner + 0x250, (sint32)third >> 1);
            }
            value = r_u16(state + 0x728); w_u16(state + 0x728, value - 1);
        }
    }
    if (r_u32(state) & 0x200040)
    {
        first = r_u32(state + 0x678); second = r_u32(state + 0x67C);
        if (first < second)
        {
            value = r_u32(state + 0x680);
            if (value < 64) w_u32(state + 0x680, value + 2);
            first = r_u32(state + 0x678); second = r_u32(state + 0x680); third = r_u32(0x800A94B0);
            w_u32(state + 0x678, first + second); w_u32(0x800A94B0, third + second);
        }
    }
    else
    {
        w_u32(state + 0x678, 400);
        first = r_u32(owner + 0x388); flags = r_u32(first);
        w_u32(0x800A94B0, flags & 2 ? 300 : 250);
        flags = r_u32(state); w_u32(state, flags & 0xFFFFFEFF);
    }
    if (r_u32(state + 0x678) == 400) w_u32(state + 0x680, 1);
    level2p_sub_80075D04(owner, state);
update:
    level2p_sub_8003FF0C(owner);
    if (r_s32(owner + 0x288) < 0)
    {
        w_u32(owner + 0x288, 1); w_u32(owner + 0x28C, 1);
        value = r_u32(owner + 0x22C); w_u32(owner + 0x22C, value + 0x8000000);
    }
    level2p_sub_8003FC00(owner);
    flags = r_u32(state); value = r_u32(state + 0x70); w_u32(state + 4, flags);
    if (value) { w_u32(state + 0x74, value); w_u32(state + 0x70, 0); }
    else if (r_u32(state + 0x74)) { w_u32(owner + 0x21C, 0); w_u32(state + 0x74, 0); }
    value = r_u32(owner + 0x284); w_u32(state + 0x8C, value);
    flags = r_u32(state); value = r_u32(state + 0x674); w_u32(state, flags & 0xFFFFF1FF);
    if ((sint32)value > 0) w_u32(state + 0x674, (sint32)value >> 1);
    level2p_sub_80082394(owner, 0);
}

#include "batch.h"
#include "xport_trace.h"

void sub_80044120(uint32 owner)
{
    uint32 flags, data, selected, first, second, third, value, random, timer, byte_timer, player;
    sint32 distance, speed;
    FUNCTION_MARKER(0x80044120u, "LEVEL.BIN");
    flags = r_u32(owner + 0x3C);
    data = r_u32(owner + 0x388);
    if (flags & 1)
    {
        selected = sub_8005788C(owner, 0x50, 0xFFFFFFFF);
        if (!selected) goto failed_selection;
        first = r_u32(selected + 0x228);
        second = r_u32(selected + 0x22C);
        third = r_u32(selected + 0x230);
        w_u32(owner + 0x228, first);
        w_u32(owner + 0x22C, second);
        w_u32(owner + 0x230, third);
        value = r_u32(owner + 0xC);
        w_u32(owner + 0x200, 0x190000);
        w_u32(owner + 0x21C, 0xFFDF0000);
        w_u32(owner + 0x284, 0);
        w_u32(owner + 0xC, value | 0x40000A0);
        random = sub_8001552C();
        w_u32(data + 0x68, (uint32)((sint32)(random << 12) >> 15) << 16);
        w_u32(data + 0x6C, 0);
        w_u32(data + 0x70, 0);
        random = sub_8001552C();
        w_u32(data + 0x74, ((uint32)((sint32)(random * 650) >> 15) + 200) << 16);
        random = sub_8001552C();
        value = ((uint32)((sint32)(random * 30) >> 15) + 10) << 16;
        w_u16(data + 0x38, 0x348);
        timer = r_u16(data + 0x3A);
        w_u32(data + 0x78, value);
        byte_timer = r_u8(data + 0x41);
        w_u32(data + 0x7C, 0);
        w_u16(data + 0x3A, timer + 8);
        w_u8(data + 0x41, byte_timer + 8);
        return;
    }
    if (flags & 8)
    {
        level_sub_8006D84C(owner + 0x30, 0);
        value = r_u32(owner + 0xC);
        w_u32(owner + 0x284, 0);
        w_u32(owner + 0xC, value | 0x40000A0);
        w_u16(data + 0x38, 0x348);
        return;
    }
    if (flags & 2)
    {
        selected = sub_8005788C(owner, 0x50, 0xFFFFFFFF);
        if (!selected) goto failed_selection;
        level_sub_8006D84C(owner + 0x30, selected);
        w_u8(owner + 0x34, 0x11);
        value = r_u16(data + 0x38);
        w_u16(data + 0x3A, 120);
        w_u8(data + 0x41, 90);
        w_u32(data + 0x68, 0);
        w_u32(data + 0x6C, 0);
        w_u32(data + 0x70, 0);
        w_u32(data + 0x74, 0);
        w_u32(data + 0x78, 0);
        w_u32(data + 0x7C, 0);
        w_u16(data + 0x38, value & 0xFDF6);
        return;
    }
    if (!(flags & 4)) return;
    selected = sub_8005788C(owner, 0x50, 0xFFFFFFFF);
    if (!selected)
    {
        w_u32(owner + 0xC, r_u32(owner + 0xC) | 0x40000A0);
        w_u16(data + 0x38, 0x348);
        level_sub_8006D84C(owner + 0x30, 0);
        return;
    }
    level_sub_8006D84C(owner + 0x30, 0);
    player = r_u32(0x8009D654);
    first = r_u32(selected + 0x228);
    second = r_u32(selected + 0x22C);
    third = r_u32(selected + 0x230);
    w_u32(owner + 0x228, first);
    w_u32(owner + 0x22C, second);
    w_u32(owner + 0x230, third);
    value = sub_80050658(owner, player) - 700;
    distance = (sint32)value < 0 ? 0 : (sint32)value;
    w_u32(owner + 0x21C, 0xFFE70000);
    speed = (distance >> 6) + 30;
    if (distance >= 2001)
    {
        speed = (distance >> 6) + 35;
        w_u32(owner + 0x21C, 0xFFE20000);
    }
    else if (distance >= 1301) speed = (distance >> 6) + 35;
    if (speed >= 66) speed = 65;
    value = r_u32(owner + 0xC);
    w_u32(owner + 0x200, (uint32)speed << 16);
    w_u32(owner + 0x284, 0);
    w_u32(owner + 0xC, value | 0x40000A0);
    random = sub_8001552C();
    w_u32(data + 0x74, ((uint32)((sint32)(random * 650) >> 15) + 200) << 16);
    random = sub_8001552C();
    value = ((uint32)((sint32)(random * 30) >> 15) + 10) << 16;
    w_u16(data + 0x3A, 120);
    w_u8(data + 0x41, 90);
    w_u32(data + 0x78, value);
    w_u16(data + 0x38, 0x348);
    return;
failed_selection:
    w_u32(owner + 0xC, r_u32(owner + 0xC) | 0x40000A0);
    w_u16(data + 0x38, 0x348);
}

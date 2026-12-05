#include "batch.h"

void sub_8004FC14(uint32 owner)
{
    uint32 data, value, red, green, blue, red_step, green_step, blue_step;
    uint32 channel, index;
    FUNCTION_MARKER(0x8004FC14, "LEVEL.BIN");
    data = r_u32(owner + 0x388);
    value = r_u32(data + 4);
    if ((sint32)value > 0) {
        w_u32(data + 4, value - 1);
        return;
    }
    if (r_s32(data + 8) > 0) {
        if (r_u32(data) & 1) {
            red = r_u8(data + 0x18); red_step = r_u8(data + 0x10);
            green_step = r_u8(data + 0x12); blue_step = r_u8(data + 0x14);
            w_u8(data + 0x18, red + red_step);
            green = r_u8(data + 0x19); blue = r_u8(data + 0x1A);
            w_u8(data + 0x19, green + green_step);
            w_u8(data + 0x1A, blue + blue_step);
            for (channel = 0; channel < 3; ++channel) {
                index = r_u32(0x8009C83C);
                value = r_u8(data + 0x18 + channel);
                w_u8(data + index * 0x18 + 0x30 + channel, value);
            }
        }
        w_u32(data + 8, r_u32(data + 8) - 1);
        return;
    }
    for (channel = 0; channel < 3; ++channel) {
        index = r_u32(0x8009C83C);
        value = r_u8(data + 0x18 + channel);
        w_u8(data + index * 0x18 + 0x30 + channel, value);
    }
    value = r_u32(data + 12);
    if ((sint32)value > 0) w_u32(data + 12, value - 1);
    else level_sub_8006B8F0(owner);
}

uint32 sub_8004FE84(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 red, uint32 green, uint32 blue, uint32 target_red, uint32 target_green, uint32 target_blue)
{
    uint32 owner, data, page;
    sint32 divisor, red_step, green_step, blue_step;
    POLY_F4 *first_packet, *second_packet;
    DR_TPAGE *draw_mode;
    uint32 dfe, dtd;
    FUNCTION_MARKER(0x8004FE84, "LEVEL.BIN");
    owner = level_sub_8006B5B8(0, 100, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner) return owner;
    divisor = (sint16)duration;
    if (!divisor)
    {
        draft_fail_fast("Original color division BREAK 0x1C00", 0x8004FF38);
    }
    red_step = ((sint32)(target_red & 255) - (sint32)(red & 255)) / divisor;
    green_step = ((sint32)(target_green & 255) - (sint32)(green & 255)) / divisor;
    data = r_u32(owner + 0x388);
    blue_step = ((sint32)(target_blue & 255) - (sint32)(blue & 255)) / divisor;
    w_u32(owner + 8, 0);
    w_u32(owner + 0x14, 0);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0xC, 0x20000);
    w_u32(owner + 0x10, 0x203);
    w_u32(owner + 0x36C, 0x8004FC14);
    w_u32(owner + 0x370, 0x8004FDA8);
    w_u32(owner + 0x384, 0x8006A318);
    w_u32(data, flags);
    w_u32(data + 4, delay);
    w_u32(data + 8, duration);
    w_u32(data + 0xC, hold);
    w_u8(data + 0x18, red);
    w_u8(data + 0x19, green);
    w_u8(data + 0x1A, blue);
    w_u16(data + 0x10, red_step);
    w_u16(data + 0x12, green_step);
    w_u16(data + 0x14, blue_step);
    first_packet = psx_addr(data + 0x2C, sizeof(*first_packet));
    SetPolyF4(first_packet);
    second_packet = psx_addr(data + 0x44, sizeof(*second_packet));
    SetPolyF4(second_packet);
    SetSemiTrans(first_packet, 1);
    SetSemiTrans(second_packet, 1);
    w_u8(data + 0x30, red);
    w_u8(data + 0x31, green);
    w_u8(data + 0x32, blue);
    w_u8(data + 0x48, red);
    w_u8(data + 0x49, green);
    w_u8(data + 0x4A, blue);
    w_u16(data + 0x34, 0);
    w_u16(data + 0x36, 0);
    page = r_u16(0x8009C828);
    w_u16(data + 0x3A, 0);
    w_u16(data + 0x3C, 0);
    w_u16(data + 0x38, page - 1);
    w_u16(data + 0x3E, r_u16(0x8009C82C) - 1);
    w_u16(data + 0x40, r_u16(0x8009C828) - 1);
    page = r_u16(0x8009C82C);
    w_u16(data + 0x4C, 0);
    w_u16(data + 0x4E, 0);
    w_u16(data + 0x42, page - 1);
    page = r_u16(0x8009C828);
    w_u16(data + 0x52, 0);
    w_u16(data + 0x54, 0);
    w_u16(data + 0x50, page - 1);
    w_u16(data + 0x56, r_u16(0x8009C82C) - 1);
    w_u16(data + 0x58, r_u16(0x8009C828) - 1);
    w_u16(data + 0x5A, r_u16(0x8009C82C) - 1);
    page = GetTPage(2, 1, 0, 0);
    dfe = r_u8(0x8009A647); dtd = r_u8(0x8009A646);
    draw_mode = psx_addr(data + 0x1C, sizeof(*draw_mode));
    SetDrawMode1(draw_mode, dfe, dtd, page);
    page = GetTPage(2, 1, 0, 0);
    dfe = r_u8(0x8009A647); dtd = r_u8(0x8009A646);
    draw_mode = psx_addr(data + 0x24, sizeof(*draw_mode));
    SetDrawMode1(draw_mode, dfe, dtd, page);
    level_sub_8006B834(owner);
    return owner;
}

#include "batch.h"

void sub_8006E8D8(uint32 data, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10, uint32 parameter11, uint32 parameter12, uint32 parameter13, uint32 parameter14, uint32 parameter15, uint32 parameter16, uint32 parameter17, uint32 parameter18, uint32 parameter19, uint32 parameter20, uint32 parameter21, uint32 parameter22, uint32 parameter23, uint32 parameter24, uint32 parameter25, uint32 parameter26, uint32 parameter27, uint32 parameter28, uint32 parameter29, uint32 parameter30)
{
    uint32 index, cursor, high;
    FUNCTION_MARKER(0x8006E8D8, "LEVEL.BIN");
    if (!(parameter2 & 7))
        parameter2 = 2;
    w_u32(data, parameter2);
    w_u16(data + 0x49C, parameter4);
    w_u16(data + 0x49E, parameter5);
    w_u16(data + 0x4A0, parameter6);
    w_u16(data + 0x4A4, parameter8);
    w_u16(data + 0x4A6, parameter9);
    w_u16(data + 0x4A8, parameter10);
    w_u16(data + 0x4AA, parameter8);
    w_u16(data + 0x4AC, parameter9);
    w_u16(data + 0x4AE, parameter10);
    w_u16(data + 0x4B0, parameter11);
    w_u16(data + 0x4B2, parameter12);
    w_u16(data + 0x4B4, parameter13);
    w_u16(data + 0x4B6, parameter11);
    w_u16(data + 0x4B8, parameter12);
    w_u16(data + 0x4BA, parameter13);
    w_u16(data + 0x4BC, parameter14);
    w_u16(data + 0x4BE, parameter15);
    w_u16(data + 0x4C0, parameter16);
    w_u16(data + 0x4C2, parameter14);
    w_u16(data + 0x4C4, parameter15);
    w_u16(data + 0x4C6, parameter16);
    w_u16(data + 0x4A2, parameter7);
    w_u32(data + 0x4C8, parameter17);
    w_u16(data + 0x4D0, parameter19);
    w_u16(data + 0x4D2, parameter20);
    w_u32(data + 0x4E0, parameter21);
    w_u32(data + 0x4CC, parameter18);
    w_u32(data + 0x4E4, parameter22);
    w_u32(data + 0x4E8, parameter23);
    w_u32(data + 0x4EC, parameter21);
    w_u32(data + 0x4F0, parameter22);
    w_u32(data + 0x4F4, parameter23);
    if (parameter21 || parameter23)
        w_u32(data, r_u32(data) | 0x10);
    high = (uint32)((sint32)parameter25 >> 16);
    w_u32(data + 0x4FC, parameter25);
    w_u32(data + 0x4F8, parameter24);
    w_u32(data + 0x4D4, parameter26);
    w_u16(data + 0x4DC, parameter28);
    w_u16(data + 0x4DE, parameter29);
    w_u32(data + 0x4D8, parameter27);
    w_u16(data + 0x500, high * high);
    cursor = data + 0x464;
    for (index = 0; index < 20; ++index, cursor -= 0x38)
        w_u32(cursor, 0);
    w_u16(data + 0x504, parameter3);
    w_u16(data + 0x502, 0);
    w_u32(data + 4, 0);
    w_u32(data + 8, 0);
    w_u32(data + 0xC, 0);
    w_u32(data + 0x10, 0);
    w_u32(data + 0x14, 0);
    w_u32(data + 0x18, 0);
    w_u8(data + 0x506, parameter30);
}

void sub_80070704(uint32 data, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8)
{
    uint32 current, offset, packet, second, left, right, top, bottom, page, mode;
    FUNCTION_MARKER(0x80070704, "LEVEL.BIN");
    current = data;
    offset = 0x508;
    left = (parameter2 & 63) << 2;
    right = left + parameter4;
    top = parameter3;
    bottom = top + parameter5;
    w_u16(data + 0xB50, parameter2);
    w_u16(data + 0xB52, parameter3);
    w_u16(data + 0xB4C, parameter4);
    w_u16(data + 0xB5E, 0);
    w_u16(data + 0xB4E, parameter5);
    do
    {
        packet = data + offset;
        second = packet + 0x28;
        sub_8001B9F8(packet);
        sub_8001B9F8(second);
        w_u8(current + 0x50C, 128);
        w_u8(current + 0x50D, 128);
        w_u8(current + 0x50E, 128);
        w_u8(current + 0x534, 128);
        w_u8(current + 0x535, 128);
        w_u8(current + 0x536, 128);
        w_u8(current + 0x514, left);
        w_u8(current + 0x515, top);
        w_u8(current + 0x51C, right);
        w_u8(current + 0x51D, top);
        w_u8(current + 0x524, left);
        w_u8(current + 0x525, bottom);
        w_u8(current + 0x52C, right);
        w_u8(current + 0x52D, bottom);
        w_u8(current + 0x53C, left);
        w_u8(current + 0x53D, top);
        w_u8(current + 0x544, right);
        w_u8(current + 0x545, top);
        w_u8(current + 0x54C, left);
        w_u8(current + 0x54D, bottom);
        w_u8(current + 0x554, right);
        w_u8(current + 0x555, bottom);
        mode = parameter8 & 0xFFFF;
        page = (((mode ? mode - 1 : 1) & 3) << 5) | ((parameter3 & 0x100) >> 4)
            | ((parameter2 & 0x3C0) >> 6) | ((parameter3 & 0x200) << 2);
        w_u16(current + 0x51E, page);
        w_u16(current + 0x546, page);
        if (mode)
        {
            sub_8001BA38(packet, 1);
            sub_8001BA38(second, 1);
        }
        page = sub_8001BA18(parameter6 & 0xFFFF, parameter7 & 0xFFFF);
        w_u16(current + 0x516, page);
        page = sub_8001BA18(parameter6 & 0xFFFF, parameter7 & 0xFFFF);
        offset += 0x50;
        w_u16(current + 0x53E, page);
        current += 0x50;
    } while ((sint32)current < (sint32)(data + 0x640));
}

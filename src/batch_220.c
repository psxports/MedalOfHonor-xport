#include "batch.h"

void level_sub_8008A6D8(void)
{
    uint32 previous, current, head, tail;
    FUNCTION_MARKER(0x8008A6D8, "LEVEL.BIN");
    previous = r_u32(0x800A0148);
    current = r_u32(0x800A0144);
    head = r_u32(0x80093B3C);
    tail = r_u32(0x80093B40);
    if (previous != current) {
        w_u32(0x800A0148, current);
        if ((sint32)(head - tail) < 0xA000) {
            printf_integer_guest(0x8003D540, 40, r_s32(0x8009A5D8));
            level_sub_8008A9E4();
        } else {
            level_sub_80049854(1, 0xA000);
        }
    } else {
        if ((sint32)(head - tail) < 0xA000) level_sub_8008A9E4();
        w_u32(0x800A0148, r_u32(0x800A0148) + 0x5000);
    }
    w_u32(0x800A012C, r_u32(0x800A012C) - 0x5000);
    sub_8001DD80(1);
}

void level_sub_8008A7B8(void)
{
    uint32 index, address;
    FUNCTION_MARKER(0x8008A7B8, "LEVEL.BIN");
    w_u32(0x800A0128, 1);
    sub_8001DD80(0);
    index = r_u8(0x800A0150);
    address = r_u32(0x800A0134 + index * 4);
    SpuSetTransferStartAddr(address);
    index = r_u8(0x800A0150);
    address = r_u32(0x800A0134 + index * 4);
    sub_8001DF70(address + 32);
    index = r_u8(0x800A0150);
    w_u8(0x800A0150, index ^ 1);
}

void level2p_sub_80089188(void)
{
    uint32 previous, current, head, tail;
    FUNCTION_MARKER(0x80089188, "LEVEL2P.BIN");
    previous = r_u32(0x8009F488);
    current = r_u32(0x8009F484);
    head = r_u32(0x8008FE1C);
    tail = r_u32(0x8008FE20);
    if (previous != current) {
        w_u32(0x8009F488, current);
        if ((sint32)(head - tail) < 0xA000) {
            printf_integer_guest(0x8003D848, 40, r_s32(0x800968E0));
            level2p_sub_80089494();
        } else {
            level2p_sub_8004A23C(1, 0xA000);
        }
    } else {
        if ((sint32)(head - tail) < 0xA000) level2p_sub_80089494();
        w_u32(0x8009F488, r_u32(0x8009F488) + 0x5000);
    }
    w_u32(0x8009F46C, r_u32(0x8009F46C) - 0x5000);
    sub_8001DD80(1);
}

void level2p_sub_80089268(void)
{
    uint32 index, address;
    FUNCTION_MARKER(0x80089268, "LEVEL2P.BIN");
    w_u32(0x8009F468, 1);
    sub_8001DD80(0);
    index = r_u8(0x8009F490);
    address = r_u32(0x8009F474 + index * 4);
    SpuSetTransferStartAddr(address);
    index = r_u8(0x8009F490);
    address = r_u32(0x8009F474 + index * 4);
    sub_8001DF70(address + 32);
    index = r_u8(0x8009F490);
    w_u8(0x8009F490, index ^ 1);
}


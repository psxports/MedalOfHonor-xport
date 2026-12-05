#include "batch.h"

uint32 sub_8004E798(uint32 x, uint32 y, uint32 width, uint32 height, uint32 border, uint32 red, uint32 green, uint32 blue, uint32 count, uint32 blend, uint32 mask)
{
    uint32 index = 0, base = 0x80096E60, row, buffer, packet;
    FUNCTION_MARKER(0x8004E798, "LEVEL.BIN");
    blend &= 0xFF;
    while (r_u8(base + 0x1E3)) { base += 0x1EC; ++index; }
    w_u16(base + 0x1E0, count);
    w_u8(base + 0x1E2, border);
    for (row = 0; row < 10; ++row) {
        for (buffer = 0; buffer < 2; ++buffer) {
            packet = base + row * 0x30 + buffer * 0x18;
            w_u8(packet + 3, 5);
            w_u8(packet + 7, 0x2A);
        }
    }
    sub_8004EBC0(index, x, y);
    sub_8004EE0C(index, width, height);
    sub_8004F21C(index, red, green, blue);
    w_u8(base + 0x1E4, blend);
    w_u32(base + 0x1E8, mask);
    w_u8(base + 0x1E3, 1);
    return index;
}

void sub_8004EB98(uint32 index)
{
    FUNCTION_MARKER(0x8004EB98, "LEVEL.BIN");
    w_u8(0x80096E60 + index * 0x1EC + 0x1E3, 0);
}

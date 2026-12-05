#include "batch.h"

void sub_8003FFDC(uint32 screen)
{
    uint32 group, data, image;
    FUNCTION_MARKER(0x8003FFDCu, "SHELL.BIN");

    group = r_u32(screen + 0x40u);
    data = r_u32(screen + 0x50u);
    image = 0u;
    if (group && (sint32)(r_u32(group + 0x80u) - 1u) >= 3) {
        image = r_u32(group + 0x78u);
        while (image && r_u32(image + 0xD8u) != 3u)
            image = r_u32(image + 0xD0u);
    }
    w_u8(image + 0x8Cu, 1u);
    w_u16(image + 0x8Eu, 0u);
    shell_sub_8004E0BC(data, 0x80039F94u);
    shell_sub_80040DB0(screen, 3u);
    sub_80040EC0(screen, 0u);
    shell_sub_80040E64(screen, 1u);
    w_u32(data + 0x18u, 0u);
    w_u8(0x8007A268u, 0u);
}


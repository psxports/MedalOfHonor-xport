#include "batch.h"

void sub_8004FDAC(uint32 screen)
{
    uint32 data, node, offset, left, right, image;
    sint32 comparison;
    FUNCTION_MARKER(0x8004FDAC, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    draft_missing_call(0x800519EC, screen, (uint32)1, (uint32)0);
    shell_sub_8004E0BC(data, 0x8003A410);
    node = r_u32(screen + 0x20);
    w_u8(0x8007BB28, 0);
    w_u8(0x8007BB29, 1);
    while (node)
    {
        offset = 0;
        comparison = 0;
        while (r_u8(node + offset))
        {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(0x8003A428 + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(0x8003A428 + offset)) comparison = -1;
        if (!comparison) break;
        node = r_u32(node + 0xB4);
    }
    image = r_u32(node + 0x74);
    if (r_u8(image + 0x3A) == 1)
        w_u32(node + 0x74, r_u32(node + 0x78));
    w_u8(0x8007BFD2, 0);
}

void sub_8004FF0C(uint32 screen)
{
    FUNCTION_MARKER(0x8004FF0C, "SHELL.BIN");
    shell_sub_8004E16C(r_u32(screen + 0x50));
}

void sub_8004FF30(uint32 screen)
{
    FUNCTION_MARKER(0x8004FF30, "SHELL.BIN");
    sub_8004FF0C(screen);
    shell_sub_80045328(r_u32(screen + 0x50));
}

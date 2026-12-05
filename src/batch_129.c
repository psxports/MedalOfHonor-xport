#include "batch.h"

static uint32 enigma_find_image(uint32 screen, sint32 id)
{
    uint32 group = r_u32(screen + 0x40), image;
    if (!group || (sint32)(r_u32(group + 0x80) - 1) < id)
        return 0;
    for (image = r_u32(group + 0x78); image; image = r_u32(image + 0xD0))
        if (r_u32(image + 0xD8) == id)
            return image;
    return 0;
}

static uint32 enigma_find_letters(uint32 node)
{
    while (node) {
        uint32 offset = 0, left, right;
        sint32 comparison = 0;
        while (r_u8(node + offset)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(0x8003A2D0 + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(0x8003A2D0 + offset))
            comparison = -1;
        if (!comparison)
            return node;
        node = r_u32(node + 0xB4);
    }
    return 0;
}

void sub_80046914(uint32 screen)
{
    static const sint32 ids[6] = {29, 31, 30, 32, 34, 33};
    sint32 index;
    uint32 image;
    FUNCTION_MARKER(0x80046914, "SHELL.BIN");
    shell_sub_8004E0BC(r_u32(screen + 0x50), 0x8003A2B8);
    w_u32(0x8007B670, 0);
    for (index = 10; index >= 0; --index)
        w_u8(0x8007B674 + index, 0);
    for (index = 0; index < 6; ++index) {
        image = enigma_find_image(screen, ids[index]);
        w_u8(image + 0x39, 1);
    }
    w_u8(0x8007BA60, 0);
    w_u8(0x8007BA61, 0);
    w_u8(0x8007B67F, 0);
}

void sub_80046BEC(uint32 screen)
{
    uint32 item, image;
    FUNCTION_MARKER(0x80046BEC, "SHELL.BIN");
    item = enigma_find_letters(r_u32(screen + 0x20));
    image = r_u32(item + 0x78);
    while (image) {
        w_u32(image + 0x1C, 0);
        image = r_u32(image + 0xD0);
    }
    shell_sub_8004E16C(r_u32(screen + 0x50));
}

void sub_80046D2C(uint32 screen)
{
    FUNCTION_MARKER(0x80046D2C, "SHELL.BIN");
    sub_80046BEC(screen);
    shell_sub_80045328(r_u32(screen + 0x50));
}

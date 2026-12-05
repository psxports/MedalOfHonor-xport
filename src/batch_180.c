#include "batch.h"

static uint32 mpname_find_letters(uint32 head)
{
    while (head != 0)
    {
        uint32 offset = 0;
        sint32 comparison = 0;
        if (r_u8(head) != 0)
        {
            for (;;)
            {
                uint32 left = draft_missing_call(0x8001E2AC,
                    (uint32)r_u8(head + offset)) & 255;
                uint32 right = draft_missing_call(0x8001E2AC,
                    (uint32)r_u8(0x8003BBB4 + offset)) & 255;
                if (right < left)
                {
                    comparison = 1;
                    break;
                }
                if (left < right)
                {
                    comparison = -1;
                    break;
                }
                ++offset;
                if (r_u8(head + offset) == 0)
                    break;
            }
        }
        if (r_u8(0x8003BBB4 + offset) != 0)
            comparison = -1;
        if (comparison == 0)
            return head;
        head = r_u32(head + 0xB4);
    }
    return 0;
}

/* full shell MIPS and Ghidra baseline: 21 words */
void sub_80074F9C(uint32 screen)
{
    uint32 data;
    uint32 index;
    FUNCTION_MARKER(0x80074F9C, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E0BC(data, 0x8003BB9C);
    w_u32(0x8007E9A8, 0);
    for (index = 0; index < 11; ++index)
        w_u8(0x8007E9B6 - index, 0);
    w_u8(0x8007E9BC, 0);
}

/* full shell MIPS and Ghidra baseline: 80 words */
void sub_80074FF0(uint32 screen)
{
    uint32 item;
    uint32 image;
    uint32 data;
    FUNCTION_MARKER(0x80074FF0, "SHELL.BIN");
    item = mpname_find_letters(r_u32(screen + 0x20));
    image = r_u32(item + 0x78);
    while (image != 0)
    {
        w_u32(image + 0x1C, 0);
        image = r_u32(image + 0xD0);
    }
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

/* full shell MIPS and Ghidra baseline: 12 words */
void sub_80075130(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80075130, "SHELL.BIN");
    sub_80074FF0(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

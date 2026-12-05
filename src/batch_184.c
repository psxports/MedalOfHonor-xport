#include "batch.h"

void sub_80040EC0(uint32 screen, uint32 mode)
{
    uint8 states[14];
    uint32 index, word, item, selected, count;
    FUNCTION_MARKER(0x80040EC0, "SHELL.BIN");
    if (mode > 1u)
        draft_fail_fast("Unsupported calibration mode", 0x80040EC0u);
    /* snapshot both rows before changing any menu item */
    for (index = 0; index < 3; ++index)
    {
        word = r_u32(0x80039FAC + index * 4);
        states[index * 4] = word;
        states[index * 4 + 1] = word >> 8;
        states[index * 4 + 2] = word >> 16;
        states[index * 4 + 3] = word >> 24;
    }
    states[12] = r_s8(0x80039FB8);
    states[13] = r_s8(0x80039FB9);
    item = r_u32(screen + 0x20);
    for (index = 0; index < 7; ++index)
    {
        w_u8(item + 0x51, states[mode * 7 + index] == 0);
        item = r_u32(item + 0xB4);
    }
    w_u32(0x8007A25C, mode);
    if (mode == 0)
        w_u32(screen + 0x1C, r_u32(screen + 0x20));
    else
    {
        selected = 0;
        if (screen)
        {
            count = r_u32(screen + 0x28);
            if ((sint32)(count - 1) >= 2)
            {
                selected = r_u32(screen + 0x20);
                while (selected)
                {
                    if (r_u32(selected + 0x38) == 2)
                        break;
                    selected = r_u32(selected + 0xB4);
                }
            }
        }
        w_u32(screen + 0x1C, selected);
    }
}

#include "batch.h"

void sub_8006D370(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006D370, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

void sub_8006D394(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006D394, "SHELL.BIN");
    sub_8006D370(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_8006D3C4(uint32 screen, uint32 event)
{
    uint8 active;
    uint32 data, mode, selected;
    FUNCTION_MARKER(0x8006D3C4, "SHELL.BIN");
    active = r_u8(0x8007BB10);
    data = r_u32(screen + 0x50);
    if (!active) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (!r_u8(data + 0x18)) {
            mode = r_u32(0x8007E874);
            if ((mode != 0 || r_s32(0x8007E870) < 18) &&
                (mode != 3 || r_s32(0x8007E870) < 22) && mode != 1 && mode != 2) {
                selected = r_u32(screen + 0x1C);
                selected = r_u32(selected + 0x3C);
                w_u32(0x8007BA68, selected);
                return;
            }
        }
        selected = shell_title_find_screen(0x8003B6FC, NULL);
        w_u32(0x8007BA68, selected);
        w_u32(0x8007E870, 1);
        w_u32(0x8007E874, 0);
        return;
    }
    if (event == 2) {
        uint32 page = r_u32(0x8007E870);
        w_u32(0x8007E870, page + 1);
    } else if (event == 3) {
        w_u8(data + 0x18, 1);
    } else {
        return;
    }
    shell_sub_8004DE14();
}

void sub_8006D5DC(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006D5DC, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E1B8(data, 0);
}

#include "batch.h"

static void configuration_advance(uint32 screen, uint32 reverse)
{
    sint32 count = r_s32(screen + 0x28);
    uint32 selected = r_u32(screen + 0x1C);
    sint32 visited = 0;
    uint32 output;
    if (count <= 0)
        return;
    do {
        selected = r_u32(selected + (reverse ? 0xB0 : 0xB4));
        if (!selected)
            selected = r_u32(screen + (reverse ? 0x24 : 0x20));
        ++visited;
        if (!r_u8(selected + 0x51)) {
            output = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, selected);
            if (output)
                w_u32(output, r_u32(selected + 0x38));
            return;
        }
    } while (visited < r_s32(screen + 0x28));
}

void sub_80042A88(uint32 position)
{
    struct PSX_RECT rectangle;
    sint32 x, y;
    uint16 raw_x, raw_y;
    FUNCTION_MARKER(0x80042A88, "SHELL.BIN");

    rectangle.x = 512;
    rectangle.y = 0;
    rectangle.w = 320;
    rectangle.h = 39;
    x = r_s16(position);
    y = r_s16(position + 2);
    MoveImage(&rectangle, x, y);
    DrawSync(0);

    rectangle.x = 512;
    rectangle.y = 208;
    rectangle.w = 320;
    rectangle.h = 32;
    raw_y = r_u16(position + 2);
    x = r_s16(position);
    y = (sint16)(raw_y + 208);
    MoveImage(&rectangle, x, y);
    DrawSync(0);

    rectangle.x = 512;
    rectangle.y = 39;
    rectangle.w = 49;
    rectangle.h = 169;
    raw_y = r_u16(position + 2);
    x = r_s16(position);
    y = (sint16)(raw_y + 39);
    MoveImage(&rectangle, x, y);
    DrawSync(0);

    rectangle.x = 787;
    rectangle.y = 39;
    rectangle.w = 45;
    rectangle.h = 169;
    raw_x = r_u16(position);
    raw_y = r_u16(position + 2);
    x = (sint16)(raw_x + 275);
    y = (sint16)(raw_y + 39);
    MoveImage(&rectangle, x, y);
}

void sub_80042F94(uint32 screen, uint32 event)
{
    uint32 enabled, data, selected, destination, value;
    FUNCTION_MARKER(0x80042F94, "SHELL.BIN");
    enabled = r_u8(0x8007BB10);
    data = r_u32(screen + 0x50);
    if (!enabled)
        return;
    if (r_u32(0x8007BB14) == 2) {
        selected = r_u32(screen + 0x1C);
        w_u8(screen + 0x75, 1);
        w_u32(0x8007BA68, r_u32(selected + 0x3C));
        return;
    }
    if (event == 2) {
        shell_sub_8004DE14();
        return;
    }
    if (event == 5) {
        destination = r_u32(data + 0x18);
        value = r_u32(data + 0x14);
        w_u32(destination, value);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3 && screen && r_u32(screen + 0x24))
        configuration_advance(screen, 1);
    if (event == 4 && screen && r_u32(screen + 0x20))
        configuration_advance(screen, 0);
}

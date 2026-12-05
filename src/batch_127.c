#include "batch.h"

static void control_step(uint32 screen, uint32 selected, sint32 count, uint32 reverse)
{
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

void sub_800438A4(uint32 screen, uint32 event)
{
    uint32 selected, item, image, output, next, id, extra;
    sint32 count, visited;
    FUNCTION_MARKER(0x800438A4, "SHELL.BIN");
    if (!r_u8(0x8007BB10))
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
    if (event == 7) {
        w_u32(screen + 0x1C, r_u32(screen + 0x20));
        shell_sub_80043DF0(screen);
        goto refresh;
    }
    if (event == 3) {
        if (screen && r_u32(screen + 0x24)) {
            count = r_s32(screen + 0x28);
            selected = r_u32(screen + 0x1C);
            control_step(screen, selected, count, 1);
        }
        selected = r_u32(screen + 0x1C);
        if (!r_u32(selected + 0x38) && screen && r_u32(screen + 0x24)) {
            count = r_s32(screen + 0x28);
            control_step(screen, selected, count, 1);
        }
        goto refresh;
    }
    if (event == 4) {
        selected = r_u32(screen + 0x1C);
        id = r_u32(selected + 0x38);
        extra = id - 6 < 2;
        if (!extra && id == 5) {
            next = r_u32(selected + 0xB4);
            if (r_u8(next + 0x51)) {
                next = r_u32(next + 0xB4);
                extra = r_u8(next + 0x51) != 0;
            }
        }
        if (extra) {
            if (!screen)
                goto refresh;
            if (r_u32(screen + 0x20)) {
                count = r_s32(screen + 0x28);
                control_step(screen, selected, count, 0);
            }
        }
        if (screen && r_u32(screen + 0x20)) {
            count = r_s32(screen + 0x28);
            selected = r_u32(screen + 0x1C);
            control_step(screen, selected, count, 0);
        }
        goto refresh;
    }
    if (event == 5) {
        item = r_u32(screen + 0x1C);
        if (!item)
            goto after_item;
        if (r_u32(item + 0x78)) {
            count = r_s32(item + 0x80);
            image = r_u32(item + 0x74);
            visited = 0;
            if (count > 0) {
                do {
                    image = r_u32(image + 0xD0);
                    if (!image)
                        image = r_u32(item + 0x78);
                    ++visited;
                    if (!r_u8(image + 0x3A))
                        goto image_selected;
                } while (visited < r_s32(item + 0x80));
            }
        }
        output = r_u32(item + 0x84);
        if (output) {
            image = r_u32(item + 0x74);
            w_u32(output, r_u32(image + 0xD8));
        }
        next = r_u32(item + 0x8C);
        if (next) {
            next = r_u32(next + 0x138);
            w_u32(item + 0x8C, next);
            if (!next)
                w_u32(item + 0x8C, r_u32(item + 0x90));
        }
        output = r_u32(item + 0x9C);
        if (output) {
            next = r_u32(item + 0x8C);
            w_u32(output, r_u32(next + 0x130));
        }
        next = r_u32(item + 0x60);
        if (next) {
            next = r_u32(next + 0x80);
            w_u32(item + 0x60, next);
            if (!next)
                w_u32(item + 0x60, r_u32(item + 0x64));
        }
        goto after_item;
    }
    if (event == 6) {
        item = r_u32(screen + 0x1C);
        if (!item)
            goto after_item;
        if (r_u32(item + 0x7C)) {
            count = r_s32(item + 0x80);
            image = r_u32(item + 0x74);
            visited = 0;
            if (count > 0) {
                do {
                    image = r_u32(image + 0xCC);
                    if (!image)
                        image = r_u32(item + 0x7C);
                    ++visited;
                    if (!r_u8(image + 0x3A))
                        goto image_selected;
                } while (visited < r_s32(item + 0x80));
            }
        }
        next = r_u32(item + 0x8C);
        if (next) {
            next = r_u32(next + 0x134);
            w_u32(item + 0x8C, next);
            if (!next)
                w_u32(item + 0x8C, r_u32(item + 0x94));
        }
        output = r_u32(item + 0x9C);
        if (output) {
            next = r_u32(item + 0x8C);
            w_u32(output, r_u32(next + 0x130));
        }
        next = r_u32(item + 0x60);
        if (next) {
            next = r_u32(next + 0x7C);
            w_u32(item + 0x60, next);
            if (!next)
                w_u32(item + 0x60, r_u32(item + 0x68));
        }
        goto after_item;
    }
    goto refresh;

image_selected:
    output = r_u32(item + 0x84);
    w_u32(item + 0x74, image);
    if (output)
        w_u32(output, r_u32(image + 0xD8));
after_item:
    selected = r_u32(screen + 0x1C);
    if (!r_u32(selected + 0x38))
        shell_sub_80043DF0(screen);
refresh:
    sub_80044284(screen);
}

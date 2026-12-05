#include "batch.h"

static void postmis_input_sample(uint32 data, sint32 sample)
{
    uint32 bank, voice, table, left, right, rate, variation;
    sint32 bank_id;
    bank = r_u32(data);
    if (!bank) {
        w_u32(0x8007C218, 0xFFFFFFFE);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0xC);
    w_u32(0x8007C374, voice);
    w_u32(table + sample * 4, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

uint32 sub_8006C03C(uint32 screen)
{
    uint32 active, data, item, id, image;
    FUNCTION_MARKER(0x8006C03C, "SHELL.BIN");
    active = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!active) return 0;
    if (shell_sub_8005F258(12) || shell_sub_8005F258(7)) {
        item = r_u32(screen + 0x1C);
        id = r_u32(item + 0x38);
        if (id == 0) {
            postmis_input_sample(data, 6);
            return 2;
        }
        if (id == 1) {
            postmis_input_sample(data, 6);
            return 12;
        }
        if (id == 2) {
            postmis_input_sample(data, 6);
            return 6;
        }
        if (id == 3) {
            postmis_input_sample(data, 6);
            return r_u32(0x80039C8C) ? 7 : 9;
        }
        image = r_u32(item + 0x74);
        if (!r_u32(image + 0xD8)) {
            postmis_input_sample(data, 6);
            return id == 4 ? 12 : 9;
        }
        postmis_input_sample(data, 7);
        return 8;
    }
    if (shell_sub_8005F258(6)) {
        item = r_u32(screen + 0x1C);
        id = r_u32(item + 0x38);
        if (id == 4 || id == 5) {
            postmis_input_sample(data, 7);
            return 8;
        }
    }
    if (shell_sub_8005F258(2) || shell_sub_8005F258(14) ||
        shell_sub_8005F258(0) || shell_sub_8005F258(16)) {
        postmis_input_sample(data, 5);
        item = r_u32(screen + 0x1C);
        id = r_u32(item + 0x38);
        return id - 4 < 2 ? 11 : 3;
    }
    if (shell_sub_8005F258(3) || shell_sub_8005F258(15) ||
        shell_sub_8005F258(1) || shell_sub_8005F258(17)) {
        postmis_input_sample(data, 5);
        item = r_u32(screen + 0x1C);
        id = r_u32(item + 0x38);
        return id - 4 < 2 ? 10 : 4;
    }
    return 0;
}

void sub_8006CA5C(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006CA5C, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

void sub_8006CA80(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006CA80, "SHELL.BIN");
    sub_8006CA5C(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_8006CAB0(uint32 screen, uint32 event)
{
    uint32 active, data, item, target, page;
    FUNCTION_MARKER(0x8006CAB0, "SHELL.BIN");
    active = r_u8(0x8007BB10);
    data = r_u32(screen + 0x50);
    if (!active) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (!r_u8(data + 0x18) && r_s32(0x8007E86C) < 11) {
            item = r_u32(screen + 0x1C);
            target = r_u32(item + 0x3C);
            w_u32(0x8007BA68, target);
        } else {
            target = shell_title_find_screen(0x8003B66C, NULL);
            w_u32(0x8007BA68, target);
            w_u32(0x8007E86C, 1);
        }
        return;
    }
    if (event == 2) {
        page = r_u32(0x8007E86C);
        w_u32(0x8007E86C, page + 1);
        shell_sub_8004DE14();
    } else if (event == 3) {
        w_u8(data + 0x18, 1);
        shell_sub_8004DE14();
    }
}

void sub_8006CC78(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006CC78, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E1B8(data, 0);
}

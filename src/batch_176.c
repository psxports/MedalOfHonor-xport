#include "batch.h"

static uint32 pmeval_find_image(uint32 group, sint32 id)
{
    uint32 last, image;
    if (!group || id < 0) return 0;
    last = r_u32(group + 0x80) - 1;
    if ((sint32)last < id) return 0;
    image = r_u32(group + 0x78);
    while (image) {
        if (r_u32(image + 0xD8) == id) return image;
        image = r_u32(image + 0xD0);
    }
    return 0;
}

static void commend_input_play_sample(uint32 data, uint32 sample)
{
    uint32 bank, voice, table, left, right, rate, variation;
    sint32 bank_id;
    bank = r_u32(data);
    if (!bank) {
        w_u32(0x8007C218, -2);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0x0C);
    w_u32(0x8007C374, voice);
    w_u32(table + sample * 4, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

uint32 sub_80072B08(uint32 screen)
{
    uint8 active;
    uint32 data;
    FUNCTION_MARKER(0x80072B08, "SHELL.BIN");
    active = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!active) return 0;
    if ((uint8)shell_sub_8005F258(12) || (uint8)shell_sub_8005F258(7)) return 2;
    if ((uint8)shell_sub_8005F258(6)) {
        commend_input_play_sample(data, 7);
        return 7;
    }
    if ((uint8)shell_sub_8005F258(2) || (uint8)shell_sub_8005F258(14)) {
        commend_input_play_sample(data, 5);
        return 3;
    }
    if ((uint8)shell_sub_8005F258(3) || (uint8)shell_sub_8005F258(15)) {
        commend_input_play_sample(data, 5);
        return 4;
    }
    return 0;
}

uint32 sub_80056A28(uint32 screen)
{
    uint8 active;
    uint32 data;
    FUNCTION_MARKER(0x80056A28, "SHELL.BIN");
    active = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!active) return 0;
    if ((uint8)shell_sub_8005F258(12) || (uint8)shell_sub_8005F258(7)) return 2;
    if ((uint8)shell_sub_8005F258(6)) {
        commend_input_play_sample(data, 7);
        return 7;
    }
    if ((uint8)shell_sub_8005F258(2) || (uint8)shell_sub_8005F258(14)) {
        commend_input_play_sample(data, 5);
        return 3;
    }
    if ((uint8)shell_sub_8005F258(3) || (uint8)shell_sub_8005F258(15)) {
        commend_input_play_sample(data, 5);
        return 4;
    }
    return 0;
}

void sub_80072FBC(uint32 screen)
{
    uint32 data, work, mode, player, group, image, resource, length;
    FUNCTION_MARKER(0x80072FBC, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    work = shell_sub_80045260(0x1C8C);
    w_u32(data, work);
    shell_sub_8004E0BC(data + 4, 0x8003BA28);
    w_u8(data + 0x18, 0);
    mode = r_u32(0x80039D1C);
    if (mode != 3) {
        player = r_u32(0x80038D58);
        w_u8(0x8007E858, 0);
        if (player) w_u32(0x80039C8C, 1);
    }
    sub_80073D40(screen);
    sub_800740C0(screen);
    sub_80073B1C(screen);
    sub_800739A4(screen);
    sub_80073690(screen);
    sub_8007344C(screen);
    sub_8007336C(screen);
    sub_80073264(screen);
    sub_80073168(screen);
    group = r_u32(screen + 0x40);
    image = pmeval_find_image(group, 3);
    resource = r_u32(data);
    length = draft_missing_call(0x8001AC88, resource + 0x1C3C);
    w_u16(image + 0x2E, (length << 3) + 0xA7);
}

void sub_800730F4(uint32 screen)
{
    uint32 data, work;
    FUNCTION_MARKER(0x800730F4, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data + 4);
    work = r_u32(data);
    if (work) {
        shell_sub_80045328(work);
        w_u32(data, 0);
    }
}

void sub_80073138(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80073138, "SHELL.BIN");
    sub_800730F4(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_80073168(uint32 screen)
{
    uint32 player, flags = 0, group, image;
    FUNCTION_MARKER(0x80073168, "SHELL.BIN");
    player = r_u32(0x80038D58);
    w_u8(0x8007C007, 0);
    if (player) {
        flags = sub_80062C6C(0);
        if ((flags & 0x900) == 0x900) w_u8(0x8007C007, 3);
        else if (flags & 0x100) w_u8(0x8007C007, 2);
        else if (flags & 0x800) w_u8(0x8007C007, 1);
    }
    group = r_u32(screen + 0x40);
    image = pmeval_find_image(group, 4);
    w_u8(image + 0x39, flags == 0);
}

void sub_80073264(uint32 screen)
{
    uint8 hidden;
    uint32 group, first, second;
    FUNCTION_MARKER(0x80073264, "SHELL.BIN");
    hidden = r_u32(0x80038D58) != 0;
    group = r_u32(screen + 0x40);
    first = pmeval_find_image(group, 6);
    group = r_u32(screen + 0x40);
    second = pmeval_find_image(group, 7);
    w_u8(first + 0x39, hidden);
    w_u8(second + 0x39, hidden);
}

void sub_8007336C(uint32 screen)
{
    uint32 result, group, image, flags;
    uint8 enabled;
    FUNCTION_MARKER(0x8007336C, "SHELL.BIN");
    result = sub_80062B48(0);
    group = r_u32(screen + 0x40);
    image = pmeval_find_image(group, 5);
    enabled = result;
    if (!enabled) {
        flags = sub_80062C6C(0);
        if ((flags & 0x800) && !(r_u32(0x800386A0) & 0x80)) enabled = 1;
    }
    w_u8(image + 0x39, enabled == 0);
}

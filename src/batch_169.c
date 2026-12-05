#include "batch.h"

static void slide_input_play_sample(uint32 data, uint32 sample)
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

uint32 sub_8006CC9C(uint32 screen)
{
    uint8 active;
    uint32 data;
    FUNCTION_MARKER(0x8006CC9C, "SHELL.BIN");
    active = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!active) return 0;
    if ((uint8)shell_sub_8005F258(12) || (uint8)shell_sub_8005F258(7)) {
        slide_input_play_sample(data, 6);
        return 2;
    }
    if ((uint8)shell_sub_8005F258(6)) {
        slide_input_play_sample(data, 7);
        return 3;
    }
    return 0;
}

uint32 sub_8006D600(uint32 screen)
{
    uint8 active;
    uint32 data;
    FUNCTION_MARKER(0x8006D600, "SHELL.BIN");
    active = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!active) return 0;
    if ((uint8)shell_sub_8005F258(12) || (uint8)shell_sub_8005F258(7)) {
        slide_input_play_sample(data, 6);
        return 2;
    }
    if ((uint8)shell_sub_8005F258(6)) {
        slide_input_play_sample(data, 7);
        return 3;
    }
    return 0;
}

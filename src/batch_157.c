#include "batch.h"

static void video_input_sound(uint32 data, uint32 sample)
{
    uint32 bank = r_u32(data), voice, table, rate, variation;
    sint32 bank_id;
    uint8 left, right;
    if (!bank) {
        w_u32(0x8007C218, -2);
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

uint32 sub_80067584(uint32 screen)
{
    uint8 enabled;
    uint32 data;
    FUNCTION_MARKER(0x80067584, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    if (shell_sub_8005F258(12) || shell_sub_8005F258(7)) {
        video_input_sound(data, 6);
        return 6;
    }
    if (shell_sub_8005F258(6)) {
        video_input_sound(data, 7);
        return 2;
    }
    if (shell_sub_8005F258(2) || shell_sub_8005F258(14)) {
        video_input_sound(data, 5);
        return 3;
    }
    if (shell_sub_8005F258(3) || shell_sub_8005F258(15)) {
        video_input_sound(data, 5);
        return 4;
    }
    return 0;
}

#include "batch.h"

void shell_ui_sound_bank_native(uint32 bank, sint32 sample, uint32 voice_offset)
{
    uint32 voice, handles, left, right, rate, variation;
    sint32 bank_id;
    if (!bank) {
        w_u32(0x8007C218, -2);
        return;
    }
    voice = shell_sub_8006349C();
    handles = r_u32(bank + 0xC);
    w_u32(0x8007C374, voice);
    w_u32(handles + voice_offset, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

void shell_ui_sound_native(uint32 data, sint32 sample, uint32 voice_offset)
{
    uint32 bank = r_u32(data);
    shell_ui_sound_bank_native(bank, sample, voice_offset);
}

uint32 sub_8003E9B8(uint32 screen)
{
    uint32 enabled, data, selected;
    FUNCTION_MARKER(0x8003E9B8, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    if ((shell_sub_8005F258(12) & 255) || (shell_sub_8005F258(7) & 255)) {
        selected = r_u32(screen + 0x1C);
        selected = r_u32(selected + 0x38);
        if (selected - 2 < 2) shell_ui_sound_native(data, 11, 0x2C);
        else if (selected < 2) shell_ui_sound_native(data, 14, 0x38);
        return 5;
    }
    if (shell_sub_8005F258(6) & 255) {
        shell_ui_sound_native(data, 7, 0x1C);
        return 2;
    }
    if ((shell_sub_8005F258(2) & 255) || (shell_sub_8005F258(14) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 3;
    }
    if ((shell_sub_8005F258(3) & 255) || (shell_sub_8005F258(15) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 4;
    }
    return 0;
}

uint32 sub_8004315C(uint32 screen)
{
    uint32 enabled, data, alternate;
    FUNCTION_MARKER(0x8004315C, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    alternate = r_u32(0x8007A258);
    if ((shell_sub_8005F258(alternate ? 32 : 24) & 255) ||
        (shell_sub_8005F258(alternate ? 30 : 22) & 255)) {
        shell_ui_sound_native(data, 6, 0x18);
        return 2;
    }
    if (shell_sub_8005F258(alternate ? 31 : 23) & 255) {
        shell_ui_sound_native(data, 7, 0x1C);
        return 5;
    }
    if ((shell_sub_8005F258(alternate ? 26 : 18) & 255) ||
        (shell_sub_8005F258(alternate ? 28 : 20) & 255)) {
        shell_ui_sound_native(data, 31, 0x7C);
        return 3;
    }
    if ((shell_sub_8005F258(alternate ? 27 : 19) & 255) ||
        (shell_sub_8005F258(alternate ? 29 : 21) & 255)) {
        shell_ui_sound_native(data, 31, 0x7C);
        return 4;
    }
    return 0;
}

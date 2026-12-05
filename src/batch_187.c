#include "batch.h"

static void mission_input_sound(uint32 data, sint32 sample, uint32 voice_offset)
{
    uint32 bank, voice, handles, bank_id, left, right, rate, variation;
    bank = r_u32(data);
    if (!bank)
    {
        w_u32(0x8007C218, (uint32)-2);
        return;
    }
    voice = shell_sub_8006349C();
    handles = r_u32(bank + 0x0C);
    w_u32(0x8007C374, voice);
    w_u32(handles + voice_offset, voice);
    bank_id = (uint32)(sint32)r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

uint32 sub_80051A74(uint32 screen)
{
    uint32 enabled, data, primary, alternate = 0, confirm;
    FUNCTION_MARKER(0x80051A74, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    primary = shell_sub_8005F258(0x16) & 255;
    if (primary)
        confirm = 1;
    else if (shell_sub_8005F258(0x1E) & 255)
        confirm = 1;
    else
    {
        alternate = shell_sub_8005F258(0x18) & 255;
        if (alternate)
            confirm = 1;
        else
            confirm = shell_sub_8005F258(0x20) & 255;
    }
    if (confirm)
    {
        if (r_u8(0x8007BB29))
        {
            mission_input_sound(data, 6, 0x18);
            w_u8(0x8007BB29, 0);
            return 7;
        }
        if (primary || alternate)
        {
            mission_input_sound(data, 6, 0x18);
            return 5;
        }
        mission_input_sound(data, 0x17, 0x5C);
        return 0;
    }
    if (shell_sub_8005F258(6) & 255)
    {
        mission_input_sound(data, 7, 0x1C);
        if (r_u8(0x8007BB29)) return 2;
        w_u8(0x8007BB29, 1);
        return 6;
    }
    if ((shell_sub_8005F258(0) & 255) ||
        (shell_sub_8005F258(0x10) & 255) ||
        (shell_sub_8005F258(2) & 255) ||
        (shell_sub_8005F258(0x0E) & 255))
    {
        mission_input_sound(data, 5, 0x14);
        return 3;
    }
    if ((shell_sub_8005F258(1) & 255) ||
        (shell_sub_8005F258(0x11) & 255) ||
        (shell_sub_8005F258(3) & 255) ||
        (shell_sub_8005F258(0x0F) & 255))
    {
        mission_input_sound(data, 5, 0x14);
        return 4;
    }
    return 0;
}

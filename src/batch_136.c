#include "batch.h"

void sub_8004E290(sint32 sample)
{
    uint32 volume, bank, saved_left, saved_right, voice, table;
    uint32 left, right, rate, variation;
    sint32 bank_id;
    FUNCTION_MARKER(0x8004E290, "SHELL.BIN");
    if (sample < 0) return;
    volume = r_u32(0x80038654) * 21;
    if (volume & 0x80) volume = 127;
    bank = r_u32(0x8007BFB4);
    saved_left = r_u8(bank + 0x10);
    saved_right = r_u8(bank + 0x11);
    w_u8(bank + 0x11, volume);
    w_u8(bank + 0x10, volume);
    bank = r_u32(0x8007BFB4);
    if (!bank)
        w_u32(0x8007C218, (uint32)-2);
    else
    {
        voice = shell_sub_8006349C();
        table = r_u32(bank + 0x0C);
        w_u32(0x8007C374, voice);
        w_u32(table + ((uint32)sample << 2), voice);
        right = r_u8(bank + 0x11);
        bank_id = r_s16(bank);
        left = r_u8(bank + 0x10);
        rate = r_u32(bank + 4);
        variation = r_u32(bank + 8);
        shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
    }
    bank = r_u32(0x8007BFB4);
    w_u8(bank + 0x10, saved_left);
    bank = r_u32(0x8007BFB4);
    w_u8(bank + 0x11, saved_right);
}

void sub_8004E39C(uint32 voice)
{
    sint32 sdk_voice;
    FUNCTION_MARKER(0x8004E39C, "SHELL.BIN");
    sdk_voice = (sint16)voice;
    w_u8(0x8007C378 + voice, 1);
    draft_missing_call(0x8001E42C, (uint32)sdk_voice, (uint32)0, (uint32)0);
}

#include "batch.h"

void level2p_sub_80080614(uint32 unused_owner, uint32 target)
{
    uint32 data, text, channel, mask;
    FUNCTION_MARKER(0x80080614, "LEVEL2P.BIN");

    data = r_u32(target + 0x388);
    sub_8005AF7C(5);
    text = r_u32(0x8009B4B4);
    channel = r_u8(data + 0x726);
    mask = (uint32)1 << (channel & 31);
    sub_8005AD58(text, 140, 18, 127, 127, 255, 1, 30, 5, mask, 0, 0, 4, 4, 8, 0);
}

void level2p_sub_800806A8(uint32 unused_owner, uint32 target, uint32 record, uint32 offset_mode)
{
    uint32 data, text, channel, mask, value, gain, sample;
    sint32 offset = 0;
    FUNCTION_MARKER(0x800806A8, "LEVEL2P.BIN");

    data = r_u32(target + 0x388);
    sub_8005AF7C(5);
    if (offset_mode) offset = (r_s16(data + 0x760) - 1) * 10;
    channel = r_u8(data + 0x726);
    mask = (uint32)1 << (channel & 31);
    text = r_u32(record + 0x18);
    sub_8005AD58(text, (uint32)(offset + 140), (uint32)(offset + 18), 127, 127, 255, 1, 150, 5, mask, 0, 0, 1, 1, 2, 0);
    value = r_u32(record + 0x1C);
    if ((sint32)value >= 0) {
        value = r_u32(record);
        gain = value < 3 ? 0x10000 : 0x8000;
        sample = r_u32(record + 0x1C);
        multiplayer_play_voice(0, sample, target, 0x20000, 0, gain, 0x1999, 0, 0, 0, 0);
    }
}

uint32 level2p_sub_80080830(uint32 unused_pickup, uint32 target)
{
    FUNCTION_MARKER(0x80080830, "LEVEL2P.BIN");

    return (r_u32(target + 0xC) & 0x20180000) == 0;
}

uint32 level2p_sub_80080844(uint32 pickup, uint32 target)
{
    uint32 current, baseline, data, amount;
    FUNCTION_MARKER(0x80080844, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    current = r_u32(target + 0xF4);
    baseline = r_u32(target + 0xF0);
    if (current == baseline) return 0;
    data = r_u32(pickup + 0x388);
    amount = r_u32(data + 0x24);
    current += amount;
    if ((sint32)current > 0x200000) current = 0x200000;
    w_u32(target + 0xF4, current);
    level2p_sub_800806A8(pickup, target, data, 0);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

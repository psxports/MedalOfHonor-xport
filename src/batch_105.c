#include "batch.h"
#include "xport_trace.h"

uint32 sub_80042250(uint32 bank, sint32 sample, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 unused, uint32 repeat, uint32 channel, uint32 mode)
{
    uint32 record, scaled, random, product, divisor, value;
    sint16 left = 0, right = 0;
    FUNCTION_MARKER(0x80042250u, "LEVEL.BIN");

    bank &= 0xFFFFu;
    if (bank >= 8u || sample < 0) return 0xFFFFFFFFu;
    if (!r_u32(0x80091128u + (bank << 2))) return 0xFFFFFFFFu;
    record = 0x8009115Cu + channel * 52u;
    scaled = volume << 7;
    w_u32(record + 0x14u, scaled);
    if ((sint32)scaled > 0xFF0000) w_u32(record + 0x14u, 0xFF0000u);
    w_u8(record + 0xEu, repeat);
    w_u16(record + 0x28u, 0u);
    w_u8(record + 0x13u, mode);
    if (spread) {
        random = sub_8001552C();
        scaled = r_u32(record + 0x14u);
        product = scaled * spread;
        divisor = product << 1;
        if (!divisor)
            draft_fail_fast("Original sound division BREAK 0x1C00", 0x8004233Cu);
        if (divisor == 0xFFFFFFFFu && random == 0x80000000u)
            draft_fail_fast("Original sound division BREAK 0x1800", 0x80042354u);
        value = product - (uint32)((sint32)random % (sint32)divisor);
        w_u32(record + 0x14u, scaled + value);
    }
    w_u8(record + 0x12u, 0u);
    w_u8(record + 0x10u, 0u);
    if (!owner || (r_u32(owner + 0xCu) & 0x40000000u)) {
        scaled = r_u32(record + 0x14u);
        w_u16(record + 0x2Cu, 0u);
        w_u16(record + 0x2Eu, 0u);
        w_u16(record + 0x30u, 0u);
        value = r_u8(0x800939FEu);
        product = (uint32)((sint32)scaled >> 10) * value;
        value = r_u32(record);
        w_u32(record, value | 1u);
        left = (sint16)((sint32)product >> 8);
        right = left;
    } else {
        value = r_u16(owner + 0x20Eu);
        w_u16(record + 0x2Cu, value);
        value = r_u16(owner + 0x212u);
        w_u16(record + 0x2Eu, value);
        value = r_u16(owner + 0x216u);
        w_u16(record + 0x30u, value);
        sound_pan_refs_native(channel, xport_host_ref(&left), xport_host_ref(&right), (sint32)mode);
        if (!left && !right) {
            right = 1;
            left = 1;
        }
    }
    level_sub_80041B04(bank, sample, channel, left, right, pitch, variation);
    return channel;
}

void sub_800427CC(void)
{
    FUNCTION_MARKER(0x800427CCu, "LEVEL.BIN");
    sub_8004131C();
    level_sub_80042790();
}

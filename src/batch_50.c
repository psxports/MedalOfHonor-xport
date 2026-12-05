#include "batch.h"
#include "game_draft_signatures.h"
#include "xport_trace.h"

uint32 sub_80054E14(uint32 owner, uint32 flags)
{
    uint32 value;
    FUNCTION_MARKER(0x80054E14, "LEVEL.BIN");
    if (flags & 1)
    {
        value = r_u32(owner + 0x38);
        w_u32(owner + 0x200, 0);
        w_u32(owner + 0x38, value | 2);
    }
    else
    {
        value = r_u32(owner + 0x3C); w_u32(owner + 0x3C, value | 2);
    }
    return 0;
}

uint32 sub_80054E4C(uint32 trigger, uint32 definition)
{
    uint32 maximum, resource, count, flags, owner, extra, value, health, percent, counter;
    sint32 signed_value;
    FUNCTION_MARKER(0x80054E4C, "LEVEL.BIN");
    maximum = r_u32(0x80097FEC); resource = r_u32(trigger + 4);
    if (!maximum || !resource) return 0;
    count = r_u32(0x80097FE8);
    if ((sint32)count >= (sint32)maximum) return 0;
    flags = r_u8(0x80093A06) ? 0x205 : 5;
    value = r_u32(definition);
    owner = level_sub_8006B5B8(3, 0xBF0, value, flags, 0, 0x14, 0, definition);
    if (!owner) return 0;
    w_u32(0x8009D644, owner);
    extra = level_sub_8006D670(); w_u32(owner + 0x38C, extra);
    level_sub_80074AD8(owner, trigger);
    sub_8006A76C(owner);
    w_u32(owner + 8, 0x1405); w_u32(owner + 0x14, 0x88204401);
    w_u32(owner + 0xC, 0x1300906C); w_u32(owner + 0x10, 0x68000);
    signed_value = r_s16(resource + 0x68);
    w_u32(owner + 0x294, signed_value); w_u32(owner + 0x290, signed_value);
    value = r_u8(resource + 0x61);
    w_u16(owner + 0x2EC, 0x50); w_u16(owner + 0x2DA, 0xFFCE); w_u16(owner + 0x3C8, 0x50);
    health = value << 16; w_u32(owner + 0xF4, health); w_u32(owner + 0xF0, health);
    if (!health)
    {
        /* TODO: permitted native boundary for the original guest BREAK */
        draft_fail_fast("Original constructor division BREAK 0x1C00", 0x80054F8C);
        return 0;
    }
    percent = health * 100 / health;
    w_u16(owner + 0x2E8, 0x7D);
    w_u32(owner + 0x36C, 0x80054AB8); w_u32(owner + 0x370, 0x80054B80);
    w_u32(owner + 0x374, 0x80054C24); w_u32(owner + 0x378, 0x80054E14);
    w_u32(owner + 0x384, 0x80054D70);
    value = r_u8(0x80099B24); w_u32(owner + 0x37C, 0x8005291C); w_u8(owner + 0x35, value);
    value = r_u16(resource + 0x10); w_u16(owner + 0x3A4, value);
    value = r_u16(resource + 0x12); w_u16(owner + 0x3A6, value);
    value = r_u16(resource + 0x14); w_u16(owner + 0x3A8, value);
    signed_value = r_s16(resource + 0x34); w_u32(owner + 0xC8, signed_value);
    sub_8005C97C(owner, 0xD, percent);
    signed_value = r_s16(resource + 0x6E); sub_8005C97C(owner, 0x1C, signed_value);
    value = r_u8(resource + 0x5E); sub_8005C97C(owner, 0x1D, value);
    w_u16(extra + 0xAA, 0xD);
    value = r_u16(resource + 0x6C); w_u16(extra + 0xB0, value);
    value = r_u16(resource + 0x70); w_u16(extra + 0xB2, value);
    if ((sint16)value < 10) w_u16(extra + 0xB2, 0xAF0);
    signed_value = r_s16(extra + 0xB2); sub_8005C97C(owner, 5, signed_value);
    signed_value = r_s16(extra + 0xB2); sub_8005C97C(owner, 6, signed_value >> 1);
    signed_value = r_s16(extra + 0xB2); sub_8005C97C(owner, 7, signed_value / 3);
    signed_value = r_s16(resource + 0x34); sub_8005C97C(owner, 0x1F, signed_value);
    signed_value = r_s16(resource + 0x6A);
    w_u16(extra + 0xC0, 0); w_u16(extra + 0xC2, 0); w_u32(extra + 0xD8, 0);
    w_u16(extra + 0xB4, signed_value * 11);
    counter = r_u32(0x80097FE8); value = r_u16(owner + 0x2EC);
    w_u16(extra + 0xC4, value); w_u32(0x80097FE8, counter + 1);
    counter = r_u32(0x80099B20); value = r_u16(owner + 0x2E8);
    w_u32(0x80099B20, counter + 1); w_u16(extra + 0xC6, value);
    value = r_u16(owner + 0x3C8);
    w_u32(extra + 0xDC, 0x10000);
    w_u16(extra + 0xD2, 100); w_u16(extra + 0xD0, 100);
    w_u16(extra + 0xCE, 100); w_u16(extra + 0xCC, 100); w_u16(extra + 0xCA, value);
    return owner;
}

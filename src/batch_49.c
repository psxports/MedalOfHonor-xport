#include "batch.h"
#include "game_draft_signatures.h"
#include "xport_trace.h"

void sub_80054AB8(uint32 owner)
{
    uint32 data, simple_effect, effect, value, bone;
    FUNCTION_MARKER(0x80054AB8, "LEVEL.BIN");
    data = r_u32(owner + 0x388); simple_effect = data + 0x3E8; effect = data + 0x49C;
    sub_80052AF4(owner);
    level_sub_8003FBFC(owner);
    value = r_u32(owner + 0x22C); sub_8005C97C(owner, 0xE, value);
    level_sub_8003F8F0(owner);
    value = level_sub_8005CBA8(0xE, owner);
    w_u32(owner + 0x22C, value);
    value = level_sub_8005CBA8(0x13, owner);
    if (value)
    {
        bone = level_sub_8005CBA8(0xC, owner);
        sub_80052084(owner, owner + 0x98, bone, simple_effect, effect);
    }
    value = level_sub_80072704(simple_effect);
    w_u32(data + 4, value);
    value = level_sub_800730D4(owner, effect);
    w_u32(data, value);
}

void sub_80054B80(uint32 owner, uint32 view)
{
    uint32 data, value;
    FUNCTION_MARKER(0x80054B80, "LEVEL.BIN");
    data = r_u32(owner + 0x388);
    sub_8006A5B4(owner, view);
    value = r_u32(owner + 0x29C);
    if (!value)
    {
        value = level_sub_8005CBA8(0xD, owner);
        if (value != 0xFFFFFFFF) return;
    }
    if (r_u32(data + 4)) level_sub_80072310(data + 0x3E8, view);
    if (r_u32(data)) sub_800729C0(data + 0x49C, view);
}

uint32 sub_80054C24(uint32 owner, uint32 value, uint32 target, uint32 target_index)
{
    uint32 row_offset, table, previous, current, scaled;
    sint32 divisor, numerator;
    FUNCTION_MARKER(0x80054C24, "LEVEL.BIN");
    table = r_u32(target + 0x304); row_offset = target_index * 0x48;
    previous = r_u32(table + row_offset + 8);
    sub_8004C1B4(owner, (sint32)value, target, (sint32)target_index);
    current = level_sub_8005CBA8(0xD, owner);
    if (current != 0xFFFFFFFF)
    {
        scaled = r_u32(owner + 0xF4) * 100;
        divisor = r_s32(owner + 0xF0); numerator = (sint32)scaled;
        if (!divisor)
        {
            /* TODO: permitted native boundary for the original guest BREAK */
            draft_fail_fast("Original contact division BREAK 0x1C00", 0x80054CAC);
            return 0;
        }
        if (divisor == -1 && numerator == (-2147483647 - 1))
        {
            draft_fail_fast("Original contact division BREAK 0x1800", 0x80054CC4);
            return 0;
        }
        sub_8005C97C(owner, 0xD, numerator / divisor);
    }
    current = r_u32(target + 8); sub_8005C97C(owner, 0x18, current);
    sub_8005C97C(owner, 0xC, value);
    current = r_u32(target + 8);
    if (current == 1 && previous == 5)
    {
        table = r_u32(target + 0x304);
        w_u32(table + row_offset + 8, current);
        level_sub_80041CE8(0, 0x22, owner, 0x20000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
    }
    return 1;
}

void sub_80054D70(uint32 owner)
{
    uint32 value, pointer;
    FUNCTION_MARKER(0x80054D70, "LEVEL.BIN");
    value = r_u32(0x80097FE8) - 1;
    w_u32(0x80097FE8, value);
    if ((sint32)value < 0) w_u32(0x80097FE8, 0);
    value = r_u32(0x80099B20) - 1;
    w_u32(0x80099B20, value);
    if ((sint32)value < 0) w_u32(0x80099B20, 0);
    sub_800506B0(owner);
    pointer = r_u32(owner + 0x100);
    if (pointer) sub_8006B234(pointer, owner, 2);
    sub_800665FC(owner, 0);
    pointer = r_u32(owner + 0x38C);
    if (pointer) sub_80036E44(pointer);
    sub_8008EE60(owner, 2);
}

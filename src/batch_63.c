#include "batch.h"

uint32 sub_80058F7C(uint32 command)
{
    FUNCTION_MARKER(0x80058F7C, "LEVEL.BIN");
    return command + 4;
}

uint32 sub_80059884(uint32 command)
{
    FUNCTION_MARKER(0x80059884, "LEVEL.BIN");
    w_u32(0x80093B84, 0);
    w_u32(0x80093B88, 0);
    return command + 4;
}

uint32 sub_80059F30(uint32 command)
{
    FUNCTION_MARKER(0x80059F30, "LEVEL.BIN");
    return command + 0xC;
}

uint32 sub_8005C654(uint32 owner, uint32 command)
{
    uint32 count, context, table, index = 0, offset = 0;
    FUNCTION_MARKER(0x8005C654, "LEVEL.BIN");
    count = r_u32(owner + 0x1EC);
    context = r_u32(0x80099EC4);
    if (count) {
        do {
            table = r_u32(context + 0x20);
            ++index;
            w_u32(table + offset, 0);
            count = r_u32(owner + 0x1EC);
            offset += 0x3C;
        } while (index < count);
    }
    return command + 4;
}

uint32 sub_8005C974(void)
{
    FUNCTION_MARKER(0x8005C974, "LEVEL.BIN");
    return 0;
}

uint32 sub_800563C8(uint32 command)
{
    uint32 context, base, index, target;
    sint32 depth;
    FUNCTION_MARKER(0x800563C8, "LEVEL2P.BIN");
    context = r_u32(0x8009618C); depth = r_s16(context + 0x1E);
    if (depth) base = r_u32(context + (((uint32)depth - 1) << 4) + 0x2C);
    else {
        base = r_u32(context + 0x10); base = r_u32(base + 0xC);
    }
    index = r_u16(command);
    context = r_u32(0x8009618C);
    target = base + (index << 2);
    w_u32(context + 0x14, target);
    return target;
}

uint32 sub_800569B8(uint32 command)
{
    FUNCTION_MARKER(0x800569B8, "LEVEL2P.BIN");
    return command + 4;
}

uint32 sub_800572C0(uint32 command)
{
    FUNCTION_MARKER(0x800572C0, "LEVEL2P.BIN");
    w_u32(0x8008FE64, 0);
    w_u32(0x8008FE68, 0);
    return command + 4;
}

uint32 sub_80057668(uint32 command)
{
    uint32 context, base, index, target;
    sint32 depth;
    FUNCTION_MARKER(0x80057668, "LEVEL2P.BIN");
    context = r_u32(0x8009618C); depth = r_s16(context + 0x1E);
    if (depth) base = r_u32(context + (((uint32)depth - 1) << 4) + 0x2C);
    else {
        base = r_u32(context + 0x10); base = r_u32(base + 0xC);
    }
    index = r_u16(command);
    context = r_u32(0x8009618C);
    target = base + (index << 2);
    w_u32(context + 0x14, target);
    return target;
}

uint32 sub_8005796C(uint32 command)
{
    FUNCTION_MARKER(0x8005796C, "LEVEL2P.BIN");
    return command + 0xC;
}

uint32 sub_80059808(uint32 command)
{
    uint32 context, value, target;
    sint32 depth;
    FUNCTION_MARKER(0x80059808, "LEVEL2P.BIN");
    context = r_u32(0x8009618C);
    value = r_u16(context + 0x1E);
    value -= 1;
    w_u16(context + 0x1E, value);
    depth = (sint16)value;
    if (depth < 0) {
        w_u16(context + 0x1E, 0);
        return command + 4;
    }
    target = r_u32(context + ((uint32)depth << 4) + 0x24);
    w_u32(context + 0x14, target);
    return target;
}

uint32 sub_80059A2C(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80059A2C, "LEVEL2P.BIN");
    w_u16(owner + 0x192, 0xFFFF);
    w_u16(owner + 0x190, 0xFFFF);
    w_u32(owner + 0x188, 0);
    return command + 4;
}

uint32 sub_8005A0EC(uint32 owner, uint32 command)
{
    uint32 count, context, table, index = 0, offset = 0;
    FUNCTION_MARKER(0x8005A0EC, "LEVEL2P.BIN");
    count = r_u32(owner + 0x1EC);
    context = r_u32(0x8009618C);
    if (count) {
        do {
            table = r_u32(context + 0x20);
            ++index;
            w_u32(table + offset, 0);
            count = r_u32(owner + 0x1EC);
            offset += 0x3C;
        } while (index < count);
    }
    return command + 4;
}

uint32 sub_8005A1A8(uint32 command)
{
    FUNCTION_MARKER(0x8005A1A8, "LEVEL2P.BIN");
    return command;
}

uint32 sub_8005A1B0(void)
{
    FUNCTION_MARKER(0x8005A1B0, "LEVEL2P.BIN");
    return 0;
}

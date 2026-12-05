#include "batch.h"

uint32 sub_8005989C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, divisor, random, low, high, width, field, selected;
    FUNCTION_MARKER(0x8005989C, "LEVEL.BIN");
    value = r_u8(command + 1);
    value = sub_8005D148(4, flags, value, owner);
    divisor = value * 480;
    random = sub_8001552C();
    if (!divisor) draft_fail_fast("Original unsigned division by zero BREAK", 0x8005989C);
    if (random % divisor < 16)
    {
        value = r_u32(command + 4);
        low = sub_8005D148(2, flags, value, owner);
        value = r_u32(command + 8);
        high = sub_8005D148(3, flags, value, owner);
        value = r_u8(command);
        field = sub_8005D148(1, flags, value, owner);
        random = sub_8001552C();
        width = high - low + 1;
        if (!width || (width == 0xFFFFFFFF && random == 0x80000000))
            draft_fail_fast("Original signed range division BREAK", 0x8005989C);
        selected = low + (uint32)((sint32)random % (sint32)width);
    }
    else
    {
        value = r_u8(command);
        field = sub_8005D148(1, flags, value, owner);
        selected = 0xFFFFFFFF;
    }
    sub_8005C97C(owner, field, selected);
    return command + 12;
}

uint32 sub_80059A68(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, current;
    FUNCTION_MARKER(0x80059A68, "LEVEL.BIN");
    value = r_u32(command + 4);
    value = sub_8005D148(1, flags, value, owner);
    current = r_u32(owner + 0x234);
    w_u32(owner + 0x234, current + value);
    value = r_u32(command + 8);
    value = sub_8005D148(2, flags, value, owner);
    current = r_u32(owner + 0x238);
    w_u32(owner + 0x238, current + value);
    value = r_u32(command + 12);
    value = sub_8005D148(3, flags, value, owner);
    current = r_u32(owner + 0x23C);
    w_u32(owner + 0x23C, current + value);
    return command + 16;
}

uint32 sub_80059B08(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value;
    FUNCTION_MARKER(0x80059B08, "LEVEL.BIN");
    value = r_u32(command + 4);
    value = sub_8005D148(1, flags, value, owner);
    w_u32(owner + 0x228, value);
    value = r_u32(command + 8);
    value = sub_8005D148(2, flags, value, owner);
    w_u32(owner + 0x22C, value);
    value = r_u32(command + 12);
    value = sub_8005D148(3, flags, value, owner);
    w_u32(owner + 0x230, value);
    return command + 16;
}

uint32 sub_80059B8C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, current;
    FUNCTION_MARKER(0x80059B8C, "LEVEL.BIN");
    value = r_u32(command + 4);
    value = sub_8005D148(1, flags, value, owner);
    current = r_u32(owner + 0x228);
    w_u32(owner + 0x228, current + value);
    value = r_u32(command + 8);
    value = sub_8005D148(2, flags, value, owner);
    current = r_u32(owner + 0x22C);
    w_u32(owner + 0x22C, current + value);
    value = r_u32(command + 12);
    value = sub_8005D148(3, flags, value, owner);
    current = r_u32(owner + 0x230);
    w_u32(owner + 0x230, current + value);
    return command + 16;
}

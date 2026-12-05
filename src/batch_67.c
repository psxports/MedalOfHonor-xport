#include "batch.h"

uint32 sub_80059718(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, kind, identifier, target, operand, mode, shifted;
    FUNCTION_MARKER(0x80059718, "LEVEL.BIN");
    operand = r_u32(command + 4);
    value = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    kind = sub_8005D148(2, flags, operand, owner);
    operand = r_u8(command + 1);
    identifier = sub_8005D148(3, flags, operand, owner);
    operand = r_u32(command + 12);
    target = sub_8005D148(4, flags, operand, owner);
    if (!target)
    {
        target = owner;
        if (kind != 0xFFFFFFFF && (sint8)identifier != -1)
            target = level_sub_8006D600(kind, (uint32)(sint32)(sint8)identifier);
    }
    mode = r_u8(command);
    shifted = (uint32)((sint32)value >> 16);
    switch (mode)
    {
    case 1: w_u32(target + 0xF4, value); break;
    case 2: w_u32(target + 0x270, value); w_u32(target + 0x274, value); w_u32(target + 0x278, value); break;
    case 3: w_u32(target + 0x2D4, value); break;
    case 4: w_u32(target + 0x294, shifted); w_u32(target + 0x290, shifted); break;
    case 5: w_u32(target + 0x44, shifted); break;
    case 6: w_u32(target + 0x48, shifted); break;
    case 19: w_u16(target + 0x2E8, shifted); break;
    case 20: w_u16(target + 0x2EC, shifted); break;
    }
    return command + 16;
}

#include "batch.h"

uint32 sub_80059DC8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, value;
    FUNCTION_MARKER(0x80059DC8, "LEVEL.BIN");
    operand = r_u32(command + 4);
    field = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    value = sub_8005D148(2, flags, operand, owner);
    sub_8005CAAC(owner, field, value);
    return command + 12;
}

uint32 sub_80059EB8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, value;
    FUNCTION_MARKER(0x80059EB8, "LEVEL.BIN");
    operand = r_u32(command + 4);
    field = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    value = sub_8005D148(2, flags, operand, owner);
    sub_8005CB54(owner, field, value);
    return command + 12;
}
